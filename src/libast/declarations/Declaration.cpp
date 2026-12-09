#include "Declaration.h"

namespace ast
{
types::ValueType Declaration::ResultType() const
{
	return m_resultType.Get();
}

void Declaration::InitResultType(types::ValueType type)
{
	m_resultType.Init(type);
}
} // namespace ast
