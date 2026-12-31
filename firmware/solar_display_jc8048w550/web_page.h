#pragma once
// 网页与中文界面文字 (UTF-8), 由 solar_display_6ch.ino 包含


// 中文界面文字单独放头文件: 避免 .ino 在 Windows 上被预处理器重编码
static const char TXT_SETUP_TITLE[] = "配网模式";
static const char TXT_STEP1[]       = "1. 手机连接热点 Wi-Fi";
static const char TXT_STEP2[]       = "2. 浏览器打开 http://192.168.4.1";
static const char TXT_STEP3[]       = "3. 填写 Wi-Fi 名称与密码并保存";
static const char TXT_NOTE1[]       = "保存后设备自动重启并连接路由器";
static const char TXT_QR_HINT[]     = "扫码配网";
static const char TXT_CONNECTING[]  = "正在连接 Wi-Fi...";
// 配网完成 (Wi-Fi 已连接、剩余配置未完成) 的 IP 引导屏文字
static const char TXT_IP_DONE[]     = "配网完成，已连接路由器";
static const char TXT_IP_SSID[]     = "当前 Wi-Fi";
static const char TXT_IP_VISIT[]    = "请在浏览器访问以下地址";
static const char TXT_IP_TODO1[]    = "进行 API Key 填写与设备绑定";
static const char TXT_IP_TODO2[]    = "（手机 / 电脑需连接同一 Wi-Fi）";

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
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.55 -apple-system,BlinkMacSystemFont,"Segoe UI","PingFang SC","Microsoft YaHei",sans-serif;padding:16px}
.wrap{max-width:1080px;margin:0 auto;width:100%}
h1{font-size:19px;margin:0}
.top{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:6px 10px;margin-bottom:12px}
.pill{font-size:12px;padding:3px 10px;border-radius:99px;border:1px solid var(--line);color:var(--mut);white-space:nowrap}
.pill.ok{color:var(--ok);border-color:#14532d}
.pill.warn{color:var(--warn);border-color:#78350f}
.pill.err{color:var(--err);border-color:#7f1d1d}
.tabs{display:flex;gap:6px;background:var(--card);border:1px solid var(--line);border-radius:12px;padding:5px;margin-bottom:14px;position:sticky;top:8px;z-index:20;overflow-x:auto;-webkit-overflow-scrolling:touch;scrollbar-width:none}
.tabs::-webkit-scrollbar{display:none}
.tab{flex:1;background:none;border:0;color:var(--mut);font-size:14px;padding:9px 4px;border-radius:8px;cursor:pointer;font-weight:600;white-space:nowrap}
.tab.active{background:rgba(34,211,238,.14);color:var(--acc)}
.page{display:none}
.page.show{display:block}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px 16px;margin-bottom:14px}
.card h2{font-size:14px;margin:0 0 10px;color:var(--mut);font-weight:600;letter-spacing:.3px;display:flex;justify-content:space-between;flex-wrap:wrap;gap:2px 10px}
.card h2 span{font-weight:400;min-width:0;overflow-wrap:anywhere}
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
button.ghost.on{border-color:var(--acc);color:var(--acc);background:rgba(34,211,238,.10)}
input[type=range]{padding:0;height:38px;accent-color:var(--acc);background:transparent;border:0}
input[type=time],input[type=number]{font-variant-numeric:tabular-nums}
.swrow{display:flex;align-items:center;justify-content:space-between;gap:12px;background:var(--in);border:1px solid var(--line);border-radius:10px;padding:10px 12px;margin-top:10px}
.swrow .swl{min-width:0}
.swrow .swl b{display:block;font-size:15px;color:var(--text)}
.swrow .swl span{display:block;font-size:12px;color:var(--mut);margin-top:2px;line-height:1.5}
.swrow .swb{flex:none;display:flex;gap:8px}
label .vnum{float:right;color:var(--acc);font-weight:600;font-variant-numeric:tabular-nums}
.pick{margin-top:8px;font-size:13px;color:var(--mut);background:var(--in);border:1px dashed var(--line);border-radius:9px;padding:9px 12px;line-height:1.5}
.pick.ok{color:var(--ok);border-color:#14532d;border-style:solid}
.cands{display:flex;flex-direction:column;gap:6px;margin-top:8px}
.cand{display:flex;align-items:center;gap:10px;width:100%;text-align:left;background:var(--in);border:1px solid var(--line);border-radius:9px;padding:9px 12px;color:var(--text);font-size:14px;cursor:pointer;font-family:inherit}
.cand:hover{border-color:var(--acc)}
.cand.sel{border-color:var(--acc);background:rgba(34,211,238,.10)}
.cand b{font-weight:600;font-size:15px;flex:none}
.cand .adm{color:var(--mut);font-size:12px;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.cand .lid{margin-left:auto;color:var(--mut);font-size:12px;font-family:ui-monospace,Consolas,monospace;flex:none}
.cfg .cand{font-size:17px;padding:11px 14px}
.cfg .cand b{font-size:18px}
.cfg .pick{font-size:16px}
.witem{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:9px 0;border-bottom:1px solid var(--line);font-size:15px}
.witem:last-child{border-bottom:0}
.witem .wn{min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.witem .wcur{color:var(--acc);font-size:12px;font-style:normal;margin-left:8px;font-weight:600}
.witem button.ghost{flex:none;padding:6px 12px;font-size:13px;border-radius:8px}
.tab{font-size:13px}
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
.phead{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:8px;position:relative}
.pmid{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);font-size:14px;font-weight:700;color:var(--acc);white-space:nowrap;font-variant-numeric:tabular-nums;letter-spacing:.2px;pointer-events:none}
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
/* ---------- 配网模式: 大字体 / IP 提示横幅 ---------- */
body.ap .tab[data-p="dash"],body.ap .tab[data-p="data"]{display:none}
.cfg label{font-size:18px;margin:14px 0 6px}
.cfg.card h2{font-size:20px}
.cfg input,.cfg select{font-size:20px;padding:12px 14px;border-radius:10px}
.cfg .dd-btn{font-size:20px;padding:13px 14px}
.cfg .dd-item{font-size:18px;padding:13px 14px}
.cfg .dd-item .m{font-size:15px}
.cfg .pw input{padding-right:76px}
.cfg .pw button{font-size:16px;padding:0 12px}
.cfg button.btn{font-size:20px;padding:14px 26px;border-radius:12px}
.cfg button.ghost{font-size:18px;padding:12px 18px}
.cfg .hint{font-size:16px;line-height:1.65;margin-top:8px}
.cfg .msg{font-size:17px}
.cfg .devrow{gap:8px;margin-top:10px}
.cfg .devrow .idx{font-size:16px;width:24px}
.cfg .devrow .dname{flex:0 0 30%}
.cfg .devrow .clr{font-size:22px;padding:10px 14px}
.cfg pre{font-size:14px}
.cfg code{font-size:15px}
.overlay h3{font-size:24px}
.overlay p{font-size:17px}
.ipbanner{display:none;background:var(--card);border:1px solid #14532d;border-radius:14px;padding:18px 16px;margin-bottom:14px;text-align:center}
.ipbanner.show{display:block}
.ipbanner .ipt{font-size:22px;font-weight:700;color:var(--ok)}
.ipbanner .ipv{font-size:34px;font-weight:800;color:var(--acc);margin:8px 0;word-break:break-all;font-family:ui-monospace,Consolas,monospace}
.ipbanner .ipd{font-size:18px;color:var(--text);line-height:1.6}
@media (max-width:640px){
  .ipbanner .ipv{font-size:26px}
  .ipbanner .ipd{font-size:16px}
  .cfg input,.cfg select,.cfg .dd-btn{font-size:18px}
  .cfg button.btn{font-size:18px}
}

/* ---------- 系统信息 / 在线升级 / 屏幕返回设置 ---------- */
.kv{display:flex;justify-content:space-between;gap:12px;padding:9px 0;border-bottom:1px solid var(--line);font-size:15px}
.kv:last-child{border-bottom:0}
.kv span{color:var(--mut)}
.kv b{color:var(--text);font-weight:600;text-align:right;word-break:break-all}
.sysgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.sysitem{background:var(--in);border:1px solid var(--line);border-radius:9px;padding:8px 10px;min-width:0}
.sysitem .k{font-size:12px;color:var(--mut)}
.sysitem .v{font-size:15px;font-weight:600;margin-top:2px;word-break:break-all}
.prog{height:10px;background:var(--in);border:1px solid var(--line);border-radius:6px;overflow:hidden;margin-top:10px}
.prog-bar{height:100%;width:0;background:var(--acc);transition:width .3s}
.cfg .kv{font-size:18px;padding:11px 0}
.cfg .sysitem .k{font-size:15px}
.cfg .sysitem .v{font-size:18px}
.cfg input[type=file]{padding:9px 10px;font-size:16px}
button.ghost.danger{border-color:#7f1d1d;color:#f87171}
@media (max-width:640px){.sysgrid{grid-template-columns:1fr}}

/* ================= 响应式适配: 手机 / 平板 / PC ================= */
/* 平板窄屏 (<=900px): 标签栏可横向滑动, 不再挤压变形 */
@media (max-width:900px){
  .tabs{gap:4px}
  .tab{flex:0 0 auto;padding:9px 12px}
}
/* 手机 (<=640px) */
@media (max-width:640px){
  body{padding:10px}
  .wrap{max-width:100%}
  .top{gap:6px 8px;margin-bottom:10px}
  .top h1{font-size:17px}
  .top .pill{font-size:11px;padding:2px 8px}
  /* 标签栏: 4 列网格两行, 8 个标签全部可见, 无需横向滚动 */
  .tabs{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:4px;padding:4px;position:sticky;top:4px}
  body.ap .tabs{grid-template-columns:repeat(3,minmax(0,1fr))}
  .tab{flex:none;padding:8px 2px;font-size:12px;line-height:1.25;border-radius:8px;text-align:center;overflow:hidden;text-overflow:ellipsis}
  .card{padding:12px;border-radius:12px;margin-bottom:10px}
  .card h2{gap:2px 10px;font-size:13px}
  /* 配置页字号下调到手机合适尺寸 (输入框 >=16px, 避免 iOS 聚焦自动放大) */
  .cfg.card h2{font-size:16px}
  .cfg label{font-size:14px;margin:10px 0 4px}
  .cfg input,.cfg select{font-size:16px;padding:10px 12px;border-radius:9px}
  .cfg .dd-btn{font-size:16px;padding:10px 12px}
  .cfg .dd-item{font-size:15px;padding:11px 12px}
  .cfg .dd-item .m{font-size:12px}
  .cfg .cand{font-size:15px;padding:10px 12px}
  .cfg .cand b{font-size:16px}
  .cfg .pick{font-size:13px}
  .cfg .pw input{padding-right:62px}
  .cfg .pw button{font-size:14px;padding:0 8px}
  .cfg button.btn{font-size:16px;padding:12px 18px;border-radius:10px}
  .cfg button.ghost{font-size:14px;padding:10px 14px}
  .cfg .hint{font-size:12px;line-height:1.6}
  .cfg .msg{font-size:13px}
  .cfg .kv{font-size:14px;padding:8px 0}
  .cfg .sysitem .k{font-size:12px}
  .cfg .sysitem .v{font-size:14px}
  .cfg pre{font-size:11px}
  .cfg code{font-size:12px}
  .cfg input[type=file]{font-size:13px;padding:8px}
  .cfg .devrow{gap:6px;margin-top:8px}
  .cfg .devrow .idx{font-size:13px;width:22px}
  .cfg .devrow .clr{font-size:18px;padding:8px 12px}
  /* 多列输入: 手机改为单列纵向排列, 不再挤成一条 */
  .row{flex-direction:column;gap:2px}
  .row>*{flex:none !important;width:100%;min-width:0}
  .row>*>button{width:100%}
  /* 设备管理每行: 第一行 序号+备注名+清空, 第二行 设备 ID 占满整行 */
  .devrow{display:grid;grid-template-columns:22px minmax(0,1fr) 40px;grid-template-areas:"i n c" "i d d";gap:6px;align-items:center}
  .devrow .idx{grid-area:i;width:auto}
  .devrow .dname{grid-area:n;width:100%}
  .devrow .did{grid-area:d;width:100%}
  .devrow .clr{grid-area:c;width:100%}
  /* 天气候选城市: 省份信息换行显示, 不再被截断 */
  .cand{flex-wrap:wrap}
  .cand .adm{flex:1 1 100%;order:3;white-space:normal;line-height:1.4}
  /* 开关行 */
  .swrow{gap:10px;padding:10px}
  .swrow .swb{gap:6px}
  .swrow .swb button{padding:9px 12px;font-size:14px}
  /* 看板 */
  .dpanel{padding:10px 12px;border-radius:12px}
  .phead{gap:6px}
  .ptitle{font-size:15px}
  .pstat{font-size:12px}
  .pmid{position:static;transform:none;flex:1 1 auto;min-width:0;text-align:center;font-size:12px;overflow:hidden;text-overflow:ellipsis}
  .grid3 .cell{padding:6px}
  .grid3 .cell .k{font-size:11px}
  .grid3 .cell .v{font-size:15px}
  .bats{gap:8px}
  .bats .cell.big .v{font-size:56px}
  .bats .cell.big .v.long{font-size:42px}
  .prog{margin-top:8px}
  .overlay{padding:16px}
  .overlay h3{font-size:20px}
  .overlay p{font-size:15px}
  .ipbanner{padding:14px 12px}
  .ipbanner .ipv{font-size:24px}
  .ipbanner .ipd{font-size:15px}
}
/* 小屏手机 (<=480px) */
@media (max-width:480px){
  .tiles .tile{padding:8px 10px}
  .tiles .tile .v{font-size:16px}
  .devhead .nm{font-size:14px}
  /* 逆变器: 右侧大数字区改为整行排在下方, 3 个小格并排 */
  .dpanel .pbody{flex-direction:column}
  .side{width:100%;display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px}
  .side .cell.big{grid-column:1/-1;padding:10px 8px}
  .side .cell.big .v{font-size:56px}
  .side .cell.big .v.long{font-size:42px}
  /* 电池: 两个小格并排, 剩余电量整行大数字 */
  .batl{grid-template-rows:none;grid-template-columns:repeat(2,minmax(0,1fr));flex:none;width:100%}
  .bats .cell.big{padding:12px 8px}
  .bats .cell.big .v{font-size:64px}
  .bats .cell.big .v.long{font-size:46px}
  .actions{gap:8px;align-items:stretch}
  .actions .btn,.actions .ghost{flex:1 1 auto;text-align:center}
  .actions .hint{flex:1 1 100%}
  .sysgrid{grid-template-columns:1fr}
}
/* 超窄屏 (<=360px) */
@media (max-width:360px){
  .top h1{font-size:16px}
  .tab{font-size:11px}
  .grid3 .cell{padding:5px}
  .grid3 .cell .v{font-size:14px}
  .side .cell.big .v{font-size:46px}
  .side .cell.big .v.long{font-size:36px}
  .bats .cell.big .v{font-size:52px}
  .bats .cell.big .v.long{font-size:38px}
}
</style>
</head>
<body>
<div class="wrap">
  <div class="top"><h1>光伏智控 · 多设备看板</h1><span id="pill" class="pill">读取中…</span></div>

  <div class="ipbanner" id="ipbanner">
    <div class="ipt">配网完成 · 设备已联网</div>
    <div class="ipv" id="ipv">http://192.168.4.1</div>
    <div class="ipd">请用同一 Wi-Fi 下的手机或电脑访问上述地址，完成 API Key 填写与设备绑定</div>
  </div>

  <div class="layout">
  <div class="main">
  <div class="tabs" id="tabs">
    <button type="button" class="tab active" data-p="dash">看板</button>
    <button type="button" class="tab" data-p="data">实时数据</button>
    <button type="button" class="tab" data-p="wifi">Wi-Fi 配置</button>
    <button type="button" class="tab" data-p="api">API 配置</button>
    <button type="button" class="tab" data-p="weather">天气配置</button>
    <button type="button" class="tab" data-p="display">显示语音</button>
    <button type="button" class="tab" data-p="devices">设备管理</button>
    <button type="button" class="tab" data-p="sys">系统升级</button>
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
    <div class="card cfg">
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
      <div id="wifiSavedBox" style="display:none;margin-top:14px">
        <label style="margin-top:0">已记忆的 Wi-Fi（最多 5 个，开机/断线时自动连接实际存在的那个）</label>
        <div id="wifiSaved"></div>
      </div>
      <div class="hint">最多记住 5 组 Wi-Fi 账号密码：保存后设备自动重启，先扫描附近实际存在的已记忆 Wi-Fi，按信号从强到弱依次尝试（扫不到的按记忆顺序兜底），连上后屏幕会显示设备 IP，用浏览器访问该 IP 完成 API Key 填写与设备绑定。重复保存同一名称会更新密码（密码留空 = 保持原密码）并排到最前；超过 5 组时自动淘汰最早保存的那组。</div>
    </div>
  </section>

  <!-- ==================== 页面 3: API 配置 ==================== -->
  <section class="page" id="page-api">
    <div class="card cfg">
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

  <!-- ==================== 页面: 天气配置 ==================== -->
  <section class="page" id="page-weather">
    <div class="card cfg">
      <h2>天气配置（和风天气）<span id="wxState"></span></h2>
      <label for="wkey">和风天气 API Key</label>
      <div class="pw"><input id="wkey" type="password" autocomplete="off" placeholder="和风天气控制台创建项目后获取的 Key"><button type="button" data-t="wkey">显示</button></div>
      <div class="hint">在 console.qweather.com 注册并创建项目（免费订阅即可），在项目管理中复制 Key 与 API Host。</div>
      <label for="wcityQ">城市名称（输入名称后点「搜索城市」，再从结果中人工点选正确的城市）</label>
      <div class="row">
        <div style="flex:2"><input id="wcityQ" autocomplete="off" placeholder="输入城市名，如 北京、深圳、杭州"></div>
        <div style="flex:0 0 auto"><button class="ghost" id="btnWxSearch" type="button">搜索城市</button></div>
      </div>
      <div class="pick" id="wxPicked">尚未选择城市</div>
      <div class="cands" id="wxCands"></div>
      <div class="row">
        <div><label for="wcname">屏幕显示城市名（点选后自动填入，可修改）</label><input id="wcname" autocomplete="off" maxlength="24" placeholder="如 北京"></div>
        <div><label for="whost">API Host（可选，默认公共）</label><input id="whost" autocomplete="off" placeholder="devapi.qweather.com"></div>
      </div>
      <input type="hidden" id="wcity">
      <div class="hint">屏幕第 3 页天气页展示：实况（温度/状况/体感/湿度/风向/风力/气压）、分钟降水、空气质量、天气预警、天气指数、天文（日出日落/月相）、时光机（昨日实况）与未来三天预报，每 10 分钟自动更新。搜索点选城市会自动带入经纬度（分钟降水/空气质量/预警接口需要）。新版和风账号会分配专属 API Host（形如 abcdef.re.qweatherapi.com），请按控制台「项目管理」里显示的 Host 填写；旧账号可留空使用 devapi.qweather.com。</div>
      <div class="actions">
        <button class="btn" id="btnSaveWx" type="button">保存天气配置</button>
      </div>
      <div class="msg" id="msgWx"></div>
    </div>
  </section>

  <!-- ==================== 页面: 显示及语音 ==================== -->
  <section class="page" id="page-display">
    <div class="card cfg">
      <h2>屏幕亮度 <span>拖动进度条即时生效并自动保存</span></h2>
      <label for="bright">屏幕亮度（0~100%）<span id="brightVal" class="vnum">100%</span></label>
      <input id="bright" type="range" min="0" max="100" step="1" value="100">
      <div class="swrow">
        <div class="swl"><b>夜晚定时降亮</b><span>在设定时间段内自动把亮度降到「夜间亮度」</span></div>
        <div class="swb"><button class="ghost" id="btnNight" type="button">已关闭</button></div>
      </div>
      <label for="nightBright">夜间亮度（0~100%）<span id="nightBrightVal" class="vnum">25%</span></label>
      <input id="nightBright" type="range" min="0" max="100" step="1" value="25">
      <div class="row" id="nightRow">
        <div><label for="nightFrom">夜晚开始</label><input id="nightFrom" type="time" value="22:00"></div>
        <div><label for="nightTo">夜晚结束</label><input id="nightTo" type="time" value="06:00"></div>
      </div>
      <div class="hint">「屏幕亮度」为白天亮度，「夜间亮度」在开启夜晚定时后生效（跨零点也可以，如 22:00 ~ 06:00）。两个亮度都是 0~100 进度条：拖动时屏幕亮度实时变化并自动保存，不需要点保存按钮。</div>
      <div class="swrow">
        <div class="swl"><b>屏幕旋转 180°</b><span>开启后整屏画面上下左右翻转（触摸坐标同步翻转），适合屏幕倒装/换个方向安装；点击即时生效并自动保存</span></div>
        <div class="swb"><button class="ghost" id="btnRot180" type="button">已关闭</button></div>
      </div>
    </div>
    <div class="card cfg">
      <h2>语音播报</h2>
      <div class="swrow">
        <div class="swl"><b>定时播报</b><span>总开关：关闭后不会按时间自动播报</span></div>
        <div class="swb"><button class="ghost" id="btnVoiceOn" type="button">已开启</button></div>
      </div>
      <label for="voiceVol">播报音量（0~100%）<span id="voiceVolVal" class="vnum">80%</span></label>
      <input id="voiceVol" type="range" min="0" max="100" step="1" value="80">
      <label for="voiceTimes">定时播报时间（24 小时制 HH:MM，逗号分隔，最多 6 个）</label>
      <input id="voiceTimes" autocomplete="off" placeholder="07:30,12:00,18:30">
      <div class="hint">到点后自动播报：先播放「叮咚」提示音，然后播报 日期、星期、天气状况、温度（例如：叮咚 → 今天是12月25日 星期五 → 天气晴 → 温度12度）。天气数据取「天气配置」中的城市；未配置或获取失败时只播报日期，并提示暂时无法获取天气数据。设备需已联网并完成 NTP 对时。</div>
      <div class="actions">
        <button class="btn" id="btnSaveDisp" type="button">保存</button>
        <button class="ghost" id="btnVoiceTest" type="button">试听播报</button>
      </div>
      <div class="msg" id="msgDisp"></div>
      <div class="hint">「保存」保存夜晚定时开关/时间段、定时播报开关、音量、播报时间等除亮度以外的所有设置；亮度拖动进度条即可实时生效并自动保存。</div>
    </div>
  </section>

  <!-- ==================== 页面 4: 设备管理 ==================== -->
  <section class="page" id="page-devices">
    <div class="card cfg">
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
    <div class="card cfg">
      <h2>默认界面与超时返回</h2>
      <div class="row">
        <div>
          <label for="defPage">默认界面（第几屏）</label>
          <select id="defPage">
            <option value="0">第 1 屏 · 总览</option>
            <option value="1">第 2 屏 · 电池组</option>
            <option value="2">第 3 屏 · 天气</option>
            <option value="3">第 4 屏 · 万年历</option>
          </select>
        </div>
        <div>
          <label for="idleMin">其它界面超时返回（无操作时间）</label>
          <select id="idleMin">
            <option value="0">关闭（不自动返回）</option>
            <option value="1">1 分钟</option>
            <option value="2">2 分钟</option>
            <option value="3">3 分钟</option>
            <option value="4">4 分钟</option>
            <option value="5">5 分钟</option>
            <option value="6">6 分钟</option>
            <option value="7">7 分钟</option>
            <option value="8">8 分钟</option>
            <option value="9">9 分钟</option>
            <option value="10">10 分钟</option>
          </select>
        </div>
      </div>
      <div class="actions">
        <button class="btn" id="btnSaveUi" type="button">保存</button>
      </div>
      <div class="msg" id="msgUi"></div>
      <div class="hint">在非默认界面且超过设定时间没有任何触摸操作时，屏幕自动返回默认界面；触摸翻页/点击后重新计时。1~10 分钟可调。</div>
    </div>
  </section>

  <!-- ==================== 页面: 系统升级 ==================== -->
  <section class="page" id="page-sys">
    <div class="card cfg">
      <h2>系统信息 <span id="sysBrief"></span></h2>
      <div id="sysInfo" class="sysgrid"><div class="hint">读取中…</div></div>
    </div>
    <div class="card cfg">
      <h2>在线自动升级 <span>每 6 小时自动检测一次</span></h2>
      <div class="kv"><span>当前固件版本</span><b id="otaFw">-</b></div>
      <div class="kv"><span>升级源（GitHub）</span><b id="otaRepo">-</b></div>
      <div class="kv"><span>上次检测时间</span><b id="otaLast">-</b></div>
      <div class="kv"><span>远端最新版本</span><b id="otaAvail">-</b></div>
      <div class="kv"><span>当前状态</span><b id="otaMsg">-</b></div>
      <div class="prog"><div class="prog-bar" id="otaBar"></div></div>
      <div class="hint">设备联网后每 6 小时自动检测一次；发现新版本会自动下载到备用分区、校验并重启（升级期间请勿断电）。也可以点下方按钮立即检测并升级。</div>
      <div class="actions">
        <button class="btn" id="btnOtaCheck" type="button">手动立即检测并升级</button>
      </div>
      <label for="otaFile">本地导入固件（应用分区 .bin 文件）</label>
      <div class="row">
        <div style="flex:1"><input id="otaFile" type="file" accept=".bin"></div>
        <div style="flex:0 0 auto"><button class="ghost" id="btnOtaUpload" type="button">上传并升级</button></div>
      </div>
      <div class="msg" id="msgOta"></div>
      <div class="hint">适合设备无外网时使用：在电脑下载 <code>solar_display_jc8048w550_app.bin</code> 后从这里选择上传，写入成功后设备会自动重启。</div>
    </div>
    <div class="card cfg">
      <h2>设备操作</h2>
      <div class="actions">
        <button class="ghost" id="btnReboot" type="button">重启设备</button>
        <button class="ghost" id="btnSetup" type="button">清除 Wi-Fi 重新配网</button>
        <button class="ghost danger" id="btnFactory" type="button">恢复出厂设置</button>
      </div>
      <div class="msg" id="msgSys"></div>
      <div class="hint">「清除 Wi-Fi 重新配网」只清除 Wi-Fi 并进入配网热点；「恢复出厂设置」会清空 Wi-Fi、API Key、设备列表、天气、显示语音与默认界面等全部配置，重启后进入配网热点 XIYUAN-GFZN。</div>
    </div>
  </section>

  <div class="hint" style="margin:10px 0 30px">首次配网：保存 Wi-Fi 后设备自动重启并连接路由器，屏幕会显示设备 IP；用同一 Wi-Fi 下的手机或电脑访问该 IP，完成 API Key 填写与设备绑定后屏幕即显示看板。三部分配置都完整后设备自动重启并连接路由器，屏幕顶部显示 OK 与设备 IP；同一 Wi-Fi 下访问 http://设备IP/ 可继续查看数据或修改配置。设备每次拉取数据时页面可能短暂卡顿 1~2 秒。若 20 秒后热点仍未消失，说明路由器连接失败，重新连接热点检查 Wi-Fi 密码即可。</div>
  </div><!-- /main -->
  </div><!-- /layout -->
</div>

<div class="overlay" id="ov"><div class="box"><h3 id="ovt"></h3><p id="ovp"></p></div></div>

<script>
var $=function(s){return document.querySelector(s)};
var cfgLoaded=false, mode='setup', wifiList=[];
var PAGES=['dash','data','wifi','api','weather','display','devices','sys'];
var stNight=false, stVoiceOn=true, stRot180=false, stWxBusy=false;

function esc(s){return String(s).replace(/[&<>"]/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]})}
function trim(s){return String(s||'').replace(/^\s+|\s+$/g,'')}
function pill(t,c){var p=$('#pill');p.textContent=t;p.className='pill '+(c||'')}
function tileHtml(k,v){return '<div class="tile"><div class="k">'+esc(k)+'</div><div class="v">'+esc(v||'--')+'</div></div>'}
function say(id,t,c){var m=document.getElementById(id);if(!m)return;m.textContent=t;m.className='msg '+(c||'')}
function post(url,body){return fetch(url,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}).then(function(r){return r.json()})}
function showOverlay(t,p){$('#ovt').textContent=t;$('#ovp').textContent=p;$('#ov').className='overlay show'}

/* ---------- 标签页切换 (hash 路由) ---------- */
function showPage(n){
  if(document.body.className.indexOf('ap')>=0&&(n==='dash'||n==='data'))n='wifi';
  if(PAGES.indexOf(n)<0)n='dash';
  for(var i=0;i<PAGES.length;i++){
    var on=(PAGES[i]===n);
    var el=document.getElementById('page-'+PAGES[i]);
    var tb=document.querySelector('.tab[data-p="'+PAGES[i]+'"]');
    if(el)el.className='page'+(on?' show':'');
    if(tb)tb.className='tab'+(on?' active':'');
  }
  if(n==='sys'&&typeof updateSys==='function')updateSys();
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
function dashHead(title,d,mid){var st=dashStat(d);return '<div class="phead"><span class="ptitle">'+esc(title)+'</span>'+(mid?'<span class="pmid">'+esc(mid)+'</span>':'')+'<span class="pstat '+st.c+'">'+esc(st.t)+'</span></div>'}
/* 电池温度: 取各单体温度 (BMS 温度探头) 最低/最高, 四舍五入到整数, 格式 温度:1℃→5℃ */
function batTempStr(m){
  var lo=null,hi=null;
  for(var k in m){
    if(!Object.prototype.hasOwnProperty.call(m,k))continue;
    if(/^(单体温度|电芯温度|celltemp)/i.test(k)){
      var s=trim(m[k]);if(s==='')continue;
      var n=Number(s);if(isNaN(n))continue;
      if(lo===null||n<lo)lo=n;
      if(hi===null||n>hi)hi=n;
    }
  }
  if(lo===null)return '温度:--';
  return '温度:'+Math.round(lo)+'℃→'+Math.round(hi)+'℃';
}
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
  var h='<div class="dpanel'+(ok?'':' off')+'">'+dashHead(title,d,batTempStr(m))+'<div class="pbody"><div class="batl">';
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
    document.body.className=(s.mode==='setup')?'ap':'';
    var needCfg=(s.mode==='sta'&&s.wifi&&(!s.apikey||!s.devcount));
    var ib=$('#ipbanner');
    if(needCfg){$('#ipv').textContent='http://'+s.ip+'/';ib.className='ipbanner show'}
    else{ib.className='ipbanner'}
    var devs=s.devs||[], okN=0, staleN=0;
    for(var i=0;i<devs.length;i++){if(devs[i].ok&&!devs[i].stale)okN++;else if(devs[i].ok&&devs[i].stale)staleN++}
    if(s.mode==='setup'){pill('配网模式','warn')}
    else if(!s.wifi){pill('Wi-Fi 未连接','err')}
    else if(needCfg){pill('待完成 API 与设备配置','warn')}
    else if(okN>0){pill('在线 '+okN+'/'+devs.length+' 台'+(staleN?' · '+staleN+' 台掉线':'')+(s.age>=0?' · '+s.age+'s 前更新':''),okN===devs.length?'ok':'warn')}
    else if(devs.length&&staleN>=devs.length){pill('全部设备掉线','err')}
    else {pill('离线','err')}
    $('#sum').textContent=devs.length?(devs.length+' 台设备 · '+okN+' 台在线'+(staleN?' · '+staleN+' 台掉线':'')):'';
    $('#wifiCur').textContent=(s.mode==='setup')?'当前：配网热点模式':(s.wifi?('当前：已连接 '+s.ssid):'当前：未连接');
    /* 已记忆的 Wi-Fi 列表 */
    var wsaved=s.wifilist||[], wbox=$('#wifiSavedBox');
    if(wbox){
      if(wsaved.length){
        var wh='';
        for(var wi=0;wi<wsaved.length;wi++){
          var wn=wsaved[wi];
          wh+='<div class="witem"><span class="wn">'+esc(wn)+(s.wifi&&wn===s.ssid?'<i class="wcur">当前</i>':'')+'</span><button type="button" class="ghost" data-wdel="'+esc(wn)+'">删除</button></div>';
        }
        $('#wifiSaved').innerHTML=wh;
        wbox.style.display='';
      }else{
        wbox.style.display='none';
      }
    }
    /* 天气状态 */
    var ws=$('#wxState');
    if(ws){
      if(!s.wkey||!s.wcity) ws.textContent='未配置';
      else if(s.wxvalid) ws.textContent='正常 · '+(s.wxtext||'')+' '+(s.wxtemp!==''&&s.wxtemp!==undefined?s.wxtemp+'°':'');
      else if(s.wxerr) ws.textContent='获取失败：'+s.wxerr;
      else ws.textContent='等待获取…';
    }
    renderDevs(s);
    renderDash(s);
    var info=(s.mode==='setup'?'当前为配网热点模式：手机连接热点 XIYUAN-GFZN 后会自动弹出配网页面（或手动访问 http://192.168.4.1/）。':('设备 IP '+s.ip+' · Wi-Fi '+s.ssid+' · 信号 '+s.rssi+' dBm'));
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
      /* 天气配置 */
      $('#wkey').value=s.wkey||'';
      $('#wcity').value=s.wcity||'';
      $('#wcname').value=s.wcname||'';
      wxSelId=s.wcity||'';
      wxSelAdm='';
      wxSelLon=s.wlon||'';
      wxSelLat=s.wlat||'';
      $('#wcityQ').value=s.wcname||'';
      $('#whost').value=(s.whost&&s.whost!=='devapi.qweather.com')?s.whost:'';
      wxPickedText();
      /* 显示及语音 */
      $('#bright').value=clampPct(s.bright,100);
      $('#nightBright').value=clampPct(s.nightbright,25);
      $('#voiceVol').value=clampPct(s.voicevol,80);
      syncRangeLabels();
      $('#nightFrom').value=s.nightfrom||'22:00';
      $('#nightTo').value=s.nightto||'06:00';
      $('#voiceTimes').value=s.voicet||'';
      stNight=!!s.nighton;
      stVoiceOn=(s.voiceon!==false);
      stRot180=!!s.rot180;
      syncToggleBtns();
      fillRows(devs);
      /* 默认界面 / 超时返回 */
      $('#defPage').value=String(s.defpage||0);
      $('#idleMin').value=String(s.idlemin||0);
      setDdText(s.ssid||'');
      /* 进入配置页: 配网热点模式直接落在 Wi-Fi 配网页; 已连路由器但缺配置时落在 API / 设备页 */
      var wl=(location.hash||'').slice(1);
      if(s.mode==='setup'){showPage('wifi')}
      else if(needCfg&&(PAGES.indexOf(wl)<0||wl==='dash'||wl==='data')){showPage(s.apikey?'devices':'api')}
    }
    $('#btnProbe').disabled=(s.mode==='setup');
    if(s.mode==='setup'){
      var p=$('#probe');p.style.display='block';
      if(!p.getAttribute('data-touched')){p.textContent='配网模式下设备尚未联网：先填好 Wi-Fi、API Key 与设备 ID 并保存，重启连上路由器后再回来测试字段。'}
    }
    if(sysVisible())updateSys();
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
    var miss=(j.missing&&j.missing.length)?j.missing:[];
    if(wasSetup){
      showOverlay('Wi-Fi 已保存，设备正在重启',
        '设备正在连接路由器。请将手机连回同一 Wi-Fi（2.4GHz），稍后屏幕会显示设备 IP（http://设备IP）；用浏览器访问该 IP，即可完成 API Key 填写与设备绑定。');
    }else if(miss.length){
      showOverlay('已保存，设备正在重启','约 12 秒后本页会自动刷新，请重新访问设备 IP 继续完成：'+miss.join('、')+'。');
      setTimeout(function(){location.reload()},12000);
    }else{
      showOverlay('已保存，设备正在重启','约 12 秒后本页会自动刷新，屏幕将切换到实时看板。');
      setTimeout(function(){location.reload()},12000);
    }
  }else{
    var miss=(j.missing&&j.missing.length)?j.missing:[];
    var m=miss.length?('已保存。配置尚未完成，还需要：'+miss.join('、')+'。'):'已保存。';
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
/* 删除一组已记忆的 Wi-Fi (立即生效, 不重启) */
$('#wifiSaved').onclick=function(e){
  var t=e.target;
  while(t&&t!==this&&!t.getAttribute('data-wdel'))t=t.parentNode;
  if(!t||t===this)return;
  var ss=t.getAttribute('data-wdel');
  if(!confirm('删除已记忆的 Wi-Fi「'+ss+'」？'))return;
  t.disabled=true;
  post('/api/wifi',{del:ss}).then(function(j){
    if(!j.ok){t.disabled=false;say('msgWifi','删除失败：'+(j.error||''),'err');return}
    say('msgWifi','已删除「'+ss+'」','ok');
    loadStatus();
  }).catch(function(e){t.disabled=false;say('msgWifi','删除失败：'+e,'err')});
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

/* ---------- 天气配置 / 显示及语音 ---------- */
function clampPct(v,def){v=parseInt(v,10);if(isNaN(v))return def;if(v<0)v=0;if(v>100)v=100;return v}
function syncToggleBtns(){
  var bn=$('#btnNight'), bo=$('#btnVoiceOn');
  if(bn){bn.textContent=stNight?'已开启':'已关闭';bn.className='ghost'+(stNight?' on':'');}
  if($('#nightRow'))$('#nightRow').style.opacity=stNight?'1':'0.55';
  if(bo){bo.textContent=stVoiceOn?'已开启':'已关闭';bo.className='ghost'+(stVoiceOn?' on':'');}
  var br=$('#btnRot180');
  if(br){br.textContent=stRot180?'已开启':'已关闭';br.className='ghost'+(stRot180?' on':'');}
}
function syncRangeLabels(){
  if($('#bright'))$('#brightVal').textContent=clampPct($('#bright').value,100)+'%';
  if($('#nightBright'))$('#nightBrightVal').textContent=clampPct($('#nightBright').value,25)+'%';
  if($('#voiceVol'))$('#voiceVolVal').textContent=clampPct($('#voiceVol').value,80)+'%';
}

/* ---- 亮度进度条: 拖动即实时生效并自动保存 (节流 160ms, 不经过「保存」按钮) ---- */
var brPending=null, brTimer=null;
function pushBright(patch){
  brPending=brPending||{};
  for(var k in patch)brPending[k]=patch[k];
  if(brTimer)clearTimeout(brTimer);
  brTimer=setTimeout(function(){
    var p=brPending; brPending=null; brTimer=null; if(!p)return;
    post('/api/bright',p).then(function(j){
      if(j&&j.ok===false)say('msgDisp','亮度保存失败：'+(j.error||'未知错误'),'err');
    }).catch(function(){});
  },160);
}
$('#bright').oninput=function(){
  var v=clampPct(this.value,100);
  $('#brightVal').textContent=v+'%';
  pushBright({bright:v});
};
$('#nightBright').oninput=function(){
  var v=clampPct(this.value,25);
  $('#nightBrightVal').textContent=v+'%';
  pushBright({night_bright:v});
};
$('#voiceVol').oninput=function(){
  $('#voiceVolVal').textContent=clampPct(this.value,80)+'%';
};
$('#btnNight').onclick=function(){stNight=!stNight;syncToggleBtns()};
$('#btnVoiceOn').onclick=function(){stVoiceOn=!stVoiceOn;syncToggleBtns()};
$('#btnRot180').onclick=function(){
  var b=$('#btnRot180'); if(b.disabled)return;
  var nv=!stRot180; b.disabled=true;
  post('/api/rotate',{rot180:nv}).then(function(j){
    b.disabled=false;
    if(!j||j.ok===false){say('msgDisp','旋转设置失败：'+(j&&j.error||'未知错误'),'err');return}
    stRot180=!!j.rot180; syncToggleBtns();
    say('msgDisp',stRot180?'屏幕旋转 180° 已开启':'屏幕旋转已恢复为正常方向','ok');
  }).catch(function(e){b.disabled=false;say('msgDisp','旋转设置失败：'+e,'err')});
};

/* ---- 天气: 城市名搜索 -> 人工点选候选城市 ---- */
var WX_CANDS=[], wxSelId='', wxSelAdm='', wxSelLon='', wxSelLat='';
function wxPickedText(){
  var p=$('#wxPicked'); if(!p)return;
  if(wxSelId){
    var nm=trim($('#wcname').value)||'--';
    p.textContent='已选择城市：'+nm+(wxSelAdm?('（'+wxSelAdm+'）'):'')+'  LocationID: '+wxSelId;
    p.className='pick ok';
  }else{
    p.textContent='尚未选择城市：在上方输入城市名并点「搜索城市」，再从候选结果中点选正确的城市';
    p.className='pick';
  }
}
function renderWxCands(){
  var box=$('#wxCands'); if(!box)return;
  if(!WX_CANDS.length){box.innerHTML='';return}
  var h='';
  for(var i=0;i<WX_CANDS.length;i++){
    var c=WX_CANDS[i];
    var adm=trim((c.adm1||'')+' '+(c.adm2||''));
    h+='<button type="button" class="cand'+(c.id===wxSelId?' sel':'')+'" data-i="'+i+'"><b>'+esc(c.name)+'</b><span class="adm">'+esc(adm)+'</span><span class="lid">'+esc(c.id)+'</span></button>';
  }
  box.innerHTML=h;
}
$('#wxCands').onclick=function(e){
  var t=e.target||e.srcElement;
  while(t&&t!==this&&!(t.className&&String(t.className).indexOf('cand')>=0)){t=t.parentNode}
  if(!t||t===this||!t.getAttribute)return;
  var i=parseInt(t.getAttribute('data-i'),10);
  var c=WX_CANDS[i]; if(!c)return;
  wxSelId=c.id;
  wxSelAdm=trim((c.adm1||'')+' '+(c.adm2||''));
  wxSelLon=c.lon||'';
  wxSelLat=c.lat||'';
  $('#wcity').value=c.id;
  $('#wcname').value=c.name||'';
  renderWxCands(); wxPickedText();
  say('msgWx','已选择 '+c.name+'（LocationID '+c.id+'），点「保存天气配置」生效','ok');
};
$('#wcname').oninput=function(){wxPickedText()};
$('#btnWxSearch').onclick=function(){
  var q=trim($('#wcityQ').value);
  if(!q){say('msgWx','请先输入城市名称（如 北京）','err');return}
  var key=trim($('#wkey').value);
  if(key.length<16){say('msgWx','请先填写和风天气 API Key 再搜索城市','err');return}
  var host=trim($('#whost').value);
  var b=$('#btnWxSearch'); b.disabled=true; say('msgWx','正在搜索「'+q+'」…');
  fetch('/api/wx_search?q='+encodeURIComponent(q)+'&key='+encodeURIComponent(key)+'&host='+encodeURIComponent(host),{cache:'no-store'})
    .then(function(r){return r.json()}).then(function(j){
      b.disabled=false;
      if(!j.ok){WX_CANDS=[];renderWxCands();say('msgWx',j.error||'搜索失败','err');return}
      WX_CANDS=j.list||[]; renderWxCands();
      say('msgWx','找到 '+WX_CANDS.length+' 个匹配城市，请在下方点选正确的城市','ok');
    }).catch(function(e){b.disabled=false;say('msgWx','搜索请求失败：'+e,'err')});
};
$('#btnSaveWx').onclick=function(){
  var c={key:trim($('#wkey').value),city:trim($('#wcity').value),cname:trim($('#wcname').value),host:trim($('#whost').value),lon:wxSelLon||'',lat:wxSelLat||''};
  if(!c.key){c.city='';c.cname='';c.lon='';c.lat='';}   /* 清空 Key 表示关闭天气功能 */
  else if(!c.city){say('msgWx','请先输入城市名点「搜索城市」，再从候选结果中点选正确的城市','err');return}
  if(c.key&&c.key.length<16){say('msgWx','和风天气 API Key 格式不对','err');return}
  if(c.city&&!/^[0-9A-Za-z._-]+$/.test(c.city)){say('msgWx','城市 LocationID 格式不对，请重新搜索选择','err');return}
  if(c.cname.length>24){say('msgWx','城市名最多 24 个字符','err');return}
  var b=$('#btnSaveWx'); b.disabled=true; say('msgWx','保存中…');
  post('/api/weather',c).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgWx',j.error||'保存失败','err');return}
    afterSaved(j,'msgWx');
    if(c.key&&c.city){say('msgWx','已保存，正在获取天气数据…','ok');setTimeout(loadStatus,2500)}
  }).catch(function(e){b.disabled=false;say('msgWx','保存失败：'+e,'err')});
};
/* 「保存」: 保存除亮度以外的所有值 (亮度已由进度条自动保存) */
$('#btnSaveDisp').onclick=function(){
  var c={night_on:stNight, night_from:trim($('#nightFrom').value)||'22:00', night_to:trim($('#nightTo').value)||'06:00',
         voice_on:stVoiceOn, voice_vol:clampPct($('#voiceVol').value,80), voice_times:trim($('#voiceTimes').value)};
  if(c.voice_vol<0||c.voice_vol>100){say('msgDisp','音量应在 0~100 之间','err');return}
  if(c.voice_times){
    var parts=c.voice_times.replace(/，/g,',').replace(/[;\s]+/g,',').split(',');
    var seen={},n=0;
    for(var i=0;i<parts.length;i++){
      var p=trim(parts[i]); if(!p)continue;
      if(!/^([01]?\d|2[0-3]):[0-5]\d$/.test(p)){say('msgDisp','播报时间格式不对：'+p+'（应为 HH:MM，如 07:30）','err');return}
      if(!seen[p]){seen[p]=1;n++}
    }
    if(n>6){say('msgDisp','定时播报时间最多 6 个','err');return}
  }
  var b=$('#btnSaveDisp'); b.disabled=true; say('msgDisp','保存中…');
  post('/api/display',c).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgDisp',j.error||'保存失败','err');return}
    afterSaved(j,'msgDisp');
    setTimeout(loadStatus,500);
  }).catch(function(e){b.disabled=false;say('msgDisp','保存失败：'+e,'err')});
};
$('#btnVoiceTest').onclick=function(){
  var b=$('#btnVoiceTest'); b.disabled=true; say('msgDisp','正在播报（试听）…');
  post('/api/voice/test',{}).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgDisp',j.error||'播报失败','err');return}
    say('msgDisp','已开始播报：叮咚 → 日期 → 星期 → 天气 → 温度','ok');
  }).catch(function(e){b.disabled=false;say('msgDisp','播报请求失败：'+e,'err')});
};

/* ---------- 默认界面 / 超时返回 保存 ---------- */
$('#btnSaveUi').onclick=function(){
  var c={default_page:parseInt($('#defPage').value,10)||0,idle_min:parseInt($('#idleMin').value,10)||0};
  var b=$('#btnSaveUi'); b.disabled=true; say('msgUi','保存中…');
  post('/api/uicfg',c).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgUi',j.error||'保存失败','err');return}
    var names=['总览','电池组','天气','万年历'];
    say('msgUi','已保存：默认界面「'+(names[j.default_page]||'总览')+'」，超时返回 '+(j.idle_min?j.idle_min+' 分钟':'关闭'),'ok');
  }).catch(function(e){b.disabled=false;say('msgUi','保存失败：'+e,'err')});
};

/* ---------- 系统信息 / 在线升级 / 设备操作 ---------- */
var otaDoneShown=false;
function sysVisible(){var el=document.getElementById('page-sys');return !!(el&&el.className.indexOf('show')>=0)}
function fmtSize(b){
  b=Number(b)||0;
  if(b>=1048576)return (b/1048576).toFixed(2)+' MB';
  if(b>=1024)return (b/1024).toFixed(1)+' KB';
  return b+' B';
}
function fmtUptime(sec){
  sec=Number(sec)||0;
  var d=Math.floor(sec/86400),h=Math.floor(sec%86400/3600),m=Math.floor(sec%3600/60),s=sec%60;
  return (d?d+' 天 ':'')+String(h).padStart(2,'0')+':'+String(m).padStart(2,'0')+':'+String(s).padStart(2,'0');
}
function setText(id,t){var e=document.getElementById(id);if(e)e.textContent=t}
function updateSys(){
  if(!sysVisible())return;
  fetch('/api/sysinfo',{cache:'no-store'}).then(function(r){return r.json()}).then(renderSys).catch(function(){});
}
function renderSys(s){
  if(!s||!s.fw)return;
  var items=[
    ['固件版本',s.fw],['编译时间',s.built],
    ['主控芯片',(s.chip||'-')+' × '+(s.cores||'-')+' 核 @ '+(s.cpu_mhz||'-')+' MHz'],
    ['Flash',fmtSize(s.flash_size)+' @ '+(s.flash_mhz||'-')+' MHz'],
    ['PSRAM',fmtSize(s.psram_size)+'（空闲 '+fmtSize(s.psram_free)+'）'],
    ['内部内存',fmtSize(s.heap_free)+' 空闲 / '+fmtSize(s.heap_total)+'（最低 '+fmtSize(s.heap_min)+'）'],
    ['程序占用',fmtSize(s.sketch_size)+'（还可写 '+fmtSize(s.sketch_free)+'）'],
    ['分区',(s.part||'-')+' '+fmtSize(s.part_size)+(s.nextpart?(' → 备用 '+s.nextpart):'')],
    ['Wi-Fi / IP',s.ip?(s.ip+' · '+s.rssi+' dBm'):'未连接'],
    ['MAC',s.mac||'-'],['SDK',s.sdk||'-'],
    ['设备电池',(s.bat_pct>=0?(s.bat_pct+'% · '+(s.bat_mv/1000).toFixed(2)+'V'+(s.bat_chg?' · 充电中':'')):'未检测')],
    ['运行时间',fmtUptime(s.uptime)]
  ];
  var h='';
  for(var i=0;i<items.length;i++)h+='<div class="sysitem"><div class="k">'+esc(items[i][0])+'</div><div class="v">'+esc(items[i][1])+'</div></div>';
  $('#sysInfo').innerHTML=h;
  setText('otaFw',s.fw);setText('otaRepo',s.ota_repo||'-');setText('otaLast',s.ota_last||'尚未检测');
  setText('otaAvail',s.ota_avail||'-');setText('otaMsg',s.ota_msg||'-');
  $('#otaBar').style.width=(s.ota_progress||0)+'%';
  var busy=(s.ota_state===2||s.ota_state===3);
  $('#btnOtaCheck').disabled=busy;$('#btnOtaUpload').disabled=busy;
  if(s.ota_state===4){
    if(!otaDoneShown){otaDoneShown=true;
      say('msgOta',s.ota_msg||'升级成功，设备即将重启…','ok');
      showOverlay('升级成功，设备正在重启','约 12 秒后本页自动刷新，请稍候。');
      setTimeout(function(){location.reload()},15000);
    }
  }else{otaDoneShown=false}
  if(s.ota_state===5&&!busy){say('msgOta',s.ota_msg||'升级失败','err')}
}
$('#btnOtaCheck').onclick=function(){
  if(!confirm('立即检测在线升级？发现新版本会自动下载并重启设备。'))return;
  var b=$('#btnOtaCheck');b.disabled=true;say('msgOta','正在提交检测请求…');
  post('/api/ota/check',{}).then(function(j){
    b.disabled=false;
    if(!j.ok){say('msgOta',j.error||'请求失败','err');return}
    say('msgOta','正在检测更新…','ok');setTimeout(updateSys,600);
  }).catch(function(e){b.disabled=false;say('msgOta','请求失败：'+e,'err')});
};
$('#btnOtaUpload').onclick=function(){
  var f=$('#otaFile').files[0];
  if(!f){say('msgOta','请先选择固件文件（.bin）','err');return}
  if(!/\.bin$/i.test(f.name)){say('msgOta','请选择 .bin 格式的固件文件','err');return}
  if(!confirm('上传 '+f.name+'（'+Math.round(f.size/1024)+' KB）并升级？升级过程中请勿断电。'))return;
  var fd=new FormData();fd.append('firmware',f,f.name);
  var b=$('#btnOtaUpload');b.disabled=true;say('msgOta','上传中… 0%');
  var xhr=new XMLHttpRequest();
  xhr.open('POST','/api/ota_upload');
  xhr.upload.onprogress=function(e){if(e.lengthComputable)say('msgOta','上传中… '+Math.round(e.loaded/e.total*100)+'%')};
  xhr.onload=function(){
    b.disabled=false;
    try{
      var j=JSON.parse(xhr.responseText);
      if(j.ok){say('msgOta','写入成功（'+(j.size||0)+' 字节），设备即将重启…','ok');showOverlay('本地升级成功，设备正在重启','约 12 秒后本页自动刷新，请稍候。');setTimeout(function(){location.reload()},15000);}
      else say('msgOta','升级失败：'+(j.error||'未知错误'),'err');
    }catch(e){say('msgOta','升级失败：响应异常','err')}
  };
  xhr.onerror=function(){b.disabled=false;say('msgOta','上传失败（连接中断）','err')};
  xhr.send(fd);
};
$('#btnFactory').onclick=function(){
  if(!confirm('确定恢复出厂设置？将清空 Wi-Fi、API Key、设备列表、天气、显示语音和默认界面设置，并进入配网模式。'))return;
  post('/api/factory',{}).catch(function(){}).then(function(){
    showOverlay('已恢复出厂设置','设备正在重启并进入配网热点 XIYUAN-GFZN：手机连接该热点后会自动弹出配网页面，也可访问 http://192.168.4.1/。');
  });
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
    showOverlay('已进入配网模式','请用手机连接屏幕显示的热点（XIYUAN-GFZN），连接后会自动跳转到配网页面，也可用浏览器访问 http://192.168.4.1/');
  });
};
loadStatus();setInterval(loadStatus,1500);
</script>
</body>
</html>
)HTML";
