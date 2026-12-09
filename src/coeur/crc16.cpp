#include "crc16.h"

namespace pilotage {

uint16_t crc16_maj(uint16_t crc, uint8_t octet) {
  crc ^= (uint16_t)octet << 8;
  for (uint8_t i = 0; i < 8; i++) {
    if (crc & 0x8000) {
      crc = (uint16_t)((crc << 1) ^ 0x1021);
    } else {
      crc = (uint16_t)(crc << 1);
    }
  }
  return crc;
}

uint16_t crc16(const uint8_t* donnees, size_t longueur) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < longueur; i++) crc = crc16_maj(crc, donnees[i]);
  return crc;
}

}  // namespace pilotage
