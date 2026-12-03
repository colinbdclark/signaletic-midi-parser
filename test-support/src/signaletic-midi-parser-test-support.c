// Copyright 2026 Lichen Community Systems Worker Cooperative Canada
// SPDX-License-Identifier: BSD-3-Clause

#include "signaletic-midi-parser-test-support.h"

static bool liesWithin(const uint8_t* data, size_t size, const void* start,
    size_t length) {
    uintptr_t offset = (uintptr_t) data - (uintptr_t) start;
    return (uintptr_t) data >= (uintptr_t) start && offset <= length &&
        size <= length - offset;
}

static bool isRealtime(uint8_t status) {
    return status >= sig_MIDI_STATUS_TIMING_CLOCK;
}

static bool isMessageStatus(uint8_t status) {
    switch (status) {
        case sig_MIDI_STATUS_SYSEX_START:
        case 0xF4:
        case 0xF5:
        case sig_MIDI_STATUS_SYSEX_END:
        case 0xF9:
        case 0xFD:
            return false;
        default:
            return true;
    }
}

static bool containsOnlySysexBytes(const struct sig_MidiParserChecker* self,
    const uint8_t* sysexData, size_t size, bool mayEnd) {
    for (size_t i = 0; i < size; i++) {
        bool isStart = i == 0 && !self->isInSysex;
        bool isEnd = mayEnd && i == size - 1 &&
            sysexData[i] == sig_MIDI_STATUS_SYSEX_END;
        if (sysexData[i] >= 0x80 && !isStart && !isEnd) {
            return false;
        }
    }

    return true;
}

static void recordViolation(struct sig_MidiParserChecker* self,
    enum sig_MidiParserChecker_Violation violation) {
    if (self->firstViolation == sig_MidiParserChecker_Violation_NONE) {
        self->firstViolation = violation;
    }
}

static void checkAndForwardMessage(void* context, const uint8_t* message,
    size_t size) {
    struct sig_MidiParserChecker* checker =
        (struct sig_MidiParserChecker*) context;
    recordViolation(checker,
        sig_MidiParserChecker_checkMessage(checker, message, size));
    checker->next->onMessage(checker->nextContext, message, size);
}

static void checkAndForwardSysexChunk(void* context, const uint8_t* sysexData,
    size_t size) {
    struct sig_MidiParserChecker* checker =
        (struct sig_MidiParserChecker*) context;
    recordViolation(checker,
        sig_MidiParserChecker_checkSysexChunk(checker, sysexData, size));
    checker->next->onSysexChunk(checker->nextContext, sysexData, size);
}

static void checkAndForwardSysexEnd(void* context, const uint8_t* sysexData,
    size_t size) {
    struct sig_MidiParserChecker* checker =
        (struct sig_MidiParserChecker*) context;
    recordViolation(checker,
        sig_MidiParserChecker_checkSysexEnd(checker, sysexData, size));
    checker->next->onSysexEnd(checker->nextContext, sysexData, size);
}

const struct sig_MidiParser_Callbacks sig_MidiParserChecker_callbacks = {
    checkAndForwardMessage,
    checkAndForwardSysexChunk,
    checkAndForwardSysexEnd
};

