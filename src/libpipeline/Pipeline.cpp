#include "Pipeline.h"

#include <utility>

#include "libparse/Parser.h"
#include "libcodegen/VmCodegen.h"

namespace pipeline
{

std::vector<vm::Instruction> Compile(std::string source)
{
	parse::Parser parser(std::move(source));
	const auto program = parser.ParseProgram();

	codegen::VmCodegen codegen;
	return codegen.Generate(*program);
}

} // namespace pipeline
