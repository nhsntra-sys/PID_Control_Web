#pragma once
#include <Arduino.h>
// Trang cài đặt giám sát + điều khiển từ xa — chỉ mở được trong mạng nhà (không có trong danh sách của remote_gate.h)
static const char CLOUD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Giám sát từ xa</title>
<style>
:root{color-scheme:light;--bg:#f4f4f2;--card:#fcfcfb;--line:#e4e3de;--tx:#0b0b0b;--tx2:#52514e;--tx3:#8a8983;
--acc:#2a78d6;--ok:#1a7f37;--warn:#b26b00;--bad:#c62828;--chip:#efeee9;--okbg:#dff0e3;--accbg:#dbe8f9}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,Segoe UI,Roboto,sans-serif}
.wrap{max-width:980px;margin:0 auto;padding:12px 16px 40px}
header{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin:4px 0 14px}
h1{font-size:18px;margin:0;font-weight:650;letter-spacing:-.01em}
.navs{margin-left:auto;display:flex;gap:8px;flex-wrap:wrap}
a.nav{font-size:13px;font-weight:600;color:var(--acc);text-decoration:none;border:1px solid var(--line);background:var(--card);border-radius:8px;padding:6px 11px}
a.nav:hover{border-color:var(--acc)}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;align-items:start}
.col{display:flex;flex-direction:column;gap:12px;min-width:0}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px}
.card h2{font-size:14px;margin:0 0 10px;font-weight:650;display:flex;align-items:center;gap:8px}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
input[type=text],input[type=password]{width:100%;padding:9px 10px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--tx);font:inherit}
input:focus{outline:2px solid var(--acc);outline-offset:-1px}
button{font:inherit;border:1px solid var(--line);background:var(--chip);color:var(--tx);border-radius:8px;padding:8px 12px;cursor:pointer;white-space:nowrap}
button:hover{border-color:var(--tx3)}button:disabled{opacity:.45;cursor:default}
button.pri{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.danger{color:var(--bad)}button.sm{padding:5px 9px;font-size:13px}
.hint{font-size:12px;color:var(--tx3);margin-top:8px}
.lbl{font-size:12px;color:var(--tx2);display:block;margin:10px 0 4px}
.st{display:flex;align-items:center;gap:10px;font-size:16px;font-weight:650}
.st .d{width:12px;height:12px;border-radius:50%;background:var(--tx3);flex:none}
.st.s2 .d{background:var(--ok)}.st.s1 .d{background:var(--acc);animation:bl 1s infinite}.st.s3 .d{background:var(--bad)}
@keyframes bl{50%{opacity:.25}}
.smsg{font-size:13px;color:var(--tx2);margin:4px 0 0 22px}.smsg.bad{color:var(--bad)}
.addr{background:var(--okbg);border-radius:10px;padding:12px;margin-top:12px}
.addr .k{font-size:12px;color:var(--tx2)}
.addr a{display:block;font-size:24px;font-weight:700;color:var(--tx);text-decoration:none;font-variant-numeric:tabular-nums;letter-spacing:-.01em;word-break:break-all}
.addr a.sub{font-size:15px;font-weight:600;color:var(--acc)}
.kv{display:grid;grid-template-columns:auto 1fr;gap:4px 12px;font-size:13px;margin-top:12px}
.kv span:nth-child(odd){color:var(--tx2)}.kv b{font-weight:600}
.list{display:flex;flex-direction:column;gap:4px;margin-top:10px;max-height:340px;overflow:auto}
.net{display:flex;align-items:center;gap:10px;text-align:left;background:var(--bg);border:1px solid transparent;padding:9px 10px}
.net:hover{border-color:var(--line)}.net.sel{border-color:var(--acc);background:var(--accbg)}
.net .n{flex:1;overflow:hidden;text-overflow:ellipsis;font-weight:550}
.net .r{font-size:11px;color:var(--tx3);font-variant-numeric:tabular-nums}
.bars{display:inline-flex;align-items:flex-end;gap:2px;height:14px}
.bars i{width:3px;background:var(--line);border-radius:1px}.bars i.on{background:var(--tx2)}
.lock{font-size:12px;color:var(--tx3);width:14px;text-align:center}
.empty{font-size:13px;color:var(--tx3);padding:10px 2px}
.chk{display:flex;align-items:center;gap:7px;font-size:13px;margin-top:8px;cursor:pointer}.chk input{margin:0;width:15px;height:15px}
ol{margin:0;padding-left:20px;font-size:13px;color:var(--tx2)}ol li{margin:0 0 6px}ol b{color:var(--tx)}
.err{color:var(--bad);font-size:13px;margin-top:8px;min-height:18px}
@media (max-width:760px){.grid{grid-template-columns:1fr}.col{display:contents}#cdSt{order:1}#cdNet{order:2}#cdHow{order:3}}
/* màu chung theo mẫu Solplanet, xem webpage_app.h */
:root{--g:linear-gradient(90deg,#3e27bd,#e8215c);--bg:#f4f5fa;--card:#fff;--line:#e2e4ef;--grid:#e2e4ef;--tx:#1b1340;--tx2:#4a4f63;--tx3:#6b7086;--acc:#6a2bb0;--accbg:#efe6fa;--chip:#eceef6;--ok:#0b7f6a;--bad:#d92550}
body{font-family:Outfit,system-ui,"Segoe UI",sans-serif}.card,.tile{border:0;border-radius:14px;box-shadow:0 2px 14px #1b13400f}
header{background:var(--g);color:#fff;border-radius:14px;padding:12px 16px}header .conn{color:#fff}header .dot{box-shadow:0 0 0 2px #fff}header a.nav{background:#ffffff2e;border-color:transparent;color:#fff}header a.nav:hover{border-color:#fff}
button.pri{background:var(--g);background-origin:border-box;border-color:transparent}
</style></head><body><div class="wrap">
<header><h1>Giám sát và điều khiển từ xa</h1><div class="navs"><a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/wifi">WiFi</a></div></header>
<div class="grid"><div class="col">
 <div class="card"><h2>Kết nối</h2>
  <div class="st" id="st"><span class="d"></span><span id="stT">Đang đọc…</span></div><div class="smsg" id="stM"></div>
  <label class="lbl" for="host">Địa chỉ máy chủ (Address, dạng xxxx.emqxsl.com)</label><input type="text" id="host" autocapitalize="off" spellcheck="false">
  <label class="lbl" for="user">Tên đăng nhập của ESP32</label><input type="text" id="user" autocapitalize="off" spellcheck="false">
  <label class="lbl" for="pass">Mật khẩu của ESP32</label><input type="password" id="pass" autocomplete="new-password">
  <label class="chk"><input type="checkbox" id="en"> Bật giám sát từ xa</label>
  <div class="row" style="margin-top:12px"><button class="pri" onclick="save(0)">Lưu và kết nối</button></div><div class="err" id="e0"></div>
  <div class="hint">ESP32 phải vào WiFi nhà có Internet. Mật khẩu chỉ lưu trong ESP32.</div></div>
</div><div class="col">
 <div class="card"><h2>Điều khiển từ xa</h2>
  <label class="chk"><input type="checkbox" id="ctl"> Cho phép đặt góc, bật bám sáng, bật bơm từ xa</label>
  <div class="hint">Đang tắt thì từ xa vẫn xem được và vẫn bấm DỪNG được.</div>
  <label class="lbl">Động cơ 1 (xoay): góc nhỏ nhất, lớn nhất</label><div class="row" style="flex-wrap:nowrap"><input type="text" id="lo0" inputmode="text"><input type="text" id="hi0"></div>
  <label class="lbl">Động cơ 2 (nghiêng): góc nhỏ nhất, lớn nhất</label><div class="row" style="flex-wrap:nowrap"><input type="text" id="lo1"><input type="text" id="hi1"></div>
  <div class="row" style="margin-top:12px"><button class="pri" onclick="save(1)">Lưu</button></div><div class="err" id="e1"></div>
  <div class="hint">Số mặc định lấy từ mô phỏng khung với kích thước mâm giả định. Hãy quay thử tại chỗ rồi sửa theo khung thật.</div></div>
 <div class="card"><h2>Kiểm tra trước khi bật điều khiển</h2><div class="kv" id="ck"></div>
  <div class="hint">ESP32 vừa bật nguồn thì chưa biết góc thật, nên từ xa chưa quay được trục đó. Về gốc bằng công tắc hành trình, hoặc đưa trục về mốc 0 rồi bấm "Đặt vị trí = 0".</div></div>
</div></div></div>
<script>
const $=i=>document.getElementById(i);let first=1;
function show(s){$('st').className='st '+(s.conn?'s2':s.en?'s1':'');$('stT').textContent=s.conn?'Đã nối':s.en?'Chưa nối':'Đang tắt';$('stM').textContent=s.msg+' · RAM trống '+s.ram+' KB';
 if(first){first=0;$('host').value=s.host;$('user').value=s.user;$('pass').placeholder=s.pw?'đã lưu, để trống là giữ nguyên':'';$('en').checked=!!s.en;$('ctl').checked=!!s.ctl;['lo0','hi0','lo1','hi1'].forEach((k,i)=>$(k).value=s.lim[i])}}
async function save(w){const e=$('e'+w),b=new URLSearchParams();e.textContent='';
 if(w){b.set('ctl',$('ctl').checked?1:0);for(const k of['lo0','hi0','lo1','hi1'])b.set(k,$(k).value.trim().replace(',','.'))}
 else{b.set('host',$('host').value.trim().replace(/^[a-z]+:\/\//,'').replace(/[:\/].*$/,''));b.set('user',$('user').value);b.set('pass',$('pass').value);b.set('en',$('en').checked?1:0)}
 try{const r=await fetch('/cloudset',{method:'POST',body:b}),j=await r.json();if(!r.ok){e.textContent=j.err;return}first=1;$('pass').value='';show(j);e.textContent='Đã lưu'}catch(x){e.textContent='Không gửi được, kiểm tra kết nối ESP32'}}
async function poll(){try{show(await(await fetch('/cloudstatus')).json());let h='';
 for(const m of[0,1]){const t=(await(await fetch('/data?ns=1&m='+m)).json()).st,y=(a,b,c)=>'<b style="color:var(--'+(a?'ok':'bad')+')">'+(a?b:c)+'</b>';
  h+='<span>Động cơ '+(m+1)+': biết góc thật</span>'+y(t.known,'Có','Chưa')+'<span>Động cơ '+(m+1)+': công tắc hành trình</span>'+y(t.lim.en,'Đang bật','Đang tắt')}
 $('ck').innerHTML=h}catch(e){$('stT').textContent='Mất liên lạc với ESP32'}setTimeout(poll,2000)}
poll();
</script></body></html>)rawliteral";
