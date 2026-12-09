// Pilotage - pilote pour UN canal du circuit TB6612FNG.
// Une voiture 2 roues utilise deux objets : canal A et canal B.
#pragma once
#ifdef ARDUINO
#include <Arduino.h>

#include "PiloteMoteur.h"

class PiloteTB6612 : public PiloteMoteur {
 public:
  // pwm : broche PWM (PWMA ou PWMB), in1 / in2 : broches de sens (AIN1/AIN2 ou BIN1/BIN2)
  PiloteTB6612(uint8_t pwm, uint8_t in1, uint8_t in2, bool inverse = false)
      : _pwm(pwm), _in1(in1), _in2(in2), _inverse(inverse) {}

  void demarrer() override {
    pinMode(_pwm, OUTPUT);
    pinMode(_in1, OUTPUT);
    pinMode(_in2, OUTPUT);
    stop();
  }

  void vitesse(int pourcentage) override {
    if (pourcentage > 100) pourcentage = 100;
    if (pourcentage < -100) pourcentage = -100;
    if (_inverse) pourcentage = -pourcentage;

    if (pourcentage > 0) {
      digitalWrite(_in1, HIGH);
      digitalWrite(_in2, LOW);
    } else if (pourcentage < 0) {
      digitalWrite(_in1, LOW);
      digitalWrite(_in2, HIGH);
      pourcentage = -pourcentage;
    } else {
      digitalWrite(_in1, LOW);
      digitalWrite(_in2, LOW);
    }
    analogWrite(_pwm, (uint8_t)(pourcentage * 255 / 100));
  }

 private:
  uint8_t _pwm, _in1, _in2;
  bool _inverse;
};

#endif  // ARDUINO
