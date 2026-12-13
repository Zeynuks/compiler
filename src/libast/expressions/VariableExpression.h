#pragma once

#include <string>

#include "Expression.h"

namespace ast
{
class VariableExpression final : public Expression
{
	std::string m_name;

public:
	explicit VariableExpression(std::string_view name);

	const std::string& Name() const;

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast