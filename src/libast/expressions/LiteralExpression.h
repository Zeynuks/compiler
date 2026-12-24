#pragma once

#include <cstdint>

#include "Expression.h"

namespace ast
{

using LiteralValue = std::int32_t;

/**
 * Литеральное значение (целое число).
 */
class LiteralExpression final : public Expression
{
	LiteralValue m_value;

public:
	explicit LiteralExpression(LiteralValue value);

	LiteralValue Value() const;

	void Accept(IAstVisitor& visitor) override;
};

} // namespace ast
