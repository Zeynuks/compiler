#include "ValueType.h"

#include "BuiltinTypes.h"

namespace types
{
ValueType::ValueType(const Type& type)
	: m_type(&type)
{
}

ValueType ValueType::GetUnit()
{
	return ValueType(UNIT_TYPE);
}

ValueType ValueType::GetInt()
{
	return ValueType(INT_TYPE);
}

bool ValueType::IsInt() const
{
	return m_type == &INT_TYPE;
}

const std::string& ValueType::TypeName() const
{
	return m_type->Name();
}

} // namespace types
