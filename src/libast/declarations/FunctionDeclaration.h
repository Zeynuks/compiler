#pragma once

#include <memory>
#include <vector>

#include "ParameterDeclaration.h"

#include "../statements/Statement.h"
#include "./AbstractFunctionDeclaration.h"

namespace ast
{
class AbstractVariableDeclaration;

/**
 * Объявление функции. Тело функции - блок `{ ... }`
 * либо выражение после `=`, обёрнутое в ExpressionStatement.
 */
class FunctionDeclaration final : public AbstractFunctionDeclaration
{
	std::string m_typeName;
	std::vector<std::unique_ptr<ParameterDeclaration>> m_parameters;
	std::unique_ptr<Statement> m_body;

public:
	explicit FunctionDeclaration(
		std::string_view name,
		std::string_view typeName,
		std::vector<std::unique_ptr<ParameterDeclaration>>&& parameters,
		std::unique_ptr<Statement> body);

	bool HasTypeName() const;
	const std::string& TypeName() const;

	std::size_t ParameterCount() const override;
	const AbstractVariableDeclaration& Parameter(std::size_t index) const override;

	AbstractVariableDeclaration& Parameter(std::size_t index);

	const Statement& Body() const;
	Statement& Body();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
