#pragma once

#include <concepts>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

#include "common/SourceLocation.h"

namespace vm
{
using Value = std::variant<std::int32_t, double, bool>;
namespace op
{
struct Halt
{
};

struct Push
{
	Value value;
};

struct Negate
{
};

struct Drop
{
};

struct Println
{
};

struct Read
{
};

struct ReserveGlobals
{
	std::size_t count;
};

struct Load
{
	std::size_t index = 0;
	bool local = false;
};

struct Store
{
	std::size_t index;
	bool local = false;
};

struct JumpIfFalse
{
	std::size_t target;
};

struct Jump
{
	std::size_t target;
};

struct Call
{
	std::size_t target;
};

struct Return
{
};

struct Not
{
};

struct ReadDouble
{
};

struct ToInt
{
};

struct ToDouble
{
};

struct ReadInt
{
};

struct AddStrategy
{
	template <typename T>
	static T Apply(const T left, const T right) { return left + right; }
};

struct SubtractStrategy
{
	template <typename T>
	static T Apply(const T left, const T right) { return left - right; }
};

struct MultiplyStrategy
{
	template <typename T>
	static T Apply(const T left, const T right) { return left * right; }
};

template <typename T>
void RequireNonzeroDivisor(const T divisor)
{
	if (divisor == 0)
	{
		throw std::runtime_error("Division by zero");
	}
}

struct DivideStrategy
{
	template <typename T>
	static T Apply(const T left, const T right)
	{
		RequireNonzeroDivisor(right);
		return left / right;
	}
};

struct RemainderStrategy
{
	static std::int64_t Apply(const std::int64_t left, const std::int64_t right)
	{
		RequireNonzeroDivisor(right);
		return left % right;
	}
};

template <class Strategy>
struct Binary
{
};

using Add = Binary<AddStrategy>;
using Subtract = Binary<SubtractStrategy>;
using Multiply = Binary<MultiplyStrategy>;
using Divide = Binary<DivideStrategy>;
using Remainder = Binary<RemainderStrategy>;
template <class Predicate>
struct Compare
{
};
using Equal = Compare<std::equal_to<>>;
using NotEqual = Compare<std::not_equal_to<>>;
using Less = Compare<std::less<>>;
using LessEqual = Compare<std::less_equal<>>;
using Greater = Compare<std::greater<>>;
using GreaterEqual = Compare<std::greater_equal<>>;
} // namespace op

using Operation = std::variant<
	op::Halt,
	op::Push,
	op::ReserveGlobals,
	op::Load,
	op::Store,
	op::Add,
	op::Subtract,
	op::Multiply,
	op::Divide,
	op::Remainder,
	op::Negate,
	op::Drop,
	op::Println,
	op::Read,
	op::Jump,
	op::Call,
	op::Return,
	op::Not,
	op::ReadDouble,
	op::ToInt,
	op::ToDouble,
	op::Equal,
	op::NotEqual,
	op::Less,
	op::LessEqual,
	op::Greater,
	op::GreaterEqual,
	op::JumpIfFalse,
	op::ReadInt>;

struct Instruction
{
	Operation operation;
	std::optional<source::SourceLocation> location;

	template <typename T>
		requires std::constructible_from<Operation, T>
	Instruction(T op, std::optional<source::SourceLocation> position = std::nullopt)
		: operation(std::move(op))
		, location(position)
	{
	}
};
} // namespace vm
