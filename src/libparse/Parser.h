#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "libvm/Instruction.h"
#include "liblex/Lexer.h"
#include "liblex/Token.h"

namespace parse
{

// Разбирает исходный текст и формирует инструкции виртуальной машины.
class Parser
{
public:
	explicit Parser(std::string source);

	// При первой лексической или синтаксической ошибке бросает std::runtime_error.
	std::vector<vm::Instruction> ParseProgram();

private:
	enum class ExpressionType : std::uint8_t
	{
		Int,
		Unit,
	};

	enum class BuiltinFunction : std::uint8_t
	{
		Read,
		Println,
	};

	void ParseFunctionDeclaration();
	void ParseBlock();
	void ParseStatements();
	void ParseStatement();
	ExpressionType ParseExpression();
	ExpressionType ParseAdditiveExpression();
	ExpressionType ParseMultiplicativeExpression();
	ExpressionType ParsePrefixUnaryExpression();
	ExpressionType ParsePostfixUnaryExpression();
	ExpressionType ParsePrimaryExpression();
	ExpressionType ParseCallSuffix(BuiltinFunction function);
	bool ParseSeparator();

	static std::string_view GetBuiltinFunctionName(BuiltinFunction function);
	void RequireInteger(ExpressionType type) const;
	void Advance();
	bool Accept(lex::TokenType type);
	void Expect(lex::TokenType type, std::string_view description) const;
	void Expect(lex::TokenType type) const;
	void Match(lex::TokenType type);
	void MatchIdentifier(std::string_view expectedName);
	[[noreturn]] void Unexpected(std::string_view expected) const;
	[[noreturn]] void Fail(std::string_view message) const;

	lex::Lexer m_lexer;
	lex::Token m_token;
	std::vector<vm::Instruction> m_program;
	std::size_t m_expressionDepth = 0;
};

} // namespace parse
