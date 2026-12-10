#include "FunctionCallExpression.h"

#include "../IAstVisitor.h"

namespace ast
{

FunctionCallExpression::FunctionCallExpression(std::string_view name, std::vector<std::unique_ptr<Expression>>&& arguments)
	: m_name(name)
	, m_arguments(std::move(arguments))
{
}

const std::string& FunctionCallExpression::Name() const
{
	return m_name;
}

const std::vector<std::unique_ptr<Expression>>& FunctionCallExpression::Arguments() const
{
	return m_arguments;
}

const AbstractFunctionDeclaration& FunctionCallExpression::Function() const
{
	return m_function.Get();
}

void FunctionCallExpression::InitFunction(const AbstractFunctionDeclaration& function)
{
	m_function.Init(function);
}

void FunctionCallExpression::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}

} // namespace ast
