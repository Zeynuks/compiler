#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "BuiltinFunction.h"

namespace ast
{
extern const std::string ENTRY_POINT;
extern const std::string PRINTLN;
extern const std::string READ;
extern const std::string READINT;
extern const std::string READDOUBLE;
extern const std::string TOINT;
extern const std::string TODOUBLE;

extern const std::vector<std::unique_ptr<const BuiltinFunction>> BUILTIN_FUNCTIONS;

/**
 * Возвращает встроенную функцию с заданным именем либо nullptr.
 */
const BuiltinFunction* FindBuiltinFunction(std::string_view name);
} // namespace ast
