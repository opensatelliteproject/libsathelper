/*
 * viterbi27.cpp
 *
 *  Created on: 04/11/2016
 *      Author: lucas
 */

#include "SatHelper/SIMD/MemoryOp.h"

extern "C" {
#include <correct.h>
    #ifdef MEMORY_OP_X86
        #include <correct-sse.h>
    #endif
}

#include <SatHelper/viterbi27.h>
#include <memory.h>
#include <cstring>
#include <SatHelper/correlator.h>
#include <SatHelper/exceptions/ViterbiCreationException.h>

using namespace SatHelper;

Viterbi27::Viterbi27(int frameBits, int polyA, int polyB) {
    this->frameBits = frameBits;
    this->polynomials[0] = polyA;
    this->polynomials[1] = polyB;
    this->BER = 0;
    this->calculateErrors = true;

    if (SatHelper::Extensions::hasSSE4) {
        #ifdef MEMORY_OP_X86
        viterbi = correct_convolutional_sse_create(2, 7, new uint16_t[2] { (uint16_t)polyA, (uint16_t)polyB });
        this->_encode = &Viterbi27::encode_sse4;
        this->_decode = &Viterbi27::decode_sse4;
        #endif
    } else {
        viterbi = correct_convolutional_create(2, 7, new uint16_t[2] { (uint16_t)polyA, (uint16_t)polyB });
        this->_encode = &Viterbi27::encode_generic;
        this->_decode = &Viterbi27::decode_generic;
    }

    if (viterbi == NULL) {
        throw ViterbiCreationException();
    }
    this->checkDataPointer = new uint8_t[this->frameBits * 2];
}

Viterbi27::~Viterbi27() {
    delete[] this->checkDataPointer;
}

static inline void unpackSoftBits(const uint8_t *data, int bl, int encodedSize, uint8_t *output) {
    int fullBytes = encodedSize / 8;
    if (fullBytes > bl) {
        fullBytes = bl;
    }
    for (int i = 0; i < fullBytes; i++) {
        uint8_t d = data[i];
        uint8_t *dst = output + i * 8;
        dst[0] = (d & 0x80) ? 0x00 : 0xFF;
        dst[1] = (d & 0x40) ? 0x00 : 0xFF;
        dst[2] = (d & 0x20) ? 0x00 : 0xFF;
        dst[3] = (d & 0x10) ? 0x00 : 0xFF;
        dst[4] = (d & 0x08) ? 0x00 : 0xFF;
        dst[5] = (d & 0x04) ? 0x00 : 0xFF;
        dst[6] = (d & 0x02) ? 0x00 : 0xFF;
        dst[7] = (d & 0x01) ? 0x00 : 0xFF;
    }
    int tailBits = encodedSize - fullBytes * 8;
    if (tailBits > 0 && fullBytes < bl) {
        uint8_t d = data[fullBytes];
        uint8_t *dst = output + fullBytes * 8;
        for (int b = 0; b < tailBits; b++) {
            dst[b] = (d & (0x80 >> b)) ? 0x00 : 0xFF;
        }
    }
}

void Viterbi27::encode_sse4(uint8_t *input, uint8_t *output) {
    #ifdef MEMORY_OP_X86
    const int l = correct_convolutional_sse_encode_len((correct_convolutional_sse *)viterbi, this->DecodedSize());
    const int bl = l % 8 == 0 ? l / 8 : (l / 8) + 1;
    uint8_t stackBuf[8192];
    uint8_t *data = (bl <= (int)sizeof(stackBuf)) ? stackBuf : new uint8_t[bl];
    correct_convolutional_sse_encode((correct_convolutional_sse *)viterbi, input, this->DecodedSize(), data);

    // Convert to soft bits
    unpackSoftBits(data, bl, this->EncodedSize(), output);
    if (data != stackBuf) {
        delete[] data;
    }
    #endif
}

void Viterbi27::decode_sse4(uint8_t *input, uint8_t *output) {
    #ifdef MEMORY_OP_X86
    correct_convolutional_sse_decode_soft((correct_convolutional_sse *)viterbi, input, this->frameBits*2, output);
    if (calculateErrors) {
        this->encode_sse4(output, this->checkDataPointer);
        this->BER = Viterbi27::calculateError(input, this->checkDataPointer, this->frameBits*2);
    }
    #endif
}

void Viterbi27::encode_generic(uint8_t *input, uint8_t *output) {
    const int l = correct_convolutional_encode_len((correct_convolutional *)viterbi, this->DecodedSize());
    const int bl = l % 8 == 0 ? l / 8 : (l / 8) + 1;
    uint8_t stackBuf[8192];
    uint8_t *data = (bl <= (int)sizeof(stackBuf)) ? stackBuf : new uint8_t[bl];
    correct_convolutional_encode((correct_convolutional *)viterbi, input, this->DecodedSize(), data);

    // Convert to soft bits
    unpackSoftBits(data, bl, this->EncodedSize(), output);
    if (data != stackBuf) {
        delete[] data;
    }
}

void Viterbi27::decode_generic(uint8_t *input, uint8_t *output) {
    correct_convolutional_decode_soft((correct_convolutional *)viterbi, input, this->frameBits*2, output);
    if (calculateErrors) {
        this->encode_generic(output, this->checkDataPointer);
        this->BER = Viterbi27::calculateError(input, this->checkDataPointer, this->frameBits*2);
    }
}

uint32_t Viterbi27::calculateError(uint8_t *original, uint8_t *corrected, int length) {
    uint32_t errors = 0;
    for (int i = 0; i < length; i++) {
        errors += (uint32_t) Correlator::hardCorrelate(original[i], ~corrected[i]);
    }

    return errors;
}
