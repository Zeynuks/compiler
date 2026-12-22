#include "SemanticAnalyzer.h"

#include <format>
#include <stdexcept>

#include "libast/Program.h"
#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/expressions/BinaryOperationExpression.h"
#include "libast/expressions/FunctionCallExpression.h"
#include "libast/expressions/LiteralExpression.h"
#include "libast/expressions/UnaryMinusExpression.h"
#include "libast/expressions/VariableExpression.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"
#include "libast/statements/ExpressionStatement.h"
#include "libast/statements/PropertyStatement.h"
#include "libast/statements/ReturnStatement.h"

namespace semantic
{
void SemanticAnalyzer::Analyze(ast::Program& program)
{
	m_globalScope.clear();
	m_localScope.clear();
	program.Accept(*this);
}

void SemanticAnalyzer::Visit(ast::Program& program)
{
	/*
	 * Все глобальные имена видны до вычисления первого инициализатора.
	 */
	for (const auto& property : program.Globals())
	{
		DeclareVariable(m_globalScope, *property);
	}
	for (const auto& property : program.Globals())
	{
		property->Accept(*this);
	}
	for (const auto& function : program.FunctionDeclarations())
	{
		function->Accept(*this);
	}
}

void SemanticAnalyzer::Visit(ast::FunctionDeclaration& function)
{
	m_localScope.clear();
	m_function = &function;
	m_hasReturn = false;
	for (std::size_t i = 0; i < function.ParameterCount(); ++i)
	{
		function.Parameter(i).Accept(*this);
	}
	if (auto* body = function.ExpressionBody())
	{
		body->Accept(*this);
		if (body->ResultType().IsInt() != function.ResultType().IsInt())
		{
			throw std::runtime_error(std::format("Invalid result type for '{}'", function.Name()));
		}
	}
	else
	{
		function.BlockBody().Accept(*this);
		if (function.ResultType().IsInt() && !m_hasReturn)
		{
			throw std::runtime_error(std::format("Missing return value for '{}'", function.Name()));
		}
	}
}

void SemanticAnalyzer::Visit(ast::ParameterDeclaration& parameter) { DeclareVariable(m_localScope, parameter); }

void SemanticAnalyzer::Visit(ast::BlockStatement& block)
{
	for (const auto& statement : block.Statements())
	{
		statement->Accept(*this);
	}
}

void SemanticAnalyzer::Visit(ast::ReturnStatement& statement)
{
	m_hasReturn = true;
	auto* value = statement.GetExpression();
	if ((value != nullptr) != m_function->ResultType().IsInt())
	{
		throw std::runtime_error(std::format("Invalid return value for '{}'", m_function->Name()));
	}
	if (value != nullptr)
	{
		value->Accept(*this);
	}
}

void SemanticAnalyzer::Visit(ast::PropertyDeclaration& property)
{
	if (auto* initializer = property.Initializer())
	{
		initializer->Accept(*this);
	}
}

void SemanticAnalyzer::Visit(ast::PropertyStatement& statement)
{
	statement.Property().Accept(*this);
	DeclareVariable(m_localScope, statement.Property());
}

void SemanticAnalyzer::Visit(ast::AssignmentStatement& statement)
{
	auto& target = statement.GetVariable();
	target.Accept(*this);
	if (!target.Variable().IsMutable())
	{
		throw std::runtime_error(std::format("Cannot assign to immutable property '{}'", target.Name()));
	}
	statement.GetExpression().Accept(*this);
}

void SemanticAnalyzer::Visit(ast::VariableExpression& variable) { variable.InitVariable(FindVariable(variable.Name())); }

void SemanticAnalyzer::Visit(ast::ExpressionStatement& statement) { statement.GetExpression().Accept(*this); }

void SemanticAnalyzer::Visit(ast::BinaryOperationExpression& expression)
{
	expression.Left().Accept(*this);
	expression.Right().Accept(*this);
}

void SemanticAnalyzer::Visit(ast::UnaryMinusExpression& expression) { expression.Operand().Accept(*this); }

void SemanticAnalyzer::Visit(ast::FunctionCallExpression& call)
{
	for (const auto& argument : call.Arguments())
	{
		argument->Accept(*this);
	}
}

void SemanticAnalyzer::Visit([[maybe_unused]] ast::LiteralExpression& expression) {}

void SemanticAnalyzer::DeclareVariable(
	Scope& scope,
	const ast::AbstractVariableDeclaration& declaration)
{
	const auto [it, inserted] = scope.emplace(declaration.Name(), &declaration);

	if (!inserted)
	{
		throw std::runtime_error(std::format("Variable '{}' is already declared in this scope", declaration.Name()));
	}
}

const ast::AbstractVariableDeclaration&
SemanticAnalyzer::FindVariable(const std::string& name) const
{
	if (const auto it = m_localScope.find(name); it != m_localScope.end())
	{
		return *it->second;
	}

	if (const auto it = m_globalScope.find(name); it != m_globalScope.end())
	{
		return *it->second;
	}

	throw std::runtime_error(std::format("Unknown variable '{}'", name));
}

} // namespace semantic
