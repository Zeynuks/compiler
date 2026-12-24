#include "ExpressionStatement.h"

#include "../IAstVisitor.h"

namespace ast
{
ExpressionStatement::ExpressionStatement(std::unique_ptr<Expression>&& expression)
	: m_expression(std::move(expression))
{
}

const Expression& ExpressionStatement::GetExpression() const
{
	return *m_expression;
}

Expression& ExpressionStatement::GetExpression()
{
	return *m_expression;
}

void ExpressionStatement::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
