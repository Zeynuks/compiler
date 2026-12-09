#pragma once

#include <memory>
#include <vector>

#include "Statement.h"

namespace ast
{
/**
 * Блок `{ ... }` - последовательность инструкций, выполняемых по порядку.
 */
class BlockStatement final : public Statement
{
	std::vector<std::unique_ptr<Statement>> m_statements;

public:
	explicit BlockStatement(std::vector<std::unique_ptr<Statement>>&& statements);

	const std::vector<std::unique_ptr<Statement>>& Statements() const;

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
