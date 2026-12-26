// Morzsa: magyar nyelvi modell ESP32-n, az otthoni Wi-Fi-n.
// A TinyLM for ESP8266 (Copyright 2026 Sri Hariharan U, Apache-2.0) módosított változata:
// ékezetes kimenet, 5 betűs szótövek, otthoni Wi-Fi, új webes felület, ESP32.
#include <Arduino.h>
#include <WiFi.h>
#include <math.h>
#include <string.h>
#include "weights.h"
constexpr int MAX_QUESTION = 240, MAX_REPLY = 160, STEM = 5, MAX_WORDS = 61;
static_assert(HIDDEN % 4 == 0 && EMBED % 4 == 0 && WORD_DIM % 4 == 0, "4-gyel osztható méret kell");
float state[HIDDEN], inputGates[3 * HIDDEN], recurrentGates[3 * HIDDEN], pooled[WORD_DIM], wordAttention[MAX_WORDS];
int16_t hq[HIDDEN], eq[EMBED], pooledQ[WORD_DIM];
uint16_t wordIds[MAX_WORDS];
bool ready = false;

float readf(const float* p, int i) { return pgm_read_float(p + i); }
int32_t dotFlash(const int8_t* row, const int16_t* x, int n) {
  int32_t sum = 0;
  for (int j = 0; j < n; j += 4) {
    uint32_t w = pgm_read_dword(row + j);
    sum += (int8_t)(w & 255) * x[j] + (int8_t)((w >> 8) & 255) * x[j + 1];
    sum += (int8_t)((w >> 16) & 255) * x[j + 2] + (int8_t)((w >> 24) & 255) * x[j + 3];
  }
  return sum;
}
void quantizeState() {
  for (int j = 0; j < HIDDEN; j++) hq[j] = (int16_t)lroundf(fmaxf(-1.0f, fminf(1.0f, state[j])) * 32767.0f);
}
float sigmoid(float x) { return 1.0f / (1.0f + expf(-fmaxf(-30.0f, fminf(30.0f, x)))); }
void feed(int id) {
  for (int d = 0; d < EMBED; d++) eq[d] = (int8_t)pgm_read_byte(E_Q + id * EMBED + d);
  float es = readf(E_S, id);
  quantizeState();
  for (int j = 0; j < 3 * HIDDEN; j++) {
    inputGates[j] = (float)dotFlash(WI_Q + j * EMBED, eq, EMBED) * readf(WI_S, j) * es + readf(BI, j);
    recurrentGates[j] = (float)dotFlash(WH_Q + j * HIDDEN, hq, HIDDEN) * (readf(WH_S, j) / 32767.0f) + readf(BH, j);
    if ((j & 63) == 0) yield();
  }
  for (int j = 0; j < HIDDEN; j++) {
    float r = sigmoid(inputGates[j] + recurrentGates[j]);
    float z = sigmoid(inputGates[HIDDEN + j] + recurrentGates[HIDDEN + j]);
    float n = tanhf(inputGates[2 * HIDDEN + j] + r * recurrentGates[2 * HIDDEN + j]);
    state[j] = (1.0f - z) * n + z * state[j];
  }
}
int nextToken() {
  quantizeState();
  int best = 3; float score = -1e30f;
  for (int k = 3; k < VOCAB; k++) {
    float s = (float)dotFlash(WO_Q + k * HIDDEN, hq, HIDDEN) * (readf(WO_S, k) / 32767.0f) + readf(BO, k);
    if (s > score) { score = s; best = k; }
  }
  return best;
}
// A betű UTF-8 alakját írja ki, visszaadja a hosszát.
int letterUtf8(int id, char* out) {
  if (id < ACCENT_START) { out[0] = pgm_read_byte(ALPHABET + id - 4); return 1; }
  out[0] = pgm_read_byte(&ACCENTS[id - ACCENT_START][0]);
  out[1] = pgm_read_byte(&ACCENTS[id - ACCENT_START][1]);
  return 2;
}
int wordId(const char* word) {
  int lo = 2, hi = WORD_COUNT - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2, cmp = strcmp_P(word, WORD_TEXT + pgm_read_word(WORD_OFFSETS + mid));
    if (cmp == 0) return mid;
    if (cmp > 0) lo = mid + 1; else hi = mid - 1;
  }
  return 1;
}
// Magyar ékezetes betű (UTF-8 két bájt) alapbetűje, más jelnél 0.
char baseLetter(uint8_t a, uint8_t b) {
  if (a == 0xC3) {
    b |= 0x20;
    if (b == 0xA1) return 'a';
    if (b == 0xA9) return 'e';
    if (b == 0xAD) return 'i';
    if (b == 0xB3 || b == 0xB6) return 'o';
    if (b == 0xBA || b == 0xBC) return 'u';
  }
  if (a == 0xC5) {
    if (b == 0x90 || b == 0x91) return 'o';
    if (b == 0xB0 || b == 0xB1) return 'u';
  }
  return 0;
}
int splitWords(const char* p) {
  int count = 0, length = 0; char word[STEM + 1];
  for (;; p++) {
    uint8_t c = *p;
    if (c >= 0x80) {
      char base = baseLetter(c, p[1]);
      if (!base) continue;
      c = base; p++;
    }
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) { if (length < STEM) word[length++] = c; }
    else if (length) { word[length] = 0; length = 0; if (count < MAX_WORDS) wordIds[count++] = wordId(word); }
    if (!c) break;
  }
  if (!count) wordIds[count++] = 1;
  return count;
}
void prime(const char* prompt) {
  int count = splitWords(prompt);
  float maximum = -1e30f, total = 0;
  for (int i = 0; i < count; i++) { wordAttention[i] = readf(WG, wordIds[i]); maximum = fmaxf(maximum, wordAttention[i]); }
  for (int i = 0; i < count; i++) { wordAttention[i] = expf(wordAttention[i] - maximum); total += wordAttention[i]; }
  memset(pooled, 0, sizeof(pooled));
  for (int i = 0; i < count; i++) {
    int id = wordIds[i]; float scale = wordAttention[i] / total * readf(WE_S, id);
    for (int d = 0; d < WORD_DIM; d++) pooled[d] += (int8_t)pgm_read_byte(WE_Q + id * WORD_DIM + d) * scale;
  }
  float poolScale = 1e-9f;
  for (int d = 0; d < WORD_DIM; d++) poolScale = fmaxf(poolScale, fabsf(pooled[d]) / 32767.0f);
  for (int d = 0; d < WORD_DIM; d++) pooledQ[d] = (int16_t)lroundf(pooled[d] / poolScale);
  for (int j = 0; j < HIDDEN; j++) state[j] = tanhf((float)dotFlash(WC_Q + j * WORD_DIM, pooledQ, WORD_DIM) * readf(WC_S, j) * poolScale + readf(BC, j));
  feed(2);
}
bool verify() {
  bool all = true;
  for (int p = 0; p < 3; p++) {
    prime(REFERENCE_PROMPTS[p]); bool ok = true;
    for (int i = 0; i < 8 && ok; i++) {
      int actual = nextToken();
      ok = actual == pgm_read_byte(&REFERENCE_IDS[p][i]);
      if (actual == 3) break;
      feed(actual);
    }
    Serial.printf("[PROBA %d %s]\n", p, ok ? "JO" : "HIBAS");
    all = all && ok;
  }
  return all;
}
#include "halozat.h"

void setup() {
  Serial.begin(115200); delay(300);
  Serial.printf("\n[MORZSA szotar=%d mhz=%u szabad=%u]\n", WORD_COUNT, (unsigned)ESP.getCpuFreqMHz(), (unsigned)ESP.getFreeHeap());
  uint32_t started = millis();
  ready = verify();
  Serial.printf("[ONELLENORZES %s ms=%u]\n", ready ? "JO" : "HIBAS", (unsigned)(millis() - started));
  startNetwork();
#ifdef MORZSA_FRISSITES
  if (ready) frissitesRendben();
#endif
}
void loop() { networkLoop(); delay(1); }
