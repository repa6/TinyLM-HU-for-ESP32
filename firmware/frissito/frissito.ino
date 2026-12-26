// Morzsa frissítő: kis program, amely Wi-Fin át felírja az új főprogramot (a frissítés 2. lépése).
// A főprogramtól külön flash-részben van, és soha nem írja felül önmagát, ezért félbeszakadt
// feltöltés vagy hibás program után is elindul.
#include <Arduino.h>
#include <WebServer.h>
#include <esp_app_desc.h>
#include <esp_app_format.h>
#include "frissites_kozos.h"
#include "kapcsolat.h"
#include "oldal.h"

constexpr uint32_t IDLE_LIMIT = 600000;  // ennyi tétlenség után magától visszaindítja a főprogramot
WebServer server(80);
bool atHome = false, rolledBack = false, writing = false;
const char* uploadError = nullptr;
int uploadStatus = 0;
esp_ota_handle_t ota = 0;
uint32_t lastUsed = 0;

// Az első csomagból kiderül, hogy ESP32-program-e. Rossz fájl miatt nem törli a mostani főprogramot.
bool looksLikeProgram(const uint8_t* data, size_t length) {
  constexpr size_t DESC = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
  if (length < DESC + sizeof(uint32_t)) return false;
  esp_image_header_t header; uint32_t magic;
  memcpy(&header, data, sizeof(header)); memcpy(&magic, data + DESC, sizeof(magic));
  return header.magic == ESP_IMAGE_HEADER_MAGIC && header.chip_id == CONFIG_IDF_FIRMWARE_CHIP_ID && magic == ESP_APP_DESC_MAGIC_WORD;
}
void failUpload(int status, const char* text) {
  if (writing) { esp_ota_abort(ota); writing = false; }
  uploadStatus = status; uploadError = text;
  Serial.printf("[FELTOLTES HIBA %s]\n", text);
}
// Csomagonként fut le. A tartalom csak application/octet-stream lehet, különben nincs server.raw().
void receiveUpload() {
  lastUsed = millis();
  if (!updateRequestOk() || server.header("Content-Type") != "application/octet-stream") return;
  HTTPRaw& raw = server.raw();
  const esp_partition_t* target = mainPartition();
  if (raw.status == RAW_START) {
    uploadError = nullptr; uploadStatus = 200;
    if (server.clientContentLength() > target->size) failUpload(413, "A fájl nem fér el a főprogram helyén.");
  } else if (raw.status == RAW_ABORTED) {
    failUpload(400, "Megszakadt a feltöltés.");
  } else if (uploadError) {
    return;
  } else if (raw.status == RAW_WRITE) {
    if (!writing) {
      if (!looksLikeProgram(raw.buf, raw.currentSize)) { failUpload(400, "Ez nem ESP32-program. A morzsa.ino.bin fájl kell."); return; }
      // Az üres otadata miatt a feltöltés végéig minden újraindulás ide vezet vissza.
      if (esp_ota_set_boot_partition(updaterPartition()) != ESP_OK || esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &ota) != ESP_OK) {
        failUpload(500, "Nem írható a flash memória.");
        return;
      }
      writing = true;
      Serial.printf("[FELTOLTES bajt=%u]\n", (unsigned)server.clientContentLength());
    }
    if (esp_ota_write(ota, raw.buf, raw.currentSize) != ESP_OK) failUpload(500, "Nem írható a flash memória.");
  } else if (raw.status == RAW_END) {
    if (!writing) { failUpload(400, "Üres a fájl."); return; }
    writing = false;
    // Az esp_ota_end a teljes képet ellenőrzi, a benne lévő SHA-256 összeggel együtt.
    if (esp_ota_end(ota) != ESP_OK) failUpload(400, "Sérült a fájl, az ellenőrző összege hibás.");
    else if (esp_ota_set_boot_partition(target) != ESP_OK) failUpload(500, "Az új program nem jelölhető indíthatónak.");
  }
}
void finishUpload() {
  if (!updateRequestOk()) { refuseUpdateRequest(); return; }
  if (server.header("Content-Type") != "application/octet-stream") { updateError(415, "A fájlt application/octet-stream tartalomként küldd."); return; }
  if (uploadError) { updateError(uploadStatus, uploadError); return; }
  Serial.println("[FELTOLTES KESZ]");
  updateJson(200, "{\"kesz\":true}");
  restartAfterReply();
}
// Csak ép főprogramra vált át, különben a frissítő marad.
bool selectMain() { return esp_ota_set_boot_partition(mainPartition()) == ESP_OK; }
void goBack() {
  if (!updateRequestOk()) { refuseUpdateRequest(); return; }
  if (!selectMain()) { updateError(409, "Nincs ép főprogram a panelen, tölts fel egyet."); return; }
  updateJson(200, "{\"indul\":true}");
  restartAfterReply();
}

void setup() {
  Serial.begin(115200);
  // Ha valaki a frissítőt töltötte fel főprogramnak, innen az igazi frissítő indul el.
  if (esp_ota_get_running_partition() != updaterPartition()) {
    esp_ota_set_boot_partition(updaterPartition());
    ESP.restart();
  }
  esp_ota_img_states_t state;
  rolledBack = esp_ota_get_state_partition(mainPartition(), &state) == ESP_OK && (state == ESP_OTA_IMG_ABORTED || state == ESP_OTA_IMG_INVALID);
  Serial.printf("\n[FRISSITO visszaallt=%d hely=%u]\n", rolledBack, (unsigned)mainPartition()->size);
  atHome = connectNetwork();
  collectUpdateHeaders();
  server.on("/", HTTP_GET, []() { lastUsed = millis(); updatePage(UPLOAD_PAGE); });
  server.on("/feltoltes", HTTP_POST, finishUpload, receiveUpload);
  server.on("/vissza", HTTP_POST, goBack);
  server.on("/api/frissito", HTTP_GET, []() {
    updateJson(200, String("{\"frissito\":true,\"visszaallt\":") + (rolledBack ? "true" : "false") + ",\"hely\":" + mainPartition()->size + "}");
  });
  // A főprogramból ide vezető régi lapok se kapjanak hibát.
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
  lastUsed = millis();
}
void loop() {
  server.handleClient();
  if (millis() - lastUsed > IDLE_LIMIT) {
    lastUsed = millis();
    // Hibás főprogramra nem vált vissza magától. Hotspotból újraindulva újra megkeresi az otthoni Wi-Fit.
    if ((!rolledBack && selectMain()) || !atHome) ESP.restart();
  }
  delay(1);
}
