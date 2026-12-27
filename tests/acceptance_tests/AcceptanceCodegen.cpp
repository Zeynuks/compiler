#include <string>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "libpipeline/Pipeline.h"
#include "libvm/Instruction.h"

TEST_CASE("Явный return в main завершает программу одной инструкцией halt", "[Acceptance]")
{
	const auto program = pipeline::Compile("fun main() { return; println(1) }");
	REQUIRE(program.size() == 2);
	REQUIRE(std::holds_alternative<vm::op::Jump>(program.front().operation));
	REQUIRE(std::holds_alternative<vm::op::Halt>(program.back().operation));
}

TEST_CASE("Ошибки вызова указывают на имя функции", "[Acceptance]")
{
	const auto [source, message] = GENERATE(table<std::string, std::string>({
		{ "fun main() {\n    missing()\n}", "2:5: Unknown function 'missing'" },
		{ "fun f(x: Int) = x\nfun main() {\n    println(f())\n}", "3:13: Expected 1 argument(s) for 'f', got 0" },
	}));
	CAPTURE(source);
	REQUIRE_THROWS_WITH(pipeline::Compile(source), Catch::Matchers::ContainsSubstring(message));
}

TEST_CASE("Парсер отклоняет 513 вложенных циклов", "[Acceptance]")
{
	std::string source = "fun main() {";
	for (int i = 0; i < 513; ++i)
	{
		source += "while (false) {";
	}
	source.append(514, '}');
	REQUIRE_THROWS_WITH(
		pipeline::Compile(source),
		Catch::Matchers::ContainsSubstring("Block nesting too deep"));
}
