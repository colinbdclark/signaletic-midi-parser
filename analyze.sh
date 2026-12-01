#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
HOST_BUILD_DIR="${ROOT}/build/analysis-host"
ARM_BUILD_DIR="${ROOT}/build/analysis-arm"
CPPCHECK="cppcheck;--enable=warning,style,performance,portability;--check-level=exhaustive;--std=c99;--error-exitcode=1;--suppress=missingIncludeSystem"

cmake -S "${ROOT}" -B "${HOST_BUILD_DIR}" -DCMAKE_C_COMPILER=clang -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF -DCMAKE_C_CLANG_TIDY=clang-tidy "-DCMAKE_C_CPPCHECK=${CPPCHECK}"
cmake --build "${HOST_BUILD_DIR}" --clean-first

CFLAGS="-fanalyzer -Werror" cmake -S "${ROOT}" -B "${ARM_BUILD_DIR}" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/cmake/arm-none-eabi.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build "${ARM_BUILD_DIR}" --clean-first
