#include "PropertyDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
PropertyDeclaration::PropertyDeclaration(
	std::string_view name,
	std::string_view typeName,
	bool isMutable,
	std::unique_ptr<Expression>&& initializer)
	: AbstractVariableDeclaration(name)
	, m_typeName(typeName)
	, m_mutable(isMutable)
	, m_initializer(std::move(initializer))
{
}

const std::string& PropertyDeclaration::TypeName() const
{
	return m_typeName;
}

bool PropertyDeclaration::IsMutable() const
{
	return m_mutable;
}

Expression* PropertyDeclaration::Initializer()
{
	return m_initializer.get();
}

void PropertyDeclaration::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
