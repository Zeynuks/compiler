#include "VariableExpression.h"

#include "libast/IAstVisitor.h"

namespace ast
{
VariableExpression::VariableExpression(const std::string_view name)
	: m_name(name)
{
}
const std::string& VariableExpression::Name() const
{
	return m_name;
}
void VariableExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast