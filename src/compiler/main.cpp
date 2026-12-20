#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>

#include "liblex/SourceFile.h"
#include "libpipeline/Pipeline.h"
#include "libvm/VirtualMachine.h"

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
		instruction);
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

	for (int i = 1; i < argc; ++i)
	{
		const std::string_view argument(argv[i]);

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
		const auto program = pipeline::Compile(lex::ReadSourceFile(sourceFile));

		if (dumpBytecode)
		{
			PrintBytecode(program);

			if (!std::cout.flush())
			{
				throw std::runtime_error("Output error");
			}

			return EXIT_SUCCESS;
		}

		vm::VirtualMachine machine(program, std::cin, std::cout);
		machine.Run();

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
