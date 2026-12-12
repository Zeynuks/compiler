
#include "SemanticAnalyzer.h"

#include <format>
#include <stdexcept>

#include "libast/declarations/FunctionDeclaration.h"
#include "libast/declarations/PropertyDeclaration.h"
#include "libast/statements/AssignmentStatement.h"
#include "libast/statements/BlockStatement.h"

namespace semantic
{

void SemanticAnalyzer::Analyze(const ast::Program& program)
{
    m_globalScope.clear();

    for (const auto& declaration : program.Declarations())
    {
        const auto* property =
            dynamic_cast<const ast::PropertyDeclaration*>(declaration.get());

        if (property == nullptr) {
            continue;
}

        DeclareVariable(m_globalScope, *property, property->IsMutable());
    }

    for (const auto& declaration : program.Declarations())
    {
        const auto* function =
            dynamic_cast<const ast::FunctionDeclaration*>(declaration.get());

        if (function != nullptr) {
            AnalyzeFunction(*function);
}
    }
}

void SemanticAnalyzer::AnalyzeFunction(
    const ast::FunctionDeclaration& function)
{
    m_localScope.clear();

    for (std::size_t i = 0; i < function.ParameterCount(); ++i)
    {
        DeclareVariable(
            m_localScope,
            function.Parameter(i),
            true);
    }

    AnalyzeStatement(function.Body());
}

void SemanticAnalyzer::AnalyzeStatement(
    const ast::Statement& statement)
{
    if (const auto* block =
            dynamic_cast<const ast::BlockStatement*>(&statement))
    {
        for (const auto& child : block->Statements())
            AnalyzeStatement(*child);

        return;
    }

    if (const auto* property =
            dynamic_cast<const ast::PropertyDeclaration*>(&statement))
    {
        DeclareVariable(
            m_localScope,
            *property,
            property->IsMutable());

        return;
    }

    if (const auto* assignment =
            dynamic_cast<const ast::AssignmentStatement*>(&statement))
    {
        const auto& name = assignment->GetVariable().Name();
        const auto& variable = FindVariable(name);

        if (!variable.isMutable)
        {
            throw std::runtime_error(
                std::format("Cannot assign to immutable property '{}'", name));
        }
    }
}

void SemanticAnalyzer::DeclareVariable(
    Scope& scope,
    const ast::AbstractVariableDeclaration& declaration,
	const bool isMutable)
{
    const auto [it, inserted] = scope.emplace(
        declaration.Name(),
        VariableInfo{isMutable});

    if (!inserted)
    {
        throw std::runtime_error(
            std::format(
                "Variable '{}' is already declared in this scope",
                declaration.Name()));
    }
}

const SemanticAnalyzer::VariableInfo&
SemanticAnalyzer::FindVariable(const std::string& name) const
{
    if (const auto it = m_localScope.find(name);
        it != m_localScope.end())
    {
        return it->second;
    }

    if (const auto it = m_globalScope.find(name);
        it != m_globalScope.end())
    {
        return it->second;
    }

    throw std::runtime_error(
        std::format("Unknown variable '{}'", name));
}

} // namespace semantic
