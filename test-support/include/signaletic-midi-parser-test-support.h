// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#ifndef SIGNALETIC_MIDI_PARSER_TEST_SUPPORT_H
#define SIGNALETIC_MIDI_PARSER_TEST_SUPPORT_H

#include <stdbool.h> // bool
#include <stddef.h> // size_t
#include <stdint.h> // uint8_t
#include "signaletic-midi-parser.h"

#ifdef __cplusplus
extern "C" {
#endif

enum sig_MidiParserChecker_Violation {
    sig_MidiParserChecker_Violation_NONE = 0,
    sig_MidiParserChecker_Violation_MESSAGE_WITHOUT_STATUS,
    sig_MidiParserChecker_Violation_MESSAGE_SIZE,
    sig_MidiParserChecker_Violation_MESSAGE_DATA_BYTE,
    sig_MidiParserChecker_Violation_DATA_OUTSIDE_PARSER,
    sig_MidiParserChecker_Violation_SYSEX_CHUNK_SIZE,
    sig_MidiParserChecker_Violation_SYSEX_OUTSIDE_MESSAGE,
    sig_MidiParserChecker_Violation_SYSEX_END_SIZE,
    sig_MidiParserChecker_Violation_SYSEX_NOT_ENDED,
    sig_MidiParserChecker_Violation_MESSAGE_INSIDE_SYSEX,
    sig_MidiParserChecker_Violation_MESSAGE_INVALID_STATUS,
    sig_MidiParserChecker_Violation_SYSEX_DATA_BYTE
};

struct sig_MidiParserChecker {
    struct sig_MidiParser_Callbacks callbacks;
    struct sig_MidiParser_Callbacks* next;
    const struct sig_MidiParser* parser;
    bool isInSysex;
    enum sig_MidiParserChecker_Violation firstViolation;
};

// Pass self->callbacks to sig_MidiParser_init() for the parser passed here.
// next must not be NULL.
void sig_MidiParserChecker_init(struct sig_MidiParserChecker* self,
    const struct sig_MidiParser* parser,
    struct sig_MidiParser_Callbacks* next);

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkMessage(
    const struct sig_MidiParserChecker* self,
    const uint8_t* message, size_t size);

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkSysexChunk(
    struct sig_MidiParserChecker* self,
    const uint8_t* sysexData, size_t size);

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkSysexEnd(
    struct sig_MidiParserChecker* self,
    const uint8_t* sysexData, size_t size);

/**
 * Completes the parser checks and reports any final violations.
 *
 * Call this after the final sig_MidiParser_reset().
 */
enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkFinished(
    const struct sig_MidiParserChecker* self);

struct sig_MidiReferenceModel {
    struct sig_MidiParser_Callbacks* callbacks;
    uint8_t* sysexBuffer;
    size_t sysexBufferSize;
    size_t sysexSize;
    bool isInSysex;
    uint8_t message[sig_MIDI_MAX_MESSAGE_SIZE];
    size_t messageSize;
    size_t expectedMessageSize;
    uint8_t runningStatus;
    uint8_t realtimeByte;
};

// The SysEx buffer and the callbacks must outlive the model.
void sig_MidiReferenceModel_init(struct sig_MidiReferenceModel* self,
    uint8_t* sysexBuffer, size_t sysexBufferSize,
    struct sig_MidiParser_Callbacks* callbacks);

void sig_MidiReferenceModel_feedByte(struct sig_MidiReferenceModel* self,
    uint8_t byte);

void sig_MidiReferenceModel_reset(struct sig_MidiReferenceModel* self);

#ifdef __cplusplus
}
#endif

#endif // SIGNALETIC_MIDI_PARSER_TEST_SUPPORT_H
