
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
#include "libast/statements/ReturnStatement.h"

namespace codegen
{

std::vector<vm::Instruction> VmCodegen::Generate(ast::Program& program)
{
	m_program.clear();
	m_globalVariableIndices.clear();
	m_localVariableIndices.clear();
	m_functionParameterIndices.clear();
	m_functionAddresses.clear();
	m_pendingCalls.clear();

	m_nextVariableIndex = 0;
	m_mainJumpIndex = 0;
	m_inFunction = false;
	m_currentFunction.clear();

	program.Accept(*this);
	return std::move(m_program);
}

void VmCodegen::Visit(ast::Program& p)
{
	for (const auto& declaration : p.Declarations())
	{
		if (auto* property = dynamic_cast<ast::PropertyDeclaration*>(declaration.get()))
		{
			const auto index = m_nextVariableIndex++;
			m_globalVariableIndices.emplace(property->Name(), index);
		}
	}

	for (const auto& declaration : p.Declarations())
	{
		if (auto* function = dynamic_cast<ast::FunctionDeclaration*>(declaration.get()))
		{
			auto& indices = m_functionParameterIndices[function->Name()];

			for (std::size_t i = 0; i < function->ParameterCount(); ++i)
			{
				indices.push_back(m_nextVariableIndex++);
			}
		}
	}

	for (const auto& declaration : p.Declarations())
	{
		if (dynamic_cast<ast::PropertyDeclaration*>(declaration.get()) != nullptr)
		{
			declaration->Accept(*this);
		}
	}

	m_mainJumpIndex = m_program.size();
	m_program.emplace_back(vm::op::Jump{ .target = 0 });

	for (const auto& declaration : p.Declarations())
	{
		if (dynamic_cast<ast::FunctionDeclaration*>(declaration.get()) != nullptr)
		{
			declaration->Accept(*this);
		}
	}

	const auto mainIt = m_functionAddresses.find(ast::ENTRY_POINT);
	if (mainIt == m_functionAddresses.end())
	{
		throw std::logic_error("Function 'main' not found in VM codegen");
	}

	std::get<vm::op::Jump>(m_program[m_mainJumpIndex].operation).target = mainIt->second;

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
	m_inFunction = true;
	m_needsImplicitReturn = true;
	m_currentFunction = d.Name();
	m_localVariableIndices.clear();

	m_functionAddresses.emplace(d.Name(), m_program.size());

	for (std::size_t i = 0; i < d.ParameterCount(); ++i)
	{
		d.Parameter(i).Accept(*this);
	}

	d.Body().Accept(*this);

	if (d.Name() == ast::ENTRY_POINT)
	{
		m_program.emplace_back(vm::op::Halt{});
	}
	else if (m_needsImplicitReturn)
	{
		m_program.emplace_back(vm::op::Return{});
	}

	m_localVariableIndices.clear();
	m_currentFunction.clear();
	m_inFunction = false;
}

void VmCodegen::Visit(ast::ParameterDeclaration& d)
{
	const auto& indices = m_functionParameterIndices.at(m_currentFunction);
	const auto index = m_localVariableIndices.size();
	m_localVariableIndices.emplace(d.Name(), indices.at(index));
}

void VmCodegen::Visit(ast::BlockStatement& s)
{
	for (const auto& statement : s.Statements())
	{
		statement->Accept(*this);
		const auto* expression = dynamic_cast<const ast::ExpressionStatement*>(statement.get());
		if (expression != nullptr && expression->GetExpression().ResultType().IsInt())
		{
			m_program.emplace_back(vm::op::Drop{});
		}
	}
}

void VmCodegen::Visit(ast::ExpressionStatement& s)
{
	s.GetExpression().Accept(*this);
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

	const auto parameterIt = m_functionParameterIndices.find(name);
	if (parameterIt == m_functionParameterIndices.end())
	{
		throw std::logic_error("Unknown function '" + name + "' in VM codegen");
	}

	const auto& parameterIndices = parameterIt->second;

	if (parameterIndices.size() != e.Arguments().size())
	{
		throw std::logic_error("Invalid argument count for function '" + name + "'");
	}

	for (std::size_t i = parameterIndices.size(); i > 0; --i)
	{
		m_program.emplace_back(vm::op::Store{
			.index = parameterIndices[i - 1] });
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

void VmCodegen::Visit(ast::PropertyDeclaration& d)
{
	std::size_t index = 0;

	if (m_inFunction)
	{
		index = m_nextVariableIndex++;
	}
	else
	{
		const auto it = m_globalVariableIndices.find(d.Name());
		if (it == m_globalVariableIndices.end())
		{
			throw std::logic_error("Unknown global variable '" + d.Name() + "'");
		}

		index = it->second;
	}

	if (d.Initializer() != nullptr)
	{
		d.Initializer()->Accept(*this);
	}
	else
	{
		m_program.emplace_back(vm::op::Push{ .value = 0 });
	}

	if (m_inFunction)
	{
		m_localVariableIndices.emplace(d.Name(), index);
	}
	m_program.emplace_back(vm::op::Store{ .index = index });
}

void VmCodegen::Visit(ast::VariableExpression& e)
{
	if (const auto it = m_localVariableIndices.find(e.Name());
		it != m_localVariableIndices.end())
	{
		m_program.emplace_back(vm::op::Load{ .index = it->second }, e.Location());
		return;
	}

	if (const auto it = m_globalVariableIndices.find(e.Name());
		it != m_globalVariableIndices.end())
	{
		m_program.emplace_back(vm::op::Load{ .index = it->second }, e.Location());
		return;
	}

	throw std::logic_error("Unknown variable '" + e.Name() + "' in VM codegen");
}

void VmCodegen::Visit(ast::AssignmentStatement& s)
{
	const auto& name = s.GetVariable().Name();

	if (const auto it = m_localVariableIndices.find(name);
		it != m_localVariableIndices.end())
	{
		s.GetExpression().Accept(*this);
		m_program.emplace_back(vm::op::Store{ .index = it->second });
		return;
	}

	if (const auto it = m_globalVariableIndices.find(name);
		it != m_globalVariableIndices.end())
	{
		s.GetExpression().Accept(*this);
		m_program.emplace_back(vm::op::Store{ .index = it->second });
		return;
	}

	throw std::logic_error("Unknown variable '" + name + "' in VM codegen");
}

void VmCodegen::Visit(ast::ReturnStatement& s)
{
	m_needsImplicitReturn = false;
	if (s.GetExpression() != nullptr)
	{
		s.GetExpression()->Accept(*this);
	}

	if (m_currentFunction == ast::ENTRY_POINT)
	{
		m_program.emplace_back(vm::op::Halt{});
	}
	else
	{
		m_program.emplace_back(vm::op::Return{});
	}
}

} // namespace codegen
