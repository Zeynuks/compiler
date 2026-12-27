add_library(
    libast

    AstNode.h
    IAstVisitor.h
    Program.h
    Program.cpp

    attributes/AstAttribute.h

    builtins/BuiltinFunctions.cpp
    builtins/BuiltinFunctions.h
    builtins/BuiltinFunction.h
    builtins/BuiltinFunction.cpp
    builtins/BuiltinFunctionParameter.h
    builtins/BuiltinFunctionParameter.cpp

    declarations/AbstractFunctionDeclaration.h
    declarations/AbstractFunctionDeclaration.cpp
    declarations/AbstractVariableDeclaration.h
    declarations/AbstractVariableDeclaration.cpp
    declarations/Declaration.h
    declarations/Declaration.cpp
    declarations/FunctionDeclaration.h
    declarations/FunctionDeclaration.cpp
    declarations/ParameterDeclaration.h
    declarations/ParameterDeclaration.cpp
    declarations/PropertyDeclaration.cpp
    declarations/PropertyDeclaration.h

    expressions/BinaryOperation.h
    expressions/BinaryOperation.cpp
    expressions/BinaryOperationExpression.h
    expressions/BinaryOperationExpression.cpp
    expressions/Expression.h
    expressions/Expression.cpp
    expressions/FunctionCallExpression.h
    expressions/FunctionCallExpression.cpp
    expressions/LiteralExpression.h
    expressions/LiteralExpression.cpp
    expressions/UnaryOperation.h
    expressions/UnaryOperationExpression.h
    expressions/UnaryOperationExpression.cpp
    expressions/VariableExpression.cpp
    expressions/VariableExpression.h

    statements/BlockStatement.h
    statements/BlockStatement.cpp
    statements/ExpressionStatement.h
    statements/ExpressionStatement.cpp
    statements/Statement.h
    statements/PropertyStatement.h
    statements/AssignmentStatement.cpp
    statements/AssignmentStatement.h
    statements/ReturnStatement.cpp
    statements/IfStatement.h
    statements/WhileStatement.h
    statements/ForStatement.h
    statements/BreakStatement.h
    statements/ContinueStatement.h
    statements/ReturnStatement.h
)

# Заголовки библиотеки доступны другим проектам.
target_include_directories(
    libast
    PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
    $<INSTALL_INTERFACE:include>
)

custom_enable_cpp23(libast)
custom_enable_sanitizers(libast)
custom_enable_strict_warnings(libast)
custom_enable_clang_tidy(libast)
custom_enable_coverage(libast)

target_link_libraries(libast PUBLIC libtypes)
