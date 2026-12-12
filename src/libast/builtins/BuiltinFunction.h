#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

#include "BuiltinFunctionParameter.h"

#include "../declarations/AbstractFunctionDeclaration.h"

namespace ast
{
class BuiltinFunction final : public AbstractFunctionDeclaration
{
	std::vector<BuiltinFunctionParameter> m_parameters;

public:
	explicit BuiltinFunction(
		std::string_view name,
		std::vector<BuiltinFunctionParameter>&& parameters,
		types::ValueType resultType);

	std::size_t ParameterCount() const override;
	const AbstractVariableDeclaration& Parameter(std::size_t index) const override;

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
