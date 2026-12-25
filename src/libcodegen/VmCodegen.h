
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
	void Visit(ast::UnaryOperationExpression& e) override;
	void Visit(ast::PropertyStatement& s) override;
	void Visit(ast::PropertyDeclaration& d) override;
	void Visit(ast::VariableExpression& e) override;
	void Visit(ast::AssignmentStatement& s) override;
	void Visit(ast::ReturnStatement& s) override;

	void Visit(ast::IfStatement& s) override;
	void Visit(ast::WhileStatement& s) override;
	void Visit(ast::ForStatement& s) override;
	void Visit(ast::BreakStatement& s) override;
	void Visit(ast::ContinueStatement& s) override;

private:
	struct Loop
	{
		std::vector<std::size_t> breaks;
		std::vector<std::size_t> continues;
	};

	struct Slot
	{
		std::size_t index;
		bool local;
	};

	struct PendingCall
	{
		std::size_t instructionIndex;
		std::string functionName;
	};

	void EmitReturn();
	std::size_t EmitJump();
	std::size_t EmitJumpIfFalse();
	void Bind(std::size_t jump);
	void EndLoop(std::size_t continueTarget);
	void EmitLogical(ast::BinaryOperationExpression& expression);

	std::vector<vm::Instruction> m_program;
	std::unordered_map<const ast::AbstractVariableDeclaration*, Slot> m_slots;
	std::unordered_map<std::string, std::size_t> m_functionAddresses;
	std::vector<PendingCall> m_pendingCalls;

	std::vector<Loop> m_loops;
	std::size_t m_nextLocal = 0;
	bool m_inMain = false;
	bool m_terminated = false;
};

} // namespace codegen
