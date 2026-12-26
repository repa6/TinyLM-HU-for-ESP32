#!/bin/bash
# A program lefordítása. Eredmény: kimenet/firmware/morzsa.ino.merged.bin (teljes flash) és morzsa.ino.bin (csak a program).
# Kell hozzá az arduino-cli és az esp32:esp32 3.3.9 csomag. Saját arduino-cli és konfig: ARDUINO_CLI, ARDUINO_KONFIG.
# Másik panel: FQBN, például FQBN=esp32:esp32:esp32s3:PartitionScheme=huge_app
set -eu
cd "$(dirname "$0")"
CLI="${ARDUINO_CLI:-arduino-cli}"
KONFIG="${ARDUINO_KONFIG:-}"
"$CLI" ${KONFIG:+--config-file "$KONFIG"} compile --warnings default \
  --fqbn "${FQBN:-esp32:esp32:esp32:PartitionScheme=huge_app}" \
  --output-dir "${KIMENET:-kimenet/firmware}" "${1:-firmware/morzsa}"
