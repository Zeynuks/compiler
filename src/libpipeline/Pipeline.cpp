#include "Pipeline.h"

#include <utility>

#include "libcodegen/VmCodegen.h"
#include "libparse/Parser.h"
#include "libsemantic/SemanticAnalyzer.h"
#include "libvm/VirtualMachine.h"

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

void Run(std::string source, std::istream& input, std::ostream& output)
{
	const auto program = Compile(std::move(source));
	vm::VirtualMachine machine(program, input, output);
	machine.Run();
}

} // namespace pipeline
