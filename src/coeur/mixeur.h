// Pilotage - mixage differentiel (joystick vers moteur gauche / moteur droit)
#pragma once
#include <stdint.h>

namespace pilotage {

// avance, virage    : -100..100 (valeurs du joystick)
// vitesse_max       : 0..100 (%)
// zone_morte        : 0..100, en dessous les valeurs sont ramenees a 0
// gauche, droite    : resultat, -100..100
void mixer_differentiel(int avance, int virage, int vitesse_max, int zone_morte,
                        int& gauche, int& droite);

}  // namespace pilotage
