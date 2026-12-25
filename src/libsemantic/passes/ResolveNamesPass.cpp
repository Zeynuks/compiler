#include "ResolveNamesPass.h"

#include <format>
#include <ranges>
#include <stdexcept>

#include "libast/Program.h"
#include "libast/builtins/BuiltinFunctions.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/ParameterDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/ForStatement.h"
#include "libast/statements/PropertyStatement.h"

namespace semantic
{
void ResolveNamesPass::Visit(ast::Program& program)
{
	for (const auto& global : program.Globals())
	{
		DeclareVariable(*global);
	}

	AbstractPass::Visit(program);
	if (!m_functions.contains(ast::ENTRY_POINT))
	{
		throw std::runtime_error("Missing main function");
	}
}

void ResolveNamesPass::Visit(ast::FunctionDeclaration& function)
{
	const auto& name = function.Name();
	if (ast::FindBuiltinFunction(name) != nullptr || !m_functions.emplace(name, &function).second)
	{
		throw std::runtime_error(std::format("Function '{}' is already declared", name));
	}

	if (name == ast::ENTRY_POINT && function.ParameterCount() != 0)
	{
		throw std::runtime_error("main must have no parameters");
	}

	m_scopes.emplace_back();
	AbstractPass::Visit(function);
	m_scopes.pop_back();
}

void ResolveNamesPass::Visit(ast::BlockStatement& block)
{
	if (&block == &CurrentFunction()->BlockBody())
	{
		AbstractPass::Visit(block);
		return;
	}

	m_scopes.emplace_back();
	AbstractPass::Visit(block);
	m_scopes.pop_back();
}

void ResolveNamesPass::VisitForBody(ast::ForStatement& statement)
{
	m_scopes.emplace_back();
	DeclareVariable(statement.Variable());
	AbstractPass::Visit(statement.Body());
	m_scopes.pop_back();
}

void ResolveNamesPass::Visit(ast::ParameterDeclaration& parameter)
{
	DeclareVariable(parameter);
}

void ResolveNamesPass::Visit(ast::PropertyStatement& statement)
{
	AbstractPass::Visit(statement);
	DeclareVariable(statement.Property());
}

void ResolveNamesPass::DeclareVariable(const ast::AbstractVariableDeclaration& declaration)
{
	if (!m_scopes.back().emplace(declaration.Name(), &declaration).second)
	{
		throw std::runtime_error(std::format("Variable '{}' is already declared in this scope", declaration.Name()));
	}
}

void ResolveNamesPass::Visit(ast::VariableExpression& variable)
{
	for (const auto& scope : m_scopes | std::views::reverse)
	{
		if (const auto it = scope.find(variable.Name()); it != scope.end())
		{
			variable.InitVariable(*it->second);
			return;
		}
	}

	throw std::runtime_error(std::format("Unknown variable '{}'", variable.Name()));
}

void ResolveNamesPass::Visit(ast::FunctionCallExpression& call)
{
	const auto& name = call.Name();
	if (name == ast::ENTRY_POINT)
	{
		throw std::runtime_error(
			std::format("{}:{}: Cannot call main",
				call.Location().line,
				call.Location().column));
	}

	if (const auto* builtin = ast::FindBuiltinFunction(name))
	{
		call.InitFunction(*builtin);
	}
	else
	{
		const auto it = m_functions.find(name);
		if (it == m_functions.end())
		{
			throw std::runtime_error(std::format(
				"{}:{}: Unknown function '{}'",
				call.Location().line,
				call.Location().column, name));
		}

		if (it->second == CurrentFunction() && !CurrentFunction()->HasTypeName() && CurrentFunction()->ExpressionBody() != nullptr)
		{
			throw std::runtime_error(std::format(
				"{}:{}: Explicit result type required for recursive function '{}'",
				call.Location().line,
				call.Location().column, name));
		}
		call.InitFunction(*it->second);
	}

	AbstractPass::Visit(call);
}
} // namespace semantic
