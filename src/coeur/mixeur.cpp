#include "mixeur.h"

namespace pilotage {

static int borner(int v, int mini, int maxi) {
  if (v < mini) return mini;
  if (v > maxi) return maxi;
  return v;
}

static int valeur_absolue(int v) { return v < 0 ? -v : v; }

void mixer_differentiel(int avance, int virage, int vitesse_max, int zone_morte,
                        int& gauche, int& droite) {
  avance = borner(avance, -100, 100);
  virage = borner(virage, -100, 100);
  vitesse_max = borner(vitesse_max, 0, 100);

  if (valeur_absolue(avance) < zone_morte) avance = 0;
  if (valeur_absolue(virage) < zone_morte) virage = 0;

  int g = avance + virage;
  int d = avance - virage;

  // Si un cote depasse 100 %, on reduit les deux dans la meme proportion
  // pour garder la direction voulue.
  int plus_grand = valeur_absolue(g) > valeur_absolue(d) ? valeur_absolue(g) : valeur_absolue(d);
  if (plus_grand > 100) {
    g = g * 100 / plus_grand;
    d = d * 100 / plus_grand;
  }

  gauche = g * vitesse_max / 100;
  droite = d * vitesse_max / 100;
}

}  // namespace pilotage
