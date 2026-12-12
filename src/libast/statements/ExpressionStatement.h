#pragma once

#include <memory>

#include "Statement.h"

#include "../expressions/Expression.h"

namespace ast
{
/**
 * Инструкция, состоящая из одного выражения.
 */
class ExpressionStatement final : public Statement
{
	std::unique_ptr<Expression> m_expression;

public:
	explicit ExpressionStatement(std::unique_ptr<Expression>&& expression);

	const Expression& GetExpression() const;
	Expression& GetExpression();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
