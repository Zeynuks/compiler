#pragma once

#include "../AstNode.h"
#include "../attributes/AstAttribute.h"
#include "libtypes/ValueType.h"

namespace ast
{
/**
 * Абстрактный подкласс объявления/определения.
 */
class Declaration : public AstNode
{
	AstAttribute<types::ValueType> m_resultType;

public:
	types::ValueType ResultType() const;
	void InitResultType(types::ValueType type);
};
} // namespace ast
