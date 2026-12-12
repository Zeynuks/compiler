#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_contains.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "libvm/Instruction.h"
#include "libvm/VirtualMachine.h"

using Program = std::vector<vm::Instruction>;

[[nodiscard]] static std::string RunProgram(const Program& program, const std::string& input = "")
{
	std::istringstream inputStream(input);
	std::ostringstream outputStream;
	vm::VirtualMachine machine(program, inputStream, outputStream);
	machine.Run();
	return outputStream.str();
}

TEST_CASE("VM executes basic instructions", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Push{ 5 },
		vm::op::Add{},
		vm::op::Push{ 2 },
		vm::op::Multiply{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program) == "30\n");
}

TEST_CASE("VM executes all arithmetic and unary operations", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 20 },
		vm::op::Push{ 7 },
		vm::op::Subtract{},
		vm::op::Println{}, // 13
		vm::op::Push{ 10 },
		vm::op::Push{ 3 },
		vm::op::Divide{},
		vm::op::Println{}, // 3
		vm::op::Push{ 10 },
		vm::op::Push{ 3 },
		vm::op::Remainder{},
		vm::op::Println{}, // 1
		vm::op::Push{ 42 },
		vm::op::Negate{},
		vm::op::Println{}, // -42
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program) == "13\n3\n1\n-42\n");
}

TEST_CASE("VM stops on Halt instruction", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 1 },
		vm::op::Println{},
		vm::op::Halt{},
		vm::op::Push{ 2 },
		vm::op::Println{},
	};
	REQUIRE(RunProgram(program) == "1\n");
}

TEST_CASE("VM reads bytes and handles EOF", "[Acceptance]")
{
	const Program program = {
		vm::op::Read{},
		vm::op::Println{},
		vm::op::Read{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program, "A") == "65\n-1\n");
}

TEST_CASE("VM throws on division by zero", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Push{},
		vm::op::Divide{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Division by zero"));
}

TEST_CASE("VM throws on remainder by zero", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Push{},
		vm::op::Remainder{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Division by zero"));
}

TEST_CASE("VM throws on stack empty", "[Acceptance]")
{
	const Program program = {
		vm::op::Add{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("VM stack empty"));
}

TEST_CASE("VM throws on input error", "[Acceptance]")
{
	const Program program = {
		vm::op::Read{},
	};
	std::istringstream inputStream;
	inputStream.setstate(std::ios_base::badbit);
	std::ostringstream outputStream;
	vm::VirtualMachine machine(program, inputStream, outputStream);
	REQUIRE_THROWS_WITH(machine.Run(), Catch::Matchers::ContainsSubstring("Input error"));
}

TEST_CASE("VM stops at the end of the program without explicit Halt", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 42 },
		vm::op::Println{},
	};
	REQUIRE(RunProgram(program) == "42\n");
}

TEST_CASE("VM throws on integer overflow", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ std::numeric_limits<std::int32_t>::max() },
		vm::op::Push{ 1 },
		vm::op::Add{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Int overflow"));
}

TEST_CASE("VM throws on output error", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Println{},
	};
	std::istringstream inputStream;
	std::ostringstream outputStream;
	outputStream.setstate(std::ios_base::badbit);

	vm::VirtualMachine machine(program, inputStream, outputStream);
	REQUIRE_THROWS_WITH(machine.Run(), Catch::Matchers::ContainsSubstring("Output error"));
}

TEST_CASE("VM stores and loads variables", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 42 },
		vm::op::Store{ 0 },
		vm::op::Load{ 0 },
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program) == "42\n");
}

TEST_CASE("VM store initializes a new variable index", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 42 },
		vm::op::Store{ 2 },
		vm::op::Load{ 2 },
		vm::op::Println{},
	};

	REQUIRE(RunProgram(program) == "42\n");
}

TEST_CASE("VM throws when loading an uninitialized variable index", "[Acceptance]")
{
	const Program program = {
		vm::op::Load{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Variable index out of range"));
}

TEST_CASE("VM executes jump instruction", "[Acceptance]")
{
	const Program program = {
		vm::op::Jump{ 3 },
		vm::op::Push{ 1 },
		vm::op::Println{},
		vm::op::Push{ 2 },
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program) == "2\n");
}

TEST_CASE("VM throws on invalid jump target", "[Acceptance]")
{
	const Program program = {
		vm::op::Jump{ 2 },
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Jump target out of range"));
}

TEST_CASE("VM calls function and returns to next instruction", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Call{ 5 },
		vm::op::Println{},
		vm::op::Halt{},
		vm::op::Push{},
		vm::op::Push{ 20 },
		vm::op::Add{},
		vm::op::Return{},
	};

	REQUIRE(RunProgram(program) == "30\n");
}

TEST_CASE("VM supports nested function calls", "[Acceptance]")
{
	const Program program = {
		vm::op::Call{ 4 },
		vm::op::Println{},
		vm::op::Halt{},
		vm::op::Push{},
		vm::op::Push{ 7 },
		vm::op::Call{ 8 },
		vm::op::Return{},
		vm::op::Push{},
		vm::op::Push{ 5 },
		vm::op::Add{},
		vm::op::Return{},
	};

	REQUIRE(RunProgram(program) == "12\n");
}

TEST_CASE("VM throws on return without function call", "[Acceptance]")
{
	const Program program = {
		vm::op::Return{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Call stack empty"));
}

TEST_CASE("VM throws on invalid call target", "[Acceptance]")
{
	const Program program = {
		vm::op::Call{ 2 },
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Call target out of range"));
}