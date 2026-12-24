#pragma once

#include "AbstractVariableDeclaration.h"

namespace ast
{
/**
 * Объявление параметра функции.
 */
class ParameterDeclaration final : public AbstractVariableDeclaration
{
public:
	explicit ParameterDeclaration(std::string_view name, types::ValueType type);

	bool IsMutable() const override { return true; }
	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
