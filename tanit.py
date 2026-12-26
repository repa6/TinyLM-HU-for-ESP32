#!/usr/bin/env python3
"""A magyar modell tanítása. --proba: 10% elkülönítve a mérésre; anélkül a teljes tanítóanyagon tanít."""
import argparse, random, time

import torch
from torch import nn

from modell import EOS, KIMENET, SEP, UNK, V, BETUK, Morzsa, betolt, kodol, tokenek
from temak_beszelgetes import NEM_TUDOM
from temak_tudas import MUSZAKI_SABLONOK, SABLONOK

LEPES, KOTEG = 4000, 32
ELOTAGOK = ["szia, ", "morzsa, ", "kérlek, ", "légyszi ", "figyelj, ", "na és ", "akkor ", "és "]
UTOTAGOK = [" kérlek", " morzsa", " most", " pontosan", " röviden", " nekem"]

def ismeretlen_kerdes():
    """Ismert kérdésforma ismeretlen tárggyal: erre a "nem tudom" a helyes válasz."""
    sablon = random.choice(SABLONOK + MUSZAKI_SABLONOK)
    return sablon.format(n=random.choice(["a", "az"]), a="\x00", r="\x00")

def minta(parok, index):
    if random.random() < .06:
        szavak = []
        for resz in ismeretlen_kerdes().split():
            szavak += [UNK] if "\x00" in resz else [index.get(w, UNK) for w in tokenek(resz)]
        return szavak, NEM_TUDOM[1]
    k, v = random.choice(parok)
    if random.random() < .30: k = random.choice(ELOTAGOK) + k
    if random.random() < .20: k += random.choice(UTOTAGOK)
    szavak = [index.get(w, UNK) for w in tokenek(k)]
    if len(szavak) >= 3 and random.random() < .25:  # egy szó kiesik vagy ismeretlen lesz
        i = random.randrange(len(szavak))
        szavak = szavak[:i] + ([UNK] if random.random() < .5 else []) + szavak[i + 1:]
    return szavak or [UNK], v

def koteg(mintak):
    sorok = [[SEP] + kodol(v) + [EOS] for _, v in mintak]
    n, m = max(map(len, sorok)) - 1, max(len(s) for s, _ in mintak)
    x, y = torch.zeros((len(sorok), n), dtype=torch.long), torch.full((len(sorok), n), -100)
    w, szo = torch.zeros((len(sorok), n)), torch.zeros((len(sorok), m), dtype=torch.long)
    for i, (s, (szavak, _)) in enumerate(zip(sorok, mintak)):
        x[i, :len(s) - 1], y[i, :len(s) - 1] = torch.tensor(s[:-1]), torch.tensor(s[1:])
        w[i, :len(s) - 1] = 1; w[i, :12] = 12
        szo[i, :len(szavak)] = torch.tensor(szavak)
    return x, y, w, szo

@torch.no_grad()
def valasz(halo, index, kerdes, hossz=160):
    szo = torch.tensor([[index.get(w, UNK) for w in tokenek(kerdes)] or [UNK]])
    logit, h = halo(torch.tensor([[SEP]]), words=szo); ki = ""
    for _ in range(hossz):
        p = logit[0, -1].clone(); p[:3] = -1e9
        k = int(p.argmax())
        if k == EOS: break
        ki += BETUK[k - 4]
        logit, h = halo(torch.tensor([[k]]), h)
    return ki

def mer(halo, index, kerdesek, jo):
    rossz = [(k, r) for k, v in kerdesek for r in [valasz(halo, index, k)] if not jo(r, v)]
    return 1 - len(rossz) / len(kerdesek), rossz

def ment(halo, szotar):
    KIMENET.mkdir(exist_ok=True)
    ideiglenes = KIMENET / "morzsa.pt.uj"
    torch.save({"state": halo.state_dict(), "words": szotar}, ideiglenes)
    ideiglenes.replace(KIMENET / "morzsa.pt")

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("--proba", action="store_true"); ap.add_argument("--lepes", type=int, default=LEPES)
    a = ap.parse_args()
    random.seed(2026); torch.manual_seed(2026); torch.set_num_threads(3)
    adat = [(x["user"], x["assistant"]) for x in betolt("tanito-adat.json")]
    random.shuffle(adat)
    n = len(adat) // 10 if a.proba else 0
    felre, tanulo = adat[:n], adat[n:]
    szotar = ["<pad>", "<unk>"] + sorted({w for k, _ in tanulo for w in tokenek(k)})
    index = {w: i for i, w in enumerate(szotar)}
    halo = Morzsa(len(szotar)); opt = torch.optim.AdamW(halo.parameters(), lr=.0025, weight_decay=1e-3)
    print("szótár %d, paraméter %d, tanító %d, félretett %d" % (len(szotar), sum(p.numel() for p in halo.parameters()), len(tanulo), n), flush=True)
    kezd = time.time()
    for lepes in range(1, a.lepes + 1):
        for g in opt.param_groups: g["lr"] = .0025 if lepes < a.lepes * .6 else .0008
        x, y, w, szo = koteg([minta(tanulo, index) for _ in range(KOTEG)])
        logit, _ = halo(x, words=szo)
        hiba = (nn.functional.cross_entropy(logit.reshape(-1, V), y.reshape(-1), reduction="none", ignore_index=-100).reshape_as(w) * w).sum() / w.sum()
        opt.zero_grad(); hiba.backward(); nn.utils.clip_grad_norm_(halo.parameters(), 1.0); opt.step()
        if lepes % 200 == 0:
            sor = "lépés %d hiba %.4f idő %.0f mp" % (lepes, hiba.item(), time.time() - kezd)
            if felre: sor += " félretett kérdések: %.0f%%" % (100 * mer(halo, index, felre, lambda r, v: r == v)[0])
            else: ment(halo, szotar)
            print(sor, "|", valasz(halo, index, "ki vagy"), flush=True)
    if a.proba: return
    ment(halo, szotar)
    pontos, rossz = mer(halo, index, [(x["prompt"], x["expected_hint"]) for x in betolt("teszt-kerdesek.json")], lambda r, k: k in r)
    print("PRÓBAKÉRDÉSEK: %.0f%%" % (100 * pontos))
    for k, r in rossz: print("  ", k, "=>", r)

if __name__ == "__main__":
    main()
