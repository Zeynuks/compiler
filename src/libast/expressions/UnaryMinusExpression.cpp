#include "UnaryMinusExpression.h"

#include "../IAstVisitor.h"

namespace ast
{
UnaryMinusExpression::UnaryMinusExpression(std::unique_ptr<Expression>&& operand)
	: m_operand(std::move(operand))
{
}

const Expression& UnaryMinusExpression::Operand() const
{
	return *m_operand;
}

Expression& UnaryMinusExpression::Operand()
{
	return *m_operand;
}

void UnaryMinusExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
