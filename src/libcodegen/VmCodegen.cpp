#include "VmCodegen.h"

#include <stdexcept>
#include <utility>

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryMinusExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/ExpressionStatement.h"
#include "libast/statements/PropertyStatement.h"
#include "libast/statements/ReturnStatement.h"

namespace codegen
{

std::vector<vm::Instruction> VmCodegen::Generate(ast::Program& program)
{
	m_program.clear();
	m_slots.clear();
	m_functionAddresses.clear();
	m_pendingCalls.clear();

	program.Accept(*this);
	return std::move(m_program);
}

void VmCodegen::Visit(ast::Program& p)
{
	for (const auto& global : p.Globals())
	{
		Slot(*global);
	}
	for (const auto& function : p.FunctionDeclarations())
	{
		for (std::size_t i = 0; i < function->ParameterCount(); ++i)
		{
			function->Parameter(i).Accept(*this);
		}
	}

	for (const auto& global : p.Globals())
	{
		global->Accept(*this);
	}
	const auto mainJumpIndex = m_program.size();
	m_program.emplace_back(vm::op::Jump{ .target = 0 });

	for (const auto& function : p.FunctionDeclarations())
	{
		function->Accept(*this);
	}
	const auto mainIt = m_functionAddresses.find(ast::ENTRY_POINT);
	if (mainIt == m_functionAddresses.end())
	{
		throw std::logic_error("Function 'main' not found in VM codegen");
	}

	std::get<vm::op::Jump>(m_program[mainJumpIndex].operation).target = mainIt->second;

	for (const auto& pendingCall : m_pendingCalls)
	{
		const auto functionIt = m_functionAddresses.find(pendingCall.functionName);
		if (functionIt == m_functionAddresses.end())
		{
			throw std::logic_error(
				"Unknown function '" + pendingCall.functionName + "' in VM codegen");
		}

		std::get<vm::op::Call>(m_program[pendingCall.instructionIndex].operation).target = functionIt->second;
	}
}

void VmCodegen::Visit(ast::FunctionDeclaration& d)
{
	m_hasReturned = false;
	m_functionAddresses.emplace(d.Name(), m_program.size());
	if (auto* expression = d.ExpressionBody())
	{
		expression->Accept(*this);
	}
	else
	{
		d.BlockBody().Accept(*this);
	}
	if (d.Name() == ast::ENTRY_POINT)
	{
		m_program.emplace_back(vm::op::Halt{});
	}
	else
	{
		m_program.emplace_back(vm::op::Return{});
	}
}

void VmCodegen::Visit(ast::ParameterDeclaration& d) { Slot(d); }

void VmCodegen::Visit(ast::BlockStatement& s)
{
	for (const auto& statement : s.Statements())
	{
		statement->Accept(*this);
		if (m_hasReturned)
		{
			break;
		}
	}
}

void VmCodegen::Visit(ast::ExpressionStatement& s)
{
	s.GetExpression().Accept(*this);
	if (s.GetExpression().ResultType().IsInt())
	{
		m_program.emplace_back(vm::op::Drop{});
	}
}

void VmCodegen::Visit(ast::LiteralExpression& e)
{
	m_program.emplace_back(vm::op::Push{ .value = e.Value() });
}

void VmCodegen::Visit(ast::FunctionCallExpression& e)
{
	for (const auto& argument : e.Arguments())
	{
		argument->Accept(*this);
	}

	const auto& name = e.Function().Name();

	if (name == ast::PRINTLN)
	{
		m_program.emplace_back(vm::op::Println{}, e.Location());
		return;
	}

	if (name == ast::READ)
	{
		m_program.emplace_back(vm::op::Read{}, e.Location());
		return;
	}

	if (name == ast::READINT)
	{
		m_program.emplace_back(vm::op::ReadInt{}, e.Location());
		return;
	}

	for (std::size_t i = e.Function().ParameterCount(); i > 0; --i)
	{
		m_program.emplace_back(vm::op::Store{ .index = m_slots.at(&e.Function().Parameter(i - 1)) });
	}
	const auto instructionIndex = m_program.size();
	m_program.emplace_back(vm::op::Call{ .target = 0 });

	m_pendingCalls.push_back({ .instructionIndex = instructionIndex,
		.functionName = name });
}

void VmCodegen::Visit(ast::BinaryOperationExpression& e)
{
	e.Left().Accept(*this);
	e.Right().Accept(*this);

	switch (e.Operation())
	{
	case ast::BinaryOperation::Add:
		m_program.emplace_back(vm::op::Add{}, e.Location());
		return;
	case ast::BinaryOperation::Subtract:
		m_program.emplace_back(vm::op::Subtract{}, e.Location());
		return;
	case ast::BinaryOperation::Multiply:
		m_program.emplace_back(vm::op::Multiply{}, e.Location());
		return;
	case ast::BinaryOperation::Divide:
		m_program.emplace_back(vm::op::Divide{}, e.Location());
		return;
	case ast::BinaryOperation::Remainder:
		m_program.emplace_back(vm::op::Remainder{}, e.Location());
		return;
	}

	std::unreachable();
}

void VmCodegen::Visit(ast::UnaryMinusExpression& e)
{
	e.Operand().Accept(*this);
	m_program.emplace_back(vm::op::Negate{}, e.Location());
}

std::size_t VmCodegen::Slot(const ast::AbstractVariableDeclaration& variable)
{
	return m_slots.try_emplace(&variable, m_slots.size()).first->second;
}

void VmCodegen::Visit(ast::PropertyStatement& s) { s.Property().Accept(*this); }

void VmCodegen::Visit(ast::PropertyDeclaration& d)
{
	if (d.Initializer() != nullptr)
	{
		d.Initializer()->Accept(*this);
	}
	else
	{
		m_program.emplace_back(vm::op::Push{ .value = 0 });
	}

	m_program.emplace_back(vm::op::Store{ .index = Slot(d) });
}

void VmCodegen::Visit(ast::VariableExpression& e)
{
	m_program.emplace_back(vm::op::Load{ .index = m_slots.at(&e.Variable()) }, e.Location());
}

void VmCodegen::Visit(ast::AssignmentStatement& s)
{
	s.GetExpression().Accept(*this);
	m_program.emplace_back(vm::op::Store{ .index = m_slots.at(&s.GetVariable().Variable()) });
}

void VmCodegen::Visit(ast::ReturnStatement& s)
{
	if (auto* value = s.GetExpression())
	{
		value->Accept(*this);
	}
	m_hasReturned = true;
}

} // namespace codegen
