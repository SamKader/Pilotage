// Pilotage - interface commune a tous les pilotes moteurs.
// Ajouter un circuit (L298N, ESC brushless...) = ecrire une classe qui
// implemente ces deux methodes. Le coeur n'est jamais modifie.
#pragma once
#include <stdint.h>

class PiloteMoteur {
 public:
  virtual ~PiloteMoteur() {}
  virtual void demarrer() = 0;
  // vitesse : -100 (arriere) .. 0 (arret) .. 100 (avant)
  virtual void vitesse(int pourcentage) = 0;
  virtual void stop() { vitesse(0); }
};
