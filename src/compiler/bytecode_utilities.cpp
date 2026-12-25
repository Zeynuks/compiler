#include "bytecode_utilities.h"

#include <format>
#include <iostream>

namespace bcutil
{

std::string FormatInstruction(const vm::Instruction& instruction)
{
	return std::visit([]<typename T0>(const T0& op) -> std::string {
		using T = std::decay_t<T0>;

		if constexpr (std::is_same_v<T, vm::op::Halt>)
		{
			return "HALT";
		}
		else if constexpr (std::is_same_v<T, vm::op::Push>)
		{
			return std::visit([](auto value) { return std::format("PUSH {}", value); }, op.value);
		}
		else if constexpr (std::is_same_v<T, vm::op::ReserveGlobals>)
		{
			return std::format("RESERVE_GLOBALS {}", op.count);
		}
		else if constexpr (std::is_same_v<T, vm::op::Load>)
		{
			return std::format("LOAD {}{}", op.local ? "LOCAL " : "", op.index);
		}
		else if constexpr (std::is_same_v<T, vm::op::Store>)
		{
			return std::format("STORE {}{}", op.local ? "LOCAL " : "", op.index);
		}
		else if constexpr (std::is_same_v<T, vm::op::Negate>)
		{
			return "NEGATE";
		}
		else if constexpr (std::is_same_v<T, vm::op::Drop>)
		{
			return "DROP";
		}
		else if constexpr (std::is_same_v<T, vm::op::Println>)
		{
			return "PRINTLN";
		}
		else if constexpr (std::is_same_v<T, vm::op::Read>)
		{
			return "READ";
		}
		else if constexpr (std::is_same_v<T, vm::op::ReadInt>)
		{
			return "READINT";
		}
		else if constexpr (std::is_same_v<T, vm::op::Jump>)
		{
			return std::format("JUMP {}", op.target);
		}
		else if constexpr (std::is_same_v<T, vm::op::Call>)
		{
			return std::format("CALL {}", op.target);
		}
		else if constexpr (std::is_same_v<T, vm::op::Return>)
		{
			return "RETURN";
		}
		else if constexpr (std::is_same_v<T, vm::op::Add>)
		{
			return "ADD";
		}
		else if constexpr (std::is_same_v<T, vm::op::Subtract>)
		{
			return "SUBTRACT";
		}
		else if constexpr (std::is_same_v<T, vm::op::Multiply>)
		{
			return "MULTIPLY";
		}
		else if constexpr (std::is_same_v<T, vm::op::Divide>)
		{
			return "DIVIDE";
		}
		else if constexpr (std::is_same_v<T, vm::op::Remainder>)
		{
			return "REMAINDER";
		}
		else if constexpr (std::is_same_v<T, vm::op::Not>)
		{
			return "NOT";
		}
		else if constexpr (std::is_same_v<T, vm::op::ReadDouble>)
		{
			return "READDOUBLE";
		}
		else if constexpr (std::is_same_v<T, vm::op::ToInt>)
		{
			return "TOINT";
		}
		else if constexpr (std::is_same_v<T, vm::op::ToDouble>)
		{
			return "TODOUBLE";
		}
		else if constexpr (std::is_same_v<T, vm::op::Equal>)
		{
			return "EQUAL";
		}
		else if constexpr (std::is_same_v<T, vm::op::NotEqual>)
		{
			return "NOTEQUAL";
		}
		else if constexpr (std::is_same_v<T, vm::op::Less>)
		{
			return "LESS";
		}
		else if constexpr (std::is_same_v<T, vm::op::LessEqual>)
		{
			return "LESSEQUAL";
		}
		else if constexpr (std::is_same_v<T, vm::op::Greater>)
		{
			return "GREATER";
		}
		else if constexpr (std::is_same_v<T, vm::op::GreaterEqual>)
		{
			return "GREATEREQUAL";
		}
		else if constexpr (std::is_same_v<T, vm::op::JumpIfFalse>)
		{
			return std::format("JUMPIFFALSE {}", op.target);
		}
		throw std::runtime_error("Unknown instruction");
	},
		instruction.operation);
}

void PrintBytecode(const std::vector<vm::Instruction>& program)
{
	for (std::size_t i = 0; i < program.size(); ++i)
	{
		std::cout << std::format(
			"{:04}  {}\n",
			i,
			FormatInstruction(program[i]));
	}
}

} // namespace bcutil