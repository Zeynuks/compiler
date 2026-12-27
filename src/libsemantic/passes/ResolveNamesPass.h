#pragma once

#include <unordered_map>
#include <vector>

#include "AbstractPass.h"

#include "libast/declarations/AbstractVariableDeclaration.h"

namespace semantic
{
class ResolveNamesPass final : public AbstractPass
{
	using Scope = std::unordered_map<std::string, const ast::AbstractVariableDeclaration*>;

	std::vector<Scope> m_scopes{ 1 };
	std::unordered_map<std::string, const ast::FunctionDeclaration*> m_functions;

	void DeclareVariable(const ast::AbstractVariableDeclaration& declaration);
	void Visit(ast::Program& program) override;
	void Visit(ast::FunctionDeclaration& function) override;
	void Visit(ast::ParameterDeclaration& parameter) override;
	void Visit(ast::PropertyStatement& statement) override;
	void Visit(ast::VariableExpression& variable) override;
	void Visit(ast::FunctionCallExpression& call) override;
	void VisitForBody(ast::ForStatement& statement) override;
	void Visit(ast::BlockStatement& block) override;
};
} // namespace semantic
