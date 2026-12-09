#pragma once

#include <type_traits>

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

/**
 * Функция проверяет, что переданный узел AST имеет заданный тип.
 */
template <class T>
	requires std::is_base_of_v<ast::AstNode, T>
bool IsAstSubclass(const ast::AstNode& x)
{
	return dynamic_cast<const T*>(&x) != nullptr;
}

/**
 * Функция преобразует переданный узел AST в указатель на заданный тип либо в nullptr.
 */
template <class T>
	requires std::is_base_of_v<ast::AstNode, T>
T* AsAstSubclassOrNull(ast::AstNode& x)
{
	return dynamic_cast<T*>(&x);
}

/**
 * Функция преобразует переданный узел AST в ссылку на заданный тип либо бросает исключение.
 */
template <class T>
	requires std::is_base_of_v<ast::AstNode, T>
T& AsAstSubclassOrThrow(ast::AstNode& x)
{
	return dynamic_cast<T&>(x);
}

} // namespace ast
