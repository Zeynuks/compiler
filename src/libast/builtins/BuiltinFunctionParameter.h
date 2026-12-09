#pragma once

#include <string_view>

#include "libtypes/ValueType.h"

#include "../declarations/AbstractVariableDeclaration.h"

namespace ast
{
class BuiltinFunctionParameter : public AbstractVariableDeclaration
{
public:
	explicit BuiltinFunctionParameter(std::string_view name, types::ValueType type);

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
