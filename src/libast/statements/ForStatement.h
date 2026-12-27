#pragma once
#include <utility>

#include "BlockStatement.h"
#include "Statement.h"

#include "../IAstVisitor.h"
#include "../declarations/PropertyDeclaration.h"
#include "../expressions/Expression.h"
namespace ast
{
class ForStatement final : public Statement
{
	std::unique_ptr<PropertyDeclaration> m_variable;
	std::unique_ptr<Expression> m_lower;
	std::unique_ptr<Expression> m_upper;
	bool m_inclusive;
	std::unique_ptr<BlockStatement> m_body;

public:
	ForStatement(std::unique_ptr<PropertyDeclaration> variable, std::unique_ptr<Expression> lower, std::unique_ptr<Expression> upper, bool inclusive, std::unique_ptr<BlockStatement> body)
		: m_variable(std::move(variable))
		, m_lower(std::move(lower))
		, m_upper(std::move(upper))
		, m_inclusive(inclusive)
		, m_body(std::move(body))
	{
	}
	PropertyDeclaration& Variable() { return *m_variable; }
	Expression& Lower() { return *m_lower; }
	Expression& Upper() { return *m_upper; }
	bool Inclusive() const { return m_inclusive; }
	BlockStatement& Body() { return *m_body; }
	void Accept(IAstVisitor& visitor) override { visitor.Visit(*this); }
};
} // namespace ast
