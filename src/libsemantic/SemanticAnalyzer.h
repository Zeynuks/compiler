#pragma once

namespace ast
{
class Program;
}

namespace semantic
{
class SemanticAnalyzer final
{
public:
	void Analyze(ast::Program& program);
};
} // namespace semantic
