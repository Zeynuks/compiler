#include "BinaryOperationExpression.h"

#include "../IAstVisitor.h"

namespace ast
{
BinaryOperationExpression::BinaryOperationExpression(
	std::unique_ptr<Expression>&& left,
	BinaryOperation operation,
	std::unique_ptr<Expression>&& right)
	: m_left(std::move(left))
	, m_operation(operation)
	, m_right(std::move(right))
{
}

const Expression& BinaryOperationExpression::Left() const
{
	return *m_left;
}

Expression& BinaryOperationExpression::Left()
{
	return *m_left;
}

BinaryOperation BinaryOperationExpression::Operation() const
{
	return m_operation;
}

const Expression& BinaryOperationExpression::Right() const
{
	return *m_right;
}

Expression& BinaryOperationExpression::Right()
{
	return *m_right;
}

void BinaryOperationExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
