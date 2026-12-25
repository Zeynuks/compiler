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

ValueType ValueType::GetDouble()
{
	return ValueType(DOUBLE_TYPE);
}

ValueType ValueType::GetBoolean()
{
	return ValueType(BOOLEAN_TYPE);
}

bool ValueType::IsUnit() const
{
	return m_type == &UNIT_TYPE;
}

bool ValueType::IsInt() const
{
	return m_type == &INT_TYPE;
}

bool ValueType::IsDouble() const
{
	return m_type == &DOUBLE_TYPE;
}

bool ValueType::IsBoolean() const
{
	return m_type == &BOOLEAN_TYPE;
}

bool ValueType::IsSameAs(ValueType other) const
{
	return m_type == other.m_type;
}

const std::string& ValueType::TypeName() const
{
	return m_type->Name();
}

} // namespace types
