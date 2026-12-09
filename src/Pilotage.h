// Pilotage - librairie de pilotage de robots (projet Commande Universelle)
// Le seul fichier a inclure dans un sketch Arduino : #include <Pilotage.h>
//
// Statut : squelette v0.1, API en brouillon (voir docs/protocole_CU_v0.md).
#pragma once

#include "coeur/coeur.h"
#include "coeur/crc16.h"
#include "coeur/mixeur.h"
#include "coeur/trame.h"

#ifdef ARDUINO
#include <Arduino.h>

#include "pilotes/PiloteMoteur.h"
#include "pilotes/PiloteTB6612.h"

using namespace pilotage;

class Pilotage {
 public:
  explicit Pilotage(const char* nom) : _nom(nom) {}

  // Source de commande : n'importe quel flux serie
  // (Serial, Serial1, SoftwareSerial relie a un HC-05...).
  void source(Stream& flux) { _source = &flux; }

  // Mode automatique : la librairie commande elle-meme les deux moteurs.
  void moteurs(PiloteMoteur& gauche, PiloteMoteur& droite) {
    _gauche = &gauche;
    _droite = &droite;
    _gauche->demarrer();
    _droite->demarrer();
  }

  void failsafe(uint16_t ms) { _coeur.regler_failsafe(ms); }
  void vitesseMax(uint8_t pourcentage) { _vitesse_max = pourcentage > 100 ? 100 : pourcentage; }
  void zoneMorte(uint8_t pourcentage) { _zone_morte = pourcentage; }

  // A appeler a chaque tour de loop(). Ne bloque jamais.
  void update() {
    uint32_t maintenant = millis();
    if (_source != nullptr) {
      while (_source->available() > 0) {
        _coeur.recevoir((uint8_t)_source->read(), maintenant);
      }
    }
    _coeur.tick(maintenant);

    if (_gauche != nullptr && _droite != nullptr) {
      if (!_coeur.connecte() || _coeur.urgence()) {
        _gauche->stop();
        _droite->stop();
      } else {
        int g, d;
        mixer_differentiel(_coeur.axe(AXE_Y), _coeur.axe(AXE_X), _vitesse_max, _zone_morte, g, d);
        _gauche->vitesse(g);
        _droite->vitesse(d);
      }
    }
  }

  // Mode manuel : lecture des commandes.
  bool connecte() const { return _coeur.connecte(); }
  bool urgence() const { return _coeur.urgence(); }
  int axe(uint8_t numero) const { return _coeur.axe(numero); }
  bool maintenu(uint8_t bouton) const { return _coeur.maintenu(bouton); }
  bool appui(uint8_t bouton) { return _coeur.appui(bouton); }
  const char* nom() const { return _nom; }

 private:
  const char* _nom;
  Stream* _source = nullptr;
  PiloteMoteur* _gauche = nullptr;
  PiloteMoteur* _droite = nullptr;
  Coeur _coeur;
  uint8_t _vitesse_max = 100;
  uint8_t _zone_morte = 5;
};

#endif  // ARDUINO
