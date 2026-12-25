#include "BinaryOperation.h"

#include <ostream>
#include <utility>

namespace ast
{
std::string_view BinaryOperationName(BinaryOperation operation)
{
	switch (operation)
	{
	case BinaryOperation::Add:
		return "+";
	case BinaryOperation::Subtract:
		return "-";
	case BinaryOperation::Multiply:
		return "*";
	case BinaryOperation::Divide:
		return "/";
	case BinaryOperation::Remainder:
		return "%";
	case BinaryOperation::Equal:
		return "==";
	case BinaryOperation::NotEqual:
		return "!=";
	case BinaryOperation::LessThan:
		return "<";
	case BinaryOperation::LessThanOrEqual:
		return "<=";
	case BinaryOperation::GreaterThan:
		return ">";
	case BinaryOperation::GreaterThanOrEqual:
		return ">=";
	case BinaryOperation::And:
		return "&&";
	case BinaryOperation::Or:
		return "||";
	}
	std::unreachable();
}

std::ostream& operator<<(std::ostream& os, BinaryOperation type)
{
	os << BinaryOperationName(type);
	return os;
}
} // namespace ast
