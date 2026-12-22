#pragma once

#include <string>
#include <unordered_map>

#include "libast/IAstVisitor.h"

namespace ast
{
class AbstractVariableDeclaration;
}
namespace semantic
{
class SemanticAnalyzer final : private ast::IAstVisitor
{
public:
	void Analyze(ast::Program& program);

private:
	using Scope = std::unordered_map<std::string, const ast::AbstractVariableDeclaration*>;
	Scope m_globalScope;
	Scope m_localScope;
	const ast::FunctionDeclaration* m_function = nullptr;
	bool m_hasReturn = false;

	void DeclareVariable(Scope& scope, const ast::AbstractVariableDeclaration& declaration);
	const ast::AbstractVariableDeclaration& FindVariable(const std::string& name) const;

	void Visit(ast::Program& program) override;
	void Visit(ast::FunctionDeclaration& function) override;
	void Visit(ast::ParameterDeclaration& parameter) override;
	void Visit(ast::BlockStatement& block) override;
	void Visit(ast::ExpressionStatement& statement) override;
	void Visit([[maybe_unused]] ast::LiteralExpression& expression) override;
	void Visit(ast::FunctionCallExpression& call) override;
	void Visit(ast::BinaryOperationExpression& expression) override;
	void Visit(ast::UnaryMinusExpression& expression) override;
	void Visit(ast::PropertyStatement& statement) override;
	void Visit(ast::PropertyDeclaration& property) override;
	void Visit(ast::VariableExpression& variable) override;
	void Visit(ast::AssignmentStatement& statement) override;
	void Visit(ast::ReturnStatement& statement) override;
};
} // namespace semantic
