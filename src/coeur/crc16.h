// Pilotage - CRC16-CCITT (polynome 0x1021, valeur initiale 0xFFFF)
// Aucune dependance materielle : compile sur Arduino, ESP32 et PC.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pilotage {

// Ajoute un octet a un CRC en cours de calcul.
uint16_t crc16_maj(uint16_t crc, uint8_t octet);

// Calcule le CRC d'un bloc complet.
uint16_t crc16(const uint8_t* donnees, size_t longueur);

}  // namespace pilotage