void sig_MidiParserChecker_init(struct sig_MidiParserChecker* self,
    const struct sig_MidiParser* parser,
    const struct sig_MidiParser_Callbacks* next, void* nextContext) {
    self->next = next;
    self->nextContext = nextContext;
    self->parser = parser;
    self->isInSysex = false;
    self->firstViolation = sig_MidiParserChecker_Violation_NONE;
}

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkMessage(
    const struct sig_MidiParserChecker* self,
    const uint8_t* message, size_t size) {
    if (size == 0 || message[0] < 0x80) {
        return sig_MidiParserChecker_Violation_MESSAGE_WITHOUT_STATUS;
    }

    if (!isMessageStatus(message[0])) {
        return sig_MidiParserChecker_Violation_MESSAGE_INVALID_STATUS;
    }

    if (size != 1 + (size_t) sig_MidiParser_messageDataSize(message[0])) {
        return sig_MidiParserChecker_Violation_MESSAGE_SIZE;
    }

    for (size_t i = 1; i < size; i++) {
        if (message[i] >= 0x80) {
            return sig_MidiParserChecker_Violation_MESSAGE_DATA_BYTE;
        }
    }

    if (self->isInSysex && !isRealtime(message[0])) {
        return sig_MidiParserChecker_Violation_MESSAGE_INSIDE_SYSEX;
    }

    if (!liesWithin(message, size, self->parser, sizeof(*self->parser))) {
        return sig_MidiParserChecker_Violation_DATA_OUTSIDE_PARSER;
    }

    return sig_MidiParserChecker_Violation_NONE;
}

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkSysexChunk(
    struct sig_MidiParserChecker* self,
    const uint8_t* sysexData, size_t size) {
    if (size != self->parser->sysexBufferSize) {
        return sig_MidiParserChecker_Violation_SYSEX_CHUNK_SIZE;
    }

    if (!self->isInSysex && sysexData[0] != sig_MIDI_STATUS_SYSEX_START) {
        return sig_MidiParserChecker_Violation_SYSEX_OUTSIDE_MESSAGE;
    }

    if (!containsOnlySysexBytes(self, sysexData, size, false)) {
        return sig_MidiParserChecker_Violation_SYSEX_DATA_BYTE;
    }

    if (!liesWithin(sysexData, size, self->parser->sysexBuffer,
        self->parser->sysexBufferSize)) {
        return sig_MidiParserChecker_Violation_DATA_OUTSIDE_PARSER;
    }

    self->isInSysex = true;

    return sig_MidiParserChecker_Violation_NONE;
}

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkSysexEnd(
    struct sig_MidiParserChecker* self,
    const uint8_t* sysexData, size_t size) {
    if (size > self->parser->sysexBufferSize) {
        return sig_MidiParserChecker_Violation_SYSEX_END_SIZE;
    }

    if (!self->isInSysex &&
        (size == 0 || sysexData[0] != sig_MIDI_STATUS_SYSEX_START)) {
        return sig_MidiParserChecker_Violation_SYSEX_OUTSIDE_MESSAGE;
    }

    if (!containsOnlySysexBytes(self, sysexData, size, true)) {
        return sig_MidiParserChecker_Violation_SYSEX_DATA_BYTE;
    }

    if (!liesWithin(sysexData, size, self->parser->sysexBuffer,
        self->parser->sysexBufferSize)) {
        return sig_MidiParserChecker_Violation_DATA_OUTSIDE_PARSER;
    }

    self->isInSysex = false;

    return sig_MidiParserChecker_Violation_NONE;
}

enum sig_MidiParserChecker_Violation sig_MidiParserChecker_checkFinished(
    const struct sig_MidiParserChecker* self) {
    if (self->isInSysex) {
        return sig_MidiParserChecker_Violation_SYSEX_NOT_ENDED;
    }

    return sig_MidiParserChecker_Violation_NONE;
}

static size_t channelMessageSize(uint8_t status) {
    switch (status & 0xF0) {
        case sig_MIDI_STATUS_PROGRAM_CHANGE:
        case sig_MIDI_STATUS_CHANNEL_AFTERTOUCH:
            return 2;
        default:
            return 3;
    }
}

static bool isChannelStatus(uint8_t status) {
    return status >= 0x80 && status < 0xF0;
}

static size_t messageSizeForStatus(uint8_t status) {
    switch (status) {
        case sig_MIDI_STATUS_MTC_QUARTER_FRAME:
        case sig_MIDI_STATUS_SONG_SELECT:
            return 2;
        case sig_MIDI_STATUS_SONG_POSITION:
            return 3;
        case sig_MIDI_STATUS_TUNE_REQUEST:
            return 1;
        case 0xF4:
        case 0xF5:
        case sig_MIDI_STATUS_SYSEX_END:
            return 0;
        default:
            return channelMessageSize(status);
    }
}

static void passMessage(struct sig_MidiReferenceModel* self) {
    size_t size = self->messageSize;
    self->messageSize = 0;
    self->callbacks->onMessage(self->context, self->message, size);
}

