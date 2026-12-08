#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_contains.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "liblex/SourceFile.h"
#include "libparse/Parser.h"
#include "libvm/VirtualMachine.h"

namespace fs = std::filesystem;
using Program = std::vector<vm::Instruction>;

[[nodiscard]] static fs::path ReplaceExtension(fs::path path, const std::string& extension)
{
	path.replace_extension(extension);
	return path;
}

[[nodiscard]] static std::string Run(const fs::path& slopFile, const fs::path& inputFile)
{
	std::istringstream inputStream;
	std::ostringstream outputStream;
	if (fs::exists(inputFile))
	{
		inputStream.str(lex::ReadSourceFile(inputFile));
	}

	const std::string source = lex::ReadSourceFile(slopFile.string());
	parse::Parser parser(source);
	const Program program = parser.ParseProgram();

	vm::VirtualMachine machine(program, inputStream, outputStream);
	machine.Run();

	return outputStream.str();
}

TEST_CASE("Acceptance tests from files", "[acceptance]")
{
	const fs::path testDir = fs::path(__FILE__).parent_path() / "programs";

	REQUIRE(fs::exists(testDir));
	REQUIRE(fs::is_directory(testDir));

	for (const auto& entry : fs::directory_iterator(testDir))
	{
		if (entry.is_regular_file() && entry.path().extension() == ".slop")
		{
			const fs::path& slopFile = entry.path();
			const fs::path stdoutFile = ReplaceExtension(slopFile, ".stdout");
			const fs::path errorFile = ReplaceExtension(slopFile, ".stderr");
			const fs::path stdinFile = ReplaceExtension(slopFile, ".stdin");

			const bool expectError = fs::exists(errorFile);
			const std::string testName = slopFile.stem().string();
			DYNAMIC_SECTION("Test case: " << testName)
			{
				try
				{
					std::string result = Run(slopFile, stdinFile);
					if (expectError)
					{
						FAIL("Ожидалась ошибка, но программа выполнилась успешно");
					}

					REQUIRE(fs::exists(stdoutFile));
					std::string expectedOutput = lex::ReadSourceFile(stdoutFile);
					REQUIRE(result == expectedOutput);
				}
				catch (const std::exception& e)
				{
					if (!expectError)
					{
						FAIL(std::string("Программа должна была завершиться успешно но возникла следующая ошибка\n") + e.what());
					}

					const std::string expectedError = lex::ReadSourceFile(errorFile);
					REQUIRE_THAT(e.what(), Catch::Matchers::ContainsSubstring(expectedError));
				}
			}
		}
	}
}