/*
 * correlator.cpp
 *
 *  Created on: 04/11/2016
 *      Author: Lucas Teske
 */

#include <SatHelper/correlator.h>
#include <SatHelper/exceptions/WordSizeException.h>
#include <memory.h>
#include <iostream>

#define USE_UNROLLING

using namespace SatHelper;

Correlator::Correlator() {
    wordNumber = 0;
    currentWordSize = 0;
    wordsPtr = NULL;
    updatePointers();
}

Correlator::~Correlator() {
    if (wordsPtr != NULL) {
        delete[] wordsPtr;
    }
}

void Correlator::addWord(uint32_t word) {
    if (currentWordSize != 0 && currentWordSize != 32) {
        throw WordSizeException(32, currentWordSize);
    }
    VecU8 wordVec;

    for (int i = 0; i < 32; i++) {
        wordVec.push_back((word >> (32 - i - 1)) & 1 ? 0xFF : 0x00);
    }

    words.push_back(wordVec);
    correlation.push_back(0);
    position.push_back(0);
    tmpCorrelation.push_back(0);
    updatePointers();
}

void Correlator::addWord(uint64_t word) {
    if (currentWordSize != 0 && currentWordSize != 64) {
        throw WordSizeException(64, currentWordSize);
    }
    VecU8 wordVec;

    for (int i = 0; i < 64; i++) {
        wordVec.push_back((word >> (64 - i - 1) & 1) ? 0xFF : 0x00);
    }

    words.push_back(wordVec);
    correlation.push_back(0);
    position.push_back(0);
    tmpCorrelation.push_back(0);
    updatePointers();
}

void Correlator::resetCorrelation() {
    int numWords = words.size();
    if (words.size() > 0) {
        memset(correlationPtr, 0x00, numWords * sizeof(uint32_t));
        memset(positionPtr, 0x00, numWords * sizeof(uint32_t));
        memset(tmpCorrelationPtr, 0x00, numWords * sizeof(uint32_t));
    }
}

void Correlator::updatePointers() {
    // Cache Start of the array, so the loop doesn't call vector[]
    if (wordsPtr != NULL) {
        delete[] wordsPtr;
    }

    if (words.size() > 0) {
        wordsPtr = new uint8_t*[words.size()];
        for (unsigned int i = 0; i < words.size(); i++) {
            wordsPtr[i] = &words[i][0];
        }

        if (tmpCorrelation.size() > 0) {
            tmpCorrelationPtr = &tmpCorrelation[0];
        }

        if (correlation.size() > 0) {
            correlationPtr = &correlation[0];
        }
        if (position.size() > 0) {
            positionPtr = &position[0];
        }
    }
}

static inline uint32_t popcount32(uint32_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return (uint32_t)__builtin_popcount(x);
#else
    x = x - ((x >> 1) & 0x55555555u);
    x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
    return (((x + (x >> 4)) & 0x0F0F0F0Fu) * 0x01010101u) >> 24;
#endif
}

static inline uint32_t popcount64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return (uint32_t)__builtin_popcountll(x);
#else
    return popcount32((uint32_t)x) + popcount32((uint32_t)(x >> 32));
#endif
}

