#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Expression.h"

#include "../attributes/AstAttribute.h"

namespace ast
{
class AbstractFunctionDeclaration;

/**
 * Выражение вызова функции со списком аргументов.
 */
class FunctionCallExpression final : public Expression
{
	std::string m_name;
	std::vector<std::unique_ptr<Expression>> m_arguments;
	AstAttribute<std::reference_wrapper<const AbstractFunctionDeclaration>> m_function;

public:
	explicit FunctionCallExpression(std::string_view name, std::vector<std::unique_ptr<Expression>>&& arguments);

	const std::string& Name() const;
	const std::vector<std::unique_ptr<Expression>>& Arguments() const;

	const AbstractFunctionDeclaration& Function() const;
	void InitFunction(const AbstractFunctionDeclaration& function);

	void Accept(IAstVisitor& visitor) override;
};

} // namespace ast
