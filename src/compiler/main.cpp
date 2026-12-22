#include <cstddef>
#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

#include "liblex/SourceFile.h"
#include "libpipeline/Pipeline.h"
#include "libvm/Instruction.h"

namespace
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
			return std::format("PUSH {}", op.value);
		}
		else if constexpr (std::is_same_v<T, vm::op::Load>)
		{
			return std::format("LOAD {}", op.index);
		}
		else if constexpr (std::is_same_v<T, vm::op::Store>)
		{
			return std::format("STORE {}", op.index);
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

} // namespace

int main(int argc, char** argv)
{
	bool dumpBytecode = false;
	std::string_view sourceFile;

	const std::span args(argv, static_cast<std::size_t>(argc));
	for (std::size_t i = 1; i < args.size(); ++i)
	{
		const std::string_view argument(args[i]);

		if (argument == "--dump-bytecode")
		{
			dumpBytecode = true;
		}
		else if (argument.starts_with('-'))
		{
			std::cerr << "Unknown option: " << argument << '\n';
			return EXIT_FAILURE;
		}
		else if (sourceFile.empty())
		{
			sourceFile = argument;
		}
		else
		{
			std::cerr << "Too many arguments\n";
			return EXIT_FAILURE;
		}
	}

	if (sourceFile.empty())
	{
		std::cerr << "Usage: compiler [--dump-bytecode] <source-file>\n";
		return EXIT_FAILURE;
	}

	try
	{
		if (dumpBytecode)
		{
			PrintBytecode(pipeline::Compile(lex::ReadSourceFile(sourceFile)));
		}
		else
		{
			pipeline::Run(lex::ReadSourceFile(sourceFile), std::cin, std::cout);
		}

		if (!std::cout.flush())
		{
			throw std::runtime_error("Output error");
		}
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
