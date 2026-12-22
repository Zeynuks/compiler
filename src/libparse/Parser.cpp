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
#include "libast/statements/PropertyStatement.h"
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
std::unique_ptr<T> MakeIntExpression(lex::SourceLocation location, Args&&... args)
{
	auto expression = std::make_unique<T>(std::forward<Args>(args)...);
	expression->InitLocation(location);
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

/**
 * program = { separator }, topLevelDeclaration, { separator, [ topLevelDeclaration ] }, ? end_of_file ? ;
 */
std::unique_ptr<ast::Program> Parser::ParseProgram()
{
	ParseSeparator();

	ast::Program::Properties globals;
	ast::Program::Functions functions;

	while (m_token.type != TokenType::EndOfFile)
	{
		if (m_token.type == TokenType::Val || m_token.type == TokenType::Var)
		{
			globals.push_back(ParsePropertyDeclaration());
		}
		else if (m_token.type == TokenType::Fun)
		{
			auto function = ParseFunctionDeclaration();
			if (ast::FindBuiltinFunction(function->Name()) != nullptr || m_functions.contains(function->Name()))
			{
				Fail(std::format("Function '{}' is already declared", function->Name()));
			}

			m_functions.emplace(function->Name(), function.get());

			functions.push_back(std::move(function));
		}
		else
		{
			Unexpected("a top-level declaration");
		}

		if (m_token.type != TokenType::EndOfFile && !ParseSeparator())
		{
			Unexpected("a separator or EndOfFile");
		}
	}

	if (!m_functions.contains(ast::ENTRY_POINT))
	{
		Fail("Missing main function");
	}

	return std::make_unique<ast::Program>(std::move(globals), std::move(functions));
}

/**
 * functionDeclaration = "fun", ? identifier ?, "(",
 *                       [ parameter, { ",", parameter } ],
 *                       ")", [ ":", returnType ],
 *                       ( block | "=", expression ) ;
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
		parameters.push_back(ParseParameter());

		while (Accept(TokenType::Comma))
		{
			parameters.push_back(ParseParameter());
		}
	}

	Match(TokenType::RightParen);

	if (name == ast::ENTRY_POINT && !parameters.empty())
	{
		Fail("main must have no parameters");
	}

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

	ast::FunctionDeclaration::Body body;

	if (Accept(TokenType::Assign))
	{
		auto expression = ParseExpression();

		if (typeName.empty())
		{
			resultType = expression->ResultType();
		}

		body = std::move(expression);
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
 * block = "{", statements, "}" ;
 */
std::unique_ptr<ast::BlockStatement> Parser::ParseBlock()
{
	Match(TokenType::LeftBrace);
	auto statements = ParseStatements();
	Match(TokenType::RightBrace);
	return std::make_unique<ast::BlockStatement>(std::move(statements));
}

/**
 * statements = { separator }, [ statement, { separator, [ statement ] } ] ;
 */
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

/**
 * statement = propertyDeclaration
 *           | returnStatement
 *           | ? identifier ?, ( "=", expression | [ callSuffix ], expressionTail )
 *           | ( literalOrGroup | ( "-" | "+" ), prefixUnaryExpression ), expressionTail ;
 */
std::unique_ptr<ast::Statement> Parser::ParseStatement()
{
	if (m_token.type == TokenType::Return)
	{
		return ParseReturnStatement();
	}

	if (m_token.type == TokenType::Val || m_token.type == TokenType::Var)
	{
		return std::make_unique<ast::PropertyStatement>(ParsePropertyDeclaration());
	}

	if (m_token.type == TokenType::Identifier && PeekType() == TokenType::Assign)
	{
		auto variable = MakeIntExpression<ast::VariableExpression>(m_token.location, std::get<std::string>(m_token.value));
		Advance();
		Match(TokenType::Assign);
		auto value = ParseExpression();
		RequireInteger(*value);
		return std::make_unique<ast::AssignmentStatement>(std::move(variable), std::move(value));
	}

	return std::make_unique<ast::ExpressionStatement>(ParseExpression());
}

/**
 * expression = additiveExpression ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseExpression()
{
	return ParseAdditiveExpression();
}

/**
 * additiveExpression = multiplicativeExpression, additiveTail ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseAdditiveExpression()
{
	auto left = ParseMultiplicativeExpression();
	while (m_token.type == TokenType::Plus || m_token.type == TokenType::Minus)
	{
		RequireInteger(*left);
		const auto operation = m_token.type == TokenType::Plus ? ast::BinaryOperation::Add : ast::BinaryOperation::Subtract;
		const auto location = m_token.location;
		Advance();
		auto right = ParseMultiplicativeExpression();
		RequireInteger(*right);
		left = MakeIntExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, std::move(right));
	}
	return left;
}

/**
 * multiplicativeExpression = prefixUnaryExpression, multiplicativeTail ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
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
		const auto location = m_token.location;
		Advance();
		auto right = ParsePrefixUnaryExpression();
		RequireInteger(*right);
		left = MakeIntExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, std::move(right));
	}
}

/**
 * prefixUnaryExpression = { "-" | "+" }, primaryExpression ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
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
	else if (m_token.type == TokenType::Minus)
	{
		const auto location = m_token.location;
		Advance();
		auto operand = ParsePrefixUnaryExpression();
		RequireInteger(*operand);
		result = MakeIntExpression<ast::UnaryMinusExpression>(location, std::move(operand));
	}
	else
	{
		result = ParsePrimaryExpression();
	}

	--m_expressionDepth;
	return result;
}

/**
 * primaryExpression = literalOrGroup | ? identifier ?, [ callSuffix ] ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParsePrimaryExpression()
{
	if (m_token.type != TokenType::Identifier)
	{
		return ParseLiteralOrGroup();
	}

	const auto location = m_token.location;
	const auto name = std::get<std::string>(m_token.value);
	Advance();

	if (m_token.type == TokenType::LeftParen)
	{
		if (name == ast::ENTRY_POINT)
		{
			Fail("Cannot call main");
		}

		const auto* builtin = ast::FindBuiltinFunction(name);

		if (builtin != nullptr)
		{
			return ParseCallSuffix(*builtin, location);
		}

		const auto it = m_functions.find(name);
		if (it == m_functions.end())
		{
			Fail(std::format("Unknown function '{}'", name));
		}

		return ParseCallSuffix(*it->second, location);
	}

	return MakeIntExpression<ast::VariableExpression>(location, name);
}

/**
 * literalOrGroup = ? int_literal ? | "(", expression, ")" ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseLiteralOrGroup()
{
	switch (m_token.type)
	{
	case TokenType::IntLiteral: {
		auto literal = MakeIntExpression<ast::LiteralExpression>(m_token.location, std::get<std::int32_t>(m_token.value));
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
 * argument = expression ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseArgument()
{
	auto argument = ParseExpression();
	RequireInteger(*argument);
	return argument;
}

/**
 * callSuffix = "(", [ argument, { ",", argument } ], ")" ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseCallSuffix(const ast::AbstractFunctionDeclaration& function, lex::SourceLocation location)
{
	Match(TokenType::LeftParen);
	std::vector<std::unique_ptr<ast::Expression>> arguments;
	if (m_token.type != TokenType::RightParen)
	{
		arguments.push_back(ParseArgument());
		while (Accept(TokenType::Comma))
		{
			arguments.push_back(ParseArgument());
		}
	}

	Expect(TokenType::RightParen);
	if (arguments.size() != function.ParameterCount())
	{
		Fail(std::format("Expected {} argument(s) for '{}', got {}", function.ParameterCount(), function.Name(), arguments.size()));
	}
	Advance();

	auto call = std::make_unique<ast::FunctionCallExpression>(function.Name(), std::move(arguments));
	call->InitLocation(location);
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
 * separator = ";" | ? newline ? ;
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
	m_token = m_nextToken.has_value() ? std::move(*m_nextToken) : m_lexer.ParseToken();
	m_nextToken.reset();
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

TokenType Parser::PeekType()
{
	if (!m_nextToken.has_value())
	{
		m_nextToken = m_lexer.ParseToken();
	}
	return m_nextToken->type;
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
 * propertyDeclaration = immutableProperty | mutableProperty ;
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
 * parameter = ? identifier ?, ":", "Int" ;
 */
std::unique_ptr<ast::ParameterDeclaration> Parser::ParseParameter()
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
 * returnStatement = "return", [ expression ] ;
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

} // namespace parse
