// Pilotage - le coeur : decodage, etat des entrees, failsafe, arret d'urgence.
// Le temps est fourni de l'exterieur (millis() sur Arduino, horloge du PC
// dans le robot virtuel et les tests), ce qui le rend testable sans carte.
#pragma once
#include <stdint.h>

#include "trame.h"

namespace pilotage {

const uint8_t NB_AXES = 4;

enum Axe : uint8_t { AXE_X = 0, AXE_Y = 1, AXE_X2 = 2, AXE_Y2 = 3 };

enum Bouton : uint8_t {
  BOUTON_A = 0,
  BOUTON_B = 1,
  BOUTON_X = 2,
  BOUTON_Y = 3,
  BOUTON_LB = 4,
  BOUTON_RB = 5,
  BOUTON_SELECT = 6,
  BOUTON_START = 7,
};

class Coeur {
 public:
  Coeur();

  // Delai sans trame valide avant de couper (ms). 500 par defaut.
  void regler_failsafe(uint16_t ms) { _delai_failsafe = ms; }

  // A appeler pour chaque octet recu, avec l'heure courante en ms.
  void recevoir(uint8_t octet, uint32_t maintenant);

  // A appeler regulierement : met a jour l'etat de la liaison.
  void tick(uint32_t maintenant);

  bool connecte() const { return _connecte; }
  bool urgence() const { return _urgence; }

  // -100..100. Renvoie 0 si la liaison est perdue ou en arret d'urgence.
  int axe(uint8_t numero) const;

  // true tant que le bouton est enfonce.
  bool maintenu(uint8_t bouton) const;

  // true une seule fois par appui (front montant).
  bool appui(uint8_t bouton);

  uint16_t erreurs() const { return _decodeur.erreurs(); }
  uint32_t trames_recues() const { return _trames; }

 private:
  void traiter_trame(uint32_t maintenant);
  void remettre_a_zero();

  Decodeur _decodeur;
  int8_t _axes[NB_AXES];
  uint16_t _boutons;
  uint16_t _fronts;
  uint16_t _delai_failsafe;
  uint32_t _derniere_trame;
  uint32_t _trames;
  bool _connecte;
  bool _urgence;
};

}  // namespace pilotage
