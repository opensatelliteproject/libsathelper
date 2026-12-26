/*
 * packetfixer.cpp
 *
 *  Created on: 05/11/2016
 *      Author: Lucas Teske
 */

#include <SatHelper/packetfixer.h>

using namespace SatHelper;

void PacketFixer::fixPacket(uint8_t *data, uint32_t length, SatHelper::PhaseShift phaseShift, bool iqInversion) {
  if (!iqInversion) {
    switch (phaseShift) {
      case SatHelper::PhaseShift::DEG_0:
        return;
      case SatHelper::PhaseShift::DEG_90:
        for (uint32_t i = 0; i < length; i += 2) {
          Rotate(&data[i]);
        }
        return;
      case SatHelper::PhaseShift::DEG_180:
        for (uint32_t i = 0; i < length; i += 2) {
          data[i] ^= 0xFF;
          data[i + 1] ^= 0xFF;
        }
        return;
      case SatHelper::PhaseShift::DEG_270:
        for (uint32_t i = 0; i < length; i += 2) {
          Rotate(&data[i]);
          data[i] ^= 0xFF;
          data[i + 1] ^= 0xFF;
        }
        return;
    }
  } else {
    switch (phaseShift) {
      case SatHelper::PhaseShift::DEG_0:
        for (uint32_t i = 0; i < length; i += 2) {
          uint8_t x = data[i + 1];
          data[i + 1] = data[i];
          data[i] = x;
        }
        return;
      case SatHelper::PhaseShift::DEG_90:
        for (uint32_t i = 0; i < length; i += 2) {
          uint8_t x = data[i + 1];
          data[i + 1] = data[i];
          data[i] = x;
          Rotate(&data[i]);
        }
        return;
      case SatHelper::PhaseShift::DEG_180:
        for (uint32_t i = 0; i < length; i += 2) {
          uint8_t x = data[i + 1];
          data[i + 1] = data[i] ^ 0xFF;
          data[i] = x ^ 0xFF;
        }
        return;
      case SatHelper::PhaseShift::DEG_270:
        for (uint32_t i = 0; i < length; i += 2) {
          uint8_t x = data[i + 1];
          data[i + 1] = data[i];
          data[i] = x;
          Rotate(&data[i]);
          data[i] ^= 0xFF;
          data[i + 1] ^= 0xFF;
        }
        return;
    }
  }
}
