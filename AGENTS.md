# signaletic-midi-parser Agent Guide

The library contains a MIDI 1.0 parser implemented in C, designed for use on embedded platforms. Its scope should be limited to MIDI parsing.

## Build and test

Before building, initialize the submodules, as described in [Submodules](README.md#submodules). Run the commands in this section from the repository root.

A development shell in the Nix flake provides the tools that the project's scripts need. Run each build and test command in it. If direnv has not loaded the shell, run the command through `nix develop`, for example:

```sh
nix develop --command ./run-tests.sh
```

Run `./clean.sh` when switching between the Nix shell and a local toolchain.

Build and test through the project scripts. Do not call a compiler directly.

Run the host tests. The script passes its arguments to `ctest`, and `-V` prints the result of each test.

```sh
./run-tests.sh
```

Run the fuzzer. The first argument selects the time limit in seconds, which is 60 by default. The script passes its other arguments to libFuzzer, and the fuzzer writes each input that fails to `build/fuzz/artifacts/`.

```sh
./run-fuzzers.sh
```

When the developer asks, add the fuzzer's inputs that increase coverage to the corpus in `fuzz/corpus/`:

```sh
./merge-fuzz-corpus.sh
```

Measure the tests' branch coverage of the library. The script prints a summary, and writes the annotated source to `build/coverage/html/index.html`.

```sh
./measure-coverage.sh
```

Check the library with clang-tidy, cppcheck, and GCC's static analyzer. The script fails if any of them reports a problem.

```sh
./analyze.sh
```

Compile the library with the host compiler. The script passes its arguments to CMake.

```sh
./compile.sh
```

Compile the library for a Cortex-M33, and print its size. The script passes its arguments to CMake.

```sh
./compile-arm.sh
```

Remove the build directories:

```sh
./clean.sh
```

A change is complete only when every host test passes, `analyze.sh` reports no problems, and `compile.sh` and `compile-arm.sh` build the library without new compiler warnings. Every build compiles the library with `-Wall`, `-Wextra`, `-Wpedantic`, `-Wdouble-promotion`, `-Wshadow`, `-Wconversion`, and `-Wsign-conversion`. The library compiles as C99. The header tests compile the header as C99, C11, C++14, and C++20, so a change to the header must compile without warnings in all four. The host tests run under AddressSanitizer and UndefinedBehaviorSanitizer. Sanitizer errors will cause a test to fail.

After changing `flake.nix`, evaluate it on every platform:

```sh
nix flake check --no-build --all-systems
```

Nix includes only files tracked by Git in the flake, so tell the developer which new files to stage.

## Test-driven method

Implement functionality test-first. Write one test at a time, watch it fail, and make it pass before writing the next. Tests assert observable behaviour, such as a function's return value or the messages that the parser passes to its callbacks, and never internal state.

The host tests use the Unity framework in `lib/unity`. Each test program has its own `main()`, and `tests/CMakeLists.txt` registers it with `add_parser_test()`.

### Test procedure

1. Add a test function whose body passes vacuously, such as `TEST_PASS();`, and register it in `main()` with `RUN_TEST`. Run `./run-tests.sh -V`, and confirm that the test appears in the output. Unity runs only registered tests, so this step catches a missing `RUN_TEST`.
2. Replace the vacuous body with assertions about the expected behaviour, then run the tests and watch the new test fail. A compile error counts as a failure when the function under test is not yet declared in the header.
3. Write the minimum implementation that makes the test pass.
4. Refactor only after the test passes.

If the behaviour already exists, for example when you add tests before a refactor, the test may pass at step 2. Say so when you report the work.

When the fuzzer finds a failure, add its input as a unit test, watch the test fail, and then fix the code.

Cover each new branch in the library with a test, and check it with `measure-coverage.sh`. The `default` case in `sig_MidiParser_messageDataSize()` cannot be reached, because the checks before the switch and its cases cover every byte value.

## Third-party code

Each directory in `lib/` is a third-party submodule. Do not change files in `lib/`.

## Code conventions

New code should match the style of the existing code. Where existing code does not follow one of these rules, new code nonetheless should. For anything these rules do not cover, follow the formatting of the surrounding file.

### Formatting

- Indent with four spaces.
- Write pointer declarations as `uint8_t* foo`, not `uint8_t *foo`.
- Use single spaces between tokens. Do not align declarations, `=` signs, values, or comments across lines.
- Keep functions small, and build larger functions from helpers. Separate functions with a blank line.

### Naming

- The library follows Signaletic's naming. Prefix every public function, struct, enum, and macro with `sig_`. Name a stateful object's struct in UpperCamelCase after the prefix, such as `struct sig_MidiParser`, and its functions after the struct, such as `sig_MidiParser_feedBytes()`.
- Do not encode units in identifier names. Name a variable `timeout`, not `timeoutMs`, and give its unit in a unit note, as described in [Documentation](#documentation).

Name a function for what it does:

- A function that answers a question, and changes nothing, is named as the question, such as `sig_MidiParser_isNoteOff()`.
- A function that changes its object's state and returns a result is named for the result, with a verb that shows the change, such as `nextEvent()`. Keep the change and the result in one function when the caller must act on the result.
- A function that acts on another object's data is named for what it does with the data, such as `feedBytes()`.

### Types

- Use fixed-width types such as `int16_t` and `uint32_t` instead of platform-dependent types such as `short`, `long`, and `int`. Use a platform-dependent type only where the language or a library's API requires one, such as the return type of `main()`. The ARM toolchain defines `int32_t` as `long`, so an `int32_t*` cannot be passed where an API takes an `int*`.
- Declare structs as `struct foo {}`. Use `typedef` only when it is necessary, such as for a function pointer type.

### Includes

- Include the header for each definition a file uses instead of relying on transitive includes. A source file may rely on the headers included by its own header file, such as `src/signaletic-midi-parser.c` on `include/signaletic-midi-parser.h`.
- Follow each standard library `#include` with a comment on the same line that lists the definitions the file uses from it, such as `#include <stdint.h> // uint8_t, SIZE_MAX`.

### C modules

The library is a C module, with its header in `include/` and its source file in `src/`.

- Stateless functions do not keep state or allocate memory.
- A stateful object keeps its state in a struct, such as `struct sig_MidiParser`. The caller allocates the struct. The object's `_init(self, ...)` function zeroes the state and stores configuration, and does not allocate memory. The object's other functions update the state.

#### Inline functions

Define small stateless functions, and the small functions of stateful objects, as inline so that the compiler can inline calls to them from any file:

1. Declare the function with `inline` in the header, above the banner comment that marks the inline definitions.
2. Define the function body with `inline` in the header, below the banner. Every function definition follows every declaration, so a function can call any declared function.
3. Declare the function with `extern inline`, without a body, in the source file.

The `extern inline` declaration makes the source file contain the function's only external definition. Callers use the external definition when the compiler does not inline a call, such as at `-O0`. No other file may declare an inline function with `extern`.

Every declaration of an inline function in the header must include `inline`. If one declaration omits it, every file that includes the header contains an external definition, and linking fails with duplicate symbols.

C and C++ files both include the header, so an inline function's body must compile as C99, C11, C++14, and C++20:

- Do not rely on implicit conversion from `void*`. C++ does not convert it implicitly.
- Refer only to functions, objects, and macros provided by the header. C does not allow an inline definition to refer to an identifier declared `static`, so define constants that are used by inline functions as macros or enumeration constants.
- Do not define `static` variables.

Larger functions, and helpers called only from the source file, can instead have a plain declaration in the header and an `extern inline` definition in the source file. The compiler can then inline them within the source file only.

This pattern requires C99 or later inline semantics. Do not compile with `-std=gnu89` or `-fgnu89-inline`.

Test code, including the test-support library in `test-support/`, does not need to follow this pattern, because it does not need to be fast.

### Comments

- Write comments with `//`. Use `/* ... */` only for a comment inside an expression, such as `(1u << 24) /* FZ */`. The header's existing Doxygen comments use `/** ... */`.
- Put a comment on the line above the declaration or statement it describes. Do not use trailing comments, except after a standard library `#include`, as described in [Includes](#includes).
- Do not add section-header comments. A blank line is enough to separate functions. The one exception is the banner in the header that marks where the inline function definitions begin.

Write only the comments that are allowed by [Documentation](#documentation).

## Constraints in code

Express calling rules in the code where practical, for example with types and return values. Write a doc comment only for a constraint that cannot be expressed in code.

## Documentation

Write only these:

- The commands needed to build, test, and use the library, each with a one-clause lead-in, and the constraints on using its API, in the README.
- Doc comments for constraints that cannot be expressed in code, as described in [Constraints in code](#constraints-in-code). Examples include lifetimes, values that must match each other, and intended behaviour that looks like a bug. Use one sentence for each.
- A one-line unit note, such as `// Microseconds.`, where a name does not make the unit obvious.
- The comment after each standard library `#include`, as described in [Includes](#includes).

Do not write doc comments or documentation that describe how code works or what it does, even where neighbouring declarations have them.

These rules limit what you add. They do not apply to comments and documentation that already exist:

- Keep existing comments and documentation, even where they describe how code works. Do not remove, reword, or move them unless the developer asks.
- If a change makes an existing comment inaccurate, change only the inaccurate words, and tell the developer what you changed.
- When you delete code, delete the comments that describe only that code.
- Comments that you added earlier in the same task do not count as existing.

## Writing documents and comments

Describe how things work now and what to do. When you revise a document or comment, replace the old wording instead of describing what changed. Do not write "This replaces the earlier approach" or "Previously this section said X." Leave comparisons with earlier designs out of READMEs, plans, specs, and comments. Decision records such as ADRs, changelogs, and postmortems may discuss earlier choices.

Explain the reason for an implementation only when the reason is a constraint. Discuss alternatives with the developer while a decision is open.

- Use concrete nouns and verbs, such as "includes" rather than "carries" and "provides" rather than "exposes". Keep technical terms that make the meaning clearer.
- Do not write sentences that repeat a heading, command, or nearby explanation. Do not write comments that restate the next line of code.
- Put prerequisites before commands. Say where to run each command and what each argument or environment variable selects. Put each step of a multi-step procedure in its own code block. Check paths and examples against the implementation.
- Do not put comments in console examples. Describe the command in the sentence before its code block.
- Distinguish what is intended from what has been tested. A successful build does not show that the library works.
- Explain each thing in one place, and link to it from elsewhere.
- Use the serial comma: "words, images, and credits."
- In Markdown files, GitHub issues, pull request descriptions, and comments, put each paragraph and each list item on a single line. Do not wrap lines at a fixed width. Reflow an existing wrapped paragraph only when you revise it.
- Use only ASCII characters in documentation and code comments. Write "section", "by", "->", and "--" instead of symbols such as `§`, `×`, `→`, and `—`.

### Sentence structure

Ascribe an action only to the component, program, or person that performs it, never to a condition, measurement, or data structure. Put a condition in an "if" or "when" clause, which may come first. Refer to other documents in the passive voice: "which is described in [Building and testing]", not "which [Building and testing] describes." Keep sentences short. Define each term in its own sentence, and avoid long chains of qualifications.

- Not "A full buffer triggers a chunk callback," but "When the SysEx buffer is full and another byte arrives, the parser passes the buffer's contents to the chunk callback."
- Not "Running status supplies the missing status byte," but "When a data byte arrives without a status byte, the parser uses the status byte of the most recent channel message."

### Describing code

Describe what code does for a reader who has not seen it, not how it is written. Reread each description without the code open, and rewrite any phrase that only makes sense with it open.

- Say what a value means, not the name of the variable that contains it. Not "the parser's `runningStatusByte`," but "the status byte of the most recent channel message."
- Give each condition or consequence its own sentence, rather than chaining a function's checks in the order it runs them. Not "It dispatches realtime bytes immediately and drops data bytes without a running status," but "The parser passes each realtime byte to the message callback as soon as it arrives. Data bytes that arrive when there is no running status are discarded."
- Pair each action with what causes it. Not "The parser starts or ends SysEx messages," but "The parser starts a SysEx message when it receives `0xF0`, and ends it when it receives End of Exclusive or another non-realtime status byte."

### Word choice

- Avoid jargon such as "load-bearing". Use a plain word such as "essential", or state the consequence.
- Avoid "owns", "owned by", and "ownership", except for memory ownership in languages that define it, such as Rust, and for money, property, and rights such as copyright. Use the verb that describes the relationship, such as contains, declares, defines, runs, handles, decides, or is responsible for.
- Do not use "holds" or "carries" to mean "contains". Use "contains" or a more specific verb.
- Do not use "hand-off" as a noun. Name the thing, such as a channel or a queue, or use the verb "hand off".

## Git

Leave staging and committing to the developer unless they ask. When you stage, name each path. Do not run `git add -A` or stage files broadly.

When the developer asks for a commit, use the commit message they provide. Do not write commit messages, even when asked to.

Check moves and renames with read-only commands such as `git status`, `git diff`, and `ls`. If the index must record a rename, such as a moved directory or a submodule, stage only that path and tell the developer.
