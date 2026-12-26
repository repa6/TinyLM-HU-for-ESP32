#!/bin/bash
# Kétlépcsős frissítés parancssorból: bash frissit.sh [cím] [fájl]
# Ha be van állítva MORZSA_FRISSITO_JELSZO a helyi.h fájlban, add meg ugyanezt környezeti változóként.
set -eu
CIM="${1:-morzsa.local}"
FAJL="${2:-$(dirname "$0")/kimenet/firmware/morzsa.ino.bin}"
[ -f "$FAJL" ] || { echo "Nincs ilyen fájl: $FAJL" >&2; exit 1; }
kerd() { curl -sS -H 'X-Morzsa: 1' ${MORZSA_FRISSITO_JELSZO:+-u "morzsa:$MORZSA_FRISSITO_JELSZO"} "$@"; }
allapot() { curl -s -m 4 "http://$CIM/api/frissito" || true; }
# var <keresett szöveg>: legfeljebb másfél percig vár, amíg a panel ezt az állapotot jelzi
var() {
  for _ in $(seq 45); do
    ALLAPOT=$(allapot)
    case "$ALLAPOT" in *"$1"*) return 0 ;; esac
    if [ "$1" = '"frissito":false' ]; then
      case "$ALLAPOT" in *'"visszaallt":true'*) echo "Az új program nem indult el, a panel visszatért a frissítőbe." >&2; exit 1 ;; esac
    fi
    sleep 2
  done
  echo "A panel nem jelentkezett: $CIM" >&2; exit 1
}
case "$(allapot)" in
  *'"frissito":true'*) echo "A frissítő már fut." ;;
  *'"frissito":false'*)
    echo "1. lépés: átindulás a frissítőbe"
    kerd --fail-with-body -X POST "http://$CIM/frissites" || { echo >&2; exit 1; }
    echo; var '"frissito":true' ;;
  *) echo "A panel nem érhető el, vagy a rajta lévő program még nem tud frissülni: $CIM" >&2; exit 1 ;;
esac
echo "2. lépés: feltöltés ($(wc -c < "$FAJL") bájt)"
kerd --fail-with-body -H 'Content-Type: application/octet-stream' -H 'Expect:' --data-binary @"$FAJL" "http://$CIM/feltoltes" || { echo >&2; exit 1; }
echo; sleep 3; var '"frissito":false'
echo "Kész, az új program fut."