static void appendSysexByte(struct sig_MidiReferenceModel* self,
    uint8_t byte) {
    self->sysexBuffer[self->sysexSize] = byte;
    self->sysexSize++;
    if (self->sysexSize == self->sysexBufferSize) {
        size_t size = self->sysexSize;
        self->sysexSize = 0;
        self->callbacks->onSysexChunk(self->context, self->sysexBuffer, size);
    }
}

static void endSysex(struct sig_MidiReferenceModel* self) {
    size_t size = self->sysexSize;
    self->sysexSize = 0;
    self->isInSysex = false;
    self->callbacks->onSysexEnd(self->context, self->sysexBuffer, size);
}

static void startSysex(struct sig_MidiReferenceModel* self) {
    self->isInSysex = true;
    self->runningStatus = 0;
    self->messageSize = 0;
    appendSysexByte(self, sig_MIDI_STATUS_SYSEX_START);
}

static void feedSysexByte(struct sig_MidiReferenceModel* self, uint8_t byte) {
    if (byte == sig_MIDI_STATUS_SYSEX_END) {
        self->sysexBuffer[self->sysexSize] = byte;
        self->sysexSize++;
        endSysex(self);
        return;
    }

    appendSysexByte(self, byte);
}

void sig_MidiReferenceModel_init(struct sig_MidiReferenceModel* self,
    uint8_t* sysexBuffer, size_t sysexBufferSize,
    const struct sig_MidiParser_Callbacks* callbacks, void* context) {
    self->callbacks = callbacks;
    self->context = context;
    self->sysexBuffer = sysexBuffer;
    self->sysexBufferSize = sysexBufferSize;
    self->sysexSize = 0;
    self->isInSysex = false;
    self->messageSize = 0;
    self->expectedMessageSize = 0;
    self->runningStatus = 0;
}

static void passRealtimeByte(struct sig_MidiReferenceModel* self,
    uint8_t byte) {
    if (byte == sig_MIDI_STATUS_SYSTEM_RESET) {
        self->runningStatus = 0;
        self->messageSize = 0;
    }

    self->realtimeByte = byte;
    self->callbacks->onMessage(self->context, &self->realtimeByte, 1);
}

static void feedStatusByte(struct sig_MidiReferenceModel* self,
    uint8_t byte) {
    self->runningStatus = isChannelStatus(byte) ? byte : 0;
    self->message[0] = byte;
    self->messageSize = 1;
    self->expectedMessageSize = messageSizeForStatus(byte);
    if (self->expectedMessageSize == 0) {
        self->messageSize = 0;
    } else if (self->expectedMessageSize == 1) {
        passMessage(self);
    }
}

static void feedDataByte(struct sig_MidiReferenceModel* self, uint8_t byte) {
    if (self->messageSize == 0) {
        if (self->runningStatus == 0) {
            return;
        }

        self->message[0] = self->runningStatus;
        self->messageSize = 1;
        self->expectedMessageSize = channelMessageSize(self->runningStatus);
    }

    self->message[self->messageSize] = byte;
    self->messageSize++;
    if (self->messageSize == self->expectedMessageSize) {
        passMessage(self);
    }
}

void sig_MidiReferenceModel_feedByte(struct sig_MidiReferenceModel* self,
    uint8_t byte) {
    if (byte == 0xF9 || byte == 0xFD) {
        return;
    }

    if (isRealtime(byte)) {
        passRealtimeByte(self, byte);
        return;
    }

    if (self->isInSysex) {
        if (byte < 0x80 || byte == sig_MIDI_STATUS_SYSEX_END) {
            feedSysexByte(self, byte);
            return;
        }

        endSysex(self);
        sig_MidiReferenceModel_feedByte(self, byte);
        return;
    }

    if (byte == sig_MIDI_STATUS_SYSEX_START) {
        startSysex(self);
    } else if (byte >= 0x80) {
        feedStatusByte(self, byte);
    } else {
        feedDataByte(self, byte);
    }
}

void sig_MidiReferenceModel_reset(struct sig_MidiReferenceModel* self) {
    self->runningStatus = 0;
    self->messageSize = 0;
    if (self->isInSysex) {
        endSysex(self);
    }
}
