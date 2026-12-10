#pragma once

#include <string>
#include <vector>

#include "libvm/Instruction.h"

namespace pipeline
{

// Стабильная точка входа в конвейер: исходный текст -> лексер -> парсер + AST -> генерация кода VM.
// Приёмочные тесты и main зависят только от неё, а не от внутреннего устройства модулей.
// При первой лексической или синтаксической ошибке бросает std::runtime_error.
std::vector<vm::Instruction> Compile(std::string source);

} // namespace pipeline
