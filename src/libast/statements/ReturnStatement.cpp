#include "ReturnStatement.h"

#include "libast/IAstVisitor.h"

namespace ast
{
ReturnStatement::ReturnStatement(std::unique_ptr<Expression> expression)
	: m_expression(std::move(expression))
{
}

const Expression* ReturnStatement::GetExpression() const
{
	return m_expression.get();
}

Expression* ReturnStatement::GetExpression()
{
	return m_expression.get();
}

void ReturnStatement::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast