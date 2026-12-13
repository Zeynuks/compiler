#pragma once

#include "../AstNode.h"
#include "../attributes/AstAttribute.h"
#include "libtypes/ValueType.h"

namespace ast
{

/**
 * Абстрактный подкласс выражения.
 */
class Expression : public AstNode
{
	AstAttribute<types::ValueType> m_resultType;

public:
	/// Возвращает тип результата выражения.
	types::ValueType ResultType() const;

	/// Устанавливает тип результата выражения.
	void InitResultType(types::ValueType value);
};

} // namespace ast
