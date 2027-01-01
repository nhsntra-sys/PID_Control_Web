#pragma once
#include <Arduino.h>
// Trang xem tín hiệu encoder của 2 động cơ — tìm chỗ mất tín hiệu trên phần cứng.
// Dữ liệu: /encdata (cả 2 encoder), /enccap?m= (chụp dạng sóng), /encreset?m= (xoá bộ đếm), chạy thử qua /cmd?man=...
static const char ENC_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tín hiệu encoder</title>
<style>
:root{color-scheme:light;--bg:#f4f4f2;--card:#fcfcfb;--line:#e4e3de;--grid:#ecebe6;--tx:#0b0b0b;--tx2:#52514e;--tx3:#8a8983;
--acc:#2a78d6;--ok:#1a7f37;--warn:#b26b00;--bad:#c62828;--chip:#efeee9;--okbg:#dff0e3;--warnbg:#fbefd9;--badbg:#fbe1e1;
--ca:#2a78d6;--cb:#eb6834;--u:#1baf7a}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:1180px;margin:0 auto;padding:12px 16px 40px}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin:4px 0 12px}
h1{font-size:18px;margin:0;font-weight:650;letter-spacing:-.01em}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);display:inline-block}.dot.on{background:var(--ok)}
.conn{margin-left:auto;font-size:12px;color:var(--tx3);display:flex;align-items:center;gap:6px}
a.nav{font-size:13px;font-weight:600;color:var(--acc);text-decoration:none;border:1px solid var(--line);background:var(--card);border-radius:8px;padding:6px 11px}
a.nav:hover{border-color:var(--acc)}
.intro{font-size:13px;color:var(--tx2);margin:-4px 0 12px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;align-items:start}
.col{display:flex;flex-direction:column;gap:12px;min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:15px;margin:0 0 10px;font-weight:650}
.card h3{font-size:13px;margin:14px 0 8px;font-weight:650;color:var(--tx2)}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
button{font:inherit;border:1px solid var(--line);background:var(--chip);color:var(--tx);border-radius:8px;padding:8px 12px;cursor:pointer;white-space:nowrap}
button:hover{border-color:var(--tx3)}button:disabled{opacity:.45;cursor:default}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.danger{color:var(--bad)}button.sm{padding:5px 9px;font-size:13px}
.seg{display:flex;background:var(--chip);border-radius:9px;padding:3px;gap:3px}
.seg button{flex:1;border:0;background:transparent;padding:6px 6px;font-size:13px;color:var(--tx2)}
.seg button.on{background:var(--card);color:var(--tx);font-weight:600;box-shadow:0 1px 2px rgba(0,0,0,.12)}
.leds{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.led{display:flex;align-items:center;gap:10px;background:var(--bg);border-radius:10px;padding:10px}
.led i{width:22px;height:22px;border-radius:50%;background:var(--chip);border:2px solid var(--line);flex:none;transition:background .05s}
.led.hi i{background:var(--ok);border-color:var(--ok);box-shadow:0 0 8px var(--ok)}
.led .k{font-size:12px;color:var(--tx2)}.led .v{font-size:17px;font-weight:650}
.nums{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:8px}
.nums div{background:var(--bg);border-radius:8px;padding:8px}
.nums .k{font-size:11px;color:var(--tx2)}.nums .v{font-size:18px;font-weight:650;font-variant-numeric:tabular-nums;white-space:nowrap}
.nums .v small{font-size:12px;color:var(--tx3);font-weight:500;margin-left:2px}
.nums .v.badv{color:var(--bad)}.nums .v.warnv{color:var(--warn)}
.diag{border-radius:10px;padding:10px 12px;margin-top:10px;font-size:13px;line-height:1.5}
.diag.ok{background:var(--okbg)}.diag.warn{background:var(--warnbg)}.diag.bad{background:var(--badbg)}.diag.idle{background:var(--bg);color:var(--tx2)}
.diag b{font-weight:650}
.diag ul{margin:4px 0 0;padding-left:18px}
input[type=range]{flex:1;accent-color:var(--acc)}
.pv{font-size:16px;font-weight:650;font-variant-numeric:tabular-nums;min-width:48px;text-align:right}
canvas{width:100%;display:block}
.rate{height:120px;margin-top:6px}
.wave{height:150px;margin-top:8px;background:var(--bg);border-radius:8px}
.hint{font-size:12px;color:var(--tx3);margin-top:8px}
.capinfo{font-size:12px;color:var(--tx2);margin-top:6px;font-variant-numeric:tabular-nums}
.legend{display:flex;gap:12px;font-size:12px;color:var(--tx2);flex-wrap:wrap;margin-top:4px}
.legend i{display:inline-block;width:14px;height:0;border-top:2px solid;vertical-align:middle;margin-right:4px}
.cnt{background:var(--bg);border-radius:10px;padding:12px;margin-top:4px}
.cnt .big{font-size:40px;font-weight:700;font-variant-numeric:tabular-nums;letter-spacing:-.02em;line-height:1.1}
.cnt .big small{font-size:15px;font-weight:500;color:var(--tx2);margin-left:4px}
.cnt .k{font-size:13px;color:var(--tx2)}
.steps{margin:8px 0 0;padding-left:18px;font-size:13px;color:var(--tx2);line-height:1.6}
.cprrow{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-top:10px;font-size:13px}
.cprrow input{width:80px;padding:7px 8px;border:1px solid var(--line);border-radius:8px;background:var(--card);color:var(--tx);font:inherit;font-variant-numeric:tabular-nums}
.cprrow b{font-size:16px;font-variant-numeric:tabular-nums}
.smsg{font-size:13px;margin-top:8px;min-height:20px}
.smsg.ok{color:var(--ok)}.smsg.bad{color:var(--bad)}
.xw{margin:0 0 12px}
@media (max-width:900px){.grid{grid-template-columns:1fr}}
@media (max-width:480px){.nums{grid-template-columns:repeat(2,1fr)}}
/* màu chung theo mẫu Solplanet, xem webpage_app.h */
:root{--g:linear-gradient(90deg,#3e27bd,#e8215c);--bg:#f4f5fa;--card:#fff;--line:#e2e4ef;--grid:#e2e4ef;--tx:#1b1340;--tx2:#4a4f63;--tx3:#6b7086;--acc:#6a2bb0;--accbg:#efe6fa;--chip:#eceef6;--ok:#0b7f6a;--bad:#d92550}
body{font-family:Outfit,system-ui,"Segoe UI",sans-serif}.card,.tile{border:0;border-radius:14px;box-shadow:0 2px 14px #1b13400f}
header{background:var(--g);color:#fff;border-radius:14px;padding:12px 16px}header .conn{color:#fff}header .dot{box-shadow:0 0 0 2px #fff}header a.nav{background:#ffffff2e;border-color:transparent;color:#fff}header a.nav:hover{border-color:#fff}
button.pri{background:var(--g);background-origin:border-box;border-color:transparent}
</style></head><body><div class="wrap">
<div id="ES" style="display:none;position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);z-index:9999"><button id="ESb" onclick="ESgo()" style="width:min(58vw,230px);height:min(58vw,230px);border-radius:50%;border:6px solid #fff;background:#d60f3c;color:#fff;font:700 36px/1.15 system-ui,sans-serif;box-shadow:0 8px 40px rgba(0,0,0,.5);cursor:pointer;opacity:.94;padding:0">NGẮT<br><span id="ESs" style="font-size:15px;font-weight:500">motor đang quay</span></button></div>
<script>/* Nút NGẮT to giữa màn hình: hiện khi ESP32 báo có motor đang quay (run != 0) hoặc vừa gửi lệnh quay; bấm -> /estop ngắt cả 2 motor */
var ESt=0,ESk=0;function ESrun(n){if(n)ESt=Date.now();document.getElementById('ES').style.display=Date.now()-ESt<1500?'block':'none'}
function ESgo(){var s=document.getElementById('ESs'),k=++ESk,f=function(){return fetch('/estop').then(function(r){return r.json()})};s.textContent='đang ngắt…';
 f().then(function(){if(k==ESk)s.textContent='đã ngắt cả 2 motor'}).catch(function(){if(k==ESk)s.textContent='CHƯA ngắt được, bấm lại'});setTimeout(function(){f().catch(function(){})},300);
 setTimeout(function(){if(k==ESk)s.textContent='motor đang quay'},2500)}
setInterval(function(){ESrun(0)},400)</script>

<header><h1>Tín hiệu encoder</h1>
<span class="conn"><span id="dot" class="dot"></span><span id="connT">Đang kết nối</span></span>
<a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/pid">Trang PID</a><a class="nav" href="/ldr">Bám sáng (LDR)</a><a class="nav" href="/pump">Tưới cây</a></header>
<div class="intro">Quay tay trục motor thật chậm: đèn A và B phải lần lượt sáng/tắt (A, B, A, B…). Hoặc bấm "Chạy" rồi xem kết luận và dạng sóng bên dưới.</div>
<div class="diag idle xw" id="xw"><b>Kiểm tra đấu dây 2 encoder:</b> bấm "Chạy" ở <b>một</b> động cơ; trang sẽ báo nếu xung lại về encoder của động cơ kia.</div>
<div class="grid" id="grid"></div>
</div>
<script>
const $=id=>document.getElementById(id);
const NM=2,KEEP=30000;
function fmt(v,d){return (v>=0?'':'−')+Math.abs(v).toFixed(d)}
function css(v){return getComputedStyle(document.documentElement).getPropertyValue(v).trim()}
// ---- dựng 2 thẻ (1 thẻ / động cơ) ----
let h='';
for(let m=0;m<NM;m++)h+=`<div class="col"><div class="card">
 <h2 id="ti${m}">Động cơ ${m+1}</h2>
 <h3 style="margin-top:0">Đếm số xung 1 vòng</h3>
 <div class="cnt"><div class="big" id="rc${m}">–<small>xung</small></div>
  <div class="k">tính từ lúc bấm "Đặt về 0" · ≈ <b id="rv${m}">–</b> vòng theo số xung/vòng đang dùng</div></div>
 <div class="row" style="margin-top:10px"><button class="pri" onclick="zeroCnt(${m})">Đặt về 0</button><button onclick="tStart(${m},-1)">◀ Chạy</button><button onclick="tStart(${m},1)">Chạy ▶</button><button class="danger" onclick="tStop(${m})">Dừng</button></div>
 <div class="row" style="margin-top:8px"><span style="font-size:12px;color:var(--tx2)">PWM</span><input type="range" id="tp${m}" min="5" max="100" value="25" oninput="tpChange(${m})"><span class="pv" id="tpv${m}">25%</span></div>
 <div class="smsg" id="rm${m}"></div>
 <ol class="steps"><li>Đánh dấu 1 điểm mốc trên trục ra.</li><li>Bấm <b>Đặt về 0</b>.</li><li>Bấm <b>Chạy</b> (PWM 20–30% để dễ dừng đúng mốc).</li><li>Trục quay về đúng mốc thì bấm <b>Dừng</b>. Quay nhiều vòng rồi nhập số vòng sẽ chính xác hơn.</li></ol>
 <div class="cprrow">Đã quay <input type="number" id="nv${m}" value="1" min="0.1" step="any" oninput="cprCalc(${m})"> vòng → <b id="cn${m}">–</b> xung/vòng <button onclick="saveCpr(${m})">Lưu cho Động cơ ${m+1}</button></div>
 <div class="smsg" id="cs${m}"></div>
 <div class="hint">Đặt về 0 chỉ dùng cho trang này, không làm động cơ dịch chuyển. Khi bấm Chạy, PID và bám sáng của động cơ này tạm ngắt; trục quay liên tục tới khi bấm Dừng.</div>
 <h3>Tín hiệu A / B</h3>
 <div class="leds"><div class="led" id="la${m}"><i></i><div><div class="k" id="lak${m}">Kênh A</div><div class="v" id="lav${m}">–</div></div></div>
  <div class="led" id="lb${m}"><i></i><div><div class="k" id="lbk${m}">Kênh B</div><div class="v" id="lbv${m}">–</div></div></div></div>
 <div class="nums">
  <div><div class="k">Xung/vòng đang dùng</div><div class="v" id="c${m}">–</div></div>
  <div><div class="k">Tốc độ</div><div class="v" id="r${m}">–</div></div>
  <div><div class="k">PWM đang xuất</div><div class="v" id="u${m}">–</div></div>
  <div><div class="k">Cạnh kênh A</div><div class="v" id="ea${m}">–</div></div>
  <div><div class="k">Cạnh kênh B</div><div class="v" id="eb${m}">–</div></div>
  <div><div class="k">Tỉ lệ A : B</div><div class="v" id="ab${m}">–</div></div>
  <div><div class="k">Mất xung (A,B đổi cùng lúc)</div><div class="v" id="bd${m}">–</div></div>
  <div><div class="k">Nhiễu ngắn</div><div class="v" id="gl${m}">–</div></div>
 </div>
 <div class="diag idle" id="dg${m}">Đang chờ dữ liệu…</div>
 <canvas class="rate" id="cr${m}"></canvas>
 <div class="legend"><span><i style="border-color:var(--ca)"></i>Tốc độ (xung/s)</span><span><i style="border-color:var(--u)"></i>PWM (%)</span><span style="color:var(--tx3)">30 s gần nhất</span></div>

 <h3>Chụp dạng sóng A / B (400 lần đổi mức kế tiếp)</h3>
 <div class="row"><button class="pri" id="cb${m}" onclick="capStart(${m})">Chụp dạng sóng</button>
  <div class="seg" id="zs${m}" style="flex:1"><button data-v="1" onclick="zoom(${m},1)">Toàn bộ</button><button data-v="4" onclick="zoom(${m},4)">×4</button><button data-v="16" onclick="zoom(${m},16)">×16</button><button data-v="64" onclick="zoom(${m},64)">×64</button></div></div>
 <input type="range" id="zo${m}" min="0" max="1000" value="0" style="width:100%;margin-top:6px" oninput="drawWave(${m})">
 <canvas class="wave" id="cw${m}"></canvas>
 <div class="legend"><span><i style="border-color:var(--ca)"></i>A</span><span><i style="border-color:var(--cb)"></i>B</span><span><i style="border-color:var(--bad)"></i>mất xung</span><span><i style="border-color:var(--warn)"></i>nhiễu / cạnh lặp cùng kênh</span><span style="color:var(--tx3)">(vạch lỗi nằm dưới đường B)</span></div>
 <div class="capinfo" id="ci${m}">Chưa chụp. Cho motor quay (chạy thử hoặc quay tay) rồi bấm "Chụp dạng sóng".</div>
</div></div>`;
$('grid').innerHTML=h;

// ---- dữ liệu ----
const H=[0,1].map(()=>({t:[],r:[],u:[]}));     // lịch sử tốc độ cho biểu đồ
const W=[0,1].map(()=>({hist:[]}));             // cửa sổ ~1 s để chẩn đoán
let last=null,cprs=[1332,1332],pins=[[0,0],[0,0]];
const CAP=[null,null],Z=[1,1];
function segSet(id,v){for(const b of $(id).children)b.classList.toggle('on',b.dataset.v==String(v))}
const REL=[0,0];   // số xung từ lúc Đặt về 0 (theo /encdata)
function msg(id,cls,t){const e=$(id);e.className='smsg '+cls;e.innerHTML=t}
function hhmm(){return new Date().toLocaleTimeString('vi-VN')}
function zeroCnt(m){fetch('/encreset?m='+m).then(r=>r.json()).then(()=>{W[m].hist=[];msg('rm'+m,'ok','✓ Đã đặt về 0 lúc '+hhmm())})
 .catch(()=>msg('rm'+m,'bad','✗ Không gửi được lệnh (mất kết nối?)'))}
function cprCalc(m){const n=+$('nv'+m).value,c=Math.abs(REL[m]);const v=n>0&&c>0?c/n:0;$('cn'+m).textContent=v?Math.round(v*10)/10:'–';return v}
function saveCpr(m){const v=cprCalc(m);
 if(!(v>=20)){msg('cs'+m,'bad','✗ Chưa đủ xung để tính (cần ≥ 20 xung/vòng). Đặt về 0 rồi cho trục quay trước.');return}
 if(!confirm(`Lưu ${Math.round(v*10)/10} xung/vòng cho Động cơ ${m+1}?\nGóc đang hiển thị của động cơ này sẽ tính lại theo số mới.`))return;
 fetch(`/set?m=${m}&cpr=${v.toFixed(1)}&save=1`).then(r=>r.json()).then(p=>{const got=+p.cpr;
  if(Math.abs(got-v)<0.2)msg('cs'+m,'ok',`✓ Đã lưu ${got.toFixed(1)} xung/vòng cho Động cơ ${m+1} lúc ${hhmm()} (giữ sau khi tắt nguồn)`);
  else msg('cs'+m,'bad',`✗ ESP32 không nhận số mới (đang dùng ${got.toFixed(1)})`)})
 .catch(()=>msg('cs'+m,'bad','✗ Không gửi được lệnh (mất kết nối?)'))}
// ---- phát hiện đấu nhầm encoder giữa 2 động cơ ----
let XW={cls:'idle',html:null};
function crossCheck(){const now=Date.now(),wn=[0,1].map(m=>W[m].hist);if(!wn[0].length||!wn[1].length)return;
 const span=m=>{const w=wn[m],a=w[w.length-1],o=w.find(x=>a.t-x.t<=1200)||w[0];return{dt:a.t-o.t,e:(a.ea-o.ea)+(a.eb-o.eb),drv:w.filter(x=>a.t-x.t<=1200).every(x=>Math.abs(x.u)>=0.12),stop:w.filter(x=>a.t-x.t<=1200).every(x=>Math.abs(x.u)<0.01)}};
 const S=[span(0),span(1)];if(S[0].dt<800)return;
 let cls=null,h=null;
 for(const m of [0,1]){const k=1-m;if(!S[m].drv||!S[k].stop)continue;
  const pk=pins[k],pm=pins[m];
  if(S[m].e<5&&S[k].e>20){cls='bad';h=`<b>Đấu nhầm encoder!</b> Đang chạy <b>Động cơ ${m+1}</b> nhưng xung lại về <b>encoder của Động cơ ${k+1}</b> (GPIO${pk[0]}/${pk[1]}), encoder Động cơ ${m+1} (GPIO${pm[0]}/${pm[1]}) không có xung. Đổi chỗ dây A/B của 2 encoder cho nhau, hoặc đổi dây 2 motor ở L298N.`}
  else if(S[m].e>20&&S[k].e>20){cls='warn';h=`<b>Cả 2 encoder đều có xung</b> trong khi chỉ chạy Động cơ ${m+1}: nhiễu chéo giữa dây 2 encoder, hoặc 2 trục đang dính nhau về cơ khí.`}
  else if(S[m].e>20&&S[k].e<5){cls='ok';h=`<b>Đúng dây</b> · chạy Động cơ ${m+1} → chỉ encoder Động cơ ${m+1} có xung (${hhmm()}).`}
  else if(S[m].e<5&&S[k].e<5){cls='bad';h=`Đang chạy Động cơ ${m+1} mà <b>cả 2 encoder đều không có xung</b>: trục có quay không? Kiểm tra nguồn encoder và dây motor.`}}
 if(h){XW={cls,html:h};const e=$('xw');e.className='diag xw '+cls;e.innerHTML=h}}

// Chạy thử (dùng API chạy tay /cmd?man=...)
const T=[{on:false,dir:1,sid:0,timer:null},{on:false,dir:1,sid:0,timer:null}];
function tu(m){return T[m].dir*(+$('tp'+m).value)/100}
function tpChange(m){$('tpv'+m).textContent=$('tp'+m).value+'%';if(T[m].on)fetch(`/cmd?m=${m}&man=${tu(m)}&s=${T[m].sid}`).catch(()=>{})}
function tStart(m,d){const t=T[m];t.dir=d;t.sid=1+Math.floor(Math.random()*1e9);t.on=true;
 ESrun(1);fetch(`/cmd?m=${m}&man=${tu(m)}&s=${t.sid}&start=1`).catch(()=>{});clearInterval(t.timer);
 t.timer=setInterval(()=>fetch(`/cmd?m=${m}&man=${tu(m)}&s=${t.sid}`).catch(()=>{}),300)}
function tStop(m){const t=T[m];t.on=false;clearInterval(t.timer);t.timer=null;const f=()=>fetch('/cmd?man=off&m='+m).catch(()=>{});f();setTimeout(f,250);setTimeout(f,700)}
window.addEventListener('pagehide',()=>{for(let m=0;m<NM;m++)if(T[m].on)fetch('/cmd?man=off&m='+m,{keepalive:true}).catch(()=>{})});

function diagnose(m,e){
 const w=W[m].hist,now=w[w.length-1],old=w.find(x=>now.t-x.t<=1200)||w[0];
 const dt=(now.t-old.t)/1000,el=$('dg'+m),pA='GPIO'+e.pa,pB='GPIO'+e.pb;
 if(dt<0.5){el.className='diag idle';el.textContent='Đang đo…';return}
 const dA=now.ea-old.ea,dB=now.eb-old.eb,dBad=now.bad-old.bad,dGl=now.gl-old.gl,dC=Math.abs(now.c-old.c);
 const drive=w.filter(x=>now.t-x.t<=1200).every(x=>Math.abs(x.u)>=0.12);
 const issues=[],warn=[];
 if(drive&&dA===0&&dB===0)issues.push(`Đang cấp PWM ${Math.round(Math.abs(e.u)*100)}% mà <b>không có xung nào</b>. Nếu trục có quay: kiểm tra nguồn encoder (VCC, GND chung với ESP32) và cả 2 dây A (${pA}), B (${pB}). Nếu trục không quay: lỗi ở phía motor / L298N / nguồn 12 V, không phải encoder.`);
 else{
  if(dA>20&&dB===0)issues.push(`<b>Kênh B (${pB}) mất tín hiệu</b>: A có ${dA} cạnh/s nhưng B không có. Kiểm tra dây B, mối hàn, chân cắm.`);
  if(dB>20&&dA===0)issues.push(`<b>Kênh A (${pA}) mất tín hiệu</b>: B có ${dB} cạnh/s nhưng A không có. Kiểm tra dây A, mối hàn, chân cắm.`);
  if(dA>40&&dB>40&&Math.min(dA,dB)/Math.max(dA,dB)<0.75)warn.push(`Kênh ${dA<dB?'A ('+pA+')':'B ('+pB+')'} có ít cạnh hơn hẳn (${dA} so với ${dB}): tiếp xúc chập chờn hoặc tín hiệu yếu ở kênh đó.`);
 }
 if(dBad>0)issues.push(`<b>Mất xung ${dBad} lần</b> trong 1 s (A và B đổi cùng lúc): tín hiệu bị nhiễu hoặc quá nhanh. Đi dây encoder xa dây motor, xoắn dây, GND chung chắc chắn.`);
 if(dGl>Math.max(5,0.05*(dA+dB)))warn.push(`Nhiễu xung ngắn ${dGl} lần/s. Đi dây encoder xa dây motor; có thể gắn tụ 100 nF từ A, B xuống GND.`);
 if(!drive&&Math.abs(e.u)<0.01&&dA+dB>20&&dC<(dA+dB)/4)warn.push(`Motor không được cấp PWM nhưng vẫn có ${dA+dB} cạnh/s mà số xung gần như không đổi: đó là nhiễu (hoặc trục đang rung).`);
 if(issues.length){el.className='diag bad';el.innerHTML='<b>Có lỗi:</b><ul>'+issues.concat(warn).map(x=>'<li>'+x+'</li>').join('')+'</ul>'}
 else if(warn.length){el.className='diag warn';el.innerHTML='<b>Cần để ý:</b><ul>'+warn.map(x=>'<li>'+x+'</li>').join('')+'</ul>'}
 else if(dA+dB>0){el.className='diag ok';el.innerHTML=`<b>Tín hiệu bình thường</b> · ${dA} cạnh A + ${dB} cạnh B trong 1 s, không mất xung.`}
 else{el.className='diag idle';el.textContent=`Trục đứng yên, chưa có xung. Quay tay hoặc bấm "Chạy thử" để kiểm tra.`}
}

function upd(d){
 for(let m=0;m<NM;m++){const e=d.e[m];cprs[m]=e.cpr||1332;pins[m]=[e.pa,e.pb];
  $('ti'+m).textContent=`Động cơ ${m+1} · A = GPIO${e.pa}, B = GPIO${e.pb}`;
  $('la'+m).className='led'+(e.a?' hi':'');$('lb'+m).className='led'+(e.b?' hi':'');
  $('lak'+m).textContent='Kênh A · GPIO'+e.pa;$('lbk'+m).textContent='Kênh B · GPIO'+e.pb;
  $('lav'+m).textContent=e.a?'CAO (1)':'THẤP (0)';$('lbv'+m).textContent=e.b?'CAO (1)':'THẤP (0)';
  REL[m]=e.rel!==undefined?e.rel:e.c;
  $('rc'+m).innerHTML=REL[m]+'<small>xung</small>';$('rv'+m).textContent=(REL[m]/(cprs[m]||1)).toFixed(2).replace('.',',');cprCalc(m);
  $('c'+m).textContent=e.cpr?(+e.cpr).toFixed(1):'–';$('ea'+m).textContent=e.ea;$('eb'+m).textContent=e.eb;
  $('ab'+m).textContent=e.ea+e.eb?(e.eb?(e.ea/e.eb).toFixed(2):'∞'):'–';
  $('bd'+m).textContent=e.bad;$('bd'+m).className='v'+(e.bad?' badv':'');
  $('gl'+m).textContent=e.gl;$('gl'+m).className='v'+(e.gl?' warnv':'');
  $('u'+m).innerHTML=fmt(e.u*100,0)+'<small>%'+(e.man?' tay':'')+'</small>';
  const w=W[m].hist;w.push({t:d.t,c:e.c,ea:e.ea,eb:e.eb,bad:e.bad,gl:e.gl,u:e.u});while(w.length&&d.t-w[0].t>3000)w.shift();
  if(w.length&&w[0].ea>e.ea)W[m].hist=[w[w.length-1]];   // bộ đếm vừa bị xoá
  // tốc độ = Δxung trong ~0.5 s
  const ww=W[m].hist,o=ww.find(x=>d.t-x.t<=600)||ww[0];let r=0;if(d.t>o.t)r=(e.c-o.c)/((d.t-o.t)/1000);
  $('r'+m).innerHTML=Math.round(r)+'<small>xung/s · '+(r/cprs[m]*60).toFixed(0)+' v/ph</small>';
  const hh=H[m];hh.t.push(d.t);hh.r.push(r);hh.u.push(e.u*100);while(hh.t.length&&d.t-hh.t[0]>KEEP){hh.t.shift();hh.r.shift();hh.u.shift()}
  diagnose(m,e);drawRate(m)}
 crossCheck()
}
let lastT=-1;
let fails=0;   // số lần hỏi dữ liệu lỗi liên tiếp
function nextPoll(ms){setTimeout(poll,document.hidden?2000:ms)}   // tab đang ẩn -> hỏi thưa lại, nhường ESP32 cho tab đang xem
async function poll(){
 try{const c=new AbortController(),to=setTimeout(()=>c.abort(),4000);
  const r=await fetch('/encdata',{signal:c.signal});clearTimeout(to);const d=await r.json();
  if(d.t<lastT){for(let m=0;m<NM;m++){W[m].hist=[];H[m]={t:[],r:[],u:[]}}}lastT=d.t;
  upd(d);ESrun(d.run);$('dot').className='dot on';$('connT').textContent='Đã kết nối';fails=0;nextPoll(100)
 }catch(e){fails++;if(fails>=2){$('dot').className='dot';$('connT').textContent='Mất kết nối – đang thử lại'}else $('connT').textContent='Chậm…';nextPoll(700)}}

// ---- biểu đồ tốc độ ----
function prep(cv){const dpr=window.devicePixelRatio||1,Wd=cv.clientWidth,Ht=cv.clientHeight;if(cv.width!==Wd*dpr||cv.height!==Ht*dpr){cv.width=Wd*dpr;cv.height=Ht*dpr}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,Wd,Ht);g.font='11px system-ui,sans-serif';return [g,Wd,Ht]}
function drawRate(m){const cv=$('cr'+m),[g,Wd,Ht]=prep(cv),hh=H[m];if(!hh.t.length)return;
 const L=40,R=42,TP=6,B=16,pw=Wd-L-R,ph=Ht-TP-B,tE=hh.t[hh.t.length-1],X=t=>L+(t-(tE-KEEP))/KEEP*pw;
 let mx=10;for(const v of hh.r)mx=Math.max(mx,Math.abs(v));mx*=1.1;const Y=v=>TP+(mx-v)/(2*mx)*ph,YU=v=>TP+(100-v)/200*ph;
 g.strokeStyle=css('--grid');g.lineWidth=1;for(const v of [-mx,0,mx]){const y=Math.round(Y(v))+.5;g.beginPath();g.moveTo(L,y);g.lineTo(Wd-R,y);g.stroke()}
 g.fillStyle=css('--tx3');g.textAlign='right';g.textBaseline='middle';g.fillText(Math.round(mx),L-4,Y(mx));g.fillText('0',L-4,Y(0));g.fillText('−'+Math.round(mx),L-4,Y(-mx));
 g.textAlign='left';g.fillText('100%',Wd-R+3,YU(100));g.fillText('−100%',Wd-R+3,YU(-100)-2);
 for(const [a,c,Yf] of [[hh.u,'--u',YU],[hh.r,'--ca',Y]]){g.strokeStyle=css(c);g.lineWidth=2;g.beginPath();for(let i=0;i<a.length;i++){const x=X(hh.t[i]),y=Yf(a[i]);i?g.lineTo(x,y):g.moveTo(x,y)}g.stroke()}}

// ---- chụp dạng sóng ----
async function capStart(m){const b=$('cb'+m);b.disabled=true;b.textContent='Đang chụp…';$('ci'+m).textContent='Đang chụp…';
 let d=null;try{d=await (await fetch('/enccap?start=1&m='+m)).json();
  for(let k=0;k<20&&d.ev.length<d.max;k++){await new Promise(r=>setTimeout(r,100));d=await (await fetch('/enccap?m='+m)).json()}}catch(e){}
 b.disabled=false;b.textContent='Chụp lại';if(!d){$('ci'+m).textContent='Không đọc được dữ liệu chụp (mất kết nối?)';return}
 CAP[m]=d;$('zo'+m).value=0;zoom(m,1);capInfo(m)}
function capInfo(m){const d=CAP[m],ev=d.ev,el=$('ci'+m);
 if(!ev.length){el.textContent=`Không có lần đổi mức nào trong ${(d.el/1000).toFixed(0)} ms. Trục có quay không? Nếu có quay mà vẫn trống → encoder không có tín hiệu (nguồn / GND / dây).`;return}
 let prev=d.s0,nA=0,nB=0,bad=0,gl=0,rep=0,lastCh=-1,minA=1e9,minB=1e9,tA=-1,tB=-1;
 for(const [t,s] of ev){const x=s^prev;
  if(x===0)gl++;else if(x===3){bad++;lastCh=-1}else{const ch=x===2?0:1;if(ch===lastCh)rep++;lastCh=ch;
   if(ch===0){nA++;if(tA>=0)minA=Math.min(minA,t-tA);tA=t}else{nB++;if(tB>=0)minB=Math.min(minB,t-tB);tB=t}}
  prev=s}
 const span=ev[ev.length-1][0]/1000;
 el.innerHTML=`${ev.length} lần đổi mức trong ${span.toFixed(1)} ms · cạnh A: ${nA}, cạnh B: ${nB} · mất xung: <b style="color:${bad?'var(--bad)':'inherit'}">${bad}</b> · nhiễu: ${gl} · cạnh lặp cùng kênh: ${rep}`+
  `<br>Mức ngắn nhất giữa 2 cạnh: A ${minA<1e9?minA+' µs':'–'}, B ${minB<1e9?minB+' µs':'–'}.`+
  (rep>2&&!bad?` Cạnh lặp cùng kênh nhiều mà không đổi chiều → kênh kia đang bị bỏ sót cạnh.`:'')+
  (nA>10&&nB===0?' <b>Chỉ có kênh A → kênh B không có tín hiệu.</b>':'')+(nB>10&&nA===0?' <b>Chỉ có kênh B → kênh A không có tín hiệu.</b>':'')}
function zoom(m,z){Z[m]=z;segSet('zs'+m,z);drawWave(m)}
function drawWave(m){const cv=$('cw'+m),[g,Wd,Ht]=prep(cv),d=CAP[m];
 if(!d||!d.ev.length){g.fillStyle=css('--tx3');g.textAlign='center';g.textBaseline='middle';g.fillText('Chưa có dạng sóng',Wd/2,Ht/2);return}
 const ev=d.ev,span=Math.max(ev[ev.length-1][0],1),win=span/Z[m],off=(span-win)*(+$('zo'+m).value)/1000;
 const L=26,R=8,X=t=>L+(t-off)/win*(Wd-L-R);
 const rows=[{bit:2,c:'--ca',y0:18,lb:'A'},{bit:1,c:'--cb',y0:72,lb:'B'}],hgt=36;
 g.textBaseline='middle';g.textAlign='left';
 for(const r of rows){g.fillStyle=css(r.c);g.font='600 12px system-ui,sans-serif';g.fillText(r.lb,6,r.y0+hgt/2);
  g.strokeStyle=css(r.c);g.lineWidth=1.6;g.beginPath();let lv=d.s0&r.bit?1:0,y=v=>r.y0+(v?0:hgt);g.moveTo(L,y(lv));
  for(const [t,s] of ev){const x=X(t);if(x<L){lv=s&r.bit?1:0;g.moveTo(L,y(lv));continue}if(x>Wd-R)break;g.lineTo(x,y(lv));lv=s&r.bit?1:0;g.lineTo(x,y(lv))}
  g.lineTo(Wd-R,y(lv));g.stroke()}
 // đánh dấu lỗi
 let prev=d.s0,lastCh=-1;
 for(const [t,s] of ev){const x=s^prev,px=X(t);let c=null;
  if(x===0)c='--warn';else if(x===3){c='--bad';lastCh=-1}else{const ch=x===2?0:1;if(ch===lastCh)c='--warn';lastCh=ch}
  prev=s;if(c&&px>=L&&px<=Wd-R){g.strokeStyle=css(c);g.lineWidth=2;g.beginPath();g.moveTo(px,114);g.lineTo(px,128);g.stroke()}}
 g.font='11px system-ui,sans-serif';g.fillStyle=css('--tx3');g.textBaseline='bottom';
 g.textAlign='left';g.fillText((off/1000).toFixed(2)+' ms',L,Ht-3);g.textAlign='right';g.fillText(((off+win)/1000).toFixed(2)+' ms',Wd-R,Ht-3)}

window.addEventListener('resize',()=>{for(let m=0;m<NM;m++){drawRate(m);drawWave(m)}});
for(let m=0;m<NM;m++){segSet('zs'+m,1);drawWave(m)}
poll();
</script></body></html>)rawliteral";
