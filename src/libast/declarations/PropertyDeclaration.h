#pragma once

#include <memory>
#include <string>

#include "AbstractVariableDeclaration.h"

#include "../expressions/Expression.h"

namespace ast
{
/**
 * Объявление локального свойства (val/var).
 */
class PropertyDeclaration final : public AbstractVariableDeclaration
{
	std::string m_typeName;
	bool m_mutable;
	std::unique_ptr<Expression> m_initializer;

public:
	PropertyDeclaration(
		std::string_view name,
		std::string_view typeName,
		bool isMutable,
		std::unique_ptr<Expression>&& initializer);

	const std::string& TypeName() const;

	bool IsMutable() const;

	Expression* Initializer();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
