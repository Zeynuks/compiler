#pragma once

#include <functional>
#include <string>

#include "Expression.h"

#include "../attributes/AstAttribute.h"

namespace ast
{
class AbstractVariableDeclaration;
class VariableExpression final : public Expression
{
	std::string m_name;
	AstAttribute<std::reference_wrapper<const AbstractVariableDeclaration>> m_variable;

public:
	explicit VariableExpression(std::string_view name);

	const std::string& Name() const;

	const AbstractVariableDeclaration& Variable() const { return m_variable.Get(); }
	void InitVariable(const AbstractVariableDeclaration& variable) { m_variable.Init(variable); }
	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast