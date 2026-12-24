#pragma once

#include <string_view>

#include "../declarations/AbstractVariableDeclaration.h"
#include "libtypes/ValueType.h"

namespace ast
{
class BuiltinFunctionParameter : public AbstractVariableDeclaration
{
public:
	explicit BuiltinFunctionParameter(std::string_view name, types::ValueType type);

	bool IsMutable() const override { return false; }
	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
