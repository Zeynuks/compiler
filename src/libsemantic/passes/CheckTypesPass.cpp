#include "CheckTypesPass.h"

#include <format>
#include <stdexcept>
#include <string_view>
#include <variant>

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryOperationExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/ForStatement.h"
#include "libast/statements/IfStatement.h"
#include "libast/statements/ReturnStatement.h"
#include "libast/statements/WhileStatement.h"

namespace semantic
{
namespace
{
using types::ValueType;
void RequireType(const ast::Expression& expression, ValueType expected, std::string_view context)
{
	if (!expression.ResultType().IsSameAs(expected))
	{
		const auto location = expression.Location();
		throw std::runtime_error(std::format("{}:{}: Type mismatch in {}: expected {}, got {}",
			location.line, location.column, context, expected, expression.ResultType()));
	}
}
void RequireNumber(ValueType type)
{
	if (!type.IsDouble() && !type.IsInt())
	{
		throw std::runtime_error(std::format("Type mismatch: expected number, got {}", type));
	}
}
} // namespace
void CheckTypesPass::Visit(ast::FunctionDeclaration& function)
{
	AbstractPass::Visit(function);
	if (const auto* body = function.ExpressionBody())
	{
		if (!function.HasTypeName())
		{
			function.InitResultType(body->ResultType());
		}
		else if (!body->ResultType().IsSameAs(function.ResultType()))
		{
			throw std::runtime_error(std::format("Invalid result type for '{}'", function.Name()));
		}
	}
}
void CheckTypesPass::Visit(ast::ReturnStatement& statement)
{
	AbstractPass::Visit(statement);
	const auto* value = statement.GetExpression();
	const auto expected = CurrentFunction()->ResultType();
	if ((value == nullptr) != expected.IsUnit() || (value != nullptr && !value->ResultType().IsSameAs(expected)))
	{
		throw std::runtime_error(std::format("Invalid return value for '{}'", CurrentFunction()->Name()));
	}
}
void CheckTypesPass::Visit(ast::LiteralExpression& expression)
{
	const auto value = expression.Value();
	if (std::holds_alternative<bool>(value))
	{
		expression.InitResultType(ValueType::GetBoolean());
	}
	else if (std::holds_alternative<double>(value))
	{
		expression.InitResultType(ValueType::GetDouble());
	}
	else
	{
		expression.InitResultType(ValueType::GetInt());
	}
}
void CheckTypesPass::Visit(ast::VariableExpression& variable)
{
	variable.InitResultType(variable.Variable().ResultType());
}
void CheckTypesPass::Visit(ast::PropertyDeclaration& property)
{
	AbstractPass::Visit(property);
	if (const auto* initializer = property.Initializer())
	{
		RequireType(*initializer, property.ResultType(), "initializer");
	}
}
void CheckTypesPass::Visit(ast::AssignmentStatement& statement)
{
	AbstractPass::Visit(statement);
	const auto& target = statement.GetVariable();
	if (!target.Variable().IsMutable())
	{
		throw std::runtime_error(std::format("Cannot assign to immutable property '{}'", target.Name()));
	}
	RequireType(statement.GetExpression(), target.ResultType(), "assignment");
}
void CheckTypesPass::Visit(ast::FunctionCallExpression& call)
{
	const auto& function = call.Function();
	if (function.ParameterCount() != call.Arguments().size())
	{
		throw std::runtime_error(std::format("{}:{}: Expected {} argument(s) for '{}', got {}", call.Location().line, call.Location().column, function.ParameterCount(), call.Name(), call.Arguments().size()));
	}
	AbstractPass::Visit(call);
	for (std::size_t i = 0; i < function.ParameterCount(); ++i)
	{
		const auto& argument = *call.Arguments()[i];
		if (call.Name() == ast::PRINTLN)
		{
			if (argument.ResultType().IsUnit())
			{
				throw std::runtime_error("Type mismatch: cannot print Unit");
			}
		}
		else
		{
			RequireType(argument, function.Parameter(i).ResultType(), "function argument");
		}
	}
	call.InitResultType(function.ResultType());
}
void CheckTypesPass::Visit(ast::UnaryOperationExpression& expression)
{
	AbstractPass::Visit(expression);
	const auto type = expression.Operand().ResultType();
	if (expression.Operation() == ast::UnaryOperation::Not)
	{
		RequireType(expression.Operand(), ValueType::GetBoolean(), "unary operation");
	}
	else
	{
		RequireNumber(type);
	}
	expression.InitResultType(type);
}
void CheckTypesPass::Visit(ast::BinaryOperationExpression& expression)
{
	AbstractPass::Visit(expression);
	const auto type = expression.Left().ResultType();
	auto resultType = ValueType::GetBoolean();
	using enum ast::BinaryOperation;
	switch (expression.Operation())
	{
	case And:
	case Or:
		RequireType(expression.Left(), ValueType::GetBoolean(), "left operand");
		break;
	case Equal:
	case NotEqual:
		if (type.IsUnit())
		{
			throw std::runtime_error("Type mismatch: cannot compare Unit");
		}
		break;
	case LessThan:
	case LessThanOrEqual:
	case GreaterThan:
	case GreaterThanOrEqual:
		RequireNumber(type);
		break;
	case Remainder:
		RequireType(expression.Left(), ValueType::GetInt(), "left operand");
		resultType = type;
		break;
	case Add:
	case Subtract:
	case Multiply:
	case Divide:
		RequireNumber(type);
		resultType = type;
		break;
	}
	const auto rightType = expression.Right().ResultType();
	if (!rightType.IsSameAs(type))
	{
		const auto location = expression.Location();
		throw std::runtime_error(std::format("{}:{}: Type mismatch: expected {}, got {} for right operand of '{}'",
			location.line, location.column, type, rightType, expression.Operation()));
	}
	expression.InitResultType(resultType);
}
void CheckTypesPass::Visit(ast::IfStatement& statement)
{
	AbstractPass::Visit(statement);
	RequireType(statement.Condition(), ValueType::GetBoolean(), "condition");
}
void CheckTypesPass::Visit(ast::WhileStatement& statement)
{
	AbstractPass::Visit(statement);
	RequireType(statement.Condition(), ValueType::GetBoolean(), "condition");
}
void CheckTypesPass::Visit(ast::ForStatement& statement)
{
	AbstractPass::Visit(statement);
	RequireType(statement.Lower(), ValueType::GetInt(), "lower bound");
	RequireType(statement.Upper(), ValueType::GetInt(), "upper bound");
}
} // namespace semantic
