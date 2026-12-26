#!/bin/bash
# A program lefordítása. Eredmény: kimenet/firmware/morzsa.ino.bin
# Kell hozzá az arduino-cli és az esp8266 3.0.2 csomag. Saját arduino-cli és konfig: ARDUINO_CLI, ARDUINO_KONFIG.
set -eu
cd "$(dirname "$0")"
CLI="${ARDUINO_CLI:-arduino-cli}"
KONFIG="${ARDUINO_KONFIG:-}"
"$CLI" ${KONFIG:+--config-file "$KONFIG"} compile --warnings default \
  --fqbn esp8266:esp8266:generic:xtal=160,FlashMode=dout,eesz=4M1M \
  --output-dir "${KIMENET:-kimenet/firmware}" "${1:-firmware/morzsa}"
