#include "Parser.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "libtypes/ValueType.h"

#include "libast/builtins/BuiltinFunctions.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryMinusExpression.h"
#include "libast/statements/ExpressionStatement.h"

namespace parse
{
namespace
{

using lex::TokenType;
constexpr std::size_t MAX_EXPRESSION_DEPTH = 512;

// Создаёт узел выражения и сразу устанавливает ему тип Int.
template <class T, class... Args>
std::unique_ptr<ast::Expression> MakeIntExpression(Args&&... args)
{
	auto expression = std::make_unique<T>(std::forward<Args>(args)...);
	expression->InitResultType(types::ValueType::GetInt());
	return expression;
}

} // namespace

// Инициализирует лексер и читает первый токен.
Parser::Parser(std::string source)
	: m_lexer(std::move(source))
{
	Advance();
}

// Разбирает правило `program = [ separator ] [ top_level_declaration { separator top_level_declaration } [ separator ] ] end_of_file ;`.
// В этой итерации программа состоит из одного объявления функции main.
std::unique_ptr<ast::Program> Parser::ParseProgram()
{
	ParseSeparator();
	std::vector<std::unique_ptr<ast::Declaration>> declarations;
	declarations.push_back(ParseFunctionDeclaration());
	ParseSeparator();
	Expect(TokenType::EndOfFile);
	return std::make_unique<ast::Program>(std::move(declarations));
}

// Разбирает правило `function_declaration = "fun" identifier "(" [ parameter { "," parameter } ] ")" [ ":" type ] ( block | "=" expression ) ;`.
// Для main поддерживается пустой список параметров и необязательный тип Unit.
std::unique_ptr<ast::FunctionDeclaration> Parser::ParseFunctionDeclaration()
{
	Match(TokenType::Fun);
	MatchIdentifier("main");
	Match(TokenType::LeftParen);
	Match(TokenType::RightParen);
	std::string typeName;
	if (Accept(TokenType::Colon))
	{
		Match(TokenType::UnitType);
		typeName = "Unit";
	}

	std::unique_ptr<ast::Statement> body;
	auto resultType = types::ValueType::GetUnit();
	if (Accept(TokenType::Assign))
	{
		auto expression = ParseExpression();
		if (typeName.empty())
		{
			resultType = expression->ResultType();
		}
		body = std::make_unique<ast::ExpressionStatement>(std::move(expression));
	}
	else
	{
		body = ParseBlock();
	}

	auto function = std::make_unique<ast::FunctionDeclaration>("main", typeName, std::vector<std::unique_ptr<ast::ParameterDeclaration>>{}, std::move(body));
	function->InitResultType(resultType);
	return function;
}

// Разбирает правило `block = "{" statements "}" ;`.
std::unique_ptr<ast::BlockStatement> Parser::ParseBlock()
{
	Match(TokenType::LeftBrace);
	auto statements = ParseStatements();
	Match(TokenType::RightBrace);
	return std::make_unique<ast::BlockStatement>(std::move(statements));
}

// Разбирает правило `statements = [ separator ] [ statement { separator statement } [ separator ] ] ;`.
std::vector<std::unique_ptr<ast::Statement>> Parser::ParseStatements()
{
	std::vector<std::unique_ptr<ast::Statement>> statements;
	ParseSeparator();
	while (m_token.type != TokenType::RightBrace)
	{
		statements.push_back(ParseStatement());
		if (!ParseSeparator())
		{
			Expect(TokenType::RightBrace, "a separator or RightBrace");
		}
	}
	return statements;
}

// Разбирает правило `statement = property_declaration | control_structure_body ;`.
// Из вариантов control_structure_body поддерживается выражение.
std::unique_ptr<ast::Statement> Parser::ParseStatement()
{
	return std::make_unique<ast::ExpressionStatement>(ParseExpression());
}

// Разбирает правило `expression = disjunction ;`.
// Для арифметических выражений рекурсивный спуск сразу переходит к additive_expression.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParseExpression()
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

// Разбирает правило `prefix_unary_expression = { "-" | "+" | "!" } postfix_unary_expression ;`.
// В этой итерации поддерживаются унарные плюс и минус.
// Унарный плюс не меняет значение, поэтому в AST для него нет отдельного узла.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParsePrefixUnaryExpression()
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

// Разбирает правило `postfix_unary_expression = primary_expression { member_access | indexing_suffix | call_suffix } ;`.
// Из постфиксных операций поддерживается вызов функции read или println по имени.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParsePostfixUnaryExpression()
{
	if (m_token.type != TokenType::Identifier)
	{
		return ParsePrimaryExpression();
	}

	const auto name = std::get<std::string>(m_token.value);
	const auto* function = ast::FindBuiltinFunction(name);
	if (function == nullptr)
	{
		Fail(std::format("Unknown function '{}'", name));
	}
	Advance();
	return ParseCallSuffix(*function);
}

// Разбирает целый литерал и выражение в скобках из правила primary_expression.
// Вариант identifier обрабатывается в ParsePostfixUnaryExpression.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParsePrimaryExpression()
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

// Разбирает правило `call_suffix = "(" [ expression { "," expression } ] ")" ;`.
// Проверяет число и тип аргументов встроенной функции.
// NOLINTNEXTLINE(misc-no-recursion)
std::unique_ptr<ast::Expression> Parser::ParseCallSuffix(const ast::BuiltinFunction& function)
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

// Проверяет, что выражение имеет тип Int.
void Parser::RequireInteger(const ast::Expression& expression) const
{
	if (!expression.ResultType().IsInt())
	{
		Fail("Expected an Int operand");
	}
}

// Разбирает правило `separator = ( ";" | newline ) { ";" | newline } ;`.
// Возвращает true, если прочитан хотя бы один разделитель.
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

// Читает следующий токен и сообщает о лексической ошибке.
void Parser::Advance()
{
	m_token = m_lexer.ParseToken();
	if (m_token.type == TokenType::Error)
	{
		Fail(std::format("Invalid token {}", std::get<std::string>(m_token.value)));
	}
}

// Поглощает текущий токен, если он соответствует указанному типу.
bool Parser::Accept(TokenType type)
{
	if (m_token.type != type)
	{
		return false;
	}
	Advance();
	return true;
}

// Проверяет тип текущего токена и использует заданное описание в диагностике.
void Parser::Expect(TokenType type, std::string_view description) const
{
	if (m_token.type != type)
	{
		Unexpected(description);
	}
}

// Проверяет тип текущего токена и использует имя типа в диагностике.
void Parser::Expect(TokenType type) const
{
	Expect(type, lex::ToString(type));
}

// Проверяет и поглощает токен указанного типа.
void Parser::Match(TokenType type)
{
	Expect(type);
	Advance();
}

// Проверяет и поглощает идентификатор с указанным именем.
void Parser::MatchIdentifier(std::string_view expectedName)
{
	Expect(TokenType::Identifier);
	if (const auto& name = std::get<std::string>(m_token.value); name != expectedName)
	{
		Fail(std::format("Expected '{}', got '{}'", expectedName, name));
	}
	Advance();
}

// Сообщает о неожиданном типе токена.
[[noreturn]] void Parser::Unexpected(std::string_view expected) const
{
	Fail(std::format("Expected {}, got {}", expected, lex::ToString(m_token.type)));
}

// Завершает разбор исключением с координатами текущего токена.
[[noreturn]] void Parser::Fail(std::string_view message) const
{
	throw std::runtime_error(std::format("{}:{}: {}", m_token.location.line, m_token.location.column, message));
}

} // namespace parse
