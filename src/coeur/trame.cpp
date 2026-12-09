#include "trame.h"

#include "crc16.h"

namespace pilotage {

size_t encoder_trame(uint8_t type, const uint8_t* donnees, uint8_t longueur,
                     uint8_t* sortie, size_t taille_sortie) {
  if (longueur > CU_DONNEES_MAX) return 0;
  size_t total = (size_t)longueur + 5;
  if (taille_sortie < total) return 0;

  sortie[0] = CU_SYNC;
  sortie[1] = longueur;
  sortie[2] = type;
  for (uint8_t i = 0; i < longueur; i++) sortie[3 + i] = donnees[i];

  uint16_t crc = crc16(sortie + 1, (size_t)longueur + 2);
  sortie[3 + longueur] = (uint8_t)(crc & 0xFF);
  sortie[4 + longueur] = (uint8_t)(crc >> 8);
  return total;
}

Decodeur::Decodeur() : _erreurs(0) { reinitialiser(); }

void Decodeur::reinitialiser() {
  _etat = ATTENTE_SYNC;
  _longueur = 0;
  _type = 0;
  _index = 0;
  _crc_bas = 0;
  _crc = 0xFFFF;
}

bool Decodeur::pousser(uint8_t octet) {
  switch (_etat) {
    case ATTENTE_SYNC:
      if (octet == CU_SYNC) {
        _crc = 0xFFFF;
        _etat = LONGUEUR;
      }
      return false;

    case LONGUEUR:
      if (octet > CU_DONNEES_MAX) {
        _erreurs++;
        reinitialiser();
        // L'octet peut etre le debut d'une nouvelle trame.
        if (octet == CU_SYNC) _etat = LONGUEUR;
        return false;
      }
      _longueur = octet;
      _crc = crc16_maj(_crc, octet);
      _etat = TYPE;
      return false;

    case TYPE:
      _type = octet;
      _crc = crc16_maj(_crc, octet);
      _index = 0;
      _etat = (_longueur == 0) ? CRC_BAS : DONNEES;
      return false;

    case DONNEES:
      _donnees[_index++] = octet;
      _crc = crc16_maj(_crc, octet);
      if (_index >= _longueur) _etat = CRC_BAS;
      return false;

    case CRC_BAS:
      _crc_bas = octet;
      _etat = CRC_HAUT;
      return false;

    case CRC_HAUT: {
      uint16_t recu = (uint16_t)_crc_bas | ((uint16_t)octet << 8);
      bool valide = (recu == _crc);
      uint8_t type = _type;
      uint8_t longueur = _longueur;
      reinitialiser();
      _type = type;
      _longueur = longueur;
      if (!valide) _erreurs++;
      return valide;
    }
  }
  return false;
}

}  // namespace pilotage
