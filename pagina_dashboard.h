/*
  Página do dashboard (HTML + CSS + JS) guardada na flash do ESP (PROGMEM).

  IMPORTANTE: este arquivo é um .h de propósito! O pré-processador do
  Arduino IDE (que insere protótipos de função no .ino) se confunde com
  strings cruas R"HTML(...)" que contêm código JavaScript, e quebra a
  compilação. Arquivos .h não passam por esse pré-processamento.
  Para editar o visual do painel, edite aqui.
*/
#ifndef PAGINA_DASHBOARD_H
#define PAGINA_DASHBOARD_H

#include <Arduino.h>

const char PAGINA_DASHBOARD[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-BR"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Estação Meteorológica · Mini Dashboard</title>
<link rel="icon" href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><text y='.9em' font-size='90'>⛅</text></svg>">
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,'Segoe UI',Roboto,sans-serif;color:#e2e8f0;min-height:100vh;background:#0a1120;
 background-image:radial-gradient(900px 500px at 12% -10%,rgba(251,146,60,.09),transparent 60%),
 radial-gradient(900px 520px at 88% 112%,rgba(56,189,248,.09),transparent 60%),
 radial-gradient(760px 420px at 55% 45%,rgba(139,92,246,.07),transparent 60%)}
header{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:14px 22px;flex-wrap:wrap;
 background:rgba(10,17,32,.82);border-bottom:1px solid rgba(148,163,184,.12);backdrop-filter:blur(8px);position:sticky;top:0;z-index:5}
