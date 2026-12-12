#include "LiteralExpression.h"

#include "../IAstVisitor.h"

namespace ast
{
LiteralExpression::LiteralExpression(LiteralValue value)
	: m_value(value)
{
}

LiteralValue LiteralExpression::Value() const
{
	return m_value;
}

void LiteralExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
