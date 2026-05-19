cmake_minimum_required(VERSION 3.16)
project(NotationTest LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()

set(TEST_SOURCES
    test_notation.cpp
    ../src/utility/notation/NotationParser.cpp
    ../src/utility/notation/FenParser.cpp
    ../src/utility/notation/IccsParser.cpp
    ../src/utility/notation/ChinesePgnParser.cpp
    ../src/utility/notation/WxfParser.cpp
    ../src/model/ChessBoard.cpp
    ../src/model/ChessPiece.cpp
    ../src/model/GameState.cpp
    ../src/utility/Logger.cpp
)

qt_add_executable(test_notation ${TEST_SOURCES})

target_include_directories(test_notation PRIVATE
    ${CMAKE_SOURCE_DIR}/../src
    ${CMAKE_SOURCE_DIR}/../src/model
    ${CMAKE_SOURCE_DIR}/../src/utility/notation
)

target_link_libraries(test_notation PRIVATE Qt6::Core Qt6::Test)

add_test(NAME NotationTest COMMAND test_notation)
