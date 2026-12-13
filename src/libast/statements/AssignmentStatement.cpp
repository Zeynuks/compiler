#include "AssignmentStatement.h"

#include "libast/IAstVisitor.h"

namespace ast
{
AssignmentStatement::AssignmentStatement(
	std::unique_ptr<VariableExpression>&& variable,
	std::unique_ptr<Expression>&& expression)
	: m_variable(std::move(variable))
	, m_expression(std::move(expression))
{
}

const VariableExpression& AssignmentStatement::GetVariable() const
{
	return *m_variable;
}

Expression& AssignmentStatement::GetExpression()
{
	return *m_expression;
}

void AssignmentStatement::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast