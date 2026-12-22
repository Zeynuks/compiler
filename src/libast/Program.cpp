#include "Program.h"

#include "IAstVisitor.h"

namespace ast
{
Program::Program(Properties globals, Functions functions)
	: m_globals(std::move(globals))
	, m_functions(std::move(functions))
{
}

void Program::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
