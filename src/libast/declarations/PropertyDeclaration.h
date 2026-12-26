#pragma once

#include <memory>

#include "AbstractVariableDeclaration.h"

#include "../expressions/Expression.h"

namespace ast
{
/**
 * Объявление свойства (val/var).
 */
class PropertyDeclaration final : public AbstractVariableDeclaration
{
	bool m_mutable;
	std::unique_ptr<Expression> m_initializer;

public:
	PropertyDeclaration(
		std::string_view name,
		bool isMutable,
		std::unique_ptr<Expression>&& initializer);

	bool IsMutable() const override;

	Expression* Initializer();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
