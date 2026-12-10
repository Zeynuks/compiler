#pragma once

#include <vector>

#include "libast/IAstVisitor.h"
#include "libvm/Instruction.h"
#include "libast/Program.h"

namespace codegen
{

// Обходит AST программы и генерирует инструкции стековой виртуальной машины.
class VmCodegen final : public ast::IAstVisitor
{
public:
	// Генерирует программу для VM. Последней инструкцией всегда является Halt.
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

private:
	std::vector<vm::Instruction> m_program;
};

} // namespace codegen
