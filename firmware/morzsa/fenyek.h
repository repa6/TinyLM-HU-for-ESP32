#pragma once
// A panel LED-je válaszadás közben villog. A lábát a MORZSA_LED adja meg, lásd beallitas.h.
#include "beallitas.h"
constexpr int LED_PIN = MORZSA_LED;
constexpr uint32_t LED_GAP = 120;
uint32_t ledLast = 0;
bool ledOn = false;

void setLed(bool on) { ledOn = on; digitalWrite(LED_PIN, on ? HIGH : LOW); }

void startLights() {
  if (LED_PIN < 0) return;
  pinMode(LED_PIN, OUTPUT); setLed(false);
}
void lightsLoop(bool working) {
  if (LED_PIN < 0) return;
  uint32_t now = millis();
  if (working && now - ledLast >= LED_GAP) { ledLast = now; setLed(!ledOn); }
  else if (!working && ledOn) setLed(false);
}
