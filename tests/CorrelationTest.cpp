/*
 * CorrelationTest.cpp
 *
 *  Created on: 05/01/2017
 *      Author: lucas
 */

#include "CorrelationTest.h"

#include <iostream>
#include <cstring>
#include <random>
#include <SatHelper/correlator.h>

#define TEST_SIZE 1024

namespace SatHelper {

    static const uint32_t word0 = 0xDEADBEEF;
    static const uint32_t word1 = 0xAAC00FFE;
    static const uint64_t word2 = 0xAABBCCDDEEFF0055;
    static const uint32_t correlationPositionWord0 = 100;
    static const uint32_t correlationPositionWord1 = 500;
    static const uint32_t correlationPositionWord2 = 800;

    static const uint32_t correlationPosition[3] = {
        correlationPositionWord0,
        correlationPositionWord1,
        correlationPositionWord2
    };

    // Generator function in python:
    /*
    word0 = 0xDEADBEEF
    word1 = 0xAAC00FFE
    word2 = 0xAABBCCDDEEFF0055

    word0b = format(word0, '#0{}b'.format(10))[2:]
    word1b = format(word1, '#0{}b'.format(10))[2:]
    word2b = format(word2, '#0{}b'.format(10))[2:]


    data = []
    for i in range(l):
      data.append(0)

    for i in range(l):
      data[i] += 128
      data[i] &= 0xFF

    for i in range(100,100 + len(word0b)):
      data[i] = 255 if word0b[i-100] == "0" else 0

    for i in range(500, 500 + len(word1b)):
      data[i] = 255 if word1b[i-500] == "0" else 0

    for i in range(800, 800 + len(word2b)):
      data[i] = 255 if word2b[i-800] == "0" else 0

    */
    static const uint8_t testData[TEST_SIZE] = {
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128,   0,   0, 255,   0,   0,   0,   0, 255,   0, 255,   0, 255,
          0,   0, 255,   0,   0, 255,   0,   0,   0,   0,   0, 255,   0,   0,   0, 255,
          0,   0,   0,   0, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128,   0, 255,   0, 255,   0, 255,   0, 255,   0,   0, 255, 255,
        255, 255, 255, 255, 255, 255, 255, 255,   0,   0,   0,   0,   0,   0,   0,   0,
          0,   0,   0, 255, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
          0, 255,   0, 255,   0, 255,   0, 255,   0, 255,   0,   0,   0, 255,   0,   0,
          0,   0, 255, 255,   0,   0, 255, 255,   0,   0, 255,   0,   0,   0, 255,   0,
          0,   0,   0, 255,   0,   0,   0, 255,   0,   0,   0,   0,   0,   0,   0,   0,
        255, 255, 255, 255, 255, 255, 255, 255, 255,   0, 255,   0, 255,   0, 255,   0,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128,
        128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128
    };

    bool CorrelationTest::RunTest() {

        std::random_device rd;
        std::mt19937 e2(rd());
        std::normal_distribution<> dist(-50, 50);
        uint8_t data[TEST_SIZE];
        SatHelper::Correlator correlator[3];

        std::memcpy(data, testData, TEST_SIZE);

        correlator[0].addWord(word0);
        correlator[1].addWord(word1);
        correlator[2].addWord(word2);

        std::cout << "  | Testing with plain data." << std::endl;
        for (int i=0; i<3; i++) {
            correlator[i].correlate(data, TEST_SIZE);
            if (correlator[i].getHighestCorrelationPosition() != correlationPosition[i]) {
                std::cerr << "    - Word" << i << " correlation in wrong position. Expected " << correlationPosition[i] << " got " << correlator[i].getHighestCorrelationPosition() << std::endl;
                return false;
            }
            std::cout << "    | Correlation position for word" << i << ": " << correlator[i].getHighestCorrelationPosition() << " with " << correlator[i].getHighestCorrelation() << std::endl;
        }

        std::cout << "  | Testing with gaussian noise." << std::endl;
        for (int i=0; i<TEST_SIZE; i++) {
            int32_t v = data[i];
            v += std::round(dist(e2));
            v = v > 0xFF ? 0xFF : v;
            v = v < 0 ? 0 : v;
            data[i] = v & 0xFF;
        }

        for (int i=0; i<3; i++) {
            correlator[i].correlate(data, TEST_SIZE);
            if (correlator[i].getHighestCorrelationPosition() != correlationPosition[i]) {
                std::cerr << "    - Word" << i << " correlation in wrong position. Expected " << correlationPosition[i] << " got " << correlator[i].getHighestCorrelationPosition() << std::endl;
                return false;
            }
            std::cout << "    | Correlation position for word" << i << ": " << correlator[i].getHighestCorrelationPosition() << " with " << correlator[i].getHighestCorrelation() << std::endl;
        }

        // Reference parity across 1, 2, 4, and 9 sync words (both 32-bit and 64-bit),
        // including boundary soft-symbol values 126, 127, and 128.
        uint8_t parityData[512];
        uint32_t lcg = 0x13579BDFu;
        for (int i = 0; i < 512; i++) {
            lcg = lcg * 1664525u + 1013904223u;
            uint8_t v = (uint8_t)(lcg >> 24);
            if (i % 17 == 0) v = 126;
            else if (i % 17 == 1) v = 127;
            else if (i % 17 == 2) v = 128;
            parityData[i] = v;
        }

        const int wordCounts[4] = { 1, 2, 4, 9 };
        for (int ci = 0; ci < 4; ci++) {
            int nw = wordCounts[ci];

            // 32-bit words
            {
                SatHelper::Correlator c;
                std::vector<uint32_t> ws;
                for (int w = 0; w < nw; w++) {
                    uint32_t val = 0x1ACFFC1Du ^ (uint32_t)(w * 0x9E3779B9u);
                    ws.push_back(val);
                    c.addWord(val);
                }
                c.correlate(parityData, 512);

                uint32_t bestWord = 0, bestCorr = 0, bestPos = 0;
                for (int w = 0; w < nw; w++) {
                    uint32_t wBest = 0, wPos = 0;
                    for (int i = 0; i < 512 - 32; i++) {
                        uint32_t sum = 0;
                        for (int k = 0; k < 32; k++) {
                            uint8_t wb = ((ws[w] >> (31 - k)) & 1u) ? 0xFF : 0x00;
                            sum += (uint32_t)Correlator::hardCorrelate(parityData[i + k], wb);
                        }
                        if (sum > wBest) { wBest = sum; wPos = (uint32_t)i; }
                    }
                    if (wBest > bestCorr) { bestCorr = wBest; bestPos = wPos; bestWord = (uint32_t)w; }
                }
                if (c.getCorrelationWordNumber() != bestWord ||
                    c.getHighestCorrelation() != bestCorr ||
                    c.getHighestCorrelationPosition() != bestPos) {
                    std::cerr << "    - 32-bit parity mismatch for nw=" << nw << std::endl;
                    return false;
                }
            }

            // 64-bit words
            {
                SatHelper::Correlator c;
                std::vector<uint64_t> ws;
                for (int w = 0; w < nw; w++) {
                    uint64_t val = 0x1ACFFC1DAABBCCDDULL ^ ((uint64_t)w * 0x9E3779B97F4A7C15ULL);
                    ws.push_back(val);
                    c.addWord(val);
                }
                c.correlate(parityData, 512);

                uint32_t bestWord = 0, bestCorr = 0, bestPos = 0;
                for (int w = 0; w < nw; w++) {
                    uint32_t wBest = 0, wPos = 0;
                    for (int i = 0; i < 512 - 64; i++) {
                        uint32_t sum = 0;
                        for (int k = 0; k < 64; k++) {
                            uint8_t wb = ((ws[w] >> (63 - k)) & 1ULL) ? 0xFF : 0x00;
                            sum += (uint32_t)Correlator::hardCorrelate(parityData[i + k], wb);
                        }
                        if (sum > wBest) { wBest = sum; wPos = (uint32_t)i; }
                    }
                    if (wBest > bestCorr) { bestCorr = wBest; bestPos = wPos; bestWord = (uint32_t)w; }
                }
                if (c.getCorrelationWordNumber() != bestWord ||
                    c.getHighestCorrelation() != bestCorr ||
                    c.getHighestCorrelationPosition() != bestPos) {
                    std::cerr << "    - 64-bit parity mismatch for nw=" << nw << std::endl;
                    return false;
                }
            }
        }

        return true;
    }
} /* namespace SatHelper */

RUNTEST(CorrelationTest)
