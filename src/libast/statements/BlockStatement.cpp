#include "BlockStatement.h"

#include "../IAstVisitor.h"

namespace ast
{
BlockStatement::BlockStatement(std::vector<std::unique_ptr<Statement>>&& statements)
	: m_statements(std::move(statements))
{
}

const std::vector<std::unique_ptr<Statement>>& BlockStatement::Statements() const
{
	return m_statements;
}

void BlockStatement::Accept(IAstVisitor& visitor)
{
	visitor.Visit(*this);
}
} // namespace ast
