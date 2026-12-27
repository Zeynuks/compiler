#include "AbstractPass.h"

#include "libast/Program.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/ParameterDeclaration.h"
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

namespace semantic
{
AbstractPass::~AbstractPass() = default;
void AbstractPass::Visit(ast::Program& program)
{
	for (auto* declaration : program.Declarations())
	{
		declaration->Accept(*this);
	}
}

void AbstractPass::Visit(ast::FunctionDeclaration& function)
{
	m_function = &function;
	for (std::size_t i = 0; i < function.ParameterCount(); ++i)
	{
		function.Parameter(i).Accept(*this);
	}

	if (auto* body = function.ExpressionBody())
	{
		body->Accept(*this);
	}
	else
	{
		function.BlockBody().Accept(*this);
	}

	m_function = nullptr;
}

void AbstractPass::Visit(ast::BlockStatement& block)
{
	for (const auto& statement : block.Statements())
	{
		statement->Accept(*this);
	}
}

void AbstractPass::Visit(ast::FunctionCallExpression& call)
{
	for (const auto& argument : call.Arguments())
	{
		argument->Accept(*this);
	}
}

void AbstractPass::Visit(ast::BinaryOperationExpression& expression)
{
	expression.Left().Accept(*this);
	expression.Right().Accept(*this);
}

void AbstractPass::Visit(ast::UnaryOperationExpression& expression)
{
	expression.Operand().Accept(*this);
}

void AbstractPass::Visit(ast::PropertyStatement& statement)
{
	statement.Property().Accept(*this);
}

void AbstractPass::Visit(ast::PropertyDeclaration& property)
{
	if (auto* initializer = property.Initializer())
	{
		initializer->Accept(*this);
	}
}

void AbstractPass::Visit(ast::AssignmentStatement& statement)
{
	statement.GetVariable().Accept(*this);
	statement.GetExpression().Accept(*this);
}

void AbstractPass::Visit(ast::ExpressionStatement& statement)
{
	statement.GetExpression().Accept(*this);
}

void AbstractPass::Visit(ast::ReturnStatement& statement)
{
	if (auto* value = statement.GetExpression())
	{
		value->Accept(*this);
	}
}

void AbstractPass::Visit(ast::IfStatement& statement)
{
	statement.Condition().Accept(*this);
	statement.ThenBlock().Accept(*this);
	if (auto* alternative = statement.ElseBlock())
	{
		alternative->Accept(*this);
	}
}

void AbstractPass::Visit(ast::WhileStatement& statement)
{
	statement.Condition().Accept(*this);
	statement.Body().Accept(*this);
}

void AbstractPass::Visit(ast::ForStatement& statement)
{
	statement.Lower().Accept(*this);
	statement.Upper().Accept(*this);
	VisitForBody(statement);
}

void AbstractPass::VisitForBody(ast::ForStatement& statement)
{
	statement.Variable().Accept(*this);
	statement.Body().Accept(*this);
}

void AbstractPass::Visit([[maybe_unused]] ast::BreakStatement& node) {}
void AbstractPass::Visit([[maybe_unused]] ast::ContinueStatement& node) {}
void AbstractPass::Visit([[maybe_unused]] ast::ParameterDeclaration& node) {}
void AbstractPass::Visit([[maybe_unused]] ast::VariableExpression& node) {}
void AbstractPass::Visit([[maybe_unused]] ast::LiteralExpression& node) {}
} // namespace semantic
