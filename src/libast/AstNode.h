#pragma once

namespace ast
{

class IAstVisitor;

/**
 * Надкласс для всей иерархии классов узлов синтаксического дерева.
 */
class AstNode
{
public:
	AstNode() = default;
	AstNode(const AstNode&) = default;
	AstNode& operator=(const AstNode&) = default;
	AstNode(AstNode&&) = default;
	AstNode& operator=(AstNode&&) = default;
	virtual ~AstNode() = default;

	/**
	 * Абстрактный метод для применения посетителя к данному узлу дерева.
	 */
	virtual void Accept(IAstVisitor& visitor) = 0;
};

} // namespace ast
