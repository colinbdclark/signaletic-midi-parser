#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/arm"

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_TOOLCHAIN_FILE="${ROOT}/cmake/arm-none-eabi.cmake" -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build "${BUILD_DIR}"
arm-none-eabi-size "${BUILD_DIR}/libsignaletic_midi_parser.a"
