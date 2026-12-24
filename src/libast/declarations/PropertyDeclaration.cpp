#include "PropertyDeclaration.h"

#include "../IAstVisitor.h"

namespace ast
{
PropertyDeclaration::PropertyDeclaration(
	std::string_view name,
	types::ValueType type,
	bool isMutable,
	std::unique_ptr<Expression>&& initializer)
	: AbstractVariableDeclaration(name)
	, m_mutable(isMutable)
	, m_initializer(std::move(initializer))
{
	InitResultType(type);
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
