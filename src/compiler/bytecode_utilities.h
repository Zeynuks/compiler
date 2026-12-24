#pragma once
#include <vector>

#include "libvm/Instruction.h"

namespace bcutil
{
std::string FormatInstruction(const vm::Instruction& instruction);
void PrintBytecode(const std::vector<vm::Instruction>& program);
} // namespace bcutil