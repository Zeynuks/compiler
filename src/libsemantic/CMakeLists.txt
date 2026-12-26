add_library(
    libsemantic

    SemanticAnalyzer.cpp
    SemanticAnalyzer.h
)

target_include_directories(
    libsemantic
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(libsemantic)
custom_enable_sanitizers(libsemantic)
custom_enable_strict_warnings(libsemantic)
custom_enable_clang_tidy(libsemantic)
custom_enable_coverage(libsemantic)

target_link_libraries(libsemantic PUBLIC libast liblex)
