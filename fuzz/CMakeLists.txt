if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "The fuzzers need Clang with libFuzzer.")
endif()

set(FUZZ_SANITIZERS address,undefined)
set(FUZZ_LIBRARY_OPTIONS -fsanitize=fuzzer-no-link,${FUZZ_SANITIZERS} -fno-sanitize-recover=all)
set(FUZZ_FUZZER_OPTIONS -fsanitize=fuzzer,${FUZZ_SANITIZERS} -fno-sanitize-recover=all)

target_compile_options(signaletic_midi_parser PRIVATE ${FUZZ_LIBRARY_OPTIONS})
target_compile_options(signaletic_midi_parser_test_support PRIVATE ${FUZZ_LIBRARY_OPTIONS})

add_executable(fuzz-parser fuzz-parser.c)
target_compile_options(fuzz-parser PRIVATE ${SIGNALETIC_MIDI_PARSER_WARNINGS} ${FUZZ_FUZZER_OPTIONS})
target_link_options(fuzz-parser PRIVATE -fsanitize=fuzzer,${FUZZ_SANITIZERS})
target_link_libraries(fuzz-parser PRIVATE signaletic_midi_parser signaletic_midi_parser_test_support)
set_target_properties(fuzz-parser PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)
