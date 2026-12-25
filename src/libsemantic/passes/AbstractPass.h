#pragma once

#include "libast/IAstVisitor.h"

namespace semantic
{
class AbstractPass : public ast::IAstVisitor
{
	ast::FunctionDeclaration* m_function = nullptr;

public:
	AbstractPass() = default;
	AbstractPass(const AbstractPass&) = delete;
	AbstractPass& operator=(const AbstractPass&) = delete;
	AbstractPass(AbstractPass&&) = delete;
	AbstractPass& operator=(AbstractPass&&) = delete;
	~AbstractPass() override = 0;

protected:
	ast::FunctionDeclaration* CurrentFunction() const
	{
		return m_function;
	}

	virtual void VisitForBody(ast::ForStatement& statement);
	void Visit(ast::Program& program) override;
	void Visit(ast::FunctionDeclaration& function) override;
	void Visit([[maybe_unused]] ast::ParameterDeclaration& node) override;
	void Visit(ast::BlockStatement& block) override;
	void Visit(ast::ExpressionStatement& statement) override;
	void Visit([[maybe_unused]] ast::LiteralExpression& node) override;
	void Visit(ast::FunctionCallExpression& call) override;
	void Visit(ast::BinaryOperationExpression& expression) override;
	void Visit(ast::UnaryOperationExpression& expression) override;
	void Visit(ast::PropertyStatement& statement) override;
	void Visit(ast::PropertyDeclaration& property) override;
	void Visit([[maybe_unused]] ast::VariableExpression& node) override;
	void Visit(ast::AssignmentStatement& statement) override;
	void Visit(ast::ReturnStatement& statement) override;
	void Visit(ast::IfStatement& statement) override;
	void Visit(ast::WhileStatement& statement) override;
	void Visit(ast::ForStatement& statement) override;
	void Visit([[maybe_unused]] ast::BreakStatement& node) override;
	void Visit([[maybe_unused]] ast::ContinueStatement& node) override;
};
} // namespace semantic
