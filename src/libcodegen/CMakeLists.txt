add_library(
    libcodegen

    VmCodegen.h
    VmCodegen.cpp
)

target_include_directories(
    libcodegen
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(libcodegen)
custom_enable_sanitizers(libcodegen)
custom_enable_strict_warnings(libcodegen)
custom_enable_clang_tidy(libcodegen)
custom_enable_coverage(libcodegen)

target_link_libraries(libcodegen PUBLIC libast libvm)
