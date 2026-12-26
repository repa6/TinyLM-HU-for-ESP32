# TinyLM-HU for ESP32: Morzsa

Magyarul válaszoló, parányi nyelvi modell, amely **teljes egészében egy ESP32 chipen fut**. Nincs felhő, nincs API-kulcs. A panel felcsatlakozik az otthoni Wi-Fi-re, és böngészőből lehet vele beszélgetni.

*A tiny Hungarian neural language model running entirely on an ESP32, served as a chat page on your home Wi-Fi. Based on [TinyLM for ESP8266](https://github.com/srihariharanu/TinyLM-for-ESP8266) by Sri Hariharan U. Documentation is in Hungarian.*

![Beszélgetés Morzsával](kepek/morzsa-beszelgetes-v0.2.0.png)

## Számokban

| | |
|---|---|
| Paraméterek | 246 420 |
| A modell mérete | 265 068 bájt (int8) |
| Tanítóanyag | 70 téma, 1899 kérdés, témánként egy válasz |
| Próbakérdések, amelyek nem szerepeltek a tanításban | 99/106 jó (93%) |
| Független vizsga, csak az új szóösszetételek | 236/297 jó (79%), a v0.1.0 modellje 168/297 (57%) |
| Ugyanez egyszerű szóstatisztikával, neuronháló nélkül | 88%, illetve 71% |
| A lefordított program | 1,27 MB, benne a modellel |
| Egy válasz ideje | az eredeti ESP8266-on 3,1-4,7 másodperc, ESP32-n még nincs mérve |
| Tanítás Google Colabon, T4-es videokártyán | 104 másodperc |

## Mire ne számíts

- **Nem gondolkodik és nem tud számolni.** Felismeri a témát, és betűnként előállítja a hozzá tanult választ.
- Az ismeretlen kérdésre többnyire azt feleli, hogy nem tudja, de egy-egy ismerős szó félreviszi. A „hány lába van 4 kecskének?” kérdésre a chip lábairól beszél.
- Magáról még azt mondja, hogy ESP8266-on fut: ez a betanított válaszaiban van, csak új tanítással változik.
- Előzményekre nem emlékszik, minden kérdés új beszélgetés.
- A tanítóanyagot és a próbakérdéseket is AI (Claude Code) írta, ezért a mért pontosság valószínűleg jobb annál, amit élő beszélgetésben tapasztalsz. A 106 próbakérdés szerzője a tananyagot is ismerte, a független vizsgáé nem: ez magyarázza a két szám közti különbséget.

## Kipróbálás

Kell hozzá egy ESP32 legalább 4 MB flash memóriával, az [arduino-cli](https://arduino.github.io/arduino-cli/) és az `esp32:esp32` 3.3.9 csomag. A betanított modell a repóban van (`firmware/morzsa/weights.h`), tanítani nem kell.

```bash
arduino-cli core install esp32:esp32@3.3.9 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
bash fordit.sh
bash fordit-frissito.sh
esptool --port /dev/ttyUSB0 erase-flash
esptool --port /dev/ttyUSB0 write-flash 0x0 kimenet/morzsa-teljes.bin
```

A `morzsa-teljes.bin` a főprogramot és a Wi-Fis frissítőt is tartalmazza. Ez a teljes 4 MB-os flash képe, ezért a 0x0 címre kell írni. A törlés a panel eredeti programját és a mentett Wi-Fi-adatokat is eltünteti. Ha meg akarod tartani, előbb mentsd le (`esptool read-flash 0 0x400000 mentes.bin`), és **a mentést ne oszd meg**: benne lehet a Wi-Fi-jelszavad.

Ha a feltöltés nem indul el, tartsd nyomva a panel BOOT gombját, amíg az esptool csatlakozik. Más panelhez az `FQBN` változóval adhatsz meg másik beállítást, például ESP32-S3-hoz: `FQBN=esp32:esp32:esp32s3:PartitionScheme=huge_app bash fordit.sh`. Ilyenkor a `kimenet/firmware/morzsa.ino.merged.bin` fájlt írd a panelre. A Wi-Fis frissítő egyelőre csak a klasszikus ESP32-höz készült.

### Első indítás

1. Csatlakozz a `Morzsa-beallitas` Wi-Fi-hez, jelszó: `morzsa-esp32`.
2. Nyisd meg a http://192.168.4.1/ oldalt, és add meg az otthoni, jelszóval védett, 2,4 GHz-es Wi-Fi adatait. Ezeket csak a panel tárolja (az NVS nevű területen).
3. Lépj vissza az otthoni Wi-Fi-re, és nyisd meg a http://morzsa.local/ címet. Ha a telefonod ezt nem ismeri, a panel IP-címét a routered listájában `morzsa` néven keresd.

Fix IP-címhez másold a `firmware/morzsa/helyi.pelda.h` fájlt `helyi.h` néven, és írd át.

> **Mennyire kipróbált:** az ESP32-es program lefordul, és az Espressif emulátorában (QEMU) mind az 550 próba- és vizsgakérdésre betűre ugyanazt válaszolja, mint az eredeti számolás. Az emulátorban nincs Wi-Fi, ezért a hálózati részt valódi ESP32-n még ki kell próbálni.

A felületen nincs jelszó, a hálózatodon bárki kérdezhet. Az internet felé ne nyisd meg.

### LED

Válasz közben villog a panel LED-je. Alapból a GPIO 2 lábat használja, ez a legtöbb ESP32 DevKit panelen jó. Másik lábhoz írd át a `MORZSA_LED` értékét a `helyi.h` fájlban, a `-1` kikapcsolja.

## Frissítés Wi-Fin, két lépésben

Az ESPEasy kétlépcsős frissítésének mintájára a panelen egy kis frissítőprogram is van a főprogram mellett. Így a főprogram (benne a modellel) 2,8 MB lehet, két teljes példányhoz csak 1,9 MB jutna.

1. Fordítsd le az új programot: `bash fordit.sh`.
2. Nyisd meg a http://morzsa.local/frissites oldalt, és indítsd el a frissítőt. A panel átindul, és ugyanazon a címen a feltöltő oldal jelenik meg.
3. Válaszd ki a `kimenet/firmware/morzsa.ino.bin` fájlt. A feltöltés után magától visszaindul Morzsa.

Ugyanez parancssorból: `bash frissit.sh` vagy `bash frissit.sh 192.168.1.50`.

- **Először kábel kell:** a frissítő a fenti `morzsa-teljes.bin` fájllal kerül a panelre. Magát a frissítőt Wi-Fin nem lehet cserélni.
- **Félbeszakadt feltöltés vagy sérült fájl után** a frissítő indul el, és újra próbálhatod.
- **Ha az új program összeomlik** vagy nem jut túl az önellenőrzésen, a következő induláskor a frissítő jön vissza.
- **A Wi-Fi-adatok megmaradnak.** Ha a frissítő nem éri el az otthoni Wi-Fit, `Morzsa-frissito` néven nyit sajátot (jelszó: `morzsa-esp32`), a feltöltő oldal ekkor a http://192.168.4.1/ címen van.
- **Meggondoltad magad?** A „Vissza Morzsához” gomb feltöltés nélkül visszaindítja a főprogramot, 10 perc tétlenség után ez magától is megtörténik.
- **Jelszó:** alapból a hálózatodon bárki tölthet fel programot. Ha ezt nem szeretnéd, állítsd be a `MORZSA_FRISSITO_JELSZO` értékét a `helyi.h` fájlban még az első kábeles feltöltés előtt. A felhasználónév `morzsa`.

> **Mennyire kipróbált:** mindkét lépés, a félbeszakadt feltöltés, a sérült és az összeomló program is végigment az Espressif emulátorában (QEMU), emulált vezetékes hálózaton. A Wi-Fis részt valódi ESP32-n még ki kell próbálni. A kiosztás 4 MB-os klasszikus ESP32-höz készült.

## Saját témák tanítása

1. Írd be a kérdéseket és a választ a `temak_beszelgetes.py` vagy a `temak_tudas.py` fájlba. Meglévő témához a `temak_bovites.py` fájlban adhatsz további kérdéseket.
2. Futtasd ezeket:

```bash
python3 -m venv .venv && .venv/bin/pip install -r requirements.txt
.venv/bin/python keszit.py      # összeállítás és ellenőrzés
.venv/bin/python tanit.py       # tanítás
.venv/bin/python exportal.py    # tömörítés, mérés, weights.h
.venv/bin/python -m pytest tesztek
bash fordit.sh
```

Videokártyával a tanítás néhány perc, egy Raspberry Pi 5-ön becslés szerint nagyjából két óra (a `--lepes` kapcsolóval rövidíthető).

### Hogyan választottuk ki a beállításokat

A próbakérdéseket nem használtuk a válogatáshoz. Az eredeti 938 tanítókérdésből félretettünk 100-at, minden témából legalább egyet, és 82 tanítást mértünk rajtuk, beállításonként 4-8 futás átlagával:

- **Az eredeti tananyagon semmilyen beállítás nem segített:** hat beállítás átlaga 72,0 és 73,2 között maradt, miközben egy-egy futás 69 és 75 között szórt.
- **961 új tanítókérdés viszont igen:** ugyanazokkal a beállításokkal 79,2, hosszabb tanítással és nagyobb kötegekkel 82-85.

A végleges modell egyetlen futás a teljes tananyagon, előre rögzített kiindulóponttal. A próbakérdéseket és a független vizsgát ezen futtattuk le. A korábbi modellek hibáit az új tanítókérdések írója ismerte a 106 próbakérdésen, a független vizsgát viszont nem látta.

## Hogyan működik

A kérdés szavairól lekerül az ékezet, és mindegyikből az első 5 betű marad, így a „relé”, a „relét” és a „relének” egyformán felismerhető. A szavak súlyozott átlagából indul egy 192 elemű GRU háló, amely betűnként írja ki a választ, ékezetekkel. A súlyok a flash memóriában maradnak. Induláskor a chip három referenciaválasszal ellenőrzi magát.

Felület programoknak: `POST /api/kerdez` (`kerdes` mező), `GET /api/valasz?id=`, `GET /api/allapot`.

## Licenc

Apache License 2.0, lásd `LICENSE` és `NOTICE`. A lefordított program az ESP32 Arduino csomagot és az ESP-IDF-et is tartalmazza, ezekre a saját licencük érvényes. Ezért a repóban csak forráskód van, lefordított program nincs.
