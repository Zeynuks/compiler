#include <cstdint>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_contains.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "libpipeline/Pipeline.h"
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

TEST_CASE("ВМ выкидывает исключение при делении на ноль", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Push{},
		vm::op::Divide{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), "Division by zero");
}

TEST_CASE("ВМ выкидывает исключение при делении по остатку на ноль", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 10 },
		vm::op::Push{},
		vm::op::Remainder{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Division by zero"));
}

TEST_CASE("ВМ выкидывает исключение при пустом стеке", "[Acceptance]")
{
	const Program program = {
		vm::op::Add{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("VM stack empty"));
}

TEST_CASE("ВМ выкидывает исключение при ошибку ввода", "[Acceptance]")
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

TEST_CASE("ВМ останавливается на конце программы без halt", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ 42 },
		vm::op::Println{},
	};
	REQUIRE(RunProgram(program) == "42\n");
}

TEST_CASE("ВМ выкидывает исключение при переполнении", "[Acceptance]")
{
	const Program program = {
		vm::op::Push{ std::numeric_limits<std::int32_t>::max() },
		vm::op::Push{ 1 },
		vm::op::Add{},
	};
	REQUIRE_THROWS_WITH(RunProgram(program), Catch::Matchers::ContainsSubstring("Int overflow"));
}

TEST_CASE("ВМ выкидывает исключение при ошибке вывода", "[Acceptance]")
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

TEST_CASE("VM throws when loading an uninitialized variable index", "[Acceptance]")
{
	const Program program = {
		vm::op::Load{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Variable index out of range"));
}

TEST_CASE("VM выполняет jump", "[Acceptance]")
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

TEST_CASE("ВМ выкидывает исключение при невалидном назначении jump", "[Acceptance]")
{
	const Program program = {
		vm::op::Jump{ 2 },
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Jump target out of range"));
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

TEST_CASE("ВМ выкидывает исключение при return вне функции", "[Acceptance]")
{
	const Program program = {
		vm::op::Return{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Call stack empty"));
}

TEST_CASE("ВМ выкидывает исключение при невалидном назначении call", "[Acceptance]")
{
	const Program program = {
		vm::op::Call{ 2 },
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program),
		Catch::Matchers::ContainsSubstring("Call target out of range"));
}

TEST_CASE("ВМ читает целые числа", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program, "12\n-5\n") == "12\n-5\n");
}

TEST_CASE("ВМ пропускает пробельные символы при чтении целых чисел", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program, "  \t\n42   \n  17") == "42\n17\n");
}

TEST_CASE("ВМ читает минимальное и максимальное значения Int", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(
		RunProgram(program, "-2147483648 2147483647")
		== "-2147483648\n2147483647\n");
}

TEST_CASE("ВМ возвращает -1 при EOF до начала целого числа", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program) == "-1\n");
}

TEST_CASE("ВМ возвращает -1 при EOF после пробельных символов", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
		vm::op::Println{},
		vm::op::Halt{},
	};

	REQUIRE(RunProgram(program, " \t\n") == "-1\n");
}

TEST_CASE("ВМ выкидывает исключение при некорректном целом числе", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program, "12abc"),
		Catch::Matchers::ContainsSubstring("Invalid integer input"));
}

TEST_CASE("ВМ выкидывает исключение при отсутствии цифр в целом числе", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program, "+"),
		Catch::Matchers::ContainsSubstring("Invalid integer input"));
}

TEST_CASE("ВМ выкидывает исключение при переполнении целого числа", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program, "2147483648"),
		Catch::Matchers::ContainsSubstring("Int overflow"));
}

TEST_CASE("ВМ выкидывает исключение при переполнении отрицательного числа", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
	};

	REQUIRE_THROWS_WITH(
		RunProgram(program, "-2147483649"),
		Catch::Matchers::ContainsSubstring("Int overflow"));
}

TEST_CASE("ВМ выкидывает исключение при ошибке входного потока readInt", "[Acceptance]")
{
	const Program program = {
		vm::op::ReadInt{},
	};

	std::istringstream inputStream;
	inputStream.setstate(std::ios_base::badbit);
	std::ostringstream outputStream;

	vm::VirtualMachine machine(program, inputStream, outputStream);

	REQUIRE_THROWS_WITH(
		machine.Run(),
		Catch::Matchers::ContainsSubstring("Input error"));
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

TEST_CASE("Явный return в main завершает программу одной инструкцией halt", "[Acceptance]")
{
	const auto program = pipeline::Compile("fun main() { return; println(1) }");
	REQUIRE(program.size() == 2);
	REQUIRE(std::holds_alternative<vm::op::Jump>(program.front().operation));
	REQUIRE(std::holds_alternative<vm::op::Halt>(program.back().operation));
}
