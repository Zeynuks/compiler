#pragma once
#include <utility>

#include "BlockStatement.h"
#include "Statement.h"

#include "../IAstVisitor.h"
#include "../expressions/Expression.h"
namespace ast
{
class IfStatement final : public Statement
{
	std::unique_ptr<Expression> m_condition;
	std::unique_ptr<BlockStatement> m_thenBlock;
	std::unique_ptr<BlockStatement> m_elseBlock;

public:
	IfStatement(std::unique_ptr<Expression> condition, std::unique_ptr<BlockStatement> thenBlock, std::unique_ptr<BlockStatement> elseBlock)
		: m_condition(std::move(condition))
		, m_thenBlock(std::move(thenBlock))
		, m_elseBlock(std::move(elseBlock))
	{
	}
	Expression& Condition() { return *m_condition; }
	BlockStatement& ThenBlock() { return *m_thenBlock; }
	BlockStatement* ElseBlock() { return m_elseBlock.get(); }
	void Accept(IAstVisitor& visitor) override { visitor.Visit(*this); }
};
} // namespace ast
