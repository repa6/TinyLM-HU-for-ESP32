"""A háló, a tanító minták és az int8 export alapvető helyessége, tanítás nélkül."""
import random

import numpy as np
import pytest

torch = pytest.importorskip("torch")

import exportal
import tanit
from modell import EOS, SEP, UNK, V, WD, H, Morzsa, betolt, tokenek

@pytest.fixture(scope="module")
def szotar():
    return ["<pad>", "<unk>"] + sorted({w for x in betolt("tanito-adat.json") for w in tokenek(x["user"])})

def test_kvantalas_hibaja_legfeljebb_fel_lepes():
    a = np.random.default_rng(1).normal(size=(5, 40)).astype(np.float32)
    q, s = exportal.sorok(a)
    assert q.dtype == np.int8
    assert np.all(np.abs(q * s[:, None] - a) <= s[:, None] * .5001)

def test_koteg_a_kovetkezo_betut_varja():
    x, y, suly, szo = tanit.koteg([([5, 6], "szia"), ([7], "a relé")])
    assert x[0, 0] == SEP and y[1][y[1] != -100][-1] == EOS
    assert torch.equal(x[1, 1:], y[1, :-1])
    assert szo.shape == (2, 2) and szo[1, 1] == 0 and suly[0, 0] == 12

def test_minta_mindig_ervenyes(szotar):
    random.seed(3)
    index = {w: i for i, w in enumerate(szotar)}
    for _ in range(300):
        szavak, valasz = tanit.minta([("mi az a relé", "a relé egy kapcsoló.")], index)
        assert szavak and all(UNK <= i < len(szotar) for i in szavak) and valasz

def test_chip_szamolasa_koveti_a_halot(szotar):
    torch.manual_seed(4)
    halo = Morzsa(len(szotar)).eval()
    chip = exportal.Chip(exportal.kvantal(halo.state_dict()), szotar)
    h = np.zeros(H, dtype=np.float32)
    with torch.no_grad():
        logit, th = halo(torch.tensor([[SEP]]), h=torch.zeros(1, 1, H))
    uj, kovetkezo = chip.lep(SEP, h)
    assert np.abs(uj - th.numpy().ravel()).max() < .02
    assert 3 <= kovetkezo < V

def test_fejlec_meretei(szotar):
    halo = Morzsa(len(szotar))
    t = exportal.kvantal(halo.state_dict())
    szoveg = exportal.fejlec(t, szotar, exportal.Chip(t, szotar))
    assert "WORD_COUNT=%d, WORD_DIM=%d" % (len(szotar), WD) in szoveg
    assert "WE_Q[%d]" % (len(szotar) * WD) in szoveg

def test_szokieses_sosem_hagy_ures_vagy_csupa_ismeretlen_kerdest():
    random.seed(5)
    sorok = [tanit.szokieses([7, 8, 9], .6) for _ in range(300)]
    assert all(len(s) == 3 and any(w != UNK for w in s) for s in sorok)
    assert any(UNK in s for s in sorok)
    assert tanit.szokieses([7, 8], .6) == [7, 8]

def test_atlagolas_a_halo_fele_kozelit(szotar):
    halo = Morzsa(len(szotar))
    atlag = {k: torch.zeros_like(v) for k, v in halo.state_dict().items()}
    uj = tanit.atlagol(atlag, halo, .5)
    assert all(torch.allclose(uj[k], v * .5) for k, v in halo.state_dict().items())
    assert all(v.abs().sum() == 0 for v in atlag.values())

def test_rovid_tanitas_vegigfut_es_ment(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(tanit, "KIMENET", tmp_path)
    monkeypatch.setattr("sys.argv", ["tanit.py", "--lepes", "2"])
    tanit.main()
    pont = torch.load(tmp_path / "morzsa.pt", weights_only=True)
    assert pont["words"][:2] == ["<pad>", "<unk>"]
    assert "PRÓBAKÉRDÉS" not in capsys.readouterr().out
