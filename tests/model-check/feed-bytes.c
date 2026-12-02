// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#include <stdbool.h> // bool
#include <stddef.h> // size_t, NULL
#include <stdint.h> // uint8_t
#include <stdlib.h> // free, malloc
#include "signaletic-midi-parser.h"

// The justfile's model-check recipe defines INPUT_SIZE and MAX_SYSEX_BUFFER_SIZE.

bool nondet_bool(void);
uint8_t nondet_uint8_t(void);
size_t nondet_size_t(void);

static struct sig_MidiParser parser;
static size_t sysexBufferSize;

static void feedByte(void) {
    uint8_t byte = nondet_uint8_t();
    sig_MidiParser_feedBytes(&parser, &byte, 1);
}

static void checkMessage(struct sig_MidiParser_Callbacks* self,
    const uint8_t* message, size_t size) {
    (void) self;
    __CPROVER_assert(size >= 1 && size <= sig_MIDI_MAX_MESSAGE_SIZE,
        "a message has one to three bytes");
    __CPROVER_assert(__CPROVER_r_ok(message, size),
        "a message can be read");
    __CPROVER_assert(message[0] >= 0x80,
        "a message starts with a status byte");
}

static void checkSysexChunk(struct sig_MidiParser_Callbacks* self,
    const uint8_t* sysexData, size_t size) {
    (void) self;
    __CPROVER_assert(size == sysexBufferSize,
        "a SysEx chunk fills the SysEx buffer");
    __CPROVER_assert(__CPROVER_r_ok(sysexData, size),
        "a SysEx chunk can be read");
}

static void checkSysexEnd(struct sig_MidiParser_Callbacks* self,
    const uint8_t* sysexData, size_t size) {
    (void) self;
    __CPROVER_assert(size <= sysexBufferSize,
        "the end of a SysEx message fits in the SysEx buffer");
    __CPROVER_assert(size == 0 || __CPROVER_r_ok(sysexData, size),
        "the end of a SysEx message can be read");
}

int main(void) {
    struct sig_MidiParser_Callbacks callbacks = {
        checkMessage,
        checkSysexChunk,
        checkSysexEnd
    };

    sysexBufferSize = nondet_size_t();
    __CPROVER_assume(sysexBufferSize >= 1 &&
        sysexBufferSize <= MAX_SYSEX_BUFFER_SIZE);
    uint8_t* sysexBuffer = (uint8_t*) malloc(sysexBufferSize);
    __CPROVER_assume(sysexBuffer != NULL);

    enum sig_MidiParser_Status status = sig_MidiParser_init(&parser,
        sysexBuffer, sysexBufferSize, &callbacks);
    __CPROVER_assert(status == sig_MidiParser_Status_SUCCESS,
        "the parser initializes");

    for (size_t i = 0; i < INPUT_SIZE; i++) {
        if (nondet_bool()) {
            sig_MidiParser_reset(&parser);
        }

        feedByte();
    }

    sig_MidiParser_reset(&parser);
    free(sysexBuffer);

    return 0;
}
