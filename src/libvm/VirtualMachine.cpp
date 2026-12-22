#include "VirtualMachine.h"

#include <charconv>
#include <exception>
#include <format>
#include <istream>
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
	Push(-static_cast<std::int64_t>(Pop()));
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] op::Drop drop)
{
	Pop();
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::Println& println)
{
	std::println(*m_out, "{}", Pop());
	if (!*m_out)
	{
		throw std::runtime_error("Output error");
	}

	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::Read& read)
{
	m_values.push_back(ReadByte());
	return Flow::Next;
}

std::int32_t VirtualMachine::Pop()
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
	m_values.push_back(CheckedInt(value));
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

/**
 * Загружает значение переменной в стек.
 */
Flow VirtualMachine::operator()(const op::Load& load)
{
	if (load.index >= m_variables.size())
	{
		throw std::runtime_error("Variable index out of range");
	}

	const auto& value = m_variables[load.index];
	if (!value.has_value())
	{
		throw std::runtime_error("Variable has no value");
	}

	Push(*value);
	return Flow::Next;
}

/**
 * Сохраняет значение из стека в переменную.
 */
Flow VirtualMachine::operator()(const op::Store& store)
{
	const auto value = Pop();

	if (store.index >= m_variables.size())
	{
		m_variables.resize(store.index + 1);
	}

	m_variables[store.index] = value;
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

	m_returnAddresses.push_back(m_ip);
	m_ip = call.target;
	return Flow::Next;
}

/**
 * Возвращает управление к инструкции после вызова функции.
 */
Flow VirtualMachine::operator()([[maybe_unused]] op::Return ret)
{
	if (m_returnAddresses.empty())
	{
		throw std::runtime_error("Call stack empty");
	}

	m_ip = m_returnAddresses.back();
	m_returnAddresses.pop_back();
	return Flow::Next;
}

Flow VirtualMachine::operator()([[maybe_unused]] const op::ReadInt& readInt)
{
	m_values.push_back(ReadInt());
	return Flow::Next;
}

std::int32_t VirtualMachine::ReadInt()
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

	std::int32_t value = 0;
	const auto* end = std::to_address(token.end());
	const auto [ptr, ec] = std::from_chars(token.data(), end, value);

	if (ec == std::errc::result_out_of_range)
	{
		throw std::runtime_error("Int overflow");
	}

	if (ec != std::errc{} || ptr != end)
	{
		throw std::runtime_error("Invalid integer input");
	}

	return value;
}

} // namespace vm