.brand{font-weight:700;letter-spacing:.07em;font-size:15px}
.brand small{color:#94a3b8;font-weight:600}
.live{display:flex;align-items:center;gap:8px;font-size:11px;letter-spacing:.13em;color:#94a3b8}
.dot{width:9px;height:9px;border-radius:50%;background:#22c55e;box-shadow:0 0 9px #22c55e;animation:pulse 2s infinite}
.dot.off{background:#ef4444;box-shadow:0 0 9px #ef4444}
@keyframes pulse{50%{opacity:.35}}
.banner{max-width:1400px;margin:14px auto 0;padding:12px 18px;border-radius:12px;background:rgba(127,29,29,.35);
 border:1px solid rgba(248,113,113,.4);color:#fecaca;font-size:14px}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:18px;padding:26px 22px 10px;max-width:1400px;margin:0 auto}
@media(max-width:1100px){.grid{grid-template-columns:repeat(2,1fr)}}
@media(max-width:620px){.grid{grid-template-columns:1fr}}
.card{--acc:#38bdf8;--glow:rgba(56,189,248,.25);position:relative;border-radius:18px;padding:18px 18px 14px;
 background:linear-gradient(160deg,rgba(30,41,59,.72),rgba(15,23,42,.88));border:1px solid var(--glow);
 box-shadow:0 0 28px var(--glow),inset 0 0 46px rgba(2,6,23,.45);backdrop-filter:blur(8px)}
.card.temp{--acc:#fb923c;--glow:rgba(251,146,60,.30)}
.card.umid{--acc:#22d3ee;--glow:rgba(34,211,238,.30)}
.card.press{--acc:#a78bfa;--glow:rgba(167,139,250,.30)}
.card.prev{--acc:#34d399;--glow:rgba(52,211,153,.30)}
.head{display:flex;align-items:center;gap:9px;font-weight:700;font-size:15px}
.head .ico{font-size:19px;filter:drop-shadow(0 0 7px var(--glow))}
.head small{display:block;color:#94a3b8;font-weight:500;font-size:11px;margin-top:2px}
.gwrap{position:relative;width:min(215px,82%);margin:12px auto 2px}
.gwrap svg{width:100%;display:block}
.center{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:8px}
.value{font-size:34px;font-weight:800;color:var(--acc);text-shadow:0 0 20px var(--glow);white-space:nowrap}
.value small{font-size:19px;font-weight:700}
.value.sm{font-size:27px}
.pill{font-size:11px;color:#cbd5e1;background:rgba(148,163,184,.12);border:1px solid rgba(148,163,184,.28);
 padding:4px 11px;border-radius:999px;white-space:nowrap}
.track{fill:none;stroke:rgba(148,163,184,.15);stroke-width:11;stroke-linecap:round}
.val{fill:none;stroke-width:11;stroke-linecap:round;transition:stroke-dasharray .9s ease;filter:drop-shadow(0 0 5px var(--glow))}
#needle{transition:transform .9s ease;transform-origin:100px 100px}
.spark{margin-top:12px}
.spark svg{width:100%;display:block}
.xlabels{display:flex;justify-content:space-between;color:#64748b;font-size:11px;padding:3px 6px 0}
.nodata{fill:#64748b;font-size:12px;text-anchor:middle}
.note{color:#64748b;font-size:11px;text-align:center;margin-top:8px}
.ficon{font-size:62px;text-align:center;margin:14px 0 6px;filter:drop-shadow(0 6px 16px var(--glow))}
.ftitle{font-size:20px;font-weight:800;color:var(--acc);text-align:center;text-shadow:0 0 16px var(--glow);min-height:26px}
.fpill{display:block;width:fit-content;margin:10px auto 14px;border-color:rgba(52,211,153,.4);color:#a7f3d0}
.frow{font-size:13px;color:#cbd5e1;margin:7px 2px;line-height:1.45}
.frow b{color:#e2e8f0}
.chips{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin:12px 0 4px}
.chip{background:rgba(148,163,184,.09);border:1px solid rgba(148,163,184,.2);border-radius:10px;padding:8px 6px;text-align:center}
.chip span{display:block;font-size:10px;color:#94a3b8;margin-bottom:3px}
.chip b{font-size:13px;color:#e2e8f0}
.fsub{font-size:12px;font-weight:700;color:#94a3b8;margin-top:12px}
footer{max-width:1400px;margin:0 auto;padding:8px 22px 26px;display:flex;justify-content:space-between;align-items:center;gap:14px;flex-wrap:wrap}
.stats{display:flex;gap:8px;flex-wrap:wrap}
.stat{font-size:12px;color:#94a3b8;background:rgba(148,163,184,.08);border:1px solid rgba(148,163,184,.16);padding:6px 11px;border-radius:999px}
.stat b{color:#cbd5e1;font-weight:600}
.actions{display:flex;gap:8px;flex-wrap:wrap}
.btn{font-size:13px;font-weight:600;color:#fff;background:#0ea5e9;padding:8px 15px;border-radius:9px;text-decoration:none}
.btn.ghost{background:rgba(51,65,85,.8)}
.btn.danger{background:rgba(153,27,27,.85)}
.btn:hover{filter:brightness(1.15)}
</style></head><body>
<header>
 <div class="brand">⛅ ESTAÇÃO METEOROLÓGICA <small>· MINI DASHBOARD</small></div>
 <div class="live"><span class="dot" id="dot"></span><span id="liveTxt">AO VIVO · MONITORAMENTO EM TEMPO REAL</span></div>
</header>
<div class="banner" id="erro" hidden>⚠️ Sensor BME280 não encontrado — confira VCC no 3.3V (nunca 5V), SDA no D2 e SCL no D1.</div>
<main class="grid">
 <section class="card temp">
  <div class="head"><span class="ico">🌡️</span>Temperatura</div>
  <div class="gwrap"><svg id="gTemp" viewBox="0 0 200 200"></svg>
   <div class="center"><div class="value" id="vTemp">--</div><div class="pill" id="pTemp">aguardando…</div></div></div>
  <div class="spark"><svg id="sTemp" viewBox="0 0 260 84"></svg><div class="xlabels" id="xTemp"></div></div>
 </section>
 <section class="card umid">
  <div class="head"><span class="ico">💧</span>Umidade do Ar</div>
  <div class="gwrap"><svg id="gUmid" viewBox="0 0 200 200"></svg>
   <div class="center"><div class="value" id="vUmid">--</div><div class="pill" id="pUmid">aguardando…</div></div></div>
  <div class="spark"><svg id="sUmid" viewBox="0 0 260 84"></svg><div class="xlabels" id="xUmid"></div></div>
 </section>
 <section class="card press">
  <div class="head"><span class="ico">🧭</span>Pressão Barométrica</div>
  <div class="gwrap"><svg id="dialPress" viewBox="0 0 200 200"></svg>
   <div class="center"><div class="value sm" id="vPress">--</div><div class="pill" id="pPress">aguardando…</div></div></div>
  <div class="spark"><svg id="sPress" viewBox="0 0 260 84"></svg><div class="xlabels" id="xPress"></div></div>
  <div class="note" id="nMar">nível do mar: -- hPa</div>
 </section>
 <section class="card prev">
  <div class="head"><span class="ico">🌦️</span><div>Previsão do Tempo<small>Baseada nos sensores</small></div></div>
  <div class="ficon" id="fIcon">⏳</div>
  <div class="ftitle" id="fTitle">Coletando dados…</div>
  <div class="pill fpill" id="fRain">Chance de chuva: --</div>
  <div class="frow"><b>Tendência:</b> <span id="fTrend">--</span></div>
  <div class="frow"><b>Próximas horas:</b> <span id="fDesc">--</span></div>
  <div class="chips">
   <div class="chip"><span>💧 Orvalho</span><b id="cDew">--</b></div>
   <div class="chip"><span>📉 Δ 30 min</span><b id="cDelta">--</b></div>
   <div class="chip"><span>⛰️ Altitude</span><b id="cAlt">--</b></div>
  </div>
  <div class="fsub">Umidade · últimas 24 h</div>
  <div class="spark"><svg id="sPrev" viewBox="0 0 260 70"></svg><div class="xlabels" id="xPrev"></div></div>
 </section>
</main>
<footer>
 <div class="stats">
  <span class="stat">📶 <b id="stWifi">--</b></span>
  <span class="stat">🌐 <b id="stIp">--</b></span>
  <span class="stat">⏱️ <b id="stUp">--</b></span>
  <span class="stat">💾 <b id="stCsv">--</b> linhas CSV</span>
  <span class="stat">🕒 <b id="stHora">--</b></span>
 </div>
 <div class="actions">
  <a class="btn" href="/dados.csv">⬇️ Baixar CSV</a>
  <a class="btn ghost" href="/api">JSON</a>
  <a class="btn danger" href="/limpar" onclick="return confirm('Apagar o CSV gravado no ESP e recomeçar do zero? Baixe antes se quiser guardar os dados.')">🗑️ Limpar CSV</a>
 </div>
</footer>
<script>
const $=id=>document.getElementById(id);
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
function polar(cx,cy,r,deg){const a=(deg-90)*Math.PI/180;return[cx+r*Math.cos(a),cy+r*Math.sin(a)];}
function arc(cx,cy,r,a0,a1){const[x0,y0]=polar(cx,cy,r,a0),[x1,y1]=polar(cx,cy,r,a1);
 return `M ${x0.toFixed(2)} ${y0.toFixed(2)} A ${r} ${r} 0 ${a1-a0>180?1:0} 1 ${x1.toFixed(2)} ${y1.toFixed(2)}`;}
function buildGauge(id,c1,c2){$(id).innerHTML=
 `<defs><linearGradient id="gr-${id}" x1="0" y1="1" x2="1" y2="0">
  <stop offset="0" stop-color="${c1}"/><stop offset="1" stop-color="${c2}"/></linearGradient></defs>
  <path class="track" d="${arc(100,100,82,-135,135)}"/>
  <path class="val" id="${id}-val" d="${arc(100,100,82,-135,135)}" pathLength="100"
   stroke="url(#gr-${id})" stroke-dasharray="0 100"/>`;}
function setGauge(id,frac){$(id+'-val').setAttribute('stroke-dasharray',`${clamp(frac,0,1)*100} 100`);}
function buildDial(){let ticks='';
 for(let i=0;i<=27;i++){const a=-135+i*10,major=i%3===0;
  const[x0,y0]=polar(100,100,major?68:73,a),[x1,y1]=polar(100,100,79,a);
  ticks+=`<line x1="${x0.toFixed(1)}" y1="${y0.toFixed(1)}" x2="${x1.toFixed(1)}" y2="${y1.toFixed(1)}"
   stroke="${major?'rgba(196,181,253,.75)':'rgba(148,163,184,.35)'}" stroke-width="${major?2.5:1.5}" stroke-linecap="round"/>`;}
 $('dialPress').innerHTML=
 `<circle cx="100" cy="100" r="86" fill="none" stroke="rgba(167,139,250,.45)" stroke-width="2.5"/>
  <circle cx="100" cy="100" r="62" fill="none" stroke="rgba(148,163,184,.14)" stroke-width="1.5"/>${ticks}
  <g id="needle"><line x1="100" y1="24" x2="100" y2="42" stroke="#c4b5fd" stroke-width="5"
   stroke-linecap="round" style="filter:drop-shadow(0 0 6px rgba(167,139,250,.8))"/></g>`;}
function setDial(p){const frac=clamp((p-970)/(1050-970),0,1);
 $('needle').style.transform=`rotate(${-135+frac*270}deg)`;}
function renderSpark(id,vals,color,labelsId,horas){
 const svg=$(id),lb=$(labelsId);
 if(!vals||vals.length<2){svg.innerHTML='<text x="130" y="45" class="nodata">coletando dados…</text>';lb.innerHTML='';return;}
 const w=260,h=+svg.viewBox.baseVal.height,pad=9;
 let mn=Math.min(...vals),mx=Math.max(...vals);
 if(mx-mn<.5){mx+=.3;mn-=.3;}
 const X=i=>pad+i*(w-2*pad)/(vals.length-1),Y=v=>h-pad-(v-mn)*(h-2*pad)/(mx-mn);
 const pts=vals.map((v,i)=>[X(i),Y(v)]);
 let d=`M ${pts[0][0].toFixed(1)} ${pts[0][1].toFixed(1)}`;
 for(let i=1;i<pts.length-1;i++){const xc=(pts[i][0]+pts[i+1][0])/2,yc=(pts[i][1]+pts[i+1][1])/2;
  d+=` Q ${pts[i][0].toFixed(1)} ${pts[i][1].toFixed(1)} ${xc.toFixed(1)} ${yc.toFixed(1)}`;}
 const last=pts[pts.length-1];
 d+=` L ${last[0].toFixed(1)} ${last[1].toFixed(1)}`;
 const area=d+` L ${last[0].toFixed(1)} ${h} L ${pts[0][0].toFixed(1)} ${h} Z`;
 let grid='';for(const f of[.25,.5,.75])grid+=`<line x1="0" y1="${h*f}" x2="${w}" y2="${h*f}" stroke="rgba(148,163,184,.08)"/>`;
 const iMn=vals.indexOf(mn),iMx=vals.indexOf(mx);
 const dot=i=>`<circle cx="${pts[i][0].toFixed(1)}" cy="${pts[i][1].toFixed(1)}" r="3.4" fill="${color}" stroke="#0f172a" stroke-width="1.5"/>`;
 svg.innerHTML=`<defs><linearGradient id="sp-${id}" x1="0" y1="0" x2="0" y2="1">
  <stop offset="0" stop-color="${color}" stop-opacity=".35"/><stop offset="1" stop-color="${color}" stop-opacity="0"/></linearGradient></defs>
  ${grid}<path d="${area}" fill="url(#sp-${id})"/>
  <path d="${d}" fill="none" stroke="${color}" stroke-width="2.4" stroke-linecap="round"
   style="filter:drop-shadow(0 0 4px ${color})"/>${dot(iMn)}${dot(iMx)}${dot(vals.length-1)}`;
 if(horas&&horas.length===vals.length)
  lb.innerHTML=`<span>${horas[0]}</span><span>${horas[Math.floor(horas.length/2)]}</span><span>${horas[horas.length-1]}</span>`;
}
function statusTemp(t){return t<18?'Frio · Aqueça-se':t<=27?'Normal · Estável':t<=32?'Quente · Hidrate-se':'Muito quente · Atenção';}
function statusUmid(u){return u<30?'Seco · Atenção':u<60?'Confortável':u<=80?'Ideal · Confortável':'Úmido · Abafado';}
function statusPress(d){const t=d.tendencia_pressao,n=t.charAt(0).toUpperCase()+t.slice(1);
 return n+' · '+(d.pressao_nivel_mar_hpa>=1015?'Alta':d.pressao_nivel_mar_hpa<=1000?'Baixa':'~1 atm');}
function descHoras(d){const t=d.tendencia_pressao;
 if(t==='caindo')return 'Aumento de nebulosidade; chance de chuva crescendo';
 if(t==='subindo')return 'Períodos de sol e tempo mais firme';
 if(t==='estável')return 'As condições atuais devem se manter';
 return 'Ainda calculando a tendência (aguarde ~30 min)';}
function fmtUp(s){const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h+'h '+String(m).padStart(2,'0')+'m';}
function render(d){
 $('vTemp').innerHTML=d.temperatura_c.toFixed(1)+'<small>°C</small>';
 setGauge('gTemp',d.temperatura_c/45);
 $('pTemp').textContent=statusTemp(d.temperatura_c);
 $('vUmid').innerHTML=Math.round(d.umidade_pct)+'<small>%</small>';
 setGauge('gUmid',d.umidade_pct/100);
 $('pUmid').textContent=statusUmid(d.umidade_pct);
 $('vPress').innerHTML=Math.round(d.pressao_hpa)+'<small> hPa</small>';
 setDial(d.pressao_hpa);
 $('pPress').textContent=statusPress(d);
 $('nMar').textContent='nível do mar: '+d.pressao_nivel_mar_hpa.toFixed(1)+' hPa';
 $('fIcon').textContent=d.icone||'⛅';
 $('fTitle').textContent=d.previsao;
 const chuva=Math.round(clamp((d.umidade_pct-55)*1.8+(d.delta_pressao_30m<0?-d.delta_pressao_30m*25:0),5,95));
 $('fRain').textContent='Chance de chuva (estimativa): '+chuva+'%';
 $('fTrend').textContent=d.tendencia_pressao;
 $('fDesc').textContent=descHoras(d);
 $('cDew').textContent=d.ponto_orvalho_c.toFixed(1)+'°C';
 $('cDelta').textContent=(d.delta_pressao_30m>=0?'+':'')+d.delta_pressao_30m.toFixed(2)+' hPa';
 $('cAlt').textContent=Math.round(d.altitude_m)+' m';
 $('stWifi').textContent=d.ssid+' ('+d.rssi_dbm+' dBm)';
 $('stIp').textContent=d.ip;
 $('stUp').textContent=fmtUp(d.uptime_s);
 $('stCsv').textContent=d.linhas_csv;
 $('stHora').textContent=d.hora;
 $('erro').hidden=d.sensor_ok;
 $('dot').classList.remove('off');
 $('liveTxt').textContent='AO VIVO · MONITORAMENTO EM TEMPO REAL';
}
async function tick(){try{const r=await fetch('/api');render(await r.json());}
 catch(e){$('dot').classList.add('off');$('liveTxt').textContent='SEM CONEXÃO · TENTANDO RECONECTAR';}}
async function loadHist(){try{const r=await fetch('/api/historico');const h=await r.json();
 renderSpark('sTemp',h.temp,'#fb923c','xTemp',h.horas);
 renderSpark('sUmid',h.umid,'#22d3ee','xUmid',h.horas);
 renderSpark('sPress',h.press,'#a78bfa','xPress',h.horas);
 renderSpark('sPrev',h.umid,'#34d399','xPrev',h.horas);
}catch(e){}}
buildGauge('gTemp','#f97316','#fbbf24');
buildGauge('gUmid','#0ea5e9','#67e8f9');
buildDial();
tick();loadHist();
setInterval(tick,10000);
setInterval(loadHist,300000);
</script></body></html>)HTML";

#endif // PAGINA_DASHBOARD_H
