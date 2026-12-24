add_library(
    semantic

    SemanticAnalyzer.cpp
    SemanticAnalyzer.h
    passes/AbstractPass.h
    passes/AbstractPass.cpp
    passes/ResolveNamesPass.h
    passes/ResolveNamesPass.cpp
    passes/CheckTypesPass.h
    passes/CheckTypesPass.cpp
    passes/CheckContextSensitiveRulesPass.h
    passes/CheckContextSensitiveRulesPass.cpp
)

target_include_directories(
    semantic
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(semantic)
custom_enable_sanitizers(semantic)
custom_enable_strict_warnings(semantic)
custom_enable_clang_tidy(semantic)
custom_enable_coverage(semantic)

target_link_libraries(semantic PUBLIC libast liblex)
