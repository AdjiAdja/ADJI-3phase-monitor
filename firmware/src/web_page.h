#pragma once
#include <pgmspace.h>
static const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="id"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Fieldline PM3-150</title><style>
:root{color-scheme:light dark;--b:light-dark(#fff,#0d0d0d);--f:light-dark(#0d0d0d,#f3f3f1);--s:light-dark(#5b5b58,#a8a8a3);--l:light-dark(#d5d5d1,#333);--r:light-dark(#b3261e,#ff8a7d)}
*{box-sizing:border-box}body{margin:0 auto;max-width:980px;padding:20px 16px 48px;background:var(--b);color:var(--f);font:16px/1.5 system-ui,sans-serif}
h1{font-size:24px;margin:0}h2{font-size:18px;margin:36px 0 8px}#st{color:var(--s);margin:2px 0 20px}
#ph{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:24px}section{border-top:3px solid var(--f);padding-top:10px}
section.al{border-color:var(--r)}section b{font-size:34px;line-height:1.1;font-variant-numeric:tabular-nums}section p{margin:4px 0;color:var(--s);font-variant-numeric:tabular-nums}.w{color:var(--r)!important;font-weight:600}
form{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:12px;align-items:end}label{font-size:14px;color:var(--s);display:grid;gap:4px}
input,select,button{font:inherit;min-height:44px;padding:8px 10px;border:1px solid var(--l);border-radius:4px;background:transparent;color:var(--f);width:100%}select{background:var(--b)}button{background:var(--f);color:var(--b);cursor:pointer}small{color:var(--s)}#msg{min-height:24px;margin:12px 0}
</style></head><body><h1>Fieldline PM3-150</h1><div id="st">Memuat…</div><div id="ph"></div>
<h2>Pengaturan</h2><form id="cfg">
<label>WiFi SSID<input name="ssid" maxlength="32"></label><label>Password WiFi<input name="wpass" type="password" maxlength="63" placeholder="kosong = tidak diubah" autocomplete="new-password"></label>
<label>ID alat (a-z, 0-9, -)<input name="id" maxlength="24"></label><label>Alamat broker MQTT<input name="host" maxlength="63"></label><label>Port MQTT<input name="port" type="number" min="1" max="65535"></label>
<label>User MQTT<input name="muser" maxlength="32"></label><label>Password MQTT<input name="mpass" type="password" maxlength="63" placeholder="kosong = tidak diubah" autocomplete="new-password"></label>
<label>Faktor CT<input name="ct" type="number" step="any"></label><label>Batas bawah (V)<input name="vmin" type="number" step="any"></label><label>Batas atas (V)<input name="vmax" type="number" step="any"></label><label>Batas arus (A)<input name="imax" type="number" step="any"></label>
<button>Simpan dan mulai ulang</button></form>
<h2>Alamat PZEM</h2><small>Hanya satu PZEM boleh tersambung saat alamat diubah.</small>
<form id="adr"><label>Alamat baru<select name="addr"><option value="1">1 (L1)</option><option value="2">2 (L2)</option><option value="3">3 (L3)</option></select></label><button>Atur alamat</button></form>
<div id="msg" role="status"></div><script>
const $=i=>document.getElementById(i);let tok='';const AL=[[1,'Tidak merespons: fasa padam atau kabel data lepas'],[2,'Tegangan rendah'],[4,'Tegangan tinggi'],[8,'Arus melebihi batas']];
const el=(t,x,c)=>{const e=document.createElement(t);e.textContent=x;if(c)e.className=c;return e};const n=(v,d)=>v==null?'-':v.toFixed(d);
async function live(){try{const r=await fetch('/api/live'),d=await r.json();$('st').textContent=`${d.id} · WiFi ${d.rssi} dBm · MQTT ${d.mqtt?'tersambung':'terputus'} · firmware ${d.fw}`;
const o=d.phases.map(p=>{const s=document.createElement('section');if(p.alarm)s.className='al';s.append(el('div',p.name),el('b',n(p.p==null?null:p.p/1000,2)+' kW'),el('p',`${n(p.v,1)} V · ${n(p.i,2)} A`),el('p',`PF ${n(p.pf,2)} · ${n(p.f,1)} Hz`),el('p',n(p.e,2)+' kWh'));AL.forEach(([b,t])=>{if(p.alarm&b)s.append(el('p',t,'w'))});return s});
const t=document.createElement('section');t.append(el('div','Total'),el('b',n(d.total.p/1000,2)+' kW'),el('p',n(d.total.e,2)+' kWh'),el('p',`${d.total.phases} dari 3 fasa terbaca`));$('ph').replaceChildren(...o,t)}catch(e){$('st').textContent='Alat tidak merespons'}}
async function cfg(){const c=await(await fetch('/api/config')).json();tok=c.token;for(const k in c)if($('cfg')[k])$('cfg')[k].value=c[k]}
const post=(f,u)=>async e=>{e.preventDefault();$('msg').textContent='Mengirim…';try{const r=await fetch(u,{method:'POST',headers:{'X-Token':tok},body:new URLSearchParams(new FormData(f))});$('msg').textContent=await r.text()}catch(x){$('msg').textContent='Gagal mengirim'}};
$('cfg').onsubmit=post($('cfg'),'/api/config');$('adr').onsubmit=post($('adr'),'/api/address');cfg();live();setInterval(live,2000);
</script></body></html>)HTML";
