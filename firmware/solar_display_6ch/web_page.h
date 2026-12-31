#pragma once
// 网页与中文界面文字 (UTF-8), 由 solar_display_6ch.ino 包含


// 中文界面文字单独放头文件: 避免 .ino 在 Windows 上被预处理器重编码
static const char TXT_SETUP_TITLE[] = "配网模式";
static const char TXT_STEP1[]       = "1. 手机连接热点 Wi-Fi";
static const char TXT_STEP2[]       = "2. 浏览器打开 http://192.168.4.1";
static const char TXT_STEP3[]       = "3. 填写 Wi-Fi、API Key 与设备 ID 并保存";
static const char TXT_NOTE1[]       = "保存后自动重启，连上路由器后轮播显示各设备数据";
static const char TXT_NOTE2[]       = "连上路由器后访问设备 IP 可再次修改或重新配网";
static const char TXT_CONNECTING[]  = "正在连接 Wi-Fi...";

// ============================ 网页 (内嵌, 不依赖外网) ============================
// 单页应用, 顶部 4 个标签页: 实时数据 / Wi-Fi 配置 / API 配置 / 设备管理 (hash 路由 #data #wifi #api #devices)
static const char PAGE_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>光伏智控 · 多设备看板</title>
<style>
:root{--bg:#0b1020;--card:#141a2e;--in:#0e1426;--line:#25304d;--text:#e8edf7;--mut:#8b96ad;--acc:#22d3ee;--ok:#34d399;--warn:#fbbf24;--err:#f87171}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.55 -apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;padding:16px}
.wrap{max-width:1080px;margin:0 auto}
h1{font-size:19px;margin:0}
.top{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:12px}
.pill{font-size:12px;padding:3px 10px;border-radius:99px;border:1px solid var(--line);color:var(--mut);white-space:nowrap}
.pill.ok{color:var(--ok);border-color:#14532d}
.pill.warn{color:var(--warn);border-color:#78350f}
.pill.err{color:var(--err);border-color:#7f1d1d}
.tabs{display:flex;gap:6px;background:var(--card);border:1px solid var(--line);border-radius:12px;padding:5px;margin-bottom:14px;position:sticky;top:8px;z-index:20}
.tab{flex:1;background:none;border:0;color:var(--mut);font-size:14px;padding:9px 4px;border-radius:8px;cursor:pointer;font-weight:600;white-space:nowrap}
.tab.active{background:rgba(34,211,238,.14);color:var(--acc)}
.page{display:none}
.page.show{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px 16px;margin-bottom:14px}
.card h2{font-size:14px;margin:0 0 10px;color:var(--mut);font-weight:600;letter-spacing:.3px;display:flex;justify-content:space-between;gap:10px}
.card h2 span{font-weight:400}
.tiles{display:grid;grid-template-columns:repeat(2,1fr);gap:10px}
.tile{background:var(--in);border:1px solid var(--line);border-radius:10px;padding:10px 12px;min-height:64px}
.tile .k{font-size:12px;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tile .v{font-size:24px;font-weight:600;margin-top:2px;font-variant-numeric:tabular-nums;word-break:break-all}
.dev{background:var(--in);border:1px solid var(--line);border-radius:11px;padding:10px 12px;margin-top:10px}
.dev:first-child{margin-top:0}
.devhead{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-bottom:8px}
.devhead .nm{font-weight:600;font-size:15px}
.devhead .id{color:var(--mut);font-size:12px;font-family:ui-monospace,Consolas,monospace;word-break:break-all}
.devhead .pill{margin-left:auto}
.dev .tiles{grid-template-columns:repeat(auto-fill,minmax(128px,1fr));gap:8px}
.dev .tile{background:var(--card);min-height:52px;padding:8px 10px}
.dev .tile .v{font-size:18px}
label{display:block;font-size:13px;color:var(--mut);margin:10px 0 4px}
input,select,textarea{width:100%;background:var(--in);color:var(--text);border:1px solid var(--line);border-radius:9px;padding:10px 12px;font-size:15px;outline:none}
input:focus,select:focus{border-color:var(--acc)}
.row{display:flex;gap:10px}.row>*{flex:1;min-width:0}
.pw{position:relative}.pw input{padding-right:58px}
.pw button{position:absolute;right:6px;top:6px;bottom:6px;background:none;border:0;color:var(--acc);font-size:13px;cursor:pointer;padding:0 8px}
button.btn{background:var(--acc);color:#06222a;border:0;border-radius:10px;padding:11px 18px;font-size:15px;font-weight:600;cursor:pointer}
button.btn:disabled{opacity:.55}
button.ghost{background:none;border:1px solid var(--line);color:var(--text);border-radius:10px;padding:9px 14px;font-size:14px;cursor:pointer}
button.ghost:disabled{opacity:.45;cursor:not-allowed}
.actions{display:flex;gap:10px;margin-top:14px;flex-wrap:wrap;align-items:center}
.hint{font-size:12px;color:var(--mut);margin-top:6px;line-height:1.55}
.dd{position:relative;user-select:none}
.dd-btn{width:100%;display:flex;align-items:center;justify-content:space-between;gap:8px;background:var(--in);color:var(--text);border:1px solid var(--line);border-radius:9px;padding:10px 12px;font-size:15px;cursor:pointer;text-align:left}
.dd-btn .ph{color:var(--mut)}
.dd-btn .arrow{color:var(--mut);font-size:12px;flex:none}
.dd.open .dd-btn{border-color:var(--acc)}
.dd-list{display:none;position:absolute;left:0;right:0;top:calc(100% + 6px);z-index:30;background:var(--card);border:1px solid var(--line);border-radius:10px;box-shadow:0 12px 30px rgba(0,0,0,.45);max-height:264px;overflow:auto}
.dd.open .dd-list{display:block}
.dd-item{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:10px 12px;cursor:pointer;border-bottom:1px solid var(--line);font-size:14px}
.dd-item:last-child{border-bottom:0}
.dd-item:hover,.dd-item.sel{background:rgba(34,211,238,.1)}
.dd-item .n{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.dd-item .m{color:var(--mut);font-size:12px;white-space:nowrap}
.devrow{display:flex;gap:8px;align-items:center;margin-top:8px}
.devrow .idx{width:20px;flex:none;text-align:center;color:var(--mut);font-size:13px}
.devrow input{flex:1;min-width:0}
.devrow .dname{flex:0 0 32%}
.devrow .clr{flex:none;padding:8px 11px;line-height:1}
pre{background:var(--in);border:1px solid var(--line);border-radius:9px;padding:10px;font-size:12px;overflow:auto;max-height:230px;white-space:pre-wrap;word-break:break-all;margin:8px 0 0;font-family:ui-monospace,Consolas,monospace}
details summary{cursor:pointer;color:var(--mut);font-size:13px}
code{font-family:ui-monospace,Consolas,monospace;color:var(--acc);font-size:12px}
.msg{font-size:13px;margin-top:10px;min-height:18px}
.msg.err{color:var(--err)}.msg.ok{color:var(--ok)}
.overlay{position:fixed;inset:0;background:rgba(5,8,16,.93);display:none;align-items:center;justify-content:center;padding:24px;text-align:center;z-index:99}
.overlay.show{display:flex}
.overlay .box{max-width:430px}
.overlay h3{margin:0 0 10px;font-size:18px}
.overlay p{color:var(--mut);font-size:14px;margin:0;line-height:1.7}
/* ---------- 看板页 (逆变一体机 + 电表 + 4 组电池) ---------- */
.dash-top{display:grid;grid-template-columns:minmax(0,1fr) 186px;gap:12px;margin-bottom:12px}
.dpanel{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:12px 14px;display:flex;flex-direction:column;min-width:0}
.phead{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:8px}
.ptitle{font-size:17px;font-weight:700;color:#60a5fa;letter-spacing:.5px}
.pstat{font-size:13px;font-weight:700;white-space:nowrap}
.pstat.ok{color:var(--ok)}.pstat.off{color:var(--err)}.pstat.wait{color:var(--warn)}
.pbody{display:flex;gap:8px;flex:1;min-width:0}
.grid3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));grid-auto-rows:1fr;gap:6px 8px;flex:1;min-width:0}
.cell{background:var(--in);border:1px solid var(--line);border-radius:9px;padding:8px 10px;min-width:0;overflow:hidden}
.cell .k{font-size:12px;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.cell .v{font-size:19px;font-weight:700;margin-top:2px;font-variant-numeric:tabular-nums;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.side{display:flex;flex-direction:column;gap:6px;width:200px;flex:none}
.cell.big{flex:1;display:flex;flex-direction:column;justify-content:center;align-items:center;text-align:center;padding:6px 8px}
.cell.big .k{font-size:13px}
.cell.big .v{font-size:69px;font-weight:800;line-height:1.1;margin-top:4px}
.cell.big .v.long{font-size:58px}
.v.c-red{color:#ef4444}.v.c-orange{color:#f97316}.v.c-yellow{color:#facc15}.v.c-green{color:#22c55e}
.dpanel.off{border-color:#7f1d1d}
.dpanel.off .cell .v{color:var(--mut)}
.dev.off .tile .v{color:var(--mut)}
.meter .pbody{display:grid;grid-template-columns:1fr;grid-auto-rows:1fr;gap:6px}
.meter .cell .v{font-size:20px}
.bats{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.batl{display:grid;grid-template-rows:1fr 1fr;gap:6px;flex:1.15;min-width:0}
.bats .cell.big .v{font-size:78px}
.bats .cell.big .v.long{font-size:66px}
@media (max-width:850px){
  .side{width:150px}
  .cell.big .v{font-size:58px}
  .cell.big .v.long{font-size:46px}
  .grid3 .cell{padding:6px 8px}
  .grid3 .cell .v{font-size:17px}
  .bats{grid-template-columns:1fr}
  .bats .cell.big .v{font-size:72px}
  .bats .cell.big .v.long{font-size:52px}
}
@media (max-width:640px){
  body{padding:12px}
  .tab{font-size:12px;padding:8px 2px}
  .dash-top{grid-template-columns:1fr}
  .meter .pbody{grid-template-columns:repeat(2,minmax(0,1fr))}
  .grid3 .cell{padding:6px 7px}
  .grid3 .cell .v{font-size:16px}
  .side{width:104px}
  .cell.big .v{font-size:44px}
  .cell.big .v.long{font-size:32px}
  .bats{gap:10px;grid-template-columns:1fr}
  .bats .cell .v{font-size:16px}
  .bats .cell.big .v{font-size:60px}
  .bats .cell.big .v.long{font-size:44px}
  .batl{flex:1.15}
}
@media (max-width:380px){
  .bats .cell.big .v{font-size:52px}
  .bats .cell.big .v.long{font-size:40px}
}
</style>
</head>
<body>
<div class="wrap">
  <div class="top"><h1>光伏智控 · 多设备看板</h1><span id="pill" class="pill">读取中…</span></div>

  <div class="tabs" id="tabs">
    <button type="button" class="tab active" data-p="dash">看板</button>
    <button type="button" class="tab" data-p="data">实时数据</button>
    <button type="button" class="tab" data-p="wifi">Wi-Fi 配置</button>
    <button type="button" class="tab" data-p="api">API 配置</button>
    <button type="button" class="tab" data-p="devices">设备管理</button>
  </div>

  <!-- ==================== 页面 0: 看板 ==================== -->
  <section class="page show" id="page-dash">
    <div id="dashBody"><div class="hint">读取中…</div></div>
  </section>

  <!-- ==================== 页面 1: 实时数据 ==================== -->
  <section class="page" id="page-data">
    <div class="card">
      <h2>实时数据 <span id="sum"></span></h2>
      <div id="devCards"><div class="hint">读取中…</div></div>
      <div class="hint" id="stat"></div>
    </div>
  </section>

  <!-- ==================== 页面 2: Wi-Fi 配置 ==================== -->
  <section class="page" id="page-wifi">
    <div class="card">
      <h2>Wi-Fi 配置（仅 2.4GHz）<span id="wifiCur"></span></h2>
      <label>选择 Wi-Fi</label>
      <div class="dd" id="dd">
        <button type="button" class="dd-btn" id="ddBtn"><span id="ddText" class="ph">点击「扫描附近 Wi-Fi」后在这里选择</span><span class="arrow">▼</span></button>
        <div class="dd-list" id="ddList"></div>
      </div>
      <div class="actions" style="margin-top:8px">
        <button class="ghost" id="btnScan" type="button">扫描附近 Wi-Fi</button>
        <span class="hint" id="scanHint" style="margin:0"></span>
      </div>
      <label for="ssid">Wi-Fi 名称 (SSID，可手动修改)</label>
      <input id="ssid" autocomplete="off" placeholder="从上方下拉框选择，或在这里手动输入">
      <label for="pass">Wi-Fi 密码</label>
      <div class="pw"><input id="pass" type="password" autocomplete="off" placeholder="开放网络留空"><button type="button" data-t="pass">显示</button></div>
      <div class="actions">
        <button class="btn" id="btnSaveWifi" type="button">保存 Wi-Fi</button>
      </div>
      <div class="msg" id="msgWifi"></div>
      <div class="hint">保存后写入本机；当 Wi-Fi、API Key、设备三部分都配置完整时，设备会自动重启并连接路由器。</div>
    </div>
  </section>

  <!-- ==================== 页面 3: API 配置 ==================== -->
  <section class="page" id="page-api">
    <div class="card">
      <h2>开放 API 配置</h2>
      <label for="apikey">API Key</label>
      <div class="pw"><input id="apikey" type="password" autocomplete="off" placeholder="sk_ 开头，在 App 我的→设置→开放 API 生成"><button type="button" data-t="apikey">显示</button></div>
      <div class="hint">仅有效高级会员可用；密钥只保存在本机，重置密钥后记得回来更新。</div>
      <div class="row">
        <div><label for="region">服务器</label><select id="region"><option value="0">中国 api.solarahorizon.cn</option><option value="1">海外 esa-api.solarahorizon.cn</option></select></div>
        <div><label for="interval">刷新间隔（秒）</label><input id="interval" type="number" min="3" max="3600" value="30"></div>
        <div><label for="rotate">每台停留（秒）</label><input id="rotate" type="number" min="3" max="120" value="8"></div>
      </div>
      <div class="actions">
        <button class="btn" id="btnSaveApi" type="button">保存 API 配置</button>
      </div>
      <div class="msg" id="msgApi"></div>
      <div class="hint">6 台设备共用这里的 API Key、服务器与刷新间隔；「每台停留」控制屏幕轮播速度。刷新间隔最小 3 秒：小于一轮拉取耗时（6 台约 7~10 秒，接口限频 1 次/秒）时会连续滚动拉取；设备自身约 60 秒上报一次，云端数据最快约每分钟更新一次。</div>
    </div>
  </section>

  <!-- ==================== 页面 4: 设备管理 ==================== -->
  <section class="page" id="page-devices">
    <div class="card">
      <h2>设备管理 <span>最多 6 台</span></h2>
      <label>设备列表（至少填 1 台，空行忽略）</label>
      <div id="devRows"></div>
      <div class="hint">每台设备只需填 <code>设备 ID (device_id)</code>，备注名可选（显示在屏幕标题条和实时数据卡片上）。屏幕按顺序轮播每台设备的全部字段，字段多自动分页；字段名称会自动翻译成中文显示。</div>
      <div class="actions">
        <button class="btn" id="btnSaveDevices" type="button">保存设备</button>
        <button class="ghost" id="btnProbe" type="button">测试拉取并查看字段</button>
      </div>
      <div class="msg" id="msgDev"></div>
      <pre id="probe" style="display:none"></pre>
    </div>
  </section>

  <div class="actions" style="margin-top:4px">
    <button class="ghost" id="btnReboot" type="button">重启设备</button>
    <button class="ghost" id="btnSetup" type="button">清除 Wi-Fi 重新配网</button>
  </div>
  <div class="hint" style="margin:10px 0 30px">三部分配置都保存完整后设备自动重启并连接路由器，屏幕顶部显示 OK 与设备 IP；同一 Wi-Fi 下访问 http://设备IP/ 可继续查看数据或修改配置。设备每次拉取数据时页面可能短暂卡顿 1~2 秒。若 20 秒后热点仍未消失，说明路由器连接失败，重新连接热点检查 Wi-Fi 密码即可。</div>
</div>

<div class="overlay" id="ov"><div class="box"><h3 id="ovt"></h3><p id="ovp"></p></div></div>

<script>
var $=function(s){return document.querySelector(s)};
var cfgLoaded=false, mode='setup', wifiList=[];
var PAGES=['dash','data','wifi','api','devices'];

function esc(s){return String(s).replace(/[&<>"]/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]})}
function trim(s){return String(s||'').replace(/^\s+|\s+$/g,'')}
function pill(t,c){var p=$('#pill');p.textContent=t;p.className='pill '+(c||'')}
function tileHtml(k,v){return '<div class="tile"><div class="k">'+esc(k)+'</div><div class="v">'+esc(v||'--')+'</div></div>'}
function say(id,t,c){var m=document.getElementById(id);if(!m)return;m.textContent=t;m.className='msg '+(c||'')}
function post(url,body){return fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}).then(function(r){return r.json()})}
function showOverlay(t,p){$('#ovt').textContent=t;$('#ovp').textContent=p;$('#ov').className='overlay show'}

/* ---------- 标签页切换 (hash 路由) ---------- */
function showPage(n){
  if(PAGES.indexOf(n)<0)n='dash';
  for(var i=0;i<PAGES.length;i++){
    var on=(PAGES[i]===n);
    var el=document.getElementById('page-'+PAGES[i]);
    var tb=document.querySelector('.tab[data-p="'+PAGES[i]+'"]');
    if(el)el.className='page'+(on?' show':'');
    if(tb)tb.className='tab'+(on?' active':'');
  }
}
$('#tabs').onclick=function(e){
  var t=e.target||e.srcElement;
  var p=t&&t.getAttribute?t.getAttribute('data-p'):'';
  if(p){showPage(p);if(location.hash!=='#'+p)location.hash='#'+p}
};
window.onhashchange=function(){showPage((location.hash||'#dash').slice(1))};
showPage((location.hash||'#dash').slice(1));

/* ---------- 6 行设备输入 ---------- */
(function(){
  var h='';
  for(var i=0;i<6;i++){
    h+='<div class="devrow"><span class="idx">'+(i+1)+'</span>'+
       '<input class="dname" autocomplete="off" placeholder="备注名(可选)">'+
       '<input class="did" autocomplete="off" placeholder="设备 ID (device_id)">'+
       '<button type="button" class="ghost clr" title="清空这一行">×</button></div>';
  }
  $('#devRows').innerHTML=h;
  $('#devRows').onclick=function(e){
    var t=e.target||e.srcElement;
    if(t && t.className && t.className.indexOf('clr')>=0){
      var r=t.parentNode;
      r.querySelector('.dname').value='';
      r.querySelector('.did').value='';
    }
  };
})();

function fillRows(devs){
  var rows=document.querySelectorAll('#devRows .devrow');
  for(var i=0;i<rows.length;i++){
    var d=devs[i]||{};
    rows[i].querySelector('.dname').value=d.name||'';
    rows[i].querySelector('.did').value=d.id||'';
  }
}

/* ---------- Wi-Fi 下拉框 ---------- */
function setDdText(ssid){
  var t=$('#ddText');
  if(ssid){t.textContent=ssid;t.className='';}
  else{t.textContent='点击「扫描附近 Wi-Fi」后在这里选择';t.className='ph';}
}
function closeDD(){$('#dd').className='dd'}
function renderDD(){
  var l=$('#ddList');
  if(!wifiList.length){l.innerHTML='<div class="dd-item"><span class="n">没有扫描到 Wi-Fi，请手动填写下方 SSID</span></div>';return}
  var cur=trim($('#ssid').value);
  var h='';
  for(var i=0;i<wifiList.length;i++){
    var n=wifiList[i];
    h+='<div class="dd-item'+(n.s===cur?' sel':'')+'" data-i="'+i+'"><span class="n">'+esc(n.s)+'</span><span class="m">'+n.r+' dBm · '+(n.e?'加密':'开放')+'</span></div>';
  }
  l.innerHTML=h;
}
$('#ddBtn').onclick=function(){
  if(!wifiList.length){$('#scanHint').textContent='请先点「扫描附近 Wi-Fi」';return}
  renderDD();
  var d=$('#dd');
  d.className=(d.className.indexOf('open')>=0)?'dd':'dd open';
};
$('#ddList').onclick=function(e){
  var t=e.target||e.srcElement;
  while(t && t!==this && !(t.className && t.className.indexOf('dd-item')>=0)){t=t.parentNode}
  if(!t || t===this || !t.getAttribute)return;
  var i=parseInt(t.getAttribute('data-i'),10);
  if(isNaN(i)||!wifiList[i])return;
  var n=wifiList[i];
  $('#ssid').value=n.s;
  setDdText(n.s);
  closeDD();                       /* 选中后自动收起 */
  $('#scanHint').textContent='已选择 '+n.s;
  $('#pass').focus();
};
document.addEventListener('click',function(e){
  var t=e.target||e.srcElement;
  while(t){ if(t.id==='dd') return; t=t.parentNode; }
  closeDD();
});
$('#btnScan').onclick=function(){
  var h=$('#scanHint');
  h.textContent='扫描中…（约 3 秒）';
  $('#btnScan').disabled=true;
  fetch('/api/scan',{cache:'no-store'}).then(function(r){return r.json()}).then(function(a){
    $('#btnScan').disabled=false;
    wifiList=a||[];
    if(wifiList.length){
      h.textContent='扫描到 '+wifiList.length+' 个网络，点上方下拉框选择';
      renderDD();
      $('#dd').className='dd open';
    }else{
      h.textContent='没有扫描到 2.4GHz 网络，可在下方手动填写 SSID';
      renderDD();
    }
  }).catch(function(){$('#btnScan').disabled=false;h.textContent='扫描失败，请重试'});
};

/* ---------- 看板页 ---------- */
function fmap(d){var m={},fs=d.fields||[];for(var i=0;i<fs.length;i++)m[fs[i].k]=fs[i].v;return m}
function pick(m,ks){for(var i=0;i<ks.length;i++){var v=m[ks[i]];if(v!==undefined&&v!==null&&v!=='')return v}return null}
function pnum(m,ks){var v=pick(m,ks);if(v===null)return null;var n=Number(v);return isNaN(n)?null:n}
function fnum(n,dec){
  if(n===null||n===undefined||isNaN(n))return '-';
  var p=Math.pow(10,dec),r=Math.round(n*p)/p,s=r.toFixed(dec);
  if(s.indexOf('.')>=0)s=s.replace(/0+$/,'').replace(/\.$/,'');
  return s;
}
function uW(n){return fnum(n,1)+'W'}
function uV(n){return fnum(n,1)+'V'}
function uA(n){return fnum(n,2)+'A'}
function uC(n){return fnum(n,0)+'℃'}
function uPct(n){return fnum(n,2)+'%'}
function uE(n){return fnum(n,2)+'度'}
function fmtAge(sec){
  if(sec===null||sec===undefined||sec<0)return '';
  if(sec<60)return sec+'秒';
  if(sec<3600)return Math.floor(sec/60)+'分钟';
  if(sec<86400)return Math.floor(sec/3600)+'小时';
  return Math.floor(sec/86400)+'天';
}
/* 在线 = 接口取数成功 且 设备自带时间戳足够新; 云端对掉线设备仍返回最后一次缓存 */
function isLive(d){return !!(d&&d.ok&&!d.stale)}
function dashStat(d){
  if(d.ok&&d.stale)return {t:'离线'+(d.data_age>=0?' '+fmtAge(d.data_age)+'前':''),c:'off'};
  if(d.ok)return {t:'在线',c:'ok'};
  if(!d.fields||!d.fields.length)return {t:d.error?'离线':'等待拉取',c:'off'};
  return {t:'离线',c:'off'};
}
function dashCell(k,v,big,cls){if(big&&String(v).length>=4)cls=(cls?cls+' ':'')+'long';return '<div class="cell'+(big?' big':'')+'"><div class="k">'+esc(k)+'</div><div class="v'+(cls?' '+cls:'')+'">'+esc(v)+'</div></div>'}
/* 电量档位配色: 0-30 红, 31-60 黄, 61-100 绿 */
function pctCls(n){
  if(n===null||n===undefined||isNaN(n))return '';
  if(n<=30)return 'c-red';
  if(n<=60)return 'c-yellow';
  return 'c-green';
}
function dashHead(title,d){var st=dashStat(d);return '<div class="phead"><span class="ptitle">'+esc(title)+'</span><span class="pstat '+st.c+'">'+esc(st.t)+'</span></div>'}
function devKind(d){
  var m=fmap(d);
  if(m['光伏功率']!==undefined||m['逆变器温度']!==undefined||m['逆变器型号']!==undefined||m['pvPower']!==undefined)return 'inv';
  if(m['有功功率']!==undefined||m['今日用电量']!==undefined||m['activePower']!==undefined)return 'meter';
  if(m['电池电量']!==undefined||m['单体电压 1']!==undefined||m['soc']!==undefined)return 'bat';
  return '';
}
function invHtml(d){
  var m=fmap(d),ok=isLive(d),st=dashStat(d);
  var pv1=pnum(m,['光伏功率','pvPower']),pv2=pnum(m,['PV2 功率','pv2Power']);
  var gen=(pv1===null&&pv2===null)?null:((pv1||0)+(pv2||0));
  var dis=pnum(m,['电池放电电流','batteryDischargeCurrent']),chg=pnum(m,['电池充电电流','batteryChargeCurrent']);
  var cur=(dis!==null&&dis>0)?dis:((chg!==null&&chg>0)?chg:(dis!==null?dis:chg));
  function v(fn,n){return ok?fn(n):'-'}
  var cells=[
    ['发电功率',v(uW,gen)],
    ['负载功率',v(uW,pnum(m,['输出有功功率','outputActivePower']))],
    ['逆变器温度',v(uC,pnum(m,['逆变器温度','inverterTemp']))],
    ['今日发电量',v(uE,pnum(m,['今日发电量','todayGenKWh']))],
    ['输出负载',v(uPct,pnum(m,['输出负载率','outputLoadPercent']))],
    ['PV温度',v(uC,pnum(m,['光伏温度','pvTemp']))],
    ['电压1',v(uV,pnum(m,['光伏电压','pvVoltage']))],
    ['电流1',v(uA,pnum(m,['光伏电流','pvCurrent']))],
    ['发电功率1',v(uW,pv1)],
    ['电压2',v(uV,pnum(m,['PV2 电压','pv2Voltage']))],
    ['电流2',v(uA,pnum(m,['PV2 电流','pv2Current']))],
    ['发电功率2',v(uW,pv2)]
  ];
  var h='<div class="dpanel'+(ok?'':' off')+'"><div class="phead"><span class="ptitle">逆变一体机</span><span class="pstat '+st.c+'">'+esc(st.t)+'</span></div><div class="pbody"><div class="grid3">';
  for(var i=0;i<cells.length;i++)h+=dashCell(cells[i][0],cells[i][1]);
  h+='</div><div class="side">';
  var cap=pnum(m,['电池容量','batteryCapacity']);
  h+=dashCell('电池容量',ok?uPct(cap):'—',true,ok?pctCls(cap):'');
  h+=dashCell('电池电压',v(uV,pnum(m,['电池电压','batteryVoltage'])));
  h+=dashCell('电流',v(uA,cur));
  h+=dashCell('功率',v(uW,pnum(m,['电池功率','batteryPower'])));
  h+='</div></div></div>';
  return h;
}
function meterHtml(d){
  var m=fmap(d),ok=isLive(d);
  function v(fn,n){return ok?fn(n):'-'}
  var cells=[
    ['电压',v(uV,pnum(m,['电压','voltage']))],
    ['电流',v(uA,pnum(m,['电流','current']))],
    ['日用电量',v(uE,pnum(m,['今日用电量','todayConsumption']))],
    ['总用电量',v(uE,pnum(m,['电量','energy']))]
  ];
  var h='<div class="dpanel meter'+(ok?'':' off')+'">'+dashHead('电表',d)+'<div class="pbody">';
  for(var i=0;i<cells.length;i++)h+=dashCell(cells[i][0],cells[i][1]);
  return h+'</div></div>';
}
function batHtml(d,idx){
  var m=fmap(d),ok=isLive(d);
  var title=d.name?d.name:('电池'+idx);
  function v(fn,n){return ok?fn(n):'-'}
  var h='<div class="dpanel'+(ok?'':' off')+'">'+dashHead(title,d)+'<div class="pbody"><div class="batl">';
  h+=dashCell('电池电压',v(uV,pnum(m,['电池电压','batteryVoltage'])));
  h+=dashCell('电池功率',v(uW,pnum(m,['电池功率','batteryPower'])));
  var soc=pnum(m,['电池电量','soc']);
  h+='</div>'+dashCell('剩余电量',ok?uPct(soc):'—',true,ok?pctCls(soc):'');
  return h+'</div></div>';
}
function renderDash(s){
  var box=document.getElementById('dashBody');
  if(!box)return;
  var list=s.devs||[];
  if(!list.length){
    box.innerHTML='<div class="hint">还没有配置设备：到「设备管理」页填写至少 1 个设备 ID 并保存。</div>';
    return;
  }
  var inv=null,meter=null,bats=[];
  for(var i=0;i<list.length;i++){
    var d=list[i],k=devKind(d);
    if(!k)k=(i===0?'inv':(i===1?'meter':'bat'));
    if(k==='inv'&&!inv)inv=d;
    else if(k==='meter'&&!meter)meter=d;
    else if(k==='bat')bats.push(d);
  }
  var h='<div class="dash-top">';
  h+=inv?invHtml(inv):'<div class="dpanel"><div class="phead"><span class="ptitle">逆变一体机</span><span class="pstat wait">未配置</span></div><div class="hint">未检测到逆变器设备</div></div>';
  h+=meter?meterHtml(meter):'<div class="dpanel meter"><div class="phead"><span class="ptitle">电表</span><span class="pstat wait">未配置</span></div><div class="hint">未检测到电表设备</div></div>';
  h+='</div>';
  if(bats.length){
    h+='<div class="bats">';
    for(var j=0;j<bats.length;j++)h+=batHtml(bats[j],j);
    h+='</div>';
  }else{
    h+='<div class="hint">未检测到电池设备</div>';
  }
  box.innerHTML=h;
}

/* ---------- 实时数据 ---------- */
function devStatus(o){
  if(o.ok&&o.stale) return {t:'离线 · 最后上报 '+(o.data_age>=0?fmtAge(o.data_age)+'前':'未知'),c:'err'};
  if(o.ok) return {t:'在线'+(o.age>=0?' · '+o.age+'s 前更新':''),c:'ok'};
  if(!o.fields||!o.fields.length) return {t:o.error?'无数据':'等待拉取',c:'err'};
  return {t:'离线'+(o.error?'：'+o.error:''),c:'warn'};
}
function renderDevs(s){
  var box=$('#devCards'), list=s.devs||[];
  if(!list.length){
    box.innerHTML='<div class="hint">还没有配置设备：到「设备管理」页填写至少 1 个设备 ID 并保存。</div>';
    return;
  }
  var html='';
  for(var i=0;i<list.length;i++){
    var d=list[i], st=devStatus(d);
    var name=d.name?esc(d.name):('设备'+(i+1));
    html+='<div class="dev'+(isLive(d)?'':' off')+'"><div class="devhead"><span class="nm">'+name+'</span><span class="id">'+esc(d.id)+'</span><span class="pill '+st.c+'">'+esc(st.t)+'</span></div>';
    if(d.fields&&d.fields.length){
      html+='<div class="tiles">';
      for(var k=0;k<d.fields.length;k++){html+=tileHtml(d.fields[k].k,d.fields[k].v)}
      html+='</div>';
    }else{
      html+='<div class="hint">'+(d.error?esc(d.error):(s.mode==='setup'?'尚未联网：保存并重启后开始拉取数据':(s.wifi?'等待首次拉取…':'Wi-Fi 未连接')))+'</div>';
    }
    html+='<details style="margin-top:8px"><summary>查看原始返回</summary><pre>'+esc(d.raw||'—')+'</pre></details></div>';
  }
  box.innerHTML=html;
}
function loadStatus(){
  fetch('/api/status',{cache:'no-store'}).then(function(r){return r.json()}).then(function(s){
    mode=s.mode;
    var devs=s.devs||[], okN=0, staleN=0;
    for(var i=0;i<devs.length;i++){if(devs[i].ok&&!devs[i].stale)okN++;else if(devs[i].ok&&devs[i].stale)staleN++}
    if(s.mode==='setup'){pill('配网模式','warn')}
    else if(!s.wifi){pill('Wi-Fi 未连接','err')}
    else if(okN>0){pill('在线 '+okN+'/'+devs.length+' 台'+(staleN?' · '+staleN+' 台掉线':'')+(s.age>=0?' · '+s.age+'s 前更新':''),okN===devs.length?'ok':'warn')}
    else if(devs.length&&staleN>=devs.length){pill('全部设备掉线','err')}
    else {pill('离线','err')}
    $('#sum').textContent=devs.length?(devs.length+' 台设备 · '+okN+' 台在线'+(staleN?' · '+staleN+' 台掉线':'')):'';
    $('#wifiCur').textContent=(s.mode==='setup')?'当前：配网热点模式':(s.wifi?('当前：已连接 '+s.ssid):'当前：未连接');
    renderDevs(s);
    renderDash(s);
    var info=(s.mode==='setup'?'当前为配网热点模式：手机连接热点后访问 192.168.4.1 即可配置。':('设备 IP '+s.ip+' · Wi-Fi '+s.ssid+' · 信号 '+s.rssi+' dBm'));
    if(s.error) info+=' · 最近错误：'+s.error;
    if(s.ntp===false) info+=' · 系统时间未同步（暂无法判断设备掉线）';
    $('#stat').textContent=info;
    if(!cfgLoaded){
      cfgLoaded=true;
      $('#ssid').value=s.ssid||'';
      $('#apikey').value=s.apikey||'';
      $('#region').value=String(s.region||0);
      $('#interval').value=s.interval||30;
      $('#rotate').value=s.rotate||8;
      fillRows(devs);
      setDdText(s.ssid||'');
    }
    $('#btnProbe').disabled=(s.mode==='setup');
    if(s.mode==='setup'){
      var p=$('#probe');p.style.display='block';
      if(!p.getAttribute('data-touched')){p.textContent='配网模式下设备尚未联网：先填好 Wi-Fi、API Key 与设备 ID 并保存，重启连上路由器后再回来测试字段。'}
    }
  }).catch(function(){pill('连接设备失败','err')});
}
document.querySelectorAll('.pw button').forEach(function(b){
  b.onclick=function(){
    var i=document.getElementById(b.getAttribute('data-t'));
    i.type=(i.type==='password')?'text':'password';
    b.textContent=(i.type==='password')?'显示':'隐藏';
  };
});

/* ---------- 保存后的统一处理 ---------- */
function afterSaved(j, mid){
  if(j.reboot){
    say(mid,'');
    var wasSetup=(mode==='setup');
    showOverlay('已保存，设备正在重启', wasSetup
      ? '请将手机连回家里 Wi-Fi（2.4GHz），屏幕会按顺序轮播各设备的数据；同一 Wi-Fi 下用浏览器访问 http://设备IP/ 查看全部数据。'
      : '设备重启后重新连接 Wi-Fi，约 12 秒后本页会自动刷新。');
    if(!wasSetup){setTimeout(function(){location.reload()},12000)}
  }else{
    var miss=(j.missing&&j.missing.length)?j.missing:[];
    var m=miss.length?('已保存。配置尚未完成，还需要：'+miss.join('、')+'；全部填好后设备会自动重启。'):'已保存。';
    say(mid,m,'ok');
    setTimeout(loadStatus,400);
  }
}

/* ---------- 页面 2: 保存 Wi-Fi ---------- */
$('#btnSaveWifi').onclick=function(){
  var c={ssid:trim($('#ssid').value),pass:$('#pass').value};
  if(!c.ssid){say('msgWifi','请选择或填写 Wi-Fi 名称','err');return}
  var b=$('#btnSaveWifi'); b.disabled=true; say('msgWifi','保存中…');
  post('/api/wifi',c).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgWifi',j.error||'保存失败','err');return}
    afterSaved(j,'msgWifi');
  }).catch(function(e){b.disabled=false;say('msgWifi','保存失败：'+e,'err')});
};

/* ---------- 页面 3: 保存 API 配置 ---------- */
$('#btnSaveApi').onclick=function(){
  var c={api_key:trim($('#apikey').value),region:parseInt($('#region').value,10)||0,
         interval:parseInt($('#interval').value,10)||30,rotate:parseInt($('#rotate').value,10)||8};
  if(c.api_key.indexOf('sk_')!==0){say('msgApi','API Key 应以 sk_ 开头','err');return}
  if(c.api_key.length<20){say('msgApi','API Key 长度不对（应为 sk_ + 48 位十六进制）','err');return}
  if(c.interval<3||c.interval>3600){say('msgApi','刷新间隔应在 3~3600 秒之间','err');return}
  if(c.rotate<3||c.rotate>120){say('msgApi','每台停留应在 3~120 秒之间','err');return}
  var b=$('#btnSaveApi'); b.disabled=true; say('msgApi','保存中…');
  post('/api/api',c).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgApi',j.error||'保存失败','err');return}
    afterSaved(j,'msgApi');
  }).catch(function(e){b.disabled=false;say('msgApi','保存失败：'+e,'err')});
};

/* ---------- 页面 4: 设备列表 / 测试拉取 ---------- */
function collectDevs(){
  var devs=[], rows=document.querySelectorAll('#devRows .devrow');
  for(var i=0;i<rows.length;i++){
    var id=trim(rows[i].querySelector('.did').value);
    var nm=trim(rows[i].querySelector('.dname').value);
    if(id) devs.push({id:id,name:nm});
  }
  return devs;
}
function checkDevs(devs){
  if(!devs.length){say('msgDev','请至少填写 1 个设备 ID','err');return false}
  if(devs.length>6){say('msgDev','最多只能添加 6 台设备','err');return false}
  for(var i=0;i<devs.length;i++){
    for(var j=i+1;j<devs.length;j++){
      if(devs[i].id===devs[j].id){say('msgDev','设备 ID 重复：'+devs[i].id,'err');return false}
    }
  }
  return true;
}
$('#btnSaveDevices').onclick=function(){
  var devs=collectDevs();
  if(!checkDevs(devs))return;
  var b=$('#btnSaveDevices'); b.disabled=true; say('msgDev','保存中…');
  post('/api/devices',{devices:devs}).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgDev',j.error||'保存失败','err');return}
    afterSaved(j,'msgDev');
  }).catch(function(e){b.disabled=false;say('msgDev','保存失败：'+e,'err')});
};
$('#btnProbe').onclick=function(){
  var key=trim($('#apikey').value), region=parseInt($('#region').value,10)||0;
  var devs=collectDevs(), pre=$('#probe');
  if(key.indexOf('sk_')!==0||key.length<20){say('msgDev','请先到「API 配置」页填写正确的 API Key','err');return}
  if(!checkDevs(devs))return;
  say('msgDev','');
  pre.setAttribute('data-touched','1');pre.style.display='block';
  pre.textContent='拉取中…共 '+devs.length+' 台设备，每台间隔约 1.2 秒，最多约 '+(devs.length*5)+' 秒';
  var ids=[];
  for(var i=0;i<devs.length;i++)ids.push(devs[i].id);
  post('/api/probe',{api_key:key,region:region,devices:ids}).then(function(j){
    if(j.results){
      var out=[];
      for(var k=0;k<j.results.length;k++){
        var r=j.results[k];
        if(r.ok){
          var s='=== '+r.id+' ===';
          if(r.fields&&r.fields.length){
            var lines=[];
            for(var q=0;q<r.fields.length;q++)lines.push(r.fields[q].k+' = '+r.fields[q].v);
            s+='\n[中文字段名]\n'+lines.join('\n');
          }
          if(r.parse_error)s+='\n[解析] '+r.parse_error;
          s+='\n[原始返回]\n'+r.raw;
          out.push(s);
        }else{
          out.push('=== '+r.id+' ===\n失败：'+(r.error||'未知错误'));
        }
      }
      pre.textContent=out.join('\n\n');
    }else{
      pre.textContent='失败：'+(j.error||'未知错误');
    }
  }).catch(function(e){pre.textContent='请求失败：'+e});
};

/* ---------- 全局: 重启 / 重新配网 ---------- */
$('#btnReboot').onclick=function(){
  if(!confirm('确定重启设备？'))return;
  post('/api/reboot',{}).catch(function(){}).then(function(){
    showOverlay('设备正在重启','约 12 秒后本页自动刷新。');
    if(mode!=='setup'){setTimeout(function(){location.reload()},12000)}
  });
};
$('#btnSetup').onclick=function(){
  if(!confirm('清除已保存的 Wi-Fi，进入配网热点模式？'))return;
  post('/api/setup',{}).catch(function(){}).then(function(){
    showOverlay('已进入配网模式','请用手机连接屏幕显示的热点（SolarSetup-XXXX），再访问 http://192.168.4.1/');
  });
};
loadStatus();setInterval(loadStatus,1500);
</script>
</body>
</html>
)HTML";
