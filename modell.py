"""Közös rész: betűkészlet, szavakra bontás és a háló. A TinyLM (Apache-2.0, Sri Hariharan U) felépítését követi."""
import json
from pathlib import Path

import torch
from torch import nn

from keszit import MAX_KERDES, TO_HOSSZ, szavak

MAPPA = Path(__file__).resolve().parent
KIMENET = MAPPA / "kimenet"
BETUK = " abcdefghijklmnopqrstuvwxyz0123456789.,?!'\":;()-/+áéíóöőúüű"
PAD, UNK, SEP, EOS = 0, 1, 2, 3
V, D, H, WD = 4 + len(BETUK), 48, 192, 64

def kodol(s):
    return [4 + BETUK.index(c) for c in s]

def tokenek(kerdes):
    return szavak(kerdes[:MAX_KERDES], TO_HOSSZ)

class Morzsa(nn.Module):
    def __init__(self, szotar_meret):
        super().__init__()
        self.emb = nn.Embedding(V, D, padding_idx=PAD)
        self.gru = nn.GRU(D, H, batch_first=True)
        self.out = nn.Linear(H, V)
        self.word_emb = nn.Embedding(szotar_meret, WD, padding_idx=0)
        self.word_gate = nn.Embedding(szotar_meret, 1)
        nn.init.zeros_(self.word_gate.weight)
        self.enc = nn.Linear(WD, H)

    def forward(self, x, h=None, words=None):
        if h is None:
            pont = self.word_gate(words).squeeze(-1).masked_fill(words == 0, -1e9)
            atlag = (self.word_emb(words) * pont.softmax(dim=1).unsqueeze(-1)).sum(dim=1)
            h = torch.tanh(self.enc(atlag)).unsqueeze(0)
        y, h = self.gru(self.emb(x), h)
        return self.out(y), h

def betolt(nev):
    return json.loads((MAPPA / nev).read_text(encoding="utf-8"))
