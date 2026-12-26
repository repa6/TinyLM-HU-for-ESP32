#!/bin/bash
# A frissítő lefordítása, és a főprogrammal együtt az első, kábeles feltöltéshez való teljes kép összerakása.
# Előtte a bash fordit.sh kell. Eredmény: kimenet/morzsa-teljes.bin (a 0x0 címre).
# Csak a 4 MB-os klasszikus ESP32-höz való. Ugyanazok a változók, mint a fordit.sh-nál.
set -eu
cd "$(dirname "$0")"
CLI="${ARDUINO_CLI:-arduino-cli}"
KONFIG="${ARDUINO_KONFIG:-}"
FO=kimenet/firmware
KI=kimenet/frissito
CSV=firmware/morzsa/partitions.csv
[ -f "$FO/morzsa.ino.merged.bin" ] || { echo "Előbb: bash fordit.sh" >&2; exit 1; }
"$CLI" ${KONFIG:+--config-file "$KONFIG"} compile --warnings default \
  --fqbn esp32:esp32:esp32:PartitionScheme=huge_app \
  --build-property "compiler.cpp.extra_flags=\"-I$PWD/firmware/morzsa\"" \
  --output-dir "$KI" firmware/frissito
python3 - "$CSV" "$FO/morzsa.ino.bin" "$FO/morzsa.ino.merged.bin" "$KI/frissito.ino.bin" kimenet/morzsa-teljes.bin <<'PY'
import csv, sys
from pathlib import Path

tabla, fo, teljes, frissito, ki = map(Path, sys.argv[1:])
sorok = [[m.strip() for m in s] for s in csv.reader(tabla.read_text().splitlines()) if s and not s[0].startswith("#")]
hely = {s[0]: (int(s[3], 0), int(s[4], 0)) for s in sorok}
kep = bytearray(teljes.read_bytes())
for nev, fajl in (("morzsa", fo), ("frissito", frissito)):
    cim, meret = hely[nev]
    adat = fajl.read_bytes()
    if len(adat) > meret:
        sys.exit(f"{fajl} nem fér el: {len(adat)} bájt, a hely {meret}")
    if cim + meret > len(kep):
        sys.exit(f"A(z) {nev} rész kilóg a {len(kep)} bájtos flashből")
    kep[cim:cim + len(adat)] = adat
    print(f"{nev}: {len(adat)} bájt a {meret} bájtos helyen")
ki.write_bytes(kep)
print(f"Kész: {ki}")
PY
