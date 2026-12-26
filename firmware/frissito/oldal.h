#pragma once
#include <pgmspace.h>
const char UPLOAD_PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="hu"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Morzsa frissítő</title><style>
:root{color-scheme:light dark}body{font:17px/1.5 system-ui,sans-serif;max-width:520px;margin:auto;padding:16px}button,input{font:inherit}button{padding:10px 18px}progress{width:100%}input{display:block;margin:16px 0;max-width:100%}
</style></head><body><h1>Morzsa frissítő</h1><p id="v" hidden><strong>A legutóbb feltöltött program nem indult el rendesen, ezért a panel visszatért ide.</strong></p>
<p>2. lépés: válaszd ki az új főprogramot (<code>morzsa.ino.bin</code>).</p>
<input type="file" id="f" accept=".bin" aria-label="Az új program fájlja"><button id="k">Feltöltés</button> <button id="m">Vissza Morzsához</button>
<p><progress id="p" max="1" value="0" hidden></progress></p><p id="a" role="status"></p><script>
const $=i=>document.getElementById(i),var_=ms=>new Promise(r=>setTimeout(r,ms)),ir=t=>$("a").textContent=t,tilt=b=>{$("k").disabled=$("m").disabled=b};
const allapot=async()=>(await fetch("/api/frissito",{cache:"no-store",signal:AbortSignal.timeout(3000)})).json();
const hiba=t=>{try{return JSON.parse(t).hiba}catch(e){}return "Nem sikerült."};
allapot().then(s=>{$("v").hidden=!s.visszaallt}).catch(()=>{});
async function varj(){ir("Újraindulás, ez fél perc is lehet…");await var_(3000);
for(let i=0;i<45;i++){try{const s=await allapot();if(!s.frissito){ir("Kész, Morzsa elindult.");location.href="/";return}
if(s.visszaallt){$("v").hidden=false;ir("Az új program nem indult el. Tölts fel egy másikat.");tilt(false);return}}catch(e){}await var_(2000)}
ir("Morzsa nem jelentkezett ezen a címen. Nézd meg, csatlakozott-e a Wi-Fire.");tilt(false)}
$("k").onclick=()=>{const f=$("f").files[0];if(!f){ir("Előbb válassz fájlt.");return}tilt(true);$("p").hidden=false;ir("Feltöltés… Ne kapcsold ki a panelt.");
const x=new XMLHttpRequest;x.open("POST","/feltoltes");x.setRequestHeader("X-Morzsa","1");x.setRequestHeader("Content-Type","application/octet-stream");
x.upload.onprogress=e=>{$("p").value=e.loaded/e.total};x.onload=()=>{$("p").hidden=true;if(x.status==200)varj();else{ir(hiba(x.responseText));tilt(false)}};
x.onerror=()=>{$("p").hidden=true;ir("Megszakadt a feltöltés. Próbáld újra.");tilt(false)};x.send(f)};
$("m").onclick=async()=>{tilt(true);try{const r=await fetch("/vissza",{method:"POST",headers:{"X-Morzsa":"1"}});if(!r.ok){ir(hiba(await r.text()));tilt(false);return}}catch(e){}varj()};
</script></body></html>)HTML";
