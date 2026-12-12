#include "Pipeline.h"

#include <utility>

#include "libcodegen/VmCodegen.h"
#include "libparse/Parser.h"
#include "libsemantic/SemanticAnalyzer.h"

namespace pipeline
{

std::vector<vm::Instruction> Compile(std::string source)
{
	parse::Parser parser(std::move(source));
	auto program = parser.ParseProgram();
	semantic::SemanticAnalyzer analyzer;
	analyzer.Analyze(*program);
	codegen::VmCodegen codegen;
	return codegen.Generate(*program);
}

} // namespace pipeline
