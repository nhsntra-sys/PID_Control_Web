#pragma once
#include <Arduino.h>
// Trang web nhúng trong ESP32 — không cần internet (không dùng thư viện/CDN ngoài)
static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>PID Motor</title>
<style>
:root{color-scheme:light;--bg:#f4f4f2;--card:#fcfcfb;--line:#e4e3de;--grid:#ecebe6;--tx:#0b0b0b;--tx2:#52514e;--tx3:#8a8983;
--pos:#2a78d6;--ref:#eb6834;--tgt:#52514e;--u:#1baf7a;--i:#c48a00;--vb:#7c5cd6;--acc:#2a78d6;--ok:#1a7f37;--warn:#b26b00;--bad:#c62828;--chip:#efeee9}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:1180px;margin:0 auto;padding:12px 16px 40px}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin:4px 0 12px}
h1{font-size:18px;margin:0;font-weight:650;letter-spacing:-.01em}
.badge{padding:3px 10px;border-radius:99px;font-size:12px;font-weight:600;background:var(--chip);color:var(--tx2)}
.badge.run{color:var(--ok)}.badge.tune{color:var(--acc)}.badge.fault{color:#fff;background:var(--bad)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);display:inline-block}
.dot.on{background:var(--ok)}
.conn{margin-left:auto;font-size:12px;color:var(--tx3);display:flex;align-items:center;gap:6px}
a.nav{font-size:13px;font-weight:600;color:var(--acc);text-decoration:none;border:1px solid var(--line);background:var(--card);border-radius:8px;padding:6px 11px}
a.nav:hover{border-color:var(--acc)}
.next{margin-top:12px;padding-top:12px;border-top:1px solid var(--line)}
.msg{font-size:13px;color:var(--tx2);margin:-4px 0 12px;min-height:19px}
.msg.fault{color:var(--bad);font-weight:600}
.tiles{display:grid;grid-template-columns:repeat(5,1fr);gap:10px;margin-bottom:12px}
.tile{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:10px 12px}
.tile .k{font-size:12px;color:var(--tx2)}
.tile .v{font-size:26px;font-weight:650;font-variant-numeric:tabular-nums;letter-spacing:-.02em;white-space:nowrap}
.tile .v small{font-size:14px;color:var(--tx3);font-weight:500;margin-left:2px}
.grid{display:grid;grid-template-columns:340px 1fr;gap:12px;align-items:start}
.col{display:flex;flex-direction:column;gap:12px;min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:14px;margin:0 0 10px;font-weight:650}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
input[type=number]{width:100%;padding:9px 10px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--tx);font:inherit;font-variant-numeric:tabular-nums}
input:focus{outline:2px solid var(--acc);outline-offset:-1px}
button{font:inherit;border:1px solid var(--line);background:var(--chip);color:var(--tx);border-radius:8px;padding:8px 12px;cursor:pointer;white-space:nowrap}
button:hover{border-color:var(--tx3)}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.danger{color:var(--bad)}
button.sm{padding:5px 9px;font-size:13px}
button:disabled{opacity:.45;cursor:default}
.big{display:flex;gap:8px}.big input{font-size:18px;font-weight:600}
.chips{display:grid;grid-template-columns:repeat(5,1fr);gap:6px;margin-top:8px}
.chips button{padding:7px 0}
.seg{display:flex;background:var(--chip);border-radius:9px;padding:3px;gap:3px}
.seg button{flex:1;border:0;background:transparent;padding:7px 6px;font-size:13px;color:var(--tx2)}
.seg button.on{background:var(--card);color:var(--tx);font-weight:600;box-shadow:0 1px 2px rgba(0,0,0,.12)}
.hint{font-size:12px;color:var(--tx3);margin-top:8px}
.bar{height:6px;background:var(--chip);border-radius:3px;overflow:hidden;margin:10px 0 6px}
.bar i{display:block;height:100%;width:0;background:var(--acc);transition:width .3s}
.calbig{font-size:34px;font-weight:700;font-variant-numeric:tabular-nums;letter-spacing:-.02em;line-height:1.1}
.calbig small{font-size:14px;color:var(--tx3);font-weight:500;margin-left:4px}
.hold{flex:1;padding:12px 6px;user-select:none;-webkit-user-select:none;touch-action:none}
.hold:active{background:var(--acc);color:#fff;border-color:var(--acc)}
.lbl{font-size:12px;color:var(--tx2);margin:10px 0 4px}
.cprnow{font-size:13px;color:var(--tx2);margin-bottom:10px}.cprnow b{color:var(--tx);font-size:15px}
.step{display:inline-block;background:var(--acc);color:#fff;border-radius:6px;font-size:11px;padding:1px 6px;margin-right:6px;vertical-align:1px}
.report{font-size:12px;color:var(--tx2);background:var(--bg);border-radius:8px;padding:8px;margin-top:8px;word-break:break-word}
.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.metrics div{background:var(--bg);border-radius:8px;padding:8px}
.metrics .k{font-size:11px;color:var(--tx2)}.metrics .v{font-size:18px;font-weight:650;font-variant-numeric:tabular-nums}
.params{display:grid;grid-template-columns:1fr 1fr;gap:8px 10px}
.params label{font-size:12px;color:var(--tx2);display:block}
.params label span{color:var(--tx3)}
.chartbar{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:8px}
.legend{display:flex;gap:14px;font-size:12px;color:var(--tx2);flex-wrap:wrap;flex-basis:100%;order:2}
.chartbar .sp{flex:1}
.legend i{display:inline-block;width:16px;height:0;border-top:2px solid;vertical-align:middle;margin-right:5px}
.cv{position:relative}
canvas{width:100%;display:block;touch-action:pan-y}
#cA{height:300px}#cU{height:120px;margin-top:6px}#cI{height:160px;margin-top:6px}#cV{height:140px;margin-top:6px}canvas.drag{cursor:grabbing}#cA,#cU,#cI,#cV{cursor:grab}
.motsel{width:300px}.motsel button{font-size:14px;padding:7px 8px}.motsel small{font-weight:400;color:var(--tx3);margin-left:4px}
.live{background:var(--acc)!important;color:#fff!important;border-color:var(--acc)!important}
#manPw{flex:1;accent-color:var(--acc)}.manv{font-size:22px;font-weight:650;font-variant-numeric:tabular-nums;min-width:70px;text-align:right}
.tip{position:absolute;pointer-events:none;background:var(--card);border:1px solid var(--line);border-radius:8px;padding:6px 9px;font-size:12px;
box-shadow:0 4px 14px rgba(0,0,0,.15);display:none;white-space:nowrap;font-variant-numeric:tabular-nums;z-index:2}
.tip b{font-weight:600}.tip i{display:inline-block;width:8px;height:8px;border-radius:2px;margin-right:5px}
@media (max-width:900px){.grid{grid-template-columns:1fr}.col{display:contents}#cdCtl{order:1}#cdChart{order:2}#cdMan{order:3}#cdMet{order:3}#cdMode{order:5}#cdCal{order:4}#cdTune{order:6}#cdPar{order:7}.tiles{grid-template-columns:repeat(3,1fr)}.tiles .tile:nth-child(n+4){display:none}}
@media (max-width:600px){.motsel{width:100%;order:5}}
@media (max-width:480px){.tile .v{font-size:21px}#cA{height:240px}}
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

<header><h1>PID Motor · ESP32</h1><div class="seg motsel" id="segMot"><button data-v="0" onclick="setMot(0)">Động cơ 1<small id="ms0"></small></button><button data-v="1" onclick="setMot(1)">Động cơ 2<small id="ms1"></small></button></div><span id="badge" class="badge">…</span>
<span class="conn"><span id="dot" class="dot"></span><span id="connT">Đang kết nối</span></span>
<a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/wifi">WiFi</a><a class="nav" href="/pump">Tưới cây</a><a class="nav" href="/enc">Encoder</a><a class="nav" href="/ldr">Bám sáng (LDR) →</a></header>
<div id="msg" class="msg"></div>

<div class="tiles">
 <div class="tile"><div class="k">Góc hiện tại</div><div class="v" id="vPos">–<small>°</small></div></div>
 <div class="tile"><div class="k">Góc đích</div><div class="v" id="vTgt">–<small>°</small></div></div>
 <div class="tile"><div class="k">Sai số</div><div class="v" id="vErr">–<small>°</small></div></div>
 <div class="tile"><div class="k">Vận tốc</div><div class="v" id="vVel">–<small>°/s</small></div></div>
 <div class="tile"><div class="k">PWM</div><div class="v" id="vU">–<small>%</small></div></div>
 <div class="tile"><div class="k">Dòng tải</div><div class="v" id="vI">–<small>mA</small></div></div>
 <div class="tile"><div class="k">Áp tải</div><div class="v" id="vV">–<small>V</small></div></div>
</div>

<div class="grid">
<div class="col">
 <div class="card" id="cdCtl"><h2>Góc mong muốn</h2>
  <div class="big"><input id="inTgt" type="number" step="any" placeholder="Nhập góc, ví dụ 90" inputmode="decimal"><button class="pri" onclick="go()">Chạy</button></div>
  <div class="chips">
   <button onclick="cmd('target=-90')">-90°</button><button onclick="cmd('target=0')">0°</button><button onclick="cmd('target=90')">90°</button><button onclick="cmd('target=180')">180°</button><button onclick="cmd('target=360')">360°</button>
   <button onclick="cmd('jog=-10')">−10</button><button onclick="cmd('jog=-1')">−1</button><button onclick="cmd('jog=1')">+1</button><button onclick="cmd('jog=10')">+10</button><button onclick="cmd('jog=45')">+45</button>
  </div>
  <div class="row" style="margin-top:10px"><button class="danger" onclick="cmd('stop=1')">Ngắt motor</button><button onclick="cmd('zero=1')">Đặt vị trí này = 0°</button></div>
 </div>

 <div class="card" id="cdLim"><h2>Công tắc hành trình</h2>
  <div id="limSt" style="font-size:15px;font-weight:650">–</div>
  <div class="hint" id="limLv" style="margin-top:2px">–</div>
  <div class="row" style="margin-top:10px"><span style="font-size:12px;color:var(--tx2)">Chân</span>
   <select id="limPin"><option value="-1">Không gắn</option><option value="5">GPIO5</option><option value="15">GPIO15</option><option value="12">GPIO12</option><option value="2">GPIO2</option><option value="0">GPIO0</option><option value="39">GPIO39</option></select>
   <label style="font-size:13px"><input type="checkbox" id="limEn"> Bật</label>
   <label style="font-size:13px"><input type="checkbox" id="limInv"> Đảo mức</label>
   <button class="pri" onclick="limSave()">Lưu</button></div>
  <div class="row" style="margin-top:10px"><button class="pri" onclick="if(confirm('Motor sẽ chạy chậm (5°/s) về chiều − tới công tắc MIN, lùi ra, rồi chạy chiều + tới công tắc MAX. Bấm Ngắt motor để dừng bất cứ lúc nào. Bắt đầu?'))cmd('home=2')">Dò 2 công tắc</button><button onclick="cmd('home=1')">Về gốc (MIN = 0°)</button>
   <label style="font-size:13px"><input type="checkbox" id="limAuto" onchange="fetch(mq('/limset?auto='+(this.checked?1:0)))"> Tự về gốc khi bật nguồn</label></div>
  <div id="limRange" style="font-size:13px;margin-top:6px;color:var(--tx2)"></div>
  <div class="hint">2 công tắc (đầu + cuối) của trục này đấu nối tiếp qua chân NC vào 1 chân GPIO: bình thường chân = LOW, chạm công tắc hoặc đứt dây = HIGH. Chạm khi đang quay → dừng ngay, tự lùi ngược 10°, chiều vừa chạm bị khoá (chạy tay, nhập góc, bám sáng, auto-tune đều không đi tiếp được) tới khi rời công tắc. Test: chưa Bật, bấm tay vào công tắc xem dòng "Mức chân" đổi LOW → HIGH; rồi Bật, dùng nút +1/−1 tiến dần tới công tắc.</div>
 </div>

 <div class="card" id="cdMan"><h2>Chạy tay (đo dòng tải)</h2>
  <div class="seg" id="segDir"><button data-v="1" onclick="setDir(1)">Chiều thuận ▶</button><button data-v="-1" onclick="setDir(-1)">◀ Chiều nghịch</button></div>
  <div class="row" style="margin-top:10px;align-items:center"><span style="font-size:12px;color:var(--tx2)">PWM</span><input id="manPw" type="range" min="0" max="100" step="1" value="100" oninput="manPwm()"><span class="manv" id="manPv">100%</span></div>
  <div class="row" style="margin-top:10px"><button class="pri" id="btnMan" onclick="manStart()">Chạy</button><button class="danger" onclick="manStop()">Dừng</button><button onclick="manPk=0;$('manPk').textContent='–'">Xoá đỉnh</button></div>
  <div class="metrics" style="margin-top:10px"><div><div class="k">Dòng hiện tại</div><div class="v" id="manI">–</div></div>
  <div><div class="k">Dòng đỉnh (khởi động)</div><div class="v" id="manPk">–</div></div>
  <div><div class="k">Áp tải</div><div class="v" id="manV">–</div></div></div>
  <div class="hint">Motor chạy liên tục tới khi bấm Dừng (đóng trang hoặc mất kết nối thì tự dừng sau 1,5 s). PID và bám sáng của động cơ này bị ngắt khi chạy tay (động cơ kia không bị ảnh hưởng). Trục sẽ quay nhiều vòng, tháo dây vướng trước. Dòng đo là dòng tải chung (2 động cơ + bơm), nên tắt bơm và động cơ kia để xem riêng motor này. Xem biểu đồ Dòng bên phải: đỉnh lúc khởi động và mức ổn định.</div>
 </div>

 <div class="card" id="cdMet"><h2>Lần di chuyển gần nhất</h2>
  <div class="metrics"><div><div class="k">Tới đích (±1°)</div><div class="v" id="mTs">–</div></div>
  <div><div class="k">Vọt lố</div><div class="v" id="mOs">–</div></div>
  <div><div class="k">Sai số cuối</div><div class="v" id="mFe">–</div></div></div>
  <div class="hint" id="mDesc">Chạy một góc để đo. Đổi chế độ bên dưới để so sánh.</div>
 </div>

 <div class="card" id="cdMode"><h2>Chế độ điều khiển</h2>
  <div class="seg" id="segMode"><button data-v="1" onclick="setMode(1)">Quỹ đạo + PID</button><button data-v="0" onclick="setMode(0)">PID thường (cũ)</button></div>
  <div class="hint">Quỹ đạo + PID: tăng tốc → chạy đều → giảm tốc, motor được "đẩy trước" theo mô hình nên tới đích nhanh mà không vọt lố. Cần Auto-tune trước.</div>
 </div>

 <div class="card" id="cdCal"><h2><span class="step">Bước 1</span>Dò số xung / vòng (tỉ số truyền)</h2>
  <div class="cprnow">Đang dùng: <b id="cprNow">–</b> xung/vòng trục ra (đếm x4) · <span id="degPer">–</span>°/xung</div>
  <div id="calIdle">
   <button class="pri" onclick="cmd('cal=1')">Bắt đầu dò</button>
   <div class="hint">Làm khi đổi motor hoặc hộp số. Bấm "Bắt đầu dò" thì motor được ngắt và bộ đếm về 0. Sau đó đánh dấu trục ra, quay đúng số vòng rồi bấm "Nhận thông số".</div>
   <div class="lbl">Hoặc nhập tay nếu đã biết (số xung x4 trên 1 vòng trục ra):</div>
   <div class="row"><input id="cprIn" type="number" step="any" style="flex:1;width:auto"><button onclick="saveCpr()">Lưu</button></div>
  </div>
  <div id="calAct" style="display:none">
   <div style="font-size:12px;color:var(--tx2)">Đếm được từ lúc bắt đầu</div>
   <div class="calbig" id="calCnt">0<small>xung</small></div>
   <div class="hint" style="margin-top:2px" id="calRev">≈ 0 vòng theo thông số hiện tại</div>
   <div class="lbl">Nếu khó quay tay, giữ nút để motor quay chậm (tốc độ <input id="calSpd" type="number" value="40" min="5" max="100" style="width:56px;padding:3px 6px"> % PWM):</div>
   <div class="row"><button class="hold" id="hL">◀ Giữ để quay</button><button class="hold" id="hR">Giữ để quay ▶</button></div>
   <div class="lbl">Số vòng trục ra đã quay (quay nhiều vòng thì kết quả chính xác hơn):</div>
   <div class="row"><input id="calN" type="number" step="any" value="1" min="0.1" style="width:90px"><button class="pri" onclick="calOk()">Nhận thông số</button><button onclick="cmd('cal=1')">Đếm lại</button><button onclick="cmd('calcancel=1')">Huỷ</button></div>
  </div>
 </div>

 <div class="card" id="cdTune"><h2><span class="step">Bước 2</span>Auto-tune (tự dò thông số)</h2>
  <div class="seg" id="segAg"><button data-v="0" onclick="setAg(0)">Mềm</button><button data-v="1" onclick="setAg(1)">Vừa</button><button data-v="2" onclick="setAg(2)">Nhanh</button></div>
  <div class="row" style="margin-top:10px"><button class="pri" id="btnTune" onclick="tune()">Bắt đầu Auto-tune</button><button id="btnAbort" onclick="cmd('abort=1')" disabled>Huỷ</button></div>
  <div class="bar"><i id="prog"></i></div>
  <div class="hint">Mất ~5–10 s. Chỉ quay qua lại trong ±15° quanh vị trí hiện tại (vượt ±20° tự dừng), xong tự về chỗ cũ. Tự dò: chiều quay, vùng chết, mô hình motor (K, τ), rồi tính PID và chạy thử 10°.</div>
  <div class="report" id="report">–</div>
 </div>
</div>

<div class="col">
 <div class="card" id="cdChart">
  <div class="chartbar">
   <div class="legend"><span><i style="border-color:var(--tgt);border-top-style:dashed"></i>Góc đích</span><span><i style="border-color:var(--ref)"></i>Quỹ đạo tham chiếu</span><span><i style="border-color:var(--pos)"></i>Góc thực (encoder)</span><span><i style="border-color:var(--i)"></i>Dòng tải (đỉnh mỗi 10 ms)</span><span><i style="border-color:var(--vb)"></i>Áp tải (thấp nhất mỗi 10 ms)</span><span style="color:var(--tx3)">Kéo chuột trên biểu đồ để giữ và xem lại · lăn chuột để phóng to/thu nhỏ thời gian</span></div>
   <span style="font-size:14px;font-weight:650">Biểu đồ theo thời gian</span><span class="sp"></span><div class="seg" id="segWin" style="width:200px"><button data-v="5" onclick="setWin(5)">5s</button><button data-v="10" onclick="setWin(10)">10s</button><button data-v="30" onclick="setWin(30)">30s</button><button data-v="60" onclick="setWin(60)">60s</button></div>
   <button class="sm" id="btnPause" onclick="togglePause()">Tạm dừng</button><button class="sm" id="btnLive" onclick="goLive()">⏵ Bám hiện tại</button><button class="sm" onclick="clearData()">Xoá</button><button class="sm" onclick="csv()">Tải CSV</button>
  </div>
  <div class="cv"><canvas id="cA"></canvas><canvas id="cU"></canvas><canvas id="cI"></canvas><canvas id="cV"></canvas><div class="tip" id="tip"></div></div>
 </div>

 <div class="card" id="cdPar"><h2>Thông số (chỉnh tay)</h2>
  <div class="params">
   <div><label>Kp <span>(PWM/°)</span></label><input type="number" step="any" id="p_kp"></div>
   <div><label>Ki <span>(PWM/(°·s))</span></label><input type="number" step="any" id="p_ki"></div>
   <div><label>Kd <span>(PWM/(°/s))</span></label><input type="number" step="any" id="p_kd"></div>
   <div><label>Vùng giữ <span>(°)</span></label><input type="number" step="any" id="p_hold"></div>
   <div><label>Vận tốc tối đa <span>(°/s)</span></label><input type="number" step="any" id="p_vmax"></div>
   <div><label>Gia tốc tối đa <span>(°/s²)</span></label><input type="number" step="any" id="p_amax"></div>
   <div><label>Vùng chết <span>(0–1)</span></label><input type="number" step="any" id="p_udead"></div>
   <div><label>PWM tối đa <span>(0–1)</span></label><input type="number" step="any" id="p_umax"></div>
  </div>
  <div class="row" style="margin-top:10px"><button class="pri" onclick="applyP(0)">Áp dụng</button><button onclick="applyP(1)">Áp dụng + Lưu</button><button onclick="loadP()">Đọc lại</button><button class="danger" onclick="if(confirm('Về thông số mặc định?'))fetch(mq('/set?defaults=1')).then(loadP)">Mặc định</button></div>
  <div class="hint" id="modelInfo">PWM tính theo tỉ lệ 0–1 (1 = 100%). "Áp dụng" có hiệu lực ngay; "Lưu" giữ lại sau khi tắt nguồn.</div>
  <div class="next"><button class="pri" style="width:100%" onclick="confirmNext()">Xác nhận thông số &amp; sang trang LDR / bám sáng →</button>
  <div class="hint">Lưu các thông số đang hiển thị vào flash rồi mở trang đọc LDR.</div></div>
 </div>
</div>
</div></div>

<div id="err" style="display:none"></div>
<script>
const $=id=>document.getElementById(id);
let seq=0,T=[],TG=[],RF=[],PS=[],U=[],I=[],VB=[],manDir=1,manOn=false,manT=null,manPk=0,win=10,paused=false,pauseEnd=0,dirty=true,hoverT=null,ag=1,lastState=-1,lastMid=-1,okT=0;
const MAXKEEP=300000; // ms giữ lại (5 phút) để kéo xem lại
let MOT=0;try{MOT=+(localStorage.getItem('mot')||0)===1?1:0}catch(_){}   // động cơ đang xem: 0 = động cơ 1, 1 = động cơ 2
function mq(u){return u+(u.includes('?')?'&':'?')+'m='+MOT}   // gắn số động cơ vào mọi yêu cầu
function fmt(v,d){return (v>=0?'':'−')+Math.abs(v).toFixed(d)}
function cmd(q){if(/target|jog|start=1|home|tune/.test(q))ESrun(1);return fetch(mq('/cmd?'+q)).catch(()=>{})}
const MSN={0:'ngắt',1:'chạy',2:'tune',3:'LỖI',4:'dò',9:'chạy tay'};
function setMot(m){if(m===MOT)return;if(manOn)manStop();holdStop();MOT=m;try{localStorage.setItem('mot',m)}catch(_){}
 segSet('segMot',m);clearData();seq=0;lastState=-1;lastMid=-1;lastUp=-1;document.title='PID Motor '+(m+1);
 for(const k of ['mTs','mOs','mFe'])$(k).textContent='–';$('mDesc').textContent='Chạy một góc để đo. Đổi chế độ bên dưới để so sánh.';loadP()}
function go(){const v=parseFloat($('inTgt').value);if(!isNaN(v))cmd('target='+v)}
$('inTgt').addEventListener('keydown',e=>{if(e.key==='Enter')go()});
let manT0=0,manSid=0,lastUp=-1,rebootMsg='';
const RST={4:'phần mềm bị treo/lỗi (panic)',5:'watchdog',6:'watchdog',7:'watchdog',9:'SỤT ÁP NGUỒN (brownout)'};
function manU(){return manDir*(+$('manPw').value)/100}
function setDir(d){manDir=d;segSet('segDir',d);if(manOn)cmd('man='+manU()+'&s='+manSid)}
function manPwm(){$('manPv').textContent=$('manPw').value+'%';if(manOn)cmd('man='+manU()+'&s='+manSid)}
function manStart(){rebootMsg='';manSid=1+Math.floor(Math.random()*1e9);manOn=true;manT0=Date.now();manPk=0;$('manPk').textContent='–';cmd('man='+manU()+'&s='+manSid+'&start=1');clearInterval(manT);manT=setInterval(()=>cmd('man='+manU()+'&s='+manSid),300)}
function manStop(){manOn=false;clearInterval(manT);manT=null;const q='/cmd?man=off&m='+MOT,f=()=>fetch(q).catch(()=>{});f();setTimeout(f,250);setTimeout(f,700)}
function segSet(id,v){for(const b of $(id).children)b.classList.toggle('on',b.dataset.v==String(v))}
function setMode(m){cmd('mode='+m);segSet('segMode',m)}
function setAg(a){ag=a;segSet('segAg',a)}
function tune(){cmd('tune='+ag)}
function setWin(w){win=w;segSet('segWin',w);dirty=true}
function setPaused(p){paused=p;$('btnPause').textContent=p?'Đang giữ':'Tạm dừng';$('btnLive').classList.toggle('live',p);dirty=true}
function togglePause(){if(paused)goLive();else{pauseEnd=T.length?T[T.length-1]:0;setPaused(true)}}
function goLive(){setPaused(false)}
function clearData(){T=[];TG=[];RF=[];PS=[];U=[];I=[];VB=[];dirty=true}
function csv(){let s='t_ms,goc_dich,quy_dao,goc_thuc,pwm,dong_mA,ap_V\n';for(let i=0;i<T.length;i++)s+=T[i]+','+TG[i]+','+RF[i]+','+PS[i]+','+U[i]+','+I[i]+','+VB[i]+'\n';
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([s],{type:'text/csv'}));a.download='pid_motor'+(MOT+1)+'.csv';a.click()}

const PK=['kp','ki','kd','hold','vmax','amax','udead','umax'];
function showP(p){for(const k of PK){const e=$('p_'+k);if(document.activeElement!==e)e.value=+p[k].toPrecision(4)}
 segSet('segMode',p.mode);if(lastState<0)setAg(p.ag);$('report').textContent=p.report;
 $('modelInfo').textContent=p.K>0?`Mô hình motor: K = ${p.K.toFixed(0)} °/s trên 100% PWM, τ = ${(p.tau*1000).toFixed(0)} ms · chiều motor: ${p.inv?'đảo':'thuận'} · encoder ${+p.cpr.toFixed(1)} xung/vòng (x4)`:'Chưa có mô hình motor → hãy chạy Auto-tune (Bước 2).';
 if(document.activeElement!==$('cprIn'))$('cprIn').value=+p.cpr.toFixed(1)}
function loadP(){return fetch(mq('/params')).then(r=>r.json()).then(showP).catch(()=>{})}
function applyP(save){let q=PK.map(k=>k+'='+encodeURIComponent($('p_'+k).value)).join('&');if(save)q+='&save=1';return fetch(mq('/set?'+q)).then(r=>r.json()).then(showP)}
function confirmNext(){applyP(1).catch(()=>{}).finally(()=>window.navTo?navTo('/ldr'):location.href='/ldr')}

const SN=['Ngắt motor','Đang chạy','Auto-tune','LỖI','Dò xung/vòng'],SC=['','run','tune','fault','tune'];
function calOk(){const n=parseFloat($('calN').value);if(!(n>0)){alert('Nhập số vòng > 0');return}holdStop();cmd('calok='+n).then(()=>setTimeout(loadP,300))}
function saveCpr(){const c=parseFloat($('cprIn').value);if(!(c>=20)){alert('Số xung/vòng phải ≥ 20');return}
 if(confirm('Đổi số xung/vòng thành '+c+'? Sau đó cần chạy Auto-tune lại.'))fetch(mq('/set?cpr='+c+'&save=1')).then(r=>r.json()).then(showP)}
let holdT=null;
function holdStop(){if(holdT){clearInterval(holdT);holdT=null;cmd('calrun=0')}}
function holdStart(d,e){e.preventDefault();holdStop();const f=()=>cmd('calrun='+(d*Math.min(100,Math.max(5,+$('calSpd').value||40))/100));f();holdT=setInterval(f,100)}
for(const [id,d] of [['hL',-1],['hR',1]]){const b=$(id);b.addEventListener('pointerdown',e=>{b.setPointerCapture(e.pointerId);holdStart(d,e)});
 for(const ev of ['pointerup','pointercancel','lostpointercapture'])b.addEventListener(ev,holdStop);b.addEventListener('contextmenu',e=>e.preventDefault())}
window.addEventListener('blur',holdStop);document.addEventListener('visibilitychange',holdStop);
let limCfgShown=-1;
function limShow(L){const st=$('limSt');
 if(!L||L.pin<0){st.textContent='Chưa gắn chân';st.style.color='var(--tx3)';$('limLv').textContent='';}
 else{$('limLv').textContent='Mức chân GPIO'+L.pin+': '+(L.lv?'HIGH':'LOW')+(L.en?'':' · đang TẮT (chỉ hiển thị, chưa khoá motor)');
  if(!L.en){st.textContent=(L.lv!==L.inv)?'Đang chạm / hở mạch (chưa bật)':'Không chạm (chưa bật)';st.style.color='var(--tx2)'}
  else if(L.hit){st.textContent='⚠ ĐANG CHẠM'+(L.dir>0?' · khoá chiều +':L.dir<0?' · khoá chiều −':' · chưa rõ chiều');st.style.color='var(--bad)'}
  else{st.textContent='✓ Không chạm';st.style.color='var(--ok)'}}
 if(L){const HS=['','đang tìm công tắc MIN','đang lùi khỏi MIN','đang tìm công tắc MAX','đang lùi khỏi MAX'];
  $('limRange').innerHTML=L.hs?'⏳ Đang dò: '+HS[L.hs]:L.sv?('Khoảng 2 công tắc: <b>0° … '+L.span.toFixed(1)+'°</b> · '+(L.homed?'<span style="color:var(--ok)">đã về gốc, lệnh bị kẹp trong 2° … '+(L.span-2).toFixed(1)+'°</span>':'<span style="color:var(--bad)">chưa về gốc từ lúc bật nguồn → bấm "Về gốc"</span>')):'Chưa dò khoảng 2 công tắc';
  if(document.activeElement!==$('limAuto'))$('limAuto').checked=!!L.auto}
 if(limCfgShown!==MOT&&L){limCfgShown=MOT;$('limPin').value=String(L.pin);$('limEn').checked=!!L.en;$('limInv').checked=!!L.inv}}
function limSave(){fetch(mq('/limset?pin='+$('limPin').value+'&en='+($('limEn').checked?1:0)+'&inv='+($('limInv').checked?1:0))).then(r=>r.json()).then(d=>{if(!d.ok)alert(d.err||'Không lưu được');limCfgShown=-1}).catch(()=>{})}
function status(s){
 limShow(s.lim);
 for(let k=0;k<2;k++)$('ms'+k).textContent=s.all?'· '+(MSN[s.all[k]]||''):'';
 $('vPos').innerHTML=fmt(s.pos,1)+'<small>°</small>';$('vTgt').innerHTML=fmt(s.tgt,1)+'<small>°</small>';
 $('vErr').innerHTML=fmt(s.tgt-s.pos,2)+'<small>°</small>';$('vVel').innerHTML=fmt(s.vel,0)+'<small>°/s</small>';
 $('vU').innerHTML=fmt((s.man?s.manU:s.u)*100,0)+'<small>%</small>';
 const iT=s.ina?s.mA.toFixed(0):'–',vT=s.ina?s.V.toFixed(2):'–';
 $('vI').innerHTML=iT+'<small>mA</small>';$('vV').innerHTML=vT+'<small>V</small>';
 $('manI').textContent=iT+' mA';$('manV').textContent=vT+' V';if(manPk)$('manPk').textContent=manPk.toFixed(0)+' mA';
 if(manOn&&!s.man&&Date.now()-manT0>1500){manOn=false;clearInterval(manT);manT=null;alert('Motor đã tự dừng vì ESP32 không nhận được lệnh giữ trong 2,5 s (WiFi chậm hoặc ESP32 khởi động lại). Bấm Chạy để chạy lại.')}
 if(lastUp>=0&&s.up+2<lastUp){const r=RST[s.rst]||('mã '+s.rst);rebootMsg='ESP32 vừa KHỞI ĐỘNG LẠI ('+new Date().toLocaleTimeString()+'). Lý do: '+r;alert(rebootMsg)}
 lastUp=s.up;
 $('btnMan').textContent=manOn?'Đang chạy…':'Chạy';
 const b=$('badge');b.textContent=s.man?'Chạy tay':s.state==1&&s.hold?'Đã tới đích · giữ':SN[s.state];b.className='badge '+SC[s.state];
 const m=$('msg');m.textContent=rebootMsg||s.msg;m.className='msg'+(s.state==3||rebootMsg?' fault':'');
 $('prog').style.width=s.prog+'%';$('btnTune').disabled=s.state==2;$('btnAbort').disabled=s.state!=2;
 if(s.state!=2)segSet('segMode',s.mode);
 const cal=s.state==4;$('calIdle').style.display=cal?'none':'';$('calAct').style.display=cal?'':'none';
 if(!cal)holdStop();
 $('cprNow').textContent=+s.cpr.toFixed(1);$('degPer').textContent=(360/s.cpr).toFixed(3);
 if(cal){$('calCnt').innerHTML=s.cal+'<small>xung</small>';$('calRev').textContent='≈ '+(Math.abs(s.cal)/s.cpr).toFixed(2)+' vòng theo thông số hiện tại ('+(+s.cpr.toFixed(1))+' xung/vòng)'}
 if((lastState==2||lastState==4)&&s.state!=lastState)loadP();
 lastState=s.state;
 if(s.m.id!==lastMid){lastMid=s.m.id;if(s.m.id>0){
  $('mTs').textContent=s.m.ts>=0?(s.m.ts/1000).toFixed(2)+' s':'không ổn định';$('mOs').textContent=s.m.os.toFixed(2)+'°';$('mFe').textContent=fmt(s.m.fe,2)+'°';
  $('mDesc').textContent=`${fmt(s.m.from,1)}° → ${fmt(s.m.to,1)}° · chế độ ${s.mode?'Quỹ đạo + PID':'PID thường'}`}}
}
let fails=0;   // số lần hỏi dữ liệu lỗi liên tiếp
function nextPoll(ms){setTimeout(poll,document.hidden?2000:ms)}   // tab đang ẩn -> hỏi thưa lại, nhường ESP32 cho tab đang xem
async function poll(){
 try{const c=new AbortController(),to=setTimeout(()=>c.abort(),4000);
  const r=await fetch(mq('/data?since='+seq),{signal:c.signal});clearTimeout(to);const d=await r.json();
  if(d.st.mi!==MOT){setTimeout(poll,10);return}   // dữ liệu của động cơ cũ (vừa bấm đổi động cơ) -> bỏ
  if(d.seq<seq)clearData();
  seq=d.seq;for(const x of d.s){T.push(x[0]);TG.push(x[1]);RF.push(x[2]);PS.push(x[3]);U.push(x[4]);I.push(x[5]);VB.push(x[6]);if(manOn&&Math.abs(x[5])>manPk)manPk=Math.abs(x[5])}
  if(T.length&&T[T.length-1]-T[0]>MAXKEEP){let k=0;const lim=T[T.length-1]-MAXKEEP;while(T[k]<lim)k++;T.splice(0,k);TG.splice(0,k);RF.splice(0,k);PS.splice(0,k);U.splice(0,k);I.splice(0,k);VB.splice(0,k)}
  if(d.s.length)dirty=true;status(d.st);ESrun(d.st.run);$('dot').className='dot on';$('connT').textContent='Đã kết nối';okT=Date.now();fails=0;nextPoll(100)
 }catch(e){fails++;if(fails>=2){$('dot').className='dot';$('connT').textContent='Mất kết nối – đang thử lại'}else $('connT').textContent='Chậm…';nextPoll(600)}
}

// ------------------ Biểu đồ (canvas, tự vẽ) ------------------
function css(v){return getComputedStyle(document.documentElement).getPropertyValue(v).trim()}
function nice(span,n){const r=span/n,p=Math.pow(10,Math.floor(Math.log10(r))),f=r/p;return (f<1.5?1:f<3?2:f<7?5:10)*p}
function lower(a,v){let lo=0,hi=a.length;while(lo<hi){const m=(lo+hi)>>1;if(a[m]<v)lo=m+1;else hi=m}return lo}
const PADL=46,PADR=10,PADT=8,PADB=20;
function chart(cv,series,opt){
 const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
 if(cv.width!==W*dpr||cv.height!==H*dpr){cv.width=W*dpr;cv.height=H*dpr}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,W,H);
 const tEnd=paused?pauseEnd:(T.length?T[T.length-1]:0),t0=tEnd-win*1000,i0=Math.max(0,lower(T,t0)-1),i1=paused?lower(T,tEnd+1):T.length;
 let lo=Infinity,hi=-Infinity;
 if(opt.range){lo=opt.range[0];hi=opt.range[1]}else{for(const s of series)for(let i=i0;i<i1;i++){const v=s.a[i];if(v<lo)lo=v;if(v>hi)hi=v}
  if(!isFinite(lo)){lo=-10;hi=10}const pad=Math.max((hi-lo)*0.08,opt.minSpan/2);const c=(hi+lo)/2;if(hi-lo<opt.minSpan){lo=c-opt.minSpan/2;hi=c+opt.minSpan/2}else{lo-=pad;hi+=pad}}
 const pw=W-PADL-PADR,ph=H-PADT-PADB,X=t=>PADL+(t-t0)/(win*1000)*pw,Y=v=>PADT+(hi-v)/(hi-lo)*ph;
 // lưới
 g.font='11px system-ui,sans-serif';g.lineWidth=1;const st=nice(hi-lo,opt.ticks);
 for(let v=Math.ceil(lo/st)*st;v<=hi+1e-9;v+=st){const y=Math.round(Y(v))+.5;g.strokeStyle=css(Math.abs(v)<1e-9?'--line':'--grid');g.beginPath();g.moveTo(PADL,y);g.lineTo(W-PADR,y);g.stroke();
  g.fillStyle=css('--tx3');g.textAlign='right';g.textBaseline='middle';g.fillText(opt.fmt(v),PADL-6,y)}
 g.textAlign='center';g.textBaseline='top';const ts=nice(win,5),tLast=T.length?T[T.length-1]:tEnd;
 for(let s=0;s<=win+1e-9;s+=ts){const x=X(tEnd-s*1000),rel=(tEnd-s*1000-tLast)/1000;g.fillStyle=css('--tx3');g.fillText(Math.abs(rel)<0.05?'bây giờ':(rel<0?'−':'')+(+Math.abs(rel).toFixed(ts<1?1:0))+'s',Math.min(Math.max(x,PADL+12),W-PADR-18),H-PADB+5)}
 g.fillStyle=css('--tx2');g.textAlign='left';g.fillText(opt.title,PADL+4,PADT+2);
 // đường
 g.save();g.beginPath();g.rect(PADL,PADT,pw,ph);g.clip();
 for(const s of series){g.strokeStyle=css(s.c);g.lineWidth=s.w||2;g.setLineDash(s.dash||[]);g.lineJoin='round';g.beginPath();
  let step=Math.max(1,Math.floor((i1-i0)/(pw*1.5)));
  for(let i=i0;i<i1;i+=step){const x=X(T[i]),y=Y(s.a[i]);if(i===i0)g.moveTo(x,y);else g.lineTo(x,y)}g.stroke()}
 g.setLineDash([]);
 if(hoverT!==null&&hoverT>=t0){const x=Math.round(X(hoverT))+.5;g.strokeStyle=css('--tx3');g.lineWidth=1;g.beginPath();g.moveTo(x,PADT);g.lineTo(x,PADT+ph);g.stroke();
  const k=Math.min(T.length-1,lower(T,hoverT));for(const s of series){if(s.dash)continue;g.fillStyle=css(s.c);g.strokeStyle=css('--card');g.lineWidth=2;g.beginPath();g.arc(X(T[k]),Y(s.a[k]),4,0,7);g.fill();g.stroke()}}
 g.restore();
 return {X,t0,tEnd};
}
let geo=null;
function draw(){
 if(dirty){dirty=false;
  geo=chart($('cA'),[{a:TG,c:'--tgt',dash:[5,4],w:1.5},{a:RF,c:'--ref'},{a:PS,c:'--pos'}],{title:'Góc (°)',fmt:v=>+v.toFixed(1),ticks:5,minSpan:10});
  chart($('cU'),[{a:U.map?U:[],c:'--u'}],{title:'PWM (%)',fmt:v=>Math.round(v*100),ticks:2,range:[-1.05,1.05]});
  {const tE=paused?pauseEnd:(T.length?T[T.length-1]:0),a=lower(T,tE-win*1000),b2=paused?lower(T,tE+1):T.length;let pk=0,sum=0,n=0;
   for(let i=a;i<b2;i++){const v=Math.abs(I[i]);if(v>pk)pk=v;if(T[i]>tE-1000){sum+=I[i];n++}}
   chart($('cI'),[{a:I,c:'--i'}],{title:`Dòng (mA) · đỉnh trong khung ${pk.toFixed(0)} mA · TB 1 s cuối khung ${n?(sum/n).toFixed(0):'–'} mA`,fmt:v=>Math.round(v),ticks:3,minSpan:200});
   let vmn=Infinity,vs=0,vn=0;for(let i=a;i<b2;i++){const v=VB[i];if(v==null)continue;if(v<vmn)vmn=v;if(T[i]>tE-1000){vs+=v;vn++}}
   chart($('cV'),[{a:VB,c:'--vb'}],{title:`Áp tải (V) · thấp nhất trong khung ${isFinite(vmn)?vmn.toFixed(2):'–'} V · TB 1 s cuối khung ${vn?(vs/vn).toFixed(2):'–'} V`,fmt:v=>+v.toFixed(2),ticks:3,minSpan:0.5})}
  tip()}
 requestAnimationFrame(draw)}
function tip(){const t=$('tip');if(hoverT===null||!T.length||!geo){t.style.display='none';return}
 const k=Math.min(T.length-1,lower(T,hoverT));const r=(T[k]-geo.tEnd)/1000;
 t.innerHTML=`<b>${r.toFixed(2)} s</b><br><i style="background:var(--tgt)"></i>Đích ${fmt(TG[k],2)}°<br><i style="background:var(--ref)"></i>Quỹ đạo ${fmt(RF[k],2)}°<br><i style="background:var(--pos)"></i>Thực ${fmt(PS[k],2)}°<br><i style="background:var(--u)"></i>PWM ${fmt(U[k]*100,0)}%<br><i style="background:var(--i)"></i>Dòng ${fmt(I[k],0)} mA<br><i style="background:var(--vb)"></i>Áp ${VB[k]!=null?VB[k].toFixed(2):'–'} V`;
 t.style.display='block';const x=geo.X(T[k]),w=$('cA').clientWidth;t.style.top='30px';
 if(x>w*0.6){t.style.left='';t.style.right=(w-x+12)+'px'}else{t.style.right='';t.style.left=(x+12)+'px'}}
function hover(e){const cv=e.currentTarget,rc=cv.getBoundingClientRect(),cx=(e.touches?e.touches[0].clientX:e.clientX)-rc.left;
 if(!geo||cx<PADL){hoverT=null}else hoverT=geo.t0+(cx-PADL)/(rc.width-PADL-PADR)*win*1000;dirty=true}
// Kéo chuột/ngón tay để giữ & xem lại, lăn chuột để đổi khung thời gian
let drag=null;
function dragStart(e){if(!T.length)return;const cv=e.currentTarget;drag={x:e.clientX,end:paused?pauseEnd:T[T.length-1],w:cv.clientWidth-PADL-PADR,cv};
 pauseEnd=drag.end;setPaused(true);cv.classList.add('drag');try{cv.setPointerCapture(e.pointerId)}catch(_){}}
function dragMove(e){if(!drag)return;const dt=(e.clientX-drag.x)/drag.w*win*1000;
 pauseEnd=Math.min(T[T.length-1],Math.max(T[0]+win*1000*0.2,drag.end-dt));dirty=true}
function dragEnd(){if(drag){drag.cv.classList.remove('drag');drag=null}}
function wheel(e){e.preventDefault();win=Math.min(300,Math.max(1,win*(e.deltaY>0?1.2:1/1.2)));segSet('segWin',win);dirty=true}
for(const id of ['cA','cU','cI','cV']){const c=$(id);c.addEventListener('pointerdown',dragStart);c.addEventListener('pointermove',dragMove);c.addEventListener('pointerup',dragEnd);c.addEventListener('pointercancel',dragEnd);c.addEventListener('wheel',wheel,{passive:false})}
for(const id of ['cA','cU','cI','cV']){const c=$(id);c.addEventListener('mousemove',hover);c.addEventListener('touchstart',hover,{passive:true});c.addEventListener('touchmove',hover,{passive:true});
 c.addEventListener('mouseleave',()=>{hoverT=null;dirty=true})}
window.addEventListener('resize',()=>dirty=true);
matchMedia('(prefers-color-scheme: dark)').addEventListener('change',()=>dirty=true);
segSet('segMot',MOT);document.title='PID Motor '+(MOT+1);setWin(10);setAg(1);setDir(1);loadP();poll();draw();
</script></body></html>)rawliteral";
