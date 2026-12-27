add_library(
    libpipeline

    Pipeline.h
    Pipeline.cpp
)

target_include_directories(
    libpipeline
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(libpipeline)
custom_enable_sanitizers(libpipeline)
custom_enable_strict_warnings(libpipeline)
custom_enable_clang_tidy(libpipeline)
custom_enable_coverage(libpipeline)

target_link_libraries(libpipeline PUBLIC libparse libcodegen libvm libsemantic)
