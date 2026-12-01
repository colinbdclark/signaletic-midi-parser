#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/fuzz"
TIME_LIMIT="${1:-60}"
if [ "$#" -gt 0 ]; then
    shift
fi

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF -DSIGNALETIC_MIDI_PARSER_BUILD_FUZZERS=ON
cmake --build "${BUILD_DIR}"

mkdir -p "${BUILD_DIR}/corpus" "${BUILD_DIR}/artifacts"
"${BUILD_DIR}/fuzz/fuzz-parser" -max_total_time="${TIME_LIMIT}" -max_len=4096 -dict="${ROOT}/fuzz/status-bytes.dict" -artifact_prefix="${BUILD_DIR}/artifacts/" "$@" "${BUILD_DIR}/corpus" "${ROOT}/fuzz/corpus"
