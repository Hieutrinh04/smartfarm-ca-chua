#pragma once
#include <Arduino.h>

const char WEB_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SmartFarm Ca Chua</title>
<style>
body{font-family:sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:16px}
.wrap{max-width:560px;margin:auto}
h1{font-size:20px;margin:0 0 12px;color:#4ade80}
.card{background:#1e293b;border-radius:12px;padding:14px;margin-bottom:12px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
.stat{background:#0f172a;border-radius:8px;padding:10px;text-align:center}
.stat b{display:block;font-size:22px;margin-top:4px;color:#38bdf8}
.row{display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap}
.btns{display:grid;grid-template-columns:1fr 1fr;gap:10px}
button{border:0;border-radius:8px;padding:12px;font-size:15px;font-weight:600;cursor:pointer;color:#fff;background:#334155}
button.on{background:#16a34a}
button.mode-auto{background:#16a34a}
button.mode-man{background:#dc2626}
button.offall{grid-column:1/-1;background:#475569}
#msg{background:#1e293b;border-left:4px solid #f59e0b;padding:10px 12px;border-radius:6px;margin-bottom:12px;font-size:14px}
.modal{display:none;position:fixed;inset:0;background:rgba(0,0,0,.65);align-items:center;justify-content:center;padding:16px}
.modal.show{display:flex}
.box{background:#1e293b;border:1px solid #ef4444;border-radius:12px;max-width:400px;width:100%;padding:18px}
.box h3{margin:0 0 8px;color:#f87171}
.box p{margin:0 0 16px;line-height:1.45}
.box .act{display:flex;justify-content:flex-end;gap:10px}
.btn-cancel{background:#475569}.btn-ok{background:#dc2626}
</style></head><body><div class="wrap">
<h1>SmartFarm Cà Chua</h1>
<div id="msg">Đang tải dữ liệu...</div>
<div class="card"><div class="grid">
  <div class="stat">Nhiệt độ<b id="t">--</b></div>
  <div class="stat">Độ ẩm KK<b id="h">--</b></div>
  <div class="stat">Độ ẩm đất<b id="s">--</b></div>
</div></div>
<div class="card row">
  <div>Chế độ: <b id="modeTxt">--</b></div>
  <button id="modeBtn" onclick="toggleMode()">Đổi chế độ</button>
</div>
<div class="card"><div class="btns">
  <button id="b0" onclick="cmd(0)">Hệ thống sưởi</button>
  <button id="b1" onclick="cmd(1)">Hệ thống làm mát</button>
  <button id="b2" onclick="cmd(2)">Hệ thống tưới</button>
  <button id="b3" onclick="cmd(3)">Hệ thống làm khô</button>
  <button id="b4" onclick="cmd(4)">Phun sương (tạo ẩm)</button>
  <button id="b5" onclick="cmd(5)">Thông gió (giảm ẩm)</button>
  <button class="offall" onclick="allOff()">Tắt tất cả hệ thống</button>
</div></div></div>
<div class="modal" id="dlg"><div class="box">
  <h3>Cảnh báo thao tác</h3><p id="dlgTxt"></p>
  <div class="act"><button class="btn-cancel" onclick="closeDlg()">Hủy</button>
  <button class="btn-ok" id="dlgOk" onclick="confirmDlg()">Xác nhận</button></div>
</div></div>
<script>
let st={}, pend=null;
function showDlg(txt, p){ pend=p; document.getElementById('dlgTxt').textContent=txt;
  document.getElementById('dlgOk').style.display=p?'inline-block':'none';
  document.getElementById('dlg').classList.add('show'); }
function closeDlg(){ pend=null; document.getElementById('dlg').classList.remove('show'); }
async function confirmDlg(){ if(!pend) return; const p=pend; closeDlg();
  await fetch(`/cmd?sys=${p.sys}&on=${p.on}&confirm=1`); load(); }
async function cmd(i){ const cur=st[['sys_heat','sys_cool','sys_water','sys_dry','sys_mist','sys_vent'][i]]?1:0;
  const on=cur?0:1; const r=await fetch(`/cmd?sys=${i}&on=${on}`); const j=await r.json();
  if(!j.ok && j.msg) showDlg(j.msg, j.confirm?{sys:i,on}:null); else load(); }
async function allOff(){ const r=await fetch('/cmd?alloff=1'); const j=await r.json();
  if(!j.ok && j.msg) showDlg(j.msg, null); else load(); }
async function toggleMode(){ const toAuto=(st.mode===1)?0:1; await fetch(`/mode?auto=${toAuto}`); load(); }
async function load(){ try{ const r=await fetch('/status'); st=await r.json();
  document.getElementById('t').textContent=(st.temp>=0?st.temp+'°C':'--');
  document.getElementById('h').textContent=(st.hum>=0?st.hum+'%':'--');
  document.getElementById('s').textContent=(st.soil>=0?st.soil+'%':'--');
  document.getElementById('msg').textContent=st.msg||'';
  const isAuto=st.mode===1;
  document.getElementById('modeTxt').textContent=isAuto?'TỰ ĐỘNG (Auto)':'THỦ CÔNG (Manual)';
  const mb=document.getElementById('modeBtn');
  mb.textContent=isAuto?'Chuyển sang Thủ công':'Chuyển sang Tự động';
  mb.className=isAuto?'mode-auto':'mode-man';
  ['sys_heat','sys_cool','sys_water','sys_dry','sys_mist','sys_vent'].forEach((k,i)=>{
    document.getElementById('b'+i).className=st[k]?'on':'';
  });
}catch(e){} }
load(); setInterval(load, 2000);
</script></body></html>)rawliteral";
