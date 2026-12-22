#pragma once

#include "../AstNode.h"
#include "../attributes/AstAttribute.h"
#include "common/SourceLocation.h"
#include "libtypes/ValueType.h"

namespace ast
{

/**
 * Абстрактный подкласс выражения.
 */
class Expression : public AstNode
{
	AstAttribute<types::ValueType> m_resultType;
	AstAttribute<source::SourceLocation> m_location;

public:
	source::SourceLocation Location() const { return m_location.Get(); }
	void InitLocation(source::SourceLocation location) { m_location.Init(location); }

	/**
	 * Возвращает тип результата выражения.
	 */
	types::ValueType ResultType() const;

	/**
	 * Устанавливает тип результата выражения.
	 */
	void InitResultType(types::ValueType value);
};

} // namespace ast
