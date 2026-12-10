#include "AbstractVariableDeclaration.h"

namespace ast
{
AbstractVariableDeclaration::AbstractVariableDeclaration(std::string_view name)
	: m_name(name)
{
}

const std::string& AbstractVariableDeclaration::Name() const
{
	return m_name;
}
} // namespace ast
