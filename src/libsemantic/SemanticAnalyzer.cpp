#include "SemanticAnalyzer.h"

#include "libast/Program.h"
#include "passes/CheckContextSensitiveRulesPass.h"
#include "passes/CheckTypesPass.h"
#include "passes/ResolveNamesPass.h"

namespace semantic
{
void SemanticAnalyzer::Analyze(ast::Program& program)
{
	ResolveNamesPass names;
	program.Accept(names);
	CheckTypesPass typesPass;
	program.Accept(typesPass);
	CheckContextSensitiveRulesPass context;
	program.Accept(context);
}
} // namespace semantic
