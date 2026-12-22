#include "AbstractFunctionDeclaration.h"

namespace ast
{
AbstractFunctionDeclaration::AbstractFunctionDeclaration(std::string_view name)
	: m_name(name)
{
}

const std::string& AbstractFunctionDeclaration::Name() const
{
	return m_name;
}
} // namespace ast
