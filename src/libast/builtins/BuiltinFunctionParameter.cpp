#include "BuiltinFunctionParameter.h"

#include <stdexcept>

namespace ast
{
BuiltinFunctionParameter::BuiltinFunctionParameter(std::string_view name, types::ValueType type)
	: AbstractVariableDeclaration(name)
{
	InitResultType(type);
}

void BuiltinFunctionParameter::Accept([[maybe_unused]] IAstVisitor& visitor)
{
	throw std::logic_error("builtin function cannot be visited");
}
} // namespace ast
