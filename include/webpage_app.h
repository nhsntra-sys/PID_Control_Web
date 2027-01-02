#pragma once
#include <Arduino.h>
// Giao diện chính "/" theo mẫu 15_Giao_dien_Solplanet_mon_hoc: Tổng quan, Điều khiển, Phân tích, Nhật ký, Nâng cao (mật khẩu 1111).
// Chỉ dùng API có sẵn: /data /ldrdata /pumpdata /pumpcmd /cmd /ldrcmd /params /set /ldrparams /ldrset /limset /ina /inaset /luxset /pins.
// Sửa trực tiếp trong file này. Trang PID cũ ở /pid.
static const char APP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>UTE-SolarGreen</title>
<style>
:root{--g:linear-gradient(90deg,#3e27bd,#e8215c);--page:#f4f5fa;--rule:#e2e4ef;--ink:#1b1340;--ink2:#4a4f63;--mut:#6b7086;
--ac:#e0337a;--acd:#c4164a;--acs:#fdeef3;--pu:#6a2bb0;--pv:#f5b800;--load:#ff5a5f;--bat:#34c759;--ok:#0b7f6a;--okb:#e3f8f3;--warn:#a86500;--bad:#d92550;--badb:#fde8ee}
*{box-sizing:border-box;min-width:0}html,body{margin:0;height:100%}
body{font:14px/1.5 Outfit,system-ui,"Segoe UI",sans-serif;color:var(--ink);color-scheme:light;background:var(--page);display:flex;flex-direction:column}
button,input,select{font:inherit}button:focus-visible,a:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid #3e27bd;outline-offset:2px}
svg.i{width:18px;height:18px;flex:none;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.top{height:56px;background:var(--g);color:#fff;display:flex;align-items:center;gap:12px;padding:0 18px;flex:none}
.brand{font-size:18px;font-weight:600;white-space:nowrap}.sp{flex:1}
.dot{width:9px;height:9px;border-radius:50%;display:inline-block;background:#8a90a3;flex:none}.top .dot{box-shadow:0 0 0 2px #fff}
.bell{display:flex;align-items:center;gap:4px;border:0;background:none;color:#fff;font-weight:600;cursor:pointer;min-height:44px;padding:0 6px}
.estop{display:flex;align-items:center;gap:6px;min-height:40px;padding:0 16px;border:0;border-radius:20px;background:#fff;color:#c4164a;font-weight:600;cursor:pointer;white-space:nowrap}.estop:hover{background:#fde8ee}
.main{flex:1;display:flex;min-height:0}
.side{width:200px;background:#fff;flex:none;padding:12px 0;display:flex;flex-direction:column}
.nav{display:flex;align-items:center;gap:10px;min-height:44px;padding:0 20px;border:0;border-right:3px solid transparent;background:none;color:var(--ink2);cursor:pointer;text-align:left;text-decoration:none}
.nav:hover{background:#f7f7fc}.nav.on{background:var(--acs);color:#c9206a;border-right-color:var(--ac);font-weight:500}
.side hr{border:0;border-top:1px solid var(--rule);margin:10px 20px}.side p{margin:4px 20px;font-size:13px;color:var(--mut)}
.scroll{flex:1;overflow-y:auto;padding:18px}.page{display:none;max-width:1280px;margin:0 auto}.page.on{display:block}
.lost .scroll{opacity:.55}
.ttl{display:flex;align-items:center;gap:12px;margin-bottom:16px;flex-wrap:wrap}.ttl h2{font-size:20px;font-weight:600;margin:0}
.chip{display:inline-flex;align-items:center;font-size:13px;color:var(--ok);background:var(--okb);border-radius:6px;padding:2px 10px}.chip.off{color:#c01c45;background:var(--badb)}.chip.idle{color:var(--mut);background:#eceef6}
.grid{display:grid;grid-template-columns:minmax(0,1fr) 330px;gap:16px;align-items:start}.col{display:flex;flex-direction:column;gap:16px}
.row{display:grid;gap:16px}.r2{grid-template-columns:repeat(2,minmax(0,1fr))}.w2{grid-template-columns:minmax(0,1fr) minmax(0,1.6fr)}
.card{background:#fff;border-radius:14px;padding:18px;box-shadow:0 2px 14px #1b13400f}
.card h3{margin:0 0 12px;font-size:16px;font-weight:500;display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.card h3 .r{margin-left:auto;font-weight:400;color:var(--mut);font-size:13px}.card p{color:var(--mut);margin:0 0 12px}
.kpi{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:16px}.kpi div{border-radius:12px;color:#fff;padding:14px 16px;font-size:15px;font-weight:500}
.kpi b{font-size:26px;font-weight:600;line-height:1.25;font-variant-numeric:tabular-nums}.kpi small{font-size:15px;font-weight:500;margin-left:5px}.kpi span{display:block}
.info p{display:flex;justify-content:space-between;gap:12px;margin:0;padding:7px 0;border-bottom:1px solid #f0f1f6}.info p b{color:var(--ink);font-weight:500;text-align:right}
.mini{display:grid;grid-template-columns:1fr 1fr;gap:10px}.mini div{background:var(--page);border-radius:12px;padding:10px 12px}.mini span{font-size:13px;color:var(--mut);display:block}.mini b{font-size:18px;font-weight:600;font-variant-numeric:tabular-nums}
.pbar{display:block;height:6px;border-radius:3px;background:#dfe2ee;overflow:hidden;margin-top:6px}.pbar u{display:block;height:100%;width:0;border-radius:3px;background:#2f9bf0}
svg.d{display:block;width:100%;height:auto;margin:auto}svg.d text{font-family:inherit}
.flow{max-width:520px}.base{fill:none;stroke:#d5d8e6;stroke-width:1.6}.trk{fill:none;stroke-width:7;stroke-linecap:round;opacity:.2}
.cm{fill:none;stroke-linecap:round;animation:go3 1.6s linear infinite;animation-duration:var(--t,1.6s)}
.c1{stroke-dasharray:26 38;animation-name:go1;stroke-width:2.4;opacity:.45}.c2{stroke-dasharray:13 51;animation-name:go2;stroke-width:3.6;opacity:.75}.c3{stroke-dasharray:.1 63.9;stroke-width:8.5}.c4{stroke-dasharray:.1 63.9;stroke-width:4;stroke:#fff}
@keyframes go1{from{stroke-dashoffset:26}to{stroke-dashoffset:-38}}@keyframes go2{from{stroke-dashoffset:13}to{stroke-dashoffset:-51}}@keyframes go3{from{stroke-dashoffset:.1}to{stroke-dashoffset:-63.9}}
.fl.off .trk,.fl.off .cm,.lost .trk,.lost .cm{display:none}
.nd .bg{fill:#f1f2f8;stroke:#dfe2ee;stroke-width:1.5;transition:fill .4s,stroke .4s}.nd .ic{fill:none;stroke:#8a8fa8;stroke-width:1.5;stroke-linecap:round;stroke-linejoin:round;transition:stroke .4s}.nd .ac{fill:#d5d8e6;transition:fill .4s}
.nd.on .bg{fill:var(--b);stroke:var(--c)}.nd.on .ic{stroke:#2d2650}.nd.on .ac{fill:var(--c)}.nd .pu{fill:none;stroke:var(--c);stroke-width:2;opacity:0}.nd *{transform-box:fill-box;transform-origin:center}
.nd.on .pu{animation:pu 2.2s ease-out infinite}@keyframes pu{0%{opacity:.55;transform:scale(1)}80%,to{opacity:0;transform:scale(1.32)}}
.nd.on .spin{animation:sp 2.6s linear infinite}@keyframes sp{to{transform:rotate(360deg)}}
.nd.on .ray{animation:ry 1.8s ease-in-out infinite}@keyframes ry{50%{opacity:.25}}
.drop{opacity:0}.nd.on .drop{animation:dr 1.1s ease-in infinite}@keyframes dr{0%{opacity:0;transform:translateY(-2px)}25%{opacity:1}to{opacity:0;transform:translateY(9px)}}
.nd.chg .lv{animation:lv 2.4s steps(1) infinite}.nd.chg .lv+.lv{animation-name:lv2}.nd.chg .lv+.lv+.lv{animation-name:lv3}@keyframes lv2{0%{opacity:.15}25%{opacity:1}}@keyframes lv3{0%{opacity:.15}50%{opacity:1}}@keyframes lv{0%{opacity:1}}
.lost .nd *{animation:none!important}.wn{font-size:13px;fill:#4a4f63}.wv{font-size:15px;font-weight:600}.fsay{text-align:center;color:var(--ink2);margin-top:8px;min-height:21px}
.pins{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);gap:20px;align-items:start}.pins td{vertical-align:top}.pins td small{display:block;color:var(--mut);font-size:13px}.gp{display:inline-block;border-radius:6px;padding:0 7px;margin:0 4px 3px 0;color:#fff;font-size:13px;white-space:nowrap}
.si{width:22px;height:22px;flex:none;fill:currentColor}.kpi div{position:relative;padding-right:60px}.kpi .si{position:absolute;right:14px;top:50%;margin-top:-20px;width:40px;height:40px;padding:8px;border-radius:12px;background:#ffffff2b}
.mini div{display:grid;grid-template-columns:auto 1fr;column-gap:10px;align-items:center}.mini .si{grid-row:1/3;width:26px;height:26px}.mini .pbar{grid-column:1/3}
.nav.on .si{fill:url(#gn)}.nav .si{fill:#a9adc2}
.split{display:grid;grid-template-columns:1fr 1fr;gap:28px}.split h4{margin:0 0 6px;font-size:15px;font-weight:400}.split h4 b{color:#b0239a;font-weight:500}
.sbar{display:flex;height:14px;border-radius:4px;overflow:hidden;background:#eceef6}.sbar u{display:block}
.split p{display:flex;justify-content:space-between;margin:6px 0 0;color:var(--ink2)}.split i{display:inline-block;width:10px;height:10px;border-radius:2px;margin-right:7px}.split p b{color:#7b2d9d;font-weight:500}
.items{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:14px 20px}.it{display:flex;gap:10px;align-items:flex-start}
.it svg{width:20px;height:20px;color:var(--pu);margin-top:2px}.it .c{color:var(--mut);font-size:13px}.it b{display:block;font-weight:600;font-variant-numeric:tabular-nums}
.okt{color:var(--ok)}.badt{color:var(--bad)}.wt{color:var(--warn)}
.seg{display:inline-flex;gap:4px;background:#eceef6;border-radius:22px;padding:4px}
.seg button{border:0;background:none;color:var(--ink2);padding:0 14px;min-height:36px;border-radius:18px;cursor:pointer;white-space:nowrap}
.seg button:hover:not(.on){background:#fff}.seg button.on{background:#1b1340;color:#fff}.seg.full{display:flex}.seg.full button{flex:1;padding:0 6px}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:7px;background:#fff;border:1px solid #c9b8e6;border-radius:22px;padding:0 16px;min-height:44px;cursor:pointer;color:var(--pu);font-weight:500;white-space:nowrap}
.btn svg{width:16px;height:16px}.btn:hover{border-color:var(--pu);background:#faf7fe}.btn:active{background:#efe6fa}.btn:disabled{opacity:.45;cursor:default}
.btn.p{background:var(--g);border-color:transparent;background-origin:border-box;color:#fff}.btn.p:hover{filter:brightness(1.08)}
.btn.d{color:var(--bad);border-color:#f0b3c4}.btn.d:hover{background:var(--badb)}
.bar{height:8px;background:#eceef6;border-radius:4px;flex:1;overflow:hidden}.bar i{display:block;height:100%;width:0;background:var(--g)}
.lbl{color:var(--mut);font-size:13px;margin:14px 0 6px}
input.f,select.f{border:1px solid var(--rule);border-radius:12px;padding:0 12px;width:100%;background:var(--page);color:var(--ink);min-height:44px}
.form{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px 16px;align-items:start}.form label{font-weight:500;display:block;margin-bottom:4px}.form .h{color:var(--mut);font-size:13px;margin-top:3px}
.chk{display:flex;gap:6px 18px;flex-wrap:wrap;margin-top:12px}.chk label{display:flex;gap:8px;align-items:center;min-height:32px}input[type=checkbox]{width:18px;height:18px;accent-color:#7b2d9d}
.acts{display:flex;gap:10px;margin-top:14px;flex-wrap:wrap}
.chart{width:100%;height:240px;display:block}.chart.s{height:190px}
.msg{min-height:21px;margin-top:10px;color:var(--mut)}.msg.ok{color:var(--ok)}.msg.bad{color:var(--bad)}
.lock{max-width:360px;margin:70px auto;text-align:center}.lock>svg{width:36px;height:36px;color:var(--ac)}
.tw{overflow-x:auto}table{width:100%;border-collapse:collapse}th{background:var(--page);color:var(--ink2);font-size:13px;font-weight:500;text-align:left;padding:8px 10px;white-space:nowrap}
td{padding:8px 10px;border-bottom:1px solid #f0f1f6;font-variant-numeric:tabular-nums}
.ax{background:var(--page);border-radius:14px;padding:14px}.ax h4{margin:0;font-size:15px;font-weight:500;display:flex;justify-content:space-between;gap:8px}.ax h4 span{font-weight:400;font-size:13px}
.ax .big{font-size:30px;font-weight:600;line-height:1.2;font-variant-numeric:tabular-nums}.ax .big small{font-size:14px;font-weight:400;color:var(--mut);margin-left:8px}.ax .f{background:#fff}.ax .axc{margin-top:8px}
.axc{display:flex;gap:8px}.axc .btn{flex:none}a.btn{text-decoration:none}.pre{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;margin-top:8px}.pre .btn{padding:0;min-height:40px}
.jog{display:grid;grid-template-columns:repeat(3,48px);gap:6px;justify-content:center}.jog .btn{padding:0;width:48px;height:48px}.jog svg{width:20px;height:20px}
.empty{text-align:center;color:var(--mut);padding:10px 0}.empty svg{width:34px;height:34px;color:#b5b8c7}
#toast{position:fixed;left:50%;bottom:28px;transform:translate(-50%,20px);background:#1b1340;color:#fff;border-radius:22px;padding:11px 20px;opacity:0;pointer-events:none;transition:.2s;max-width:calc(100vw - 32px);z-index:9}#toast.on{opacity:1;transform:translate(-50%,0)}#toast.bad{background:#c01c45}
@media(max-width:1100px){.grid{grid-template-columns:minmax(0,1fr)}.kpi{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:900px){.main{flex-direction:column-reverse}.side{width:auto;flex-direction:row;padding:4px 4px 8px;border-top:1px solid #eceaf4}.side hr,.side p,.side a{display:none}
.nav{flex:1;flex-direction:column;justify-content:center;gap:2px;padding:4px 0;border:0;font-size:12px;color:#6b7086;text-align:center}.nav:hover,.nav.on{background:none}.nav.on{color:#8a2bb5}.nav svg{width:22px;height:22px}
.w2,.r2,.pins{grid-template-columns:minmax(0,1fr)}.scroll{padding:14px;background:linear-gradient(180deg,#fff,#fbf3fa 60%,#f6f2fc)}#ipT{display:none}#toast{bottom:84px}}
@media(max-width:600px){.split,.form{grid-template-columns:minmax(0,1fr)}.top{padding:0 12px;gap:8px}.brand{font-size:16px}#cT,.estop span{display:none}.kpi,.row,.col{gap:12px}.card{padding:14px}.kpi div{padding:12px}.kpi b{font-size:22px}.kpi div{padding-right:48px}.kpi .si{width:32px;height:32px;padding:6px;right:10px;margin-top:-16px}}
@media(prefers-reduced-motion:reduce){.nd .pu{animation:none!important}#toast{transition:none}}
</style></head><body>
<div id="ES" style="display:none;position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);z-index:9999"><button id="ESb" onclick="ESgo()" style="width:min(58vw,230px);height:min(58vw,230px);border-radius:50%;border:6px solid #fff;background:#d60f3c;color:#fff;font:700 36px/1.15 system-ui,sans-serif;box-shadow:0 8px 40px rgba(0,0,0,.5);cursor:pointer;opacity:.94;padding:0">NGẮT<br><span id="ESs" style="font-size:15px;font-weight:500">motor đang quay</span></button></div>
<script>/* Nút NGẮT to giữa màn hình: hiện khi ESP32 báo có motor đang quay (run != 0) hoặc vừa gửi lệnh quay; bấm -> /estop ngắt cả 2 motor */
var ESt=0,ESk=0;function ESrun(n){if(n)ESt=Date.now();document.getElementById('ES').style.display=Date.now()-ESt<1500?'block':'none'}
function ESgo(){var s=document.getElementById('ESs'),k=++ESk,f=function(){return fetch('/estop').then(function(r){return r.json()})};s.textContent='đang ngắt…';
 f().then(function(){if(k==ESk)s.textContent='đã ngắt cả 2 motor'}).catch(function(){if(k==ESk)s.textContent='CHƯA ngắt được, bấm lại'});setTimeout(function(){f().catch(function(){})},300);
 setTimeout(function(){if(k==ESk)s.textContent='motor đang quay'},2500)}
setInterval(function(){ESrun(0)},400)</script>

<svg style="position:absolute;width:0;height:0" aria-hidden="true"><defs><linearGradient id="gn" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#3e27bd"/><stop offset="1" stop-color="#e8215c"/></linearGradient></defs><symbol id="s-home" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M10.9 2.6a1.7 1.7 0 0 1 2.2 0l7.6 6.5c.5.4.8 1 .8 1.7V19a2.5 2.5 0 0 1-2.5 2.5H5A2.5 2.5 0 0 1 2.500 19v-8.200c0-.7.3-1.300.8-1.700zM12 13a1.200 1.200 0 0 0-1.200 1.200v3a1.200 1.200 0 0 0 2.400 0v-3A1.200 1.200 0 0 0 12 13z"/></symbol><symbol id="s-ctl" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M12 1.800l3.600 4.200H8.400zM12 22.200L8.400 18h7.200zM1.800 12L6 8.400v7.200zM22.200 12L18 15.600V8.400zM12 8.200a3.800 3.800 0 1 1 0 7.600 3.800 3.800 0 0 1 0-7.600z"/></symbol><symbol id="s-bars" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M4 11.500h2.400c.8 0 1.400.6 1.400 1.400v6.700c0 .8-.6 1.400-1.400 1.400H4c-.8 0-1.400-.6-1.400-1.400v-6.700c0-.8.6-1.400 1.400-1.400zM10.800 3h2.400c.8 0 1.400.6 1.400 1.400v15.200c0 .8-.6 1.400-1.400 1.400h-2.400c-.8 0-1.400-.6-1.400-1.400V4.400c0-.8.6-1.400 1.400-1.400zM17.600 8H20c.8 0 1.400.6 1.400 1.400v10.200c0 .8-.6 1.400-1.400 1.400h-2.400c-.8 0-1.400-.6-1.400-1.400V9.400c0-.8.6-1.400 1.400-1.400z"/></symbol><symbol id="s-bell" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M12 2a6.700 6.700 0 0 0-6.700 6.700c0 3.600-1 5.200-2.100 6.500-.8.900-.2 2.300 1 2.300h15.600c1.200 0 1.800-1.400 1-2.300-1.100-1.300-2.100-2.900-2.100-6.500A6.700 6.700 0 0 0 12 2zM9.300 19h5.400a2.800 2.800 0 0 1-5.400 0z"/></symbol><symbol id="s-pv" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M5.300 3h13.400c.8 0 1.500.6 1.700 1.400l1.900 9.600c.2 1-.6 2-1.700 2H13v3h3.500a1 1 0 0 1 0 2h-9a1 1 0 0 1 0-2H11v-3H3.400a1.700 1.700 0 0 1-1.700-2l1.900-9.600C3.800 3.600 4.500 3 5.300 3zM5.400 5l-.6 3.300h3.900L9 5zm5.500 0l-.3 3.300h2.800L13.100 5zm4.100 0l.3 3.300h3.900L18.600 5zM4.400 10.200L3.700 14h4.500l.4-3.800zm6.100 0l-.4 3.800h3.800l-.4-3.800zm4.900 0l.4 3.800h4.500l-.7-3.800z"/></symbol><symbol id="s-load" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M10.900 2.600a1.700 1.700 0 0 1 2.200 0l8.300 7.100c.9.800.4 2.300-.8 2.300h-.9v7.300c0 1.200-1 2.200-2.200 2.200h-11c-1.200 0-2.200-1-2.200-2.200V12h-.9c-1.200 0-1.700-1.500-.8-2.300zM13 8l-5 6.200h3.300L10.500 19l5.200-6.400h-3.400z"/></symbol><symbol id="s-bat" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M5 4h3.500c.6 0 1 .4 1 1v1.500h5V5c0-.6.4-1 1-1H19c.6 0 1 .4 1 1v1.500a2 2 0 0 1 2 2V18a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V8.500a2 2 0 0 1 2-2V5c0-.6.400-1 1-1zM13 8.800l-4.600 5.100h3l-.9 4 4.900-5.300h-3.100z"/></symbol><symbol id="s-temp" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M12 1.500A3.800 3.800 0 0 0 8.200 5.300v7.600a5.500 5.500 0 1 0 7.600 0V5.300A3.800 3.800 0 0 0 12 1.500zM12 4a1.300 1.300 0 0 1 1.300 1.300v8.800a3 3 0 1 1-2.600 0V5.300A1.300 1.300 0 0 1 12 4z"/></symbol><symbol id="s-drop" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M12 2c.5 0 .9.200 1.200.6C15.800 6 19 10.200 19 14.500a7 7 0 1 1-14 0C5 10.200 8.200 6 10.800 2.600c.3-.4.7-.6 1.200-.6zM8.500 13.500a1 1 0 0 0-1 1A4.500 4.500 0 0 0 12 19a1 1 0 0 0 0-2 2.500 2.500 0 0 1-2.500-2.500 1 1 0 0 0-1-1z"/></symbol><symbol id="s-pump" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M14 3h6.500c.6 0 1 .4 1 1v5c0 .6-.4 1-1 1h-3a1 1 0 0 1-1-1V8h-1.200a7.500 7.500 0 0 1 1.400 9.500h1.800a1.500 1.500 0 0 1 0 3H3.500a1.500 1.500 0 0 1 0-3h.3A7.500 7.500 0 0 1 10 6h.5V4c0-.6.4-1 1-1zM10 9.500A4 4 0 1 0 10 17.500 4 4 0 0 0 10 9.500zM10 12a1.500 1.500 0 1 1 0 3 1.500 1.500 0 0 1 0-3z"/></symbol><symbol id="s-ax0" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M12 2.500a3.300 3.300 0 0 1 1.300 6.300V14h-2.600V8.800A3.300 3.300 0 0 1 12 2.500zM7.800 10.300v2.300c-2 .6-3.300 1.500-3.300 2.400 0 1.500 3.200 2.700 6.500 2.900v-2l4.200 3.200-4.200 3.200v-2C6 20 2.200 17.900 2.200 15c0-2.200 2.200-3.900 5.600-4.700zM16.200 10.300c3.400.8 5.600 2.500 5.600 4.700 0 1.600-1.200 3-3.200 3.900l-1.700-1.700c1.600-.5 2.600-1.300 2.600-2.200 0-.9-1.300-1.800-3.300-2.400z"/></symbol><symbol id="s-ax1" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M3 15.500L15.500 8.300l1.200 2.100L4.200 17.600zM8.800 15h2.400l2 6.500H6.800zM14.500 2.500c3.700 1 6.300 4 6.800 7.500h2L20 14l-3.400-4h2.300a6.800 6.800 0 0 0-5-5.200z"/></symbol><symbol id="s-set" viewBox="0 0 24 24"><path fill-rule="evenodd" d="M10.3 4.6L10.6 1.8L13.4 1.8L13.7 4.6L16.0 5.6L18.2 3.8L20.2 5.8L18.4 8.0L19.4 10.3L22.2 10.6L22.2 13.4L19.4 13.7L18.4 16.0L20.2 18.2L18.2 20.2L16.0 18.4L13.7 19.4L13.4 22.2L10.6 22.2L10.3 19.4L8.0 18.4L5.8 20.2L3.8 18.2L5.6 16.0L4.6 13.7L1.8 13.4L1.8 10.6L4.6 10.3L5.6 8.0L3.8 5.8L5.8 3.8L8.0 5.6ZM12 8.7a3.3 3.3 0 1 0 .01 0z"/></symbol></svg>
<svg style="display:none"><symbol id="i-activity" viewBox="0 0 24 24"><path d="M22 12h-2.48a2 2 0 0 0-1.93 1.46l-2.35 8.36a.25.25 0 0 1-.48 0L9.24 2.18a.25.25 0 0 0-.48 0l-2.35 8.36A2 2 0 0 1 4.49 12H2" /></symbol><symbol id="i-battery-charging" viewBox="0 0 24 24"><path d="m11 7-3 5h4l-3 5" /> <path d="M14.856 6H16a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2h-2.935" /> <path d="M22 14v-4" /> <path d="M5.14 18H4a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h2.936" /></symbol><symbol id="i-bell" viewBox="0 0 24 24"><path d="M10.268 21a2 2 0 0 0 3.464 0" /> <path d="M3.262 15.326A1 1 0 0 0 4 17h16a1 1 0 0 0 .74-1.673C19.41 13.956 18 12.499 18 8A6 6 0 0 0 6 8c0 4.499-1.411 5.956-2.738 7.326" /></symbol><symbol id="i-bell-off" viewBox="0 0 24 24"><path d="M10.268 21a2 2 0 0 0 3.464 0" /> <path d="M17 17H4a1 1 0 0 1-.74-1.673C4.59 13.956 6 12.499 6 8a6 6 0 0 1 .258-1.742" /> <path d="m2 2 20 20" /> <path d="M8.668 3.01A6 6 0 0 1 18 8c0 2.687.77 4.653 1.707 6.05" /></symbol><symbol id="i-chart-spline" viewBox="0 0 24 24"><path d="M3 3v16a2 2 0 0 0 2 2h16" /> <path d="M7 16c.5-2 1.5-7 4-7 2 0 2 3 4 3 2.5 0 4.5-5 5-7" /></symbol><symbol id="i-chevron-down" viewBox="0 0 24 24"><path d="m6 9 6 6 6-6" /></symbol><symbol id="i-chevron-left" viewBox="0 0 24 24"><path d="m15 18-6-6 6-6" /></symbol><symbol id="i-chevron-right" viewBox="0 0 24 24"><path d="m9 18 6-6-6-6" /></symbol><symbol id="i-chevron-up" viewBox="0 0 24 24"><path d="m18 15-6-6-6 6" /></symbol><symbol id="i-cpu" viewBox="0 0 24 24"><path d="M12 20v2" /> <path d="M12 2v2" /> <path d="M17 20v2" /> <path d="M17 2v2" /> <path d="M2 12h2" /> <path d="M2 17h2" /> <path d="M2 7h2" /> <path d="M20 12h2" /> <path d="M20 17h2" /> <path d="M20 7h2" /> <path d="M7 20v2" /> <path d="M7 2v2" /> <rect x="4" y="4" width="16" height="16" rx="2" /> <rect x="8" y="8" width="8" height="8" rx="1" /></symbol><symbol id="i-crosshair" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10" /> <line x1="22" x2="18" y1="12" y2="12" /> <line x1="6" x2="2" y1="12" y2="12" /> <line x1="12" x2="12" y1="6" y2="2" /> <line x1="12" x2="12" y1="22" y2="18" /></symbol><symbol id="i-download" viewBox="0 0 24 24"><path d="M12 15V3" /> <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4" /> <path d="m7 10 5 5 5-5" /></symbol><symbol id="i-droplets" viewBox="0 0 24 24"><path d="M7 16.3c2.2 0 4-1.83 4-4.05 0-1.16-.57-2.26-1.71-3.19S7.29 6.75 7 5.3c-.29 1.45-1.14 2.84-2.29 3.76S3 11.1 3 12.25c0 2.22 1.8 4.05 4 4.05" /> <path d="M12.56 6.6A11 11 0 0 0 14 3.02c.5 2.5 2 4.9 4 6.5s3 3.5 3 5.5a6.98 6.98 0 0 1-11.91 4.97" /></symbol><symbol id="i-gauge" viewBox="0 0 24 24"><path d="m12 14 4-4" /> <path d="M3.34 19a10 10 0 1 1 17.32 0" /></symbol><symbol id="i-house" viewBox="0 0 24 24"><path d="M15 21v-8a1 1 0 0 0-1-1h-4a1 1 0 0 0-1 1v8" /> <path d="M3 10a2 2 0 0 1 .709-1.528l7-6a2 2 0 0 1 2.582 0l7 6A2 2 0 0 1 21 10v9a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z" /></symbol><symbol id="i-layout-dashboard" viewBox="0 0 24 24"><rect width="7" height="9" x="3" y="3" rx="1" /> <rect width="7" height="5" x="14" y="3" rx="1" /> <rect width="7" height="9" x="14" y="12" rx="1" /> <rect width="7" height="5" x="3" y="16" rx="1" /></symbol><symbol id="i-lock" viewBox="0 0 24 24"><rect width="18" height="11" x="3" y="11" rx="2" ry="2" /> <path d="M7 11V7a5 5 0 0 1 10 0v4" /></symbol><symbol id="i-lock-open" viewBox="0 0 24 24"><rect width="18" height="11" x="3" y="11" rx="2" ry="2" /> <path d="M7 11V7a5 5 0 0 1 9.9-1" /></symbol><symbol id="i-move-horizontal" viewBox="0 0 24 24"><path d="m18 8 4 4-4 4" /> <path d="M2 12h20" /> <path d="m6 8-4 4 4 4" /></symbol><symbol id="i-move-vertical" viewBox="0 0 24 24"><path d="M12 2v20" /> <path d="m8 18 4 4 4-4" /> <path d="m8 6 4-4 4 4" /></symbol><symbol id="i-octagon-x" viewBox="0 0 24 24"><path d="m15 9-6 6" /> <path d="M2.586 16.726A2 2 0 0 1 2 15.312V8.688a2 2 0 0 1 .586-1.414l4.688-4.688A2 2 0 0 1 8.688 2h6.624a2 2 0 0 1 1.414.586l4.688 4.688A2 2 0 0 1 22 8.688v6.624a2 2 0 0 1-.586 1.414l-4.688 4.688a2 2 0 0 1-1.414.586H8.688a2 2 0 0 1-1.414-.586z" /> <path d="m9 9 6 6" /></symbol><symbol id="i-play" viewBox="0 0 24 24"><path d="M5 5a2 2 0 0 1 3.008-1.728l11.997 6.998a2 2 0 0 1 .003 3.458l-12 7A2 2 0 0 1 5 19z" /></symbol><symbol id="i-power" viewBox="0 0 24 24"><path d="M12 2v10" /> <path d="M18.4 6.6a9 9 0 1 1-12.77.04" /></symbol><symbol id="i-refresh-cw" viewBox="0 0 24 24"><path d="M3 12a9 9 0 0 1 9-9 9.75 9.75 0 0 1 6.74 2.74L21 8" /> <path d="M21 3v5h-5" /> <path d="M21 12a9 9 0 0 1-9 9 9.75 9.75 0 0 1-6.74-2.74L3 16" /> <path d="M8 16H3v5" /></symbol><symbol id="i-rotate-ccw" viewBox="0 0 24 24"><path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8" /> <path d="M3 3v5h5" /></symbol><symbol id="i-save" viewBox="0 0 24 24"><path d="M15.2 3a2 2 0 0 1 1.4.6l3.8 3.8a2 2 0 0 1 .6 1.4V19a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z" /> <path d="M17 21v-7a1 1 0 0 0-1-1H8a1 1 0 0 0-1 1v7" /> <path d="M7 3v4a1 1 0 0 0 1 1h7" /></symbol><symbol id="i-sliders-horizontal" viewBox="0 0 24 24"><path d="M10 5H3" /> <path d="M12 19H3" /> <path d="M14 3v4" /> <path d="M16 17v4" /> <path d="M21 12h-9" /> <path d="M21 19h-5" /> <path d="M21 5h-7" /> <path d="M8 10v4" /> <path d="M8 12H3" /></symbol><symbol id="i-sprout" viewBox="0 0 24 24"><path d="M14 9.536V7a4 4 0 0 1 4-4h1.5a.5.5 0 0 1 .5.5V5a4 4 0 0 1-4 4 4 4 0 0 0-4 4c0 2 1 3 1 5a5 5 0 0 1-1 3" /> <path d="M4 9a5 5 0 0 1 8 4 5 5 0 0 1-8-4" /> <path d="M5 21h14" /></symbol><symbol id="i-square" viewBox="0 0 24 24"><rect width="18" height="18" x="3" y="3" rx="2" /></symbol><symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4" /> <path d="M12 2v2" /> <path d="M12 20v2" /> <path d="m4.93 4.93 1.41 1.41" /> <path d="m17.66 17.66 1.41 1.41" /> <path d="M2 12h2" /> <path d="M20 12h2" /> <path d="m6.34 17.66-1.41 1.41" /> <path d="m19.07 4.93-1.41 1.41" /></symbol><symbol id="i-toggle-right" viewBox="0 0 24 24"><circle cx="15" cy="12" r="3" /> <rect width="20" height="14" x="2" y="5" rx="7" /></symbol><symbol id="i-trash-2" viewBox="0 0 24 24"><path d="M10 11v6" /> <path d="M14 11v6" /> <path d="M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6" /> <path d="M3 6h18" /> <path d="M8 6V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2" /></symbol><symbol id="i-triangle-alert" viewBox="0 0 24 24"><path d="m21.73 18-8-14a2 2 0 0 0-3.48 0l-8 14A2 2 0 0 0 4 21h16a2 2 0 0 0 1.73-3" /> <path d="M12 9v4" /> <path d="M12 17h.01" /></symbol><symbol id="i-wand-sparkles" viewBox="0 0 24 24"><path d="m21.64 3.64-1.28-1.28a1.21 1.21 0 0 0-1.72 0L2.36 18.64a1.21 1.21 0 0 0 0 1.72l1.28 1.28a1.2 1.2 0 0 0 1.72 0L21.64 5.36a1.2 1.2 0 0 0 0-1.72" /> <path d="m14 7 3 3" /> <path d="M5 6v4" /> <path d="M19 14v4" /> <path d="M10 2v2" /> <path d="M7 8H3" /> <path d="M21 16h-4" /> <path d="M11 3H9" /></symbol><symbol id="i-waves" viewBox="0 0 24 24"><path d="M2 12q2.5 2 5 0t5 0 5 0 5 0" /> <path d="M2 19q2.5 2 5 0t5 0 5 0 5 0" /> <path d="M2 5q2.5 2 5 0t5 0 5 0 5 0" /></symbol><symbol id="i-wifi" viewBox="0 0 24 24"><path d="M12 20h.01" /> <path d="M2 8.82a15 15 0 0 1 20 0" /> <path d="M5 12.859a10 10 0 0 1 14 0" /> <path d="M8.5 16.429a5 5 0 0 1 7 0" /></symbol><symbol id="i-zap" viewBox="0 0 24 24"><path d="M15.914 4a1.5 1.5 0 0 0-2.474-1.561l-9 9A1.5 1.5 0 0 0 5.5 14h4.002a.5.5 0 0 1 .471.666L8.086 20a1.5 1.5 0 0 0 2.475 1.56l9-9A1.5 1.5 0 0 0 18.5 10h-3.997a.5.5 0 0 1-.472-.667z" /></symbol></svg>
<div class="top">
 <svg class="i" style="width:24px;height:24px"><use href="#i-sun"/></svg><span class="brand">UTE-SolarGreen</span><span class="sp"></span>
 <span class="dot" id="cDot"></span><span id="cT">Đang kết nối</span><span id="ipT" style="opacity:.85"></span>
 <button class="bell" onclick="go(3)" aria-label="Cảnh báo"><svg class="i"><use href="#i-bell"/></svg><span id="bellN"></span></button>
 <button class="estop" onclick="emer()" title="Tắt bám sáng, ngắt cả hai motor và tắt bơm"><svg class="i"><use href="#i-octagon-x"/></svg>DỪNG<span>khẩn cấp</span></button>
</div>
<div class="main">
 <nav class="side">
  <button class="nav on" onclick="go(0)"><svg class="si"><use href="#s-home"/></svg>Tổng quan</button>
  <button class="nav" onclick="go(1)"><svg class="si"><use href="#s-ctl"/></svg>Điều khiển</button>
  <button class="nav" onclick="go(2)"><svg class="si"><use href="#s-bars"/></svg>Phân tích</button>
  <button class="nav" onclick="go(3)"><svg class="si"><use href="#s-bell"/></svg>Nhật ký</button>
  <button class="nav" onclick="go(4)"><svg class="si"><use href="#s-set"/></svg>Nâng cao</button>
  <hr><p>Trang kỹ thuật</p>
  <a class="nav" href="/pid"><svg class="i"><use href="#i-activity"/></svg>PID, chạy tay</a>
  <a class="nav" href="/ldr"><svg class="i"><use href="#i-sun"/></svg>Bám sáng</a>
  <a class="nav" href="/enc"><svg class="i"><use href="#i-waves"/></svg>Encoder</a>
  <a class="nav" href="/wifi"><svg class="i"><use href="#i-wifi"/></svg>WiFi</a>
  <a class="nav" href="/cloud"><svg class="i"><use href="#i-wifi"/></svg>Từ xa</a>
 </nav>
 <div class="scroll">
 <!-- ======== TỔNG QUAN ======== -->
 <div class="page on">
  <div class="ttl"><h2>Hệ thống xoay tấm pin 2 trục</h2><span class="chip idle" data-t="chip">Đang kết nối</span></div>
  <div class="col">
   <div class="kpi">
    <div style="background:linear-gradient(90deg,#d81b55,#e2467e)"><svg class="si"><use href="#s-pv"/></svg>Công suất tấm pin<span><b id="kPv">–</b><small>W</small></span></div>
    <div style="background:linear-gradient(90deg,#5a2aa8,#8a3ab9)"><svg class="si"><use href="#s-load"/></svg>Công suất tải<span><b id="kP">–</b><small>W</small></span></div>
    <div style="background:linear-gradient(90deg,#2a2fd0,#4b6cf0)"><svg class="si"><use href="#s-bat"/></svg>Điện áp ắc quy<span><b id="kV">–</b><small>V</small></span></div>
    <div style="background:linear-gradient(90deg,#0b8570,#1b9c86)"><svg class="si"><use href="#s-temp"/></svg>Nhiệt độ không khí<span><b id="kT">–</b><small id="kH">°C</small></span></div>
   </div>
   <div class="row w2">
    <div class="card info"><h3>Thông tin hệ thống</h3>
     <p>Kết nối<b id="sConn">–</b></p><p>Địa chỉ<b id="sIp">–</b></p><p>Bám sáng<b data-t="trk">–</b></p><p>Motor 1<b id="sM0">–</b></p><p>Motor 2<b id="sM1">–</b></p>
     <p>Cảm biến INA<b id="sIna">–</b></p><p>Đã chạy<b id="sUp">–</b></p><p>Cập nhật<b id="sUpd">–</b></p></div>
    <div class="card"><h3>Sơ đồ dòng năng lượng<span class="r"><button class="btn" id="fDemo" onclick="flowDemo()"><svg class="i"><use href="#i-play"/></svg>Chạy thử</button></span></h3><div id="flow"></div><div class="fsay" id="fSay"></div></div>
   </div>
   <div class="row r2">
    <div class="card"><h3>Vị trí tấm pin<span class="r"><button class="btn" onclick="go(1)">Điều khiển<svg class="i"><use href="#i-chevron-right"/></svg></button></span></h3>
     <div data-trk></div>
     <div class="mini"><div><svg class="si" style="color:#6a2bb0"><use href="#s-ax0"/></svg><span>Trục 1</span><b data-t="p0">–</b></div><div><svg class="si" style="color:#6a2bb0"><use href="#s-ax1"/></svg><span>Trục 2</span><b data-t="p1">–</b></div>
      <div><svg class="si" style="color:#2f9bf0"><use href="#s-drop"/></svg><span>Độ ẩm đất</span><b data-t="soil">–</b><i class="pbar"><u data-w="soil"></u></i></div><div><svg class="si" style="color:#0b8570"><use href="#s-pump"/></svg><span>Máy bơm</span><b data-t="pump">–</b></div></div></div>
    <div class="col">
     <div class="card"><h3>Cảnh báo<span class="r"><button class="btn" onclick="go(3)">Xem tất cả</button></span></h3><div id="alBox"></div></div>
     <div class="card"><h3>Bức xạ và hiệu suất (PR)<span class="r" id="luxInfo">Cảm biến SEN0540, số ước tính</span></h3>
      <div class="items">
       <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">Độ rọi</span><b id="xLx">–</b></div></div>
       <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">Bức xạ ước tính</span><b id="xG">–</b></div></div>
       <div class="it"><svg class="i"><use href="#i-gauge"/></svg><div><span class="c">PR tức thời</span><b id="xPr">–</b></div></div>
       <div class="it"><svg class="i"><use href="#i-gauge"/></svg><div><span class="c">PR tích luỹ</span><b id="xPra">–</b></div></div>
       <div class="it"><svg class="i"><use href="#i-zap"/></svg><div><span class="c">Điện năng tấm pin</span><b id="xE">–</b></div></div>
       <div class="it"><svg class="i"><use href="#i-chart-spline"/></svg><div><span class="c">Bức xạ cộng dồn</span><b id="xH">–</b></div></div>
      </div><div class="msg" id="xMsg"></div></div>
    </div>
   </div>
   <div class="card"><h3>Điện đi đâu, lấy từ đâu<span class="r">Cộng dồn từ lúc mở trang này</span></h3><div class="split" id="split"></div><div class="msg" id="spMsg"></div></div>
   <div class="card"><h3>Công suất theo thời gian<span class="r">10 phút gần nhất, W</span></h3><svg class="chart" id="chP"></svg></div>
   <div class="card"><h3>Đo điện và môi trường<span class="r" id="inaInfo">Cảm biến INA chung bus I²C</span></h3>
    <div class="tw"><table><thead><tr><th>Nhánh đo</th><th>Địa chỉ</th><th>Chip</th><th>Điện áp (V)</th><th>Dòng (mA)</th><th>Công suất (W)</th></tr></thead><tbody id="inaT"><tr><td colspan="6">Đang đọc…</td></tr></tbody></table></div>
    <div class="msg bad" id="inaMsg"></div><div>DHT22 (GPIO2): <span id="dhtT">–</span></div></div>
  </div>
 </div>
 <!-- ======== ĐIỀU KHIỂN ======== -->
 <div class="page">
  <div class="ttl"><h2>Điều khiển</h2><span class="chip idle" data-t="chip">Đang kết nối</span></div>
  <div class="grid"><div class="col">
   <div class="card"><h3>Chỉnh tay tấm pin<span class="r">Gửi lệnh tay sẽ tắt bám sáng của trục đó</span></h3>
    <div class="row r2" style="align-items:center"><div data-trk></div>
     <div><div class="lbl" style="margin-top:0;text-align:center">Mỗi lần nhích</div>
      <div style="text-align:center;margin-bottom:12px"><span class="seg" id="sStep"><button data-v="1">1°</button><button data-v="5" class="on">5°</button><button data-v="15">15°</button></span></div>
      <div class="jog"><span></span><button class="btn" aria-label="Trục 2 tăng" onclick="jog(1,1)"><svg class="i"><use href="#i-chevron-up"/></svg></button><span></span>
       <button class="btn" aria-label="Trục 1 giảm" onclick="jog(0,-1)"><svg class="i"><use href="#i-chevron-left"/></svg></button><span></span><button class="btn" aria-label="Trục 1 tăng" onclick="jog(0,1)"><svg class="i"><use href="#i-chevron-right"/></svg></button>
       <span></span><button class="btn" aria-label="Trục 2 giảm" onclick="jog(1,-1)"><svg class="i"><use href="#i-chevron-down"/></svg></button><span></span></div>
      <div class="lbl" style="text-align:center">Trái, phải: trục 1. Lên, xuống: trục 2.<br>LDR1 / LDR2: <span id="l01">–</span> · LDR3 / LDR4: <span id="l23">–</span></div></div></div>
    <div class="row r2" style="margin-top:14px">
     <div class="ax"><h4>Trục 1<span id="t0">–</span></h4><div class="big"><span id="a0">–</span><small id="d0">–</small></div>
      <div class="axc"><input class="f" id="g0" inputmode="text" aria-label="Góc trục 1" placeholder="Góc, ví dụ -45" onkeydown="if(event.key==='Enter')setAng(0)"><button class="btn p" onclick="setAng(0)">Đặt góc</button></div><div class="pre" id="pre0"></div></div>
     <div class="ax"><h4>Trục 2<span id="t1">–</span></h4><div class="big"><span id="a1">–</span><small id="d1">–</small></div>
      <div class="axc"><input class="f" id="g1" inputmode="text" aria-label="Góc trục 2" placeholder="Góc, ví dụ 30" onkeydown="if(event.key==='Enter')setAng(1)"><button class="btn p" onclick="setAng(1)">Đặt góc</button></div><div class="pre" id="pre1"></div></div>
    </div></div>
   <div class="card"><h3>Hiệu chỉnh góc bằng điện thoại<span class="r">Đặt điện thoại lên tấm pin, mở app đo độ nghiêng</span></h3>
    <div class="lbl" style="margin-top:0">Trục đang đo</div>
    <div class="seg full" id="sCal"><button data-v="0">Trục 1</button><button data-v="1" class="on">Trục 2</button></div>
    <div class="form" style="margin-top:12px">
     <div><label for="c0">1. Góc điện thoại lúc đầu (°)</label><input class="f" id="c0" inputmode="text" placeholder="ví dụ 0"><button class="btn" style="margin-top:6px;width:100%" onclick="calMark()">Ghi mốc đầu</button></div>
     <div><label>2. Quay trục</label><div class="h">Dùng nút nhích hoặc Đặt góc ở trên, quay ít nhất 20°, chờ trục đứng yên.</div><div class="h" id="cNow">Web đang báo: –</div></div>
     <div><label for="c1">3. Góc điện thoại sau khi quay (°)</label><input class="f" id="c1" inputmode="text" placeholder="ví dụ 30"><button class="btn" style="margin-top:6px;width:100%" onclick="calCalc()">Tính sai số</button></div></div>
    <div class="msg" id="cRes"></div>
    <div class="acts" id="cAct" style="display:none"><button class="btn p" style="flex:1" onclick="calApply(2)">Áp dụng cho cả 2 động cơ</button><button class="btn" style="flex:1" onclick="calApply(1)">Chỉ trục đang đo</button></div></div>
  </div><div class="col">
   <div class="card"><h3>Vận hành<span class="r" id="opSt"></span></h3>
    <div class="lbl" style="margin-top:0">Áp dụng cho</div>
    <div class="seg full" id="sAx"><button data-v="0">Trục 1</button><button data-v="1">Trục 2</button><button data-v="2" class="on">Cả hai</button></div>
    <div class="lbl">Chế độ bám sáng</div>
    <div class="seg full" id="sMode"><button data-v="1" onclick="setMode(1)">Tự động</button><button data-v="0" onclick="setMode(0)">Bằng tay</button></div>
    <div class="acts"><button class="btn d" style="flex:1" onclick="stopAx()"><svg class="i"><use href="#i-square"/></svg>Dừng</button><button class="btn" style="flex:1" onclick="homeAx()"><svg class="i"><use href="#i-rotate-ccw"/></svg>Về 0°</button></div>
    <div class="msg" id="opMsg"></div></div>
   <div class="card"><h3>Tưới cây<span class="r">Bật, tắt bằng tay</span></h3>
    <div class="items" style="grid-template-columns:1fr 1fr">
     <div class="it"><svg class="i"><use href="#i-droplets"/></svg><div><span class="c">Độ ẩm đất</span><b data-t="soil">–</b></div></div>
     <div class="it"><svg class="i"><use href="#i-power"/></svg><div><span class="c">Máy bơm</span><b data-t="pump">–</b></div></div>
     <div class="it"><svg class="i"><use href="#i-waves"/></svg><div><span class="c">ADC cảm biến</span><b id="pRaw">–</b></div></div>
     <div class="it"><svg class="i"><use href="#i-sprout"/></svg><div><span class="c">Ngõ DO</span><b id="pDo">–</b></div></div></div>
    <i class="pbar" style="margin:14px 0 0"><u data-w="soil"></u></i>
    <div class="acts"><button class="btn p" style="flex:1" onclick="pump(1)"><svg class="i"><use href="#i-power"/></svg>Bật bơm</button><button class="btn" style="flex:1" onclick="pump(0)">Tắt bơm</button></div></div>
   <div class="card"><h3>Trang kỹ thuật</h3><div class="mini"><a class="btn" href="/pid">PID, chạy tay</a><a class="btn" href="/ldr">Bám sáng</a><a class="btn" href="/enc">Encoder</a><a class="btn" href="/wifi">WiFi</a><a class="btn" href="/cloud">Giám sát từ xa</a></div></div>
  </div></div>
 </div>
 <!-- ======== PHÂN TÍCH ======== -->
 <div class="page"><div class="ttl"><h2>Phân tích</h2><span class="seg" id="sWin"><button data-v="120">2 phút</button><button data-v="600" class="on">10 phút</button><button data-v="3600">1 giờ</button></span><span style="color:var(--mut)">Ghi từ lúc mở trang này</span></div>
 <div class="row r2">
  <div class="card"><h3>Góc trục 1<span class="r">thực và đích, độ</span></h3><svg class="chart s" id="chA0"></svg></div>
  <div class="card"><h3>Góc trục 2<span class="r">thực và đích, độ</span></h3><svg class="chart s" id="chA1"></svg></div>
  <div class="card"><h3>Chênh lệch LDR<span class="r">giá trị lệch A − B mỗi trục</span></h3><svg class="chart s" id="chL"></svg></div>
  <div class="card"><h3>Độ ẩm đất<span class="r">%</span></h3><svg class="chart s" id="chS"></svg></div>
  <div class="card"><h3>Bức xạ ước tính<span class="r">W/m²</span></h3><svg class="chart s" id="chG"></svg></div>
  <div class="card"><h3>PR tức thời<span class="r">%, ước tính</span></h3><svg class="chart s" id="chR"></svg></div>
 </div></div>
 <!-- ======== NHẬT KÝ ======== -->
 <div class="page"><div class="ttl"><h2>Nhật ký</h2></div><div class="grid">
  <div class="card"><h3>Sự kiện<span class="r">Ghi từ lúc mở trang này</span></h3>
   <div class="tw"><table><thead><tr><th style="width:90px">Thời gian</th><th style="width:120px">Mức</th><th>Nội dung</th></tr></thead><tbody id="logT"></tbody></table></div></div>
  <div class="card"><h3>Dữ liệu ghi</h3><p>Mỗi giây 1 dòng: áp, dòng, công suất, góc 2 trục, độ ẩm, bơm. Đang có <b id="nRec">0</b> dòng.</p>
   <div class="acts" style="margin-top:0"><button class="btn p" onclick="csv()"><svg class="i"><use href="#i-download"/></svg>Tải CSV</button><button class="btn" onclick="REC.length=0;nRec.textContent=0"><svg class="i"><use href="#i-trash-2"/></svg>Xoá</button></div></div>
 </div></div>
 <!-- ======== NÂNG CAO ======== -->
 <div class="page">
  <div class="card lock" id="lock"><svg class="i"><use href="#i-lock"/></svg><h3 style="justify-content:center;margin-top:10px">Mục nâng cao cần mật khẩu</h3>
   <input class="f" id="pw" type="password" placeholder="Mật khẩu" onkeydown="if(event.key==='Enter')unlock()">
   <button class="btn p" style="width:100%;margin-top:10px" onclick="unlock()"><svg class="i"><use href="#i-lock-open"/></svg>Mở khoá</button><div class="msg bad" id="pwErr"></div></div>
  <div id="adv" style="display:none">
   <div class="card" style="display:flex;align-items:center;gap:12px;margin-bottom:16px;flex-wrap:wrap">
    <span style="color:var(--mut)">Đang chỉnh</span><span class="seg" id="sMot"><button data-v="0" class="on" onclick="setMot(0)">Trục 1 (motor 1)</button><button data-v="1" onclick="setMot(1)">Trục 2 (motor 2)</button></span>
    <span class="msg" id="advMsg" style="margin:0"></span><span class="sp"></span>
    <button class="btn" onclick="pinC.scrollIntoView({behavior:'smooth'})"><svg class="i"><use href="#i-cpu"/></svg>Sơ đồ chân</button><button class="btn" onclick="loadAdv()"><svg class="i"><use href="#i-refresh-cw"/></svg>Đọc lại từ ESP32</button><button class="btn" onclick="lockAdv()"><svg class="i"><use href="#i-lock"/></svg>Khoá</button></div>
   <div class="row r2">
    <div class="card"><h3>PID và quỹ đạo</h3><div class="form" id="fPid"></div>
     <div class="chk"><label><input type="checkbox" id="p_mode"> Quỹ đạo + PID</label><label><input type="checkbox" id="p_inv"> Đảo chiều motor</label></div>
     <div class="msg" id="pidInfo"></div>
     <div class="acts"><button class="btn" onclick="pidDef()">Về mặc định</button><span class="sp"></span><button class="btn" onclick="pidSet(0)"><svg class="i"><use href="#i-play"/></svg>Áp dụng</button><button class="btn p" onclick="pidSet(1)"><svg class="i"><use href="#i-save"/></svg>Áp dụng và lưu</button></div></div>
    <div class="card"><h3>Bám sáng (LDR)</h3><div class="form" id="fLdr"></div>
     <div class="chk"><label><input type="checkbox" id="l_inv"> Đảo hướng bám</label><label><input type="checkbox" id="l_lim"> Giới hạn góc quay</label><label><input type="checkbox" id="l_auto"> Tự bật bám sáng khi cấp nguồn</label></div>
     <div class="msg" id="ldrInfo"></div>
     <div class="acts"><button class="btn" onclick="ldrDef()">Về mặc định</button><span class="sp"></span><button class="btn" onclick="ldrSet(0)"><svg class="i"><use href="#i-play"/></svg>Áp dụng</button><button class="btn p" onclick="ldrSet(1)"><svg class="i"><use href="#i-save"/></svg>Áp dụng và lưu</button></div></div>
    <div class="card"><h3>Công tắc hành trình</h3>
     <div class="form" style="grid-template-columns:minmax(0,1fr) minmax(0,1fr)"><div><label>Chân GPIO</label><select class="f" id="limPin"></select><div class="h">2 công tắc nối tiếp, thường đóng (NC)</div></div>
      <div class="chk" style="flex-direction:column;gap:6px;margin:0"><label><input type="checkbox" id="limEn"> Bật bảo vệ công tắc</label><label><input type="checkbox" id="limInv"> Đảo mức chân</label><label><input type="checkbox" id="limAuto"> Tự về gốc khi bật nguồn</label></div></div>
     <div class="items" style="grid-template-columns:repeat(auto-fit,minmax(120px,1fr));margin-top:14px">
      <div class="it"><svg class="i"><use href="#i-toggle-right"/></svg><div><span class="c">Mức chân</span><b id="lLv">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-triangle-alert"/></svg><div><span class="c">Đang chạm</span><b id="lHit">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-house"/></svg><div><span class="c">Về gốc</span><b id="lHome">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-move-horizontal"/></svg><div><span class="c">Hành trình</span><b id="lSpan">–</b></div></div></div>
     <div class="msg" id="limMsg"></div>
     <div class="acts"><button class="btn" onclick="home(2)"><svg class="i"><use href="#i-move-horizontal"/></svg>Dò 2 công tắc</button><button class="btn" onclick="home(1)"><svg class="i"><use href="#i-house"/></svg>Về gốc</button><span class="sp"></span><button class="btn p" onclick="limSave()"><svg class="i"><use href="#i-save"/></svg>Lưu</button></div></div>
    <div class="card"><h3>Auto-tune PID</h3><p >Motor tự chạy qua lại để đo mô hình rồi tính Kp, Ki, Kd. Tháo vật vướng và để trục quay tự do trước khi bắt đầu.</p>
     <span style="color:var(--mut)">Mức</span> <span class="seg" id="sAg"><button data-v="0">Mềm</button><button data-v="1" class="on">Vừa</button><button data-v="2">Nhanh</button></span>
     <div style="display:flex;align-items:center;gap:10px;margin:14px 0"><div class="bar"><i id="tuneBar"></i></div><span id="tunePct" style="width:40px;text-align:right">0%</span></div>
     <div class="msg" id="tuneMsg"></div>
     <div class="acts"><span class="sp"></span><button class="btn d" onclick="abortTune()">Huỷ</button><button class="btn p" onclick="tune()"><svg class="i"><use href="#i-wand-sparkles"/></svg>Bắt đầu Auto-tune</button></div></div>
   </div>
   <div class="card" style="margin-top:16px"><h3><svg class="i"><use href="#i-gauge"/></svg>Gán cảm biến INA<span class="r">Con INA nào đo dòng nào</span></h3>
    <p >Bật bơm hoặc cho động cơ chạy rồi xem con INA nào nhảy số, sau đó chọn đúng dòng cho con đó ở cột "Đang đo dòng". Ví dụ bật bơm mà con 0x41 nhảy thì chọn "Tải" cho 0x41. Chọn trùng dòng thì hai con tự đổi chỗ cho nhau. Dấu của dòng: tấm pin và tải phải dương; ắc quy dương là đang sạc, âm là đang xả. Cột "Chiều dòng" để Tự động thì ESP32 tự sửa khi thấy ngược, hoặc chọn tay Thuận / Đảo. Đổi xong là lưu ngay, tắt nguồn không mất.</p>
    <div style="overflow-x:auto"><table><thead><tr><th>Con INA</th><th>Đang đo dòng</th><th>Dòng (mA)</th><th>Chiều dòng</th><th>Điện áp (V)</th><th>Điện trở đo (Ω)</th><th>Chip</th></tr></thead><tbody id="mapT"><tr><td colspan="7">Đang đọc…</td></tr></tbody></table></div>
    <div class="msg" id="mapMsg"></div>
    <div class="acts" id="mapAu" style="display:none;align-items:center;flex-wrap:wrap"><span id="mapAuT"></span><button class="btn p" onclick="mapKeep()">Giữ cách gán này</button></div>
    <div style="margin-top:12px"><b>Chỉnh theo đồng hồ VOM</b><div class="h">Mắc VOM nối tiếp với con INA cần chỉnh, chờ dòng đứng yên rồi gõ số ampe VOM đang chỉ. Chỉnh ở dòng càng lớn càng đúng.</div></div>
    <div class="acts" style="align-items:center;flex-wrap:wrap"><select class="f" id="calA" style="width:auto;min-width:150px" aria-label="Con INA cần chỉnh"></select><input class="f" id="calV" style="width:110px" inputmode="decimal" placeholder="vd 2,35" aria-label="Số ampe trên VOM"><span>A</span><button class="btn p" onclick="calVom()">Chỉnh</button><button class="btn" onclick="calDef()">Bỏ chỉnh con này</button></div>
    <div class="msg" id="calMsg"></div>
    <div class="acts" style="align-items:center;flex-wrap:wrap"><span style="color:var(--mut)">Thử bơm: <b id="mapPump">–</b></span><button class="btn p" onclick="pump(1)"><svg class="i"><use href="#i-power"/></svg>Bật bơm</button><button class="btn" onclick="pump(0)">Tắt bơm</button><span class="sp"></span><button class="btn" onclick="mapDef()">Về mặc định</button></div></div>
   <div class="card" style="margin-top:16px"><h3><svg class="i"><use href="#i-sun"/></svg>Cảm biến bức xạ và PR<span class="r" id="luxNow"></span></h3>
    <p >Cảm biến SEN0540 đo lux, ESP32 chia cho hệ số để ra W/m². Hệ số 120 chỉ gần đúng. Nếu mượn được máy đo bức xạ, đặt máy cạnh cảm biến, cùng hướng với tấm pin, lúc trời nắng ổn định rồi nhập số của máy vào ô hiệu chuẩn.</p>
    <div class="form"><div><label for="x_k">Hệ số lux / (W/m²)</label><input class="f" id="x_k"><div class="h">20 – 500, mặc định 120</div></div>
     <div><label for="x_wp">Công suất tấm pin</label><input class="f" id="x_wp"><div class="h">Wp, ghi trên tem sau tấm pin</div></div>
     <div><label for="x_ref">Hiệu chuẩn: máy đo đang chỉ</label><div class="axc"><input class="f" id="x_ref" placeholder="W/m², ví dụ 850"><button class="btn" onclick="luxCal()">Hiệu chuẩn</button></div><div class="h">Tự tính lại hệ số và lưu</div></div></div>
    <div class="msg" id="luxMsg"></div>
    <div class="acts"><button class="btn" onclick="luxRst()"><svg class="i"><use href="#i-rotate-ccw"/></svg>Tính PR lại từ 0</button><span class="sp"></span><button class="btn p" onclick="luxSave()"><svg class="i"><use href="#i-save"/></svg>Lưu</button></div></div>
   <div class="card" id="pinC" style="margin-top:16px"><h3><svg class="i"><use href="#i-cpu"/></svg>Sơ đồ chân ESP32<span class="r"><button class="btn" onclick="pinPng()"><svg class="i"><use href="#i-download"/></svg>Tải ảnh</button></span></h3>
    <p>Số chân đọc từ code đang chạy trong ESP32. Chân công tắc hành trình theo cài đặt trên web, SDA/SCL theo kết quả tự dò. Phần nguồn lấy theo sơ đồ đấu dây.</p>
    <div class="msg bad" id="pinMsg" style="margin:0 0 10px"></div>
    <div class="pins"><div id="pinS"></div><div class="tw"><table><thead><tr><th>Thiết bị</th><th>Nối vào</th><th>Hiện tại</th></tr></thead><tbody id="pinT"></tbody></table></div></div></div>
  </div>
 </div>
 </div>
</div>
<div id="toast" role="status"></div>
<script>
{
const $=id=>document.getElementById(id);
const PW='1111';
const SN=['Ngắt motor','Đang chạy','Auto-tune','LỖI','Dò xung/vòng'];
const RST={4:'phần mềm bị treo (panic)',5:'watchdog',6:'watchdog',7:'watchdog',9:'sụt áp nguồn (brownout)'};
const LIMS=[-1,5,15,12,2,0,39];
let page=0,AM=0,AX=2,STEP=5,WIN=600,ok=false,fails=0,lastUp=-1;
const S={d:[null,null],l:null,p:null,i:null};
const H={Pv:[],P:[],a0:[],t0:[],a1:[],t1:[],l0:[],l1:[],s:[],G:[],R:[]};const REC=[];window.REC=REC;
let lastRec=0,alerts=[],nCrit=0,nWarn=0;
// ---------- tiện ích ----------
async function get(u,ms=4000){const c=new AbortController(),to=setTimeout(()=>c.abort(),ms);try{const r=await fetch(u,{signal:c.signal});return await r.json()}finally{clearTimeout(to)}}
const fx=(v,n=1)=>v==null||isNaN(v)?'–':(+v).toFixed(n);
const now=()=>new Date().toLocaleTimeString('vi-VN');
function msg(id,t,cls){const e=$(id);e.textContent=t;e.className='msg'+(cls?' '+cls:'')}
function seg(id,v){$(id).querySelectorAll('button').forEach(b=>b.classList.toggle('on',b.dataset.v==String(v)))}
function log(level,text){const cls=level=='Nghiêm trọng'?'badt':level=='Cảnh báo'?'wt':'';
 $('logT').insertAdjacentHTML('afterbegin',`<tr><td>${now()}</td><td class="${cls}">${level}</td><td></td></tr>`);$('logT').rows[0].cells[2].textContent=text;
 if($('logT').rows.length>300)$('logT').deleteRow(300);
 if(level=='Nghiêm trọng')nCrit++;if(level=='Cảnh báo')nWarn++;
 if(level!='Thông tin'){alerts.unshift([now(),level,text]);alerts.length=Math.min(alerts.length,3)}drawAlerts()}
function drawAlerts(){$('bellN').textContent=nCrit+nWarn||'';
 if(!alerts.length){$('alBox').innerHTML='<div class="empty"><svg class="i"><use href="#i-bell-off"/></svg><div>Không có cảnh báo</div></div>';return}
 $('alBox').innerHTML=`<div style="margin-bottom:8px"><span class="badt">Nghiêm trọng ${nCrit}</span> &nbsp; <span class="wt">Cảnh báo ${nWarn}</span></div>`+alerts.map(()=>'<div style="padding:6px 0;border-top:1px solid #f0f1f6"><span style="color:var(--mut)"></span> <span></span></div>').join('');
 const rows=$('alBox').querySelectorAll('div+div');alerts.forEach((a,i)=>{rows[i].children[0].textContent=a[0];rows[i].children[1].textContent=a[2];rows[i].children[1].className=a[1]=='Nghiêm trọng'?'badt':'wt'})}
const T=(k,t,c)=>document.querySelectorAll('[data-t='+k+']').forEach(e=>{e.textContent=t;if(c!=null)e.className=c});
let tTo;function toast(t,c){const e=$('toast');e.textContent=t;e.className='on '+(c||'');clearTimeout(tTo);tTo=setTimeout(()=>e.className='',3000)}
function say(t,c){msg('opMsg',t,c);toast(t,c)}
window.go=n=>{page=n;document.querySelectorAll('button.nav').forEach((e,i)=>e.classList.toggle('on',i===n));document.querySelectorAll('.page').forEach((e,i)=>e.classList.toggle('on',i===n));if(n!==4)lockAdv();document.querySelector('.scroll').scrollTop=0;try{history.replaceState(null,'','#'+n)}catch(e){}drawAll()};
async function cmd(m,q){if(/target|jog|home/.test(q))ESrun(1);try{const r=await get('/cmd?m='+m+'&'+q);return r&&r.ok}catch(e){log('Cảnh báo','Không gửi được lệnh: '+q);return false}}
async function track(m,on){try{const r=await get('/ldrcmd?track='+(on?1:0)+(m==2?'&all=1':'&m='+m));return r&&r.ok}catch(e){return false}}
const axes=()=>AX==2?[0,1]:[AX];
// ---------- vận hành ----------
$('sAx').querySelectorAll('button').forEach(b=>b.onclick=()=>{AX=+b.dataset.v;seg('sAx',AX);render()});
const axn=()=>AX==2?'cả hai trục':'trục '+(AX+1),NOK='Không gửi được lệnh, kiểm tra kết nối ESP32';
$('sStep').querySelectorAll('button').forEach(b=>b.onclick=()=>{STEP=+b.dataset.v;seg('sStep',STEP)});
$('sWin').querySelectorAll('button').forEach(b=>b.onclick=()=>{WIN=+b.dataset.v;seg('sWin',WIN);drawAll()});
// Firmware bỏ qua lệnh góc khi đang auto-tune, nên báo trước thay vì im lặng
const busy=m=>{const b=S.d[m]&&S.d[m].state==2;if(b)say('Trục '+(m+1)+' đang auto-tune, bấm Dừng trước','bad');return b};
window.setMode=async on=>{const r=await track(AX,on);if(r)log('Thông tin',(on?'Bật':'Tắt')+' bám sáng '+axn());
 say(r?(on?'Đã bật bám sáng ':'Đã tắt bám sáng ')+axn():on?'Không bật được bám sáng. Xem trạng thái motor và cặp LDR.':NOK,r?'ok':'bad')};
window.stopAx=async()=>{let r=await track(AX,0);for(const m of axes())r=await cmd(m,'stop=1')&&r;say(r?'Đã dừng '+axn():'Chưa dừng được, kiểm tra kết nối rồi bấm lại',r?'ok':'bad');if(r)log('Thông tin','Dừng '+axn())};
window.homeAx=async()=>{for(const m of axes())if(busy(m))return;let r=await track(AX,0);for(const m of axes())r=await cmd(m,'target=0')&&r;say(r?'Đang đưa '+axn()+' về 0°':NOK,r?'ok':'bad')};
window.setAng=async m=>{const t=$('g'+m).value.trim().replace(',','.'),v=t===''?NaN:+t;if(!isFinite(v)){say('Góc trục '+(m+1)+' chưa hợp lệ','bad');return}
 if(busy(m))return;const r=await track(m,0)&&await cmd(m,'target='+v);say(r?'Trục '+(m+1)+' đang đến '+v+'°':NOK,r?'ok':'bad')};
window.jog=async(m,d)=>{if(busy(m))return;const r=await track(m,0)&&await cmd(m,'jog='+d*STEP);say(r?'Trục '+(m+1)+(d>0?' +':' −')+STEP+'°':NOK,r?'ok':'bad')};
[0,1].forEach(m=>{$('pre'+m).innerHTML=[-90,-60,-30,0,30,60,90].map(a=>`<button class="btn" onclick="g${m}.value=${a};setAng(${m})">${a}°</button>`).join('')});
window.pump=async on=>{try{S.p=await get('/pumpcmd?on='+on);S.pt=Date.now();log('Thông tin',on?'Bật bơm':'Tắt bơm');toast(on?'Đã bật bơm':'Đã tắt bơm');render()}catch(e){log('Cảnh báo','Không gửi được lệnh bơm');toast(NOK,'bad')}};
window.emer=async()=>{const r=[await track(2,0),await cmd(0,'stop=1'),await cmd(1,'stop=1')];let p=false;try{S.p=await get('/pumpcmd?on=0');S.pt=Date.now();p=!S.p.on}catch(e){}
 const bad=[!r[0]&&'bám sáng',!r[1]&&'motor 1',!r[2]&&'motor 2',!p&&'bơm'].filter(Boolean);
 say(bad.length?'CHƯA dừng được: '+bad.join(', ')+'. Bấm lại hoặc ngắt nguồn.':'Đã dừng cả hai motor và tắt bơm',bad.length?'bad':'ok');log('Nghiêm trọng',bad.length?'DỪNG KHẨN CẤP chưa xong: '+bad.join(', '):'Đã bấm DỪNG KHẨN CẤP');render()};
// ---------- hiệu chỉnh góc theo điện thoại: số xung/vòng mới = cũ x (góc web đo được / góc điện thoại đo được) ----------
let CAL={m:1,a:null,p:0,cpr:0,n:0};const cnum=id=>{const t=$(id).value.trim().replace(',','.');return t===''?NaN:+t},c1=v=>v.toFixed(1).replace('.',',');
const calReset=()=>{CAL.a=null;CAL.n=0;$('cAct').style.display='none'};
$('sCal').querySelectorAll('button').forEach(b=>b.onclick=()=>{CAL.m=+b.dataset.v;seg('sCal',CAL.m);calReset();msg('cRes','')});
setInterval(()=>{const d=S.d[CAL.m];$('cNow').textContent='Web đang báo: '+(d?c1(d.pos)+'°'+(CAL.a!=null?' (đã quay '+c1(Math.abs(d.pos-CAL.a))+'° từ mốc đầu)':''):'–')},500);
window.calMark=()=>{const d=S.d[CAL.m],p=cnum('c0');if(!d){msg('cRes','Chưa đọc được góc từ ESP32','bad');return}if(!isFinite(p)){msg('cRes','Nhập góc điện thoại lúc đầu rồi bấm lại','bad');return}
 calReset();CAL.a=d.pos;CAL.p=p;CAL.cpr=d.cpr;msg('cRes','Đã ghi mốc đầu: web '+c1(d.pos)+'°, điện thoại '+c1(p)+'°. Giờ quay trục, chờ đứng yên rồi nhập góc sau.','ok')};
window.calCalc=()=>{const d=S.d[CAL.m],p=cnum('c1');$('cAct').style.display='none';CAL.n=0;if(CAL.a==null||!d){msg('cRes','Bấm "Ghi mốc đầu" trước','bad');return}
 if(!isFinite(p)){msg('cRes','Nhập góc điện thoại sau khi quay','bad');return}
 if(d.cpr!=CAL.cpr){calReset();msg('cRes','Số xung/vòng vừa bị đổi, ghi mốc đầu lại','bad');return}
 if(Math.abs(d.vel)>0.3){msg('cRes','Trục còn đang quay, chờ đứng yên rồi bấm lại','bad');return}
 const dw=Math.abs(d.pos-CAL.a),dp=Math.abs(p-CAL.p);if(dp<10||dw<1){msg('cRes','Quay ít nhất 10° (nên 20° trở lên) thì kết quả mới tin được. Web đo '+c1(dw)+'°, điện thoại đo '+c1(dp)+'°.','bad');return}
 const k=dw/dp,e=(k-1)*100;CAL.n=CAL.cpr*k;
 const t='Web đo '+c1(dw)+'°, điện thoại đo '+c1(dp)+'°. '+(Math.abs(e)<1?'Lệch dưới 1%, không cần chỉnh.':'Web đang báo '+(e>0?'LỚN':'NHỎ')+' hơn thực tế '+c1(Math.abs(e))+'%. Số xung/vòng: '+c1(CAL.cpr)+' → '+c1(CAL.n)+'.');
 msg('cRes',t,Math.abs(e)<1?'ok':'');log('Thông tin','Hiệu chỉnh trục '+(CAL.m+1)+': '+t);if(Math.abs(e)>=1)$('cAct').style.display=''};
window.calApply=async w=>{if(!CAL.n)return;const ms=w==2?[0,1]:[CAL.m];for(const m of ms)if(busy(m))return;let r=true;for(const m of ms)r=await cmd(m,'recal='+CAL.n.toFixed(1))&&r;
 const t=r?'Đã lưu số xung/vòng '+c1(CAL.n)+' cho '+(w==2?'cả 2 động cơ':'trục '+(CAL.m+1))+'. Motor đang ngắt, đo lại 1 lần để kiểm tra.':NOK;msg('cRes',t,r?'ok':'bad');toast(t,r?'ok':'bad');if(r){log('Thông tin',t);calReset()}};
// ---------- đọc dữ liệu ----------
async function readData(m){const d=await get('/data?m='+m+'&ns=1');const prev=S.d[m];S.d[m]=d.st;ESrun(d.st.run);
 const st=d.st;if(prev){if(st.state!=prev.state&&st.state==3)log('Nghiêm trọng','Motor '+(m+1)+': '+st.msg);
  if(st.lim.hit&&!prev.lim.hit)log('Cảnh báo','Motor '+(m+1)+' chạm công tắc hành trình');
  if(prev.state==2&&st.state!=2)log('Thông tin','Motor '+(m+1)+' xong auto-tune: '+st.msg)}
 if(m==0){if(lastUp>=0&&st.up+2<lastUp)log('Nghiêm trọng','ESP32 vừa khởi động lại. Lý do: '+(RST[st.rst]||'mã '+st.rst));lastUp=st.up}}
async function poll(){try{await readData(0);await readData(1);S.l=await get('/ldrdata');
  if(!S.p||Date.now()-S.pt>3000){S.p=await get('/pumpdata');S.pt=Date.now()}
  if(!S.i||Date.now()-S.it>1000){try{S.i=await get('/ina')}catch(e){};S.it=Date.now()}
  if(!ok&&fails>=2)log('Thông tin','Đã kết nối lại ESP32');ok=true;fails=0;sample()}
 catch(e){fails++;if(fails==2){ok=false;log('Cảnh báo','Mất kết nối ESP32, đang thử lại')}}
 render();setTimeout(poll,document.hidden?3000:600)}
function inaCh(k){const i=S.i;if(!i||!i.ch)return null;const c=i.ch.find(c=>c.k==k);return c&&c.ok?c:null}
const EN={pv:0,tai:0,tu:0};
function push(a,v,n=3600){a.push(v);if(a.length>n)a.shift()}
function sample(){const t=Date.now();if(t-lastRec<1000)return;const dt=Math.min(t-lastRec,5000)/36e5;lastRec=t;const d0=S.d[0],d1=S.d[1],l=S.l,p=S.p;
 const P=d0.ina?d0.V*d0.mA/1000:null;push(H.P,[t,P]);const ac=inaCh('acquy'),pv=inaCh('pin'),Pv=pv?pv.V*pv.mA/1000:null;push(H.Pv,[t,Pv]);
 if(P!=null&&Pv!=null){const a=Math.max(0,Pv),b=Math.max(0,P);EN.pv+=a*dt;EN.tai+=b*dt;EN.tu+=Math.min(a,b)*dt}
 const dh=S.i&&S.i.dht&&S.i.dht.ok?S.i.dht:null;push(H.a0,[t,d0.pos]);push(H.t0,[t,d0.tgt]);push(H.a1,[t,d1.pos]);push(H.t1,[t,d1.tgt]);
 push(H.l0,[t,l.ax[0].d]);push(H.l1,[t,l.ax[1].d]);push(H.s,[t,p.pct]);
 const x=S.i&&S.i.lux&&S.i.lux.ok?S.i.lux:null;push(H.G,[t,x?x.g:null]);push(H.R,[t,x&&x.pr>=0?x.pr*100:null]);
 REC.push([new Date(t).toLocaleString('vi-VN'),fx(d0.V,2),fx(d0.mA,0),fx(P,2),fx(d0.pos,2),fx(d0.tgt,2),fx(d1.pos,2),fx(d1.tgt,2),p.pct,p.on,pv?fx(pv.V,2):'',pv?fx(pv.mA,0):'',fx(Pv,2),dh?dh.t:'',dh?dh.h:'',x?x.lx:'',x?x.g:'',x&&x.pr>=0?fx(x.pr*100,1):'',ac?fx(ac.V,2):'',ac?fx(ac.mA,0):'',ac?fx(ac.V*ac.mA/1000,2):'']);if(REC.length>36000)REC.shift();
 if(page==0||page==2)drawAll()}
// ---------- hiển thị ----------
function stName(st,trk){if(!st)return'–';if(st.man)return'Chạy tay';if(trk&&trk.on)return'Bám sáng';return st.state==1&&st.hold?'Đã tới đích, giữ':SN[st.state]}
function render(){$('cDot').style.background=ok?'#34c759':fails?'#ff5a5f':'#8a90a3';document.body.classList.toggle('lost',!ok&&fails>1);$('cT').textContent=ok?'Đã kết nối':fails>1?'Mất kết nối':fails?'Chậm…':'Đang kết nối';
 $('ipT').textContent=location.host;$('sIp').textContent=location.host||'–';$('sConn').textContent=$('cT').textContent;if(!ok&&fails>1)T('chip','● Mất kết nối','chip off');
 const d0=S.d[0],d1=S.d[1],l=S.l,p=S.p;if(!d0||!d1||!l)return;
 renderLux();
 if(d0.ina){$('kP').textContent=fx(d0.V*d0.mA/1000,2)}
 renderIna(d0);
 [d0,d1].forEach((d,m)=>{$('a'+m).textContent=fx(d.pos)+'°';$('d'+m).textContent='đích '+fx(d.tgt)+'°';T('p'+m,fx(d.pos)+'°')});
 $('l01').textContent=l.v[0]+' / '+l.v[1];$('l23').textContent=l.v[2]+' / '+l.v[3];
 [0,1].forEach(m=>{const a=l.ax[m];$('t'+m).textContent=a.on?a.tsn+', lệch '+a.d:stName(S.d[m],a);$('t'+m).className=a.on?'okt':'';$('sM'+m).textContent=stName(S.d[m],a)});
 const on0=l.ax[0].on,on1=l.ax[1].on,on=AX==2?(on0&&on1?1:!on0&&!on1?0:-1):l.ax[AX].on;seg('sMode',on);
 T('trk',on0&&on1?'Tự động, cả hai trục':!on0&&!on1?'Tắt, điều khiển tay':'Tự động trục '+(on0?1:2));
 const mv=d=>d.man||d.state==2||d.state==4||d.state==1&&!d.hold,run=mv(d0)||mv(d1),err=d0.state==3||d1.state==3;
 $('opSt').innerHTML=err?'<span class="badt">● Motor báo lỗi</span>':run?'<span class="okt">● Đang quay</span>':'● Đứng yên';
 if(ok)T('chip',err?'● Motor báo lỗi':on0||on1?'● Đang bám sáng':run?'● Đang quay':'● Sẵn sàng',err?'chip off':'chip');
 const u=d0.up;$('sUp').textContent=Math.floor(u/3600)+' giờ '+Math.floor(u%3600/60)+' phút';$('sUpd').textContent=now();
 if(p){T('soil',p.pct+' %'+(p.pct<35?', khô':p.pct>=65?', đủ ẩm':''));document.querySelectorAll('[data-w=soil]').forEach(e=>e.style.width=p.pct+'%');
  T('pump',p.on?'Đang chạy':'Đang tắt',p.on?'okt':'');$('pRaw').textContent=p.raw;$('pDo').textContent=p.do<0?'Không nối':p.do?'Khô (1)':'Ướt (0)'}
 if(page==0){drawFlow(mv(d0),mv(d1));drawSplit()}if(page<2)drawTrk(d0,d1);
 if(page==4&&$('adv').style.display!='none')advLive();$('nRec').textContent=REC.length}
// ---------- sơ đồ dòng năng lượng: vệt sáng chạy từ nguồn tới nơi nhận. Tải đo chung 1 con INA nên motor và bơm chỉ hiện trạng thái ----------
const GEAR='M-1.4 -6.0L-1.1 -8.5L1.1 -8.5L1.4 -6.0L3.3 -5.3L5.2 -6.8L6.8 -5.2L5.3 -3.3L6.0 -1.4L8.5 -1.1L8.5 1.1L6.0 1.4L5.3 3.3L6.8 5.2L5.2 6.8L3.3 5.3L1.4 6.0L1.1 8.5L-1.1 8.5L-1.4 6.0L-3.3 5.3L-5.2 6.8L-6.8 5.2L-5.3 3.3L-6.0 1.4L-8.5 1.1L-8.5 -1.1L-6.0 -1.4L-5.3 -3.3L-6.8 -5.2L-5.2 -6.8L-3.3 -5.3ZM0 -2.6a2.6 2.6 0 1 0 .01 0z',FN={
 pv:[64,44,'M64 74V130Q64 144 78 144H166',0,'#f5b800','#fff8dd','Tấm pin','#946a00','<path class="ac" opacity=".35" d="M-11 0h22l3 11h-28z"/><path class="ic" d="M-11 0h22l3 11h-28zM-12.500 5.500h25M-4-0l-1.300 11M4 0l1.300 11M0 11v4M-6 15h12"/><circle class="ac" cx="0" cy="-7.500" r="3.200"/><path class="ic ray" d="M0-14.500v1M-7-7.500h1M6-7.500h1M-5-12.500l.7.7M5-12.500l-.7.7"/>'],
 bat:[336,44,'M234 144H322Q336 144 336 130V74','M336 74V130Q336 144 322 144H234','#34c759','#e6f9eb','Ắc quy','#16803a','<path class="ic" d="M-10-8v-3.500h5V-8M5-8v-3.500h5V-8"/><g class="ac"><rect class="lv" x="-12.500" y="7" width="25" height="4" rx="1"/><rect class="lv" x="-12.500" y="1.800" width="25" height="4" rx="1" opacity=".75"/><rect class="lv" x="-12.500" y="-3.400" width="25" height="4" rx="1" opacity=".5"/></g><rect class="ic" x="-15" y="-8" width="30" height="21.500" rx="3"/><path d="M2.200-5.500l-7 8.500h4.300l-1.700 7 7.400-8.700H.8z" fill="#fff" stroke="#2d2650" stroke-width="1.200" stroke-linejoin="round"/>'],
 m0:[64,246,'M166 162H78Q64 162 64 176V216',0,'#ff5a5f','#ffeeee','Motor trục 1','#c93338','<g transform="translate(0 -3)"><path class="ac spin" opacity=".9" fill-rule="evenodd" d="'+GEAR+'"/></g><path class="ic" d="M-13 6Q-9 13 0 13T13 6M-14.500 10.500L-13 5.500L-8 7M14.500 10.500L13 5.500L8 7"/>'],
 bom:[200,246,'M200 186V216',0,'#2f9bf0','#e6f3fe','Máy bơm','#1767ad','<path class="ic" d="M-3-7H10V-3M7-3h6M-10 13H5M-7 13l1.500-4M2 13L.5 9"/><circle class="ic" cx="-3" cy="1.500" r="8.500"/><path class="ac spin" d="M-3 1.500C-5-1-4-4-1-5 0-2-1 0-3 1.500zM-3 1.500C0 1 3 3 2.600 6-.5 5.800-2.300 4-3 1.500zM-3 1.500C-4 4.500-7 5.500-9.300 3.700-7.700 1-5.500.5-3 1.500z"/><path class="ac drop" d="M10 0c1.700 2.200 2.300 3.200 2.300 4.300a2.300 2.300 0 0 1-4.600 0C7.700 3.200 8.300 2.200 10 0z"/>'],
 m1:[336,246,'M234 162H322Q336 162 336 176V216',0,'#ff5a5f','#ffeeee','Motor trục 2','#c93338','<g transform="translate(-3 0)"><path class="ac spin" opacity=".9" fill-rule="evenodd" d="'+GEAR+'"/></g><path class="ic" d="M6-13Q13-9 13 0T6 13M10.500-14.500L5.500-13L7-8M10.500 14.500L5.500 13L7 8"/>']};
{let o='<defs>'+[['bat',234,144,336,80],['m0',166,162,64,210],['bom',200,186,200,216],['m1',234,162,336,210]].map(([k,x,y,u,v])=>`<linearGradient id="g-${k}" gradientUnits="userSpaceOnUse" x1="${x}" y1="${y}" x2="${u}" y2="${v}"><stop id="gs-${k}" stop-color="#f5b800"/><stop offset=".8" stop-color="${FN[k][4]}"/></linearGradient>`).join('')+'<linearGradient id="gbx" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#fff"/><stop offset="1" stop-color="#e3e5f1"/></linearGradient></defs>';
 for(const k in FN){const d=FN[k][2],p=c=>`<path class="${c}" d="${d}"/>`;o+=p('base')+`<g class="fl off" id="f-${k}" stroke="${k=='pv'?'#f5b800':`url(#g-${k})`}">${p('trk')+p('cm c1')+p('cm c2')+p('cm c3')+p('cm c4')}</g>`}
 o+='<ellipse cx="200" cy="184" rx="34" ry="4" fill="#1b1340" opacity=".08"/><rect x="168" y="118" width="64" height="64" rx="9" fill="url(#gbx)" stroke="#c9cde0"/><path d="M164 121q0-9 9-9h54q9 0 9 9v3h-72z" fill="#3b3654"/><rect x="176" y="131" width="48" height="22" rx="4" fill="#1b1340"/><path id="f-scr" d="M180 143h7l4-7 6 12 5-9 3 4h15" fill="none" stroke="#5fd6b5" stroke-width="1.800" stroke-linecap="round" stroke-linejoin="round"/><circle id="f-led" cx="181" cy="167" r="3.500" fill="#c9cde0"/><path d="M190 164h34M190 170h22" stroke="#b9bccb" stroke-width="2.500" stroke-linecap="round"/><text class="wn" x="200" y="104" text-anchor="middle">Tủ điện</text><text class="wv" id="f-tai" x="212" y="206" fill="#c93338"></text>';
 for(const k in FN){const[x,y,,,c,bg,n,tc,ic]=FN[k],u=y<100,l=x<200,tx=u?l?102:298:x,an=u?l?'start':'end':'middle';
  o+=`<g class="nd" id="nd-${k}" style="--c:${c};--b:${bg}"><g transform="translate(${x} ${y})"><circle class="pu" r="27"/><circle class="bg" r="27"/>${ic}</g></g><text class="wn" id="n-${k}" text-anchor="${an}" x="${tx}" y="${u?39:y+45}">${n}</text><text class="wv" id="v-${k}" fill="${tc}" text-anchor="${an}" x="${tx}" y="${u?59:y+64}">-/-</text>`}
 $('flow').innerHTML=`<svg class="d flow" viewBox="14 8 372 308" role="img" aria-label="Sơ đồ dòng năng lượng">${o}</svg>`}
// bật/tắt vệt sáng; công suất lớn thì chạy nhanh hơn; rev: đổi chiều đường đi (ắc quy xả)
function fl(k,on,w,rev){const e=$('f-'+k),n=$('nd-'+k);e.classList.toggle('off',!on);n.classList.toggle('on',!!on);const t=Math.max(.7,Math.min(2.4,2.4/Math.pow(Math.max(w,1)/4,.35))).toFixed(1)+'s';if(e.T!=t){e.T=t;e.style.setProperty('--t',t)}
 if(FN[k][3]&&e.V!=!!rev){e.V=!!rev;e.querySelectorAll('path').forEach(p=>p.setAttribute('d',FN[k][rev?3:2]))}}
// Chạy thử 10 giây để xem hiệu ứng khi chưa có nắng: chỉ bật vệt sáng, không đổi số đo và không gửi lệnh cho ESP32
let demoT=0;window.flowDemo=()=>{demoT=Date.now()+10000;render()};
function drawFlow(r0,r1){const pv=inaCh('pin'),ac=inaCh('acquy'),tai=inaCh('tai'),W=c=>Math.abs(c.V*c.mA/1000),p=S.p,d=S.d[0],tw=tai?W(tai):d.ina?Math.abs(d.V*d.mA/1000):null,D=Date.now()<demoT;let P=pv&&Math.abs(pv.mA)>20,sac=ac&&ac.mA>20,xa=ac&&ac.mA<-20,B=p&&p.on;if(D){P=sac=B=r0=r1=true;xa=false}
 fl('pv',P,pv?W(pv):0);$('v-pv').textContent=pv?fx(W(pv))+' W':'-/- W';
 fl('bat',sac||xa,ac?W(ac):0,xa);$('nd-bat').classList.toggle('chg',!!sac);$('v-bat').textContent=ac?fx(W(ac))+' W':'-/- W';$('n-bat').textContent='Ắc quy'+(ac?D?'':sac?' · đang sạc':xa?' · đang xả':' · nghỉ':'');
 const src=P?'#f5b800':'#34c759';for(const k of['bat','m0','bom','m1'])$('gs-'+k).setAttribute('stop-color',k=='bat'&&xa?'#34c759':src);
 $('f-tai').textContent='Tải '+(tw==null?'-/-':fx(tw))+' W';$('f-led').setAttribute('fill',ok?'#34c759':'#c9cde0');
 [['m0',r0],['m1',r1]].forEach(([k,r],m)=>{fl(k,r,8);if(D)return;const e=$('v-'+k),x=S.d[m].state==3;e.textContent=r?'Đang quay':x?'Lỗi':'Đứng yên';e.setAttribute('fill',r||x?'#c93338':'#6b7086')});
 fl('bom',B,8);if(D)B=p&&p.on;$('v-bom').textContent=!p?'-/-':B?'Đang chạy':'Đang tắt';$('v-bom').setAttribute('fill',B?'#1767ad':'#6b7086');
 const a=[P&&'tấm pin',xa&&'ắc quy'].filter(Boolean),z=[r0&&r1?'2 motor':r0?'motor trục 1':r1?'motor trục 2':'',B&&'máy bơm',sac&&'ắc quy'].filter(Boolean),J=x=>x.length>1?x.slice(0,-1).join(', ')+' và '+x[x.length-1]:x[0];
 $('fSay').textContent=D?'Đang chạy thử hiệu ứng, không phải dòng điện thật':!pv&&!ac?'Chưa đọc được INA tấm pin và ắc quy':a.length?'Điện từ '+J(a)+' đang đi tới '+(z.length?J(z):'tủ điện'):z.length?J(z)[0].toUpperCase()+J(z).slice(1)+' đang chạy, chưa đo được nguồn cấp':'Chưa có dòng điện đáng kể'}
function drawSplit(){const bar=(t,tot,x,lx,ly,cy)=>{const p=tot>.0005?Math.round(x/tot*100):0;return `<div><h4>${t}: <b>${vn(tot,2)} Wh</b></h4><div class="sbar"><u style="width:${p}%;background:#6f5bd8"></u><u style="flex:1;background:${tot>.0005?cy:'#eceef6'}"></u></div><p><span><i style="background:#6f5bd8"></i>${lx}: ${vn(x,2)} Wh</span><b>${p}%</b></p><p><span><i style="background:${cy}"></i>${ly}: ${vn(tot-x,2)} Wh</span><b>${tot>.0005?100-p:0}%</b></p></div>`};
 $('split').innerHTML=bar('Tấm pin làm ra',EN.pv,EN.tu,'Cấp thẳng cho tải','Dư, nạp ắc quy và tổn hao','#34c759')+bar('Tải đã dùng',EN.tai,EN.tu,'Từ tấm pin','Từ ắc quy','#d62667');
 const x=S.i&&S.i.lux;msg('spMsg',!inaCh('pin')?'Chưa đọc được INA tấm pin nên chưa cộng dồn.':x&&x.is?'INA tấm pin đang chạm trần đo dòng, điện tấm pin thật cao hơn số này.':'Tính từ công suất tấm pin và tải, chưa dùng số đo ắc quy.',!inaCh('pin')||x&&x.is?'bad':'')}
// ---------- hình tấm pin 2 trục (chiếu isometric) quay theo góc encoder, nét đứt là vị trí đích. 0° / 0° vẽ là tấm nằm ngang ----------
const IS=(x,y,z)=>[170+(x-y)*36,150+(x+y)*20.8-z*41],rad=Math.PI/180;
function pnl(a,b){const ca=Math.cos(a*rad),sa=Math.sin(a*rad),cb=Math.cos(b*rad),sb=Math.sin(b*rad);return(u,v,w=0)=>{const y=v*cb-w*sb,z=v*sb+w*cb;return IS(u*ca-y*sa,u*sa+y*ca,2+z)}}
const PG=(pts,at)=>'<path d="M'+pts.map(p=>p[0].toFixed(1)+' '+p[1].toFixed(1)).join('L')+'Z" '+at+'/>';
function drawTrk(d0,d1){const a=d0.pos,b=d1.pos,f=pnl(a,b),q=(u0,v0,u1,v1,w)=>[f(u0,v0,w),f(u1,v0,w),f(u1,v1,w),f(u0,v1,w)];
 const nx=Math.sin(a*rad)*Math.sin(b*rad),ny=-Math.cos(a*rad)*Math.sin(b*rad),nz=Math.cos(b*rad),front=nx+ny+nz*1.15>0;
 const ring=[...Array(48)].map((_,i)=>IS(2.1*Math.cos(i*Math.PI/24),2.1*Math.sin(i*Math.PI/24),0));
 let o=PG(ring,'fill="#efedf9"');for(let g=0;g<360;g+=30){const c=Math.cos(g*rad),s=Math.sin(g*rad),m=g%90?1.95:1.8,p=IS(m*c,m*s,0),r=IS(2.1*c,2.1*s,0);o+=`<path d="M${p}L${r}" stroke="#b9b3d8" stroke-width="1.5"/>`}
 const hd=IS(1.7*Math.cos(a*rad),1.7*Math.sin(a*rad),0);o+=`<path d="M${IS(0,0,0)}L${hd}" stroke="#e0337a" stroke-width="2.5" stroke-linecap="round"/><circle cx="${hd[0]}" cy="${hd[1]}" r="4" fill="#e0337a"/>`;
 const post=`<path d="M${IS(0,0,0)}L${IS(0,0,1.9)}" stroke="#6786a8" stroke-width="11" stroke-linecap="round"/><path d="M${IS(0,0,.02)}L${IS(0,0,1.9)}" stroke="#9bb6d3" stroke-width="4" stroke-linecap="round"/>`;
 let pn=PG(q(-1.5,-1,1.5,1,0),`fill="${front?'#232a47':'#c5c9de'}" stroke="#1b1340" stroke-width="2" stroke-linejoin="round"`);
 if(front)for(let i=0;i<6;i++)for(let j=0;j<4;j++)pn+=PG(q(-1.44+i*.485,-.94+j*.475,-.99+i*.485,-.5+j*.475,0),`fill="${(i+j)%2?'#34509a':'#3d5cae'}"`);
 else pn+=`<path d="M${f(-1.5,0)}L${f(1.5,0)}M${f(-.7,-1)}L${f(-.7,1)}M${f(.7,-1)}L${f(.7,1)}" stroke="#8a8fa8" stroke-width="2.5"/>`;
 o+=front?post+pn:pn+post;
 if(Math.abs(d0.tgt-a)>1||Math.abs(d1.tgt-b)>1){const t=pnl(d0.tgt,d1.tgt);o+=PG([t(-1.5,-1),t(1.5,-1),t(1.5,1),t(-1.5,1)],'fill="none" stroke="#e0337a" stroke-width="1.8" stroke-dasharray="5 4"')}
 const h=`<svg class="d" viewBox="0 -22 340 237" style="max-width:420px" role="img" aria-label="Hình minh hoạ: trục 1 ở ${fx(a)} độ, trục 2 ở ${fx(b)} độ">${o}</svg>`;
 document.querySelectorAll('[data-trk]').forEach(e=>e.innerHTML=h)}
// Ghi nhật ký lúc từng con INA mất / có lại, và gợi ý chỗ kiểm tra
let inaSt={};
function inaWatch(i){i.ch.forEach(c=>{const o=inaSt[c.k],v=c.ok?1:0;if(o&&o.a==c.a&&o.v!=v)log(v?'Thông tin':'Cảnh báo',(v?'Có lại INA ':'Mất tín hiệu INA ')+c.n+' (0x'+c.a.toString(16)+')');inaSt[c.k]={a:c.a,v}});
 const no=i.ch.filter(c=>!c.ok),x=i.lux,b=i.bus,ng=i.ch.find(c=>c.ok&&c.k!='acquy'&&c.mA<-20);
 if(b){const sw=b.sda==b.c0&&b.scl==b.s0;$('inaInfo').textContent='I²C: SDA GPIO'+b.sda+', SCL GPIO'+b.scl+(sw?' (2 dây đang cắm ngược, ESP32 đã tự nhận)':b.sda!=b.s0||b.scl!=b.c0?' (tự dò)':'')}
 msg('inaMsg',!no.length?ng?'Dòng '+ng.n.toLowerCase()+' đang âm: INA đấu ngược IN+ / IN−, hoặc gán nhầm con. Nếu gán đúng rồi thì vào Nâng cao, Gán cảm biến INA, đổi Chiều dòng của con 0x'+ng.a.toString(16)+' (để Tự động thì vài giây nữa ESP32 tự sửa).':'':no.length<i.ch.length?'Không đọc được INA: '+no.map(c=>c.n+' (0x'+c.a.toString(16)+')').join(', ')+'. ESP32 đang tự dò lại, kiểm tra dây và địa chỉ của con này.':
  x&&x.ok?'Mất cả '+no.length+' con INA nhưng SEN0540 vẫn đọc được, nên đường SDA/SCL chưa chết hẳn. Kiểm tra trước dây VCC 3,3V và GND của nhóm INA.':b&&b.lo?'Mất hết cảm biến I²C: '+[b.lo&1?'GPIO'+b.s0+' (SDA)':'',b.lo&2?'GPIO'+b.c0+' (SCL)':''].filter(Boolean).join(' và ')+' đang bị kéo xuống 0V. Có dây chạm GND hoặc một con cảm biến hỏng / mất nguồn đang giữ đường dây, rút từng con để tìm.':'Mất hết cảm biến I²C, ESP32 đang tự dò lại cả chân SDA/SCL. Kiểm tra dây SDA 26, SCL 25, VCC, GND; nếu vẫn mất thì rút từng con để tìm con kéo chết đường dây.','bad')}
function renderIna(d0){const i=S.i,ac=inaCh('acquy'),pv=inaCh('pin');
 $('kV').textContent=ac?fx(ac.V,2):d0.ina?fx(d0.V,2):'–';$('kPv').textContent=pv?fx(pv.V*pv.mA/1000,2):'–';
 if(!i||!i.ch){$('sIna').textContent=d0.ina?'1 con (firmware cũ)':'Không thấy cảm biến';return}
 inaWatch(i);const n=i.ch.filter(c=>c.t).length;$('sIna').textContent=n?n+'/'+i.ch.length+' con đang đo':'Không thấy cảm biến';
 $('inaT').innerHTML=i.ch.map(c=>'<tr><td><b>'+c.n+'</b></td><td>0x'+c.a.toString(16).toUpperCase()+'</td><td>'+(c.t?'INA'+c.t:'<span style="color:var(--mut)">không thấy</span>')+'</td>'+
  (c.ok?'<td>'+fx(c.V,2)+'</td><td>'+(c.k=='acquy'&&c.mA>0?'+':'')+fx(c.mA,0)+(c.k=='acquy'?c.mA>20?' <span class="okt">đang sạc</span>':c.mA<-20?' <span class="wt">đang xả</span>':'':'')+'</td><td>'+fx(c.V*c.mA/1000,2)+'</td>':'<td>–</td><td>–</td><td>–</td>')+'</tr>').join('');
 const h=i.dht;if(h&&h.pin>=0){$('dhtT').textContent=h.ok?fx(h.t,1)+' °C · '+fx(h.h,1)+' % ẩm':'Không đọc được (kiểm tra dây DATA, trở 10k)';
  $('kT').textContent=h.ok?fx(h.t,1):'–';$('kH').textContent=h.ok?'°C · '+fx(h.h,0)+'%':'°C'}else $('dhtT').textContent='Chưa bật trong firmware'}
const vn=(v,n=0)=>(+v).toLocaleString('vi-VN',{minimumFractionDigits:n,maximumFractionDigits:n});
function renderLux(){const x=S.i&&S.i.lux,L=(id,t)=>$(id).textContent=t;if(!x){L('luxInfo','ESP32 chưa nạp bản code mới');return}
 const pv=inaCh('pin');L('luxInfo',x.ok?'Cảm biến SEN0540, số ước tính':'Không thấy cảm biến SEN0540');
 L('xLx',x.ok?vn(x.lx)+' lux':'–');L('xG',x.ok?vn(x.g)+' W/m²':'–');L('xPr',x.ok&&x.pr>=0?vn(x.pr*100,1)+' %':'–');L('xPra',x.pra>=0?vn(x.pra*100,1)+' %':'–');
 L('xE',x.s?vn(x.e,2)+' Wh':'–');L('xH',x.s?vn(x.h,1)+' Wh/m²':'–');
 const w=!x.ok?'Kiểm tra: công tắc trên module ở vị trí I2C, D/T vào GPIO26, C/R vào GPIO25, nguồn 3,3V.':x.sat?'Cảm biến ánh sáng chạm trần đo, bức xạ thật cao hơn số đang hiện.':x.is?'INA tấm pin đã chạm trần đo dòng nên PR bị tính thiếu. Cần INA có shunt nhỏ hơn (R010).':!pv?'Chưa đọc được INA tấm pin nên chưa tính được PR.':'';
 msg('xMsg',w||(x.pr<0?'Bức xạ dưới 50 W/m² thì không tính PR.':'Đã tính '+Math.floor(x.s/3600)+' giờ '+Math.floor(x.s%3600/60)+' phút. Ắc quy gần đầy thì bộ sạc giảm công suất, PR tụt dù hệ thống không lỗi.'),w?'bad':'')}
// ---------- biểu đồ SVG ----------
function chart(svg,series,win=WIN){const W=svg.clientWidth||600,Hh=svg.clientHeight||200,L=40,R=64,T=10,B=22;let lo=Infinity,hi=-Infinity,t0=Infinity,t1=-Infinity;
 const from=Date.now()-win*1000;series.forEach(s=>{s.d=s.d.filter(p=>p[0]>=from);const k=Math.ceil(s.d.length/600);if(k>1)s.d=s.d.filter((_,i)=>i%k==0||i==s.d.length-1)});
 series.forEach(s=>s.d.forEach(([t,v])=>{if(v==null)return;lo=Math.min(lo,v);hi=Math.max(hi,v);t0=Math.min(t0,t);t1=Math.max(t1,t)}));
 if(lo==Infinity){svg.innerHTML=`<text x="${W/2}" y="${Hh/2}" text-anchor="middle" fill="#6b7086" font-size="12">Chưa có dữ liệu</text>`;return}
 if(hi-lo<1e-6){hi+=1;lo-=1}const pad=(hi-lo)*.1;hi+=pad;lo-=pad;if(t1==t0)t1=t0+1;
 const X=t=>L+(W-L-R)*(t-t0)/(t1-t0),Y=v=>T+(Hh-T-B)*(1-(v-lo)/(hi-lo));let h='';
 for(let k=0;k<=4;k++){const v=lo+(hi-lo)*k/4,y=Y(v);h+=`<line x1="${L}" x2="${W-R}" y1="${y}" y2="${y}" stroke="#e2e4ef"/><text x="${L-6}" y="${y+4}" font-size="11" fill="#6b7086" text-anchor="end">${Math.abs(hi-lo)<10?v.toFixed(1):v.toFixed(0)}</text>`}
 for(let k=0;k<=3;k++){const t=t0+(t1-t0)*k/3;h+=`<text x="${X(t)}" y="${Hh-6}" font-size="11" fill="#6b7086" text-anchor="${k==0?'start':k==3?'end':'middle'}">${new Date(t).toLocaleTimeString('vi-VN')}</text>`}
 let ly=[];series.forEach(s=>{const pts=s.d.filter(p=>p[1]!=null).map(([t,v])=>X(t).toFixed(1)+','+Y(v).toFixed(1));if(pts.length<2)return;
  if(s.fill)h+=`<polygon points="${X(s.d[0][0])},${Hh-B} ${pts.join(' ')} ${X(s.d[s.d.length-1][0])},${Hh-B}" fill="${s.c}" opacity="${s.fill}"/>`;
  h+=`<polyline points="${pts.join(' ')}" fill="none" stroke="${s.c}" stroke-width="${s.w||2}" ${s.dash?'stroke-dasharray="5 4"':''}/>`;
  let y=+pts[pts.length-1].split(',')[1]+4;ly.forEach(o=>{if(Math.abs(o-y)<13)y=o+13});ly.push(y);h+=`<text x="${W-R+6}" y="${y}" font-size="11" fill="${s.tc||s.c}">${s.n}</text>`});
 svg.innerHTML=h}
function drawAll(){const AC='#e0337a',BL='#6f5bd8',SU='#f5b800',SX='#8f6a00';
 if(page==0)chart($('chP'),[{d:H.Pv,c:SU,tc:SX,n:'Tấm pin',fill:.25},{d:H.P,c:'#ff5a5f',tc:'#c93338',n:'Tải'}],600);
 if(page==2){chart($('chA0'),[{d:H.a0,c:AC,n:'Thực'},{d:H.t0,c:BL,n:'Đích',dash:1}]);chart($('chA1'),[{d:H.a1,c:AC,n:'Thực'},{d:H.t1,c:BL,n:'Đích',dash:1}]);
  chart($('chL'),[{d:H.l0,c:AC,n:'Trục 1'},{d:H.l1,c:BL,n:'Trục 2'}]);chart($('chS'),[{d:H.s,c:'#2f9bf0',tc:'#1b74bf',n:'Độ ẩm',fill:.15}]);chart($('chG'),[{d:H.G,c:SU,tc:SX,n:'Bức xạ',fill:.25}]);chart($('chR'),[{d:H.R,c:BL,n:'PR'}])}}
window.addEventListener('resize',drawAll);
window.csv=()=>{const rows=[['Thoi gian','Tai (V)','Tai (mA)','Tai (W)','Truc 1','Dich 1','Truc 2','Dich 2','Do am (%)','Bom','Pin (V)','Pin (mA)','Pin (W)','Nhiet do (C)','Do am KK (%)','Lux','Buc xa (W/m2)','PR (%)','Ac quy (V)','Ac quy (mA)','Ac quy (W)']].concat(REC);
 const b=new Blob(['﻿'+rows.map(r=>r.join(',')).join('\n')],{type:'text/csv'}),a=document.createElement('a');a.href=URL.createObjectURL(b);a.download='solargreen_'+Date.now()+'.csv';a.click()};
// ---------- nâng cao ----------
const PF=[['kp','Kp','PWM/°',6],['ki','Ki','PWM/(°·s)',6],['kd','Kd','PWM/(°/s)',7],['vmax','Vận tốc tối đa','°/s',1],['amax','Gia tốc tối đa','°/s²',1],['hold','Vùng giữ','°, 0 – 10',2],
 ['udead','Vùng chết PWM','0 – 0,8',3],['umax','PWM tối đa','0,05 – 1',3],['cpr','Xung / vòng trục ra','đếm x4',1]];
const LF=[['ths','Ngưỡng bắt đầu quay','|A − B|, thường 150 – 400',0],['thp','Ngưỡng dừng','nhỏ hơn ngưỡng quay',0],['spd','Tốc độ bám','°/s, thường 2 – 15',2],
 ['flt','Lọc nhiễu LDR','ms, thường 100 – 500',0],['min','Góc nhỏ nhất','°',1],['max','Góc lớn nhất','°',1]];
$('fPid').innerHTML=PF.map(f=>`<div><label>${f[1]}</label><input class="f" id="p_${f[0]}"><div class="h">${f[2]}</div></div>`).join('');
$('fLdr').innerHTML=`<div><label>Cặp LDR so sánh (A, B)</label><div class="axc"><select class="f" id="l_a"></select><select class="f" id="l_b"></select></div><div class="h">A sáng hơn B thì quay chiều +</div></div>`+
 LF.map(f=>`<div><label>${f[1]}</label><input class="f" id="l_${f[0]}"><div class="h">${f[2]}</div></div>`).join('');
['l_a','l_b'].forEach(id=>$(id).innerHTML=[0,1,2,3].map(i=>`<option value="${i}">LDR${i+1}</option>`).join(''));
$('limPin').innerHTML=LIMS.map(p=>`<option value="${p}">${p<0?'Không dùng':'GPIO'+p}</option>`).join('');
$('sAg').querySelectorAll('button').forEach(b=>b.onclick=()=>seg('sAg',b.dataset.v));
window.unlock=()=>{if($('pw').value===PW){$('lock').style.display='none';$('adv').style.display='';$('pwErr').textContent='';loadAdv()}else $('pwErr').textContent='Sai mật khẩu.';$('pw').value=''};
window.lockAdv=()=>{$('lock').style.display='';$('adv').style.display='none'};
window.setMot=m=>{AM=m;seg('sMot',m);loadAdv()};
const nf=(v,n)=>{let s=(+v).toFixed(n);if(s.includes('.'))s=s.replace(/0+$/,'').replace(/\.$/,'');return s=='-0'?'0':s};
function showPid(p){PF.forEach(f=>$('p_'+f[0]).value=nf(p[f[0]],f[3]));$('p_mode').checked=!!p.mode;$('p_inv').checked=!!p.inv;
 msg('pidInfo','Mô hình motor: K = '+fx(p.K,0)+' °/s ở 100% PWM, τ = '+fx(p.tau*1000,0)+' ms. '+(p.tuned?'Đã auto-tune.':'Chưa auto-tune.'))}
function showLdr(p){$('l_a').value=p.a;$('l_b').value=p.b;LF.forEach(f=>$('l_'+f[0]).value=nf(p[f[0]],f[3]));$('l_inv').checked=!!p.inv;$('l_lim').checked=!!p.lim;$('l_auto').checked=!!p.auto}
window.loadAdv=async()=>{try{const [p,l]=[await get('/params?m='+AM),await get('/ldrparams?m='+AM)];showPid(p);showLdr(l);
 const st=S.d[AM];if(st){$('limPin').value=st.lim.pin;$('limEn').checked=!!st.lim.en;$('limInv').checked=!!st.lim.inv;$('limAuto').checked=!!st.lim.auto}
 seg('sAg',p.ag);msg('advMsg','Đã đọc thông số trục '+(AM+1)+' lúc '+now(),'ok')}catch(e){msg('advMsg','Chưa đọc được từ ESP32, kiểm tra kết nối rồi bấm Đọc lại.','bad')}};
function num(id){const v=parseFloat($(id).value.replace(',','.'));return isNaN(v)?null:v}
window.pidSet=async save=>{let q=[];for(const f of PF){const v=num('p_'+f[0]);if(v==null){msg('pidInfo',f[1]+' chưa hợp lệ','bad');return}q.push(f[0]+'='+v)}
 q.push('inv='+($('p_inv').checked?1:0));try{let p=await get('/set?m='+AM+'&'+q.join('&')+(save?'&save=1':''));
 const mode=$('p_mode').checked?1:0;if(mode!=p.mode){await cmd(AM,'mode='+mode);p=await get('/params?m='+AM)}showPid(p);
 msg('pidInfo',(save?'Đã áp dụng và lưu lúc ':'Đã áp dụng (chưa lưu) lúc ')+now(),'ok');log('Thông tin','Đổi PID trục '+(AM+1)+(save?', đã lưu':''))}catch(e){msg('pidInfo','Không gửi được, chưa áp dụng.','bad')}};
window.pidDef=async()=>{if(!confirm('Đưa PID trục '+(AM+1)+' về mặc định? Số xung/vòng giữ nguyên.'))return;try{showPid(await get('/set?m='+AM+'&defaults=1'));msg('pidInfo','Đã về mặc định (chưa lưu)','ok')}catch(e){msg('pidInfo','Không gửi được.','bad')}};
window.ldrSet=async save=>{let q=['a='+$('l_a').value,'b='+$('l_b').value];for(const f of LF){const v=num('l_'+f[0]);if(v==null){msg('ldrInfo',f[1]+' chưa hợp lệ','bad');return}q.push(f[0]+'='+v)}
 if(num('l_thp')>num('l_ths')){msg('ldrInfo','Ngưỡng dừng phải nhỏ hơn ngưỡng bắt đầu quay','bad');return}
 ['inv','lim','auto'].forEach(k=>q.push(k+'='+($('l_'+k).checked?1:0)));
 try{const p=await get('/ldrset?m='+AM+'&'+q.join('&')+(save?'&save=1':''));showLdr(p);
 msg('ldrInfo',p.sv==1?'Đã áp dụng và lưu lúc '+now():p.sv==0?'Đã áp dụng nhưng lưu vào bộ nhớ lỗi':'Đã áp dụng (chưa lưu) lúc '+now(),p.sv==0?'bad':'ok')}catch(e){msg('ldrInfo','Không gửi được, chưa áp dụng.','bad')}};
window.ldrDef=async()=>{if(!confirm('Đưa bám sáng trục '+(AM+1)+' về mặc định?'))return;try{showLdr(await get('/ldrset?m='+AM+'&defaults=1'));msg('ldrInfo','Đã về mặc định (chưa lưu)','ok')}catch(e){msg('ldrInfo','Không gửi được.','bad')}};
window.limSave=async()=>{try{const r=await get('/limset?m='+AM+'&pin='+$('limPin').value+'&en='+($('limEn').checked?1:0)+'&inv='+($('limInv').checked?1:0)+'&auto='+($('limAuto').checked?1:0));
 msg('limMsg',r.ok?'Đã lưu lúc '+now():(r.err||'Không lưu được'),r.ok?'ok':'bad')}catch(e){msg('limMsg','Không gửi được.','bad')}};
window.home=async k=>{if(k==2&&!confirm('Trục '+(AM+1)+' sẽ chạy hết hành trình để dò 2 công tắc. Tiếp tục?'))return;await track(AM,0);await cmd(AM,'home='+k);msg('limMsg',k==2?'Đang dò 2 công tắc…':'Đang về gốc…','ok')};
window.abortTune=async()=>{const r=await cmd(AM,'abort=1');toast(r?'Đã huỷ auto-tune trục '+(AM+1):NOK,r?'ok':'bad')};
window.tune=async()=>{if(!confirm('Trục '+(AM+1)+' sẽ tự chạy qua lại để auto-tune. Tiếp tục?'))return;await track(AM,0);const ag=$('sAg').querySelector('.on').dataset.v;await cmd(AM,'tune='+ag);log('Thông tin','Bắt đầu auto-tune trục '+(AM+1))};
// Gán INA: mỗi hàng là 1 con INA (theo địa chỉ), S.i.ch xếp theo dòng đo nên phải sắp lại theo địa chỉ
const JP={64:'không hàn',65:'hàn A0',68:'hàn A1',69:'hàn A0 + A1'},hx=a=>'0x'+a.toString(16).toUpperCase();
let mapBusy=false,mapSig='';
function drawMap(){const i=S.i;if(!i||!i.ch||mapBusy)return;const c=i.ch.concat(i.sp||[]).sort((a,b)=>a.a-b.a),sig=c.map(x=>x.a+':'+x.t+(x.k||'-')).join();
 if(sig!=mapSig){mapSig=sig;$('mapT').innerHTML=c.map(x=>'<tr><td><b>'+hx(x.a)+'</b> <span style="color:var(--mut)">'+(JP[x.a]||'')+'</span></td><td><select class="f" style="min-width:105px" aria-label="Dòng đo của INA '+hx(x.a)+'" data-a="'+x.a+'">'+(x.k?'':'<option value="">Chưa dùng</option>')+i.ch.map(y=>'<option value="'+y.k+'">'+y.n+'</option>').join('')+'</select></td><td></td><td><select class="f" style="min-width:120px" aria-label="Chiều dòng INA '+hx(x.a)+'" data-i="'+x.a+'"><option value="auto">Tự động</option><option value="0">Thuận</option><option value="1">Đảo</option></select></td><td></td><td></td><td>'+(x.t?'INA'+x.t:'<span style="color:var(--mut)">không thấy</span>')+'</td></tr>').join('');
  const ca=$('calA'),cv=ca.value;ca.innerHTML=c.filter(x=>x.t).map(x=>'<option value="'+x.a+'">'+hx(x.a)+' '+(x.n||'chưa dùng')+'</option>').join('');if([...ca.options].some(o=>o.value==cv))ca.value=cv;
  $('mapT').querySelectorAll('select[data-i]').forEach(e=>e.onchange=()=>mapSet('a='+e.dataset.i+'&dir='+e.value));
  $('mapT').querySelectorAll('select[data-a]').forEach(e=>e.onchange=()=>e.value&&mapSet('a='+e.dataset.a+'&k='+e.value))}
 c.forEach((x,n)=>{const w=$('mapT').rows[n].cells,e=w[1].firstChild;w[2].textContent=x.ok?fx(x.mA,0):'–';const di=w[3].firstChild;di.options[0].textContent='Tự động ('+(x.inv?'đảo':'thuận')+')';if(document.activeElement!==di)di.value=x.dm?(x.inv?'1':'0'):'auto';w[4].textContent=x.ok?fx(x.V,2):'–';w[5].textContent=x.sh?fx(x.sh,4)+(Math.abs(x.sh-x.sd)>1e-5?' (đã chỉnh)':''):'–';if(document.activeElement!==e)e.value=x.k||''});
 const au=i.ch.filter(x=>x.au);$('mapAu').style.display=au.length?'':'none';if(au.length)$('mapAuT').textContent='Tự dò: không thấy con INA đã gán nên '+au.map(x=>x.n+' đang lấy con '+hx(x.a)).join(', ')+'. Xem số có đúng không rồi bấm giữ, sai thì chọn lại ở bảng trên.';
 $('mapPump').textContent=S.p?S.p.on?'đang chạy':'đang tắt':'–'}
async function mapSet(q){mapBusy=true;let t,c='bad';try{const r=await get('/inaset?'+q);
  if(!r.ok)t=r.err||'Không đổi được';else{S.i=await get('/ina');S.it=Date.now();c=r.sv?'ok':'bad';
   t='Hiện tại: '+S.i.ch.map(x=>x.n+' = '+hx(x.a)).join(', ')+(r.sv?'. Đã lưu lúc '+now():'. Lưu vào bộ nhớ lỗi, tắt nguồn sẽ mất');log('Thông tin','Gán lại INA: '+S.i.ch.map(x=>x.n+' = '+hx(x.a)).join(', '))}}
 catch(e){t='Không gửi được. Kiểm tra kết nối, và ESP32 đã nạp bản code mới chưa.'}
 mapBusy=false;if(document.activeElement)document.activeElement.blur();msg('mapMsg',t,c);render()}
async function calSend(q,t){const a=$('calA').value;if(!a){msg('calMsg','Chưa thấy con INA nào','bad');return}
 try{const r=await get('/inaset?a='+a+'&'+q);if(!r.ok){msg('calMsg',r.err||'Không chỉnh được','bad');return}if(!r.sh){msg('calMsg','ESP32 chưa nạp bản code mới','bad');return}
  msg('calMsg',t+' con '+hx(+a)+', điện trở đo '+fx(r.sh,5)+' Ω'+(r.sv?'. Đã lưu lúc '+now():'. Lưu vào bộ nhớ lỗi, tắt nguồn sẽ mất'),r.sv?'ok':'bad');S.it=0;log('Thông tin','Điện trở đo INA '+hx(+a)+' = '+fx(r.sh,5)+' Ω')}
 catch(e){msg('calMsg','Không gửi được. Kiểm tra kết nối.','bad')}}
window.calVom=()=>{const v=num('calV');if(!(v>0)){msg('calMsg','Gõ số ampe VOM đang chỉ','bad');return}calSend('vom='+v,'Đã chỉnh')};
window.calDef=()=>calSend('sh=0','Đã về mặc định');
window.mapKeep=()=>mapSet('keep=1');
window.mapDef=()=>{if(confirm('Đưa cách gán 3 con INA về mặc định trong config.h?'))mapSet('reset=1')};
function showLux(k,wp){$('x_k').value=nf(k,2);$('x_wp').value=nf(wp,1)}
async function luxSend(q,t){try{const r=await get('/luxset?'+q);if(!r.ok){msg('luxMsg',r.err||'Không đổi được','bad');return}
  showLux(r.k,r.wp);msg('luxMsg',r.sv?t+' lúc '+now():'Đã áp dụng nhưng lưu vào bộ nhớ lỗi',r.sv?'ok':'bad');S.it=0;log('Thông tin',t+' (bức xạ / PR)')}
 catch(e){msg('luxMsg','Không gửi được. Kiểm tra kết nối, và ESP32 đã nạp bản code mới chưa.','bad')}}
window.luxSave=()=>{const k=num('x_k'),w=num('x_wp');if(k==null||w==null){msg('luxMsg','Số nhập chưa hợp lệ','bad');return}luxSend('k='+k+'&wp='+w,'Đã lưu')};
window.luxCal=()=>{const g=num('x_ref');if(g==null){msg('luxMsg','Nhập số W/m² của máy đo','bad');return}luxSend('gref='+g,'Đã hiệu chuẩn và lưu hệ số mới')};
window.luxRst=()=>luxSend('reset=1','Đã tính PR lại từ 0');
// ---------- sơ đồ chân: số chân lấy từ /pins (config.h), không ghi cứng ở đây ----------
// thứ tự chân ESP32 DOIT DevKit V1 30 chân, nhìn mặt trên, USB ở dưới; số = GPIO
const BL=['EN',36,39,34,35,32,33,25,26,27,14,12,13,'GND','VIN'],BR=[23,22,1,3,21,19,18,5,17,16,4,2,15,'GND','3V3'];
const PC={m1:'#c2410c',m2:'#9a5b00',e1:'#1a66b8',e2:'#6a3fc4',ldr:'#8a6a00',i2c:'#0b7285',dht:'#b3215d',pump:'#237a3b',lim:'#c92a2a',pw:'#343a46'};
let PINS=null,pinSig='',pinAt=0;
async function loadPins(){if(PINS||Date.now()-pinAt<5000)return;pinAt=Date.now();try{PINS=await get('/pins');msg('pinMsg','')}catch(e){msg('pinMsg','Chưa đọc được số chân. ESP32 cần nạp bản code mới.','bad')}}
function pinUse(){const P=PINS,U={},i=S.i,b=i&&i.bus,add=(g,t,c)=>{if(g>=0)(U[g]=U[g]||[]).push([t,c])};
 [[P.m1,'m1',['ENA','IN1','IN2'],1],[P.m2,'m2',['ENB','IN3','IN4'],2]].forEach(([a,c,n,k])=>a.forEach((g,j)=>add(g,'L298N '+n[j]+' · motor '+k,c)));
 [P.e1,P.e2].forEach((a,k)=>a.forEach((g,j)=>add(g,'Encoder '+(k+1)+' · kênh '+'AB'[j],'e'+(k+1))));P.ldr.forEach((g,j)=>add(g,'LDR '+(j+1),'ldr'));
 add(b?b.sda:P.i2c[0],'SDA · INA, SEN0540','i2c');add(b?b.scl:P.i2c[1],'SCL · INA, SEN0540','i2c');add(P.dht,'DHT22 DATA','dht');add(P.relay,'Relay bơm IN','pump');add(P.soil[0],'Độ ẩm đất AO','pump');add(P.soil[1],'Độ ẩm đất DO','pump');
 S.d.forEach((d,m)=>{if(d&&d.lim.pin>=0)add(d.lim.pin,'Hành trình trục '+(m+1)+(d.lim.en?'':' (tắt)'),'lim')});
 U.GND=[['GND chung','pw']];U.VIN=[['5V từ giảm áp 1','pw']];return U}
function drawPins(){if(!PINS){loadPins();return}const U=pinUse(),sig=JSON.stringify(U),P=PINS,i=S.i,b=i&&i.bus,H=14*26+70;
 if(sig!=pinSig){pinSig=sig;let o=`<rect width="440" height="${H+18}" fill="#fff"/><rect x="156" y="6" width="128" height="${H}" rx="12" fill="#1b1340"/><rect x="186" y="12" width="68" height="14" rx="3" fill="#6f6a92"/><text x="220" y="23" text-anchor="middle" font-size="10" fill="#fff">ăng-ten</text><rect x="192" y="150" width="56" height="92" rx="5" fill="#cfd2e3"/><text x="220" y="194" text-anchor="middle" font-size="13" font-weight="600" fill="#1b1340">ESP32</text><text x="220" y="209" text-anchor="middle" font-size="9" fill="#4a4f63">DevKit V1</text><rect x="202" y="${H-6}" width="36" height="20" rx="3" fill="#cfd2e3"/><text x="220" y="${H+8}" text-anchor="middle" font-size="10" fill="#1b1340">USB</text>`;
  [BL,BR].forEach((L,r)=>L.forEach((g,n)=>{const y=42+n*26,u=U[g],x=r?276:164,t=u?u.map(a=>a[0]).join(' + '):g=='EN'?'Nút reset':g==1||g==3?'Cáp USB, để trống':g=='3V3'?'Không nối':'Trống',c=u?u.length>1?'#d92550':PC[u[0][1]]:'#fff',bx=r?296:2;
   o+=`<path d="M${r?284:156} ${y}H${r?296:144}" stroke="${u?c:'#c9cde0'}" stroke-width="2.500"/><circle cx="${x}" cy="${y}" r="4" fill="#f5b800"/><text x="${r?268:172}" y="${y+4}" text-anchor="${r?'end':'start'}" font-size="11" font-weight="600" fill="#fff">${g}</text><rect x="${bx}" y="${y-11}" width="142" height="22" rx="6" fill="${c}" stroke="${u?c:'#c9cde0'}"/><text x="${bx+8}" y="${y+4}" font-size="11" ${t.length>24?'textLength="126" lengthAdjust="spacingAndGlyphs"':''} fill="${u?'#fff':'#6b7086'}">${t}</text>`}));
  $('pinS').innerHTML=`<svg class="d" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 440 ${H+18}" style="max-width:520px" font-family="Outfit,system-ui,'Segoe UI',sans-serif" role="img" aria-label="Sơ đồ chân ESP32, nhìn mặt trên, USB ở dưới">${o}</svg>`;
  const dup=Object.keys(U).filter(g=>U[g].length>1&&g!='GND');msg('pinMsg',dup.map(g=>'GPIO'+g+' đang bị dùng trùng: '+U[g].map(a=>a[0]).join(' và ')+'.').join(' '),'bad')}
 const G=(n,g,c)=>g>=0?`<span class="gp" style="background:${PC[c]}">${n} → ${g}</span>`:`<span class="gp" style="background:#6b7086">${n}: không nối</span>`,d=S.d,l=S.l,p=S.p,sd=b?b.sda:P.i2c[0],sc=b?b.scl:P.i2c[1],I2=G('SDA',sd,'i2c')+G('SCL',sc,'i2c'),x=i&&i.lux,h=i&&i.dht,V3='Nguồn 3,3V, GND',lm=m=>{const L=d[m].lim;return[`Công tắc hành trình trục ${m+1}`,G('NC',L.pin,'lim')+'<small>GND → công tắc MIN → công tắc MAX → chân, nối tiếp qua tiếp điểm NC'+(L.pin==39?'. GPIO39 cần trở 10k kéo lên 3,3V':'')+'</small>',L.pin<0?'–':!L.en?'Đang tắt':L.hit?'Đang chạm':'Bình thường']};
 if(!d[0]||!d[1]||!l)return;
 const rows=[['Motor trục 1, kênh A của L298N',G('ENA',P.m1[0],'m1')+G('IN1',P.m1[1],'m1')+G('IN2',P.m1[2],'m1')+'<small>OUT1, OUT2 ra motor. Nguồn 12V. Rút jumper ENA</small>',stName(d[0],l.ax[0])],
  ['Motor trục 2, kênh B của L298N',G('ENB',P.m2[0],'m2')+G('IN3',P.m2[1],'m2')+G('IN4',P.m2[2],'m2')+'<small>OUT3, OUT4 ra motor. Nguồn 12V. Rút jumper ENB</small>',stName(d[1],l.ax[1])],
  ['Encoder motor 1',G('A',P.e1[0],'e1')+G('B',P.e1[1],'e1')+`<small>${V3}</small>`,fx(d[0].pos)+'°'],['Encoder motor 2',G('A',P.e2[0],'e2')+G('B',P.e2[1],'e2')+`<small>${V3}</small>`,fx(d[1].pos)+'°'],lm(0),lm(1),
  ['4 cảm biến sáng LDR',P.ldr.map((g,j)=>G('LDR'+(j+1),g,'ldr')).join('')+'<small>3,3V → LDR → chân → trở 10k → GND</small>',l.v.join(' / ')],
  ...(i&&i.ch?i.ch.map(c=>['INA '+c.n.toLowerCase()+' ('+hx(c.a)+')',I2+`<small>${V3}. IN+, IN− nối tiếp trên dây dương cần đo</small>`,c.ok?fx(c.V,1)+' V, '+fx(c.mA,0)+' mA':'Không thấy']):[['Cảm biến dòng INA',I2,'–']]),
  ['Cảm biến nắng SEN0540 ('+hx(P.light)+')',G('D/T',sd,'i2c')+G('C/R',sc,'i2c')+`<small>${V3}. Gạt công tắc sang I2C trước khi cắm</small>`,x&&x.ok?vn(x.lx)+' lux':'Không thấy'],
  ['DHT22 nhiệt độ, độ ẩm',G('DATA',P.dht,'dht')+`<small>${V3}, trở 10k từ DATA lên 3,3V</small>`,h&&h.ok?fx(h.t)+' °C':'Không đọc được'],
  ['Relay bơm',G('IN',P.relay,'pump')+`<small>Nguồn 5V, GND. Kích mức ${P.high?'cao, jumper ở H':'thấp, jumper ở L'}. 12V → COM, NO → bơm</small>`,p?p.on?'Đang bật':'Đang tắt':'–'],
  ['Cảm biến độ ẩm đất',G('AO',P.soil[0],'pump')+G('DO',P.soil[1],'pump')+`<small>${V3}</small>`,p?p.pct+' %':'–'],
  ['Nguồn','<small>Giảm áp 1: 12V → 5V cho VIN và relay. Giảm áp 2: 12V → 3,3V cho cảm biến. Chân 3V3 của ESP32 để trống. Mọi GND nối chung</small>','–']];
 const t=$('pinT');if(t.rows.length!=rows.length)t.innerHTML=rows.map(()=>'<tr><td></td><td></td><td></td></tr>').join('');
 rows.forEach((r,n)=>r.forEach((v,k)=>{const c=t.rows[n].cells[k];if(c.v!==v){c.v=v;k==1?c.innerHTML=v:c.textContent=v}}))}
window.pinPng=()=>{const e=$('pinS').firstChild;if(!e)return toast('Chưa có sơ đồ để tải','bad');const v=e.viewBox.baseVal,c=document.createElement('canvas'),k=3,im=new Image();c.width=v.width*k;c.height=v.height*k;const n=e.cloneNode(true);n.setAttribute('width',c.width);n.setAttribute('height',c.height);n.removeAttribute('style');
 im.onload=()=>{c.getContext('2d').drawImage(im,0,0,c.width,c.height);const a=document.createElement('a');a.href=c.toDataURL('image/png');a.download='so_do_chan_esp32.png';a.click()};im.src='data:image/svg+xml;charset=utf-8,'+encodeURIComponent(new XMLSerializer().serializeToString(n))};
function advLive(){drawMap();drawPins();const X=S.i&&S.i.lux;$('luxNow').textContent=X?X.ok?vn(X.lx)+' lux, '+vn(X.g)+' W/m²':'Không thấy cảm biến':'';
 if(X&&!$('x_k').value&&document.activeElement!==$('x_k')&&document.activeElement!==$('x_wp'))showLux(X.k,X.wp);const st=S.d[AM];if(!st)return;const L=st.lim;
 $('lLv').textContent=L.pin<0?'–':L.lv?'HIGH':'LOW';$('lHit').textContent=L.hit?'Đang chạm'+(L.dir?(L.dir>0?' (khoá chiều +)':' (khoá chiều −)'):''):'Không';$('lHit').className=L.hit?'wt':'';
 $('lHome').textContent=L.hs?'Đang chạy…':L.homed?'Rồi':'Chưa';$('lSpan').textContent=L.sv?fx(L.span)+'°':'Chưa đo';
 $('tuneBar').style.width=(st.state==2?st.prog:0)+'%';$('tunePct').textContent=(st.state==2?st.prog:0)+'%';
 $('tuneMsg').textContent=st.state==2?st.msg:st.tuned?'Đã auto-tune. '+st.msg:st.msg}
drawAlerts();log('Thông tin','Mở trang giám sát');{const n=+location.hash.slice(1);if(n>0&&n<5)go(n)}poll();
}
</script></body></html>
)rawliteral";
