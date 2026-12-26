"""A tanítóadat szabályai: elfér a chipen, egyértelmű, és a próbakérdések nincsenek a tanításban."""
import json
from collections import defaultdict
from pathlib import Path

from keszit import BETUK, MAX_KERDES, MAX_VALASZ, szavak

GYOKER = Path(__file__).resolve().parent.parent
TANITO = json.loads((GYOKER / "tanito-adat.json").read_text(encoding="utf-8"))
PROBA = json.loads((GYOKER / "teszt-kerdesek.json").read_text(encoding="utf-8"))

def test_valaszok_elfernek_es_csak_ismert_betuk():
    for x in TANITO:
        assert 0 < len(x["assistant"]) <= MAX_VALASZ
        assert set(x["assistant"]) <= BETUK, x["assistant"]

def test_kerdesek_hossza():
    assert all(0 < len(x["user"]) <= MAX_KERDES for x in TANITO)

def test_temankent_egy_valasz():
    valaszok = defaultdict(set)
    for x in TANITO:
        valaszok[x["topic"]].add(x["assistant"])
    assert all(len(v) == 1 for v in valaszok.values())

def test_probakerdes_nincs_a_tanitasban():
    tanult = {" ".join(szavak(x["user"])) for x in TANITO}
    assert [x["prompt"] for x in PROBA if " ".join(szavak(x["prompt"])) in tanult] == []

def test_minden_kulcsszo_a_sajat_valaszaban_van():
    valasz = {x["topic"]: x["assistant"] for x in TANITO}
    assert all(x["expected_hint"] in valasz[x["topic"]] for x in PROBA)