void Correlator::correlate(uint8_t *data, uint32_t length) {
    if (words.empty()) {
        return;
    }

    int wordSize = words[0].size();
    int numWords = words.size();
    int maxSearch = (int)length - wordSize;
    resetCorrelation();

    if (maxSearch > 0 && (wordSize == 32 || wordSize == 64)) {
        // Pack each 0x00/0xFF sync word into a bitmask so each position is
        // evaluated with a sliding shift register + XOR + popcount.
        // hardCorrelate(d, 0x00) == (d >= 127) and hardCorrelate(d, 0xFF) == (d < 127),
        // so representing d as bit (d < 127) matches word bit (w == 0xFF).
        std::vector<uint64_t> packed(numWords, 0);
        for (int n = 0; n < numWords; n++) {
            uint64_t w = 0;
            for (int k = 0; k < wordSize; k++) {
                w = (w << 1) | (uint64_t)(wordsPtr[n][k] == 0xFF);
            }
            packed[n] = w;
        }

        if (wordSize == 32) {
            uint32_t window = 0;
            for (int k = 0; k < 31; k++) {
                window = (window << 1) | (uint32_t)(data[k] < 127);
            }

            if (numWords == 1) {
                uint32_t w0 = (uint32_t)packed[0];
                uint32_t best0 = 0, pos0 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint32_t)(data[i + 31] < 127);
                    uint32_t c0 = 32u - popcount32(window ^ w0);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                }
                correlationPtr[0] = best0;
                positionPtr[0] = pos0;
            } else if (numWords == 2) {
                uint32_t w0 = (uint32_t)packed[0];
                uint32_t w1 = (uint32_t)packed[1];
                uint32_t best0 = 0, pos0 = 0;
                uint32_t best1 = 0, pos1 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint32_t)(data[i + 31] < 127);
                    uint32_t c0 = 32u - popcount32(window ^ w0);
                    uint32_t c1 = 32u - popcount32(window ^ w1);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                    if (c1 > best1) { best1 = c1; pos1 = (uint32_t)i; }
                }
                correlationPtr[0] = best0; positionPtr[0] = pos0;
                correlationPtr[1] = best1; positionPtr[1] = pos1;
            } else if (numWords == 4) {
                uint32_t w0 = (uint32_t)packed[0];
                uint32_t w1 = (uint32_t)packed[1];
                uint32_t w2 = (uint32_t)packed[2];
                uint32_t w3 = (uint32_t)packed[3];
                uint32_t best0 = 0, pos0 = 0;
                uint32_t best1 = 0, pos1 = 0;
                uint32_t best2 = 0, pos2 = 0;
                uint32_t best3 = 0, pos3 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint32_t)(data[i + 31] < 127);
                    uint32_t c0 = 32u - popcount32(window ^ w0);
                    uint32_t c1 = 32u - popcount32(window ^ w1);
                    uint32_t c2 = 32u - popcount32(window ^ w2);
                    uint32_t c3 = 32u - popcount32(window ^ w3);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                    if (c1 > best1) { best1 = c1; pos1 = (uint32_t)i; }
                    if (c2 > best2) { best2 = c2; pos2 = (uint32_t)i; }
                    if (c3 > best3) { best3 = c3; pos3 = (uint32_t)i; }
                }
                correlationPtr[0] = best0; positionPtr[0] = pos0;
                correlationPtr[1] = best1; positionPtr[1] = pos1;
                correlationPtr[2] = best2; positionPtr[2] = pos2;
                correlationPtr[3] = best3; positionPtr[3] = pos3;
            } else {
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint32_t)(data[i + 31] < 127);
                    for (int n = 0; n < numWords; n++) {
                        uint32_t c = 32u - popcount32(window ^ (uint32_t)packed[n]);
                        if (c > correlationPtr[n]) {
                            correlationPtr[n] = c;
                            positionPtr[n] = (uint32_t)i;
                        }
                    }
                }
            }
        } else {
            uint64_t window = 0;
            for (int k = 0; k < 63; k++) {
                window = (window << 1) | (uint64_t)(data[k] < 127);
            }

            if (numWords == 1) {
                uint64_t w0 = packed[0];
                uint32_t best0 = 0, pos0 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint64_t)(data[i + 63] < 127);
                    uint32_t c0 = 64u - popcount64(window ^ w0);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                }
                correlationPtr[0] = best0;
                positionPtr[0] = pos0;
            } else if (numWords == 2) {
                uint64_t w0 = packed[0];
                uint64_t w1 = packed[1];
                uint32_t best0 = 0, pos0 = 0;
                uint32_t best1 = 0, pos1 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint64_t)(data[i + 63] < 127);
                    uint32_t c0 = 64u - popcount64(window ^ w0);
                    uint32_t c1 = 64u - popcount64(window ^ w1);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                    if (c1 > best1) { best1 = c1; pos1 = (uint32_t)i; }
                }
                correlationPtr[0] = best0; positionPtr[0] = pos0;
                correlationPtr[1] = best1; positionPtr[1] = pos1;
            } else if (numWords == 4) {
                uint64_t w0 = packed[0];
                uint64_t w1 = packed[1];
                uint64_t w2 = packed[2];
                uint64_t w3 = packed[3];
                uint32_t best0 = 0, pos0 = 0;
                uint32_t best1 = 0, pos1 = 0;
                uint32_t best2 = 0, pos2 = 0;
                uint32_t best3 = 0, pos3 = 0;
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint64_t)(data[i + 63] < 127);
                    uint32_t c0 = 64u - popcount64(window ^ w0);
                    uint32_t c1 = 64u - popcount64(window ^ w1);
                    uint32_t c2 = 64u - popcount64(window ^ w2);
                    uint32_t c3 = 64u - popcount64(window ^ w3);
                    if (c0 > best0) { best0 = c0; pos0 = (uint32_t)i; }
                    if (c1 > best1) { best1 = c1; pos1 = (uint32_t)i; }
                    if (c2 > best2) { best2 = c2; pos2 = (uint32_t)i; }
                    if (c3 > best3) { best3 = c3; pos3 = (uint32_t)i; }
                }
                correlationPtr[0] = best0; positionPtr[0] = pos0;
                correlationPtr[1] = best1; positionPtr[1] = pos1;
                correlationPtr[2] = best2; positionPtr[2] = pos2;
                correlationPtr[3] = best3; positionPtr[3] = pos3;
            } else {
                for (int i = 0; i < maxSearch; i++) {
                    window = (window << 1) | (uint64_t)(data[i + 63] < 127);
                    for (int n = 0; n < numWords; n++) {
                        uint32_t c = 64u - popcount64(window ^ packed[n]);
                        if (c > correlationPtr[n]) {
                            correlationPtr[n] = c;
                            positionPtr[n] = (uint32_t)i;
                        }
                    }
                }
            }
        }
    } else if (maxSearch > 0) {
        for (int i = 0; i < maxSearch; i++) {
            for (int n = 0; n < numWords; n++) {
                uint32_t tmp = 0;
                for (int k = 0; k < wordSize; k++) {
                    tmp += (uint32_t) Correlator::hardCorrelate(data[i + k], wordsPtr[n][k]);
                }
                if (tmp > correlationPtr[n]) {
                    correlationPtr[n] = tmp;
                    positionPtr[n] = (uint32_t)i;
                }
            }
        }
    }

    uint32_t corr = 0;
    for (int n = 0; n < numWords; n++) {
        if (correlationPtr[n] > corr) {
            wordNumber = n;
            corr = correlationPtr[n];
        }
    }
}
