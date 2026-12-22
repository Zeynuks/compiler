#pragma once

#include "AbstractVariableDeclaration.h"

namespace ast
{
/**
 * Объявление параметра функции.
 */
class ParameterDeclaration final : public AbstractVariableDeclaration
{
	std::string m_typeName;
	AstAttribute<types::ValueType> m_declaredType;

public:
	explicit ParameterDeclaration(std::string_view name, std::string_view typeName);

	const std::string& TypeName() const;

	types::ValueType DeclaredType() const;
	void InitDeclaredType(types::ValueType type);

	bool IsMutable() const override { return true; }
	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
