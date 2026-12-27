#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <vector>

#include "Instruction.h"

namespace vm
{

enum class Flow : std::uint8_t
{
	Next,
	Stop,
};

class VirtualMachine
{
public:
	VirtualMachine(const std::vector<Instruction>& program, std::istream& in, std::ostream& out);

	void Run();

	Flow operator()([[maybe_unused]] op::Halt halt) const;
	Flow operator()(const op::Push& push);
	Flow operator()([[maybe_unused]] const op::Negate& negate);
	Flow operator()([[maybe_unused]] op::Drop drop);
	Flow operator()([[maybe_unused]] const op::Println& println);
	Flow operator()([[maybe_unused]] const op::Read& read);
	Flow operator()(const op::ReserveGlobals& reserve);
	Flow operator()(const op::Load& load);
	Flow operator()(const op::Store& store);
	Flow operator()(const op::Jump& jump);
	Flow operator()(const op::Call& call);
	Flow operator()([[maybe_unused]] op::Return ret);
	Flow operator()([[maybe_unused]] const op::ReadInt& readInt);

	Flow operator()(const op::JumpIfFalse& jump);
	Flow operator()([[maybe_unused]] op::Not instruction);
	Flow operator()([[maybe_unused]] op::ReadDouble instruction);
	Flow operator()([[maybe_unused]] op::ToInt instruction);
	Flow operator()([[maybe_unused]] op::ToDouble instruction);

	template <class Predicate>
	Flow operator()([[maybe_unused]] op::Compare<Predicate> instruction)
	{
		const auto right = Pop();
		const auto left = Pop();
		if (left.index() != right.index())
		{
			throw std::runtime_error("Type mismatch");
		}
		m_values.emplace_back(Predicate{}(left, right));
		return Flow::Next;
	}

	template <class Strategy>
	Flow operator()([[maybe_unused]] const op::Binary<Strategy>& binary)
	{
		const auto right = Pop();
		const auto left = Pop();
		if constexpr (!std::is_same_v<Strategy, op::RemainderStrategy>)
		{
			if (const auto* number = std::get_if<double>(&left); number != nullptr)
			{
				Push(Strategy::Apply(*number, std::get<double>(right)));
				return Flow::Next;
			}
		}
		Push(Strategy::Apply(static_cast<std::int64_t>(std::get<std::int32_t>(left)), static_cast<std::int64_t>(std::get<std::int32_t>(right))));
		return Flow::Next;
	}

private:
	const std::vector<Instruction>* m_program;
	std::size_t m_ip = 0;
	std::istream* m_in;
	std::ostream* m_out;
	std::vector<Value> m_values;
	using Variables = std::vector<std::optional<Value>>;
	struct Frame
	{
		std::size_t returnAddress;
		Variables locals;
	};
	Variables m_variables;
	std::vector<Frame> m_frames{ { 0, {} } };

	Value Pop();
	void Push(double value);
	void Push(std::int64_t value);
	std::int32_t ReadByte();
	template <typename T>
	T ReadNumber();
};

} // namespace vm