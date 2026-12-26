#pragma once
// Kétlépcsős frissítés, a főprogram fele. 1. lépés: a panel átindul a kis frissítőbe (firmware/frissito).
// 2. lépés: a frissítő fogadja és felírja az új főprogramot, majd visszaindítja.
#include "frissites_kozos.h"

// Az Arduino-mag magától elfogadná az új programot. Így csak a frissitesRendben() fogadja el:
// ha addig nem jut el, a következő induláskor a bootloader a frissítőt indítja.
extern "C" bool verifyRollbackLater() { return true; }

const char UPDATE_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="hu"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Morzsa frissítése</title><style>
:root{color-scheme:light dark}body{font:17px/1.5 system-ui,sans-serif;max-width:520px;margin:auto;padding:16px}button{font:inherit;padding:10px 18px}
</style></head><body><h1>Morzsa frissítése</h1><p>1. lépés: a panel átindul a frissítőbe. Morzsa addig nem válaszol. A 2. lépésben ott töltheted fel az új programot.</p>
<p>A mostani program: )HTML" __DATE__ " " __TIME__ R"HTML(</p><button id="k">Frissítő indítása</button> <a href="/">Mégse</a><p id="a" role="status"></p><script>
const k=document.getElementById("k"),a=document.getElementById("a"),var_=ms=>new Promise(r=>setTimeout(r,ms));
k.onclick=async()=>{k.disabled=true;a.textContent="Átindulás…";try{const r=await fetch("/frissites",{method:"POST",headers:{"X-Morzsa":"1"}});
if(!r.ok){a.textContent=(await r.json().catch(()=>({}))).hiba||"Nem sikerült.";k.disabled=false;return}}catch(e){}
for(let i=0;i<45;i++){await var_(2000);try{const r=await fetch("/api/frissito",{cache:"no-store",signal:AbortSignal.timeout(3000)});if((await r.json()).frissito){location.href="/";return}}catch(e){}}
a.textContent="A frissítő nem jelentkezett ezen a címen. Ha nem érte el az otthoni Wi-Fit, a Morzsa-frissito nevű Wi-Fin találod, a http://192.168.4.1/ címen."};
</script></body></html>)HTML";

void startUpdater() {
  if (!updateRequestOk()) { refuseUpdateRequest(); return; }
  // Ellenőrzi is a frissítő képét, és csak ép frissítőre vált át.
  if (!updaterPartition() || esp_ota_set_boot_partition(updaterPartition()) != ESP_OK) {
    updateError(500, "Nincs ép frissítő a panelen, egyszer kábellel kell feltölteni.");
    return;
  }
  updateJson(202, "{\"indul\":true}");
  restartAfterReply();
}
// A startHome() hívja, a többi server.on mellett.
void frissitesUtak() {
  collectUpdateHeaders();
  server.on("/frissites", HTTP_GET, []() { updatePage(UPDATE_PAGE); });
  server.on("/frissites", HTTP_POST, startUpdater);
  server.on("/api/frissito", HTTP_GET, []() { updateJson(200, "{\"frissito\":false}"); });
}
// A setup() végén hívandó, sikeres önellenőrzés után: innentől ez a program indul.
void frissitesRendben() { esp_ota_mark_app_valid_cancel_rollback(); }
