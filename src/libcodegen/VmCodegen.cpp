#include "VmCodegen.h"

#include <stdexcept>
#include <utility>

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryOperationExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/BreakStatement.h"
#include "libast/statements/ContinueStatement.h"
#include "libast/statements/ExpressionStatement.h"
#include "libast/statements/ForStatement.h"
#include "libast/statements/IfStatement.h"
#include "libast/statements/PropertyStatement.h"
#include "libast/statements/ReturnStatement.h"
#include "libast/statements/WhileStatement.h"

namespace codegen
{

std::vector<vm::Instruction> VmCodegen::Generate(ast::Program& program)
{
	m_program.clear();
	m_slots.clear();
	m_functionAddresses.clear();
	m_pendingCalls.clear();
	m_loops.clear();

	program.Accept(*this);
	return std::move(m_program);
}

void VmCodegen::Visit(ast::Program& p)
{
	if (!p.Globals().empty())
	{
		m_program.emplace_back(vm::op::ReserveGlobals{ p.Globals().size() });
	}
	for (const auto& global : p.Globals())
	{
		m_slots.emplace(global.get(), Slot{ m_slots.size(), false });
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
	m_terminated = false;
	m_inMain = d.Name() == ast::ENTRY_POINT;
	m_nextLocal = 0;
	m_functionAddresses.emplace(d.Name(), m_program.size());
	for (std::size_t i = d.ParameterCount(); i > 0; --i)
	{
		d.Parameter(i - 1).Accept(*this);
	}
	if (auto* expression = d.ExpressionBody(); expression != nullptr)
	{
		expression->Accept(*this);
	}
	else
	{
		d.BlockBody().Accept(*this);
	}
	if (!m_terminated)
	{
		EmitReturn();
	}
}

void VmCodegen::EmitReturn()
{
	m_terminated = true;
	if (m_inMain)
	{
		m_program.emplace_back(vm::op::Halt{});
	}
	else
	{
		m_program.emplace_back(vm::op::Return{});
	}
}

void VmCodegen::Visit(ast::ParameterDeclaration& d)
{
	m_slots.emplace(&d, Slot{ m_nextLocal, true });
	m_program.emplace_back(vm::op::Store{ m_nextLocal++, true });
}

void VmCodegen::Visit(ast::BlockStatement& s)
{
	for (const auto& statement : s.Statements())
	{
		statement->Accept(*this);
		if (m_terminated)
		{
			break;
		}
	}
}

void VmCodegen::Visit(ast::ExpressionStatement& s)
{
	s.GetExpression().Accept(*this);
	if (!s.GetExpression().ResultType().IsUnit())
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

	if (name == ast::READDOUBLE)
	{
		m_program.emplace_back(vm::op::ReadDouble{}, e.Location());
		return;
	}

	if (name == ast::TOINT)
	{
		m_program.emplace_back(vm::op::ToInt{}, e.Location());
		return;
	}

	if (name == ast::TODOUBLE)
	{
		m_program.emplace_back(vm::op::ToDouble{}, e.Location());
		return;
	}

	const auto instructionIndex = m_program.size();
	m_program.emplace_back(vm::op::Call{ .target = 0 });

	m_pendingCalls.push_back({ .instructionIndex = instructionIndex,
		.functionName = name });
}

void VmCodegen::Visit(ast::BinaryOperationExpression& e)
{
	if (e.Operation() == ast::BinaryOperation::And || e.Operation() == ast::BinaryOperation::Or)
	{
		EmitLogical(e);
		return;
	}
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
	case ast::BinaryOperation::Equal:
		m_program.emplace_back(vm::op::Equal{}, e.Location());
		return;
	case ast::BinaryOperation::NotEqual:
		m_program.emplace_back(vm::op::NotEqual{}, e.Location());
		return;
	case ast::BinaryOperation::LessThan:
		m_program.emplace_back(vm::op::Less{}, e.Location());
		return;
	case ast::BinaryOperation::LessThanOrEqual:
		m_program.emplace_back(vm::op::LessEqual{}, e.Location());
		return;
	case ast::BinaryOperation::GreaterThan:
		m_program.emplace_back(vm::op::Greater{}, e.Location());
		return;
	case ast::BinaryOperation::GreaterThanOrEqual:
		m_program.emplace_back(vm::op::GreaterEqual{}, e.Location());
		return;
	case ast::BinaryOperation::And:
	case ast::BinaryOperation::Or:
		std::unreachable();
	}

	std::unreachable();
}

void VmCodegen::Visit(ast::UnaryOperationExpression& e)
{
	e.Operand().Accept(*this);
	if (e.Operation() == ast::UnaryOperation::Minus)
	{
		m_program.emplace_back(vm::op::Negate{}, e.Location());
	}
	else if (e.Operation() == ast::UnaryOperation::Not)
	{
		m_program.emplace_back(vm::op::Not{}, e.Location());
	}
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
		vm::Value value = 0;
		if (d.ResultType().IsDouble())
		{
			value = 0.0;
		}
		else if (d.ResultType().IsBoolean())
		{
			value = false;
		}
		m_program.emplace_back(vm::op::Push{ value });
	}

	if (!m_slots.contains(&d))
	{
		m_slots.emplace(&d, Slot{ m_nextLocal++, true });
	}
	const auto slot = m_slots.at(&d);
	m_program.emplace_back(vm::op::Store{ slot.index, slot.local });
}

