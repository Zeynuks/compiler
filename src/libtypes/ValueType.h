#pragma once

#include <format>

#include "Type.h"

namespace types
{

class ValueType
{
	const Type* m_type;

public:
	explicit ValueType(const Type& type);

	static ValueType GetUnit();
	static ValueType GetInt();
	static ValueType GetDouble();
	static ValueType GetBoolean();

	bool IsUnit() const;
	bool IsInt() const;
	bool IsDouble() const;
	bool IsBoolean() const;

	bool IsSameAs(ValueType other) const;

	const std::string& TypeName() const;
};

} // namespace types

/**
 * Поддержка std::format(...).
 */
template <>
struct std::formatter<types::ValueType> : std::formatter<string_view>
{
	auto format(const types::ValueType& value, std::format_context& ctx) const
	{
		const std::string_view name = value.TypeName();
		return std::formatter<std::string_view>::format(name, ctx);
	}
};
