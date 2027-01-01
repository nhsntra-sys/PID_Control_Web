#pragma once
#include <Arduino.h>
// Trang cài đặt WiFi — nhúng trong ESP32, không cần internet.
// Dữ liệu: /wifistatus, /wifiscan ; thao tác: POST /wificonnect, /wififorget, /wifiretry
static const char WIFI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Kết nối WiFi</title>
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
<header><h1>Kết nối WiFi</h1><div class="navs"><a class="nav" href="/">← Giao diện chính</a><a class="nav" href="/pid">Trang PID</a><a class="nav" href="/ldr">Bám sáng (LDR)</a><a class="nav" href="/cloud">Giám sát từ xa</a></div></header>
<div class="grid">
<div class="col">
 <div class="card" id="cdSt"><h2>Trạng thái</h2>
  <div class="st" id="st"><span class="d"></span><span id="stT">Đang đọc…</span></div>
  <div class="smsg" id="stM"></div>
  <div class="addr" id="addr" style="display:none">
   <div class="k">Khi máy bạn dùng mạng <b id="aSsid"></b>, mở địa chỉ này để điều khiển:</div>
   <a id="aIp" href="#"></a><a class="sub" id="aMd" href="#"></a>
   <div class="row" style="margin-top:8px"><button class="sm" onclick="copyIp()" id="btnCopy">Chép địa chỉ</button></div>
  </div>
  <div class="kv">
   <span>WiFi riêng ESP32</span><span><b id="kAp">–</b> · <span id="kApIp">–</span> · <span id="kApN">–</span> thiết bị</span>
   <span>Mạng nhà đã lưu</span><span id="kSs">–</span>
   <span>Sóng mạng nhà</span><span id="kRs">–</span>
  </div>
  <div class="row" style="margin-top:12px"><button onclick="post('/wifiretry')" id="btnRetry">Kết nối lại ngay</button><button class="danger" onclick="forget()" id="btnForget">Quên mạng này</button></div>
 </div>
 <div class="card" id="cdHow"><h2>Cách dùng</h2>
  <ol>
   <li>Kết nối máy vào WiFi riêng <b id="hAp">PID-Motor</b>, mở <b>192.168.4.1/wifi</b> (trang này).</li>
   <li>Bấm <b>Quét mạng</b>, chọn mạng nhà, nhập mật khẩu rồi bấm <b>Kết nối &amp; lưu</b>.</li>
   <li>Khi hiện <b>địa chỉ IP</b> màu xanh: ghi lại, chuyển máy về mạng nhà (có internet), mở địa chỉ đó — vừa dùng internet vừa điều khiển được.</li>
   <li>Lần sau cấp nguồn ESP32 tự vào mạng nhà. Quên IP thì mở <b id="hMd">pidmotor.local</b>, xem Serial Monitor, hoặc vào lại WiFi riêng → 192.168.4.1/wifi.</li>
  </ol>
  <div class="hint">WiFi riêng luôn bật để lúc nào cũng vào cài đặt được. Khi ESP32 vừa vào mạng nhà, WiFi riêng có thể rớt 1–2 giây (đổi kênh theo router) — máy sẽ tự kết nối lại. ESP32 chỉ bắt được WiFi <b>2.4 GHz</b>.</div>
 </div>
</div>
<div class="col">
 <div class="card" id="cdNet"><h2>Chọn mạng WiFi <span style="flex:1"></span><button class="sm" id="btnScan" onclick="scan()">Quét mạng</button></h2>
  <div class="list" id="list"><div class="empty">Bấm "Quét mạng" để tìm WiFi xung quanh.</div></div>
  <label class="lbl" for="ssid">Tên mạng (SSID) — chọn ở trên hoặc gõ tay nếu mạng ẩn</label>
  <input type="text" id="ssid" maxlength="32" autocomplete="off" autocapitalize="off" spellcheck="false">
  <label class="lbl" for="pass">Mật khẩu (để trống nếu mạng không có mật khẩu)</label>
  <input type="password" id="pass" maxlength="63" autocomplete="off">
  <label class="chk"><input type="checkbox" onchange="$('pass').type=this.checked?'text':'password'">Hiện mật khẩu</label>
  <div class="row" style="margin-top:12px"><button class="pri" id="btnConn" onclick="connect()">Kết nối &amp; lưu</button></div>
  <div class="err" id="err"></div>
  <div class="hint">Nếu bạn đang mở trang này qua mạng nhà mà đổi sang mạng khác, trang sẽ mất kết nối — vào lại bằng WiFi riêng.</div>
 </div>
