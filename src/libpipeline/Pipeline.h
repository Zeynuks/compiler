#pragma once

#include <iosfwd>
#include <string>
#include <vector>

#include "libvm/Instruction.h"

namespace pipeline
{

/**
 * Компилирует исходный текст в байткод для просмотра или отдельного запуска.
 */
std::vector<vm::Instruction> Compile(std::string source);

/**
 * Выполняет программу с заданными потоками ввода и вывода.
 */
void Run(std::string source, std::istream& input, std::ostream& output);

} // namespace pipeline
