#pragma once

#include <cstddef>

namespace source
{

/**
 * Позиция символа в исходном файле
 */
struct SourceLocation
{
	/**
	 * Номер строки, начинается с 1
	 */
	std::size_t line = 1;

	/**
	 * Номер колонки в символах unicode начинается с 1
	 */
	std::size_t column = 1;

	bool operator==(const SourceLocation&) const = default;
};

} // namespace source
