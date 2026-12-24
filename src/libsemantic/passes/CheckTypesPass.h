#pragma once

#include "AbstractPass.h"

namespace semantic
{
class CheckTypesPass final : public AbstractPass
{
	void Visit(ast::FunctionDeclaration& function) override;
	void Visit(ast::LiteralExpression& expression) override;
	void Visit(ast::FunctionCallExpression& call) override;
	void Visit(ast::BinaryOperationExpression& expression) override;
	void Visit(ast::UnaryOperationExpression& expression) override;
	void Visit(ast::PropertyDeclaration& property) override;
	void Visit(ast::VariableExpression& variable) override;
	void Visit(ast::AssignmentStatement& statement) override;
	void Visit(ast::ReturnStatement& statement) override;
	void Visit(ast::IfStatement& statement) override;
	void Visit(ast::WhileStatement& statement) override;
	void Visit(ast::ForStatement& statement) override;
};
} // namespace semantic
