#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <stdexcept>
#include <variant>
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

	Flow operator()(op::Halt /*unused*/) const;
	Flow operator()(const op::Push& push);
	Flow operator()(const op::Negate& /*unused*/);
	Flow operator()(op::Drop /*unused*/);
	Flow operator()(const op::Println& /*unused*/);
	Flow operator()(const op::Read& /*unused*/);
	Flow operator()(const op::Load& load);
	Flow operator()(const op::Store& store);
	Flow operator()(const op::Jump& jump);
	Flow operator()(const op::Call& call);
	Flow operator()(op::Return /*unused*/);
	Flow operator()(const op::ReadInt& /*unused*/);

	template <class Strategy>
	Flow operator()(const op::Binary<Strategy>& /*unused*/)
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