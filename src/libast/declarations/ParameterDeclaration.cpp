#include "ParameterDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
ParameterDeclaration::ParameterDeclaration(std::string_view name)
	: AbstractVariableDeclaration(name)
{
}

void ParameterDeclaration::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
