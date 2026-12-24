#include "Type.h"

#include <ostream>

namespace types
{

Type::Type(std::string&& name)
	: m_name(std::move(name))
{
}

const std::string& Type::Name() const
{
	return m_name;
}

std::ostream& operator<<(std::ostream& os, const Type& type)
{
	os << type.m_name;
	return os;
}

} // namespace types
