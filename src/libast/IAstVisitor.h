#pragma once

namespace ast
{

class Program;
class FunctionDeclaration;
class ParameterDeclaration;
class BlockStatement;
class ExpressionStatement;
class LiteralExpression;
class FunctionCallExpression;
class BinaryOperationExpression;
class UnaryOperationExpression;
class PropertyDeclaration;
class PropertyStatement;
class VariableExpression;
class AssignmentStatement;
class IfStatement;
class WhileStatement;
class ForStatement;
class BreakStatement;
class ContinueStatement;
class ReturnStatement;

class IAstVisitor
{
public:
	IAstVisitor() = default;
	IAstVisitor(const IAstVisitor&) = delete;
	IAstVisitor& operator=(const IAstVisitor&) = delete;
	IAstVisitor(IAstVisitor&&) = delete;
	IAstVisitor& operator=(IAstVisitor&&) = delete;
	virtual ~IAstVisitor() = default;

	virtual void Visit(Program& p) = 0;
	virtual void Visit(FunctionDeclaration& d) = 0;
	virtual void Visit(ParameterDeclaration& d) = 0;
	virtual void Visit(BlockStatement& s) = 0;
	virtual void Visit(ExpressionStatement& s) = 0;
	virtual void Visit(LiteralExpression& e) = 0;
	virtual void Visit(FunctionCallExpression& e) = 0;
	virtual void Visit(BinaryOperationExpression& e) = 0;
	virtual void Visit(UnaryOperationExpression& e) = 0;
	virtual void Visit(PropertyStatement& s) = 0;
	virtual void Visit(PropertyDeclaration& d) = 0;
	virtual void Visit(VariableExpression& d) = 0;
	virtual void Visit(AssignmentStatement& s) = 0;
	virtual void Visit(IfStatement& s) = 0;
	virtual void Visit(WhileStatement& s) = 0;
	virtual void Visit(ForStatement& s) = 0;
	virtual void Visit(BreakStatement& s) = 0;
	virtual void Visit(ContinueStatement& s) = 0;
	virtual void Visit(ReturnStatement& s) = 0;
};

} // namespace ast