void VmCodegen::Visit(ast::VariableExpression& e)
{
	const auto slot = m_slots.at(&e.Variable());
	m_program.emplace_back(vm::op::Load{ slot.index, slot.local }, e.Location());
}

void VmCodegen::Visit(ast::AssignmentStatement& s)
{
	s.GetExpression().Accept(*this);
	const auto slot = m_slots.at(&s.GetVariable().Variable());
	m_program.emplace_back(vm::op::Store{ slot.index, slot.local });
}

void VmCodegen::Visit(ast::ReturnStatement& s)
{
	if (auto* value = s.GetExpression(); value != nullptr)
	{
		value->Accept(*this);
	}
	EmitReturn();
}

std::size_t VmCodegen::EmitJump()
{
	m_program.emplace_back(vm::op::Jump{});
	return m_program.size() - 1;
}

std::size_t VmCodegen::EmitJumpIfFalse()
{
	m_program.emplace_back(vm::op::JumpIfFalse{});
	return m_program.size() - 1;
}

void VmCodegen::Bind(std::size_t jump)
{
	auto& operation = m_program.at(jump).operation;
	if (auto* branch = std::get_if<vm::op::JumpIfFalse>(&operation); branch != nullptr)
	{
		branch->target = m_program.size();
	}
	else
	{
		std::get<vm::op::Jump>(operation).target = m_program.size();
	}
}

void VmCodegen::EmitLogical(ast::BinaryOperationExpression& expression)
{
	expression.Left().Accept(*this);
	const bool isOr = expression.Operation() == ast::BinaryOperation::Or;
	if (isOr)
	{
		m_program.emplace_back(vm::op::Not{});
	}
	const auto shortcut = EmitJumpIfFalse();
	expression.Right().Accept(*this);
	const auto end = EmitJump();
	Bind(shortcut);
	m_program.emplace_back(vm::op::Push{ isOr });
	Bind(end);
}

void VmCodegen::Visit(ast::IfStatement& s)
{
	s.Condition().Accept(*this);
	const auto alternative = EmitJumpIfFalse();
	s.ThenBlock().Accept(*this);
	const bool thenTerminated = m_terminated;
	m_terminated = false;
	if (s.ElseBlock() == nullptr)
	{
		Bind(alternative);
		return;
	}

	if (thenTerminated)
	{
		Bind(alternative);
		s.ElseBlock()->Accept(*this);
		return;
	}
	const auto end = EmitJump();
	Bind(alternative);
	s.ElseBlock()->Accept(*this);
	Bind(end);
	m_terminated = false;
}

void VmCodegen::Visit([[maybe_unused]] ast::BreakStatement& s)
{
	m_loops.back().breaks.push_back(EmitJump());
	m_terminated = true;
}

void VmCodegen::Visit([[maybe_unused]] ast::ContinueStatement& s)
{
	m_loops.back().continues.push_back(EmitJump());
	m_terminated = true;
}

void VmCodegen::EndLoop(std::size_t continueTarget)
{
	for (const auto jump : m_loops.back().continues)
	{
		std::get<vm::op::Jump>(m_program[jump].operation).target = continueTarget;
	}
	for (const auto jump : m_loops.back().breaks)
	{
		Bind(jump);
	}
	m_loops.pop_back();
	m_terminated = false;
}

void VmCodegen::Visit(ast::WhileStatement& s)
{
	const auto condition = m_program.size();
	s.Condition().Accept(*this);
	m_loops.emplace_back().breaks.push_back(EmitJumpIfFalse());
	s.Body().Accept(*this);
	if (!m_terminated)
	{
		m_program.emplace_back(vm::op::Jump{ condition });
	}
	EndLoop(condition);
}

void VmCodegen::Visit(ast::ForStatement& s)
{
	const auto counter = m_nextLocal++;
	const auto limit = m_nextLocal++;
	m_slots.emplace(&s.Variable(), Slot{ counter, true });
	s.Lower().Accept(*this);
	m_program.emplace_back(vm::op::Store{ counter, true });
	s.Upper().Accept(*this);
	m_program.emplace_back(vm::op::Store{ limit, true });

	m_program.emplace_back(vm::op::Load{ counter, true });
	m_program.emplace_back(vm::op::Load{ limit, true });
	if (s.Inclusive())
	{
		m_program.emplace_back(vm::op::LessEqual{});
	}
	else
	{
		m_program.emplace_back(vm::op::Less{});
	}
	m_loops.emplace_back().breaks.push_back(EmitJumpIfFalse());
	if (!s.Inclusive())
	{
		m_program.emplace_back(vm::op::Load{ limit, true });
		m_program.emplace_back(vm::op::Push{ 1 });
		m_program.emplace_back(vm::op::Subtract{});
		m_program.emplace_back(vm::op::Store{ limit, true });
	}
	const auto body = m_program.size();
	s.Body().Accept(*this);
	const auto step = m_program.size();
	if (!m_terminated || !m_loops.back().continues.empty())
	{
		m_program.emplace_back(vm::op::Load{ counter, true });
		m_program.emplace_back(vm::op::Load{ limit, true });
		m_program.emplace_back(vm::op::Less{});
		m_loops.back().breaks.push_back(EmitJumpIfFalse());
		m_program.emplace_back(vm::op::Load{ counter, true });
		m_program.emplace_back(vm::op::Push{ 1 });
		m_program.emplace_back(vm::op::Add{});
		m_program.emplace_back(vm::op::Store{ counter, true });
		m_program.emplace_back(vm::op::Jump{ body });
	}
	EndLoop(step);
}

} // namespace codegen
