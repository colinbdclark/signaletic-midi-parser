#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/fuzz"

"${BUILD_DIR}/fuzz/fuzz-parser" -merge=1 -use_counters=0 -max_len=4096 "${ROOT}/fuzz/corpus" "${BUILD_DIR}/corpus"
