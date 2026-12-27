#pragma once

#include <cstdint>
#include <variant>

#include "Expression.h"

namespace ast
{

using LiteralValue = std::variant<std::int32_t, double, bool>;

/**
 * Литеральное значение.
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
