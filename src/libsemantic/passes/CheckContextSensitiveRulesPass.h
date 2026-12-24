#pragma once

#include <cstddef>

#include "AbstractPass.h"

namespace semantic
{
class CheckContextSensitiveRulesPass final : public AbstractPass
{
	bool m_returns = false;
	std::size_t m_loopDepth = 0;

	void Visit(ast::FunctionDeclaration& function) override;
	void Visit(ast::BlockStatement& block) override;
	void Visit([[maybe_unused]] ast::ReturnStatement& node) override;
	void Visit(ast::IfStatement& statement) override;
	void Visit(ast::WhileStatement& statement) override;
	void Visit(ast::ForStatement& statement) override;
	void Visit([[maybe_unused]] ast::BreakStatement& node) override;
	void Visit([[maybe_unused]] ast::ContinueStatement& node) override;
};
} // namespace semantic
