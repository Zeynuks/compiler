#include "Program.h"

#include "IAstVisitor.h"

namespace ast
{
Program::Program(Properties globals, Functions functions, std::vector<Declaration*> declarations)
	: m_globals(std::move(globals))
	, m_functions(std::move(functions))
	, m_declarations(std::move(declarations))
{
}

void Program::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
