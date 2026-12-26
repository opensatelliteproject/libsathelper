/*
 * ReedSolomonTest.cpp
 *
 *  Created on: 05/01/2017
 *      Author: Lucas Teske
 */

#include "ReedSolomonTest.h"

#include <SatHelper/reedsolomon.h>
#include <cstring>
#include <iostream>

extern "C" {
#include <correct.h>
}

namespace SatHelper {
    bool ReedSolomonTest::RunTest() {
        correct_reed_solomon *enc = correct_reed_solomon_create(
            correct_rs_primitive_polynomial_ccsds, 112, 11, 32);
        if (!enc) {
            std::cerr << "  | Failed to create libcorrect RS encoder" << std::endl;
            return false;
        }

        ReedSolomon rs;
        uint8_t msg[223];
        uint8_t cw[255];
        uint8_t buf[255];

        for (int i = 0; i < 223; i++) {
            msg[i] = (uint8_t)((i * 37 + 19) & 0xFF);
        }
        correct_reed_solomon_encode(enc, msg, 223, cw);

        // 1. Clean decode_rs8
        std::memcpy(buf, cw, 255);
        uint32_t err = rs.decode_rs8(buf);
        if (err != 0 || std::memcmp(buf, msg, 223) != 0) {
            std::cerr << "  | Clean RS(255,223) decode failed: err=" << err << std::endl;
            correct_reed_solomon_destroy(enc);
            return false;
        }

        // 2. 1..16 byte errors in data region
        for (int nerr = 1; nerr <= 16; nerr++) {
            std::memcpy(buf, cw, 255);
            for (int e = 0; e < nerr; e++) {
                buf[e * 13 + 2] ^= (uint8_t)(0x55 + e);
            }
            err = rs.decode_rs8(buf);
            if (err != (uint32_t)nerr || std::memcmp(buf, msg, 223) != 0) {
                std::cerr << "  | RS(255,223) " << nerr << "-error decode failed: err=" << err << std::endl;
                correct_reed_solomon_destroy(enc);
                return false;
            }
        }

        // 3. 17 byte errors (uncorrectable) must return (uint32_t)-1
        std::memcpy(buf, cw, 255);
        for (int e = 0; e < 17; e++) {
            buf[e * 13 + 2] ^= (uint8_t)(0xA3 + e);
        }
        err = rs.decode_rs8(buf);
        if (err != (uint32_t)-1) {
            std::cerr << "  | Expected uncorrectable (-1) for 17 errors, got " << err << std::endl;
            correct_reed_solomon_destroy(enc);
            return false;
        }

        // 4. CCSDS dual-basis decode_ccsds (all-zero codeword is valid in both bases)
        uint8_t zero[255];
        std::memset(zero, 0, sizeof(zero));
        std::memcpy(buf, zero, 255);
        for (int e = 0; e < 16; e++) {
            buf[e * 13 + 1] ^= (uint8_t)(0x21 + e);
        }
        err = rs.decode_ccsds(buf);
        if (err != 16 || std::memcmp(buf, zero, 223) != 0) {
            std::cerr << "  | CCSDS dual-basis 16-error decode failed: err=" << err << std::endl;
            correct_reed_solomon_destroy(enc);
            return false;
        }

        // 5. Interleave / deinterleave round-trip (I = 4)
        uint8_t interleaved[255 * 4];
        uint8_t recovered[255];
        std::memset(interleaved, 0, sizeof(interleaved));
        rs.SetCopyParityToOutput(true);
        rs.interleave(cw, interleaved, 2, 4);
        rs.deinterleave(interleaved, recovered, 2, 4);
        if (std::memcmp(recovered, cw, 255) != 0) {
            std::cerr << "  | RS interleave/deinterleave round-trip failed" << std::endl;
            correct_reed_solomon_destroy(enc);
            return false;
        }

        correct_reed_solomon_destroy(enc);
        return true;
    }
} /* namespace SatHelper */

RUNTEST(ReedSolomonTest)
