add_library(
    libtypes

    BuiltinTypes.h
    BuiltinTypes.cpp
    Type.h
    Type.cpp
    ValueType.h
    ValueType.cpp
)

# Заголовки библиотеки доступны другим проектам.
target_include_directories(
    libtypes
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(libtypes)
custom_enable_sanitizers(libtypes)
custom_enable_strict_warnings(libtypes)
custom_enable_clang_tidy(libtypes)
custom_enable_coverage(libtypes)
