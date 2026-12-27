#pragma once

#include <cstdint>

namespace ast
{
enum class UnaryOperation : std::uint8_t
{
	/**
	 * Унарный плюс.
	 */
	Plus,

	/**
	 * Унарный минус.
	 */
	Minus,

	/**
	 * Логическое "НЕ".
	 */
	Not,
};
} // namespace ast
