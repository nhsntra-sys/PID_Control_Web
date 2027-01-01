#pragma once
#include <Arduino.h>
// Trang tưới cây: bật/tắt bơm bằng tay + xem độ ẩm đất. Dữ liệu: /pumpdata, lệnh: /pumpcmd?on=0|1
static const char PUMP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Tưới cây</title>
<style>
:root{color-scheme:light;--bg:#f4f4f2;--card:#fcfcfb;--line:#e4e3de;--tx:#0b0b0b;--tx2:#52514e;--tx3:#8a8983;
--acc:#2a78d6;--ok:#1a7f37;--bad:#c62828;--chip:#efeee9}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:560px;margin:0 auto;padding:12px 16px 40px}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin:4px 0 12px}
h1{font-size:18px;margin:0;font-weight:650}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);display:inline-block}.dot.on{background:var(--ok)}
.conn{margin-left:auto;font-size:12px;color:var(--tx3);display:flex;align-items:center;gap:6px}
a.nav{font-size:13px;font-weight:600;color:var(--acc);text-decoration:none;border:1px solid var(--line);background:var(--card);border-radius:8px;padding:6px 11px}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px;margin-bottom:12px}
.card h2{font-size:15px;margin:0 0 10px;font-weight:650}
.big{font-size:40px;font-weight:700;font-variant-numeric:tabular-nums}
.bar{height:14px;background:var(--chip);border-radius:7px;overflow:hidden;margin:8px 0}
.bar i{display:block;height:100%;width:0;background:var(--acc);transition:width .3s}
.k{font-size:13px;color:var(--tx2)}
.st{font-size:22px;font-weight:700;margin-bottom:10px}.st.on{color:var(--ok)}
.row{display:flex;gap:10px}
button{flex:1;font:inherit;font-size:18px;font-weight:650;border:1px solid var(--line);background:var(--chip);color:var(--tx);border-radius:10px;padding:16px;cursor:pointer}
button.onb{background:var(--ok);border-color:var(--ok);color:#fff}
button.offb{background:var(--bad);border-color:var(--bad);color:#fff}
/* màu chung theo mẫu Solplanet, xem webpage_app.h */
:root{--g:linear-gradient(90deg,#3e27bd,#e8215c);--bg:#f4f5fa;--card:#fff;--line:#e2e4ef;--grid:#e2e4ef;--tx:#1b1340;--tx2:#4a4f63;--tx3:#6b7086;--acc:#6a2bb0;--accbg:#efe6fa;--chip:#eceef6;--ok:#0b7f6a;--bad:#d92550}
body{font-family:Outfit,system-ui,"Segoe UI",sans-serif}.card,.tile{border:0;border-radius:14px;box-shadow:0 2px 14px #1b13400f}
header{background:var(--g);color:#fff;border-radius:14px;padding:12px 16px}header .conn{color:#fff}header .dot{box-shadow:0 0 0 2px #fff}header a.nav{background:#ffffff2e;border-color:transparent;color:#fff}header a.nav:hover{border-color:#fff}
button.pri{background:var(--g);background-origin:border-box;border-color:transparent}
</style></head><body><div class="wrap">
<header><h1>Tưới cây</h1>
<span class="conn"><span id="dot" class="dot"></span><span id="connT">Đang kết nối</span></span>
<a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/pid">Trang PID</a><a class="nav" href="/ldr">Bám sáng (LDR)</a></header>
<div class="card"><h2>Bơm (relay)</h2>
 <div class="st" id="st">—</div>
 <div class="row"><button class="onb" onclick="cmd(1)">BẬT bơm</button><button class="offb" onclick="cmd(0)">TẮT bơm</button></div>
</div>
<div class="card"><h2>Độ ẩm đất</h2>
 <div class="big" id="pct">— %</div>
 <div class="bar"><i id="bar"></i></div>
 <div class="k">ADC: <b id="raw">—</b> / 4095 &nbsp;·&nbsp; DO (LM393): <b id="do">—</b></div>
</div>
</div>
<script>
const $=id=>document.getElementById(id);let fail=0;
function show(d){$('st').textContent=d.on?'ĐANG BẬT':'ĐANG TẮT';$('st').className='st'+(d.on?' on':'');
 $('pct').textContent=d.pct+' %';$('bar').style.width=d.pct+'%';$('raw').textContent=d.raw;
 $('do').textContent=d.do<0?'chưa nối':(d.do?'1 = khô (dưới ngưỡng)':'0 = ướt (đạt ngưỡng)')}
function conn(ok){if(ok)fail=0;else fail++;$('dot').className='dot'+(ok?' on':'');$('connT').textContent=ok?'Đã kết nối':(fail>1?'Mất kết nối – đang thử lại':'Chậm…')}
async function get(u){const c=new AbortController(),to=setTimeout(()=>c.abort(),4000);
 try{const d=await (await fetch(u,{signal:c.signal})).json();clearTimeout(to);show(d);conn(true)}catch(e){clearTimeout(to);conn(false)}}
function cmd(on){get('/pumpcmd?on='+on)}
async function poll(){await get('/pumpdata');setTimeout(poll,document.hidden?2000:500)}
poll();
</script></body></html>)rawliteral";
