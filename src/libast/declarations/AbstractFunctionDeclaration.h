#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "./Declaration.h"

namespace ast
{
class AbstractVariableDeclaration;

class AbstractFunctionDeclaration : public Declaration
{
	std::string m_name;

public:
	explicit AbstractFunctionDeclaration(std::string_view name);

	const std::string& Name() const;

	virtual std::size_t ParameterCount() const = 0;
	virtual const AbstractVariableDeclaration& Parameter(std::size_t index) const = 0;
};
} // namespace ast
