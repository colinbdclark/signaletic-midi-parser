cmake_minimum_required(VERSION 3.13)

if(NOT DEFINED ENV{PICO_SDK_PATH})
    message(FATAL_ERROR "Set PICO_SDK_PATH to the Pico SDK's directory.")
endif()

if(NOT EXISTS ${ON_DEVICE_TESTING_PATH}/CMakeLists.txt)
    message(FATAL_ERROR "The on-device-testing harness is missing. Initialize the submodules, or set ON_DEVICE_TESTING_PATH to the harness's directory.")
endif()

set(PICO_BOARD pico2 CACHE STRING "The Pico SDK board that the tests are built for")

include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(signaletic-midi-parser-device-tests C CXX ASM)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_subdirectory(../.. signaletic-midi-parser)
add_subdirectory(../lib/unity unity)
add_subdirectory(${ON_DEVICE_TESTING_PATH} on-device-testing)

set(WARNINGS -Wall -Wextra -Wpedantic -Wdouble-promotion -Wshadow -Wconversion -Wsign-conversion)
set(TESTS_DIR ${CMAKE_CURRENT_LIST_DIR}/..)

set_source_files_properties(main.cpp PROPERTIES COMPILE_OPTIONS "${WARNINGS}")

function(add_device_test name source standard)
    add_executable(${name} ${source} main.cpp)
    set_source_files_properties(${source} PROPERTIES
        COMPILE_OPTIONS "${WARNINGS};-std=$<TARGET_PROPERTY:TEST_LANGUAGE_STANDARD>;-include;${CMAKE_CURRENT_LIST_DIR}/run-tests.h"
        COMPILE_DEFINITIONS main=runTests
    )
    set_target_properties(${name} PROPERTIES TEST_LANGUAGE_STANDARD ${standard})
    target_link_libraries(${name} PRIVATE
        signaletic_midi_parser
        signaletic_midi_parser_test_support
        unity::framework
        pico_stdlib
        pico_bootsel_via_double_reset
        on_device_testing_pico
    )
    target_include_directories(${name} PRIVATE ${TESTS_DIR}/support)
    target_compile_definitions(${name} PRIVATE
        ON_DEVICE_TESTING_REPORT_STACK=1
        PICO_STDIO_USB_ENABLE_RESET_VIA_VENDOR_INTERFACE=1
        PICO_STDIO_USB_ENABLE_RESET_VIA_BAUD_RATE=1
    )
    pico_enable_stdio_usb(${name} 1)
    pico_enable_stdio_uart(${name} 0)
endfunction()

add_device_test(test-signaletic-midi-parser ${TESTS_DIR}/test-signaletic-midi-parser.c gnu11)
add_device_test(test-header-c99 ${TESTS_DIR}/test-header.c gnu99)
add_device_test(test-header-c11 ${TESTS_DIR}/test-header.c gnu11)
add_device_test(test-header-cxx14 ${TESTS_DIR}/test-header.cpp gnu++14)
add_device_test(test-header-cxx20 ${TESTS_DIR}/test-header.cpp gnu++20)
add_device_test(test-checker ${TESTS_DIR}/test-checker.c gnu11)
add_device_test(test-reference-model ${TESTS_DIR}/test-reference-model.c gnu11)
add_device_test(test-chromium-vectors ${TESTS_DIR}/test-chromium-vectors.c gnu11)
add_device_test(test-arduino-vectors ${TESTS_DIR}/test-arduino-vectors.c gnu11)
add_device_test(benchmark-parser benchmark-parser.c gnu11)
