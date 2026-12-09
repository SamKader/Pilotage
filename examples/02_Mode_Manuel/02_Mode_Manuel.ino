// Exemple 02 - Mode manuel : ton programme lit les commandes et decide.
// La LED integree s'allume quand le bouton A est maintenu.

#include <Pilotage.h>

Pilotage pilote("RobotManuel");

void setup() {
  Serial.begin(9600);
  pilote.source(Serial);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  pilote.update();

  if (!pilote.connecte()) {
    digitalWrite(LED_BUILTIN, LOW);
    // arreter ici tous tes actionneurs
    return;
  }

  int avance = pilote.axe(AXE_Y);  // -100 .. 100
  int virage = pilote.axe(AXE_X);
  (void)avance;
  (void)virage;  // a utiliser dans ton propre asservissement

  digitalWrite(LED_BUILTIN, pilote.maintenu(BOUTON_A) ? HIGH : LOW);
}
