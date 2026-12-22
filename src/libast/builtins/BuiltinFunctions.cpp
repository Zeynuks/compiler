#include "BuiltinFunctions.h"

#include <algorithm>
#include <utility>

#include "libtypes/ValueType.h"

namespace ast
{
static std::vector<std::unique_ptr<const BuiltinFunction>> MakeBuiltinFunctions()
{
	std::vector<std::unique_ptr<const BuiltinFunction>> results;

	std::vector<BuiltinFunctionParameter> printlnParameters;
	printlnParameters.emplace_back("value", types::ValueType::GetInt());
	results.push_back(std::make_unique<const BuiltinFunction>(
		PRINTLN,
		std::move(printlnParameters),
		types::ValueType::GetUnit()));

	results.push_back(std::make_unique<const BuiltinFunction>(
		READ,
		std::vector<BuiltinFunctionParameter>{},
		types::ValueType::GetInt()));

	results.push_back(std::make_unique<const BuiltinFunction>(
		READINT,
		std::vector<BuiltinFunctionParameter>{},
		types::ValueType::GetInt()));

	return results;
}

const std::string ENTRY_POINT = "main";
const std::string PRINTLN = "println";
const std::string READ = "read";
const std::string READINT = "readInt";

const std::vector<std::unique_ptr<const BuiltinFunction>> BUILTIN_FUNCTIONS = MakeBuiltinFunctions();

const BuiltinFunction* FindBuiltinFunction(std::string_view name)
{
	const auto it = std::ranges::find_if(BUILTIN_FUNCTIONS, [name](const auto& function) {
		return function->Name() == name;
	});
	return it != BUILTIN_FUNCTIONS.end() ? it->get() : nullptr;
}

} // namespace ast
