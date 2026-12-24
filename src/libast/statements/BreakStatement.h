#pragma once
#include "Statement.h"

#include "../IAstVisitor.h"
namespace ast
{
class BreakStatement final : public Statement
{
public:
	void Accept(IAstVisitor& visitor) override { visitor.Visit(*this); }
};
} // namespace ast
