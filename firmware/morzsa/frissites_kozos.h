#pragma once
// A főprogram és a frissítő közös része. Mindkettőben van egy "WebServer server(80)" nevű globális.
#include <WebServer.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include "beallitas.h"
extern WebServer server;

inline const esp_partition_t* mainPartition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
}
inline const esp_partition_t* updaterPartition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
}

// Az X-Morzsa fejlécet idegen weboldal nem tudja elküldeni (a böngésző előbb engedélyt kérne a paneltől),
// így egy megnyitott oldal nem indíthat frissítést a háttérben.
inline void collectUpdateHeaders() {
  static const char* keys[] = {"X-Morzsa", "Content-Type"};
  server.collectHeaders(keys, 2);
}
inline bool updatePasswordOk() {
#ifdef MORZSA_FRISSITO_JELSZO
  return server.authenticate("morzsa", MORZSA_FRISSITO_JELSZO);
#else
  return true;
#endif
}
inline bool updateRequestOk() { return server.header("X-Morzsa").length() && updatePasswordOk(); }

inline void updateJson(int status, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(status, "application/json; charset=utf-8", body);
}
inline void updateError(int status, const char* text) { updateJson(status, String("{\"hiba\":\"") + text + "\"}"); }
inline void refuseUpdateRequest() {
  if (!updatePasswordOk()) server.requestAuthentication(BASIC_AUTH, "Morzsa");
  else updateError(403, "Hiányzik az X-Morzsa fejléc.");
}
inline void updatePage(PGM_P page) {
  if (!updatePasswordOk()) { server.requestAuthentication(BASIC_AUTH, "Morzsa"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "text/html; charset=utf-8", page);
}
// A válasz még kimegy, az újraindulás csak utána jön.
inline void restartAfterReply() {
  server.client().stop();
  delay(500);
  ESP.restart();
}
