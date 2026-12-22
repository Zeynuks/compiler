#pragma once

#include <string>
#include <string_view>

#include "./Declaration.h"

namespace ast
{
class AbstractVariableDeclaration : public Declaration
{
	std::string m_name;

public:
	explicit AbstractVariableDeclaration(std::string_view name);

	const std::string& Name() const;
	virtual bool IsMutable() const = 0;
};
} // namespace ast
