#pragma once

#include <memory>
#include <variant>
#include <vector>

#include "ParameterDeclaration.h"

#include "../expressions/Expression.h"
#include "../statements/BlockStatement.h"
#include "./AbstractFunctionDeclaration.h"

namespace ast
{
class AbstractVariableDeclaration;

/**
 * Объявление функции. Тело функции - блок `{ ... }`
 * либо выражение после `=`.
 */
class FunctionDeclaration final : public AbstractFunctionDeclaration
{
public:
	using Body = std::variant<std::unique_ptr<Expression>, std::unique_ptr<BlockStatement>>;

private:
	std::string m_typeName;
	std::vector<std::unique_ptr<ParameterDeclaration>> m_parameters;
	Body m_body;

public:
	explicit FunctionDeclaration(
		std::string_view name,
		std::string_view typeName,
		std::vector<std::unique_ptr<ParameterDeclaration>>&& parameters,
		Body body);

	bool HasTypeName() const;
	const std::string& TypeName() const;

	std::size_t ParameterCount() const override;
	const AbstractVariableDeclaration& Parameter(std::size_t index) const override;

	AbstractVariableDeclaration& Parameter(std::size_t index);

	Expression* ExpressionBody();
	BlockStatement& BlockBody();

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
