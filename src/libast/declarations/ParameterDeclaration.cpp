#include "ParameterDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
ParameterDeclaration::ParameterDeclaration(std::string_view name, types::ValueType type)
	: AbstractVariableDeclaration(name)
{
	InitResultType(type);
}

void ParameterDeclaration::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
