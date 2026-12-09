// Pilotage - trames du protocole CU (brouillon v0)
//
// Format d'une trame :
//   [0xC5] [longueur] [type] [donnees ... ] [crc bas] [crc haut]
//   - 0xC5      : octet de synchronisation
//   - longueur  : nombre d'octets de donnees (0 a CU_DONNEES_MAX)
//   - type      : type de message (voir TypeMessage)
//   - crc       : CRC16-CCITT calcule sur [longueur] [type] [donnees]
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace pilotage {

const uint8_t CU_SYNC = 0xC5;
const uint8_t CU_DONNEES_MAX = 16;
const uint8_t CU_TRAME_MAX = CU_DONNEES_MAX + 5;

enum TypeMessage : uint8_t {
  MSG_COMMANDE = 0x01,       // 4 axes (int8, -100..100) + boutons (uint16, petit-boutiste)
  MSG_ARRET_URGENCE = 0x02,  // aucune donnee
  MSG_REARMER = 0x03,        // aucune donnee
};

const uint8_t CU_LONGUEUR_COMMANDE = 6;

// Construit une trame dans `sortie`. Renvoie sa taille, ou 0 si elle ne tient pas.
size_t encoder_trame(uint8_t type, const uint8_t* donnees, uint8_t longueur,
                     uint8_t* sortie, size_t taille_sortie);

// Decodeur octet par octet : on lui pousse chaque octet recu,
// il signale quand une trame complete et valide est disponible.
class Decodeur {
 public:
  Decodeur();

  // Renvoie true quand l'octet complete une trame valide.
  bool pousser(uint8_t octet);

  uint8_t type() const { return _type; }
  uint8_t longueur() const { return _longueur; }
  const uint8_t* donnees() const { return _donnees; }

  // Nombre de trames rejetees (CRC faux ou longueur invalide).
  uint16_t erreurs() const { return _erreurs; }

  void reinitialiser();

 private:
  enum Etat : uint8_t { ATTENTE_SYNC, LONGUEUR, TYPE, DONNEES, CRC_BAS, CRC_HAUT };

  Etat _etat;
  uint8_t _longueur;
  uint8_t _type;
  uint8_t _index;
  uint8_t _crc_bas;
  uint16_t _crc;
  uint16_t _erreurs;
  uint8_t _donnees[CU_DONNEES_MAX];
};

}  // namespace pilotage
