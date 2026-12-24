#pragma once

#include <memory>
#include <vector>

#include "AstNode.h"

#include "declarations/FunctionDeclaration.h"
#include "declarations/PropertyDeclaration.h"

namespace ast
{
/**
 * Корень синтаксического дерева: объявления верхнего уровня.
 */
class Program final : public AstNode
{
public:
	using Properties = std::vector<std::unique_ptr<PropertyDeclaration>>;
	using Functions = std::vector<std::unique_ptr<FunctionDeclaration>>;
	Program(Properties globals, Functions functions, std::vector<Declaration*> declarations);
	const Properties& Globals() const { return m_globals; }
	const Functions& FunctionDeclarations() const { return m_functions; }
	const std::vector<Declaration*>& Declarations() const { return m_declarations; }
	void Accept(IAstVisitor& visitor) override;

private:
	Properties m_globals;
	Functions m_functions;
	std::vector<Declaration*> m_declarations;
};
} // namespace ast
