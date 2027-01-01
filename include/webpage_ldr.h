#pragma once
#include <Arduino.h>
// Trang web LDR / bám sáng — nhúng trong ESP32, không cần internet.
// Dữ liệu lấy từ /ldrdata, cài đặt qua /ldrparams + /ldrset, bật/tắt qua /ldrcmd, chỉnh motor qua /cmd.
// 2 trục: m=0 -> trục 1 (động cơ 1), m=1 -> trục 2 (động cơ 2).
static const char LDR_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bám sáng LDR</title>
<style>
:root{color-scheme:light;--bg:#f4f4f2;--card:#fcfcfb;--line:#e4e3de;--grid:#ecebe6;--tx:#0b0b0b;--tx2:#52514e;--tx3:#8a8983;
--acc:#2a78d6;--ok:#1a7f37;--warn:#b26b00;--bad:#c62828;--chip:#efeee9;--okbg:#dff0e3;--accbg:#dbe8f9;
--c1:#2a78d6;--c2:#eb6834;--c3:#1baf7a;--c4:#8b5cf6;--pos:#2a78d6;--tgt:#52514e}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:1180px;margin:0 auto;padding:12px 16px 40px}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin:4px 0 12px}
h1{font-size:18px;margin:0;font-weight:650;letter-spacing:-.01em}
.badge{padding:3px 10px;border-radius:99px;font-size:12px;font-weight:600;background:var(--chip);color:var(--tx2)}
.badge.s1{color:var(--ok)}.badge.s2{color:var(--acc)}.badge.s3{color:#fff;background:var(--warn)}.badge.s4{color:var(--warn)}
.dot{width:9px;height:9px;border-radius:50%;background:var(--bad);display:inline-block}.dot.on{background:var(--ok)}
.conn{margin-left:auto;font-size:12px;color:var(--tx3);display:flex;align-items:center;gap:6px}
a.nav{font-size:13px;font-weight:600;color:var(--acc);text-decoration:none;border:1px solid var(--line);background:var(--card);border-radius:8px;padding:6px 11px}
a.nav:hover{border-color:var(--acc)}
.msg{font-size:13px;color:var(--tx2);margin:-4px 0 12px;min-height:19px}.msg.fault{color:var(--bad);font-weight:600}
.tiles{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-bottom:12px}
.tile{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:10px 12px;position:relative}
.tile .k{font-size:12px;color:var(--tx2);display:flex;align-items:center;gap:6px}
.tile .k i{width:10px;height:10px;border-radius:3px;display:inline-block}
.tile .v{font-size:28px;font-weight:650;font-variant-numeric:tabular-nums;letter-spacing:-.02em}
.tile .v.na{font-size:15px;font-weight:500;color:var(--tx3);padding:9px 0 8px}
.tile .tag{position:absolute;top:9px;right:10px;font-size:11px;font-weight:700;border-radius:6px;padding:1px 7px;background:var(--acc);color:#fff;display:none}
.lbar{height:5px;background:var(--chip);border-radius:3px;overflow:hidden;margin-top:4px}.lbar b{display:block;height:100%;width:0;transition:width .15s}
.grid{display:grid;grid-template-columns:350px 1fr;gap:12px;align-items:start}
.col{display:flex;flex-direction:column;gap:12px;min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:14px;margin:0 0 10px;font-weight:650}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
input[type=number],select{width:100%;padding:8px 10px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--tx);font:inherit;font-variant-numeric:tabular-nums}
input:focus,select:focus{outline:2px solid var(--acc);outline-offset:-1px}
button{font:inherit;border:1px solid var(--line);background:var(--chip);color:var(--tx);border-radius:8px;padding:8px 12px;cursor:pointer;white-space:nowrap}
button:hover{border-color:var(--tx3)}button:disabled{opacity:.45;cursor:default}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.danger{color:var(--bad)}button.sm{padding:5px 9px;font-size:13px}
#btnTrack{width:100%;padding:13px;font-size:16px;font-weight:650}
#btnTrack.on{background:var(--card);color:var(--bad);border-color:var(--bad)}
.seg{display:flex;background:var(--chip);border-radius:9px;padding:3px;gap:3px}
.seg button{flex:1;border:0;background:transparent;padding:7px 6px;font-size:13px;color:var(--tx2)}
.seg button.on{background:var(--card);color:var(--tx);font-weight:600;box-shadow:0 1px 2px rgba(0,0,0,.12)}
.hint{font-size:12px;color:var(--tx3);margin-top:8px}
.ang{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:12px 0 10px}
.ang div{background:var(--bg);border-radius:8px;padding:8px}
.ang .k{font-size:11px;color:var(--tx2)}.ang .v{font-size:20px;font-weight:650;font-variant-numeric:tabular-nums}
.chips{display:grid;grid-template-columns:repeat(6,1fr);gap:6px}.chips button{padding:7px 0}
.params{display:grid;grid-template-columns:1fr 1fr;gap:8px 10px}
.params label,.lbl{font-size:12px;color:var(--tx2);display:block}
.params label span{color:var(--tx3)}
.lbl{margin:12px 0 5px}
.chk{display:flex;align-items:center;gap:7px;font-size:13px;margin-top:10px;cursor:pointer}
.chk input{width:16px;height:16px;margin:0}
.fld{display:flex;flex-direction:column;gap:3px}
#cdSet .params{grid-template-columns:minmax(0,1fr) minmax(0,1fr)}
.fh{display:flex;align-items:center;gap:6px;font-size:13px;color:var(--tx);font-weight:600}
.rng{font-size:12px;color:var(--tx2)}
button.info{width:22px;height:22px;padding:0;border-radius:50%;font-size:12px;font-weight:700;font-style:italic;font-family:Georgia,serif;line-height:1;color:var(--acc);background:var(--accbg);border:1px solid transparent;flex:none}
button.info[aria-expanded=true]{background:var(--acc);color:#fff}
.ex{display:none;font-size:12.5px;line-height:1.55;color:var(--tx2);background:var(--bg);border-radius:8px;padding:8px 10px;margin-top:4px}
.ex.on{display:block}
input.dirty,select.dirty{border-color:var(--warn);box-shadow:0 0 0 1px var(--warn)}
input.err{border-color:var(--bad);box-shadow:0 0 0 1px var(--bad)}
details.adv{margin-top:14px;border-top:1px solid var(--line);padding-top:10px}
details.adv summary{cursor:pointer;font-size:13px;font-weight:600;color:var(--tx2);padding:4px 0}
.smsg{font-size:13px;margin-top:10px;min-height:20px;line-height:1.5}
.smsg.ok{color:var(--ok)}.smsg.bad{color:var(--bad)}.smsg.warn{color:var(--warn)}
.card.flash{animation:fl 1.2s ease-out}
@keyframes fl{0%{border-color:var(--ok);box-shadow:0 0 0 2px var(--ok)}100%{border-color:var(--line);box-shadow:none}}
.dbig{display:flex;align-items:baseline;gap:10px;flex-wrap:wrap}
.dbig .v{font-size:34px;font-weight:700;font-variant-numeric:tabular-nums;letter-spacing:-.02em;line-height:1.1}
.dbig .s{font-size:13px;color:var(--tx2)}
.gauge{position:relative;height:38px;background:var(--chip);border-radius:9px;margin:12px 0 4px;overflow:hidden}
.gauge .z{position:absolute;top:0;bottom:0}
#gStop{background:var(--okbg)}#gL,#gR{background:var(--accbg)}
.gauge .mk{position:absolute;top:0;bottom:0;width:0;border-left:1px dashed var(--tx3)}
#g0{border-left:1px solid var(--tx3)}
#gN{position:absolute;top:3px;bottom:3px;width:4px;margin-left:-2px;border-radius:2px;background:var(--tx);transition:left .15s}
.gax{display:flex;justify-content:space-between;font-size:11px;color:var(--tx3);font-variant-numeric:tabular-nums}
.gside{display:flex;justify-content:space-between;gap:10px;font-size:12px;color:var(--tx2);margin-top:6px}
.gside b{font-weight:600;color:var(--tx)}
.chartbar{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:8px}
.chartbar .sp{flex:1}
.legend{display:flex;gap:14px;font-size:12px;color:var(--tx2);flex-wrap:wrap;flex-basis:100%;order:2}
.legend i{display:inline-block;width:16px;height:0;border-top:2px solid;vertical-align:middle;margin-right:5px}
.cv{position:relative}
canvas{width:100%;display:block;touch-action:pan-y}
#cL{height:230px}#cD{height:130px;margin-top:6px}#cP{height:110px;margin-top:6px}
.tip{position:absolute;pointer-events:none;background:var(--card);border:1px solid var(--line);border-radius:8px;padding:6px 9px;font-size:12px;
box-shadow:0 4px 14px rgba(0,0,0,.15);display:none;white-space:nowrap;font-variant-numeric:tabular-nums;z-index:2}
.tip i{display:inline-block;width:8px;height:8px;border-radius:2px;margin-right:5px}
.axsel{width:380px}.axsel button{font-size:14px;padding:7px 8px}.axsel small{font-weight:400;color:var(--tx3);margin-left:4px}
.both{display:flex;gap:8px;margin-top:8px}.both button{flex:1}
@media (max-width:900px){.grid{grid-template-columns:1fr}.col{display:contents}#cdTrack{order:1}#cdDiff{order:2}#cdChart{order:3}#cdSet{order:4}}
@media (max-width:600px){.axsel{width:100%;order:5}.tiles{grid-template-columns:repeat(2,1fr)}.tile .v{font-size:24px}#cL{height:200px}}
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

<header><h1>Bám sáng · LDR</h1><div class="seg axsel" id="segAx"><button data-v="0" onclick="setAx(0)">Trục 1 · động cơ 1<small id="as0"></small></button><button data-v="1" onclick="setAx(1)">Trục 2 · động cơ 2<small id="as1"></small></button></div><span id="badge" class="badge">…</span>
<span class="conn"><span id="dot" class="dot"></span><span id="connT">Đang kết nối</span></span>
<a class="nav" href="/wifi">WiFi</a><a class="nav" href="/pump">Tưới cây</a><a class="nav" href="/enc">Encoder</a><a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/pid">Trang PID</a></header>
<div id="msg" class="msg"></div>

<div class="tiles" id="tiles"></div>

<div class="grid">
<div class="col">
 <div class="card" id="cdTrack"><h2 id="hTrack">Chế độ bám sáng</h2>
  <button id="btnTrack" class="pri" onclick="toggleTrack()">Bật bám sáng</button>
  <div class="both"><button onclick="trackAll(1)">Bật cả 2 trục</button><button class="danger" onclick="trackAll(0)">Tắt cả 2 trục</button></div>
  <div class="ang"><div><div class="k">Góc hiện tại</div><div class="v" id="vPos">–</div></div><div><div class="k">Góc đích</div><div class="v" id="vTgt">–</div></div></div>
  <div class="lbl" style="margin-top:0">Chỉnh tay vị trí motor (độ):</div>
  <div class="chips"><button onclick="cmd('jog=-15')">−15</button><button onclick="cmd('jog=-5')">−5</button><button onclick="cmd('jog=-1')">−1</button><button onclick="cmd('jog=1')">+1</button><button onclick="cmd('jog=5')">+5</button><button onclick="cmd('jog=15')">+15</button></div>
  <div class="row" style="margin-top:8px"><button class="danger" onclick="cmd('stop=1')">Ngắt motor</button><button onclick="cmd('zero=1')">Đặt vị trí này = 0°</button></div>
  <div class="hint">Thử hướng: bật bám sáng rồi che bớt 1 LDR (hoặc rọi đèn). Motor phải quay về phía LDR sáng hơn; nếu quay ngược thì đổi <b>Hướng quay</b> bên dưới.</div>
 </div>

 <div class="card" id="cdSet"><h2 id="hSet">Cài đặt bám sáng</h2>
  <div class="params">
   <div class="fld"><div class="fh"><label for="p_ths">Ngưỡng bắt đầu quay</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_ths" aria-label="Giải thích: Ngưỡng bắt đầu quay" onclick="exTog('ths')">i</button></div><input type="number" id="p_ths" min="1" max="4095" step="1"><div class="rng">Cho phép 1 – 4095 · thường 150 – 400</div><div class="ex" id="ex_ths">Độ chênh sáng giữa 2 LDR (|A − B|, thang 0–4095) phải vượt mức này thì motor mới bắt đầu quay. <b>Nhỏ</b> → bám sát hơn nhưng dễ quay lắt nhắt vì nhiễu. <b>Lớn</b> → ổn định hơn nhưng lệch nhiều mới chỉnh. Cách chọn: để bám sáng tắt, xem biểu đồ A − B dao động bao nhiêu khi đứng yên, đặt ngưỡng khoảng 3 lần mức dao động đó.</div></div>
   <div class="fld"><div class="fh"><label for="p_thp">Ngưỡng dừng</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_thp" aria-label="Giải thích: Ngưỡng dừng" onclick="exTog('thp')">i</button></div><input type="number" id="p_thp" min="0" max="4095" step="1"><div class="rng">Cho phép 0 – ngưỡng bắt đầu · thường 40–60 % ngưỡng bắt đầu</div><div class="ex" id="ex_thp">Khi đang quay, |A − B| giảm xuống dưới mức này thì motor dừng. Phải nhỏ hơn ngưỡng bắt đầu; khoảng cách giữa 2 ngưỡng giúp motor không bật/tắt liên tục. Thường đặt 40–60 % ngưỡng bắt đầu.</div></div>
   <div class="fld"><div class="fh"><label for="p_spd">Tốc độ bám (°/s)</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_spd" aria-label="Giải thích: Tốc độ bám (°/s)" onclick="exTog('spd')">i</button></div><input type="number" id="p_spd" min="0.1" max="360" step="any"><div class="rng">Cho phép 0,1 – 360 · thường 2 – 15</div><div class="ex" id="ex_spd">Góc đích được dời đi bao nhiêu độ mỗi giây khi đang bám. Mặt trời chỉ đi khoảng 0,25°/phút nên không cần nhanh. <b>Quá lớn</b> → vượt qua điểm cân bằng rồi quay ngược lại (lắc qua lắc lại). Không thể nhanh hơn "Vận tốc tối đa" đặt ở trang PID.</div></div>
   <div class="fld" style="grid-column:1/-1"><div class="fh"><span>Hướng quay</span><button type="button" class="info" aria-expanded="false" aria-controls="ex_inv" aria-label="Giải thích: Hướng quay" onclick="exTog('inv')">i</button></div>
    <div class="seg" id="segInv"><button data-v="0" onclick="setInv(0)">A &gt; B → chiều +</button><button data-v="1" onclick="setInv(1)">A &gt; B → chiều −</button></div><div class="ex" id="ex_inv">Chọn chiều quay khi LDR A sáng hơn B. Nếu bật bám sáng mà motor quay xa khỏi nguồn sáng thì đổi lựa chọn này. Có hiệu lực ngay, bấm "Áp dụng + Lưu" để giữ sau khi tắt nguồn.</div></div>
  </div>
  <details class="adv"><summary>Nâng cao: cặp LDR, lọc nhiễu, giới hạn góc, tự bật</summary>
   <div class="params" style="margin-top:8px">
    <div class="fld"><div class="fh"><label for="s_a">LDR A</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_pair" aria-label="Giải thích: cặp LDR" onclick="exTog('pair')">i</button></div><select id="s_a"></select></div>
    <div class="fld"><div class="fh"><label for="s_b">LDR B</label></div><select id="s_b"></select></div>
   </div>
   <div class="ex" id="ex_pair">2 LDR được so sánh để điều khiển trục này. Mặc định: trục 1 dùng LDR 1 – LDR 3, trục 2 dùng LDR 2 – LDR 4. Chỉ đổi khi đấu dây LDR khác mặc định.</div>
   <div class="params" style="margin-top:10px">
    <div class="fld"><div class="fh"><label for="p_flt">Lọc nhiễu LDR (ms)</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_flt" aria-label="Giải thích: Lọc nhiễu LDR (ms)" onclick="exTog('flt')">i</button></div><input type="number" id="p_flt" min="0" max="5000" step="1"><div class="rng">Cho phép 0 – 5000 · thường 100 – 500</div><div class="ex" id="ex_flt">Làm mượt giá trị LDR trước khi so sánh (hằng số thời gian). 0 = không lọc. <b>Lớn</b> → bớt nhiễu (đèn nhấp nháy, mây) nhưng phản ứng chậm hơn, dễ quay lố. Gợi ý 100–500 ms.</div></div>
    <div></div>
   </div>
   <div class="fh" style="margin-top:12px"><label class="chk" style="margin:0"><input type="checkbox" id="p_lim">Giới hạn góc quay</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_lim" aria-label="Giải thích: giới hạn góc" onclick="exTog('lim')">i</button></div>
   <div class="ex" id="ex_lim">Không cho trục quay ra ngoài khoảng góc này (tính từ vị trí đã "Đặt vị trí này = 0°"), tránh xoắn đứt dây. Chạm giới hạn thì trục đứng lại và trạng thái báo "Chạm giới hạn".</div>
   <div class="params" style="margin-top:6px"><div class="fld"><label for="p_min" class="rng">Góc nhỏ nhất (°)</label><input type="number" id="p_min" min="-100000" step="any"></div><div class="fld"><label for="p_max" class="rng">Góc lớn nhất (°)</label><input type="number" id="p_max" min="-100000" step="any"></div></div>
   <div class="fh" style="margin-top:12px"><label class="chk" style="margin:0"><input type="checkbox" id="p_auto">Tự bật bám sáng khi cấp nguồn</label><button type="button" class="info" aria-expanded="false" aria-controls="ex_auto" aria-label="Giải thích: tự bật" onclick="exTog('auto')">i</button></div>
   <div class="ex" id="ex_auto">Cấp nguồn xong là tự bật bám sáng trục này, không cần mở web. Chỉ nên bật khi đã chỉnh xong hướng quay và giới hạn góc.</div>
  </details>
  <div class="row" style="margin-top:14px"><button class="pri" id="bAp" onclick="applyP(0)">Áp dụng</button><button id="bSv" onclick="applyP(1)">Áp dụng + Lưu</button><button onclick="reloadP()">Đọc lại</button><button class="danger" onclick="defP()">Mặc định</button></div>
  <div class="smsg" id="sMsg" role="status" aria-live="polite"></div>
  <div class="hint">"Áp dụng" có hiệu lực ngay nhưng mất khi tắt nguồn. "Áp dụng + Lưu" giữ lại sau khi tắt nguồn. Ô viền cam = đã sửa nhưng chưa áp dụng.</div>
 </div>
</div>

<div class="col">
 <div class="card" id="cdDiff"><h2 id="hDiff">Chênh lệch A − B</h2>
  <div class="dbig"><span class="v" id="vD">–</span><span class="s" id="vDs"></span></div>
  <div class="gauge"><div class="z" id="gL"></div><div class="z" id="gR"></div><div class="z" id="gStop"></div>
   <div class="mk" id="gm1"></div><div class="mk" id="gm2"></div><div class="mk" id="g0"></div><div id="gN"></div></div>
  <div class="gax"><span id="gaxL">–</span><span>0</span><span id="gaxR">–</span></div>
  <div class="gside"><span id="gsL">–</span><span id="gsR" style="text-align:right">–</span></div>
  <div class="hint">Vùng xanh lá: nhỏ hơn ngưỡng dừng. Vùng xanh dương: vượt ngưỡng bắt đầu quay.</div>
 </div>

 <div class="card" id="cdChart">
  <div class="chartbar">
   <div class="legend" id="legend"></div>
   <span style="font-size:14px;font-weight:650">Biểu đồ theo thời gian</span><span class="sp"></span>
   <div class="seg" id="segWin" style="width:180px"><button data-v="30" onclick="setWin(30)">30s</button><button data-v="120" onclick="setWin(120)">2 phút</button><button data-v="600" onclick="setWin(600)">10 phút</button></div>
   <button class="sm" id="btnPause" onclick="togglePause()">Tạm dừng</button><button class="sm" onclick="clearData()">Xoá</button><button class="sm" onclick="csv()">Tải CSV</button>
  </div>
  <div class="cv"><canvas id="cL"></canvas><canvas id="cD"></canvas><canvas id="cP"></canvas><div class="tip" id="tip"></div></div>
 </div>
</div>
</div></div>

<script>
const $=id=>document.getElementById(id);
const N=4,COL=['--c1','--c2','--c3','--c4'],KEEP=600000;
let AX=0;try{AX=+(localStorage.getItem('ax')||0)===1?1:0}catch(_){}   // trục đang xem: 0 = động cơ 1, 1 = động cơ 2
// D/PS/TG lưu cho CẢ 2 trục: D[0] = trục 1, D[1] = trục 2
let T=[],V=[[],[],[],[]],D=[[],[]],PS=[[],[]],TG=[[],[]],win=30,paused=false,pauseEnd=0,dirty=true,hoverT=null,par=null,pins=[-1,-1,-1,-1],on=false,lastT=-1,gR=0,geo=null;
function fmt(v,d){return (v>=0?'':'−')+Math.abs(v).toFixed(d)}
function mq(u){return u+(u.includes('?')?'&':'?')+'m='+AX}
function cmd(q){if(/target|jog|home/.test(q))ESrun(1);return fetch(mq('/cmd?'+q)).catch(()=>{})}
function setAx(a){if(a===AX)return;AX=a;try{localStorage.setItem('ax',a)}catch(_){}axUI();par=null;gR=0;loadP();dirty=true}
function axUI(){segSet('segAx',AX);$('hTrack').textContent='Chế độ bám sáng — trục '+(AX+1)+' (động cơ '+(AX+1)+')';
 $('hSet').textContent='Cài đặt bám sáng — trục '+(AX+1);$('hDiff').textContent='Trục '+(AX+1)+': chênh lệch A − B';document.title='Bám sáng trục '+(AX+1)}
function segSet(id,v){for(const b of $(id).children)b.classList.toggle('on',b.dataset.v==String(v))}

// ---- ô LDR ----
let tl='';for(let i=0;i<N;i++)tl+=`<div class="tile"><span class="tag" id="tg${i}"></span><div class="k"><i style="background:var(${COL[i]})"></i><span id="lk${i}">LDR ${i+1}</span></div><div class="v" id="lv${i}">–</div><div class="lbar"><b id="lb${i}" style="background:var(${COL[i]})"></b></div></div>`;
$('tiles').innerHTML=tl;
function pinTxt(i){return pins[i]>=0?'GPIO'+pins[i]:'chưa gắn'}
function buildSel(){let lg='';for(const id of ['s_a','s_b']){const s=$(id),cur=s.value;let h='';for(let i=0;i<N;i++)h+=`<option value="${i}"${pins[i]<0?' disabled':''}>LDR ${i+1} (${pinTxt(i)})</option>`;s.innerHTML=h;if(cur!=='')s.value=cur}
 for(let i=0;i<N;i++)if(pins[i]>=0)lg+=`<span><i style="border-color:var(${COL[i]})"></i>LDR ${i+1}</span>`;$('legend').innerHTML=lg}

// ---- cài đặt ----
const PK=['ths','thp','spd','flt','min','max'];
function showP(p){par=p;for(const k of PK){const e=$('p_'+k);if(document.activeElement!==e)e.value=+(+p[k]).toFixed(2)}
 if(document.activeElement!==$('s_a'))$('s_a').value=p.a;if(document.activeElement!==$('s_b'))$('s_b').value=p.b;
 $('p_lim').checked=!!p.lim;$('p_auto').checked=!!p.auto;segSet('segInv',p.inv);
 for(let i=0;i<N;i++){const t=$('tg'+i);t.style.display=(i==p.a||i==p.b)?'block':'none';t.textContent=i==p.a?'A':'B'}
 const dA=p.inv?'−':'+',dB=p.inv?'+':'−';
 $('gsL').innerHTML=`B lớn hơn A → quay <b>chiều ${dB}</b>`;$('gsR').innerHTML=`A lớn hơn B → quay <b>chiều ${dA}</b>`;dirty=true}
function loadP(){return fetch(mq('/ldrparams')).then(r=>r.json()).then(p=>{if(p.m===AX)showP(p)}).catch(()=>{})}
const LBL={ths:'Ngưỡng bắt đầu quay',thp:'Ngưỡng dừng',spd:'Tốc độ bám',flt:'Lọc nhiễu',min:'Góc nhỏ nhất',max:'Góc lớn nhất'};
const RNG={ths:[1,4095],thp:[0,4095],spd:[0.1,360],flt:[0,5000]};
function hhmm(){return new Date().toLocaleTimeString('vi-VN')}
function smsg(cls,h){const e=$('sMsg');e.className='smsg '+cls;e.innerHTML=h}
function exTog(k){const e=$('ex_'+k),b=document.querySelector(`button.info[aria-controls="ex_${k}"]`),on=!e.classList.contains('on');e.classList.toggle('on',on);if(b)b.setAttribute('aria-expanded',on)}
function nv(v){return Math.round(+v*100)/100}
function curVals(){const o={};for(const k of PK)o[k]=$('p_'+k).value;o.a=$('s_a').value;o.b=$('s_b').value;o.lim=$('p_lim').checked?1:0;o.auto=$('p_auto').checked?1:0;return o}
function markDirty(){if(!par)return;let n=0;
 for(const k of PK){const e=$('p_'+k),d=e.value!==''&&nv(e.value)!==nv(par[k]);e.classList.toggle('dirty',d);n+=d}
 for(const [id,k] of [['s_a','a'],['s_b','b']]){const d=$(id).value!==String(par[k]);$(id).classList.toggle('dirty',d);n+=d}
 for(const k of ['lim','auto']){const d=($('p_'+k).checked?1:0)!==(par[k]?1:0);n+=d}
 if(n)smsg('warn',`Có ${n} thay đổi chưa áp dụng.`);else if($('sMsg').classList.contains('warn'))smsg('','')}
function flash(){const c=$('cdSet');c.classList.remove('flash');void c.offsetWidth;c.classList.add('flash')}
function reloadP(){loadP().then(()=>{markDirty();smsg('ok','✓ Đã đọc lại cài đặt đang chạy trên ESP32 lúc '+hhmm())})}
function defP(){if(!confirm('Về cài đặt bám sáng mặc định? (chưa lưu, bấm "Áp dụng + Lưu" nếu muốn giữ)'))return;
 fetch(mq('/ldrset?defaults=1')).then(r=>r.json()).then(p=>{showP(p);markDirty();flash();smsg('ok','✓ Đã về mặc định lúc '+hhmm()+' (chưa lưu)')}).catch(()=>smsg('bad','✗ Không gửi được (mất kết nối?)'))}
document.addEventListener('input',e=>{if(e.target.closest&&e.target.closest('#cdSet')){e.target.classList.remove('err');markDirty()}});
document.addEventListener('change',e=>{if(e.target.closest&&e.target.closest('#cdSet'))markDirty()});
function applyP(save){const a=$('s_a').value,b=$('s_b').value,errs=[];
 for(const k of PK)$('p_'+k).classList.remove('err');
 if(a===b)errs.push('LDR A và LDR B phải khác nhau');
 for(const k of PK){const e=$('p_'+k),v=e.value;if(v===''||isNaN(+v)){errs.push(LBL[k]+': chưa nhập số');e.classList.add('err');continue}
  const r=RNG[k];if(r&&(+v<r[0]||+v>r[1])){errs.push(`${LBL[k]} phải từ ${String(r[0]).replace('.',',')} đến ${r[1]}`);e.classList.add('err')}}
 if(!errs.length&&+$('p_thp').value>+$('p_ths').value){errs.push('Ngưỡng dừng phải nhỏ hơn hoặc bằng ngưỡng bắt đầu quay');$('p_thp').classList.add('err')}
 if(errs.length){smsg('bad','✗ Chưa gửi: '+errs.join(' · '));return}
 const sent=curVals();
 let q=PK.map(k=>k+'='+encodeURIComponent(sent[k])).join('&')+'&a='+a+'&b='+b+'&lim='+sent.lim+'&auto='+sent.auto;if(save)q+='&save=1';
 const bt=$(save?'bSv':'bAp'),bl=bt.textContent;bt.disabled=true;bt.textContent='Đang gửi…';smsg('','Đang gửi…');
 fetch(mq('/ldrset?'+q)).then(r=>r.json()).then(p=>{showP(p);
  const fix=PK.filter(k=>nv(sent[k])!==nv(p[k])).map(k=>`${LBL[k]} ${sent[k]} → ${nv(p[k])}`);
  const t=hhmm();let h,cls='ok';
  if(save&&p.sv===0){cls='bad';h='✗ Đã áp dụng nhưng <b>LƯU VÀO BỘ NHỚ BỊ LỖI</b> lúc '+t+'. Thử bấm lại.'}
  else if(save)h='✓ Đã áp dụng và <b>lưu vào bộ nhớ</b> lúc '+t+' (giữ sau khi tắt nguồn).';
  else h='✓ Đã áp dụng lúc '+t+'. <b>Chưa lưu</b>: tắt nguồn sẽ về cài đặt cũ.';
  if(fix.length)h+='<br>ESP32 đã chỉnh lại: '+fix.join(' · ');
  markDirty();smsg(cls,h);if(cls==="ok")flash()})
 .catch(()=>smsg('bad','✗ Không gửi được, cài đặt <b>chưa</b> được áp dụng (mất kết nối?)'))
 .finally(()=>{bt.disabled=false;bt.textContent=bl})}
function setInv(v){segSet('segInv',v);fetch(mq('/ldrset?inv='+v)).then(r=>r.json()).then(p=>{showP(p);markDirty();flash();smsg('ok','✓ Đã đổi hướng quay lúc '+hhmm()+'. <b>Chưa lưu</b>: bấm "Áp dụng + Lưu" để giữ sau khi tắt nguồn.')}).catch(()=>smsg('bad','✗ Không gửi được (mất kết nối?)'))}
function trackAll(v){fetch('/ldrcmd?all=1&track='+v).then(r=>r.json()).then(r=>{if(!r.ok)setTimeout(()=>alert('Có trục không bật được: '+$('msg').textContent),300)}).catch(()=>{})}
function toggleTrack(){fetch(mq('/ldrcmd?track='+(on?0:1))).then(r=>r.json()).then(r=>{if(!r.ok)setTimeout(()=>alert($('msg').textContent||'Không bật được bám sáng'),300)}).catch(()=>{})}

// ---- cập nhật trạng thái ----
function gauge(d){if(!par)return;const ths=par.ths,thp=par.thp;
 let R=Math.min(4095,Math.max(ths*2,Math.abs(d)*1.25,100));gR=gR?(R>gR?R:gR*0.97+R*0.03):R;R=gR;
 const X=v=>Math.max(0,Math.min(100,50+v/R*50));
 $('gStop').style.left=X(-thp)+'%';$('gStop').style.width=(X(thp)-X(-thp))+'%';
 $('gL').style.left='0';$('gL').style.width=X(-ths)+'%';$('gR').style.left=X(ths)+'%';$('gR').style.width=(100-X(ths))+'%';
 $('gm1').style.left=X(-ths)+'%';$('gm2').style.left=X(ths)+'%';$('g0').style.left='50%';$('gN').style.left=X(d)+'%';
 $('gaxL').textContent='−'+Math.round(R);$('gaxR').textContent='+'+Math.round(R)}
const SHORT=['tắt','cân bằng','đang quay','giới hạn','chờ motor'];
function status(S){
 for(let k=0;k<2;k++){const x=S.ax[k];$('as'+k).textContent='· '+(x.man?'chạy tay':x.cs==3?'LỖI':x.on?SHORT[x.ts]:'tắt')}
 const s=Object.assign({v:S.v,pin:S.pin},S.ax[AX]);
 if(String(s.pin)!==String(pins)){pins=s.pin;buildSel();if(par)showP(par)}
 for(let i=0;i<N;i++){const v=s.v[i],e=$('lv'+i);$('lk'+i).textContent='LDR '+(i+1)+' · '+pinTxt(i);
  if(v<0){e.textContent='chưa gắn';e.className='v na';$('lb'+i).style.width='0'}else{e.textContent=Math.round(v);e.className='v';$('lb'+i).style.width=(v/40.95)+'%'}}
 $('vD').textContent=fmt(s.d,0);
 $('vDs').textContent=par?(Math.abs(s.d)>par.ths?'vượt ngưỡng quay ('+par.ths+')':Math.abs(s.d)<par.thp?'dưới ngưỡng dừng ('+par.thp+')':'giữa 2 ngưỡng'):'';
 gauge(s.d);
 on=!!s.on;const b=$('btnTrack');b.textContent=(on?'Tắt bám sáng trục ':'Bật bám sáng trục ')+(AX+1);b.className=on?'on':'pri';
 const bd=$('badge');bd.textContent=s.on?(s.ts==2?(s.mv>0?'Đang quay chiều +':'Đang quay chiều −'):s.tsn):'Bám sáng: tắt';bd.className='badge'+(s.on?' s'+s.ts:'');
 const m=$('msg');if(s.cs==3){m.textContent='Động cơ '+(AX+1)+': '+s.cmsg;m.className='msg fault'}else{m.textContent='Trục '+(AX+1)+': '+(s.man?'động cơ đang chạy tay (trang PID)':s.msg);m.className='msg'}
 $('vPos').textContent=fmt(s.pos,1)+'°';$('vTgt').textContent=fmt(s.tgt,1)+'°'}
let fails=0;   // số lần hỏi dữ liệu lỗi liên tiếp
function nextPoll(ms){setTimeout(poll,document.hidden?2000:ms)}   // tab đang ẩn -> hỏi thưa lại, nhường ESP32 cho tab đang xem
async function poll(){
 try{const c=new AbortController(),to=setTimeout(()=>c.abort(),4000);
  const r=await fetch('/ldrdata',{signal:c.signal});clearTimeout(to);const s=await r.json();
  if(s.t<lastT)clearData();
  if(s.t!==lastT){lastT=s.t;T.push(s.t);for(let i=0;i<N;i++)V[i].push(s.v[i]<0?NaN:s.v[i]);
   for(let k=0;k<2;k++){D[k].push(s.ax[k].d);PS[k].push(s.ax[k].pos);TG[k].push(s.ax[k].tgt)}dirty=true;
   if(T[T.length-1]-T[0]>KEEP){let k=0;const lim=T[T.length-1]-KEEP;while(T[k]<lim)k++;T.splice(0,k);for(const a of [...V,...D,...PS,...TG])a.splice(0,k)}}
  status(s);ESrun(s.run);$('dot').className='dot on';$('connT').textContent='Đã kết nối';fails=0;nextPoll(150)
 }catch(e){fails++;if(fails>=2){$('dot').className='dot';$('connT').textContent='Mất kết nối – đang thử lại'}else $('connT').textContent='Chậm…';nextPoll(700)}}

// ---- biểu đồ ----
function setWin(w){win=w;segSet('segWin',w);dirty=true}
function togglePause(){paused=!paused;pauseEnd=T.length?T[T.length-1]:0;$('btnPause').textContent=paused?'Tiếp tục':'Tạm dừng';dirty=true}
function clearData(){T=[];V=[[],[],[],[]];D=[[],[]];PS=[[],[]];TG=[[],[]];dirty=true}
function csv(){let s='t_ms,ldr1,ldr2,ldr3,ldr4,truc1_a_tru_b,truc1_goc_thuc,truc1_goc_dich,truc2_a_tru_b,truc2_goc_thuc,truc2_goc_dich\n';
 for(let i=0;i<T.length;i++)s+=[T[i],V[0][i],V[1][i],V[2][i],V[3][i],D[0][i],PS[0][i],TG[0][i],D[1][i],PS[1][i],TG[1][i]].join(',')+'\n';
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([s],{type:'text/csv'}));a.download='ldr.csv';a.click()}
function css(v){return getComputedStyle(document.documentElement).getPropertyValue(v).trim()}
function nice(span,n){const r=span/n,p=Math.pow(10,Math.floor(Math.log10(r))),f=r/p;return (f<1.5?1:f<3?2:f<7?5:10)*p}
function lower(a,v){let lo=0,hi=a.length;while(lo<hi){const m=(lo+hi)>>1;if(a[m]<v)lo=m+1;else hi=m}return lo}
const PADL=46,PADR=10,PADT=8,PADB=20;
function tlabel(s){return s===0?'bây giờ':s<60?'−'+s+'s':'−'+(s/60)+'p'}
function chart(cv,series,opt){
 const dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.clientHeight;
 if(cv.width!==W*dpr||cv.height!==H*dpr){cv.width=W*dpr;cv.height=H*dpr}
 const g=cv.getContext('2d');g.setTransform(dpr,0,0,dpr,0,0);g.clearRect(0,0,W,H);
 const tEnd=paused?pauseEnd:(T.length?T[T.length-1]:0),t0=tEnd-win*1000,i0=Math.max(0,lower(T,t0)-1),i1=paused?lower(T,tEnd+1):T.length;
 let lo=Infinity,hi=-Infinity;
 if(opt.range){lo=opt.range[0];hi=opt.range[1]}else{for(const s of series)for(let i=i0;i<i1;i++){const v=s.a[i];if(v<lo)lo=v;if(v>hi)hi=v}
  for(const h of opt.hl||[]){if(h.v<lo)lo=h.v;if(h.v>hi)hi=h.v}
  if(!isFinite(lo)){lo=-10;hi=10}const c=(hi+lo)/2;if(hi-lo<opt.minSpan){lo=c-opt.minSpan/2;hi=c+opt.minSpan/2}else{const p=(hi-lo)*0.08;lo-=p;hi+=p}}
 const pw=W-PADL-PADR,ph=H-PADT-PADB,X=t=>PADL+(t-t0)/(win*1000)*pw,Y=v=>PADT+(hi-v)/(hi-lo)*ph;
 g.font='11px system-ui,sans-serif';g.lineWidth=1;const st=nice(hi-lo,opt.ticks);
 for(let v=Math.ceil(lo/st)*st;v<=hi+1e-9;v+=st){const y=Math.round(Y(v))+.5;g.strokeStyle=css(Math.abs(v)<1e-9?'--line':'--grid');g.beginPath();g.moveTo(PADL,y);g.lineTo(W-PADR,y);g.stroke();
  g.fillStyle=css('--tx3');g.textAlign='right';g.textBaseline='middle';g.fillText(opt.fmt(v),PADL-6,y)}
 g.textAlign='center';g.textBaseline='top';const ts=win<=30?5:win<=120?20:120;
 for(let s=0;s<=win;s+=ts){const x=X(tEnd-s*1000);if(s>0&&x>W-PADR-62)continue;g.fillStyle=css('--tx3');g.fillText(tlabel(s),Math.min(Math.max(x,PADL+14),W-PADR-20),H-PADB+5)}
 g.fillStyle=css('--tx2');g.textAlign='left';g.fillText(opt.title,PADL+4,PADT+2);
 g.save();g.beginPath();g.rect(PADL,PADT,pw,ph);g.clip();
 for(const h of opt.hl||[]){const y=Math.round(Y(h.v))+.5;g.strokeStyle=css(h.c);g.setLineDash([4,4]);g.lineWidth=1;g.beginPath();g.moveTo(PADL,y);g.lineTo(W-PADR,y);g.stroke()}
 for(const s of series){g.strokeStyle=css(s.c);g.lineWidth=s.w||2;g.setLineDash(s.dash||[]);g.lineJoin='round';g.beginPath();
  const step=Math.max(1,Math.floor((i1-i0)/(pw*1.5)));let pen=false;
  for(let i=i0;i<i1;i+=step){const v=s.a[i];if(isNaN(v)){pen=false;continue}const x=X(T[i]),y=Y(v);if(!pen){g.moveTo(x,y);pen=true}else g.lineTo(x,y)}g.stroke()}
 g.setLineDash([]);
 if(hoverT!==null&&hoverT>=t0&&T.length){const x=Math.round(X(hoverT))+.5;g.strokeStyle=css('--tx3');g.lineWidth=1;g.beginPath();g.moveTo(x,PADT);g.lineTo(x,PADT+ph);g.stroke()}
 g.restore();return {X,t0,tEnd}}
function draw(){
 if(dirty){dirty=false;const ls=[];for(let i=0;i<N;i++)if(pins[i]>=0)ls.push({a:V[i],c:COL[i]});
  geo=chart($('cL'),ls,{title:'Giá trị LDR (0–4095)',fmt:v=>Math.round(v),ticks:4,range:[0,4095]});
  const th=par?par.ths:0,tp=par?par.thp:0;
  chart($('cD'),[{a:D[AX],c:'--tx'}],{title:'Trục '+(AX+1)+': A − B (nét đứt: ngưỡng quay / dừng)',fmt:v=>Math.round(v),ticks:3,minSpan:200,
   hl:par?[{v:th,c:'--acc'},{v:-th,c:'--acc'},{v:tp,c:'--ok'},{v:-tp,c:'--ok'}]:[]});
  chart($('cP'),[{a:TG[AX],c:'--tgt',dash:[5,4],w:1.5},{a:PS[AX],c:'--pos'}],{title:'Góc động cơ '+(AX+1)+' (°) — nét đứt: góc đích',fmt:v=>+v.toFixed(1),ticks:2,minSpan:10});
  tip()}
 requestAnimationFrame(draw)}
function tip(){const t=$('tip');if(hoverT===null||!T.length||!geo){t.style.display='none';return}
 const k=Math.min(T.length-1,lower(T,hoverT)),r=(T[k]-geo.tEnd)/1000;let h=`<b>${r.toFixed(1)} s</b>`;
 for(let i=0;i<N;i++)if(pins[i]>=0)h+=`<br><i style="background:var(${COL[i]})"></i>LDR ${i+1}: ${isNaN(V[i][k])?'–':Math.round(V[i][k])}`;
 for(let a=0;a<2;a++)h+=`<br>Trục ${a+1}: A − B ${fmt(D[a][k],0)} · góc ${fmt(PS[a][k],1)}° (đích ${fmt(TG[a][k],1)}°)`;
 t.innerHTML=h;t.style.display='block';const x=geo.X(T[k]),w=$('cL').clientWidth;t.style.top='30px';
 if(x>w*0.6){t.style.left='';t.style.right=(w-x+12)+'px'}else{t.style.right='';t.style.left=(x+12)+'px'}}
function hover(e){const cv=e.currentTarget,rc=cv.getBoundingClientRect(),cx=(e.touches?e.touches[0].clientX:e.clientX)-rc.left;
 if(!geo||cx<PADL)hoverT=null;else hoverT=geo.t0+(cx-PADL)/(rc.width-PADL-PADR)*win*1000;dirty=true}
for(const id of ['cL','cD','cP']){const c=$(id);c.addEventListener('mousemove',hover);c.addEventListener('touchstart',hover,{passive:true});c.addEventListener('touchmove',hover,{passive:true});
 c.addEventListener('mouseleave',()=>{hoverT=null;dirty=true})}
window.addEventListener('resize',()=>dirty=true);
matchMedia('(prefers-color-scheme: dark)').addEventListener('change',()=>dirty=true);
axUI();buildSel();setWin(30);loadP();poll();draw();
</script></body></html>)rawliteral";