</div>
</div></div>
<script>
const $=id=>document.getElementById(id);
let ip='',scanT=null,sel='';
const ST=['Chưa vào mạng nhà','Đang kết nối…','Đã vào mạng nhà','Không kết nối được'];
function esc(s){return s.replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]))}
function bars(r){const n=r>-55?4:r>-67?3:r>-78?2:1;let h='<span class="bars">';for(let i=1;i<=4;i++)h+=`<i class="${i<=n?'on':''}" style="height:${3+i*2.7}px"></i>`;return h+'</span>'}
function quality(r){return r>-55?'rất mạnh':r>-67?'mạnh':r>-78?'trung bình':'yếu'}
function post(u,body){return fetch(u,{method:'POST',body:body||new URLSearchParams()}).then(async r=>{const j=await r.json();if(!r.ok)throw new Error(j.err||'Lỗi');return j})}
function show(s){
 $('st').className='st s'+s.st;$('stT').textContent=s.st==1?'Đang vào mạng "'+s.ssid+'"…':ST[s.st];
 const m=$('stM');m.textContent=s.msg+(s.st==3&&s.retry>=0?' ('+s.retry+' s)':'');m.className='smsg'+(s.st==3?' bad':'');
 $('kAp').textContent=s.ap;$('kApIp').textContent=s.apip;$('kApN').textContent=s.apn;$('hAp').textContent=s.ap;
 $('kSs').textContent=s.ssid||'(chưa có)';$('kRs').innerHTML=s.ok?bars(s.rssi)+' '+s.rssi+' dBm · '+quality(s.rssi):'–';
 $('hMd').textContent=s.mdns+'.local';
 ip=s.ok?s.ip:'';$('addr').style.display=s.ok?'':'none';
 if(s.ok){$('aSsid').textContent=s.ssid;$('aIp').textContent='http://'+s.ip;$('aIp').href='http://'+s.ip+'/';
  $('aMd').textContent='http://'+s.mdns+'.local';$('aMd').href='http://'+s.mdns+'.local/'}
 $('btnRetry').disabled=!s.ssid;$('btnForget').disabled=!s.ssid}
function poll(){fetch('/wifistatus').then(r=>r.json()).then(show).catch(()=>{$('stT').textContent='Mất kết nối với ESP32 — đang thử lại';$('st').className='st'}).finally(()=>setTimeout(poll,1000))}
function renderList(l){const e=$('list');if(!l.length){e.innerHTML='<div class="empty">Không thấy mạng nào. Bấm Quét mạng lần nữa.</div>';return}
 e.innerHTML=l.map((n,i)=>`<button class="net${n.s===sel?' sel':''}" data-i="${i}">${bars(n.r)}<span class="n">${esc(n.s)}</span><span class="r">${n.r} dBm</span><span class="lock">${n.l?'🔒':''}</span></button>`).join('');
 for(const b of e.children)b.onclick=()=>{sel=l[+b.dataset.i].s;$('ssid').value=sel;for(const x of e.children)x.classList.toggle('sel',x===b);
  if(l[+b.dataset.i].l){$('pass').value='';$('pass').focus()}else $('pass').value=''}}
function scan(){$('btnScan').disabled=true;$('btnScan').textContent='Đang quét…';clearTimeout(scanT);let first=true;
 const step=()=>fetch('/wifiscan'+(first?'?start=1':'')).then(r=>r.json()).then(d=>{first=false;
  if(d.run){scanT=setTimeout(step,700);return}
  $('btnScan').disabled=false;$('btnScan').textContent='Quét lại';
  if(d.fail){$('list').innerHTML='<div class="empty">Quét thất bại (ESP32 đang bận kết nối). Thử lại sau vài giây.</div>';return}
  renderList(d.list)}).catch(()=>{$('btnScan').disabled=false;$('btnScan').textContent='Quét mạng'});
 step()}
function connect(){const s=$('ssid').value,p=$('pass').value;$('err').textContent='';
 if(!s){$('err').textContent='Nhập hoặc chọn tên mạng';return}
 if(p&&(p.length<8||p.length>63)){$('err').textContent='Mật khẩu WiFi phải từ 8 đến 63 ký tự';return}
 $('btnConn').disabled=true;post('/wificonnect',new URLSearchParams({ssid:s,pass:p})).then(show).catch(e=>$('err').textContent=e.message).finally(()=>$('btnConn').disabled=false)}
function forget(){if(confirm('Quên mạng đã lưu? ESP32 sẽ chỉ còn WiFi riêng.'))post('/wififorget').then(show).catch(()=>{})}
function copyIp(){if(!ip)return;const t='http://'+ip;(navigator.clipboard?navigator.clipboard.writeText(t):Promise.reject()).catch(()=>{const a=document.createElement('textarea');a.value=t;document.body.appendChild(a);a.select();document.execCommand('copy');a.remove()})
 .finally(()=>{$('btnCopy').textContent='Đã chép';setTimeout(()=>$('btnCopy').textContent='Chép địa chỉ',1500)})}
poll();scan();
</script></body></html>)rawliteral";
