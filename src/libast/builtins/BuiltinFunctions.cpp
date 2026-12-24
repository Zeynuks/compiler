#include "BuiltinFunctions.h"

#include <algorithm>
#include <utility>

#include "libtypes/ValueType.h"

namespace ast
{
static std::vector<std::unique_ptr<const BuiltinFunction>> MakeBuiltinFunctions()
{
	std::vector<std::unique_ptr<const BuiltinFunction>> results;

	using types::ValueType;
	using Parameters = std::vector<BuiltinFunctionParameter>;
	const auto integer = ValueType::GetInt();
	const auto real = ValueType::GetDouble();

	results.push_back(std::make_unique<const BuiltinFunction>(
		PRINTLN, Parameters{ BuiltinFunctionParameter("value", integer) }, ValueType::GetUnit()));
	results.push_back(std::make_unique<const BuiltinFunction>(READ, Parameters{}, integer));
	results.push_back(std::make_unique<const BuiltinFunction>(READINT, Parameters{}, integer));
	results.push_back(std::make_unique<const BuiltinFunction>(READDOUBLE, Parameters{}, real));
	results.push_back(std::make_unique<const BuiltinFunction>(
		TOINT, Parameters{ BuiltinFunctionParameter("value", real) }, integer));
	results.push_back(std::make_unique<const BuiltinFunction>(
		TODOUBLE, Parameters{ BuiltinFunctionParameter("value", integer) }, real));

	return results;
}

const std::string ENTRY_POINT = "main";
const std::string PRINTLN = "println";
const std::string READ = "read";
const std::string READINT = "readInt";
const std::string READDOUBLE = "readDouble";
const std::string TOINT = "toInt";
const std::string TODOUBLE = "toDouble";

const std::vector<std::unique_ptr<const BuiltinFunction>> BUILTIN_FUNCTIONS = MakeBuiltinFunctions();

const BuiltinFunction* FindBuiltinFunction(std::string_view name)
{
	const auto it = std::ranges::find_if(BUILTIN_FUNCTIONS, [name](const auto& function) {
		return function->Name() == name;
	});
	return it != BUILTIN_FUNCTIONS.end() ? it->get() : nullptr;
}

} // namespace ast
