#include "Parser.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryOperationExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BreakStatement.h"
#include "libast/statements/ContinueStatement.h"
#include "libast/statements/ExpressionStatement.h"
#include "libast/statements/ForStatement.h"
#include "libast/statements/IfStatement.h"
#include "libast/statements/PropertyStatement.h"
#include "libast/statements/ReturnStatement.h"
#include "libast/statements/WhileStatement.h"
#include "libtypes/ValueType.h"

namespace parse
{
namespace
{

using lex::TokenType;
constexpr std::size_t MAX_NESTING_DEPTH = 512;

template <class T, class... Args>
std::unique_ptr<T> MakeExpression(lex::SourceLocation location, Args&&... args)
{
	auto expression = std::make_unique<T>(std::forward<Args>(args)...);
	expression->InitLocation(location);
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
	std::vector<ast::Declaration*> declarations;

	while (m_token.type != TokenType::EndOfFile)
	{
		if (m_token.type == TokenType::Val || m_token.type == TokenType::Var)
		{
			globals.push_back(ParsePropertyDeclaration());
			declarations.push_back(globals.back().get());
		}
		else if (m_token.type == TokenType::Fun)
		{
			functions.push_back(ParseFunctionDeclaration());
			declarations.push_back(functions.back().get());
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

	return std::make_unique<ast::Program>(std::move(globals), std::move(functions), std::move(declarations));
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

	const bool hasTypeName = Accept(TokenType::Colon);
	auto resultType = types::ValueType::GetUnit();
	if (hasTypeName && !Accept(TokenType::UnitType))
	{
		resultType = ParseValueType();
	}
	ast::FunctionDeclaration::Body body;

	if (Accept(TokenType::Assign))
	{
		body = ParseExpression();
	}
	else
	{
		body = ParseBlock();
	}

	auto function = std::make_unique<ast::FunctionDeclaration>(
		name,
		hasTypeName,
		std::move(parameters),
		std::move(body));

	if (hasTypeName || function->ExpressionBody() == nullptr)
	{
		function->InitResultType(resultType);
	}
	return function;
}

/**
 * block = "{", statements, "}" ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::BlockStatement> Parser::ParseBlock()
{
	if (m_blockDepth == MAX_NESTING_DEPTH)
	{
		Fail("Block nesting too deep");
	}
	++m_blockDepth;
	Match(TokenType::LeftBrace);
	auto statements = ParseStatements();
	Match(TokenType::RightBrace);
	--m_blockDepth;
	return std::make_unique<ast::BlockStatement>(std::move(statements));
}

/**
 * statements = { separator }, [ statement, { separator, [ statement ] } ] ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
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

/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Statement> Parser::ParseStatement()
{
	if (Accept(TokenType::Break))
	{
		return std::make_unique<ast::BreakStatement>();
	}
	if (Accept(TokenType::Continue))
	{
		return std::make_unique<ast::ContinueStatement>();
	}
	if (Accept(TokenType::For))
	{
		Match(TokenType::LeftParen);
		Expect(TokenType::Identifier);
		auto variable = std::make_unique<ast::PropertyDeclaration>(std::get<std::string>(m_token.value), types::ValueType::GetInt(), false, nullptr);
		Advance();
		Match(TokenType::In);
		auto lower = ParseExpression();
		const bool inclusive = Accept(TokenType::Range);
		if (!inclusive)
		{
			Match(TokenType::RangeUntil);
		}
		auto upper = ParseExpression();
		Match(TokenType::RightParen);
		return std::make_unique<ast::ForStatement>(std::move(variable), std::move(lower), std::move(upper), inclusive, ParseBlock());
	}
	if (m_token.type == TokenType::If || m_token.type == TokenType::While)
	{
		const bool loop = m_token.type == TokenType::While;
		Advance();
		Match(TokenType::LeftParen);
		auto condition = ParseExpression();
		Match(TokenType::RightParen);
		auto body = ParseBlock();
		if (loop)
		{
			return std::make_unique<ast::WhileStatement>(std::move(condition), std::move(body));
		}
		auto alternative = Accept(TokenType::Else) ? ParseBlock() : nullptr;
		return std::make_unique<ast::IfStatement>(std::move(condition), std::move(body), std::move(alternative));
	}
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
		auto variable = MakeExpression<ast::VariableExpression>(m_token.location, std::get<std::string>(m_token.value));
		Advance();
		Match(TokenType::Assign);
		auto value = ParseExpression();

		return std::make_unique<ast::AssignmentStatement>(std::move(variable), std::move(value));
	}

	return std::make_unique<ast::ExpressionStatement>(ParseExpression());
}

/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseExpression()
{
	auto left = ParseLogicalAndExpression();
	while (m_token.type == TokenType::Or)
	{
		const auto operation = ast::BinaryOperation::Or;
		const auto location = m_token.location;
		Advance();
		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, ParseLogicalAndExpression());
	}
	return left;
}

/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseLogicalAndExpression()
{
	auto left = ParseEqualityExpression();
	while (m_token.type == TokenType::And)
	{
		const auto operation = ast::BinaryOperation::And;
		const auto location = m_token.location;
		Advance();
		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, ParseEqualityExpression());
	}
	return left;
}

/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseEqualityExpression()
{
	auto left = ParseComparisonExpression();
	while (true)
	{
		ast::BinaryOperation operation{};
		switch (m_token.type)
		{
		case TokenType::Equal:
			operation = ast::BinaryOperation::Equal;
			break;
		case TokenType::NotEqual:
			operation = ast::BinaryOperation::NotEqual;
			break;
		default:
			return left;
		}
		const auto location = m_token.location;
		Advance();
		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, ParseComparisonExpression());
	}
}

/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseComparisonExpression()
{
	auto left = ParseAdditiveExpression();
	while (true)
	{
		ast::BinaryOperation operation{};
		switch (m_token.type)
		{
		case TokenType::Less:
			operation = ast::BinaryOperation::LessThan;
			break;
		case TokenType::LessOrEqual:
			operation = ast::BinaryOperation::LessThanOrEqual;
			break;
		case TokenType::Greater:
			operation = ast::BinaryOperation::GreaterThan;
			break;
		case TokenType::GreaterOrEqual:
			operation = ast::BinaryOperation::GreaterThanOrEqual;
			break;
		default:
			return left;
		}
		const auto location = m_token.location;
		Advance();
		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, ParseAdditiveExpression());
	}
}

/**
 * additiveExpression = multiplicativeExpression, { ( "+" | "-" ), multiplicativeExpression } ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseAdditiveExpression()
{
	auto left = ParseMultiplicativeExpression();
	while (m_token.type == TokenType::Plus || m_token.type == TokenType::Minus)
	{

		const auto operation = m_token.type == TokenType::Plus ? ast::BinaryOperation::Add : ast::BinaryOperation::Subtract;
		const auto location = m_token.location;
		Advance();
		auto right = ParseMultiplicativeExpression();

		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, std::move(right));
	}
	return left;
}

/**
 * multiplicativeExpression = prefixUnaryExpression, { ( "*" | "/" | "%" ), prefixUnaryExpression } ;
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

		const auto location = m_token.location;
		Advance();
		auto right = ParsePrefixUnaryExpression();

		left = MakeExpression<ast::BinaryOperationExpression>(location, std::move(left), operation, std::move(right));
	}
}

/**
 * prefixUnaryExpression = { "-" | "+" | "!" }, primaryExpression ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParsePrefixUnaryExpression()
{
	if (m_expressionDepth == MAX_NESTING_DEPTH)
	{
		Fail("Expression nesting limit exceeded");
	}
	++m_expressionDepth;

	std::unique_ptr<ast::Expression> result;
	if (m_token.type == TokenType::Plus || m_token.type == TokenType::Minus || m_token.type == TokenType::Not)
	{
		const auto location = m_token.location;
		auto operation = ast::UnaryOperation::Not;
		if (m_token.type == TokenType::Plus)
		{
			operation = ast::UnaryOperation::Plus;
		}
		else if (m_token.type == TokenType::Minus)
		{
			operation = ast::UnaryOperation::Minus;
		}
		Advance();
		result = MakeExpression<ast::UnaryOperationExpression>(location, operation, ParsePrefixUnaryExpression());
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
		return ParseCallSuffix(name, location);
	}

	return MakeExpression<ast::VariableExpression>(location, name);
}

/**
 * literalOrGroup = ? int_literal ? | ? double_literal ? | "true" | "false" | "(", expression, ")" ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseLiteralOrGroup()
{
	switch (m_token.type)
	{
	case TokenType::True:
	case TokenType::False: {
		auto literal = MakeExpression<ast::LiteralExpression>(m_token.location, m_token.type == TokenType::True);
		Advance();
		return literal;
	}
	case TokenType::DoubleLiteral: {
		auto literal = MakeExpression<ast::LiteralExpression>(m_token.location, std::get<double>(m_token.value));
		Advance();
		return literal;
	}
	case TokenType::IntLiteral: {
		auto literal = MakeExpression<ast::LiteralExpression>(m_token.location, std::get<std::int32_t>(m_token.value));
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
		Unexpected("an expression");
	}
}

/**
 * callSuffix = "(", [ argument, { ",", argument } ], ")" ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Expression> Parser::ParseCallSuffix(std::string_view name, lex::SourceLocation location)
{
	Match(TokenType::LeftParen);
	std::vector<std::unique_ptr<ast::Expression>> arguments;
	if (m_token.type != TokenType::RightParen)
	{
		arguments.push_back(ParseExpression());
		while (Accept(TokenType::Comma))
		{
			arguments.push_back(ParseExpression());
		}
	}

	Match(TokenType::RightParen);
	return MakeExpression<ast::FunctionCallExpression>(location, name, std::move(arguments));
}

types::ValueType Parser::ParseValueType()
{
	if (Accept(TokenType::IntType))
	{
		return types::ValueType::GetInt();
	}
	if (Accept(TokenType::DoubleType))
	{
		return types::ValueType::GetDouble();
	}
	if (Accept(TokenType::BooleanType))
	{
		return types::ValueType::GetBoolean();
	}
	Unexpected("Int, Double or Boolean");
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

	const auto type = ParseValueType();
	std::unique_ptr<ast::Expression> initializer;

	if (Accept(TokenType::Assign))
	{
		initializer = ParseExpression();
	}
	else if (!isMutable)
	{
		Fail("Immutable property must have an initializer");
	}

	return std::make_unique<ast::PropertyDeclaration>(
		name,
		type,
		isMutable,
		std::move(initializer));
}

/**
 * parameter = ? identifier ?, ":", valueType ;
 */
std::unique_ptr<ast::ParameterDeclaration> Parser::ParseParameter()
{
	Expect(TokenType::Identifier);

	const auto name = std::get<std::string>(m_token.value);
	Advance();

	Match(TokenType::Colon);
	return std::make_unique<ast::ParameterDeclaration>(name, ParseValueType());
}

/**
 * returnStatement = "return", [ expression ] ;
 */
/* NOLINTNEXTLINE(misc-no-recursion) */
std::unique_ptr<ast::Statement> Parser::ParseReturnStatement()
{
	Match(TokenType::Return);

	if (m_token.type == TokenType::Newline || m_token.type == TokenType::Semicolon || m_token.type == TokenType::RightBrace)
	{
		return std::make_unique<ast::ReturnStatement>(nullptr);
	}

	auto expression = ParseExpression();

	return std::make_unique<ast::ReturnStatement>(std::move(expression));
}

} // namespace parse
