#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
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

TEST_CASE("ВМ выполняет базовые инструкции", "[Acceptance]")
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

TEST_CASE("ВМ выполняет арифметику", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 20 },
		vm::op::Push{ 7 },
		vm::op::Subtract{},
		vm::op::Println{},
		vm::op::Push{ 10 },
		vm::op::Push{ 3 },
		vm::op::Divide{},
		vm::op::Println{},
		vm::op::Push{ 10 },
		vm::op::Push{ 3 },
		vm::op::Remainder{},
		vm::op::Println{},
		vm::op::Push{ 42 },
		vm::op::Negate{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program) == "13\n3\n1\n-42\n");
}

TEST_CASE("ВМ останавливается на halt", "[Acceptance]")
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

TEST_CASE("ВМ читает байты и обрабатывает EOF", "[Acceptance]")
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

TEST_CASE("ВМ отклоняет нулевой делитель", "[Acceptance]")
{
	const auto operation = GENERATE(vm::Instruction{ vm::op::Divide{} }, vm::Instruction{ vm::op::Remainder{} });
	const Program program = { vm::op::Push{ 10 }, vm::op::Push{}, operation };
	REQUIRE_THROWS_WITH(RunProgram(program), "Division by zero");
}

TEST_CASE("ВМ сообщает об ошибке инструкции в начальном состоянии", "[Acceptance]")
{
	const auto [instruction, message] = GENERATE(table<vm::Instruction, std::string>({
		{ vm::op::Add{}, "VM stack empty" },
		{ vm::op::Load{}, "Variable index out of range" },
		{ vm::op::Jump{ 2 }, "Jump target out of range" },
		{ vm::op::Return{}, "Call stack empty" },
		{ vm::op::Call{ 2 }, "Call target out of range" },
	}));
	CAPTURE(message);
	REQUIRE_THROWS_WITH(RunProgram({ instruction }), Catch::Matchers::ContainsSubstring(message));
}

TEST_CASE("ВМ выбрасывает исключение при ошибке ввода", "[Acceptance]")
{
	const auto read = GENERATE(vm::Instruction{ vm::op::Read{} }, vm::Instruction{ vm::op::ReadInt{} });
	const Program program = { read };
	std::istringstream inputStream;
	inputStream.setstate(std::ios_base::badbit);
	std::ostringstream outputStream;
	vm::VirtualMachine machine(program, inputStream, outputStream);
	REQUIRE_THROWS_WITH(machine.Run(), Catch::Matchers::ContainsSubstring("Input error"));
}

TEST_CASE("ВМ останавливается на конце программы без halt", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 42 },
		vm::op::Println{},
	};
	REQUIRE(RunProgram(program) == "42\n");
}

TEST_CASE("ВМ выбрасывает исключение при переполнении", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ std::numeric_limits<std::int32_t>::max() },
		vm::op::Push{ 1 },
		vm::op::Add{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Int overflow"));
}

TEST_CASE("ВМ выбрасывает исключение при ошибке вывода", "[Acceptance]")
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

TEST_CASE("ВМ хранит и загружает переменные", "[Acceptance]")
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

TEST_CASE("ВМ выполняет jump", "[Acceptance]")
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

TEST_CASE("ВМ заходит и выходит из функций", "[Acceptance]")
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

TEST_CASE("ВМ поддерживает вложенные вызовы функций", "[Acceptance]")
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

TEST_CASE("ВМ читает два целых числа", "[Acceptance]")
{
	const auto [input, expected] = GENERATE(table<std::string, std::string>({
		{ "12\n-5\n", "12\n-5\n" },
		{ "  \t\n42   \n  17", "42\n17\n" },
		{ "-2147483648 2147483647", "-2147483648\n2147483647\n" },
	}));
	CAPTURE(input);
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program, input) == expected);
}

TEST_CASE("ВМ возвращает -1 при EOF до начала целого числа", "[Acceptance]")
{
	const std::string input = GENERATE("", " \t\n");
	CAPTURE(input);
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program, input) == "-1\n");
}

TEST_CASE("ВМ сообщает об ошибках чтения целого числа", "[Acceptance]")
{
	const auto [input, message] = GENERATE(table<std::string, std::string>({
		{ "12abc", "Invalid integer input" },
		{ "+", "Invalid integer input" },
		{ "2147483648", "Int overflow" },
		{ "-2147483649", "Int overflow" },
	}));
	CAPTURE(input);
	REQUIRE_THROWS_WITH(RunProgram({ vm::op::ReadInt{} }, input), Catch::Matchers::ContainsSubstring(message));
}

TEST_CASE("Drop удаляет только верхнее значение стека", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 40 },
		vm::op::Push{ 99 },
		vm::op::Drop{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program) == "40\n");
}

TEST_CASE("Вызов изолирует локальные ячейки и сохраняет изменения глобальных", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 7 },
		vm::op::Store{ 0, true },
		vm::op::Call{ 8 },
		vm::op::Load{ 0, true },
		vm::op::Println{},
		vm::op::Load{ 0 },
		vm::op::Println{},
		vm::op::Halt{},
		vm::op::Push{ 42 },
		vm::op::Store{ 0, true },
		vm::op::Load{ 0, true },
		vm::op::Store{ 0 },
		vm::op::Return{},
	};
	REQUIRE(RunProgram(program) == "7\n42\n");
}

TEST_CASE("Условный переход снимает условие в обеих ветвях", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 9 },
		vm::op::Push{ true },
		vm::op::JumpIfFalse{ 6 },
		vm::op::Push{ true },
		vm::op::Not{},
		vm::op::JumpIfFalse{ 7 },
		vm::op::Push{ 0 },
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program) == "9\n");
}

TEST_CASE("ВМ преобразует числа и сравнивает вещественные значения", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadDouble{},
		vm::op::ToInt{},
		vm::op::ToDouble{},
		vm::op::Push{ -2.0 },
		vm::op::Equal{},
		vm::op::Println{},
		vm::op::Halt{},
	};
	REQUIRE(RunProgram(program, "-2.9") == "true\n");
}
