// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#ifndef VECTOR_TEST_H
#define VECTOR_TEST_H

#include <stddef.h> // size_t, NULL
#include <stdint.h> // uint8_t
#include <stdlib.h> // free, malloc
#include <string.h> // memcmp, memcpy
#include <unity.h>
#include "signaletic-midi-parser.h"
#include "signaletic-midi-parser-test-support.h"

#define VECTOR_SYSEX_BUFFER_SIZE 16
#define VECTOR_MAX_EVENTS 128
#define VECTOR_MAX_EVENT_SIZE 16

enum VectorEventKind {
    VectorEventKind_MESSAGE,
    VectorEventKind_SYSEX_CHUNK,
    VectorEventKind_SYSEX_END
};

struct VectorEvent {
    enum VectorEventKind kind;
    uint8_t bytes[VECTOR_MAX_EVENT_SIZE];
    size_t size;
};

struct VectorRecorder {
    struct sig_MidiParser_Callbacks callbacks;
    struct VectorEvent events[VECTOR_MAX_EVENTS];
    size_t numEvents;
};

struct VectorTest {
    uint8_t* parserBuffer;
    uint8_t* modelBuffer;
    struct sig_MidiParser parser;
    struct sig_MidiParserChecker checker;
    struct sig_MidiReferenceModel model;
    struct VectorRecorder parserEvents;
    struct VectorRecorder modelEvents;
};

static struct VectorTest vectorTest;

static inline void vectorTest_record(struct sig_MidiParser_Callbacks* self,
    enum VectorEventKind kind, const uint8_t* bytes, size_t size) {
    struct VectorRecorder* recorder = (struct VectorRecorder*) self;
    TEST_ASSERT_LESS_THAN_size_t(VECTOR_MAX_EVENTS, recorder->numEvents);
    TEST_ASSERT_LESS_OR_EQUAL_size_t(VECTOR_MAX_EVENT_SIZE, size);

    struct VectorEvent* event = &recorder->events[recorder->numEvents];
    event->kind = kind;
    memcpy(event->bytes, bytes, size);
    event->size = size;
    recorder->numEvents++;
}

static inline void vectorTest_recordMessage(
    struct sig_MidiParser_Callbacks* self, const uint8_t* message,
    size_t size) {
    vectorTest_record(self, VectorEventKind_MESSAGE, message, size);
}

static inline void vectorTest_recordSysexChunk(
    struct sig_MidiParser_Callbacks* self, const uint8_t* sysexData,
    size_t size) {
    vectorTest_record(self, VectorEventKind_SYSEX_CHUNK, sysexData, size);
}

static inline void vectorTest_recordSysexEnd(
    struct sig_MidiParser_Callbacks* self, const uint8_t* sysexData,
    size_t size) {
    vectorTest_record(self, VectorEventKind_SYSEX_END, sysexData, size);
}

static inline void vectorTest_freeBuffers(void) {
    free(vectorTest.parserBuffer);
    free(vectorTest.modelBuffer);
    vectorTest.parserBuffer = NULL;
    vectorTest.modelBuffer = NULL;
}

static inline void vectorTest_initRecorder(struct VectorRecorder* recorder) {
    recorder->callbacks.onMessage = vectorTest_recordMessage;
    recorder->callbacks.onSysexChunk = vectorTest_recordSysexChunk;
    recorder->callbacks.onSysexEnd = vectorTest_recordSysexEnd;
    recorder->numEvents = 0;
}

static inline void vectorTest_init(size_t sysexBufferSize) {
    vectorTest_freeBuffers();
    vectorTest.parserBuffer = (uint8_t*) malloc(sysexBufferSize);
    vectorTest.modelBuffer = (uint8_t*) malloc(sysexBufferSize);
    TEST_ASSERT_NOT_NULL(vectorTest.parserBuffer);
    TEST_ASSERT_NOT_NULL(vectorTest.modelBuffer);

    vectorTest_initRecorder(&vectorTest.parserEvents);
    vectorTest_initRecorder(&vectorTest.modelEvents);
    sig_MidiParserChecker_init(&vectorTest.checker, &vectorTest.parser,
        &vectorTest.parserEvents.callbacks);
    enum sig_MidiParser_Status status = sig_MidiParser_init(&vectorTest.parser,
        vectorTest.parserBuffer, sysexBufferSize,
        &vectorTest.checker.callbacks);
    TEST_ASSERT_EQUAL_INT(sig_MidiParser_Status_SUCCESS, status);
    sig_MidiReferenceModel_init(&vectorTest.model, vectorTest.modelBuffer,
        sysexBufferSize, &vectorTest.modelEvents.callbacks);
}

