#pragma once

#include <memory>

#include "Statement.h"

#include "../expressions/Expression.h"
#include "../expressions/VariableExpression.h"

namespace ast
{
/**
 * Инструкция присваивания значения переменной.
 */
class AssignmentStatement final : public Statement
{
	std::unique_ptr<VariableExpression> m_variable;
	std::unique_ptr<Expression> m_expression;

public:
	AssignmentStatement(
		std::unique_ptr<VariableExpression>&& variable,
		std::unique_ptr<Expression>&& expression);

	const VariableExpression& GetVariable() const;
	Expression& GetExpression();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast