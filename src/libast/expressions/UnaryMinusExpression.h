#pragma once

#include <memory>

#include "Expression.h"

namespace ast
{
/**
 * Унарный минус. Унарный плюс отдельного узла не имеет: парсер возвращает его операнд как есть.
 */
class UnaryMinusExpression final : public Expression
{
	std::unique_ptr<Expression> m_operand;

public:
	explicit UnaryMinusExpression(std::unique_ptr<Expression>&& operand);

	const Expression& Operand() const;
	Expression& Operand();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
