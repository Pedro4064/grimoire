cmake_minimum_required(VERSION 3.20)

project(grimoire_testing C)
enable_testing()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

add_library(parser
    unity/unity.c
    ../src/library/parser/catalog.c
    ../src/library/parser/flash_card.c
)
target_include_directories(parser
    PUBLIC 
     ../inc
     unity
)

add_executable(test_parser
    test_parser.c
)

target_link_libraries(test_parser
    PRIVATE parser
)

add_test(
    NAME parser_tests
    COMMAND test_parser
)