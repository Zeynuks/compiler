#include "SemanticAnalyzer.h"

#include <format>
#include <stdexcept>

#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/PropertyStatement.h"
#include "libast/statements/ReturnStatement.h"

namespace semantic
{

void SemanticAnalyzer::Analyze(const ast::Program& program)
{
	m_globalScope.clear();

	for (const auto& property : program.Globals())
	{
		DeclareVariable(m_globalScope, *property, property->IsMutable());
	}

	for (const auto& function : program.FunctionDeclarations())
	{
		AnalyzeFunction(*function);
	}
}

void SemanticAnalyzer::AnalyzeFunction(
	ast::FunctionDeclaration& function)
{
	m_localScope.clear();

	for (std::size_t i = 0; i < function.ParameterCount(); ++i)
	{
		DeclareVariable(m_localScope, function.Parameter(i), true);
	}

	const bool returnsInt = function.ResultType().IsInt();
	if (const auto* body = function.ExpressionBody())
	{
		if (body->ResultType().IsInt() != returnsInt)
		{
			throw std::runtime_error(std::format("Invalid result type for '{}'", function.Name()));
		}
		return;
	}

	const auto& block = function.BlockBody();
	bool hasReturn = false;
	for (const auto& statement : block.Statements())
	{
		if (const auto* result = dynamic_cast<const ast::ReturnStatement*>(statement.get()))
		{
			hasReturn = true;
			if ((result->GetExpression() != nullptr) != returnsInt)
			{
				throw std::runtime_error(std::format("Invalid return value for '{}'", function.Name()));
			}
		}
		AnalyzeStatement(*statement);
	}
	if (returnsInt && !hasReturn)
	{
		throw std::runtime_error(std::format("Missing return value for '{}'", function.Name()));
	}
}

void SemanticAnalyzer::AnalyzeStatement(ast::Statement& statement)
{
	if (auto* local = dynamic_cast<ast::PropertyStatement*>(&statement))
	{
		auto& property = local->Property();
		DeclareVariable(m_localScope, property, property.IsMutable());
		return;
	}

	if (const auto* assignment = dynamic_cast<const ast::AssignmentStatement*>(&statement))
	{
		const auto& name = assignment->GetVariable().Name();
		const auto& variable = FindVariable(name);

		if (!variable.isMutable)
		{
			throw std::runtime_error(
				std::format("Cannot assign to immutable property '{}'", name));
		}
	}
}

void SemanticAnalyzer::DeclareVariable(
	Scope& scope,
	const ast::AbstractVariableDeclaration& declaration,
	const bool isMutable)
{
	const auto [it, inserted] = scope.emplace(declaration.Name(), VariableInfo{ isMutable });

	if (!inserted)
	{
		throw std::runtime_error(std::format("Variable '{}' is already declared in this scope", declaration.Name()));
	}
}

const SemanticAnalyzer::VariableInfo&
SemanticAnalyzer::FindVariable(const std::string& name) const
{
	if (const auto it = m_localScope.find(name); it != m_localScope.end())
	{
		return it->second;
	}

	if (const auto it = m_globalScope.find(name); it != m_globalScope.end())
	{
		return it->second;
	}

	throw std::runtime_error(std::format("Unknown variable '{}'", name));
}

} // namespace semantic
