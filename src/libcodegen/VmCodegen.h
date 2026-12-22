
#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "libast/IAstVisitor.h"
#include "libast/Program.h"
#include "libvm/Instruction.h"

namespace codegen
{

/**
 * Обходит AST программы и генерирует инструкции стековой виртуальной машины.
 */
class VmCodegen final : public ast::IAstVisitor
{
public:
	/**
	 * Генерирует программу для VM. Выполнение начинается с функции main.
	 */
	std::vector<vm::Instruction> Generate(ast::Program& program);

	void Visit(ast::Program& p) override;
	void Visit(ast::FunctionDeclaration& d) override;
	void Visit(ast::ParameterDeclaration& d) override;
	void Visit(ast::BlockStatement& s) override;
	void Visit(ast::ExpressionStatement& s) override;
	void Visit(ast::LiteralExpression& e) override;
	void Visit(ast::FunctionCallExpression& e) override;
	void Visit(ast::BinaryOperationExpression& e) override;
	void Visit(ast::UnaryMinusExpression& e) override;
	void Visit(ast::PropertyStatement& s) override;
	void Visit(ast::PropertyDeclaration& d) override;
	void Visit(ast::VariableExpression& e) override;
	void Visit(ast::AssignmentStatement& s) override;
	void Visit(ast::ReturnStatement& s) override;

private:
	struct PendingCall
	{
		std::size_t instructionIndex;
		std::string functionName;
	};

	std::size_t Slot(const ast::AbstractVariableDeclaration& variable);

	std::vector<vm::Instruction> m_program;
	std::unordered_map<const ast::AbstractVariableDeclaration*, std::size_t> m_slots;
	std::unordered_map<std::string, std::size_t> m_functionAddresses;
	std::vector<PendingCall> m_pendingCalls;

	bool m_hasReturned = false;
};

} // namespace codegen
