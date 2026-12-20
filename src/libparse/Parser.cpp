#include "Parser.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryMinusExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/ExpressionStatement.h"
#include "libast/statements/ReturnStatement.h"
#include "libtypes/ValueType.h"

namespace parse
{
namespace
{

using lex::TokenType;
constexpr std::size_t MAX_EXPRESSION_DEPTH = 512;

/**
 * Создаёт узел выражения и сразу устанавливает ему тип Int.
 */
template <class T, class... Args>
std::unique_ptr<ast::Expression> MakeIntExpression(Args&&... args)
{
	auto expression = std::make_unique<T>(std::forward<Args>(args)...);
	expression->InitResultType(types::ValueType::GetInt());
	return expression;
}

} // namespace

/**
 * Инициализирует лексер и читает первый токен.
 */
Parser::Parser(std::string source)
	: m_lexer(std::move(source))
{
	Advance();
}

/*
 * Разбирает последовательность объявлений верхнего уровня.
 * Программа должна содержать функцию main.
 */
std::unique_ptr<ast::Program> Parser::ParseProgram()
{
	ParseSeparator();

	std::vector<std::unique_ptr<ast::Declaration>> declarations;
	bool hasMain = false;

	while (m_token.type != TokenType::EndOfFile)
	{
		if (m_token.type == TokenType::Val || m_token.type == TokenType::Var)
		{
			declarations.push_back(ParsePropertyDeclaration());
		}
		else if (m_token.type == TokenType::Fun)
		{
			auto function = ParseFunctionDeclaration();
			if (m_functions.contains(function->Name()))
			{
				Fail(std::format("Function '{}' is already declared", function->Name()));
			}

			m_functions.emplace(function->Name(), function.get());

			if (function->Name() == "main")
			{
				if (hasMain)
					Fail("Duplicate main function");

				hasMain = true;
			}

			declarations.push_back(std::move(function));
		}
		else
		{
			Unexpected("a top-level declaration");
		}

		if (m_token.type != TokenType::EndOfFile && !ParseSeparator())
			Unexpected("a separator or EndOfFile");
	}

	if (!hasMain)
		Fail("Missing main function");

	return std::make_unique<ast::Program>(std::move(declarations));
}

/**
 * Разбирает объявление функции с параметрами и необязательным типом результата.
 */
std::unique_ptr<ast::FunctionDeclaration> Parser::ParseFunctionDeclaration()
{
	Match(TokenType::Fun);

	Expect(TokenType::Identifier);
	const auto name = std::get<std::string>(m_token.value);
	Advance();

	Match(TokenType::LeftParen);

	std::vector<std::unique_ptr<ast::ParameterDeclaration>> parameters;

	if (m_token.type != TokenType::RightParen)
	{
		parameters.push_back(ParseParameterDeclaration());

		while (Accept(TokenType::Comma))
		{
			parameters.push_back(ParseParameterDeclaration());
		}
	}

	Match(TokenType::RightParen);

	std::string typeName;
	auto resultType = types::ValueType::GetUnit();

	if (Accept(TokenType::Colon))
	{
		if (Accept(TokenType::IntType))
		{
			typeName = "Int";
			resultType = types::ValueType::GetInt();
		}
		else if (Accept(TokenType::UnitType))
		{
			typeName = "Unit";
		}
		else
		{
			Unexpected("Int or Unit");
		}
	}

	std::unique_ptr<ast::Statement> body;

	if (Accept(TokenType::Assign))
	{
		auto expression = ParseExpression();

		if (typeName.empty())
			resultType = expression->ResultType();

		body = std::make_unique<ast::ExpressionStatement>(
			std::move(expression));
	}
	else
	{
		body = ParseBlock();
	}

	auto function = std::make_unique<ast::FunctionDeclaration>(
		name,
		typeName,
		std::move(parameters),
		std::move(body));

	function->InitResultType(resultType);
	return function;
}

/**
 * Разбирает правило `block = "{" statements "}" ;`.
 */
std::unique_ptr<ast::BlockStatement> Parser::ParseBlock()
{
	Match(TokenType::LeftBrace);
	auto statements = ParseStatements();
	Match(TokenType::RightBrace);
	return std::make_unique<ast::BlockStatement>(std::move(statements));
}

/**
 * Разбирает правило `statements = [ separator ] [ statement { separator statement } [ separator ] ] ;`.
 */
std::vector<std::unique_ptr<ast::Statement>> Parser::ParseStatements()
{
	std::vector<std::unique_ptr<ast::Statement>> statements;
	ParseSeparator();
	while (m_token.type != TokenType::RightBrace)
	{
		auto statement = ParseStatement();
		if (statement) {
			statements.push_back(std::move(statement));
		}
		if (!ParseSeparator())
		{
			Expect(TokenType::RightBrace, "a separator or RightBrace");
		}
	}
	return statements;
}

/**
 * Разбирает правило `statement = property_declaration | return_statement | expression [ assignment_operator expression ]`.
 * В этой итерации поддерживаются объявления свойств, выражения и присваивание через оператор "=".
 */
std::unique_ptr<ast::Statement> Parser::ParseStatement()
{
	if (m_token.type == TokenType::Return)
	{
		return ParseReturnStatement();
	}

	if (m_token.type == TokenType::Val || m_token.type == TokenType::Var)
	{
		return ParsePropertyDeclaration();
	}

	auto expression = ParseExpression();

	if (!Accept(TokenType::Assign))
	{
		if (dynamic_cast<ast::LiteralExpression*>(expression.get()) != nullptr)
		{
			return nullptr;
		}
		return std::make_unique<ast::ExpressionStatement>(std::move(expression));
	}

	auto* variable = dynamic_cast<ast::VariableExpression*>(expression.get());
	if (variable == nullptr)
	{
		Fail("Assignment target must be a variable");
	}

	expression.release();
	auto variableExpression = std::unique_ptr<ast::VariableExpression>(variable);

	auto value = ParseExpression();
	RequireInteger(*value);

	return std::make_unique<ast::AssignmentStatement>(
		std::move(variableExpression),
		std::move(value));
}

/**
 * Разбирает правило `expression = disjunction ;`.
 * Для арифметических выражений рекурсивный спуск сразу переходит к additive_expression.
 */
std::unique_ptr<ast::Expression> Parser::ParseExpression() // NOLINT(misc-no-recursion)
{
	return ParseAdditiveExpression();
}

// Разбирает правило `additive_expression = multiplicative_expression { ( "+" | "-" ) multiplicative_expression } ;`.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParseAdditiveExpression()
{
	auto left = ParseMultiplicativeExpression();
	while (m_token.type == TokenType::Plus || m_token.type == TokenType::Minus)
	{
		RequireInteger(*left);
		const auto operation = m_token.type == TokenType::Plus ? ast::BinaryOperation::Add : ast::BinaryOperation::Subtract;
		Advance();
		auto right = ParseMultiplicativeExpression();
		RequireInteger(*right);
		left = MakeIntExpression<ast::BinaryOperationExpression>(std::move(left), operation, std::move(right));
	}
	return left;
}

// Разбирает правило `multiplicative_expression = prefix_unary_expression { ( "*" | "/" | "%" ) prefix_unary_expression } ;`.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParseMultiplicativeExpression()
{
	auto left = ParsePrefixUnaryExpression();
	while (true)
	{
		ast::BinaryOperation operation{};
		switch (m_token.type)
		{
		case TokenType::Multiply:
			operation = ast::BinaryOperation::Multiply;
			break;
		case TokenType::Divide:
			operation = ast::BinaryOperation::Divide;
			break;
		case TokenType::Modulo:
			operation = ast::BinaryOperation::Remainder;
			break;
		default:
			return left;
		}
		RequireInteger(*left);
		Advance();
		auto right = ParsePrefixUnaryExpression();
		RequireInteger(*right);
		left = MakeIntExpression<ast::BinaryOperationExpression>(std::move(left), operation, std::move(right));
	}
}

/**
 * Разбирает правило `prefix_unary_expression = { "-" | "+" | "!" } postfix_unary_expression ;`.
 * В этой итерации поддерживаются унарные плюс и минус.
 * Унарный плюс не меняет значение, поэтому в AST для него нет отдельного узла.
 */
std::unique_ptr<ast::Expression> Parser::ParsePrefixUnaryExpression() // NOLINT(misc-no-recursion)
{
	if (m_expressionDepth == MAX_EXPRESSION_DEPTH)
	{
		Fail("Expression nesting limit exceeded");
	}
	++m_expressionDepth;

	std::unique_ptr<ast::Expression> result;
	if (Accept(TokenType::Plus))
	{
		result = ParsePrefixUnaryExpression();
		RequireInteger(*result);
	}
	else if (Accept(TokenType::Minus))
	{
		auto operand = ParsePrefixUnaryExpression();
		RequireInteger(*operand);
		result = MakeIntExpression<ast::UnaryMinusExpression>(std::move(operand));
	}
	else
	{
		result = ParsePostfixUnaryExpression();
	}

	--m_expressionDepth;
	return result;
}

/**
 * Разбирает правило `postfix_unary_expression = primary_expression { member_access | indexing_suffix | call_suffix } ;`.
 * Идентификатор без скобок считается обращением к переменной.
 * Если после идентификатора идут скобки, разбирается вызов встроенной функции.
 */
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParsePostfixUnaryExpression()
{
	if (m_token.type != TokenType::Identifier)
	{
		return ParsePrimaryExpression();
	}

	const auto name = std::get<std::string>(m_token.value);
	Advance();

	if (m_token.type == TokenType::LeftParen)
	{
		const auto* builtin = ast::FindBuiltinFunction(name);

		if (builtin != nullptr)
		{
			return ParseCallSuffix(*builtin);
		}

		const auto it = m_functions.find(name);
		if (it == m_functions.end())
		{
			Fail(std::format("Unknown function '{}'", name));
		}

		return ParseUserFunctionCall(*it->second);
	}

	auto expression = std::make_unique<ast::VariableExpression>(name);
	expression->InitResultType(types::ValueType::GetInt());
	return expression;
}

/**
 * Разбирает целый литерал и выражение в скобках из правила primary_expression.
 * Вариант identifier обрабатывается в ParsePostfixUnaryExpression.
 */
std::unique_ptr<ast::Expression> Parser::ParsePrimaryExpression() // NOLINT(misc-no-recursion)
{
	switch (m_token.type)
	{
	case TokenType::IntLiteral: {
		auto literal = MakeIntExpression<ast::LiteralExpression>(std::get<std::int32_t>(m_token.value));
		Advance();
		return literal;
	}
	case TokenType::LeftParen: {
		Advance();
		auto expression = ParseExpression();
		Match(TokenType::RightParen);
		return expression;
	}
	default:
		Unexpected("an integer expression");
	}
}

/**
 * Разбирает правило `call_suffix = "(" [ expression { "," expression } ] ")" ;`.
 * Проверяет число и тип аргументов встроенной функции.
 */
std::unique_ptr<ast::Expression> Parser::ParseCallSuffix(const ast::BuiltinFunction& function) // NOLINT(misc-no-recursion)
{
	Match(TokenType::LeftParen);
	std::vector<std::unique_ptr<ast::Expression>> arguments;
	for (bool hasArgument = m_token.type != TokenType::RightParen; hasArgument; hasArgument = Accept(TokenType::Comma))
	{
		arguments.push_back(ParseExpression());
		RequireInteger(*arguments.back());
	}

	Expect(TokenType::RightParen);
	if (arguments.size() != function.ParameterCount())
	{
		Fail(std::format("Expected {} argument for '{}', got {}", function.ParameterCount(), function.Name(), arguments.size()));
	}
	Advance();

	auto call = std::make_unique<ast::FunctionCallExpression>(function.Name(), std::move(arguments));
	call->InitFunction(function);
	call->InitResultType(function.ResultType());
	return call;
}

/**
 * Проверяет, что выражение имеет тип Int.
 */
void Parser::RequireInteger(const ast::Expression& expression) const
{
	if (!expression.ResultType().IsInt())
	{
		Fail("Expected an Int operand");
	}
}

/**
 * Разбирает правило `separator = ( ";" | newline ) { ";" | newline } ;`.
 * Возвращает true, если прочитан хотя бы один разделитель.
 */
bool Parser::ParseSeparator()
{
	bool found = false;
	while (m_token.type == TokenType::Semicolon || m_token.type == TokenType::Newline)
	{
		Advance();
		found = true;
	}
	return found;
}

/**
 * Читает следующий токен и сообщает о лексической ошибке.
 */
void Parser::Advance()
{
	m_token = m_lexer.ParseToken();
	if (m_token.type == TokenType::Error)
	{
		Fail(std::format("Invalid token {}", std::get<std::string>(m_token.value)));
	}
}

/**
 * Поглощает текущий токен, если он соответствует указанному типу.
 */
bool Parser::Accept(TokenType type)
{
	if (m_token.type != type)
	{
		return false;
	}
	Advance();
	return true;
}

/**
 * Проверяет тип текущего токена и использует заданное описание в диагностике.
 */
void Parser::Expect(TokenType type, std::string_view description) const
{
	if (m_token.type != type)
	{
		Unexpected(description);
	}
}

/**
 * Проверяет тип текущего токена и использует имя типа в диагностике.
 */
void Parser::Expect(TokenType type) const
{
	Expect(type, lex::ToString(type));
}

/**
 * Проверяет и поглощает токен указанного типа.
 */
void Parser::Match(TokenType type)
{
	Expect(type);
	Advance();
}

/**
 * Проверяет и поглощает идентификатор с указанным именем.
 */
void Parser::MatchIdentifier(std::string_view expectedName)
{
	Expect(TokenType::Identifier);
	if (const auto& name = std::get<std::string>(m_token.value); name != expectedName)
	{
		Fail(std::format("Expected '{}', got '{}'", expectedName, name));
	}
	Advance();
}

/**
 * Сообщает о неожиданном типе токена.
 */
[[noreturn]] void Parser::Unexpected(std::string_view expected) const
{
	Fail(std::format("Expected {}, got {}", expected, lex::ToString(m_token.type)));
}

/**
 * Завершает разбор исключением с координатами текущего токена.
 */
[[noreturn]] void Parser::Fail(std::string_view message) const
{
	throw std::runtime_error(std::format("{}:{}: {}", m_token.location.line, m_token.location.column, message));
}

/**
 * Разбирает объявление свойства: property_declaration = immutable_property | mutable_property
 */
std::unique_ptr<ast::PropertyDeclaration> Parser::ParsePropertyDeclaration()
{
	const bool isMutable = m_token.type == TokenType::Var;
	Advance();

	Expect(TokenType::Identifier);
	const auto name = std::get<std::string>(m_token.value);
	Advance();

	Match(TokenType::Colon);

	Expect(TokenType::IntType);
	const std::string typeName = "Int";
	Advance();

	std::unique_ptr<ast::Expression> initializer;

	if (Accept(TokenType::Assign))
	{
		initializer = ParseExpression();
		RequireInteger(*initializer);
	}
	else if (!isMutable)
	{
		Fail("Immutable property must have an initializer");
	}

	auto declaration = std::make_unique<ast::PropertyDeclaration>(
		name,
		typeName,
		isMutable,
		std::move(initializer));

	declaration->InitResultType(types::ValueType::GetInt());
	return declaration;
}

/**
 * Разбирает параметр функции: parameter = identifier ":" "Int" ;
 */
std::unique_ptr<ast::ParameterDeclaration> Parser::ParseParameterDeclaration()
{
	Expect(TokenType::Identifier);

	const auto name = std::get<std::string>(m_token.value);
	Advance();

	Match(TokenType::Colon);
	Match(TokenType::IntType);

	auto parameter = std::make_unique<ast::ParameterDeclaration>(name, "Int");
	parameter->InitDeclaredType(types::ValueType::GetInt());

	return parameter;
}

/**
 * Разбирает return_statement = "return" [ expression ] ;
 */
std::unique_ptr<ast::Statement> Parser::ParseReturnStatement()
{
	Match(TokenType::Return);

	if (m_token.type == TokenType::Newline || m_token.type == TokenType::Semicolon || m_token.type == TokenType::RightBrace)
	{
		return std::make_unique<ast::ReturnStatement>(nullptr);
	}

	auto expression = ParseExpression();
	RequireInteger(*expression);

	return std::make_unique<ast::ReturnStatement>(std::move(expression));
}

/**
 * Разбирает вызов пользовательской функции, проверяет количество и тип аргументов
 * и устанавливает тип результата вызова.
 */
std::unique_ptr<ast::Expression> Parser::ParseUserFunctionCall(const ast::FunctionDeclaration& function) // NOLINT(misc-no-recursion)
{
	Match(TokenType::LeftParen);

	std::vector<std::unique_ptr<ast::Expression>> arguments;

	if (m_token.type != TokenType::RightParen)
	{
		arguments.push_back(ParseExpression());
		RequireInteger(*arguments.back());

		while (Accept(TokenType::Comma))
		{
			arguments.push_back(ParseExpression());
			RequireInteger(*arguments.back());
		}
	}

	Match(TokenType::RightParen);

	if (arguments.size() != function.ParameterCount())
	{
		Fail(std::format(
			"Expected {} arguments for '{}', got {}",
			function.ParameterCount(),
			function.Name(),
			arguments.size()));
	}

	auto call = std::make_unique<ast::FunctionCallExpression>(
		function.Name(),
		std::move(arguments));

	call->InitFunction(function);
	call->InitResultType(function.ResultType());

	return call;
}

} // namespace parse
