// Programme du banc : sert a compiler la librairie pour uno et esp32
// et a mesurer la memoire utilisee. Il n'est pas compile pour "native".
#ifdef ARDUINO
#include <Arduino.h>
#include <Pilotage.h>

Pilotage pilote("Banc");
PiloteTB6612 gauche(5, 7, 8);
PiloteTB6612 droite(6, 9, 4);

void setup() {
  Serial.begin(9600);
  pilote.source(Serial);
  pilote.moteurs(gauche, droite);
  pilote.failsafe(500);
}

void loop() { pilote.update(); }
#else
int main() { return 0; }
#endif
