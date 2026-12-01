#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/host"

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Release -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF "$@"
cmake --build "${BUILD_DIR}"
