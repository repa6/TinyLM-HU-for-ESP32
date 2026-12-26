#pragma once
// Ugyanahhoz a Wi-Fihez csatlakozik, amelyet a főprogram mentett el. Ha nem megy, saját hotspotot nyit.
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include "beallitas.h"
constexpr char HOST_NAME[] = "morzsa", UPDATER_SSID[] = "Morzsa-frissito", UPDATER_PASSWORD[] = "morzsa-esp32";
constexpr uint32_t CONNECT_TIMEOUT = 40000;

// Igaz, ha az otthoni hálózaton van, hamis, ha hotspotot nyitott.
bool connectNetwork() {
  Preferences store; String ssid, pass;
  if (store.begin(STORE, true)) { ssid = store.getString(STORE_SSID); pass = store.getString(STORE_PASS); store.end(); }
  WiFi.persistent(false);
  if (ssid.length()) {
    WiFi.setHostname(HOST_NAME);
    WiFi.mode(WIFI_STA); WiFi.setSleep(false); WiFi.setAutoReconnect(true);
#ifdef MORZSA_FIX_IP
    WiFi.config(IPAddress(MORZSA_FIX_IP), IPAddress(MORZSA_ATJARO), IPAddress(255, 255, 255, 0), IPAddress(MORZSA_ATJARO));
#endif
    WiFi.begin(ssid.c_str(), pass.c_str());
    for (uint32_t t = millis(); millis() - t < CONNECT_TIMEOUT; delay(100)) {
      if (WiFi.status() != WL_CONNECTED) continue;
      MDNS.begin(HOST_NAME); MDNS.addService("http", "tcp", 80);
      Serial.printf("[FRISSITO cim=http://%s/]\n", WiFi.localIP().toString().c_str());
      return true;
    }
  }
  WiFi.disconnect(true); WiFi.mode(WIFI_AP);
  WiFi.softAP(UPDATER_SSID, UPDATER_PASSWORD);
  Serial.printf("[FRISSITO wifi=%s cim=http://%s/]\n", UPDATER_SSID, WiFi.softAPIP().toString().c_str());
  return false;
}
