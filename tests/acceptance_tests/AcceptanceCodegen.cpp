#include <variant>

#include <catch2/catch_test_macros.hpp>

#include "libpipeline/Pipeline.h"
#include "libvm/Instruction.h"

TEST_CASE("Явный return в main завершает программу одной инструкцией halt", "[Acceptance]")
{
	const auto program = pipeline::Compile("fun main() { return; println(1) }");
	REQUIRE(program.size() == 2);
	REQUIRE(std::holds_alternative<vm::op::Jump>(program.front().operation));
	REQUIRE(std::holds_alternative<vm::op::Halt>(program.back().operation));
}
