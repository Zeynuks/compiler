#include "Program.h"

#include "IAstVisitor.h"

namespace ast
{
Program::Program(std::vector<std::unique_ptr<Declaration>>&& declarations)
	: m_declarations(std::move(declarations))
{
}

const std::vector<std::unique_ptr<Declaration>>& Program::Declarations() const
{
	return m_declarations;
}

void Program::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
