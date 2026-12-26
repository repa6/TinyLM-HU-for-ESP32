# TinyLM-HU for ESP8266: Morzsa

Magyarul válaszoló, parányi nyelvi modell, amely **teljes egészében egy ESP8266 chipen fut**. Nincs felhő, nincs API-kulcs. A panel felcsatlakozik az otthoni Wi-Fi-re, és böngészőből lehet vele beszélgetni.

*A tiny Hungarian neural language model running entirely on an ESP8266, served as a chat page on your home Wi-Fi. Based on [TinyLM for ESP8266](https://github.com/srihariharanu/TinyLM-for-ESP8266) by Sri Hariharan U. Documentation is in Hungarian.*

![Beszélgetés Morzsával](kepek/morzsa-beszelgetes.png)

## Számokban

| | |
|---|---|
| Paraméterek | 206 445 |
| A modell mérete | 220 788 bájt (int8) |
| Tanítóanyag | 70 téma, 938 kérdés, témánként egy válasz |
| Próbakérdések, amelyek nem szerepeltek a tanításban | 97/106 jó (92%) |
| Ugyanez egyszerű szóstatisztikával, neuronháló nélkül | 87% |
| Egy válasz ideje a hálózaton át | 3,7-4,9 másodperc |
| Szabad memória működés közben | 41 KB (a morzsa.local név kezelése nélküli változaton mérve) |
| Tanítás Raspberry Pi 5-ön, videokártya nélkül | 29 perc, terhelt gépen 47 perc |

## Mire ne számíts

- **Nem gondolkodik és nem tud számolni.** Felismeri a témát, és betűnként előállítja a hozzá tanult választ.
- Az ismeretlen kérdésre többnyire azt feleli, hogy nem tudja, de egy-egy ismerős szó félreviszi. A „hány lába van 4 kecskének?” kérdésre a chip lábairól beszél.
- Előzményekre nem emlékszik, minden kérdés új beszélgetés.
- A tanítóanyagot és a próbakérdéseket is AI (Claude Code) írta, ezért a mért pontosság valószínűleg jobb annál, amit élő beszélgetésben tapasztalsz.

## Kipróbálás

Kell hozzá egy ESP8266 legalább 1 MB, a megadott beállítással 4 MB flash memóriával, az [arduino-cli](https://arduino.github.io/arduino-cli/) és az `esp8266:esp8266` 3.0.2 csomag. A betanított modell a repóban van (`firmware/morzsa/weights.h`), tanítani nem kell.

```bash
bash fordit.sh
esptool.py --port /dev/ttyUSB0 erase_flash
esptool.py --port /dev/ttyUSB0 write_flash 0x0 kimenet/firmware/morzsa.ino.bin
```

A törlés a panel eredeti programját is eltünteti. Ha meg akarod tartani, előbb mentsd le (`esptool.py read_flash 0 0x400000 mentes.bin`), és **a mentést ne oszd meg**: benne lehet a Wi-Fi-jelszavad.

### Első indítás

1. Csatlakozz a `Morzsa-beallitas` Wi-Fi-hez, jelszó: `morzsa8266`.
2. Nyisd meg a http://192.168.4.1/ oldalt, és add meg az otthoni, jelszóval védett, 2,4 GHz-es Wi-Fi adatait. Ezeket csak a panel tárolja.
3. Lépj vissza az otthoni Wi-Fi-re, és nyisd meg a http://morzsa.local/ címet. Ha a telefonod ezt nem ismeri, a panel IP-címét a routered listájában `morzsa` néven keresd.

Fix IP-címhez másold a `firmware/morzsa/helyi.pelda.h` fájlt `helyi.h` néven, és írd át.

> **Kipróbálva:** AI-Thinker Black Board T5 (ESP-13), fix IP-címmel. A routertől kapott cím és a `morzsa.local` név lefordul, de valódi panelen még nem próbáltuk.

A felületen nincs jelszó, a hálózatodon bárki kérdezhet. Az internet felé ne nyisd meg.

### AI-Thinker Black Board T5

- **Feltöltéshez:** a `GPIO_0` sorra jumper, a `WIFI_TX` és a `WIFI_RX` sorról a jumperek le. A 3,3 V-os soros átalakító földje a `WIFI_GND`, a TX lába a `WIFI_RX`, az RX lába a `WIFI_TX` sorra megy. Utána ki-be kapcsolás.
- **Működéshez:** a `GPIO_0` üres, a `WIFI_TX` és a `WIFI_RX` soron jumper.
- Válasz közben a panel három LED-je körbefut. Ezt a panel STC15 vezérlőchipje kapcsolja soros parancsokra. Más panelen ezek a parancsok csak a soros kimeneten jelennek meg.

## Saját témák tanítása

1. Írd be a kérdéseket és a választ a `temak_beszelgetes.py` vagy a `temak_tudas.py` fájlba.
2. Futtasd ezeket:

```bash
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python keszit.py      # összeállítás és ellenőrzés
.venv/bin/python tanit.py       # tanítás
.venv/bin/python exportal.py    # tömörítés, mérés, weights.h
.venv/bin/python -m pytest tesztek
bash fordit.sh
```

## Hogyan működik

A kérdés szavairól lekerül az ékezet, és mindegyikből az első 5 betű marad, így a „relé”, a „relét” és a „relének” egyformán felismerhető. A szavak súlyozott átlagából indul egy 192 elemű GRU háló, amely betűnként írja ki a választ, ékezetekkel. A súlyok a flash memóriában maradnak. Induláskor a chip három referenciaválasszal ellenőrzi magát.

Felület programoknak: `POST /api/kerdez` (`kerdes` mező), `GET /api/valasz?id=`, `GET /api/allapot`.

## Licenc

Apache License 2.0, lásd `LICENSE` és `NOTICE`. A lefordított program az ESP8266 Arduino csomagot és az Espressif SDK-t is tartalmazza, ezekre a saját licencük érvényes. Ezért a repóban csak forráskód van, lefordított program nincs.
