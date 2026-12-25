#include "VirtualMachine.h"

#include <charconv>
#include <cmath>
#include <exception>
#include <format>
#include <istream>
#include <limits>
#include <memory>
#include <ostream>
#include <print>
#include <stdexcept>
#include <utility>
#include <variant>

namespace vm
{

namespace
{
std::int32_t CheckedInt(const std::int64_t value)
{
	if (!std::in_range<std::int32_t>(value))
	{
		throw std::runtime_error("Int overflow");
	}

	return static_cast<std::int32_t>(value);
}
} // namespace

VirtualMachine::VirtualMachine(const std::vector<Instruction>& program, std::istream& in, std::ostream& out)
	: m_program(&program)
	, m_in(&in)
	, m_out(&out)
{
}

void VirtualMachine::Run()
{
	while (m_ip < m_program->size())
	{
		const auto& instruction = (*m_program)[m_ip++];
		try
		{
			if (std::visit(*this, instruction.operation) == Flow::Stop)
			{
				return;
			}
		}
		catch (const std::runtime_error& error)
		{
			const auto& location = instruction.location;
			if (!location)
			{
				throw;
			}

			const auto message = std::format("{}:{}: {}", location->line, location->column, error.what());
			std::throw_with_nested(std::runtime_error(message));
		}
	}
}

Flow VirtualMachine::operator()([[maybe_unused]] op::Halt halt) const
{
	return Flow::Stop;
}

Flow VirtualMachine::operator()(const op::Push& push)
{
	m_values.push_back(push.value);
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::Negate& negate)
{
	const auto value = Pop();
	if (const auto* number = std::get_if<double>(&value); number != nullptr)
	{
		Push(-*number);
	}
	else
	{
		Push(-static_cast<std::int64_t>(std::get<std::int32_t>(value)));
	}
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] op::Drop drop)
{
	Pop();
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::Println& println)
{
	std::visit([this](auto value) { std::println(*m_out, "{}", value); }, Pop());
	if (!*m_out)
	{
		throw std::runtime_error("Output error");
	}

	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::Read& read)
{
	m_values.emplace_back(ReadByte());
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] op::Not instruction)
{
	m_values.emplace_back(!std::get<bool>(Pop()));
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] op::ToInt instruction)
{
	const double value = std::trunc(std::get<double>(Pop()));
	if (!std::isfinite(value) || value < std::numeric_limits<std::int32_t>::min() || value > std::numeric_limits<std::int32_t>::max())
	{
		throw std::runtime_error("Int overflow");
	}
	m_values.emplace_back(static_cast<std::int32_t>(value));
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] op::ToDouble instruction)
{
	m_values.emplace_back(static_cast<double>(std::get<std::int32_t>(Pop())));
	return Flow::Next;
}

void VirtualMachine::Push(double value)
{
	if (!std::isfinite(value))
	{
		throw std::runtime_error("Double overflow");
	}
	m_values.emplace_back(value);
}

Value VirtualMachine::Pop()
{
	if (m_values.empty())
	{
		throw std::runtime_error("VM stack empty");
	}

	const auto value = m_values.back();
	m_values.pop_back();

	return value;
}

void VirtualMachine::Push(const std::int64_t value)
{
	m_values.emplace_back(CheckedInt(value));
}

std::int32_t VirtualMachine::ReadByte()
{
	if (const auto value = m_in->get(); value != std::istream::traits_type::eof())
	{
		return static_cast<unsigned char>(value);
	}

	if (m_in->bad() || !m_in->eof())
	{
		throw std::runtime_error("Input error");
	}

	return -1;
}

Flow VirtualMachine::operator()(const op::ReserveGlobals& reserve)
{
	if (reserve.count > m_variables.max_size())
	{
		throw std::runtime_error("Variable index out of range");
	}
	if (reserve.count > m_variables.size())
	{
		m_variables.resize(reserve.count);
	}
	return Flow::Next;
}

/**
 * Загружает значение переменной в стек.
 */
Flow VirtualMachine::operator()(const op::Load& load)
{
	const auto& variables = load.local ? m_frames.back().locals : m_variables;
	if (load.index >= variables.size())
	{
		throw std::runtime_error("Variable index out of range");
	}

	const auto& value = variables[load.index];
	if (!value.has_value())
	{
		throw std::runtime_error("Variable has no value");
	}

	m_values.push_back(*value);
	return Flow::Next;
}

/**
 * Сохраняет значение из стека в переменную.
 */
Flow VirtualMachine::operator()(const op::Store& store)
{
	const auto value = Pop();

	auto& variables = store.local ? m_frames.back().locals : m_variables;
	if (store.index >= variables.max_size())
	{
		throw std::runtime_error("Variable index out of range");
	}
	if (store.index >= variables.size())
	{
		variables.resize(store.index + 1);
	}

	variables[store.index] = value;
	return Flow::Next;
}

/**
 * Выполняет безусловный переход к указанной инструкции.
 */
Flow VirtualMachine::operator()(const op::Jump& jump)
{
	if (jump.target > m_program->size())
	{
		throw std::runtime_error("Jump target out of range");
	}

	m_ip = jump.target;
	return Flow::Next;
}

/**
 * Сохраняет адрес возврата и передаёт управление функции.
 */
Flow VirtualMachine::operator()(const op::Call& call)
{
	if (call.target > m_program->size())
	{
		throw std::runtime_error("Call target out of range");
	}

	m_frames.push_back({ m_ip, {} });
	m_ip = call.target;
	return Flow::Next;
}

/**
 * Возвращает управление к инструкции после вызова функции.
 */
Flow VirtualMachine::operator()([[maybe_unused]] op::Return ret)
{
	if (m_frames.size() == 1)
	{
		throw std::runtime_error("Call stack empty");
	}

	m_ip = m_frames.back().returnAddress;
	m_frames.pop_back();
	return Flow::Next;
}

Flow VirtualMachine::operator()(const op::JumpIfFalse& jump)
{
	return std::get<bool>(Pop()) ? Flow::Next : (*this)(op::Jump{ jump.target });
}

Flow VirtualMachine::operator()([[maybe_unused]] op::ReadDouble instruction)
{
	m_values.emplace_back(ReadNumber<double>());
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::ReadInt& readInt)
{
	m_values.emplace_back(ReadNumber<std::int32_t>());
	return Flow::Next;
}

template <typename T>
T VirtualMachine::ReadNumber()
{
	std::string token;
	*m_in >> token;

	if (m_in->bad() || (m_in->fail() && !m_in->eof()))
	{
		throw std::runtime_error("Input error");
	}

	if (token.empty())
	{
		return -1;
	}

	constexpr bool isDouble = std::is_same_v<T, double>;
	const char* start = token.data();
	if constexpr (isDouble)
	{
		if (token.starts_with('+') && !token.starts_with("+-"))
		{
			start = std::to_address(token.begin() + 1);
		}
	}
	T value = 0;
	const auto* end = std::to_address(token.end());
	const auto [ptr, ec] = std::from_chars(start, end, value);

	if (ec == std::errc::result_out_of_range && ptr == end)
	{
		throw std::runtime_error(isDouble ? "Double overflow" : "Int overflow");
	}

	if (ec != std::errc{} || ptr != end || !std::isfinite(value))
	{
		throw std::runtime_error(isDouble ? "Invalid double input" : "Invalid integer input");
	}

	return value;
}

} // namespace vm