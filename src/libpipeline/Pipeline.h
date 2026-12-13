#pragma once

#include <string>
#include <vector>

#include "libvm/Instruction.h"

namespace pipeline
{

/**
 * Стабильная точка входа в конвейер: исходный текст -> лексер -> парсер + AST -> генерация кода VM.
 * Приёмочные тесты и main зависят только от неё, а не от внутреннего устройства модулей.
 *
 * @throws std::runtime_error при первой лексической, синтаксической или семантической ошибке.
 */
std::vector<vm::Instruction> Compile(std::string source);

} // namespace pipeline
