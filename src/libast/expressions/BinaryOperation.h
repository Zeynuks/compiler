#pragma once

#include <cstdint>
#include <format>
#include <iosfwd>
#include <string_view>

namespace ast
{
enum class BinaryOperation : std::uint8_t
{
	/**
	 * Сложение чисел.
	 */
	Add,

	/**
	 * Вычитание чисел.
	 */
	Subtract,

	/**
	 * Умножение чисел.
	 */
	Multiply,

	/**
	 * Деление чисел.
	 */
	Divide,

	/**
	 * Остаток от деления чисел.
	 */
	Remainder,

	/**
	 * Оператор сравнения "равно".
	 */
	Equal,

	/**
	 * Оператор сравнения "не равно".
	 */
	NotEqual,

	/**
	 * Оператор сравнения "меньше".
	 */
	LessThan,

	/**
	 * Оператор сравнения "меньше или равно".
	 */
	LessThanOrEqual,

	/**
	 * Оператор сравнения "больше".
	 */
	GreaterThan,

	/**
	 * Оператор сравнения "больше или равно".
	 */
	GreaterThanOrEqual,

	/**
	 * Логическое "И".
	 */
	And,

	/**
	 * Логическое "ИЛИ".
	 */
	Or,
};

std::string_view BinaryOperationName(BinaryOperation operation);

/*
 * Поддержка вывода в std::ostream.
 */
std::ostream& operator<<(std::ostream& os, BinaryOperation type);

} // namespace ast

/*
 * Поддержка std::format(...).
 */
template <>
struct std::formatter<ast::BinaryOperation> : std::formatter<string_view>
{
	auto format(const ast::BinaryOperation& t, std::format_context& ctx) const
	{
		const std::string_view name = ast::BinaryOperationName(t);
		return std::formatter<std::string_view>::format(name, ctx);
	}
};
