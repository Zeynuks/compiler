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
	Flow operator()(const op::Load& load);
	Flow operator()(const op::Store& store);
	Flow operator()(const op::Jump& jump);
	Flow operator()(const op::Call& call);
	Flow operator()([[maybe_unused]] op::Return ret);
	Flow operator()([[maybe_unused]] const op::ReadInt& readInt);

	template <class Strategy>
	Flow operator()([[maybe_unused]] const op::Binary<Strategy>& binary)
	{
		const auto right = Pop();
		const auto left = Pop();
		Push(Strategy::Apply(left, right));
		return Flow::Next;
	}

private:
	const std::vector<Instruction>* m_program;
	std::size_t m_ip = 0;
	std::istream* m_in;
	std::ostream* m_out;
	std::vector<std::int32_t> m_values;
	std::vector<std::optional<std::int32_t>> m_variables;
	std::vector<std::size_t> m_returnAddresses;

	std::int32_t Pop();
	void Push(std::int64_t value);
	std::int32_t ReadByte();
	std::int32_t ReadInt();
};

} // namespace vm