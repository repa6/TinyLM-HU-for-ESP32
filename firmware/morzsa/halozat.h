#pragma once
// Otthoni Wi-Fi. Mentett adatok nélkül vagy sikertelen csatlakozáskor beállító hotspotot nyit.
#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include "beallitas.h"
#include "felulet.h"
#include "fenyek.h"

constexpr char HOST_NAME[] = "morzsa", SETUP_SSID[] = "Morzsa-beallitas", SETUP_PASSWORD[] = "morzsa8266";
const IPAddress NETMASK(255, 255, 255, 0), SETUP_IP(192, 168, 4, 1);
constexpr uint32_t CONNECT_TIMEOUT = 40000, SETUP_RETRY = 300000;
ESP8266WebServer server(80);
DNSServer dns;
bool setupMode = false, busy = false, finished = true;
char reply[2 * MAX_REPLY + 1];
int replyBytes = 0, replyLetters = 0;
uint32_t jobId = 0, jobStarted = 0, setupStarted = 0, setupBegan = 0, saveAt = 0;
String newSsid, newPass;

void sendJson(int status, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.keepAlive(false);
  server.send(status, "application/json; charset=utf-8", body);
}
void sendError(int status, const char* text) { sendJson(status, String("{\"hiba\":\"") + text + "\"}"); }
void sendPage(PGM_P page) {
  server.sendHeader("Cache-Control", "no-store");
  server.keepAlive(false);
  server.send_P(200, PSTR("text/html; charset=utf-8"), page);
}
void ask() {
  if (!ready) { sendError(503, "A modell önellenőrzése nem sikerült."); return; }
  if (busy) { sendError(409, "Még az előző válaszon dolgozom."); return; }
  String q = server.arg("kerdes"); q.trim();
  if (!q.length() || q.length() > MAX_INPUT) { sendError(400, "Írj egy kérdést, legfeljebb 120 betűvel."); return; }
  reply[0] = 0; replyBytes = replyLetters = 0; finished = false; busy = true; jobId++; jobStarted = millis();
  prime(q.c_str());
  sendJson(202, String("{\"id\":") + jobId + "}");
}
// A betűkészletben idézőjel is van, visszaper nincs, ezért csak azt kell védeni.
void result() {
  if (server.arg("id") != String(jobId)) { sendError(404, "Ez a válasz már nincs meg."); return; }
  String text(reply); text.replace("\"", "\\\"");
  sendJson(200, String("{\"kesz\":") + (finished ? "true" : "false") + ",\"valasz\":\"" + text + "\"}");
}
void status() {
  sendJson(200, String("{\"kesz\":") + (ready ? "true" : "false") + ",\"szabad\":" + ESP.getFreeHeap() + ",\"jel\":" + WiFi.RSSI() + ",\"fut\":" + millis() / 1000 + "}");
}
void saveWifi() {
  String ssid = server.arg("nev"), pass = server.arg("jelszo");
  if (!ssid.length() || ssid.length() > 32 || pass.length() < 8 || pass.length() > 63) { sendError(400, "Hibás név vagy jelszó."); return; }
  newSsid = ssid; newPass = pass;
  sendPage(SAVED_PAGE);
  saveAt = millis() + 1500;  // előbb megérkezik a visszajelző oldal, a csatornaváltás csak utána jön
}
void storeAndRestart() {
  WiFi.persistent(true); WiFi.mode(WIFI_AP_STA); WiFi.begin(newSsid.c_str(), newPass.c_str());
  delay(500);
  ESP.restart();
}
void startSetup() {
  setupMode = true; setupStarted = setupBegan = millis();
  WiFi.persistent(false); WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(SETUP_IP, SETUP_IP, NETMASK);
  WiFi.softAP(SETUP_SSID, SETUP_PASSWORD, 6, false, 2);
  dns.start(53, "*", SETUP_IP);
  server.on("/mentes", HTTP_POST, saveWifi);
  server.onNotFound([]() { sendPage(SETUP_PAGE); });
  Serial.printf("[BEALLITAS wifi=%s cim=http://192.168.4.1/]\n", SETUP_SSID);
}
void startHome() {
  WiFi.setAutoReconnect(true);
  MDNS.begin(HOST_NAME);
  MDNS.addService("http", "tcp", 80);
  startLights();
  server.on("/", HTTP_GET, []() { sendPage(CHAT_PAGE); });
  server.on("/api/kerdez", HTTP_POST, ask);
  server.on("/api/valasz", HTTP_GET, result);
  server.on("/api/allapot", HTTP_GET, status);
  server.onNotFound([]() { sendError(404, "Nincs ilyen oldal."); });
  Serial.printf("[OTTHON cim=http://%s/ jel=%d szabad=%u]\n", WiFi.localIP().toString().c_str(), WiFi.RSSI(), ESP.getFreeHeap());
}
void startNetwork() {
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setSleepMode(WIFI_NONE_SLEEP);
  bool ok = false;
  if (WiFi.SSID().length()) {
    WiFi.hostname(HOST_NAME);
#ifdef MORZSA_FIX_IP
    WiFi.config(IPAddress(MORZSA_FIX_IP), IPAddress(MORZSA_ATJARO), NETMASK, IPAddress(MORZSA_ATJARO));
#endif
    WiFi.begin();
    for (uint32_t t = millis(); !ok && millis() - t < CONNECT_TIMEOUT; delay(100)) ok = WiFi.status() == WL_CONNECTED;
  }
  if (ok) startHome(); else startSetup();
  server.begin();
}
void stepReply() {
  if (!busy) return;
  int id = nextToken();
  if (id == 3 || replyLetters >= MAX_REPLY) {
    finished = true; busy = false;
    Serial.printf("[VALASZ betu=%d ms=%lu szabad=%u]\n", replyLetters, millis() - jobStarted, ESP.getFreeHeap());
    return;
  }
  replyBytes += letterUtf8(id, reply + replyBytes); reply[replyBytes] = 0; replyLetters++;
  feed(id);
}
void networkLoop() {
  server.handleClient();
  if (setupMode) {
    dns.processNextRequest();
    if (WiFi.softAPgetStationNum()) setupStarted = millis();
    // Egy ottfelejtett telefon legfeljebb háromszoros ideig tarthatja vissza az otthoni Wi-Fi újrapróbálását.
    bool expired = millis() - setupStarted > SETUP_RETRY || millis() - setupBegan > 3 * SETUP_RETRY;
    bool retry = WiFi.SSID().length() && !saveAt && expired;
    if (saveAt && (int32_t)(millis() - saveAt) >= 0) storeAndRestart();
    if (retry) ESP.restart();
    return;
  }
  MDNS.update();
  stepReply();
  lightsLoop(busy);
}
