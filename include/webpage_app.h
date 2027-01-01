#pragma once
#include <Arduino.h>
// Giao diện chính "/" (màu Solplanet, giống giaodien_moi.py): Tổng quan, Biểu đồ, Nhật ký, Nâng cao (mật khẩu 1111).
// Chỉ dùng API có sẵn: /data /ldrdata /pumpdata /pumpcmd /cmd /ldrcmd /params /set /ldrparams /ldrset /limset /ina /inaset /luxset.
// Sửa file nguồn trong Claude (app_tpl.html) rồi sinh lại file này; trang PID cũ chuyển sang /pid.
static const char APP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>UTE-SolarGreen</title>
<style>
:root{--top:#1D2357;--rail:#161B45;--rt:#A8AED4;--page:#EEF0F6;--rule:#E1E4EE;--ink:#1F2333;--ink2:#4D5370;--mut:#7B819A;
--ac:#E6335F;--acd:#C41F4C;--acs:#FDEDF1;--pu:#8A3DB3;--bl:#3F4CC4;--bld:#323EA6;--ok:#27A35A;--warn:#D98A00;--bad:#D93A2F}
*{box-sizing:border-box;min-width:0}html,body{margin:0;height:100%}
body{font:13px "Segoe UI",Arial,sans-serif;color:var(--ink);background:var(--page);display:flex;flex-direction:column}
svg.i{width:18px;height:18px;flex:none;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
.top{height:48px;background:var(--top);color:#E6E8F5;display:flex;align-items:center;gap:10px;padding:0 14px;flex:none}
.brand{font-size:16px;font-weight:600;color:#fff;white-space:nowrap}.crumb{color:var(--rt);margin-left:6px}.sp{flex:1}
.dot{width:8px;height:8px;border-radius:4px;display:inline-block;background:#8A909B;flex:none}
.bell{display:flex;align-items:center;gap:4px;color:var(--ac);font-weight:600;cursor:pointer}.bell svg{color:#E6E8F5}
.strip{height:3px;flex:none;background:linear-gradient(90deg,var(--ac),var(--pu) 50%,var(--bl))}
.main{flex:1;display:flex;min-height:0}
.rail{width:72px;background:var(--rail);flex:none;padding-top:8px;display:flex;flex-direction:column}
.nav{display:flex;flex-direction:column;align-items:center;gap:4px;padding:9px 0;color:var(--rt);font-size:11px;cursor:pointer;user-select:none;text-decoration:none}
.nav svg{width:20px;height:20px}.nav:hover{background:#242A63;color:#fff}.nav.on{background:linear-gradient(90deg,var(--ac),var(--bl));color:#fff}
.scroll{flex:1;overflow-y:auto;padding:12px}.page{display:none}.page.on{display:block}
.grid{display:grid;grid-template-columns:minmax(0,1fr) 300px;gap:12px}.col{display:flex;flex-direction:column;gap:12px}
.row{display:grid;gap:12px}.r4{grid-template-columns:repeat(4,minmax(0,1fr))}.r2{grid-template-columns:repeat(2,minmax(0,1fr))}
.card{background:#fff;border:1px solid var(--rule);border-radius:2px;padding:16px}
.card h3{margin:0 0 12px;font-size:13px;font-weight:600;display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.card h3 .r{margin-left:auto;font-weight:400;color:var(--mut);font-size:12px}
.kpi .t{color:var(--ink2);margin-bottom:14px}.kpi .v{display:flex;align-items:center}
.kpi .v svg{width:30px;height:30px;color:var(--ac)}.kpi.b .v svg{color:var(--bl)}
.kpi .v b{margin-left:auto;font-size:26px;font-weight:600}.kpi .v small{color:var(--mut);margin-left:6px}
.items{display:grid;grid-template-columns:1fr 1fr;gap:14px 20px}.it{display:flex;gap:12px;align-items:flex-start}
.it svg{width:22px;height:22px;color:var(--ac);margin-top:2px}.b .it svg{color:var(--bl)}
.it .c{color:var(--mut);font-size:12px}.it b{display:block;font-weight:600;margin-top:2px}
.okt{color:var(--ok)}.badt{color:var(--bad)}.wt{color:var(--warn)}
.seg{display:inline-flex;border:1px solid #CDD1D8;border-radius:2px;background:#fff}
.seg button{border:0;background:none;font:inherit;color:var(--ink);padding:6px 12px;cursor:pointer;min-width:64px}
.seg button:hover:not(.on){color:var(--bld)}.seg button.on{background:var(--bl);color:#fff}.seg.full{display:flex}.seg.full button{flex:1}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:6px;background:#fff;border:1px solid #CDD1D8;border-radius:2px;padding:6px 12px;cursor:pointer;font:inherit;color:var(--ink);min-height:32px;white-space:nowrap}
.btn svg{width:14px;height:14px}.btn:hover{border-color:var(--ac);color:var(--acd)}.btn:disabled{opacity:.45;cursor:default}
.btn.p{background:var(--ac);border-color:var(--ac);color:#fff;font-weight:600}.btn.p:hover{background:var(--acd)}
.btn.bl{background:var(--bl);border-color:var(--bl);color:#fff;font-weight:600}.btn.bl:hover{background:var(--bld)}
.btn.d{color:var(--bad)}.btn.em{background:var(--bad);border-color:var(--bad);color:#fff;font-weight:600;width:100%;padding:11px}
.bar{height:6px;background:#E8EAEE;border-radius:2px;flex:1}.bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--ac),var(--pu),var(--bl));border-radius:2px}
.lbl{color:var(--mut);font-size:12px;margin:12px 0 6px}
.kv{display:grid;grid-template-columns:84px 1fr;gap:6px 10px}.kv span:nth-child(odd){color:var(--mut)}
input.f,select.f{border:1px solid #CDD1D8;border-radius:2px;padding:6px 8px;font:inherit;width:100%;background:#fff;min-height:32px}
input.f:focus,select.f:focus{outline:none;border-color:var(--ac)}
.form{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px 16px}.form label{font-weight:600;display:block;margin-bottom:4px}
.form .h{color:var(--mut);font-size:12px;margin-top:3px}
.chk{display:flex;gap:16px;flex-wrap:wrap;margin-top:12px}.chk label{display:flex;gap:6px;align-items:center}
.acts{display:flex;gap:8px;margin-top:14px;flex-wrap:wrap}.acts .sp{flex:1}
.chart{width:100%;height:230px;display:block}.chart.s{height:180px}
.msg{min-height:18px;margin-top:8px;color:var(--mut)}.msg.ok{color:var(--ok)}.msg.bad{color:var(--bad)}
.lock{max-width:340px;margin:70px auto;text-align:center}.lock>svg{width:36px;height:36px;color:var(--ac)}
table{width:100%;border-collapse:collapse}th{background:#F5F6F8;color:var(--ink2);font-size:12px;text-align:left;padding:7px 10px}
td{padding:7px 10px;border-bottom:1px solid #F0F1F3}
.jog{display:grid;grid-template-columns:repeat(3,40px);gap:6px;justify-content:center}.jog .btn{padding:0;width:40px;height:36px}
.pre{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px;margin-top:8px}.pre .btn{padding:5px 0}
.axc{display:flex;gap:8px}
.empty{text-align:center;color:var(--mut);padding:10px 0}.empty svg{width:36px;height:36px;color:#C3C8CF}
.links a{display:flex;align-items:center;gap:8px;padding:7px 0;color:var(--ink);text-decoration:none;border-bottom:1px solid #F0F1F3}
.links a:hover{color:var(--acd)}.links a svg{color:var(--bl)}
@media(max-width:1100px){.grid{grid-template-columns:1fr}.r4{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:700px){.r2,.form{grid-template-columns:1fr}.rail{width:58px}.nav{font-size:10px}.crumb,#ipT{display:none}}
</style></head><body>
<svg style="display:none"><symbol id="i-activity" viewBox="0 0 24 24"><path d="M22 12h-2.48a2 2 0 0 0-1.93 1.46l-2.35 8.36a.25.25 0 0 1-.48 0L9.24 2.18a.25.25 0 0 0-.48 0l-2.35 8.36A2 2 0 0 1 4.49 12H2" /></symbol><symbol id="i-battery-charging" viewBox="0 0 24 24"><path d="m11 7-3 5h4l-3 5" /> <path d="M14.856 6H16a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2h-2.935" /> <path d="M22 14v-4" /> <path d="M5.14 18H4a2 2 0 0 1-2-2V8a2 2 0 0 1 2-2h2.936" /></symbol><symbol id="i-bell" viewBox="0 0 24 24"><path d="M10.268 21a2 2 0 0 0 3.464 0" /> <path d="M3.262 15.326A1 1 0 0 0 4 17h16a1 1 0 0 0 .74-1.673C19.41 13.956 18 12.499 18 8A6 6 0 0 0 6 8c0 4.499-1.411 5.956-2.738 7.326" /></symbol><symbol id="i-bell-off" viewBox="0 0 24 24"><path d="M10.268 21a2 2 0 0 0 3.464 0" /> <path d="M17 17H4a1 1 0 0 1-.74-1.673C4.59 13.956 6 12.499 6 8a6 6 0 0 1 .258-1.742" /> <path d="m2 2 20 20" /> <path d="M8.668 3.01A6 6 0 0 1 18 8c0 2.687.77 4.653 1.707 6.05" /></symbol><symbol id="i-chart-spline" viewBox="0 0 24 24"><path d="M3 3v16a2 2 0 0 0 2 2h16" /> <path d="M7 16c.5-2 1.5-7 4-7 2 0 2 3 4 3 2.5 0 4.5-5 5-7" /></symbol><symbol id="i-chevron-down" viewBox="0 0 24 24"><path d="m6 9 6 6 6-6" /></symbol><symbol id="i-chevron-left" viewBox="0 0 24 24"><path d="m15 18-6-6 6-6" /></symbol><symbol id="i-chevron-right" viewBox="0 0 24 24"><path d="m9 18 6-6-6-6" /></symbol><symbol id="i-chevron-up" viewBox="0 0 24 24"><path d="m18 15-6-6-6 6" /></symbol><symbol id="i-cpu" viewBox="0 0 24 24"><path d="M12 20v2" /> <path d="M12 2v2" /> <path d="M17 20v2" /> <path d="M17 2v2" /> <path d="M2 12h2" /> <path d="M2 17h2" /> <path d="M2 7h2" /> <path d="M20 12h2" /> <path d="M20 17h2" /> <path d="M20 7h2" /> <path d="M7 20v2" /> <path d="M7 2v2" /> <rect x="4" y="4" width="16" height="16" rx="2" /> <rect x="8" y="8" width="8" height="8" rx="1" /></symbol><symbol id="i-crosshair" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10" /> <line x1="22" x2="18" y1="12" y2="12" /> <line x1="6" x2="2" y1="12" y2="12" /> <line x1="12" x2="12" y1="6" y2="2" /> <line x1="12" x2="12" y1="22" y2="18" /></symbol><symbol id="i-download" viewBox="0 0 24 24"><path d="M12 15V3" /> <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4" /> <path d="m7 10 5 5 5-5" /></symbol><symbol id="i-droplets" viewBox="0 0 24 24"><path d="M7 16.3c2.2 0 4-1.83 4-4.05 0-1.16-.57-2.26-1.71-3.19S7.29 6.75 7 5.3c-.29 1.45-1.14 2.84-2.29 3.76S3 11.1 3 12.25c0 2.22 1.8 4.05 4 4.05" /> <path d="M12.56 6.6A11 11 0 0 0 14 3.02c.5 2.5 2 4.9 4 6.5s3 3.5 3 5.5a6.98 6.98 0 0 1-11.91 4.97" /></symbol><symbol id="i-gauge" viewBox="0 0 24 24"><path d="m12 14 4-4" /> <path d="M3.34 19a10 10 0 1 1 17.32 0" /></symbol><symbol id="i-house" viewBox="0 0 24 24"><path d="M15 21v-8a1 1 0 0 0-1-1h-4a1 1 0 0 0-1 1v8" /> <path d="M3 10a2 2 0 0 1 .709-1.528l7-6a2 2 0 0 1 2.582 0l7 6A2 2 0 0 1 21 10v9a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z" /></symbol><symbol id="i-layout-dashboard" viewBox="0 0 24 24"><rect width="7" height="9" x="3" y="3" rx="1" /> <rect width="7" height="5" x="14" y="3" rx="1" /> <rect width="7" height="9" x="14" y="12" rx="1" /> <rect width="7" height="5" x="3" y="16" rx="1" /></symbol><symbol id="i-lock" viewBox="0 0 24 24"><rect width="18" height="11" x="3" y="11" rx="2" ry="2" /> <path d="M7 11V7a5 5 0 0 1 10 0v4" /></symbol><symbol id="i-lock-open" viewBox="0 0 24 24"><rect width="18" height="11" x="3" y="11" rx="2" ry="2" /> <path d="M7 11V7a5 5 0 0 1 9.9-1" /></symbol><symbol id="i-move-horizontal" viewBox="0 0 24 24"><path d="m18 8 4 4-4 4" /> <path d="M2 12h20" /> <path d="m6 8-4 4 4 4" /></symbol><symbol id="i-move-vertical" viewBox="0 0 24 24"><path d="M12 2v20" /> <path d="m8 18 4 4 4-4" /> <path d="m8 6 4-4 4 4" /></symbol><symbol id="i-octagon-x" viewBox="0 0 24 24"><path d="m15 9-6 6" /> <path d="M2.586 16.726A2 2 0 0 1 2 15.312V8.688a2 2 0 0 1 .586-1.414l4.688-4.688A2 2 0 0 1 8.688 2h6.624a2 2 0 0 1 1.414.586l4.688 4.688A2 2 0 0 1 22 8.688v6.624a2 2 0 0 1-.586 1.414l-4.688 4.688a2 2 0 0 1-1.414.586H8.688a2 2 0 0 1-1.414-.586z" /> <path d="m9 9 6 6" /></symbol><symbol id="i-play" viewBox="0 0 24 24"><path d="M5 5a2 2 0 0 1 3.008-1.728l11.997 6.998a2 2 0 0 1 .003 3.458l-12 7A2 2 0 0 1 5 19z" /></symbol><symbol id="i-power" viewBox="0 0 24 24"><path d="M12 2v10" /> <path d="M18.4 6.6a9 9 0 1 1-12.77.04" /></symbol><symbol id="i-refresh-cw" viewBox="0 0 24 24"><path d="M3 12a9 9 0 0 1 9-9 9.75 9.75 0 0 1 6.74 2.74L21 8" /> <path d="M21 3v5h-5" /> <path d="M21 12a9 9 0 0 1-9 9 9.75 9.75 0 0 1-6.74-2.74L3 16" /> <path d="M8 16H3v5" /></symbol><symbol id="i-rotate-ccw" viewBox="0 0 24 24"><path d="M3 12a9 9 0 1 0 9-9 9.75 9.75 0 0 0-6.74 2.74L3 8" /> <path d="M3 3v5h5" /></symbol><symbol id="i-save" viewBox="0 0 24 24"><path d="M15.2 3a2 2 0 0 1 1.4.6l3.8 3.8a2 2 0 0 1 .6 1.4V19a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2z" /> <path d="M17 21v-7a1 1 0 0 0-1-1H8a1 1 0 0 0-1 1v7" /> <path d="M7 3v4a1 1 0 0 0 1 1h7" /></symbol><symbol id="i-sliders-horizontal" viewBox="0 0 24 24"><path d="M10 5H3" /> <path d="M12 19H3" /> <path d="M14 3v4" /> <path d="M16 17v4" /> <path d="M21 12h-9" /> <path d="M21 19h-5" /> <path d="M21 5h-7" /> <path d="M8 10v4" /> <path d="M8 12H3" /></symbol><symbol id="i-sprout" viewBox="0 0 24 24"><path d="M14 9.536V7a4 4 0 0 1 4-4h1.5a.5.5 0 0 1 .5.5V5a4 4 0 0 1-4 4 4 4 0 0 0-4 4c0 2 1 3 1 5a5 5 0 0 1-1 3" /> <path d="M4 9a5 5 0 0 1 8 4 5 5 0 0 1-8-4" /> <path d="M5 21h14" /></symbol><symbol id="i-square" viewBox="0 0 24 24"><rect width="18" height="18" x="3" y="3" rx="2" /></symbol><symbol id="i-sun" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4" /> <path d="M12 2v2" /> <path d="M12 20v2" /> <path d="m4.93 4.93 1.41 1.41" /> <path d="m17.66 17.66 1.41 1.41" /> <path d="M2 12h2" /> <path d="M20 12h2" /> <path d="m6.34 17.66-1.41 1.41" /> <path d="m19.07 4.93-1.41 1.41" /></symbol><symbol id="i-toggle-right" viewBox="0 0 24 24"><circle cx="15" cy="12" r="3" /> <rect width="20" height="14" x="2" y="5" rx="7" /></symbol><symbol id="i-trash-2" viewBox="0 0 24 24"><path d="M10 11v6" /> <path d="M14 11v6" /> <path d="M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6" /> <path d="M3 6h18" /> <path d="M8 6V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2" /></symbol><symbol id="i-triangle-alert" viewBox="0 0 24 24"><path d="m21.73 18-8-14a2 2 0 0 0-3.48 0l-8 14A2 2 0 0 0 4 21h16a2 2 0 0 0 1.73-3" /> <path d="M12 9v4" /> <path d="M12 17h.01" /></symbol><symbol id="i-wand-sparkles" viewBox="0 0 24 24"><path d="m21.64 3.64-1.28-1.28a1.21 1.21 0 0 0-1.72 0L2.36 18.64a1.21 1.21 0 0 0 0 1.72l1.28 1.28a1.2 1.2 0 0 0 1.72 0L21.64 5.36a1.2 1.2 0 0 0 0-1.72" /> <path d="m14 7 3 3" /> <path d="M5 6v4" /> <path d="M19 14v4" /> <path d="M10 2v2" /> <path d="M7 8H3" /> <path d="M21 16h-4" /> <path d="M11 3H9" /></symbol><symbol id="i-waves" viewBox="0 0 24 24"><path d="M2 12q2.5 2 5 0t5 0 5 0 5 0" /> <path d="M2 19q2.5 2 5 0t5 0 5 0 5 0" /> <path d="M2 5q2.5 2 5 0t5 0 5 0 5 0" /></symbol><symbol id="i-wifi" viewBox="0 0 24 24"><path d="M12 20h.01" /> <path d="M2 8.82a15 15 0 0 1 20 0" /> <path d="M5 12.859a10 10 0 0 1 14 0" /> <path d="M8.5 16.429a5 5 0 0 1 7 0" /></symbol><symbol id="i-zap" viewBox="0 0 24 24"><path d="M15.914 4a1.5 1.5 0 0 0-2.474-1.561l-9 9A1.5 1.5 0 0 0 5.5 14h4.002a.5.5 0 0 1 .471.666L8.086 20a1.5 1.5 0 0 0 2.475 1.56l9-9A1.5 1.5 0 0 0 18.5 10h-3.997a.5.5 0 0 1-.472-.667z" /></symbol></svg>
<div class="top">
 <svg class="i" style="color:var(--ac);width:22px;height:22px"><use href="#i-sun"/></svg>
 <span class="brand">UTE-SolarGreen</span><span class="crumb" id="crumb">Tổng quan</span><span class="sp"></span>
 <span class="dot" id="cDot"></span><span id="cT">Đang kết nối</span>
 <span id="ipT" style="color:var(--rt)"></span>
 <span class="bell" onclick="go(2)"><svg class="i"><use href="#i-bell"/></svg><span id="bellN"></span></span>
</div>
<div class="strip"></div>
<div class="main">
 <div class="rail">
  <a class="nav on" onclick="go(0)"><svg class="i"><use href="#i-layout-dashboard"/></svg>Tổng quan</a>
  <a class="nav" onclick="go(1)"><svg class="i"><use href="#i-chart-spline"/></svg>Biểu đồ</a>
  <a class="nav" onclick="go(2)"><svg class="i"><use href="#i-bell"/></svg>Nhật ký</a>
  <a class="nav" onclick="go(3)"><svg class="i"><use href="#i-sliders-horizontal"/></svg>Nâng cao</a>
 </div>
 <div class="scroll">
 <!-- ======== TỔNG QUAN ======== -->
 <div class="page on">
  <div class="grid"><div class="col">
   <div class="row r4">
    <div class="card kpi"><div class="t">Công suất tấm pin</div><div class="v"><svg class="i"><use href="#i-sun"/></svg><b id="kPv">–</b><small>W</small></div></div>
    <div class="card kpi b"><div class="t">Điện áp ắc quy</div><div class="v"><svg class="i"><use href="#i-battery-charging"/></svg><b id="kV">–</b><small>V</small></div></div>
    <div class="card kpi"><div class="t">Công suất tải</div><div class="v"><svg class="i"><use href="#i-zap"/></svg><b id="kP">–</b><small>W</small></div></div>
    <div class="card kpi b"><div class="t">Nhiệt độ không khí</div><div class="v"><svg class="i" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M14 4v10.54a4 4 0 1 1-4 0V4a2 2 0 0 1 4 0Z"/></svg><b id="kT">–</b><small id="kH">°C</small></div></div>
   </div>
   <div class="card"><h3>Công suất theo thời gian<span class="r" id="pInfo">Tấm pin và tải, 10 phút gần nhất</span></h3><svg class="chart" id="chP"></svg></div>
   <div class="card"><h3><svg class="i"><use href="#i-gauge"/></svg>Đo điện và môi trường<span class="r" id="inaInfo">Cảm biến INA chung bus I²C (SDA 26, SCL 25)</span></h3>
    <table><thead><tr><th>Nhánh đo</th><th>Địa chỉ</th><th>Chip</th><th>Điện áp (V)</th><th>Dòng (mA)</th><th>Công suất (W)</th></tr></thead><tbody id="inaT"><tr><td colspan="6">Đang đọc…</td></tr></tbody></table>
    <div class="msg bad" id="inaMsg"></div>
    <div class="kv" style="margin-top:10px;grid-template-columns:160px 1fr"><span>DHT22 (GPIO2)</span><span id="dhtT">–</span></div></div>
   <div class="card"><h3><svg class="i"><use href="#i-sun"/></svg>Bức xạ và hiệu suất (PR)<span class="r" id="luxInfo">Cảm biến SEN0540, số ước tính</span></h3>
    <div class="items" style="grid-template-columns:repeat(auto-fit,minmax(170px,1fr))">
      <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">Độ rọi</span><b id="xLx">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">Bức xạ ước tính</span><b id="xG">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-gauge"/></svg><div><span class="c">PR tức thời</span><b id="xPr">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-gauge"/></svg><div><span class="c">PR tích luỹ</span><b id="xPra">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-zap"/></svg><div><span class="c">Điện năng tấm pin</span><b id="xE">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-chart-spline"/></svg><div><span class="c">Bức xạ cộng dồn</span><b id="xH">–</b></div></div>
    </div><div class="msg" id="xMsg"></div></div>
   <div class="row r2">
    <div class="card"><h3>Vị trí tấm pin<span class="r" id="trkInfo"></span></h3>
     <div class="items">
      <div class="it"><svg class="i"><use href="#i-move-horizontal"/></svg><div><span class="c">Trục 1 (hiện tại → đích)</span><b id="a0">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-move-vertical"/></svg><div><span class="c">Trục 2 (hiện tại → đích)</span><b id="a1">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">LDR1 / LDR2</span><b id="l01">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-sun"/></svg><div><span class="c">LDR3 / LDR4</span><b id="l23">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-crosshair"/></svg><div><span class="c">Bám sáng trục 1</span><b id="t0">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-crosshair"/></svg><div><span class="c">Bám sáng trục 2</span><b id="t1">–</b></div></div>
     </div></div>
    <div class="card b"><h3>Tưới cây<span class="r">Bật / tắt bằng tay</span></h3>
     <div class="items">
      <div class="it"><svg class="i"><use href="#i-droplets"/></svg><div><span class="c">Độ ẩm đất</span><b id="pS">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-power"/></svg><div><span class="c">Máy bơm</span><b id="pOn">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-waves"/></svg><div><span class="c">ADC cảm biến</span><b id="pRaw">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-sprout"/></svg><div><span class="c">Ngõ DO (LM393)</span><b id="pDo">–</b></div></div>
     </div>
     <div style="display:flex;align-items:center;gap:10px;margin-top:16px">
      <span style="color:var(--mut)">Độ ẩm</span><div class="bar"><i id="pBar"></i></div>
      <button class="btn bl" onclick="pump(1)"><svg class="i"><use href="#i-power"/></svg>Bật bơm</button><button class="btn" onclick="pump(0)">Tắt bơm</button></div>
    </div>
   </div>
   <div class="card"><h3>Chỉnh tay tấm pin<span class="r">Gửi lệnh tay sẽ tắt bám sáng của trục đó</span></h3>
    <div class="row" style="grid-template-columns:minmax(0,1fr) 140px minmax(0,1fr);align-items:start">
     <div><b>Trục 1</b><div class="axc" style="margin-top:8px"><input class="f" id="g0" placeholder="Góc, ví dụ -45" onkeydown="if(event.key==='Enter')setAng(0)"><button class="btn" onclick="setAng(0)">Đặt góc</button></div>
      <div class="pre" id="pre0"></div></div>
     <div style="text-align:center"><div style="color:var(--mut);margin-bottom:6px">Nhích 5°</div>
      <div class="jog"><span></span><button class="btn" onclick="jog(1,5)"><svg class="i"><use href="#i-chevron-up"/></svg></button><span></span>
       <button class="btn" onclick="jog(0,-5)"><svg class="i"><use href="#i-chevron-left"/></svg></button><span></span><button class="btn" onclick="jog(0,5)"><svg class="i"><use href="#i-chevron-right"/></svg></button>
       <span></span><button class="btn" onclick="jog(1,-5)"><svg class="i"><use href="#i-chevron-down"/></svg></button><span></span></div></div>
     <div><b>Trục 2</b><div class="axc" style="margin-top:8px"><input class="f" id="g1" placeholder="Góc, ví dụ 30" onkeydown="if(event.key==='Enter')setAng(1)"><button class="btn" onclick="setAng(1)">Đặt góc</button></div>
      <div class="pre" id="pre1"></div></div>
    </div>
   </div>
  </div>
  <div class="col">
   <div class="card"><h3>Vận hành<span class="r" id="opSt"></span></h3>
    <div class="lbl" style="margin-top:0">Chế độ bám sáng</div>
    <div class="seg full" id="sMode"><button data-v="1" onclick="setMode(1)">Tự động</button><button data-v="0" onclick="setMode(0)">Bằng tay</button></div>
    <div class="lbl">Trục</div>
    <div class="seg full" id="sAx"><button data-v="0">Trục 1</button><button data-v="1">Trục 2</button><button data-v="2" class="on">Cả hai</button></div>
    <div class="acts"><button class="btn d" style="flex:1" onclick="stopAx()"><svg class="i"><use href="#i-square"/></svg>Dừng</button><button class="btn" style="flex:1" onclick="homeAx()"><svg class="i"><use href="#i-rotate-ccw"/></svg>Về 0°</button></div>
    <div class="msg" id="opMsg"></div>
   </div>
   <div class="card"><h3>Cảnh báo<span class="r" style="cursor:pointer" onclick="go(2)">Xem tất cả</span></h3><div id="alBox"></div></div>
   <div class="card"><h3><span class="dot" id="sDot"></span>Hệ thống</h3>
    <div class="kv"><span>Kết nối</span><span id="sConn">–</span><span>Địa chỉ</span><span id="sIp">–</span><span>Đã chạy</span><span id="sUp">–</span>
     <span>Motor 1</span><span id="sM0">–</span><span>Motor 2</span><span id="sM1">–</span><span>Cảm biến INA</span><span id="sIna">–</span><span>Cập nhật</span><span id="sUpd">–</span></div></div>
   <div class="card"><h3><svg class="i"><use href="#i-cpu"/></svg>Trang kỹ thuật</h3><div class="links">
    <a href="/pid"><svg class="i"><use href="#i-activity"/></svg>PID, dò xung, chạy tay</a><a href="/ldr"><svg class="i"><use href="#i-sun"/></svg>Bám sáng chi tiết</a>
    <a href="/enc"><svg class="i"><use href="#i-waves"/></svg>Tín hiệu encoder</a><a href="/wifi"><svg class="i"><use href="#i-wifi"/></svg>Kết nối WiFi</a></div></div>
  </div></div>
 </div>
 <!-- ======== BIỂU ĐỒ ======== -->
 <div class="page"><div class="row r2">
  <div class="card"><h3>Góc trục 1<span class="r">thực và đích, độ</span></h3><svg class="chart s" id="chA0"></svg></div>
  <div class="card"><h3>Góc trục 2<span class="r">thực và đích, độ</span></h3><svg class="chart s" id="chA1"></svg></div>
  <div class="card"><h3>Chênh lệch LDR<span class="r">giá trị lệch A − B mỗi trục</span></h3><svg class="chart s" id="chL"></svg></div>
  <div class="card"><h3>Độ ẩm đất<span class="r">%</span></h3><svg class="chart s" id="chS"></svg></div>
  <div class="card"><h3>Bức xạ ước tính<span class="r">W/m²</span></h3><svg class="chart s" id="chG"></svg></div>
  <div class="card"><h3>PR tức thời<span class="r">%, ước tính</span></h3><svg class="chart s" id="chR"></svg></div>
 </div></div>
 <!-- ======== NHẬT KÝ ======== -->
 <div class="page"><div class="grid">
  <div class="card"><h3>Nhật ký sự kiện<span class="r">Ghi từ lúc mở trang này</span></h3>
   <table><thead><tr><th style="width:90px">Thời gian</th><th style="width:110px">Mức</th><th>Nội dung</th></tr></thead><tbody id="logT"></tbody></table></div>
  <div class="col">
   <div class="card"><h3>Dừng khẩn cấp</h3><p style="color:var(--mut);margin-top:0">Tắt bám sáng, ngắt cả hai motor và tắt bơm.</p><button class="btn em" onclick="emer()"><svg class="i"><use href="#i-octagon-x"/></svg>DỪNG KHẨN CẤP</button></div>
   <div class="card"><h3>Dữ liệu ghi</h3><p style="color:var(--mut);margin-top:0">Mỗi giây 1 dòng: áp, dòng, công suất, góc 2 trục, độ ẩm, bơm. Đang có <b id="nRec">0</b> dòng.</p>
    <div class="acts" style="margin-top:0"><button class="btn p" onclick="csv()"><svg class="i"><use href="#i-download"/></svg>Tải CSV</button><button class="btn" onclick="REC.length=0;nRec.textContent=0"><svg class="i"><use href="#i-trash-2"/></svg>Xoá</button></div></div>
  </div></div></div>
 <!-- ======== NÂNG CAO ======== -->
 <div class="page">
  <div class="card lock" id="lock"><svg class="i"><use href="#i-lock"/></svg><h3 style="justify-content:center;margin-top:10px">Mục nâng cao cần mật khẩu</h3>
   <input class="f" id="pw" type="password" placeholder="Mật khẩu" onkeydown="if(event.key==='Enter')unlock()">
   <button class="btn p" style="width:100%;margin-top:10px" onclick="unlock()"><svg class="i"><use href="#i-lock-open"/></svg>Mở khoá</button><div class="msg bad" id="pwErr"></div></div>
  <div id="adv" style="display:none">
   <div class="card" style="display:flex;align-items:center;gap:12px;margin-bottom:12px;flex-wrap:wrap">
    <span style="color:var(--mut)">Đang chỉnh</span><span class="seg" id="sMot"><button data-v="0" class="on" onclick="setMot(0)">Trục 1 (motor 1)</button><button data-v="1" onclick="setMot(1)">Trục 2 (motor 2)</button></span>
    <span class="msg" id="advMsg" style="margin:0"></span><span class="sp"></span>
    <button class="btn" onclick="loadAdv()"><svg class="i"><use href="#i-refresh-cw"/></svg>Đọc lại từ ESP32</button><button class="btn" onclick="lockAdv()"><svg class="i"><use href="#i-lock"/></svg>Khoá</button></div>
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
     <div class="items" style="grid-template-columns:repeat(4,minmax(0,1fr));margin-top:14px">
      <div class="it"><svg class="i"><use href="#i-toggle-right"/></svg><div><span class="c">Mức chân</span><b id="lLv">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-triangle-alert"/></svg><div><span class="c">Đang chạm</span><b id="lHit">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-house"/></svg><div><span class="c">Về gốc</span><b id="lHome">–</b></div></div>
      <div class="it"><svg class="i"><use href="#i-move-horizontal"/></svg><div><span class="c">Hành trình</span><b id="lSpan">–</b></div></div></div>
     <div class="msg" id="limMsg"></div>
     <div class="acts"><button class="btn" onclick="home(2)"><svg class="i"><use href="#i-move-horizontal"/></svg>Dò 2 công tắc</button><button class="btn" onclick="home(1)"><svg class="i"><use href="#i-house"/></svg>Về gốc</button><span class="sp"></span><button class="btn p" onclick="limSave()"><svg class="i"><use href="#i-save"/></svg>Lưu</button></div></div>
    <div class="card"><h3>Auto-tune PID</h3><p style="color:var(--mut);margin-top:0">Motor tự chạy qua lại để đo mô hình rồi tính Kp, Ki, Kd. Tháo vật vướng và để trục quay tự do trước khi bắt đầu.</p>
     <span style="color:var(--mut)">Mức</span> <span class="seg" id="sAg"><button data-v="0">Mềm</button><button data-v="1" class="on">Vừa</button><button data-v="2">Nhanh</button></span>
     <div style="display:flex;align-items:center;gap:10px;margin:14px 0"><div class="bar"><i id="tuneBar"></i></div><span id="tunePct" style="width:40px;text-align:right">0%</span></div>
     <div class="msg" id="tuneMsg"></div>
     <div class="acts"><span class="sp"></span><button class="btn d" onclick="cmd(AM,'abort=1')">Huỷ</button><button class="btn p" onclick="tune()"><svg class="i"><use href="#i-wand-sparkles"/></svg>Bắt đầu Auto-tune</button></div></div>
   </div>
   <div class="card" style="margin-top:12px"><h3><svg class="i"><use href="#i-gauge"/></svg>Gán cảm biến INA<span class="r">Con INA nào đo dòng nào</span></h3>
    <p style="color:var(--mut);margin-top:0">Bật bơm hoặc cho động cơ chạy rồi xem con INA nào nhảy số, sau đó chọn đúng dòng cho con đó ở cột "Đang đo dòng". Ví dụ bật bơm mà con 0x41 nhảy thì chọn "Tải" cho 0x41. Chọn trùng dòng thì hai con tự đổi chỗ cho nhau. Dấu của dòng: tấm pin và tải phải dương; ắc quy dương là đang sạc, âm là đang xả. Ngược thì chọn Đảo dấu. Đổi xong là lưu ngay, tắt nguồn không mất.</p>
    <div style="overflow-x:auto"><table><thead><tr><th>Con INA</th><th>Đang đo dòng</th><th>Dòng (mA)</th><th>Đảo dấu</th><th>Điện áp (V)</th><th>Chip</th></tr></thead><tbody id="mapT"><tr><td colspan="6">Đang đọc…</td></tr></tbody></table></div>
    <div class="msg" id="mapMsg"></div>
    <div class="acts" style="align-items:center;flex-wrap:wrap"><span style="color:var(--mut)">Thử bơm: <b id="mapPump">–</b></span><button class="btn bl" onclick="pump(1)"><svg class="i"><use href="#i-power"/></svg>Bật bơm</button><button class="btn" onclick="pump(0)">Tắt bơm</button><span class="sp"></span><button class="btn" onclick="mapDef()">Về mặc định</button></div></div>
   <div class="card" style="margin-top:12px"><h3><svg class="i"><use href="#i-sun"/></svg>Cảm biến bức xạ và PR<span class="r" id="luxNow"></span></h3>
    <p style="color:var(--mut);margin-top:0">Cảm biến SEN0540 đo lux, ESP32 chia cho hệ số để ra W/m². Hệ số 120 chỉ gần đúng. Nếu mượn được máy đo bức xạ, đặt máy cạnh cảm biến, cùng hướng với tấm pin, lúc trời nắng ổn định rồi nhập số của máy vào ô hiệu chuẩn.</p>
    <div class="form"><div><label for="x_k">Hệ số lux / (W/m²)</label><input class="f" id="x_k"><div class="h">20 – 500, mặc định 120</div></div>
     <div><label for="x_wp">Công suất tấm pin</label><input class="f" id="x_wp"><div class="h">Wp, ghi trên tem sau tấm pin</div></div>
     <div><label for="x_ref">Hiệu chuẩn: máy đo đang chỉ</label><div class="axc"><input class="f" id="x_ref" placeholder="W/m², ví dụ 850"><button class="btn" onclick="luxCal()">Hiệu chuẩn</button></div><div class="h">Tự tính lại hệ số và lưu</div></div></div>
    <div class="msg" id="luxMsg"></div>
    <div class="acts"><button class="btn" onclick="luxRst()"><svg class="i"><use href="#i-rotate-ccw"/></svg>Tính PR lại từ 0</button><span class="sp"></span><button class="btn p" onclick="luxSave()"><svg class="i"><use href="#i-save"/></svg>Lưu</button></div></div>
  </div>
 </div>
 </div>
</div>
<script>
{
const $=id=>document.getElementById(id);
const PW='1111';
const NAMES=['Tổng quan','Biểu đồ','Nhật ký','Nâng cao'];
const SN=['Ngắt motor','Đang chạy','Auto-tune','LỖI','Dò xung/vòng'];
const RST={4:'phần mềm bị treo (panic)',5:'watchdog',6:'watchdog',7:'watchdog',9:'sụt áp nguồn (brownout)'};
const LIMS=[-1,5,15,12,2,0,39];
let page=0,AM=0,AX=2,ok=false,fails=0,lastUp=-1;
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
 $('alBox').innerHTML=`<div style="margin-bottom:8px"><span class="badt">Nghiêm trọng ${nCrit}</span> &nbsp; <span class="wt">Cảnh báo ${nWarn}</span></div>`+alerts.map(()=>'<div style="padding:6px 0;border-top:1px solid #F0F1F3"><span style="color:var(--mut)"></span> <span></span></div>').join('');
 const rows=$('alBox').querySelectorAll('div+div');alerts.forEach((a,i)=>{rows[i].children[0].textContent=a[0];rows[i].children[1].textContent=a[2];rows[i].children[1].className=a[1]=='Nghiêm trọng'?'badt':'wt'})}
window.go=n=>{page=n;document.querySelectorAll('.nav').forEach((e,i)=>e.classList.toggle('on',i===n));document.querySelectorAll('.page').forEach((e,i)=>e.classList.toggle('on',i===n));$('crumb').textContent=NAMES[n];if(n!==3)lockAdv();drawAll()};
async function cmd(m,q){try{const r=await get('/cmd?m='+m+'&'+q);return r&&r.ok}catch(e){log('Cảnh báo','Không gửi được lệnh: '+q);return false}}
async function track(m,on){try{const r=await get('/ldrcmd?track='+(on?1:0)+(m==2?'&all=1':'&m='+m));return r&&r.ok}catch(e){return false}}
const axes=()=>AX==2?[0,1]:[AX];
// ---------- vận hành ----------
$('sAx').querySelectorAll('button').forEach(b=>b.onclick=()=>{AX=+b.dataset.v;seg('sAx',AX);render()});
window.setMode=async on=>{const r=await track(AX,on);seg('sMode',on);
 msg('opMsg',r?(on?'Đã bật bám sáng ':'Đã tắt bám sáng ')+(AX==2?'cả hai trục':'trục '+(AX+1)):'ESP32 không bật được bám sáng, xem thông báo của trục.',r?'ok':'bad');log('Thông tin',(on?'Bật':'Tắt')+' bám sáng '+(AX==2?'cả hai trục':'trục '+(AX+1)))};
window.stopAx=async()=>{await track(AX,0);for(const m of axes())await cmd(m,'stop=1');msg('opMsg','Đã dừng '+(AX==2?'cả hai trục':'trục '+(AX+1)),'ok');log('Thông tin','Dừng motor')};
window.homeAx=async()=>{await track(AX,0);for(const m of axes())await cmd(m,'target=0');msg('opMsg','Đang về 0°','ok')};
window.setAng=async m=>{const v=parseFloat($('g'+m).value.replace(',','.'));if(isNaN(v)){msg('opMsg','Góc trục '+(m+1)+' chưa hợp lệ','bad');return}
 await track(m,0);await cmd(m,'target='+v);msg('opMsg','Trục '+(m+1)+' đến '+v+'°','ok')};
window.jog=async(m,d)=>{await track(m,0);await cmd(m,'jog='+d)};
[0,1].forEach(m=>{$('pre'+m).innerHTML=[-90,-60,-30,0,30,60,90].map(a=>`<button class="btn" onclick="g${m}.value=${a};setAng(${m})">${a}°</button>`).join('')});
window.pump=async on=>{try{S.p=await get('/pumpcmd?on='+on);log('Thông tin',on?'Bật bơm':'Tắt bơm');render()}catch(e){log('Cảnh báo','Không gửi được lệnh bơm')}};
window.emer=async()=>{await track(2,0);await cmd(0,'stop=1');await cmd(1,'stop=1');try{await get('/pumpcmd?on=0')}catch(e){}log('Nghiêm trọng','Đã bấm DỪNG KHẨN CẤP')};
// ---------- đọc dữ liệu ----------
async function readData(m){const d=await get('/data?m='+m+'&ns=1');const prev=S.d[m];S.d[m]=d.st;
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
function push(a,v,n=600){a.push(v);if(a.length>n)a.shift()}
function sample(){const t=Date.now();if(t-lastRec<1000)return;lastRec=t;const d0=S.d[0],d1=S.d[1],l=S.l,p=S.p;
 const P=d0.ina?d0.V*d0.mA/1000:null;push(H.P,[t,P]);const ac=inaCh('acquy'),pv=inaCh('pin'),Pv=pv?pv.V*pv.mA/1000:null;push(H.Pv,[t,Pv]);
 const dh=S.i&&S.i.dht&&S.i.dht.ok?S.i.dht:null;push(H.a0,[t,d0.pos]);push(H.t0,[t,d0.tgt]);push(H.a1,[t,d1.pos]);push(H.t1,[t,d1.tgt]);
 push(H.l0,[t,l.ax[0].d]);push(H.l1,[t,l.ax[1].d]);push(H.s,[t,p.pct]);
 const x=S.i&&S.i.lux&&S.i.lux.ok?S.i.lux:null;push(H.G,[t,x?x.g:null]);push(H.R,[t,x&&x.pr>=0?x.pr*100:null]);
 REC.push([new Date(t).toLocaleString('vi-VN'),fx(d0.V,2),fx(d0.mA,0),fx(P,2),fx(d0.pos,2),fx(d0.tgt,2),fx(d1.pos,2),fx(d1.tgt,2),p.pct,p.on,pv?fx(pv.V,2):'',pv?fx(pv.mA,0):'',fx(Pv,2),dh?dh.t:'',dh?dh.h:'',x?x.lx:'',x?x.g:'',x&&x.pr>=0?fx(x.pr*100,1):'',ac?fx(ac.V,2):'',ac?fx(ac.mA,0):'',ac?fx(ac.V*ac.mA/1000,2):'']);if(REC.length>36000)REC.shift();
 if(page<2)drawAll()}
// ---------- hiển thị ----------
function stName(st,trk){if(!st)return'–';if(st.man)return'Chạy tay';if(trk&&trk.on)return'Bám sáng';return st.state==1&&st.hold?'Đã tới đích, giữ':SN[st.state]}
function render(){$('cDot').style.background=ok?'var(--ok)':fails?'var(--bad)':'#8A909B';$('cT').textContent=ok?'Đã kết nối':fails>1?'Mất kết nối':fails?'Chậm…':'Đang kết nối';
 $('ipT').textContent=location.host;$('sIp').textContent=location.host||'–';$('sConn').textContent=$('cT').textContent;$('sDot').style.background=$('cDot').style.background;
 const d0=S.d[0],d1=S.d[1],l=S.l,p=S.p;if(!d0||!d1||!l)return;
 renderLux();
 if(d0.ina){$('kP').textContent=fx(d0.V*d0.mA/1000,2)}
 renderIna(d0);
 $('a0').textContent=fx(d0.pos)+'° → '+fx(d0.tgt)+'°';$('a1').textContent=fx(d1.pos)+'° → '+fx(d1.tgt)+'°';
 $('l01').textContent=l.v[0]+' / '+l.v[1];$('l23').textContent=l.v[2]+' / '+l.v[3];
 [0,1].forEach(m=>{const a=l.ax[m];$('t'+m).textContent=a.on?a.tsn+', lệch '+a.d:'Tắt';$('t'+m).className=a.on?'okt':'';$('sM'+m).textContent=stName(S.d[m],a)});
 const on0=l.ax[0].on,on1=l.ax[1].on,on=AX==2?(on0&&on1?1:!on0&&!on1?0:-1):l.ax[AX].on;seg('sMode',on);
 $('trkInfo').textContent=(on0&&on1?'Tự động':!on0&&!on1?'Bằng tay':'Trục '+(on0?1:2)+' tự động')+', cả hai trục';
 const run=on0||on1||d0.state==1&&!d0.hold||d1.state==1&&!d1.hold;$('opSt').innerHTML=run?'<span class="okt">● Đang chạy</span>':'<span>● Đứng yên</span>';
 const u=d0.up;$('sUp').textContent=Math.floor(u/3600)+' giờ '+Math.floor(u%3600/60)+' phút';$('sUpd').textContent=now();
 if(p){$('pS').textContent=p.pct+' %'+(p.pct<35?', đất khô':p.pct>=65?', đủ ẩm':'');$('pBar').style.width=p.pct+'%';
  $('pOn').textContent=p.on?'Đang chạy':'Đang tắt';$('pOn').className=p.on?'okt':'';$('pRaw').textContent=p.raw;$('pDo').textContent=p.do<0?'Không nối':p.do?'Khô (1)':'Ướt (0)'}
 if(page==3&&$('adv').style.display!='none')advLive();$('nRec').textContent=REC.length}
// Ghi nhật ký lúc từng con INA mất / có lại, và gợi ý chỗ kiểm tra
let inaSt={};
function inaWatch(i){i.ch.forEach(c=>{const o=inaSt[c.k],v=c.ok?1:0;if(o&&o.a==c.a&&o.v!=v)log(v?'Thông tin':'Cảnh báo',(v?'Có lại INA ':'Mất tín hiệu INA ')+c.n+' (0x'+c.a.toString(16)+')');inaSt[c.k]={a:c.a,v}});
 const no=i.ch.filter(c=>!c.ok),x=i.lux,b=i.bus,ng=i.ch.find(c=>c.ok&&c.k!='acquy'&&c.mA<-20);
 if(b){const sw=b.sda==b.c0&&b.scl==b.s0;$('inaInfo').textContent='I²C: SDA GPIO'+b.sda+', SCL GPIO'+b.scl+(sw?' (2 dây đang cắm ngược, ESP32 đã tự nhận)':b.sda!=b.s0||b.scl!=b.c0?' (tự dò)':'')}
 msg('inaMsg',!no.length?ng?'Dòng '+ng.n.toLowerCase()+' đang âm: INA đấu ngược IN+ / IN−, hoặc gán nhầm con. Nếu gán đúng rồi thì vào Nâng cao, Gán cảm biến INA, chọn Đảo dấu cho con 0x'+ng.a.toString(16)+'.':'':no.length<i.ch.length?'Không đọc được INA: '+no.map(c=>c.n+' (0x'+c.a.toString(16)+')').join(', ')+'. ESP32 đang tự dò lại, kiểm tra dây và địa chỉ của con này.':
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
function renderLux(){const x=S.i&&S.i.lux,T=(id,t)=>$(id).textContent=t;if(!x){T('luxInfo','ESP32 chưa nạp bản code mới');return}
 const pv=inaCh('pin');T('luxInfo',x.ok?'Cảm biến SEN0540, số ước tính':'Không thấy cảm biến SEN0540');
 T('xLx',x.ok?vn(x.lx)+' lux':'–');T('xG',x.ok?vn(x.g)+' W/m²':'–');T('xPr',x.ok&&x.pr>=0?vn(x.pr*100,1)+' %':'–');T('xPra',x.pra>=0?vn(x.pra*100,1)+' %':'–');
 T('xE',x.s?vn(x.e,2)+' Wh':'–');T('xH',x.s?vn(x.h,1)+' Wh/m²':'–');
 const w=!x.ok?'Kiểm tra: công tắc trên module ở vị trí I2C, D/T vào GPIO26, C/R vào GPIO25, nguồn 3,3V.':x.sat?'Cảm biến ánh sáng chạm trần đo, bức xạ thật cao hơn số đang hiện.':x.is?'INA tấm pin đã chạm trần đo dòng nên PR bị tính thiếu. Cần INA có shunt nhỏ hơn (R010).':!pv?'Chưa đọc được INA tấm pin nên chưa tính được PR.':'';
 msg('xMsg',w||(x.pr<0?'Bức xạ dưới 50 W/m² thì không tính PR.':'Đã tính '+Math.floor(x.s/3600)+' giờ '+Math.floor(x.s%3600/60)+' phút. Ắc quy gần đầy thì bộ sạc giảm công suất, PR tụt dù hệ thống không lỗi.'),w?'bad':'')}
// ---------- biểu đồ SVG ----------
function chart(svg,series,unit){const W=svg.clientWidth||600,Hh=svg.clientHeight||200,L=40,R=64,T=10,B=22;let lo=Infinity,hi=-Infinity,t0=Infinity,t1=-Infinity;
 series.forEach(s=>s.d.forEach(([t,v])=>{if(v==null)return;lo=Math.min(lo,v);hi=Math.max(hi,v);t0=Math.min(t0,t);t1=Math.max(t1,t)}));
 if(lo==Infinity){svg.innerHTML=`<text x="${W/2}" y="${Hh/2}" text-anchor="middle" fill="#7B819A" font-size="12">Chưa có dữ liệu</text>`;return}
 if(hi-lo<1e-6){hi+=1;lo-=1}const pad=(hi-lo)*.1;hi+=pad;lo-=pad;if(t1==t0)t1=t0+1;
 const X=t=>L+(W-L-R)*(t-t0)/(t1-t0),Y=v=>T+(Hh-T-B)*(1-(v-lo)/(hi-lo));let h='';
 for(let k=0;k<=4;k++){const v=lo+(hi-lo)*k/4,y=Y(v);h+=`<line x1="${L}" x2="${W-R}" y1="${y}" y2="${y}" stroke="#ECEEF1"/><text x="${L-6}" y="${y+4}" font-size="11" fill="#7B819A" text-anchor="end">${Math.abs(hi-lo)<10?v.toFixed(1):v.toFixed(0)}</text>`}
 for(let k=0;k<=3;k++){const t=t0+(t1-t0)*k/3;h+=`<text x="${X(t)}" y="${Hh-6}" font-size="11" fill="#7B819A" text-anchor="${k==0?'start':k==3?'end':'middle'}">${new Date(t).toLocaleTimeString('vi-VN')}</text>`}
 let ly=[];series.forEach(s=>{const pts=s.d.filter(p=>p[1]!=null).map(([t,v])=>X(t).toFixed(1)+','+Y(v).toFixed(1));if(pts.length<2)return;
  if(s.fill)h+=`<polygon points="${X(s.d[0][0])},${Hh-B} ${pts.join(' ')} ${X(s.d[s.d.length-1][0])},${Hh-B}" fill="${s.c}" opacity="0.10"/>`;
  h+=`<polyline points="${pts.join(' ')}" fill="none" stroke="${s.c}" stroke-width="${s.w||2}" ${s.dash?'stroke-dasharray="5 4"':''}/>`;
  let y=+pts[pts.length-1].split(',')[1]+4;ly.forEach(o=>{if(Math.abs(o-y)<13)y=o+13});ly.push(y);h+=`<text x="${W-R+6}" y="${y}" font-size="11" fill="${s.c}">${s.n}</text>`});
 svg.innerHTML=h}
function drawAll(){const AC='#E6335F',BL='#3F4CC4';
 if(page==0)chart($('chP'),[{d:H.Pv,c:BL,n:'Tấm pin',fill:1},{d:H.P,c:AC,n:'Tải'}]);
 if(page==1){chart($('chA0'),[{d:H.a0,c:AC,n:'Thực'},{d:H.t0,c:BL,n:'Đích',dash:1}]);chart($('chA1'),[{d:H.a1,c:AC,n:'Thực'},{d:H.t1,c:BL,n:'Đích',dash:1}]);
  chart($('chL'),[{d:H.l0,c:AC,n:'Trục 1'},{d:H.l1,c:BL,n:'Trục 2'}]);chart($('chS'),[{d:H.s,c:BL,n:'Độ ẩm',fill:1}]);chart($('chG'),[{d:H.G,c:AC,n:'Bức xạ',fill:1}]);chart($('chR'),[{d:H.R,c:BL,n:'PR'}])}}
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
window.tune=async()=>{if(!confirm('Trục '+(AM+1)+' sẽ tự chạy qua lại để auto-tune. Tiếp tục?'))return;await track(AM,0);const ag=$('sAg').querySelector('.on').dataset.v;await cmd(AM,'tune='+ag);log('Thông tin','Bắt đầu auto-tune trục '+(AM+1))};
// Gán INA: mỗi hàng là 1 con INA (theo địa chỉ), S.i.ch xếp theo dòng đo nên phải sắp lại theo địa chỉ
const JP={64:'không hàn',65:'hàn A0',68:'hàn A1',69:'hàn A0 + A1'},hx=a=>'0x'+a.toString(16).toUpperCase();
let mapBusy=false,mapSig='';
function drawMap(){const i=S.i;if(!i||!i.ch||mapBusy)return;const c=i.ch.concat(i.sp||[]).sort((a,b)=>a.a-b.a),sig=c.map(x=>x.a+':'+x.t+(x.k?'':'-')).join();
 if(sig!=mapSig){mapSig=sig;$('mapT').innerHTML=c.map(x=>'<tr><td><b>'+hx(x.a)+'</b> <span style="color:var(--mut)">'+(JP[x.a]||'')+'</span></td><td><select class="f" style="min-width:105px" aria-label="Dòng đo của INA '+hx(x.a)+'" data-a="'+x.a+'">'+(x.k?'':'<option value="">Chưa dùng</option>')+i.ch.map(y=>'<option value="'+y.k+'">'+y.n+'</option>').join('')+'</select></td><td></td><td><input type="checkbox" aria-label="Đảo dấu dòng INA '+hx(x.a)+'" data-i="'+x.a+'"></td><td></td><td>'+(x.t?'INA'+x.t:'<span style="color:var(--mut)">không thấy</span>')+'</td></tr>').join('');
  $('mapT').querySelectorAll('input').forEach(e=>e.onchange=()=>mapSet('a='+e.dataset.i+'&inv='+(e.checked?1:0)));
  $('mapT').querySelectorAll('select').forEach(e=>e.onchange=()=>e.value&&mapSet('a='+e.dataset.a+'&k='+e.value))}
 c.forEach((x,n)=>{const w=$('mapT').rows[n].cells,e=w[1].firstChild;w[2].textContent=x.ok?fx(x.mA,0):'–';w[3].firstChild.checked=!!x.inv;w[4].textContent=x.ok?fx(x.V,2):'–';if(document.activeElement!==e)e.value=x.k||''});
 $('mapPump').textContent=S.p?S.p.on?'đang chạy':'đang tắt':'–'}
async function mapSet(q){mapBusy=true;let t,c='bad';try{const r=await get('/inaset?'+q);
  if(!r.ok)t=r.err||'Không đổi được';else{S.i=await get('/ina');S.it=Date.now();c=r.sv?'ok':'bad';
   t='Hiện tại: '+S.i.ch.map(x=>x.n+' = '+hx(x.a)).join(', ')+(r.sv?'. Đã lưu lúc '+now():'. Lưu vào bộ nhớ lỗi, tắt nguồn sẽ mất');log('Thông tin','Gán lại INA: '+S.i.ch.map(x=>x.n+' = '+hx(x.a)).join(', '))}}
 catch(e){t='Không gửi được. Kiểm tra kết nối, và ESP32 đã nạp bản code mới chưa.'}
 mapBusy=false;if(document.activeElement)document.activeElement.blur();msg('mapMsg',t,c);render()}
window.mapDef=()=>{if(confirm('Đưa cách gán 3 con INA về mặc định trong config.h?'))mapSet('reset=1')};
function showLux(k,wp){$('x_k').value=nf(k,2);$('x_wp').value=nf(wp,1)}
async function luxSend(q,t){try{const r=await get('/luxset?'+q);if(!r.ok){msg('luxMsg',r.err||'Không đổi được','bad');return}
  showLux(r.k,r.wp);msg('luxMsg',r.sv?t+' lúc '+now():'Đã áp dụng nhưng lưu vào bộ nhớ lỗi',r.sv?'ok':'bad');S.it=0;log('Thông tin',t+' (bức xạ / PR)')}
 catch(e){msg('luxMsg','Không gửi được. Kiểm tra kết nối, và ESP32 đã nạp bản code mới chưa.','bad')}}
window.luxSave=()=>{const k=num('x_k'),w=num('x_wp');if(k==null||w==null){msg('luxMsg','Số nhập chưa hợp lệ','bad');return}luxSend('k='+k+'&wp='+w,'Đã lưu')};
window.luxCal=()=>{const g=num('x_ref');if(g==null){msg('luxMsg','Nhập số W/m² của máy đo','bad');return}luxSend('gref='+g,'Đã hiệu chuẩn và lưu hệ số mới')};
window.luxRst=()=>luxSend('reset=1','Đã tính PR lại từ 0');
function advLive(){drawMap();const X=S.i&&S.i.lux;$('luxNow').textContent=X?X.ok?vn(X.lx)+' lux, '+vn(X.g)+' W/m²':'Không thấy cảm biến':'';
 if(X&&!$('x_k').value&&document.activeElement!==$('x_k')&&document.activeElement!==$('x_wp'))showLux(X.k,X.wp);const st=S.d[AM];if(!st)return;const L=st.lim;
 $('lLv').textContent=L.pin<0?'–':L.lv?'HIGH':'LOW';$('lHit').textContent=L.hit?'Đang chạm'+(L.dir?(L.dir>0?' (khoá chiều +)':' (khoá chiều −)'):''):'Không';$('lHit').className=L.hit?'wt':'';
 $('lHome').textContent=L.hs?'Đang chạy…':L.homed?'Rồi':'Chưa';$('lSpan').textContent=L.sv?fx(L.span)+'°':'Chưa đo';
 $('tuneBar').style.width=(st.state==2?st.prog:0)+'%';$('tunePct').textContent=(st.state==2?st.prog:0)+'%';
 $('tuneMsg').textContent=st.state==2?st.msg:st.tuned?'Đã auto-tune. '+st.msg:st.msg}
drawAlerts();log('Thông tin','Mở trang giám sát');poll();
}
</script></body></html>
)rawliteral";
