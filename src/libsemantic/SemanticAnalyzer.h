#pragma once

#include <string>
#include <unordered_map>

#include "libast/Program.h"

namespace ast
{
class AbstractVariableDeclaration;
class FunctionDeclaration;
} // namespace ast
namespace semantic
{

/**
 * Выполняет семантические проверки программы.
 *
 * Проверяет объявления переменных, повторные объявления
 * и запрещает присваивание неизменяемым свойствам val.
 */
class SemanticAnalyzer final
{
	struct VariableInfo
	{
		bool isMutable;
	};

	using Scope = std::unordered_map<std::string, VariableInfo>;

	Scope m_globalScope;
	Scope m_localScope;

public:
	/**
	 * Выполняет семантический анализ программы.
	 *
	 * @throws std::runtime_error при обнаружении семантической ошибки.
	 */
	void Analyze(const ast::Program& program);

private:
	void AnalyzeFunction(const ast::FunctionDeclaration& function);
	void AnalyzeStatement(const ast::Statement& statement);

	void DeclareVariable(
		Scope& scope,
		const ast::AbstractVariableDeclaration& declaration,
		bool isMutable);

	const VariableInfo& FindVariable(const std::string& name) const;
};

} // namespace semantic
