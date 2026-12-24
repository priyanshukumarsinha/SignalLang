cmake_minimum_required(VERSION 3.10)
project(SignalLang CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Everything except main.cpp, shared by the compiler and the tests
add_library(signal STATIC
    errorHandler/errorHandler.cpp
    symbolTable/symbolTable.cpp
    lexer/lexer.cpp
    parser/parser.cpp
    tac/tacGen.cpp
    tac/optimizer.cpp
    tac/dce.cpp
    tac/run.cpp
)
target_include_directories(signal PUBLIC errorHandler symbolTable lexer parser tac)
target_compile_options(signal PUBLIC -Wall -Wextra)

add_executable(signallang main.cpp)
target_link_libraries(signallang signal)

enable_testing()

add_executable(unit_tests Tests/main.cpp Tests/errorHandlerTest.cpp Tests/symbolTableTest.cpp)
target_link_libraries(unit_tests signal)
# assert() does nothing in a release build unless NDEBUG is removed
target_compile_options(unit_tests PRIVATE -UNDEBUG)
add_test(NAME unit_tests COMMAND unit_tests)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME programs COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/Tests/run.py $<TARGET_FILE:signallang>)
endif()
