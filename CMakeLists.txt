cmake_minimum_required(VERSION 3.13)

project(signaletic-midi-parser LANGUAGES C)

add_library(signaletic_midi_parser STATIC
    src/signaletic-midi-parser.c
)
add_library(signaletic::midi_parser ALIAS signaletic_midi_parser)

target_include_directories(signaletic_midi_parser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

set_target_properties(signaletic_midi_parser PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

set(SIGNALETIC_MIDI_PARSER_WARNINGS)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    set(SIGNALETIC_MIDI_PARSER_WARNINGS -Wall -Wextra -Wpedantic -Wdouble-promotion -Wshadow -Wconversion -Wsign-conversion)
endif()

target_compile_options(signaletic_midi_parser PRIVATE ${SIGNALETIC_MIDI_PARSER_WARNINGS})

add_library(signaletic_midi_parser_test_support STATIC EXCLUDE_FROM_ALL
    test-support/src/signaletic-midi-parser-test-support.c
)
add_library(signaletic::midi_parser_test_support ALIAS signaletic_midi_parser_test_support)

target_include_directories(signaletic_midi_parser_test_support PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/test-support/include
)

target_link_libraries(signaletic_midi_parser_test_support PUBLIC signaletic_midi_parser)

set_target_properties(signaletic_midi_parser_test_support PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

target_compile_options(signaletic_midi_parser_test_support PRIVATE ${SIGNALETIC_MIDI_PARSER_WARNINGS})

set(SIGNALETIC_MIDI_PARSER_TESTS_BY_DEFAULT OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CMAKE_CROSSCOMPILING)
    set(SIGNALETIC_MIDI_PARSER_TESTS_BY_DEFAULT ON)
endif()

option(SIGNALETIC_MIDI_PARSER_BUILD_TESTS "Build the tests, and build the library with sanitizers" ${SIGNALETIC_MIDI_PARSER_TESTS_BY_DEFAULT})

if(SIGNALETIC_MIDI_PARSER_BUILD_TESTS)
    enable_language(CXX)
    enable_testing()
    add_subdirectory(tests)
endif()

option(SIGNALETIC_MIDI_PARSER_BUILD_FUZZERS "Build the fuzzers with libFuzzer, and build the library with sanitizers" OFF)

if(SIGNALETIC_MIDI_PARSER_BUILD_FUZZERS)
    add_subdirectory(tests/fuzz)
endif()
