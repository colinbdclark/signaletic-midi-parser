// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#include <stddef.h> // size_t
#include <stdint.h> // uint8_t
#include <string.h> // memcpy
#include <unity.h>
#include "signaletic-midi-parser.h"

static uint8_t sysexBuffer[4];
static struct sig_MidiParser parser;
static uint8_t lastMessage[sig_MIDI_MAX_MESSAGE_SIZE];
static size_t lastMessageSize;

static void recordMessage(struct sig_MidiParser_Callbacks* self,
    const uint8_t* message, size_t size) {
    (void) self;
    memcpy(lastMessage, message, size);
    lastMessageSize = size;
}

static struct sig_MidiParser_Callbacks callbacks = {
    recordMessage,
    sig_MidiParser_noOpSysexCallback,
    sig_MidiParser_noOpSysexEndCallback
};

void setUp(void) {
    lastMessageSize = 0;
    enum sig_MidiParser_Status status = sig_MidiParser_init(&parser,
        sysexBuffer, sizeof(sysexBuffer), &callbacks);
    TEST_ASSERT_EQUAL_INT(sig_MidiParser_Status_SUCCESS, status);
}

void tearDown(void) {}

void test_sig_MidiParser_parsesNoteOn(void) {
    const uint8_t noteOn[] = {0x90, 0x3C, 0x40};

    sig_MidiParser_feedBytes(&parser, noteOn, sizeof(noteOn));

    TEST_ASSERT_EQUAL_size_t(sizeof(noteOn), lastMessageSize);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(noteOn, lastMessage, sizeof(noteOn));
    TEST_ASSERT_TRUE(sig_MidiParser_isNoteOn(lastMessage, lastMessageSize));
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_MidiParser_parsesNoteOn);

    return UNITY_END();
}
