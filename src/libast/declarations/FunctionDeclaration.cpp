#include "FunctionDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
FunctionDeclaration::FunctionDeclaration(
	std::string_view name,
	std::string_view typeName,
	std::vector<std::unique_ptr<ParameterDeclaration>>&& parameters,
	Body body)
	: AbstractFunctionDeclaration(name)
	, m_typeName(typeName)
	, m_parameters(std::move(parameters))
	, m_body(std::move(body))
{
}

bool FunctionDeclaration::HasTypeName() const
{
	return !m_typeName.empty();
}

const std::string& FunctionDeclaration::TypeName() const
{
	return m_typeName;
}

std::size_t FunctionDeclaration::ParameterCount() const
{
	return m_parameters.size();
}

const AbstractVariableDeclaration& FunctionDeclaration::Parameter(std::size_t index) const
{
	return *m_parameters.at(index);
}

AbstractVariableDeclaration& FunctionDeclaration::Parameter(std::size_t index)
{
	return *m_parameters.at(index);
}

Expression* FunctionDeclaration::ExpressionBody()
{
	auto* expression = std::get_if<std::unique_ptr<Expression>>(&m_body);
	return expression ? expression->get() : nullptr;
}

BlockStatement& FunctionDeclaration::BlockBody()
{
	return *std::get<std::unique_ptr<BlockStatement>>(m_body);
}

void FunctionDeclaration::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