static inline void vectorTest_feed(const uint8_t* bytes, size_t size) {
    sig_MidiParser_feedBytes(&vectorTest.parser, bytes, size);
    for (size_t i = 0; i < size; i++) {
        sig_MidiReferenceModel_feedByte(&vectorTest.model, bytes[i]);
    }
}

static inline void vectorTest_assertSameEvents(void) {
    const struct VectorRecorder* expected = &vectorTest.modelEvents;
    const struct VectorRecorder* actual = &vectorTest.parserEvents;
    TEST_ASSERT_EQUAL_size_t(expected->numEvents, actual->numEvents);

    for (size_t i = 0; i < expected->numEvents; i++) {
        TEST_ASSERT_EQUAL_INT(expected->events[i].kind,
            actual->events[i].kind);
        TEST_ASSERT_EQUAL_size_t(expected->events[i].size,
            actual->events[i].size);
        TEST_ASSERT_EQUAL_MEMORY(expected->events[i].bytes,
            actual->events[i].bytes, expected->events[i].size);
    }
}

static inline void vectorTest_finish(void) {
    sig_MidiParser_reset(&vectorTest.parser);
    sig_MidiReferenceModel_reset(&vectorTest.model);
    enum sig_MidiParserChecker_Violation firstViolation =
        vectorTest.checker.firstViolation;
    enum sig_MidiParserChecker_Violation finishedViolation =
        sig_MidiParserChecker_checkFinished(&vectorTest.checker);
    vectorTest_freeBuffers();

    TEST_ASSERT_EQUAL_INT(sig_MidiParserChecker_Violation_NONE, firstViolation);
    TEST_ASSERT_EQUAL_INT(sig_MidiParserChecker_Violation_NONE,
        finishedViolation);
    vectorTest_assertSameEvents();
}

static inline void vectorTest_assertEvent(size_t index,
    enum VectorEventKind kind, const uint8_t* bytes, size_t size) {
    TEST_ASSERT_LESS_THAN_size_t(vectorTest.parserEvents.numEvents, index);

    const struct VectorEvent* event = &vectorTest.parserEvents.events[index];
    TEST_ASSERT_EQUAL_INT(kind, event->kind);
    TEST_ASSERT_EQUAL_size_t(size, event->size);
    if (size > 0) {
        TEST_ASSERT_EQUAL_HEX8_ARRAY(bytes, event->bytes, size);
    }
}

static inline void vectorTest_assertSysex(const uint8_t* expected,
    size_t size) {
    size_t offset = 0;
    const struct VectorRecorder* events = &vectorTest.parserEvents;
    TEST_ASSERT_GREATER_THAN_size_t(0, events->numEvents);

    for (size_t i = 0; i < events->numEvents; i++) {
        const struct VectorEvent* event = &events->events[i];
        enum VectorEventKind kind = i == events->numEvents - 1 ?
            VectorEventKind_SYSEX_END : VectorEventKind_SYSEX_CHUNK;
        TEST_ASSERT_EQUAL_INT(kind, event->kind);
        TEST_ASSERT_LESS_OR_EQUAL_size_t(size, offset + event->size);
        TEST_ASSERT_EQUAL_MEMORY(expected + offset, event->bytes, event->size);
        offset += event->size;
    }

    TEST_ASSERT_EQUAL_size_t(size, offset);
}

#define FEED(...) do { \
    const uint8_t bytes[] = {__VA_ARGS__}; \
    vectorTest_feed(bytes, sizeof(bytes)); \
} while (0)

#define ASSERT_NUM_EVENTS(count) \
    TEST_ASSERT_EQUAL_size_t((count), vectorTest.parserEvents.numEvents)

#define ASSERT_EVENT(index, kind, ...) do { \
    const uint8_t expected[] = {__VA_ARGS__}; \
    vectorTest_assertEvent((index), (kind), expected, sizeof(expected)); \
} while (0)

#define ASSERT_MESSAGE(index, ...) \
    ASSERT_EVENT((index), VectorEventKind_MESSAGE, __VA_ARGS__)

#define ASSERT_SYSEX_CHUNK(index, ...) \
    ASSERT_EVENT((index), VectorEventKind_SYSEX_CHUNK, __VA_ARGS__)

#define ASSERT_SYSEX_END(index, ...) \
    ASSERT_EVENT((index), VectorEventKind_SYSEX_END, __VA_ARGS__)

#endif // VECTOR_TEST_H
