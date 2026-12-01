#!/bin/sh

set -eu
ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${ROOT}/build/coverage"
PROFILE_DIR="${BUILD_DIR}/profiles"
PROFILE="${BUILD_DIR}/tests.profdata"
COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping"

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ "-DCMAKE_C_FLAGS=${COVERAGE_FLAGS}" "-DCMAKE_CXX_FLAGS=${COVERAGE_FLAGS}" -DCMAKE_EXE_LINKER_FLAGS=-fprofile-instr-generate
cmake --build "${BUILD_DIR}"

rm -rf "${PROFILE_DIR}"
LLVM_PROFILE_FILE="${PROFILE_DIR}/%p.profraw" ctest --test-dir "${BUILD_DIR}" --output-on-failure --no-tests=error
llvm-profdata merge -sparse -o "${PROFILE}" "${PROFILE_DIR}"/*.profraw

set --
for test in "${BUILD_DIR}"/tests/test-*; do
    if [ -f "${test}" ] && [ -x "${test}" ]; then
        set -- "$@" "-object=${test}"
    fi
done

llvm-cov show -format=html "-output-dir=${BUILD_DIR}/html" -show-branches=count "-instr-profile=${PROFILE}" "$@" -sources "${ROOT}/src" "${ROOT}/include"
llvm-cov report -show-branch-summary "-instr-profile=${PROFILE}" "$@" -sources "${ROOT}/src" "${ROOT}/include"
echo "The annotated source is in ${BUILD_DIR}/html/index.html."
