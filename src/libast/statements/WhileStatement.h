#pragma once
#include <utility>

#include "BlockStatement.h"
#include "Statement.h"

#include "../IAstVisitor.h"
#include "../expressions/Expression.h"
namespace ast
{
class WhileStatement final : public Statement
{
	std::unique_ptr<Expression> m_condition;
	std::unique_ptr<BlockStatement> m_body;

public:
	WhileStatement(std::unique_ptr<Expression> condition, std::unique_ptr<BlockStatement> body)
		: m_condition(std::move(condition))
		, m_body(std::move(body))
	{
	}
	Expression& Condition() { return *m_condition; }
	BlockStatement& Body() { return *m_body; }
	void Accept(IAstVisitor& visitor) override { visitor.Visit(*this); }
};
} // namespace ast
