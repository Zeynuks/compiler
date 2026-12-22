#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "bytecode_utilities.h"

#include "liblex/SourceFile.h"
#include "libpipeline/Pipeline.h"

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
			bcutil::PrintBytecode(pipeline::Compile(lex::ReadSourceFile(sourceFile)));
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
