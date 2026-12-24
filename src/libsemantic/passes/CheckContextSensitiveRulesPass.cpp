#include "CheckContextSensitiveRulesPass.h"

#include <format>
#include <stdexcept>

#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/BreakStatement.h"
#include "libast/statements/ContinueStatement.h"
#include "libast/statements/ForStatement.h"
#include "libast/statements/IfStatement.h"
#include "libast/statements/ReturnStatement.h"
#include "libast/statements/WhileStatement.h"

namespace semantic
{
void CheckContextSensitiveRulesPass::Visit(ast::FunctionDeclaration& function)
{
	m_returns = false;
	AbstractPass::Visit(function);
	if (function.ExpressionBody() == nullptr && !function.ResultType().IsUnit() && !m_returns)
	{
		throw std::runtime_error(std::format("Missing return value for '{}'", function.Name()));
	}
}

void CheckContextSensitiveRulesPass::Visit(ast::BlockStatement& block)
{
	bool returns = false;
	for (const auto& statement : block.Statements())
	{
		m_returns = false;
		statement->Accept(*this);
		returns = returns || m_returns;
	}
	m_returns = returns;
}

void CheckContextSensitiveRulesPass::Visit([[maybe_unused]] ast::ReturnStatement& node)
{
	m_returns = true;
}

void CheckContextSensitiveRulesPass::Visit(ast::IfStatement& statement)
{
	statement.ThenBlock().Accept(*this);
	const bool thenReturns = m_returns;
	auto* alternative = statement.ElseBlock();
	if (alternative != nullptr)
	{
		alternative->Accept(*this);
	}

	m_returns = thenReturns && alternative != nullptr && m_returns;
}

void CheckContextSensitiveRulesPass::Visit(ast::WhileStatement& statement)
{
	++m_loopDepth;
	AbstractPass::Visit(statement);
	--m_loopDepth;
	m_returns = false;
}

void CheckContextSensitiveRulesPass::Visit(ast::ForStatement& statement)
{
	++m_loopDepth;
	AbstractPass::Visit(statement);
	--m_loopDepth;
	m_returns = false;
}

void CheckContextSensitiveRulesPass::Visit([[maybe_unused]] ast::BreakStatement& node)
{
	if (m_loopDepth == 0)
	{
		throw std::runtime_error("break outside loop");
	}
}

void CheckContextSensitiveRulesPass::Visit([[maybe_unused]] ast::ContinueStatement& node)
{
	if (m_loopDepth == 0)
	{
		throw std::runtime_error("continue outside loop");
	}
}
} // namespace semantic
