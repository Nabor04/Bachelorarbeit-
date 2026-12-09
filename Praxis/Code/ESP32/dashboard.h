#pragma once
#include <Arduino.h>
const char DASHBOARD_HTML[] PROGMEM = R"DASHBOARD(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="color-scheme" content="dark"><title>Sensorbox · Lokaler Monitor</title>
<style>
:root{font-family:Inter,ui-sans-serif,system-ui,sans-serif;color:#e9f0f6;background:#0b1119;font-synthesis:none;--muted:#91a3b6;--line:#263442;--mint:#66edcc}*{box-sizing:border-box}body{margin:0}main{max-width:1220px;margin:auto;padding:32px 28px 44px}header{display:flex;align-items:center;justify-content:space-between;gap:20px;padding-bottom:26px;border-bottom:1px solid var(--line)}.brand{font-weight:750;letter-spacing:.06em;font-size:15px}.brand span{color:var(--mint)}.badge{font-size:12px;border:1px solid var(--line);border-radius:24px;padding:8px 12px;color:var(--muted)}.badge.live{color:var(--mint)}.badge.live:before{content:'●';margin-right:7px}h1{font-size:clamp(29px,4vw,42px);letter-spacing:-.04em;margin:30px 0 8px}p{color:var(--muted);line-height:1.6;margin:0}.intro{display:flex;justify-content:space-between;align-items:end;margin-bottom:26px;gap:20px}.eyebrow{font-size:11px;letter-spacing:.18em;color:var(--mint);text-transform:uppercase;margin-top:30px}.intro h1{margin-top:10px}.meta{font-size:12px;text-align:right;line-height:1.8;color:var(--muted)}.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:14px}.card{background:linear-gradient(145deg,#15212e,#101923);border:1px solid var(--line);border-radius:16px;padding:20px;min-height:163px;position:relative}.card.selected{border-color:var(--mint)}.card h2{font-size:13px;color:#bbc9d5;margin:0 0 18px;font-weight:500}.value{font-size:31px;font-weight:650;letter-spacing:-.035em;font-variant-numeric:tabular-nums}.unit{font-size:13px;color:var(--muted);margin-left:6px;font-weight:400;letter-spacing:0}.detail{font-size:11px;margin-top:10px;color:var(--muted);line-height:1.5}.card:first-child .value{color:var(--mint)}.panel{margin-top:22px;background:#101923;border:1px solid var(--line);border-radius:18px;padding:24px}.panel-head{display:flex;justify-content:space-between;align-items:center;gap:16px;flex-wrap:wrap}h2{font-size:17px;margin:0 0 6px}.controls{display:flex;gap:10px;flex-wrap:wrap}button,select{font:inherit;font-size:12px;color:#dfebf4;border:1px solid #3c4e60;background:#182635;border-radius:8px;padding:10px;cursor:pointer}button:hover,select:hover{border-color:var(--mint)}button:focus-visible,select:focus-visible{outline:2px solid var(--mint);outline-offset:3px}.plot{position:relative;min-height:260px;margin-top:18px}svg{display:block;width:100%;height:260px}.empty{position:absolute;inset:0;display:grid;place-items:center;color:var(--muted);font-size:13px;pointer-events:none}.chart-meta{display:flex;justify-content:space-between;color:var(--muted);font-size:11px;gap:10px}.footer{display:grid;grid-template-columns:1fr 1fr;gap:18px;margin-top:22px}.note{border-left:2px solid #375b6b;padding-left:14px;font-size:12px;line-height:1.65;color:var(--muted)}.note strong{color:#c9d7e3;font-weight:500}.error{color:#ffca89}.demo{padding:12px;background:#48351d;color:#ffe4ac;border-radius:8px;margin-top:20px}.hidden{display:none}footer{font-size:11px;color:var(--muted);display:flex;justify-content:space-between;gap:16px;margin-top:30px;border-top:1px solid var(--line);padding-top:18px}@media(max-width:900px){.grid{grid-template-columns:repeat(2,1fr)}}@media(max-width:520px){main{padding:20px 16px}.intro{display:block}.meta{text-align:left;margin-top:14px}.card{padding:15px;min-height:150px}.value{font-size:27px}.panel{padding:16px}.footer{grid-template-columns:1fr}.badge{font-size:11px}footer{flex-direction:column}}
</style></head><body><main>
<header><div class="brand"><span>◈</span> SENSORBOX <span style="font-weight:400;color:#91a3b6">/ LAB</span></div><div id="connection" class="badge" role="status" aria-live="polite">Verbindung wird aufgebaut</div></header>
<div id="demo" class="demo hidden">VORSCHAU · Simulierte Beispieldaten, keine Hardwaremessung.</div>
<section class="intro"><div><div class="eyebrow">Bachelorarbeit · Maschinenmonitoring</div><h1>Die Maschine im Blick.</h1><p>Lokale Messwerte. Direkt von deiner Sensorbox.</p></div><div class="meta"><div id="address">ESP32-C6 · Lokales Netzwerk</div><div id="updated">Noch keine Messwerte</div></div></section>
<section id="cards" class="grid" aria-label="Aktuelle Sensorwerte"></section>
<section class="panel"><div class="panel-head"><div><h2>Messverlauf</h2><p style="font-size:12px">Letzte 10 Minuten in diesem Browser · Aktualisierung jede Sekunde</p></div><div class="controls"><select id="metric" aria-label="Messgröße für Diagramm"></select><button id="export" type="button">CSV exportieren ↓</button></div></div><div class="plot"><svg id="chart" viewBox="0 0 1000 260" role="img" aria-label="Verlauf der ausgewählten Messgröße"></svg><div id="empty" class="empty">Warte auf Messwerte …</div></div><div class="chart-meta"><span id="range">—</span><span id="samples">0 Messpunkte</span></div></section>
<div class="footer"><div class="note"><strong>Messwerte richtig lesen</strong><br>Temperatur: externer DS18B20. Gas: Rohwiderstand, kein Luftqualitätsindex. Geräusch: unbewerteter digitaler Pegel in dBFS, kein kalibrierter Schalldruckpegel.</div><div class="note"><strong>Vibration & Akku</strong><br>Vibration: RMS der drei Achsen nach Abzug ihres jeweiligen Mittelwerts pro Zeitfenster. Akku: gemessene Spannung; daraus wird kein genauer Ladezustand abgeleitet.</div></div>
<footer><span>FIREBEETLE 2 · ESP32-C6 · OHNE CLOUD</span><span id="runtime">Werte mit — sind nicht verfügbar.</span></footer>
</main><script>
'use strict';
const defs=[
 ['temperature_c','Maschinentemperatur','°C','DS18B20 · externer Fühler','temperature',3000],
 ['vibration_rms_ms2','Vibration · RMS','m/s²','ADXL345 · Mittelwert abgezogen','acceleration',2500],
 ['sound_dbfs','Geräuschpegel','dBFS','INMP441 · unkalibriert','sound',2500],
 ['battery_v','Akkuspannung','V','GPIO0 · Spannungsteiler 2:1','battery',3000],
 ['humidity_pct','Luftfeuchtigkeit','% rF','BME688 · relative Feuchte','environment',5000],
 ['pressure_hpa','Luftdruck','hPa','BME688 · absolut, nicht meereshöhenkorrigiert','environment',5000],
 ['gas_kohm','Gaswiderstand','kΩ','BME688 · Heizung 320 °C / 150 ms','environment',5000],
 ['az_ms2','Beschleunigung · Z','m/s²','ADXL345 · inklusive Schwerkraft','acceleration',2500]
];
const $=id=>document.getElementById(id),history=[];
const demo=new URLSearchParams(location.search).get('demo')==='1';
let lastUptime=null,lastReceived=0;
for(const [key,label,unit,detail] of defs){
 const card=document.createElement('article');card.className='card';card.id='card-'+key;
 const title=document.createElement('h2');title.textContent=label;card.append(title);
 const row=document.createElement('div'),value=document.createElement('span'),u=document.createElement('span');
 value.className='value';value.id=key;value.textContent='—';u.className='unit';u.textContent=unit;row.append(value,u);card.append(row);
 const note=document.createElement('div');note.className='detail';note.id='detail-'+key;note.textContent=detail;card.append(note);$('cards').append(card);
 const option=document.createElement('option');option.value=key;option.textContent=label+' · '+unit;$('metric').append(option);
}
const fmt=(v,n=1)=>Number.isFinite(v)?v.toLocaleString('de-DE',{minimumFractionDigits:n,maximumFractionDigits:n}):'—';
function fresh(d,def){const age=d.age_ms?.[def[4]];return Number.isFinite(age)&&age<=def[5]&&Number.isFinite(d[def[0]]);}
function display(d){
 for(const def of defs){const [key,,,detail]=def;const valid=fresh(d,def);$(key).textContent=valid?fmt(d[key],key==='battery_v'?2:1):'—';$('detail-'+key).textContent=valid?detail:'Keine aktuellen Daten · '+detail;}
 $('address').textContent=`${d.ip} · WLAN ${fmt(d.rssi_dbm,0)} dBm`;
 $('updated').textContent='Aktualisiert '+new Date().toLocaleTimeString('de-DE');
 $('runtime').textContent=`Laufzeit ${Math.floor(d.uptime_ms/60000)} min · Achsen X / Y: ${fmt(d.ax_ms2)} / ${fmt(d.ay_ms2)} m/s²`;
 if(d.audio_clipped_samples>0)$('detail-sound_dbfs').textContent='Übersteuerung erkannt · '+d.audio_clipped_samples+' Samples';
}
function plot(){
 const key=$('metric').value,def=defs.find(x=>x[0]===key),svg=$('chart');
 for(const d of defs)$('card-'+d[0]).classList.toggle('selected',d[0]===key);
 const now=Date.now(),rows=history.filter(x=>x.time>=now-600000),valid=rows.filter(x=>Number.isFinite(x[key]));
 $('samples').textContent=valid.length+' Messpunkte';$('empty').classList.toggle('hidden',valid.length>0);
 svg.replaceChildren();if(!valid.length){$('range').textContent='—';return;}
 const ns='http://www.w3.org/2000/svg';
 function add(tag,attrs,text){const e=document.createElementNS(ns,tag);for(const [k,v] of Object.entries(attrs))e.setAttribute(k,v);if(text!==undefined)e.textContent=text;svg.append(e);return e;}
 let lo=Math.min(...valid.map(x=>x[key])),hi=Math.max(...valid.map(x=>x[key]));
 const pad=Math.max((hi-lo)*.15,.1);lo-=pad;hi+=pad;
 const end=rows.at(-1).time,start=Math.min(rows[0].time,end-60000);
 const x=t=>68+(t-start)/(end-start)*908,y=v=>224-(v-lo)/(hi-lo)*200;
 for(let i=0;i<=4;i++){const yy=24+i*50;add('line',{x1:68,y1:yy,x2:976,y2:yy,stroke:'#263442','stroke-dasharray':'3 6'});add('text',{x:58,y:yy+4,fill:'#91a3b6','font-size':11,'text-anchor':'end'},fmt(hi-(hi-lo)*i/4));}
 let path='',previous=0;
 for(const r of rows){if(!Number.isFinite(r[key])){previous=0;continue;}path+=(previous&&r.time-previous<4000?' L':' M')+x(r.time).toFixed(1)+' '+y(r[key]).toFixed(1);previous=r.time;}
 add('path',{d:path,fill:'none',stroke:'#66edcc','stroke-width':2.5,'stroke-linecap':'round','stroke-linejoin':'round'});
 const last=valid.at(-1);add('circle',{cx:x(last.time),cy:y(last[key]),r:4,fill:'#66edcc'});
 for(const [t,anchor] of [[start,'start'],[end,'end']])add('text',{x:x(t),y:250,fill:'#91a3b6','font-size':11,'text-anchor':anchor},new Date(t).toLocaleTimeString('de-DE'));
 $('range').textContent=`${def[1]} · ${def[2]}`;
}
function demoData(){const t=Date.now()/1000;return{ip:'Demo',uptime_ms:t*1000%600000,rssi_dbm:-48,temperature_c:36+Math.sin(t/20)*2,vibration_rms_ms2:.7+.2*Math.sin(t/3),sound_dbfs:-34+Math.sin(t/7)*4,battery_v:3.96,humidity_pct:47+Math.sin(t/30),pressure_hpa:1012.4,gas_kohm:122+8*Math.sin(t/25),ax_ms2:.1,ay_ms2:.2,az_ms2:9.79,age_ms:{temperature:0,acceleration:0,sound:0,battery:0,environment:0}};}
async function poll(){
 try{
  let d;if(demo)d=demoData();else{const response=await fetch('/api/sensors',{cache:'no-store',signal:AbortSignal.timeout(4000)});if(!response.ok)throw Error('HTTP '+response.status);d=await response.json();}
  if(!Number.isFinite(d.uptime_ms)||!d.age_ms)throw Error('Ungültige Sensordaten');
  if(lastUptime!==null&&d.uptime_ms<lastUptime){history.length=0;}
  lastUptime=d.uptime_ms;lastReceived=Date.now();display(d);
  const row={time:lastReceived};for(const def of defs)row[def[0]]=fresh(d,def)?d[def[0]]:null;
  for(const key of ['ax_ms2','ay_ms2'])row[key]=Number.isFinite(d[key])&&d.age_ms.acceleration<2500?d[key]:null;
  history.push(row);while(history.length&&history[0].time<lastReceived-600000)history.shift();
  $('connection').textContent=demo?'Simulierte Vorschau':'Live verbunden';$('connection').className='badge live';
 }catch(e){
  $('connection').textContent='Offline · Verbindung wird erneut versucht';$('connection').className='badge error';
  for(const def of defs){$(def[0]).textContent='—';$('detail-'+def[0]).textContent='Verbindung unterbrochen';}
  const gap={time:Date.now()};for(const def of defs)gap[def[0]]=null;history.push(gap);
  while(history.length>610)history.shift();
  $('updated').textContent=lastReceived?'Letzte Verbindung '+new Date(lastReceived).toLocaleTimeString('de-DE'):'ESP im gleichen WLAN über seine IP öffnen.';
 }
 plot();setTimeout(poll,1000);
}
$('metric').addEventListener('change',plot);
$('export').addEventListener('click',()=>{
 const keys=[...defs.map(x=>x[0]),'ax_ms2','ay_ms2'];
 const lines=[['timestamp_iso',...keys].join(';'),...history.map(r=>[new Date(r.time).toISOString(),...keys.map(k=>Number.isFinite(r[k])?String(r[k]):'')].join(';'))];
 const url=URL.createObjectURL(new Blob(['\uFEFF'+lines.join('\r\n')],{type:'text/csv;charset=utf-8'})),a=document.createElement('a');a.href=url;a.download=(demo?'DEMO-':'')+'sensorbox-'+new Date().toISOString().replace(/[:.]/g,'-')+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
});
if(demo)$('demo').classList.remove('hidden');poll();
</script></body></html>
)DASHBOARD";
