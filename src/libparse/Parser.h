#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "libast/Program.h"
#include "libast/declarations/AbstractFunctionDeclaration.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/Expression.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/Statement.h"
#include "liblex/Lexer.h"
#include "liblex/Token.h"

namespace parse
{

/**
 * Разбирает исходный текст и строит абстрактное синтаксическое дерево программы.
 */
class Parser
{
public:
	explicit Parser(std::string source);

	/**
	 * При первой лексической или синтаксической ошибке бросает std::runtime_error.
	 */
	std::unique_ptr<ast::Program> ParseProgram();

private:
	std::unique_ptr<ast::FunctionDeclaration> ParseFunctionDeclaration();
	std::unique_ptr<ast::BlockStatement> ParseBlock();
	std::vector<std::unique_ptr<ast::Statement>> ParseStatements();
	std::unique_ptr<ast::Statement> ParseStatement();
	std::unique_ptr<ast::Expression> ParseExpression();
	std::unique_ptr<ast::Expression> ParseAdditiveExpression();
	std::unique_ptr<ast::Expression> ParseMultiplicativeExpression();
	std::unique_ptr<ast::Expression> ParsePrefixUnaryExpression();
	std::unique_ptr<ast::Expression> ParsePrimaryExpression();
	std::unique_ptr<ast::Expression> ParseLiteralOrGroup();
	std::unique_ptr<ast::Expression> ParseArgument();
	std::unique_ptr<ast::Expression> ParseCallSuffix(const ast::AbstractFunctionDeclaration& function, lex::SourceLocation location);
	std::unique_ptr<ast::PropertyDeclaration> ParsePropertyDeclaration();
	std::unique_ptr<ast::ParameterDeclaration> ParseParameterDeclaration();
	std::unique_ptr<ast::Statement> ParseReturnStatement();
	bool ParseSeparator();

	void RequireInteger(const ast::Expression& expression) const;
	void Advance();
	bool Accept(lex::TokenType type);
	void Expect(lex::TokenType type, std::string_view description) const;
	void Expect(lex::TokenType type) const;
	void Match(lex::TokenType type);
	lex::TokenType PeekType();
	[[noreturn]] void Unexpected(std::string_view expected) const;
	[[noreturn]] void Fail(std::string_view message) const;

	lex::Lexer m_lexer;
	lex::Token m_token;
	std::optional<lex::Token> m_nextToken;
	std::size_t m_expressionDepth = 0;
	std::unordered_map<std::string, const ast::FunctionDeclaration*> m_functions;
};

} // namespace parse
