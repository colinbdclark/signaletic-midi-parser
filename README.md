# Signaletic MIDI Parser

A low-level, portable C parser for MIDI 1.0. It is designed for embedded microcontroller platforms, but can be used in other environments too. The parser depends on a minimal subset of the C standard library (`stddef.h`, `stdbool.h`, and `stdint.h` only) and does not allocate memory. It can be built with a C99 or higher compiler, and can be included in C++14 or higher projects.

## Functionality

The library parses MIDI byte streams and fires a callback whenever messages are available. Realtime messages are passed immediately, even if they arrive in the middle of another message. The parser supports running status and arbitrary System Exclusive messages, which are provided in chunks. 

## Building

### Integrating with CMake Projects

These instructions assume CMake 3.13 or later.

1. Add the project as a submodule:

```sh
git submodule add https://github.com/lichen-community-systems/signaletic-midi-parser.git lib/signaletic-midi-parser
```

2. Add it to your CMakeLists.txt and link it to your target:

```cmake
add_subdirectory(lib/signaletic-midi-parser)
target_link_libraries(your-target PRIVATE signaletic_midi_parser)
```

### Other Build Systems

Copy the header and .c file into your project, and build it however you like, using C99 or higher without `-std=gnu89` or `-fgnu89-inline`.

## Usage

### Minimal Example

```c
#include <stddef.h>
#include <stdint.h>
#include "signaletic-midi-parser.h"

static void onMessage(struct sig_MidiParser_Callbacks* self,
    const uint8_t* message, size_t size) {
    // Handle an incoming MIDI message.
}

int main(void) {
    struct sig_MidiParser_Callbacks callbacks = {
        onMessage,
        sig_MidiParser_noOpSysexCallback,
        sig_MidiParser_noOpSysexEndCallback
    };

    // Allocate a buffer for holding SysEx chunks.
    uint8_t sysexBuffer[32];

    // Create and initialize a parser.
    struct sig_MidiParser parser;
    sig_MidiParser_init(&parser, sysexBuffer, sizeof(sysexBuffer), &callbacks);

    // Feed the parser bytes when they arrive (e.g. from a UART interrupt).
    const uint8_t noteOn[] = {0x90, 0x3C, 0x40};
    sig_MidiParser_feedBytes(&parser, noteOn, sizeof(noteOn));

    return 0;
}
```

### Storing State for Callbacks

```c
#include <stddef.h>
#include <stdint.h>
#include "signaletic-midi-parser.h"

struct NoteCounter {
    // Parser callbacks must be the struct's first member.
    struct sig_MidiParser_Callbacks callbacks;
    uint32_t numNoteOns;
};

static void countNoteOns(struct sig_MidiParser_Callbacks* self,
    const uint8_t* message, size_t size) {
    struct NoteCounter* counter = (struct NoteCounter*) self;
    if (sig_MidiParser_isNoteOn(message, size)) {
        counter->numNoteOns++;
    }
}

int main(void) {
    struct NoteCounter counter = {
        {
            countNoteOns,
            sig_MidiParser_noOpSysexCallback,
            sig_MidiParser_noOpSysexEndCallback
        },
        0
    };

    uint8_t sysexBuffer[32];
    struct sig_MidiParser parser;
    sig_MidiParser_init(&parser, sysexBuffer, sizeof(sysexBuffer),
        &counter.callbacks);

    const uint8_t noteOn[] = {0x90, 0x3C, 0x40};
    sig_MidiParser_feedBytes(&parser, noteOn, sizeof(noteOn));

    return counter.numNoteOns == 1 ? 0 : 1;
}
```

### SysEx Messages

The final chunk of a complete SysEx message will end with an End of Exclusive (`0xF7`) byte. If the SysEx message is interrupted by a status byte or a call to `sig_MidiParser_reset()`, it will not include `0xF7`, and the final chunk may be empty.

### Ignoring Events

To ignore an event, use a built-in no-op callback such as `sig_MidiParser_noOpSysexCallback()`.

### Constraints

- The SysEx buffer and callbacks must outlive the parser.
- `sig_MidiParser_init()` will return `sig_MidiParser_Status_SUCCESS` if the parser was successfully initialized. Otherwise, the parser's state is invalid and it should not be used.
- Data passed to a callback is valid until the callback returns or until it feeds more bytes to the parser.
- If a status byte ends a SysEx message and the SysEx end callback feeds more bytes to the parser, the parser processes those bytes before the status byte.
- Only feed a parser bytes from one thread or interrupt handler at a time.

## Development and Testing

### Submodules

After cloning the repository for the first time, initialize all submodules:

```sh
git submodule update --init
```

### Nix

The project provides a Nix flake that declares a development shell that provides all necessary dependencies.

### Running Tests

The tests run under AddressSanitizer and UndefinedBehaviorSanitizer. To run them:

```sh
nix develop --command ./run-tests.sh
```

The testing script passes its arguments to ctest.

### Fuzzing

The fuzzer runs under AddressSanitizer and UndefinedBehaviorSanitizer. To run it for 60 seconds:

```sh
nix develop --command ./run-fuzzers.sh
```

The first argument sets the time limit in seconds. The script passes its other arguments to libFuzzer. The fuzzer writes failed inputs to `build/fuzz/artifacts/`.

To add the inputs that increase coverage to the corpus in `fuzz/corpus/` after running the fuzzer:

```sh
nix develop --command ./merge-fuzz-corpus.sh
```

### Measuring Coverage

To measure the branch coverage of the unit tests:

```sh
nix develop --command ./measure-coverage.sh
```

The script prints a summary of the results and writes the annotated source to `build/coverage/html/index.html`.

### Static Analysis

To check the library with clang-tidy, cppcheck, and GCC's static analyzer:

```sh
nix develop --command ./analyze.sh
```

The script fails if the static analyzers report a problem. The clang-tidy checks are listed in `.clang-tidy`.

### Compiling for the Host

To compile the library with the host compiler:

```sh
nix develop --command ./compile.sh
```

The compile script passes its arguments to CMake, and builds the library without the tests.

### Compiling for ARM

To compile the library for a Cortex-M33:

```sh
nix develop --command ./compile-arm.sh
```

The compile script passes its arguments to CMake.

### Cleaning

To remove the build directories:

```sh
./clean.sh
```

## License

The library is copyright 2026, Lichen Community Systems Worker Cooperative Canada, and is released under the [BSD 3-Clause License](LICENSE).
