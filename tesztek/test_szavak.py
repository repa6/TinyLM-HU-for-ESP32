"""A chip C++ szóbontása ugyanazt adja-e, mint a tanítóprogram Python-változata."""
import json
import shutil
import subprocess
from pathlib import Path

import pytest

from keszit import TO_HOSSZ, szavak

GYOKER = Path(__file__).resolve().parent.parent
KERET = """#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
constexpr int STEM = 5, MAX_WORDS = 61;
uint16_t wordIds[MAX_WORDS];
std::string ki;
int wordId(const char* w) { ki += w; ki += " "; return 1; }
%s
int main() { std::string s; while (std::getline(std::cin, s)) { ki = ""; splitWords(s.c_str()); puts(ki.c_str()); } }
"""

def fuggveny(forras, nev):
    kezd = forras.index(nev)
    return forras[kezd:forras.index("\n}\n", kezd) + 3]

@pytest.mark.skipif(not shutil.which("g++"), reason="nincs g++")
def test_c_es_python_szobontas_egyezik(tmp_path):
    forras = (GYOKER / "firmware/morzsa/morzsa.ino").read_text(encoding="utf-8")
    (tmp_path / "t.cpp").write_text(KERET % (fuggveny(forras, "char baseLetter(") + fuggveny(forras, "int splitWords(")), encoding="utf-8")
    subprocess.run(["g++", "-O1", "-o", tmp_path / "t", tmp_path / "t.cpp"], check=True)
    kerdesek = [x["user"] for x in json.loads((GYOKER / "tanito-adat.json").read_text(encoding="utf-8"))]
    kerdesek += [x.upper() for x in kerdesek] + ["ÁRVÍZTŰRŐ TÜKÖRFÚRÓGÉP", "szia! 😀 hogy vagy?", "   ", "?!", "Mi az a „relé”?"]
    ki = subprocess.run([tmp_path / "t"], input="\n".join(kerdesek) + "\n", capture_output=True, text=True, check=True).stdout.split("\n")
    assert [v.split() for v in ki[:len(kerdesek)]] == [szavak(k, TO_HOSSZ) for k in kerdesek]
