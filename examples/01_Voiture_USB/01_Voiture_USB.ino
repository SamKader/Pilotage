// Exemple 01 - Voiture 2 roues pilotee par le port USB
// Materiel : Arduino Uno ou ESP32 + TB6612FNG + 2 moteurs TT
// Sur PC   : outils/manette_xbox.py --serie COM5   (remplacer COM5 par ton port)
//
// Pour un HC-05 : relier le module aux broches 0/1 (debrancher pendant le
// televersement) ou utiliser SoftwareSerial, puis passer ce flux a source().

#include <Pilotage.h>

Pilotage pilote("VoitureUSB");

//                  PWM  IN1  IN2
PiloteTB6612 gauche(5,   7,   8);
PiloteTB6612 droite(6,   9,   4);

void setup() {
  Serial.begin(9600);
  pilote.source(Serial);
  pilote.moteurs(gauche, droite);
  pilote.failsafe(500);   // moteurs arretes apres 500 ms sans commande
  pilote.vitesseMax(60);  // bride a 60 % pour les premiers essais
}

void loop() {
  pilote.update();
}
