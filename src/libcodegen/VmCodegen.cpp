#include "VmCodegen.h"

#include <stdexcept>
#include <utility>

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/ParameterDeclaration.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryMinusExpression.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/ExpressionStatement.h"

namespace codegen
{

std::vector<vm::Instruction> VmCodegen::Generate(ast::Program& program)
{
	m_program.clear();
	program.Accept(*this);
	return std::move(m_program);
}

// Объявления верхнего уровня выполняются по порядку, затем программа останавливается.
void VmCodegen::Visit(ast::Program& p)
{
	for (const auto& declaration : p.Declarations())
	{
		declaration->Accept(*this);
	}
	m_program.emplace_back(vm::op::Halt{});
}

// Выполнение начинается с тела функции main.
void VmCodegen::Visit(ast::FunctionDeclaration& d)
{
	d.Body().Accept(*this);
}

void VmCodegen::Visit(ast::ParameterDeclaration& /*d*/)
{
	throw std::logic_error("Function parameters are not supported by VM codegen");
}

void VmCodegen::Visit(ast::BlockStatement& s)
{
	for (const auto& statement : s.Statements())
	{
		statement->Accept(*this);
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

// Аргументы вычисляются слева направо, затем выполняется инструкция встроенной функции.
void VmCodegen::Visit(ast::FunctionCallExpression& e)
{
	for (const auto& argument : e.Arguments())
	{
		argument->Accept(*this);
	}

	if (e.Function().Name() == ast::PRINTLN)
	{
		m_program.emplace_back(vm::op::Println{});
	}
	else if (e.Function().Name() == ast::READ)
	{
		m_program.emplace_back(vm::op::Read{});
	}
	else
	{
		throw std::logic_error("Unknown function '" + e.Function().Name() + "' in VM codegen");
	}
}

void VmCodegen::Visit(ast::BinaryOperationExpression& e)
{
	e.Left().Accept(*this);
	e.Right().Accept(*this);

	switch (e.Operation())
	{
	case ast::BinaryOperation::Add:
		m_program.emplace_back(vm::op::Add{});
		return;
	case ast::BinaryOperation::Subtract:
		m_program.emplace_back(vm::op::Subtract{});
		return;
	case ast::BinaryOperation::Multiply:
		m_program.emplace_back(vm::op::Multiply{});
		return;
	case ast::BinaryOperation::Divide:
		m_program.emplace_back(vm::op::Divide{});
		return;
	case ast::BinaryOperation::Remainder:
		m_program.emplace_back(vm::op::Remainder{});
		return;
	}
	std::unreachable();
}

void VmCodegen::Visit(ast::UnaryMinusExpression& e)
{
	e.Operand().Accept(*this);
	m_program.emplace_back(vm::op::Negate{});
}

} // namespace codegen
