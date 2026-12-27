#pragma once

#include <memory>

#include "Expression.h"
#include "UnaryOperation.h"

namespace ast
{
class UnaryOperationExpression final : public Expression
{
	UnaryOperation m_operation;
	std::unique_ptr<Expression> m_operand;

public:
	UnaryOperation Operation() const { return m_operation; }
	UnaryOperationExpression(UnaryOperation operation, std::unique_ptr<Expression>&& operand);

	const Expression& Operand() const;
	Expression& Operand();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
