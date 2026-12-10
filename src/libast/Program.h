#pragma once

#include <memory>
#include <vector>

#include "AstNode.h"

#include "declarations/Declaration.h"

namespace ast
{
/**
 * Корень синтаксического дерева: последовательность объявлений верхнего уровня.
 */
class Program final : public AstNode
{
	std::vector<std::unique_ptr<Declaration>> m_declarations;

public:
	explicit Program(std::vector<std::unique_ptr<Declaration>>&& declarations);

	const std::vector<std::unique_ptr<Declaration>>& Declarations() const;

	void Accept(IAstVisitor& visitor) override;
};
} // namespace ast
