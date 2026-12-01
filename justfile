set shell := ["/bin/sh", "-eu", "-c"]
set positional-arguments

arm_toolchain := justfile_directory() / "cmake/arm-none-eabi.cmake"
fuzzer := "build/fuzz/fuzz/fuzz-parser"
cppcheck := "cppcheck;--enable=warning,style,performance,portability;--check-level=exhaustive;--std=c99;--error-exitcode=1;--suppress=missingIncludeSystem"
coverage_flags := "-fprofile-instr-generate -fcoverage-mapping"

# List commands.
default:
  @just --list --unsorted

# Run the host tests under AddressSanitizer and UndefinedBehaviorSanitizer, passing any arguments to ctest.
test *args:
  cmake -S . -B build/tests -DCMAKE_BUILD_TYPE=Debug
  cmake --build build/tests
  ctest --test-dir build/tests --output-on-failure --no-tests=error "$@"

# Check the library with clang-tidy, cppcheck, and GCC's static analyzer.
analyze:
  cmake -S . -B build/analysis-host -DCMAKE_C_COMPILER=clang -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF -DCMAKE_C_CLANG_TIDY=clang-tidy '-DCMAKE_C_CPPCHECK={{cppcheck}}'
  cmake --build build/analysis-host --clean-first
  CFLAGS='-fanalyzer -Werror' cmake -S . -B build/analysis-arm '-DCMAKE_TOOLCHAIN_FILE={{arm_toolchain}}' -DCMAKE_BUILD_TYPE=Release
  cmake --build build/analysis-arm --clean-first

# Compile the library with the host compiler, passing any arguments to CMake.
compile *args:
  cmake -S . -B build/host -DCMAKE_BUILD_TYPE=Release -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF "$@"
  cmake --build build/host

# Compile the library for a Cortex-M33 and print its size, passing any arguments to CMake.
compile-arm *args:
  cmake -S . -B build/arm '-DCMAKE_TOOLCHAIN_FILE={{arm_toolchain}}' -DCMAKE_BUILD_TYPE=Release "$@"
  cmake --build build/arm
  arm-none-eabi-size build/arm/libsignaletic_midi_parser.a

# Run the tests and the static analysis, and compile the library for the host and for ARM.
check: test analyze compile compile-arm

# Run the fuzzer for a time limit in seconds, passing any other arguments to libFuzzer.
fuzz seconds="60" *args: build-fuzzer
  mkdir -p build/fuzz/corpus build/fuzz/artifacts
  shift; '{{fuzzer}}' '-max_total_time={{seconds}}' -max_len=4096 -dict=fuzz/status-bytes.dict -artifact_prefix=build/fuzz/artifacts/ "$@" build/fuzz/corpus fuzz/corpus

# Add the fuzzer's inputs that reach new edges to the corpus in fuzz/corpus/.
merge-corpus: build-fuzzer
  '{{fuzzer}}' -merge=1 -use_counters=0 -max_len=4096 fuzz/corpus build/fuzz/corpus

# Measure the tests' branch coverage of the library's source and header.
coverage:
  #!/bin/sh
  set -eu
  cmake -S . -B build/coverage -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_C_FLAGS={{coverage_flags}}' '-DCMAKE_CXX_FLAGS={{coverage_flags}}' -DCMAKE_EXE_LINKER_FLAGS=-fprofile-instr-generate
  cmake --build build/coverage
  rm -rf build/coverage/profiles
  LLVM_PROFILE_FILE="$PWD/build/coverage/profiles/%p.profraw" ctest --test-dir build/coverage --output-on-failure --no-tests=error
  llvm-profdata merge -sparse -o build/coverage/tests.profdata build/coverage/profiles/*.profraw
  set --
  for test in build/coverage/tests/test-*; do
      if [ -f "$test" ] && [ -x "$test" ]; then
          set -- "$@" "-object=$test"
      fi
  done
  llvm-cov show -format=html -output-dir=build/coverage/html -show-branches=count -instr-profile=build/coverage/tests.profdata "$@" -sources src include
  llvm-cov report -show-branch-summary -instr-profile=build/coverage/tests.profdata "$@" -sources src include
  echo "The annotated source is in build/coverage/html/index.html."

# Evaluate the flake on every platform without building.
check-flake:
  nix flake check --no-build --all-systems

# Remove the build directories.
clean:
  rm -rf build

[private]
build-fuzzer:
  cmake -S . -B build/fuzz -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_COMPILER=clang -DSIGNALETIC_MIDI_PARSER_BUILD_TESTS=OFF -DSIGNALETIC_MIDI_PARSER_BUILD_FUZZERS=ON
  cmake --build build/fuzz
