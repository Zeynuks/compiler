#pragma once

#include "../AstNode.h"
#include "../attributes/AstAttribute.h"
#include "libast/statements/Statement.h"
#include "libtypes/ValueType.h"

namespace ast
{
/**
 * Абстрактный подкласс объявления/определения.
 */
class Declaration : public Statement
{
	AstAttribute<types::ValueType> m_resultType;

public:
	types::ValueType ResultType() const;
	void InitResultType(types::ValueType type);
};
} // namespace ast
