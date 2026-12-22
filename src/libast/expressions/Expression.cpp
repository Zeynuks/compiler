#include "Expression.h"

namespace ast
{

types::ValueType Expression::ResultType() const
{
	return m_resultType.Get();
}

void Expression::InitResultType(types::ValueType value)
{
	m_resultType.Init(value);
}

} // namespace ast
