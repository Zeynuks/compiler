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
	}
	std::unreachable();
}

std::ostream& operator<<(std::ostream& os, BinaryOperation type)
{
	os << BinaryOperationName(type);
	return os;
}
} // namespace ast
