#include "UnaryOperationExpression.h"

#include "../IAstVisitor.h"

namespace ast
{
UnaryOperationExpression::UnaryOperationExpression(UnaryOperation operation, std::unique_ptr<Expression>&& operand)
	: m_operation(operation)
	, m_operand(std::move(operand))
{
}

const Expression& UnaryOperationExpression::Operand() const
{
	return *m_operand;
}

Expression& UnaryOperationExpression::Operand()
{
	return *m_operand;
}

void UnaryOperationExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
