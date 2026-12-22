#pragma once

#include "Statement.h"

#include "../IAstVisitor.h"
#include "../declarations/PropertyDeclaration.h"

namespace ast
{
class PropertyStatement final : public Statement
{
	std::unique_ptr<PropertyDeclaration> m_property;

public:
	explicit PropertyStatement(std::unique_ptr<PropertyDeclaration> property)
		: m_property(std::move(property))
	{
	}
	PropertyDeclaration& Property() { return *m_property; }
	void Accept(IAstVisitor& visitor) override { visitor.Visit(*this); }
};
} // namespace ast
