#pragma once

#include <iosfwd>
#include <string>

namespace types
{
/**
 * Тип данных языка S-lop.
 * На каждый тип данных должен быть ровно один объект этого класса.
 */
class Type
{
	std::string m_name;

public:
	explicit Type(std::string&& name);

	Type(const Type&) = delete;
	Type& operator=(const Type&) = delete;
	Type(Type&&) = delete;
	Type& operator=(Type&&) = delete;
	~Type() = default;

	const std::string& Name() const;

	friend std::ostream& operator<<(std::ostream& os, const Type& type);
};
} // namespace types
