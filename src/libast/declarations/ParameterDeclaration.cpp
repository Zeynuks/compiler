#include "ParameterDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
ParameterDeclaration::ParameterDeclaration(std::string_view name, std::string_view typeName)
	: AbstractVariableDeclaration(name)
	, m_typeName(typeName)
{
}

const std::string& ParameterDeclaration::TypeName() const
{
	return m_typeName;
}

types::ValueType ParameterDeclaration::DeclaredType() const
{
	return m_declaredType.Get();
}

void ParameterDeclaration::InitDeclaredType(types::ValueType type)
{
	m_declaredType.Init(type);
}

void ParameterDeclaration::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
