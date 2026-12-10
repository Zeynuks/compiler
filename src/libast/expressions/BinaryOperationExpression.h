#pragma once

#include <memory>

#include "BinaryOperation.h"
#include "Expression.h"

namespace ast
{
/**
 * Операция с двумя операндами.
 */
class BinaryOperationExpression final : public Expression
{
	std::unique_ptr<Expression> m_left;
	BinaryOperation m_operation;
	std::unique_ptr<Expression> m_right;

public:
	explicit BinaryOperationExpression(
		std::unique_ptr<Expression>&& left,
		BinaryOperation operation,
		std::unique_ptr<Expression>&& right);

	const Expression& Left() const;
	Expression& Left();

	BinaryOperation Operation() const;

	const Expression& Right() const;
	Expression& Right();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
