#pragma once
// A panel színes LED-jeit az STC15 vezérlőchip kapcsolja, soros parancsokra.
// Válaszadás közben körbefut a piros, zöld, kék fény. A sárga jumpereknek a WIFI_TX és WIFI_RX soron kell lenniük.
constexpr uint32_t LED_GAP = 160;          // két parancs közötti szünet, hogy az STC fel tudja dolgozni
constexpr uint8_t LED_OFF_COMMANDS = 6;    // mindhárom szín kétszer, ha egy parancs elveszne
const char LED_NAMES[] = "RGB";
uint32_t ledLast = 0, helloAt = 0;
uint8_t ledColor = 0, helloLeft = 0, ledOffLeft = 0;
bool ledTurnOn = true;

void sendLed(uint8_t color, bool on) { Serial.printf("LIGHT%c:%s\r\n", LED_NAMES[color], on ? "40" : "00"); }

// A "WIFI GOT" leállítja a Wi-Fi nélküli folyamatos jelzést (a csipogó helyére tett zöld LED villogását).
void startLights() { helloAt = millis() + 3000; helloLeft = 3; }

void lightsLoop(bool working) {
  uint32_t now = millis();
  if (helloLeft && (int32_t)(now - helloAt) >= 0) {
    Serial.print("WIFI GOT\r\n");
    helloLeft--; helloAt = now + 5000; ledLast = now;
    return;
  }
  if (now - ledLast < LED_GAP) return;
  if (working) {
    ledOffLeft = LED_OFF_COMMANDS; ledLast = now;
    if (ledTurnOn) sendLed(ledColor, true);                    // az új szín előbb kigyullad,
    else { sendLed((ledColor + 2) % 3, false); ledColor = (ledColor + 1) % 3; }  // utána alszik el az előző
    ledTurnOn = !ledTurnOn;
  } else if (ledOffLeft) {
    ledOffLeft--; ledLast = now; ledColor = 0; ledTurnOn = true;
    sendLed(ledOffLeft % 3, false);
  }
}
