#include "BuiltinFunction.h"

#include <stdexcept>
#include <utility>

namespace ast
{
BuiltinFunction::BuiltinFunction(std::string_view name, std::vector<BuiltinFunctionParameter>&& parameters, types::ValueType resultType)
	: AbstractFunctionDeclaration(name)
	, m_parameters(std::move(parameters))
{
	InitResultType(resultType);
}

std::size_t BuiltinFunction::ParameterCount() const
{
	return m_parameters.size();
}

const AbstractVariableDeclaration& BuiltinFunction::Parameter(std::size_t index) const
{
	return m_parameters.at(index);
}

void BuiltinFunction::Accept([[maybe_unused]] IAstVisitor& visitor)
{
	throw std::logic_error("builtin function cannot be visited");
}
} // namespace ast
