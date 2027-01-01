/*
 * dash_ui.h — 5.0" 800x480 RGB 看板界面 (ESP32-S3 + ST7262 + GT911)
 *
 * 5 个页面 (左右滑动切换):
 *   0 总览    : 逆变一体机 + 电表
 *   1 电池组  : 最多 6 组电池 (2x2 / 3x2)
 *   2 天气    : 和风天气实况 + 未来三天
 *   3 万年历  : 月历 (含农历/节日标记) + 右侧节日倒计时
 *   4 系统信息: 固件/编译时间/芯片/Flash/PSRAM/内存/程序占用/分区/Wi-Fi/MAC/SDK/运行时间
 * 全部文字使用内嵌的微软雅黑粗体点阵字库 (ui_font.h / ui_text.h), 字号按可用空间自动放大。
 */
#ifndef DASH_UI_H
#define DASH_UI_H

#include "qr_setup.h"       // 配网网址二维码点阵 (http://192.168.4.1)
#include "ui_text.h"        // 微软雅黑点阵字库绘制
#include "calendar_data.h"  // 节日发生表 + 农历每日表 (2024~2060)

// ============================ 屏幕尺寸 ============================
static constexpr int UI_W = 800;
static constexpr int UI_H = 480;

// ============================ 颜色 (与网页 :root 变量一致) ============================
static constexpr uint16_t RGB565(uint32_t c) {
  return (uint16_t)((((c >> 19) & 0x1F) << 11) | (((c >> 10) & 0x3F) << 5) | ((c >> 3) & 0x1F));
}
static constexpr uint16_t U_BG    = RGB565(0x000000);
static constexpr uint16_t U_CARD  = RGB565(0x141a2e);
static constexpr uint16_t U_IN    = RGB565(0x0e1426);
static constexpr uint16_t U_LINE  = RGB565(0x25304d);
static constexpr uint16_t U_TEXT  = RGB565(0xe8edf7);
static constexpr uint16_t U_MUT   = RGB565(0x8b96ad);
static constexpr uint16_t U_ACC   = RGB565(0x22d3ee);
static constexpr uint16_t U_OK    = RGB565(0x34d399);
static constexpr uint16_t U_WARN  = RGB565(0xfbbf24);
static constexpr uint16_t U_ERR   = RGB565(0xf87171);
static constexpr uint16_t U_TITLE = RGB565(0x60a5fa);
static constexpr uint16_t U_RED   = RGB565(0xef4444);
static constexpr uint16_t U_YEL   = RGB565(0xfacc15);
static constexpr uint16_t U_GRN   = RGB565(0x22c55e);
static constexpr uint16_t U_OFFBD = RGB565(0x7f1d1d);
static constexpr uint16_t U_DIM   = RGB565(0x4b5568);
static constexpr uint16_t U_CLOUD = RGB565(0xcbd5e1);
static constexpr uint16_t U_WHITE = RGB565(0xffffff);
static constexpr uint16_t U_ORNG  = RGB565(0xfb923c);

// ============================ 屏幕文案 (UTF-8) ============================
static const char TXT_UI_TITLE[]    = "光伏智控 · 多设备看板";
static const char TXT_UI_INV[]      = "逆变一体机";
static const char TXT_UI_METER[]    = "电表";
static const char TXT_UI_BAT[]      = "电池";
static const char TXT_UI_ONLINE[]   = "在线";
static const char TXT_UI_OFFLINE[]  = "离线";
static const char TXT_UI_WAIT[]     = "等待拉取";
static const char TXT_UI_NOTCFG[]   = "未配置";
static const char TXT_UI_AGO[]      = "前";
static const char TXT_UI_TAI[]      = "台";
static const char TXT_UI_AGE_S[]    = "秒";
static const char TXT_UI_AGE_M[]    = "分钟";
static const char TXT_UI_AGE_H[]    = "小时";
static const char TXT_UI_AGE_D[]    = "天";
static const char TXT_UI_DEG[]      = "度";
static const char TXT_UI_CEL[]      = "℃";
static const char TXT_UI_NO_INV[]   = "未检测到逆变器设备";
static const char TXT_UI_NO_METER[] = "未检测到电表设备";
static const char TXT_UI_NO_BAT[]   = "未检测到电池设备";
static const char TXT_UI_PAGE0[]    = "总览";
static const char TXT_UI_PAGE1[]    = "电池组";
static const char TXT_UI_PAGE2[]    = "天气";
static const char TXT_UI_PAGE3[]    = "万年历";
static const char TXT_UI_PAGE4[]    = "系统信息";
static const char TXT_UI_SWIPE[]    = "左右滑动切换";
static const char TXT_UI_CHG[]      = "充电中";
static const char TXT_UI_UPDATED[]  = "更新于";

// 面板/格子标签
static const char TXT_UI_C_GEN[]      = "发电功率";
static const char TXT_UI_C_LOAD[]     = "负载功率";
static const char TXT_UI_C_INVTEMP[]  = "逆变器温度";
static const char TXT_UI_C_TODAYGEN[] = "今日发电量";
static const char TXT_UI_C_LOADPCT[]  = "输出负载";
static const char TXT_UI_C_PVTEMP[]   = "PV温度";
static const char TXT_UI_C_V1[]       = "电压1";
static const char TXT_UI_C_I1[]       = "电流1";
static const char TXT_UI_C_V2[]       = "电压2";
static const char TXT_UI_C_I2[]       = "电流2";
static const char TXT_UI_C_BATCAP[]   = "电池容量";
static const char TXT_UI_C_BATV[]     = "电池电压";
static const char TXT_UI_C_CUR[]      = "电流";
static const char TXT_UI_C_POW[]      = "功率";
static const char TXT_UI_C_VOLTAGE[]  = "电压";
static const char TXT_UI_C_CURRENT[]  = "电流";
static const char TXT_UI_C_DAYUSE[]   = "日用电量";
static const char TXT_UI_C_TOTUSE[]   = "总用电量";
static const char TXT_UI_C_BATP[]     = "电池功率";
static const char TXT_UI_C_SOC[]      = "剩余电量";

// 天气页文案
static const char TXT_WX_TITLE[]    = "天气";
static const char TXT_WX_FORECAST[] = "未来三天";
static const char TXT_WX_FORECAST5[] = "未来五天";
static const char TXT_WX_FEELS[]    = "体感";
static const char TXT_WX_HUMI[]     = "湿度";
static const char TXT_WX_WIND[]     = "风向";
static const char TXT_WX_SCALE[]    = "风力";
static const char TXT_WX_PRESS[]    = "气压";
static const char TXT_WX_TODAY[]    = "今天";
static const char TXT_WX_TOMORROW[] = "明天";
static const char TXT_WX_DAYAFTER[] = "后天";
static const char TXT_WX_UPD[]      = "更新";
static const char TXT_WX_NOCFG[]    = "天气未配置";
static const char TXT_WX_NOCFG1[]   = "请在网页端「天气配置」中填写";
static const char TXT_WX_NOCFG2[]   = "和风天气 API Key 与城市名称";
static const char TXT_WX_NODATA[]   = "暂无天气数据";
static const char TXT_WX_ERR[]      = "天气获取失败";
static const char TXT_WX_WAIT[]     = "等待更新";
static const char TXT_WX_LEVEL[]    = "级";
static const char TXT_WX_NODAYS[]   = "暂无预报数据";
static const char TXT_WX_MINUTELY[] = "分钟降水";
static const char TXT_WX_AIR[]      = "空气质量";
static const char TXT_WX_ALERT[]    = "天气预警";
static const char TXT_WX_INDICES[]  = "天气指数";
static const char TXT_WX_ASTRO[]    = "天文";
static const char TXT_WX_MACHINE[]  = "时光机";
static const char TXT_WX_YESTERDAY[]= "昨日";
static const char TXT_WX_NOWARN[]   = "当前无预警";
static const char TXT_WX_NOMIN[]    = "暂无分钟降水数据";
static const char TXT_WX_NOAIR[]    = "暂无空气质量数据";
static const char TXT_WX_NOHIST[]   = "暂无昨日实况";
static const char TXT_WX_SUNRISE[]  = "日出";
static const char TXT_WX_SUNSET[]   = "日落";
static const char TXT_WX_MOON[]     = "月相";
static const char TXT_WX_MOONRISE[] = "月出";
static const char TXT_WX_PRECIP[]   = "降水";
static const char TXT_WX_GUIDE[]    = "防御指南";
static const char TXT_WX_NODETAIL[] = "暂无详细预警内容";
static const char TXT_WX_ALERTMORE[]= "另有";
static const char TXT_WX_ALERTMORE2[]= "条预警，请前往气象平台查看";
static const char TXT_WX_PREV[]     = "上一页";
static const char TXT_WX_NEXT[]     = "下一页";

// 系统信息页文案 (与网页端「系统信息」同口径)
static const char TXT_SYS_FW[]       = "固件版本";
static const char TXT_SYS_BUILT[]    = "编译时间";
static const char TXT_SYS_CHIP[]     = "主控芯片";
static const char TXT_SYS_FLASH[]    = "Flash";
static const char TXT_SYS_PSRAM[]    = "PSRAM";
static const char TXT_SYS_HEAP[]     = "内部内存";
static const char TXT_SYS_SKETCH[]   = "程序占用";
static const char TXT_SYS_PART[]     = "分区";
static const char TXT_SYS_WIFI[]     = "Wi-Fi / IP";
static const char TXT_SYS_MAC[]      = "MAC";
static const char TXT_SYS_SDK[]      = "SDK";
static const char TXT_SYS_UPTIME[]   = "运行时间";
static const char TXT_SYS_FREE[]     = "空闲";
static const char TXT_SYS_MIN[]      = "最低";
static const char TXT_SYS_WRITABLE[] = "还可写";
static const char TXT_SYS_SPARE[]    = "备用";
static const char TXT_SYS_NOCONN[]   = "未连接";
static const char TXT_SYS_CORE[]     = "核";

// 万年历文案
static const char TXT_CAL_TITLE[]   = "万年历";
static const char TXT_CAL_FEST[]    = "节日倒计时";
static const char TXT_CAL_YEAR[]    = "年";
static const char TXT_CAL_MONTH[]   = "月";
static const char TXT_CAL_DAY[]     = "日";
static const char TXT_CAL_WEEK[]    = "日一二三四五六";
static const char TXT_CAL_LUNAR[]   = "农历";
static const char TXT_CAL_RUN[]     = "闰";
static const char TXT_CAL_DAYSFX[]  = "天";
static const char TXT_CAL_TODAY[]   = "今天";
static const char TXT_CAL_LEFT[]    = "还有";

// 升级进度遮罩文案 (OTA 检测/下载时叠加显示在屏幕中央)
static const char TXT_OTA_TITLE[]   = "系统升级";
static const char TXT_OTA_CHECK[]   = "正在检测更新";
static const char TXT_OTA_DL[]      = "正在下载新固件";
static const char TXT_OTA_OK[]      = "升级成功，即将重启";
static const char TXT_OTA_LATEST[]  = "已是最新版本";
static const char TXT_OTA_FAIL[]    = "升级失败";
static const char TXT_OTA_WAIT[]    = "请稍候…";
static const char TXT_OTA_HINT[]    = "升级期间请勿断电，完成后屏幕自动恢复";
static const char* const TXT_LUNAR_MONTH[12] = {"正","二","三","四","五","六","七","八","九","十","冬","腊"};
static const char* const TXT_LUNAR_DAY[31] = {
  "", "初一","初二","初三","初四","初五","初六","初七","初八","初九","初十",
  "十一","十二","十三","十四","十五","十六","十七","十八","十九","二十",
  "廿一","廿二","廿三","廿四","廿五","廿六","廿七","廿八","廿九","三十"
};

// 字段键名 (与 field_cn.h 映射结果 / 原始英文键一致, 供字段查找)
static const char TXT_UI_K_PVPOWER[]  = "光伏功率";
static const char TXT_UI_K_PV2POWER[] = "PV2 功率";
static const char TXT_UI_K_OUTPOWER[] = "输出有功功率";
static const char TXT_UI_K_INVTEMP[]  = "逆变器温度";
static const char TXT_UI_K_INVMODEL[] = "逆变器型号";
static const char TXT_UI_K_TODAYGEN[] = "今日发电量";
static const char TXT_UI_K_LOADPCT[]  = "输出负载率";
static const char TXT_UI_K_PVTEMP[]   = "光伏温度";
static const char TXT_UI_K_PVV[]      = "光伏电压";
static const char TXT_UI_K_PVI[]      = "光伏电流";
static const char TXT_UI_K_PV2V[]     = "PV2 电压";
static const char TXT_UI_K_PV2I[]     = "PV2 电流";
static const char TXT_UI_K_BATCAP[]   = "电池容量";
static const char TXT_UI_K_BATV[]     = "电池电压";
static const char TXT_UI_K_BATP[]     = "电池功率";
static const char TXT_UI_K_BATDIS[]   = "电池放电电流";
static const char TXT_UI_K_BATCHG[]   = "电池充电电流";
static const char TXT_UI_K_ACTIVE[]   = "有功功率";
static const char TXT_UI_K_VOLTAGE[]  = "电压";
static const char TXT_UI_K_CURRENT[]  = "电流";
static const char TXT_UI_K_TODAYUSE[] = "今日用电量";
static const char TXT_UI_K_ENERGY[]   = "电量";
static const char TXT_UI_K_SOC[]      = "电池电量";
static const char TXT_UI_K_CELL1[]    = "单体电压 1";
static const char TXT_UI_K_BATTEMP[]  = "温度";

// ============================ 界面状态 ============================
enum UiScreen : uint8_t { UI_SCR_NONE = 0, UI_SCR_SETUP, UI_SCR_CONNECT, UI_SCR_IP, UI_SCR_DASH, UI_SCR_SETTINGS };
static UiScreen gUiScreen = UI_SCR_NONE;
static uint8_t  gUiPage   = 0;
static uint32_t gUiLastActMs = 0; // 最近一次触摸/切页时间 (其它界面超时返回默认界面用)
static uint32_t gUiRenderMs  = 0; // 最近一次整屏重绘完成时刻 (loop 里合并/节流数据驱动重绘用)
static uint32_t gDbgFillUs = 0, gDbgTopUs = 0, gDbgPageUs = 0, gDbgFootUs = 0;   // 整屏重绘分段耗时 (us, 诊断用)
static int      gCalYear  = 0;   // 万年历当前显示年月; 0 = 跟随今天 (可用「今天」按钮恢复)
static int      gCalMonth = 0;
static constexpr uint8_t UI_PAGES = 5;
static bool     gWxAlertOpen = false;   // 天气预警弹框是否打开
static int      gWxAlertPage = 0;       // 预警弹框当前页码 (0 起, 内容超一页时分页显示)

// 顶栏热区 (逻辑坐标, 由 uiTopBar 绘制时更新): 双击时间手动播报语音
static int16_t  gUiBatHitX = 0, gUiBatHitY = 0, gUiBatHitW = 0, gUiBatHitH = 0;   // 仅保留诊断输出
static int16_t  gUiTimeHitX = 0, gUiTimeHitY = 0, gUiTimeHitW = 0, gUiTimeHitH = 0;

// ---- 升级进度遮罩 (由 loop 更新快照; 绘制时叠加在画面中央) ----
static bool    gOtaUiActive = false;   // 是否正在显示升级遮罩
static uint8_t gOtaUiState  = 0;       // OTA 状态 (1~6, 含义见 .ino gOtaState)
static uint8_t gOtaUiProg   = 0;       // 0~100
static String  gOtaUiText   = "";      // 详细提示文字

static bool uiBegin() {
  // 画布 = 独立的 PSRAM 离屏缓冲 (rgb565_nonswapped: 原生小端 RGB565, 与面板帧缓冲格式一致);
  // 画完由 flushCanvas() 直接交给 RGB 面板推屏, 不再整屏字节交换。
  // 不要直接把画布包裹面板帧缓冲: 面板 DMA 在后台连续扫描,
  // CPU 同时写同一块 PSRAM 会导致画面撕裂/滚动/闪跳。
  canvas.setPsram(true);
  canvas.setColorDepth(lgfx::color_depth_t::rgb565_nonswapped);
  if (!canvas.createSprite(UI_W, UI_H)) {
    Serial.println("[UI] canvas alloc failed");
    return false;
  }
  canvas.setRotation(gRot180 ? 2 : 0);     // 180° 旋转: 所有 LovyanGFX 绘制坐标由画布自动翻转 (文字见 ui_text.h)
  gUiReady  = true;
  gUiScreen = UI_SCR_NONE;
  gUiPage   = 0;
  gUiBuf    = nullptr;
  return true;
}

// ============================ 数字与字段工具 ============================
static String uiFmtNum(double n, int dec) {
  double p = pow(10.0, dec);
  double r = round(n * p) / p;
  char buf[40];
  snprintf(buf, sizeof(buf), "%.*f", dec, r);
  String s(buf);
  if (s.indexOf('.') >= 0) {
    while (s.endsWith("0")) s.remove(s.length() - 1);
    if (s.endsWith(".")) s.remove(s.length() - 1);
  }
  if (s == "-0") s = "0";
  return s;
}

static bool uiHasKey(const DeviceData& d, const char* key) {
  for (auto& kv : d.fields) if (kv.k == key) return true;
  return false;
}

static bool uiNum(const DeviceData& d, std::initializer_list<const char*> keys, double& out) {
  for (const char* key : keys) {
    for (auto& kv : d.fields) {
      if (kv.k == key) {
        if (kv.v.length() == 0) continue;
        char* endp = nullptr;
        double v = strtod(kv.v.c_str(), &endp);
        if (endp != kv.v.c_str()) { out = v; return true; }
        return false;
      }
    }
  }
  return false;
}

static String uiVal(bool live, bool has, double v, int dec, const char* unit) {
  if (!live || !has) return "-";
  return uiFmtNum(v, dec) + unit;
}

static String uiAge(int32_t sec) {
  if (sec < 0) return "";
  if (sec < 60) return String(sec) + TXT_UI_AGE_S;
  if (sec < 3600) return String(sec / 60) + TXT_UI_AGE_M;
  if (sec < 86400) return String(sec / 3600) + TXT_UI_AGE_H;
  return String(sec / 86400) + TXT_UI_AGE_D;
}

static String uiEllipsizeW(UiFontId fid, const String& s, int maxW) {
  if (uiTextW(fid, s) <= maxW) return s;
  String t = s;
  while (t.length() > 1 && uiTextW(fid, t + "..") > maxW) t.remove(t.length() - 1);
  return t + "..";
}

// ============================ 设备类型 / 状态 ============================
enum UiKind : uint8_t { UK_NONE = 0, UK_INV, UK_METER, UK_BAT };

static UiKind uiDevKind(const DeviceData& d) {
  if (uiHasKey(d, TXT_UI_K_PVPOWER) || uiHasKey(d, TXT_UI_K_INVTEMP) ||
      uiHasKey(d, TXT_UI_K_INVMODEL) || uiHasKey(d, "pvPower")) return UK_INV;
  if (uiHasKey(d, TXT_UI_K_ACTIVE) || uiHasKey(d, TXT_UI_K_TODAYUSE) ||
      uiHasKey(d, "activePower")) return UK_METER;
  if (uiHasKey(d, TXT_UI_K_SOC) || uiHasKey(d, TXT_UI_K_CELL1) ||
      uiHasKey(d, "soc")) return UK_BAT;
  return UK_NONE;
}

static void uiClassify(int& invIdx, int& meterIdx, int* batIdx, int& batN) {
  invIdx = meterIdx = -1;
  batN = 0;
  for (uint8_t i = 0; i < cfg.devCount && i < MAX_DEVICES; ++i) {
    UiKind k = uiDevKind(devData[i]);
    if (k == UK_NONE) k = (i == 0) ? UK_INV : ((i == 1) ? UK_METER : UK_BAT);
    if (k == UK_INV && invIdx < 0) invIdx = i;
    else if (k == UK_METER && meterIdx < 0) meterIdx = i;
    else if (k == UK_BAT) { if (batN < MAX_DEVICES) batIdx[batN++] = i; }
  }
}

static void uiDevStat(const DeviceData& d, String& t, uint16_t& col) {
  if (d.ok && d.stale) {
    t = String(TXT_UI_OFFLINE) + (d.dataAge >= 0 ? String(" ") + uiAge(d.dataAge) + TXT_UI_AGO : String(""));
    col = U_ERR;
  } else if (d.ok) {
    t = TXT_UI_ONLINE; col = U_OK;
  } else if (d.fields.empty()) {
    t = d.error.length() ? TXT_UI_OFFLINE : TXT_UI_WAIT;
    col = U_ERR;
  } else {
    t = TXT_UI_OFFLINE; col = U_ERR;
  }
}

// ============================ 绘图小工具 ============================
static const UiFontId FIT_38_20[] = { UF38, UF30, UF24, UF20 };
static const UiFontId FIT_30_20[] = { UF30, UF24, UF20 };
static const UiFontId FIT_24_16[] = { UF24, UF20, UF16 };
static const UiFontId FIT_76_38[] = { UF76, UF52, UF38 };
static const UiFontId FIT_52_24[] = { UF52, UF38, UF30, UF24 };

static void uiPanelFrame(int x, int y, int w, int h, bool live) {
  canvas.fillRoundRect(x, y, w, h, 12, U_CARD);
  uint16_t bd = live ? U_LINE : U_OFFBD;
  canvas.drawRoundRect(x, y, w, h, 12, bd);
  canvas.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 11, bd);
}

static void uiPanelHeader(int x, int y, int w, const String& title, const String& stat, uint16_t statCol) {
  String t = uiEllipsizeW(UF24, title, w - 130);
  uiText(UF24, U_TITLE, t, x + 16, y + 25, UA_LEFT, UV_MID);
  uint16_t sc = statCol;
  uiText(UF20, sc, stat, x + w - 16, y + 25, UA_RIGHT, UV_MID);
}

static void uiHintBox(int x, int y, int w, int h, const char* msg) {
  uiText(UF24, U_MUT, msg, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
}

// 小信息格: 标签(左) 数值(右) — 用于窄条格 (side/battery left column)
static void uiCellRow(int x, int y, int w, int h, UiFontId labFid, const char* label, const String& value,
                      bool live, const UiFontId* fit, int fitN, uint16_t labCol = U_MUT) {
  canvas.fillRoundRect(x, y, w, h, 7, U_IN);
  canvas.drawRoundRect(x, y, w, h, 7, U_LINE);
  uiText(labFid, labCol, label, x + 10, y + h / 2, UA_LEFT, UV_MID);
  int lw = uiTextW(labFid, label);
  int vmax = w - 10 - (lw + 10) - 8;
  UiFontId vf = uiFitFont(value, vmax, h - 8, fit, fitN);
  String vs = value;
  if (uiTextW(vf, vs) > vmax) vs = uiEllipsizeW(vf, vs, vmax);
  uiText(vf, live ? U_TEXT : U_MUT, vs, x + w - 10, y + h / 2, UA_RIGHT, UV_MID);
}

// 小信息格: 标签在上, 数值在下 (宽格)
// fitRef 非空时: 按 fitRef 字符串 (如 "0000.0W") 选择字号, 保证该格始终为该宽度预留空间
static void uiCellCol(int x, int y, int w, int h, const char* label, const String& value, bool live,
                      const UiFontId* fit, int fitN, UiAlign ha = UA_LEFT, const char* fitRef = nullptr,
                      bool vMid = false) {
  canvas.fillRoundRect(x, y, w, h, 7, U_IN);
  canvas.drawRoundRect(x, y, w, h, 7, U_LINE);
  int lx = (ha == UA_CENTER) ? x + w / 2 : x + 9;
  uiText(UF16, U_MUT, uiEllipsizeW(UF16, label, w - 14), lx, y + 15, ha, UV_MID);
  int maxW = w - 16;
  UiFontId vf = fitRef ? uiFitFont(String(fitRef), maxW, h - 22, fit, fitN)
                       : uiFitFont(value, maxW, h - 22, fit, fitN);
  String vs = value;
  if (uiTextW(vf, vs) > maxW) vs = uiEllipsizeW(vf, vs, maxW);
  int vx = (ha == UA_CENTER) ? x + w / 2 : x + 9;
  if (vMid) uiText(vf, live ? U_TEXT : U_MUT, vs, vx, y + 26 + (h - 26) / 2, ha, UV_MID);   // 数值区垂直居中
  else      uiText(vf, live ? U_TEXT : U_MUT, vs, vx, y + h - 5, ha, UV_BOT);
}

// 大号电量格: 剩余电量/电池容量 大字 + 三档配色 (<=30 红, <=60 黄, 其余绿)
// 排版以最宽的 "100%" 为基准: 数字用能放下的最大字号 (UF100 优先), 百分号用更小字号贴在数字右下角;
// 整体居中, 保证不超出卡片边框、不压上方标签文字 (如 85.5% -> 大字 "85" + 小字 ".5" + 更小 "%")。
static void uiCellBigPct(int x, int y, int w, int h, const char* label, bool live, bool hasPct, double pct,
                         const UiFontId* fit, int fitN, UiFontId labFid = UF20) {
  (void)fit; (void)fitN;
  canvas.fillRoundRect(x, y, w, h, 9, U_IN);
  canvas.drawRoundRect(x, y, w, h, 9, U_LINE);
  String full; uint16_t col;
  if (!live)           { full = "--"; col = U_MUT; }
  else if (!hasPct)    { full = "-";  col = U_TEXT; }
  else {
    full = uiFmtNum(pct, 2) + "%";
    col = (pct <= 30) ? U_RED : ((pct <= 60) ? U_YEL : U_GRN);
  }
  int labH = (int)UI_FONTS[labFid].px + 8;
  uiText(labFid, U_MUT, label, x + w / 2, y + 6 + labH / 2, UA_CENTER, UV_MID);
  int availW = w - 10;                    // 左右各留 5px, 不贴边框
  int topY   = y + labH + 4;              // 标签下方 4px 起
  int availH = h - labH - 4 - 6;          // 底部留 6px
  if (availH < 8) availH = 8;
  int cy = topY + availH / 2;

  // 拆分: 整数 / 小数(含小数点) / 百分号
  String mainPart = full, frac = "", pctMark = "";
  int pctPos = full.lastIndexOf('%');
  if (pctPos >= 0) {
    pctMark = "%";
    mainPart = full.substring(0, pctPos);
    int dot = mainPart.indexOf('.');
    if (dot >= 0) {
      frac = mainPart.substring(dot);
      mainPart = mainPart.substring(0, dot);
    }
  }

  // 数字字号从大到小尝试; 小数与百分号用较小字号, 底部对齐数字基线 (落在数字右下角)
  static const UiFontId BIG_F[6]  = { UF100, UF88, UF76, UF52, UF38, UF30 };
  static const UiFontId FRAC_F[4] = { UF38, UF30, UF24, UF20 };
  static const UiFontId PCT_F[3]  = { UF24, UF20, UF16 };

  for (int i = 0; i < 6; ++i) {
    const UiFontDef& bd = UI_FONTS[BIG_F[i]];
    int digitH = (int)bd.px * 78 / 100;                // 数字字形实际高度 (约 0.78 倍字号)
    if (digitH + 4 > availH) continue;                // 高度放不下 -> 换小字号
    int mw = uiTextW(BIG_F[i], mainPart);
    if (mw > availW) continue;
    int fw = 0, pw = 0;
    UiFontId ff = UF24, pf = UF16;
    bool ok = true;
    if (frac.length()) {
      ok = false;
      for (int j = 0; j < 4; ++j) {
        int t = uiTextW(FRAC_F[j], frac);
        if (mw + t + (pctMark.length() ? uiTextW(PCT_F[2], pctMark) : 0) <= availW) {
          ff = FRAC_F[j]; fw = t; ok = true; break;
        }
      }
      if (!ok) continue;
    }
    if (pctMark.length()) {
      ok = false;
      for (int j = 0; j < 3; ++j) {
        int t = uiTextW(PCT_F[j], pctMark);
        if (mw + fw + t <= availW) { pf = PCT_F[j]; pw = t; ok = true; break; }
      }
      if (!ok) continue;
    }
    // 排版: 整体水平居中; 数字垂直居中于可用区域
    int totalW = mw + fw + pw;
    int startX = x + w / 2 - totalW / 2;
    int bigPx = (int)bd.px;
    uiText(BIG_F[i], col, mainPart, startX, cy, UA_LEFT, UV_MID);
    int baseY = cy - bigPx / 2 + (int)bd.asc;          // 数字基线
    if (frac.length()) {
      const UiFontDef& fd = UI_FONTS[ff];
      uiText(ff, col, frac, startX + mw, baseY + (int)fd.px - (int)fd.asc, UA_LEFT, UV_BOT);   // 小数底对齐数字基线
    }
    if (pctMark.length()) {
      const UiFontDef& pd = UI_FONTS[pf];
      uiText(pf, col, pctMark, startX + mw + fw, baseY + (int)pd.px - (int)pd.asc, UA_LEFT, UV_BOT);   // 百分号在数字右下角
    }
    return;
  }
  // 空间太小 (如 6 组电池的紧凑模式): 整串用 FIT_52_24 自适应
  static const UiFontId FIT_FALLBACK[4] = { UF52, UF38, UF30, UF24 };
  UiFontId f = uiFitFont(full, availW, availH, FIT_FALLBACK, 4);
  String vs = full;
  if (uiTextW(f, vs) > availW) vs = uiEllipsizeW(f, vs, availW);
  uiText(f, col, vs, x + w / 2, cy, UA_CENTER, UV_MID);
}

// 在线统计 (顶栏胶囊显示依据): live = ok 且未过期台数, tot = 已配置台数
// 顶栏每次绘制都会记录 gUiTopLive/gUiTopTot, 供 loop 判断是否需要重绘
static int gUiTopLive = -1, gUiTopTot = -1;
static void uiOnlineStats(int& live, int& tot) {
  live = 0; tot = 0;
  for (uint8_t i = 0; i < cfg.devCount && i < MAX_DEVICES; ++i) {
    tot++;
    if (devData[i].ok && !devData[i].stale) live++;
  }
}

// 顶部状态栏: 左侧显示 日期 / 星期 / 时间 (按空间自适应字号), 右侧状态胶囊 (在线台数/更新时间 等)
static void uiTopBar(const char* overrideStat, uint16_t overrideCol) {
  canvas.fillRect(0, 0, UI_W, 52, U_BG);
  gUiBatHitW = 0; gUiTimeHitW = 0;          // 热区随本次绘制重建

  // ---- 右侧状态胶囊 (先算宽度, 用于左区可用空间) ----
  String s; uint16_t col;
  if (overrideStat) {
    s = overrideStat; col = overrideCol;
  } else if (gMode == MODE_SETUP) {
    s = TXT_SETUP_TITLE; col = U_WARN;
  } else if (WiFi.status() != WL_CONNECTED) {
    s = TXT_CONNECTING; col = U_WARN;
  } else {
    int liveN = 0, totN = 0;
    uiOnlineStats(liveN, totN);
    gUiTopLive = liveN; gUiTopTot = totN;
    if (liveN > 0) {
      s = String(TXT_UI_ONLINE) + " " + String(liveN) + "/" + String(totN) + " " + TXT_UI_TAI;
      col = U_OK;
    } else {
      s = TXT_UI_OFFLINE; col = U_ERR;
    }
  }
  int tw = uiTextW(UF20, s);
  int pw = tw + 30, ph = 34;
  int py = (52 - ph) / 2;

  // ---- 最右侧: 设备自身锂电池 (IO10 采样) — 百分比直接显示在电池图标内, 充电时左侧显示闪电 ----
  // 电量/充电状态变化由 loop 触发整页重绘; 电池胶囊比状态胶囊略小、贴近右边缘
  const int batBodyW = 50, batBodyH = 21;
  const int batPh = 30, batPy = (52 - batPh) / 2;
  int batW = 0, bpx = UI_W - 8;
  if (gBatOk) {
    batW = 7 + batBodyW + 3 + 7;                            // 内边距 + 电池体 + 正极 + 内边距
    bpx = UI_W - 8 - batW;
  }
  int px = gBatOk ? (bpx - 6 - pw) : (UI_W - 22 - pw);        // 在线状态胶囊在电池左侧
  canvas.fillRoundRect(px, py, pw, ph, 17, U_CARD);
  canvas.drawRoundRect(px, py, pw, ph, 17, col);
  uiText(UF20, col, s, px + pw / 2, py + ph / 2, UA_CENTER, UV_MID);

  if (gBatOk) {
    canvas.fillRoundRect(bpx, batPy, batW, batPh, 15, U_CARD);
    canvas.drawRoundRect(bpx, batPy, batW, batPh, 15, U_LINE);
    int cx = bpx + 7, iy = 52 / 2;
    uint16_t bcol = (gBatPct <= 20) ? U_ERR : ((gBatPct <= 40) ? U_WARN : U_OK);
    int by = iy - batBodyH / 2;
    canvas.drawRoundRect(cx, by, batBodyW, batBodyH, 4, U_MUT);
    canvas.fillRect(cx + batBodyW + 1, iy - 4, 3, 8, U_MUT);   // 正极帽
    int fillW = (batBodyW - 4) * gBatPct / 100;
    if (fillW > 0) canvas.fillRoundRect(cx + 2, by + 2, fillW, batBodyH - 4, 2, bcol);
    String ps = String(gBatPct);            // 不再显示 % 符号
    if (gBatChg) {
      // 充电闪电画在电池体内部左侧; 电量数字右移让位
      uint16_t boltCol = (gBatPct > 20 && gBatPct <= 40) ? U_IN : U_WARN;
      int bcx = cx + 8;
      canvas.fillTriangle(bcx + 4, iy - 6, bcx - 1, iy + 1, bcx + 3, iy + 1, boltCol);
      canvas.fillTriangle(bcx + 1, iy + 6, bcx + 6, iy - 1, bcx + 2, iy - 1, boltCol);
      uiText(UF16, (gBatPct >= 60) ? U_IN : U_TEXT, ps, cx + 32, iy, UA_CENTER, UV_MID);
    } else {
      uiText(UF16, (gBatPct >= 60) ? U_IN : U_TEXT, ps, cx + batBodyW / 2, iy, UA_CENTER, UV_MID);
    }
    // 电池胶囊热区 (外扩 4px 方便手指双击)
    gUiBatHitX = (int16_t)(bpx - 4); gUiBatHitY = (int16_t)(batPy - 4);
    gUiBatHitW = (int16_t)(batW + 8); gUiBatHitH = (int16_t)(batPh + 8);
  }

  // ---- 左侧: 日期 星期 时间 (取消原标题) ----
  String parts[3]; uint16_t cols[3]; int n = 0;
  time_t tnow = time(nullptr);
  if (tnow > 1700000000) {
    struct tm tv = {};
    localtime_r(&tnow, &tv);
    char b[24];
    snprintf(b, sizeof(b), "%04d年%d月%d日", tv.tm_year + 1900, tv.tm_mon + 1, tv.tm_mday);
    parts[n] = b; cols[n++] = U_TEXT;
    static const char* WK[7] = { "星期日", "星期一", "星期二", "星期三", "星期四", "星期五", "星期六" };
    parts[n] = WK[tv.tm_wday % 7]; cols[n++] = U_ACC;
    snprintf(b, sizeof(b), "%02d:%02d", tv.tm_hour, tv.tm_min);
    parts[n] = b; cols[n++] = U_TEXT;
  } else {
    parts[n] = "等待网络对时"; cols[n++] = U_MUT;
  }
  // 按可用宽度分割空间: 尽量用大字号, 放不下依次缩小
  int availW = px - 8 - 18;
  static const UiFontId TF[3] = { UF30, UF24, UF20 };
  UiFontId tf = UF20;
  for (int k = 0; k < 3; ++k) {
    int gap = (TF[k] == UF30) ? 14 : ((TF[k] == UF24) ? 10 : 8);
    int total = 0;
    for (int i = 0; i < n; ++i) total += uiTextW(TF[k], parts[i]) + (i ? gap : 0);
    if (total <= availW) { tf = TF[k]; break; }
  }
  int gap = (tf == UF30) ? 14 : ((tf == UF24) ? 10 : 8);
  // 日期/星期靠左排列; 时间居中显示在「星期右缘」与「状态胶囊左缘」之间
  int x = 18;
  int lastW = uiTextW(tf, parts[n - 1]);
  if (n > 1) {
    for (int i = 0; i < n - 1; ++i) {
      int wpart = uiTextW(tf, parts[i]);
      if (x + wpart > px - 8) break;
      uiText(tf, cols[i], parts[i], x, 26, UA_LEFT, UV_MID);
      x += wpart + gap;
    }
    int back = x - gap;               // 星期右缘
    int rightLim = px - 6;            // 状态胶囊左缘 (留 6px 间距)
    int cx = (back + rightLim) / 2;   // 时间居中位置
    if (cx - lastW / 2 >= back + gap / 2 && cx + lastW / 2 <= rightLim) {
      uiText(tf, cols[n - 1], parts[n - 1], cx, 26, UA_CENTER, UV_MID);
      gUiTimeHitX = (int16_t)(cx - lastW / 2 - 10); gUiTimeHitW = (int16_t)(lastW + 20);
    } else if (x + lastW <= px - 8) {
      uiText(tf, cols[n - 1], parts[n - 1], x, 26, UA_LEFT, UV_MID);
      gUiTimeHitX = (int16_t)(x - 8); gUiTimeHitW = (int16_t)(lastW + 16);
    }
  } else {
    if (x + lastW <= px - 8) {
      uiText(tf, cols[0], parts[0], x, 26, UA_LEFT, UV_MID);
      gUiTimeHitX = (int16_t)(x - 8); gUiTimeHitW = (int16_t)(lastW + 16);
    }
  }
  if (gUiTimeHitW > 0) { gUiTimeHitY = 4; gUiTimeHitH = 44; }
  canvas.fillRect(0, 52, UI_W, 1, U_LINE);
}

// 顶栏点击热区: 2=时间 (双击播报语音), 0=其它 (电池双击旋转已取消, 屏幕方向改在设置界面调整)
static int uiTopTapZone(int x, int y) {
  if (gUiTimeHitW > 0 && x >= gUiTimeHitX && x < gUiTimeHitX + gUiTimeHitW &&
      y >= gUiTimeHitY && y < gUiTimeHitY + gUiTimeHitH) return 2;
  return 0;
}

// ============================ 第 0 页: 总览 (逆变一体机 + 电表) ============================
static void uiDrawInvPanel(int x, int y, int w, int h, int idx) {
  if (idx < 0) {
    uiPanelFrame(x, y, w, h, true);
    uiPanelHeader(x, y, w, TXT_UI_INV, TXT_UI_NOTCFG, U_WARN);
    uiHintBox(x, y + 46, w, h - 58, TXT_UI_NO_INV);
    return;
  }
  const DeviceData& d = devData[idx];
  bool live = d.ok && !d.stale;
  uiPanelFrame(x, y, w, h, live);
  String st; uint16_t stc;
  uiDevStat(d, st, stc);
  uiPanelHeader(x, y, w, TXT_UI_INV, st, stc);

  int bodyX = x + 14, bodyY = y + 48, bodyW = w - 28, bodyH = h - 48 - 12;
  int sideW = 216, gap = 8;              // 右栏加宽: 电量数字用 UF100 也能容纳 100% 不超框
  int gridW = bodyW - sideW - gap;
  const int cols = 2, rows = 5, gGap = 6;
  int cw = (gridW - (cols - 1) * gGap) / cols;
  int ch = (bodyH - (rows - 1) * gGap) / rows;

  double pv1 = 0, pv2 = 0, outP = 0, invT = 0, genKwh = 0, loadPct = 0, pvT = 0;
  double pvV = 0, pvI = 0, pv2V = 0, pv2I = 0;
  bool h1   = uiNum(d, {TXT_UI_K_PVPOWER, "pvPower"}, pv1);
  bool h2   = uiNum(d, {TXT_UI_K_PV2POWER, "pv2Power"}, pv2);
  bool hgen = h1 || h2;
  double gen = (h1 ? pv1 : 0) + (h2 ? pv2 : 0);
  bool hout = uiNum(d, {TXT_UI_K_OUTPOWER, "outputActivePower"}, outP);
  bool hT   = uiNum(d, {TXT_UI_K_INVTEMP, "inverterTemp"}, invT);
  bool hE   = uiNum(d, {TXT_UI_K_TODAYGEN, "todayGenKWh"}, genKwh);
  bool hL   = uiNum(d, {TXT_UI_K_LOADPCT, "outputLoadPercent"}, loadPct);
  bool hpT  = uiNum(d, {TXT_UI_K_PVTEMP, "pvTemp"}, pvT);
  bool hpV  = uiNum(d, {TXT_UI_K_PVV, "pvVoltage"}, pvV);
  bool hpI  = uiNum(d, {TXT_UI_K_PVI, "pvCurrent"}, pvI);
  bool hp2V = uiNum(d, {TXT_UI_K_PV2V, "pv2Voltage"}, pv2V);
  bool hp2I = uiNum(d, {TXT_UI_K_PV2I, "pv2Current"}, pv2I);

  struct Item { const char* label; String val; };
  Item items[10] = {
    {TXT_UI_C_GEN,      uiVal(live, hgen, gen, 1, "W")},
    {TXT_UI_C_LOAD,     uiVal(live, hout, outP, 1, "W")},
    {TXT_UI_C_TODAYGEN, uiVal(live, hE, genKwh, 2, TXT_UI_DEG)},
    {TXT_UI_C_INVTEMP,  uiVal(live, hT, invT, 0, TXT_UI_CEL)},
    {TXT_UI_C_LOADPCT,  uiVal(live, hL, loadPct, 2, "%")},
    {TXT_UI_C_PVTEMP,   uiVal(live, hpT, pvT, 0, TXT_UI_CEL)},
    {TXT_UI_C_V1,       uiVal(live, hpV, pvV, 1, "V")},
    {TXT_UI_C_I1,       uiVal(live, hpI, pvI, 2, "A")},
    {TXT_UI_C_V2,       uiVal(live, hp2V, pv2V, 1, "V")},
    {TXT_UI_C_I2,       uiVal(live, hp2I, pv2I, 2, "A")},
  };
  for (int i = 0; i < 10; ++i) {
    int r = i / cols, c = i % cols;
    uiCellCol(bodyX + c * (cw + gGap), bodyY + r * (ch + gGap), cw, ch,
              items[i].label, items[i].val, live, FIT_24_16, 3);
  }

  // 右侧栏: 电池容量 (超大号数字) + 电池电压 / 电流 / 功率
  int sx = bodyX + gridW + gap;
  double cap = 0, bv = 0, bPower = 0, dis = 0, chg = 0;
  bool hcap = uiNum(d, {TXT_UI_K_BATCAP, "batteryCapacity"}, cap);
  bool hbv  = uiNum(d, {TXT_UI_K_BATV, "batteryVoltage"}, bv);
  bool hbp  = uiNum(d, {TXT_UI_K_BATP, "batteryPower"}, bPower);
  bool hdis = uiNum(d, {TXT_UI_K_BATDIS, "batteryDischargeCurrent"}, dis);
  bool hchg = uiNum(d, {TXT_UI_K_BATCHG, "batteryChargeCurrent"}, chg);
  double cur = 0; bool hcur = false;
  if (hdis && dis > 0)      { cur = dis; hcur = true; }
  else if (hchg && chg > 0) { cur = chg; hcur = true; }
  else if (hdis)            { cur = dis; hcur = true; }
  else if (hchg)            { cur = chg; hcur = true; }

  int bigH = 150;
  uiCellBigPct(sx, bodyY, sideW, bigH, TXT_UI_C_BATCAP, live, hcap, cap, FIT_76_38, 3, UF20);
  int sh = (bodyH - bigH - 3 * 7) / 3;
  int sy = bodyY + bigH + 7;
  uiCellRow(sx, sy,            sideW, sh, UF16, TXT_UI_C_BATV, uiVal(live, hbv, bv, 1, "V"), live, FIT_24_16, 3);
  uiCellRow(sx, sy + sh + 7,   sideW, sh, UF16, TXT_UI_C_CUR,  uiVal(live, hcur, cur, 2, "A"), live, FIT_24_16, 3);
  uiCellRow(sx, sy + 2 * (sh + 7), sideW, sh, UF16, TXT_UI_C_POW, uiVal(live, hbp, bPower, 1, "W"), live, FIT_24_16, 3);
}

static void uiDrawMeterPanel(int x, int y, int w, int h, int idx) {
  if (idx < 0) {
    uiPanelFrame(x, y, w, h, true);
    uiPanelHeader(x, y, w, TXT_UI_METER, TXT_UI_NOTCFG, U_WARN);
    uiHintBox(x, y + 46, w, h - 58, TXT_UI_NO_METER);
    return;
  }
  const DeviceData& d = devData[idx];
  bool live = d.ok && !d.stale;
  uiPanelFrame(x, y, w, h, live);
  String st; uint16_t stc;
  uiDevStat(d, st, stc);
  uiPanelHeader(x, y, w, TXT_UI_METER, st, stc);

  int bodyX = x + 14, bodyY = y + 48, bodyW = w - 28, bodyH = h - 48 - 12;
  int gGap = 8;
  int ch = (bodyH - 3 * gGap) / 4;
  double vol = 0, cur = 0, dayE = 0, totE = 0;
  bool hv = uiNum(d, {TXT_UI_K_VOLTAGE, "voltage"}, vol);
  bool hc = uiNum(d, {TXT_UI_K_CURRENT, "current"}, cur);
  bool hd = uiNum(d, {TXT_UI_K_TODAYUSE, "todayConsumption"}, dayE);
  bool ht = uiNum(d, {TXT_UI_K_ENERGY, "energy"}, totE);

  uiCellCol(bodyX, bodyY,                 bodyW, ch, TXT_UI_C_VOLTAGE, uiVal(live, hv, vol, 1, "V"), live, FIT_30_20, 3);
  uiCellCol(bodyX, bodyY + (ch + gGap),   bodyW, ch, TXT_UI_C_CURRENT, uiVal(live, hc, cur, 2, "A"), live, FIT_30_20, 3);
  uiCellCol(bodyX, bodyY + 2 * (ch + gGap), bodyW, ch, TXT_UI_C_DAYUSE, uiVal(live, hd, dayE, 2, TXT_UI_DEG), live, FIT_30_20, 3);
  uiCellCol(bodyX, bodyY + 3 * (ch + gGap), bodyW, ch, TXT_UI_C_TOTUSE, uiVal(live, ht, totE, 2, TXT_UI_DEG), live, FIT_30_20, 3);
}

static void uiDrawOverviewPage() {
  int invIdx = -1, meterIdx = -1, batIdx[MAX_DEVICES], batN = 0;
  uiClassify(invIdx, meterIdx, batIdx, batN);
  uiDrawInvPanel(10, 60, 560, 372, invIdx);
  uiDrawMeterPanel(578, 60, 212, 372, meterIdx);
}

// ============================ 第 1 页: 电池组 ============================
// 电池温度: 取全部单体温度 (BMS 各温度探头) 的最低/最高值, 四舍五入到整数
static bool uiBatTempRange(const DeviceData& d, int& tmin, int& tmax) {
  bool has = false;
  double lo = 0, hi = 0;
  for (const auto& kv : d.fields) {
    const PStr& k = kv.k;
    bool isCell = k.startsWith("单体温度") || k.startsWith("电芯温度") ||
                  k.startsWith("cellTemp") || k.startsWith("celltemp");
    if (!isCell || !kv.v.length()) continue;
    char* endp = nullptr;
    double v = strtod(kv.v.c_str(), &endp);
    if (endp == kv.v.c_str()) continue;
    if (!has) { lo = hi = v; has = true; }
    else { if (v < lo) lo = v; if (v > hi) hi = v; }
  }
  if (!has) return false;
  tmin = (int)lroundf((float)lo);
  tmax = (int)lroundf((float)hi);
  return true;
}

static void uiDrawBatPanel(int x, int y, int w, int h, int idx, int batNo, bool compact) {
  const DeviceData& d = devData[idx];
  bool live = d.ok && !d.stale;
  uiPanelFrame(x, y, w, h, live);
  String st; uint16_t stc;
  uiDevStat(d, st, stc);
  String title = cfg.devName[idx].length() ? cfg.devName[idx] : (String(TXT_UI_BAT) + String(batNo));

  // 标题栏: 左 名称 / 中 电池温度 (最低℃→最高℃) / 右 在线状态 (中间温度让位, 左右按可用宽度自动降号/省略)
  int tlo = 0, thi = 0;
  bool hasT = uiBatTempRange(d, tlo, thi);
  String temp = String(TXT_UI_K_BATTEMP) + ":";
  if (hasT) temp += String(tlo) + "℃→" + String(thi) + "℃";
  else      temp += "--";
  UiFontId tf = UF20;
  int tw = uiTextW(tf, temp);
  int side = w / 2 - 8 - tw / 2 - 16;
  if (side < 56) { tf = UF16; tw = uiTextW(tf, temp); side = w / 2 - 8 - tw / 2 - 16; }
  if (side < 40) side = 40;
  UiFontId titleF = (uiTextW(UF24, title) <= side) ? UF24 : UF20;
  String tt = uiEllipsizeW(titleF, title, side);
  UiFontId statF = (uiTextW(UF20, st) <= side) ? UF20 : UF16;
  String stt = uiEllipsizeW(statF, st, side);
  uiText(titleF, U_TITLE, tt, x + 16, y + 25, UA_LEFT, UV_MID);
  uiText(tf, (hasT && live) ? U_ACC : U_MUT, temp, x + w / 2, y + 25, UA_CENTER, UV_MID);
  uiText(statF, stc, stt, x + w - 16, y + 25, UA_RIGHT, UV_MID);

  int bodyX = x + 14, bodyY = y + 48, bodyW = w - 28, bodyH = h - 48 - 10;
  double bv = 0, bp = 0, soc = 0;
  bool hbv = uiNum(d, {TXT_UI_K_BATV, "batteryVoltage"}, bv);
  bool hbp = uiNum(d, {TXT_UI_K_BATP, "batteryPower"}, bp);
  bool hs  = uiNum(d, {TXT_UI_K_SOC, "soc"}, soc);

  if (compact) {
    uiCellBigPct(bodyX, bodyY, bodyW, bodyH, TXT_UI_C_SOC, live, hs, soc, FIT_76_38, 3, UF16);
    return;
  }
  // 左侧: 电池电压 / 电池功率 — 按 7 位字符 "0000.0W" 预留宽度 (最大数字位数 + 小数 + 单位)
  int leftW = 132, gap = 8;              // 右栏加宽: 剩余电量用 UF100 也能容纳 100% 不超框
  int bigW = bodyW - leftW - gap;
  int lh = (bodyH - 6) / 2;
  uiCellCol(bodyX, bodyY, leftW, lh, TXT_UI_C_BATV, uiVal(live, hbv, bv, 1, "V"), live, FIT_24_16, 3, UA_LEFT, "0000.0W");
  uiCellCol(bodyX, bodyY + lh + 6, leftW, bodyH - lh - 6, TXT_UI_C_BATP, uiVal(live, hbp, bp, 1, "W"), live, FIT_24_16, 3, UA_LEFT, "0000.0W");
  uiCellBigPct(bodyX + leftW + gap, bodyY, bigW, bodyH, TXT_UI_C_SOC, live, hs, soc, FIT_76_38, 3, UF20);
}

static void uiDrawBatteryPage() {
  int invIdx = -1, meterIdx = -1, batIdx[MAX_DEVICES], batN = 0;
  uiClassify(invIdx, meterIdx, batIdx, batN);
  if (batN == 0) {
    uiPanelFrame(10, 60, UI_W - 20, 372, true);
    uiPanelHeader(10, 60, UI_W - 20, TXT_UI_PAGE1, TXT_UI_NOTCFG, U_WARN);
    uiHintBox(10, 106, UI_W - 20, 314, TXT_UI_NO_BAT);
    return;
  }
  bool compact = (batN > 4);
  int gapX = 10;
  int gapY = compact ? 8 : 10;
  int rows = compact ? 3 : 2;
  int pw = (UI_W - 20 - gapX) / 2;
  int ph = (372 - gapY * (rows - 1)) / rows;
  for (int b = 0; b < batN && b < 6; ++b) {
    int c = b % 2, r = b / 2;
    int x = 10 + c * (pw + gapX);
    int y = 60 + r * (ph + gapY);
    uiDrawBatPanel(x, y, pw, ph, batIdx[b], b, compact);
  }
}

// ============================ 第 2 页: 天气 ============================
// 简易天气图标 (cx,cy 中心, sz 直径)
static void uiDrawWeatherIcon(int cx, int cy, int sz, int ic) {
  int r = sz / 2;
  bool sun   = (ic == 100 || ic == 150);
  bool partly = (ic == 101 || ic == 102 || ic == 103 || ic == 151 || ic == 152 || ic == 153);
  bool rain  = (ic >= 300 && ic < 400);
  bool snow  = (ic >= 400 && ic < 500);
  bool fog   = (ic >= 500 && ic < 600);
  bool thunder = (ic == 302 || ic == 303 || ic == 304);

  if (sun || partly) {
    int sx = partly ? cx - r / 3 : cx, sy = partly ? cy - r / 3 : cy;
    int sr = partly ? r * 3 / 5 : r * 3 / 5;
    // 光芒
    for (int i = 0; i < 8; ++i) {
      float a = i * 0.785398f;
      int x1 = sx + (int)(cosf(a) * (sr + 4)), y1 = sy + (int)(sinf(a) * (sr + 4));
      int x2 = sx + (int)(cosf(a) * (sr + 12)), y2 = sy + (int)(sinf(a) * (sr + 12));
      canvas.drawLine(x1, y1, x2, y2, U_WARN);
      canvas.drawLine(x1 + 1, y1, x2 + 1, y2, U_WARN);
    }
    canvas.fillCircle(sx, sy, sr, U_WARN);
  }
  if (sun) return;

  // 云
  int by = cy + (partly ? r / 5 : 0);
  uint16_t cc = (rain || snow || fog) ? U_CLOUD : U_CLOUD;
  canvas.fillCircle(cx - r * 42 / 100, by, r * 34 / 100, cc);
  canvas.fillCircle(cx + r * 6 / 100,  by - r * 22 / 100, r * 44 / 100, cc);
  canvas.fillCircle(cx + r * 46 / 100, by + r * 4 / 100, r * 30 / 100, cc);
  canvas.fillRoundRect(cx - r * 62 / 100, by - r * 6 / 100, r * 132 / 100, r * 48 / 100, r * 20 / 100, cc);

  if (rain) {
    uint16_t rc = thunder ? U_WARN : U_ACC;
    for (int i = 0; i < 3; ++i) {
      int dx = cx - r / 2 + i * r / 2;
      canvas.drawLine(dx, cy + r * 48 / 100, dx - r / 10, cy + r * 78 / 100, rc);
      canvas.drawLine(dx + 1, cy + r * 48 / 100, dx - r / 10 + 1, cy + r * 78 / 100, rc);
      canvas.drawLine(dx + 2, cy + r * 48 / 100, dx - r / 10 + 2, cy + r * 78 / 100, rc);
    }
    if (thunder) {
      canvas.fillTriangle(cx - 4, cy + r * 10 / 100, cx + 8, cy + r * 10 / 100, cx - 2, cy + r * 46 / 100, U_WARN);
      canvas.fillTriangle(cx - 2, cy + r * 46 / 100, cx + 6, cy + r * 30 / 100, cx - 8, cy + r * 60 / 100, U_WARN);
    }
  }
  if (snow) {
    for (int i = 0; i < 3; ++i) {
      int dx = cx - r / 2 + i * r / 2;
      canvas.fillCircle(dx, cy + r * 58 / 100, 4, U_WHITE);
    }
  }
  if (fog) {
    for (int i = 0; i < 3; ++i)
      canvas.fillRoundRect(cx - r * 60 / 100, cy + r * 30 / 100 + i * 10, r * (110 - i * 22) / 100, 4, 2, U_MUT);
  }
}

// 天气页小格子: 标签(左上, UF16) + 数值(下方自适应字号, 居中)
static void uiMiniCell(int x, int y, int w, int h, const char* label, const String& value, uint16_t valCol, bool live) {
  canvas.fillRoundRect(x, y, w, h, 7, U_IN);
  canvas.drawRoundRect(x, y, w, h, 7, U_LINE);
  uiText(UF16, U_MUT, label, x + w / 2, y + 6, UA_CENTER, UV_TOP);
  const UiFontId FIT_MINI[2] = { UF20, UF16 };
  UiFontId vf = uiFitFont(value, w - 16, h - 22, FIT_MINI, 2);
  String vs = value;
  if (uiTextW(vf, vs) > w - 16) vs = uiEllipsizeW(vf, vs, w - 16);
  uiText(vf, live ? valCol : U_MUT, vs, x + w / 2, y + 16 + (h - 16) / 2, UA_CENTER, UV_MID);
}

static uint16_t uiAqiColor(const String& s) {
  if (!s.length()) return U_MUT;
  int v = s.toInt();
  if (v <= 50)  return U_GRN;
  if (v <= 100) return U_YEL;
  if (v <= 150) return U_ORNG;
  return U_ERR;
}
static uint16_t uiAlertColor(const String& c) {
  if (c == "red")    return U_ERR;
  if (c == "orange") return U_ORNG;
  if (c == "amber")  return U_ORNG;
  if (c == "yellow") return U_YEL;
  if (c == "blue")   return U_ACC;
  if (c == "green")  return U_GRN;
  if (c == "gray")   return U_MUT;
  if (c == "purple") return RGB565(0xa855f7);
  if (c == "white" || c == "black") return U_TEXT;
  return U_WARN;
}

// ============================ 天气预警弹框 ============================
// 天气页布局常量 (绘制与点击命中共用)
static constexpr int WX_LX = 10,  WX_LW = 272;
static constexpr int WX_MX = 290, WX_MW = 246;
static constexpr int WX_RX = 544, WX_RW = 246;
static constexpr int WX_ALERT_X = WX_MX, WX_ALERT_Y = 362, WX_ALERT_W = WX_MW, WX_ALERT_H = 83;

static constexpr int WXP_MAX_LINES = 160;
static constexpr int WXP_PAD_L = 26, WXP_PAD_R = 26;
static constexpr int WXP_BODY_TOP = 58;                                  // 标题栏(46)+间距
static constexpr int WXP_PAD_BOT = 16;
static constexpr int WXP_MAX_BOX_W = 720;
static constexpr int WXP_MAX_BOX_H = 380;                                // 顶栏与底栏之间可用高度 (不遮挡底部页码)
static constexpr int WXP_MAX_BODY_H = WXP_MAX_BOX_H - WXP_BODY_TOP - WXP_PAD_BOT;
static constexpr int WXP_WRAP_W = 640;
static constexpr int WXP_CLOSE_S = 34;
static constexpr int WXP_FOOT_H = 46;                                    // 多页时底部翻页栏高度 (间隔8 + 按钮32 + 底边6)
static constexpr int WXP_BTN_W = 88, WXP_BTN_H = 32, WXP_BTN_GAP = 8;
static constexpr int WXP_MAX_PAGES = 24;

struct WxPopLine {
  PStr     text;        // 行文本 (PSRAM 字符串)
  UiFontId font;
  uint16_t color;
  int16_t  y;        // 相对正文顶部
  int16_t  h;        // 行高 (含行间距)
  uint8_t  divider;  // 1 = 分隔线
};
// 行缓存 160 行约 4.5KB: 懒分配到 PSRAM (纯 CPU 访问, 无 DMA), 不再常驻内部 RAM
static WxPopLine* gWxPopLines = nullptr;
static WxPopLine* wxPopLines() {
  if (!gWxPopLines) {
    void* mem = PStr::allocRaw(sizeof(WxPopLine) * WXP_MAX_LINES);
    if (mem) gWxPopLines = new (mem) WxPopLine[WXP_MAX_LINES];
  }
  return gWxPopLines;
}
static int  gWxPopN = 0;
static int  gWxPopContentH = 0;
static int  gWxPopMaxW = 0;
static bool gWxPopOverflow = false;

struct WxPopLayout {
  int boxX = 0, boxY = 0, boxW = 0, boxH = 0;
  int textX = 0, bodyY = 0, textW = 0, bodyH = 0;
  int contentH = 0;
  int closeX = 0, closeY = 0, closeS = WXP_CLOSE_S;
  bool pager = false;
  int pages = 1;
  int btnY = 0, prevX = 0, nextX = 0;
};
// 分页信息: 第 p 页包含行 [start, end), 页内顶部对应的内容 y 坐标 baseY
static int gWxPageStart[WXP_MAX_PAGES];
static int gWxPageEnd[WXP_MAX_PAGES];
static int gWxPageBaseY[WXP_MAX_PAGES];
static int gWxPageCount = 0;

static void wxPopPushLine(const String& s, UiFontId fid, uint16_t col, int lh, int gap, bool divider = false) {
  if (gap > 0) gWxPopContentH += gap;
  if (gWxPopN < WXP_MAX_LINES) {
    if (!wxPopLines()) return;
    WxPopLine& L = gWxPopLines[gWxPopN++];
    L.text = s;
    L.font = fid;
    L.color = col;
    L.y = (int16_t)gWxPopContentH;
    L.h = (int16_t)lh;
    L.divider = divider ? 1 : 0;
    if (!divider) {
      int w = uiTextW(fid, s);
      if (w > gWxPopMaxW) gWxPopMaxW = w;
    }
  } else {
    gWxPopOverflow = true;
  }
  gWxPopContentH += lh;
}

static int wxCpAdvance(UiFontId fid, uint16_t cp, const char* st, size_t n) {
  if (cp >= 0x2E80) return (int)UI_FONTS[fid].px;
  char buf[5] = {0};
  for (size_t i = 0; i < n && i < 4; ++i) buf[i] = st[i];
  return uiTextW(fid, buf);
}

// 预警正文自动换行 (支持 \n 分段); 超出宽度的行用 .. 收尾
static void wxPopWrap(const String& s, UiFontId fid, uint16_t col, int maxW, int lh, int gapFirst) {
  String line;
  int lineW = 0;
  bool first = true;
  const char* p = s.c_str();
  while (*p) {
    const char* st = p;
    uint16_t cp = uiNextCp(p);
    size_t n = (size_t)(p - st);
    if (cp == '\r') continue;
    if (cp == '\n') {
      if (line.length()) {
        wxPopPushLine(uiEllipsizeW(fid, line, maxW), fid, col, lh, first ? gapFirst : 0);
        first = false;
        line = "";
        lineW = 0;
      }
      continue;
    }
    int cw = wxCpAdvance(fid, cp, st, n);
    if (line.length() && lineW + cw > maxW) {
      wxPopPushLine(uiEllipsizeW(fid, line, maxW), fid, col, lh, first ? gapFirst : 0);
      first = false;
      line = "";
      lineW = 0;
    }
    char buf[5] = {0};
    for (size_t i = 0; i < n && i < 4; ++i) buf[i] = st[i];
    line += buf;
    lineW += cw;
  }
  if (line.length()) wxPopPushLine(uiEllipsizeW(fid, line, maxW), fid, col, lh, first ? gapFirst : 0);
}

static void wxPopClear() {
  if (gWxPopLines) for (int i = 0; i < gWxPopN; ++i) gWxPopLines[i].text = "";
  gWxPopN = 0;
  gWxPopContentH = 0;
  gWxPopMaxW = 0;
  gWxPopOverflow = false;
  gWxPageCount = 0;
}

// 把当前预警内容排成行 (标题/发布信息/描述/防御指南), 供绘制与触摸命中复用
static void wxPopBuild(int maxW) {
  wxPopClear();
  const WeatherData& wx = wxView;
  const UiFontId bodyF = UF20;
  const int bodyLH = (int)UI_FONTS[bodyF].px + 6;
  int n = wx.alertN > WX_ALERT_MAX ? WX_ALERT_MAX : (int)wx.alertN;
  for (int i = 0; i < n; ++i) {
    const WxAlertInfo& a = wx.alerts[i];
    if (i > 0) wxPopPushLine("", UF16, U_LINE, 1, 14, true);
    uint16_t ac = uiAlertColor(a.color);
    String title = a.title.length() ? a.title : String(TXT_WX_ALERT);
    wxPopPushLine(uiEllipsizeW(UF24, title, maxW), UF24, ac, 30, i > 0 ? 2 : 0);
    String meta;
    if (a.sender.length()) meta = a.sender;
    if (a.issued.length()) {
      if (meta.length()) meta += "  ";
      meta += a.issued;
    }
    if (meta.length()) meta += " 发布";
    if (meta.length()) wxPopPushLine(uiEllipsizeW(UF20, meta, maxW), UF20, U_MUT, 26, 0);
    bool hasBody = false;
    if (a.desc.length()) {
      wxPopWrap(a.desc, bodyF, U_TEXT, maxW, bodyLH, 4);
      hasBody = true;
    }
    if (a.instr.length()) {
      wxPopPushLine(TXT_WX_GUIDE, bodyF, U_ACC, bodyLH, hasBody ? 10 : 6);
      wxPopWrap(a.instr, bodyF, U_TEXT, maxW, bodyLH, 0);
      hasBody = true;
    }
    if (!hasBody) wxPopPushLine(TXT_WX_NODETAIL, bodyF, U_MUT, bodyLH, 4);
  }
  if (wx.alertCount > wx.alertN) {
    String more = String(TXT_WX_ALERTMORE) + String((int)(wx.alertCount - wx.alertN)) + TXT_WX_ALERTMORE2;
    wxPopPushLine(uiEllipsizeW(UF16, more, maxW), UF16, U_MUT, 22, 12);
  }
  if (gWxPopOverflow && gWxPopN > 0) {
    WxPopLine& L = gWxPopLines[gWxPopN - 1];
    L.text = "……";
    L.font = UF16;
    L.color = U_MUT;
    L.divider = 0;
    gWxPopContentH = L.y + L.h;
  }
}

// 根据内容多少计算弹框大小 (内容少则框小, 内容多则框大); 超过一页高度时分页, 底部显示 上一页/下一页
static void wxPopLayout(WxPopLayout& L) {
  wxPopBuild(WXP_WRAP_W);
  int contentH = gWxPopContentH;
  int maxW = gWxPopMaxW;
  int n = gWxPopN;
  bool pager = false;
  int pageMaxH = contentH;

  if (contentH > WXP_MAX_BODY_H && n > 0) {
    int pageCap = WXP_MAX_BODY_H - WXP_FOOT_H;          // 每页正文最大高度
    int i = 0;
    pageMaxH = 0;
    while (i < n && gWxPageCount < WXP_MAX_PAGES) {
      int baseY = (int)gWxPopLines[i].y;
      int j = i, lastY = baseY;
      while (j < n && (int)gWxPopLines[j].y + (int)gWxPopLines[j].h - baseY <= pageCap) {
        lastY = (int)gWxPopLines[j].y + (int)gWxPopLines[j].h;
        ++j;
      }
      if (j == i) { j = i + 1; lastY = (int)gWxPopLines[i].y + (int)gWxPopLines[i].h; }   // 单行超高兜底
      gWxPageStart[gWxPageCount] = i;
      gWxPageEnd[gWxPageCount] = j;
      gWxPageBaseY[gWxPageCount] = baseY;
      int ph = lastY - baseY;
      if (ph > pageMaxH) pageMaxH = ph;
      ++gWxPageCount;
      i = j;
    }
    if (gWxPageCount == 0) {
      gWxPageCount = 1;
      gWxPageStart[0] = 0; gWxPageEnd[0] = n; gWxPageBaseY[0] = 0;
      pageMaxH = contentH;
    }
    pager = (gWxPageCount > 1);
  } else {
    gWxPageCount = 1;
    gWxPageStart[0] = 0;
    gWxPageEnd[0] = n;
    gWxPageBaseY[0] = 0;
    pageMaxH = contentH;
  }

  int visibleH = pager ? pageMaxH : contentH;
  if (visibleH < 44) visibleH = 44;
  int boxW = maxW + WXP_PAD_L + WXP_PAD_R;
  if (boxW < 320) boxW = 320;
  if (boxW > WXP_MAX_BOX_W) boxW = WXP_MAX_BOX_W;
  int boxH = WXP_BODY_TOP + visibleH + (pager ? WXP_FOOT_H : WXP_PAD_BOT);
  if (boxH < 130) boxH = 130;
  if (boxH > WXP_MAX_BOX_H) boxH = WXP_MAX_BOX_H;
  L.boxW = boxW; L.boxH = boxH;
  L.boxX = (UI_W - boxW) / 2;
  L.boxY = 52 + (404 - boxH) / 2;
  L.textX = L.boxX + WXP_PAD_L;
  L.bodyY = L.boxY + WXP_BODY_TOP;
  L.textW = boxW - WXP_PAD_L - WXP_PAD_R;
  L.bodyH = visibleH;
  L.contentH = contentH;
  L.pager = pager;
  L.pages = gWxPageCount;
  L.btnY = L.bodyY + visibleH + 8;
  L.nextX = L.boxX + boxW - 16 - WXP_BTN_W;
  L.prevX = L.nextX - WXP_BTN_GAP - WXP_BTN_W;
  L.closeS = WXP_CLOSE_S;
  L.closeX = L.boxX + boxW - 12 - WXP_CLOSE_S;
  L.closeY = L.boxY + 6;
}

static void uiRender();
static bool uiWxPopupOpen() {
  return gWxAlertOpen && gUiPage == 2 && wxView.valid && wxView.alertN > 0;
}
static bool uiWxPopupCloseHit(int px, int py) {
  if (!uiWxPopupOpen()) return false;
  WxPopLayout L; wxPopLayout(L);
  return px >= L.closeX - 4 && px <= L.closeX + WXP_CLOSE_S + 4 &&
         py >= L.closeY - 4 && py <= L.closeY + WXP_CLOSE_S + 4;
}
static bool uiWxPopupContains(int px, int py) {
  if (!uiWxPopupOpen()) return false;
  WxPopLayout L; wxPopLayout(L);
  return px >= L.boxX && px <= L.boxX + L.boxW && py >= L.boxY && py <= L.boxY + L.boxH;
}
// 翻页按钮点击命中 (仅多页时有效; 首/末页按钮置灰, 点击不关闭弹框)
static bool uiWxPopupPrevHit(int px, int py) {
  if (!uiWxPopupOpen()) return false;
  WxPopLayout L; wxPopLayout(L);
  if (!L.pager) return false;
  return px >= L.prevX - 4 && px <= L.prevX + WXP_BTN_W + 4 &&
         py >= L.btnY - 4 && py <= L.btnY + WXP_BTN_H + 4;
}
static bool uiWxPopupNextHit(int px, int py) {
  if (!uiWxPopupOpen()) return false;
  WxPopLayout L; wxPopLayout(L);
  if (!L.pager) return false;
  return px >= L.nextX - 4 && px <= L.nextX + WXP_BTN_W + 4 &&
         py >= L.btnY - 4 && py <= L.btnY + WXP_BTN_H + 4;
}
static void uiWxPopupPrevPage() {
  if (!uiWxPopupOpen()) return;
  WxPopLayout L; wxPopLayout(L);
  if (gWxAlertPage <= 0) return;
  if (gWxAlertPage >= L.pages) gWxAlertPage = L.pages - 1;
  gWxAlertPage--;
  gUiLastActMs = millis();
  uiRender();
}
static void uiWxPopupNextPage() {
  if (!uiWxPopupOpen()) return;
  WxPopLayout L; wxPopLayout(L);
  if (gWxAlertPage + 1 >= L.pages) return;
  gWxAlertPage++;
  gUiLastActMs = millis();
  uiRender();
}
static void uiWxPopupOpenEvent() {
  if (!gUiReady || gUiScreen != UI_SCR_DASH || gUiPage != 2 || gOtaUiActive) return;
  if (!wxView.valid || wxView.alertN == 0 || !wxView.alertTitle.length()) return;
  if (gWxAlertOpen) return;
  gUiLastActMs = millis();
  gWxAlertOpen = true;
  gWxAlertPage = 0;
  uiRender();
}
static void uiWxPopupClose() {
  if (!gWxAlertOpen) return;
  gWxAlertOpen = false;
  gWxAlertPage = 0;
  wxPopClear();
  gUiLastActMs = millis();
  uiRender();
}
// 天气预警面板点击命中 (仅当前有预警时可点开弹框)
static bool uiWxAlertPanelHit(int px, int py) {
  if (gUiScreen != UI_SCR_DASH || gUiPage != 2 || gOtaUiActive) return false;
  if (!wxView.valid || wxView.alertN == 0 || !wxView.alertTitle.length()) return false;
  return px >= WX_ALERT_X && px <= WX_ALERT_X + WX_ALERT_W &&
         py >= WX_ALERT_Y && py <= WX_ALERT_Y + WX_ALERT_H;
}

static void uiDrawWeatherPage() {
  const WeatherData& wx = wxView;

  // ---------- 数据无效 (未配置 / 等待 / 获取失败): 整块提示 ----------
  if (!wx.valid) {
    int x = 10, y = 60, w = 780, h = 385;
    uiPanelFrame(x, y, w, h, true);
    String city = cfg.wCityName.length() ? cfg.wCityName : String("--");
    int cityW = min(uiTextW(UF30, city), 400);
    uiText(UF30, U_TEXT, uiEllipsizeW(UF30, city, 400), x + 24, y + 34, UA_LEFT, UV_MID);
    uiText(UF20, U_MUT, TXT_WX_TITLE, x + 24 + cityW + 12, y + 38, UA_LEFT, UV_MID);
    uiDrawWeatherIcon(x + w / 2 - 150, y + 162, 108, 101);
    uiText(UF76, U_DIM, "--°", x + w / 2 - 82, y + 160, UA_LEFT, UV_MID);
    bool notCfg = (wx.error.indexOf("未配置") >= 0);
    if (notCfg) {
      String line1 = cfg.wKey.length() ? String("等待获取天气数据") : String(TXT_WX_NOCFG);
      uiText(UF30, U_WARN, line1, x + w / 2, y + 280, UA_CENTER, UV_MID);
      if (!cfg.wKey.length()) {
        uiText(UF20, U_MUT, TXT_WX_NOCFG1, x + w / 2, y + 318, UA_CENTER, UV_MID);
        uiText(UF20, U_MUT, TXT_WX_NOCFG2, x + w / 2, y + 348, UA_CENTER, UV_MID);
      }
    } else {
      uiText(UF30, U_ERR, TXT_WX_ERR, x + w / 2, y + 276, UA_CENTER, UV_MID);
      uiTextWrap(UF20, U_MUT, wx.error.length() ? wx.error : String(TXT_WX_NODATA), x + w / 2, y + 312, w - 140, 8);
    }
    return;
  }

  // ================= 布局 (800x480, 顶栏 52, 底栏 456) =================
  // 左列 x 10..282 (实况整列拉到底) | 中列 x 290..536 (分钟降水/天气指数/天气预警) | 右列 x 544..790 (未来五天)
  const int LX = WX_LX, LW = WX_LW;
  const int MX = WX_MX, MW = WX_MW;
  const int RX = WX_RX, RW = WX_RW;

  // ---------- 左列: 实况 (整列拉到底, 重新排版, 不压字) ----------
  {
    int x = LX, y = 60, w = LW, h = 385;
    uiPanelFrame(x, y, w, h, true);
    String city = cfg.wCityName.length() ? cfg.wCityName : String("--");
    int cityW = min(uiTextW(UF30, city), 160);
    uiText(UF30, U_TEXT, uiEllipsizeW(UF30, city, 160), x + 18, y + 30, UA_LEFT, UV_MID);
    uiText(UF20, U_MUT, TXT_WX_TITLE, x + 18 + cityW + 10, y + 33, UA_LEFT, UV_MID);

    // 图标 + 大号温度
    uiDrawWeatherIcon(x + 70, y + 114, 100, wx.icon.toInt());
    String tempS = (wx.temp.length() ? wx.temp : String("--")) + "°";
    static const UiFontId FIT_T[3] = { UF76, UF52, UF38 };
    UiFontId tf = uiFitFont(tempS, 128, 92, FIT_T, 3);
    uiText(tf, U_TEXT, tempS, x + 138, y + 112, UA_LEFT, UV_MID);

    // 天气状况 + 体感
    String txt = wx.text.length() ? wx.text : String("--");
    UiFontId wf = uiFitFont(txt, w - 130, 40, FIT_30_20, 3);
    uiText(wf, U_ACC, uiEllipsizeW(wf, txt, w - 130), x + 18, y + 190, UA_LEFT, UV_MID);
    if (wx.feels.length()) {
      String fs = String(TXT_WX_FEELS) + " " + wx.feels + "°";
      uiText(UF20, U_MUT, fs, x + w - 16, y + 193, UA_RIGHT, UV_MID);
    }

    // 湿度 / 风向 / 风力 / 气压 (2x2 小格, 大格子)
    int gx = 10, gy = 10;
    int cw = (w - 36 - gx) / 2, ch = 64;
    int ox = x + 18, oy = y + 224;
    String humi = wx.humidity.length() ? (wx.humidity + "%") : String("-");
    String wdir = wx.windDir.length() ? wx.windDir : String("-");
    String wsc  = wx.windScale.length() ? (wx.windScale + TXT_WX_LEVEL) : String("-");
    String pres = wx.pressure.length() ? (wx.pressure + "hPa") : String("-");
    uiMiniCell(ox,          oy,          cw, ch, TXT_WX_HUMI, humi, U_TEXT, true);
    uiMiniCell(ox + cw + gx, oy,         cw, ch, TXT_WX_WIND, wdir, U_TEXT, true);
    uiMiniCell(ox,          oy + ch + gy, cw, ch, TXT_WX_SCALE, wsc, U_TEXT, true);
    uiMiniCell(ox + cw + gx, oy + ch + gy, cw, ch, TXT_WX_PRESS, pres, U_TEXT, true);
  }

  // ---------- 中列: 分钟降水 ----------
  {
    int x = MX, y = 60, w = MW, h = 136;
    uiPanelFrame(x, y, w, h, true);
    uiText(UF20, U_TITLE, TXT_WX_MINUTELY, x + w / 2, y + 21, UA_CENTER, UV_MID);
    String ms = wx.minSummary.length() ? wx.minSummary : String(TXT_WX_NOMIN);
    uiText(UF16, wx.minSummary.length() ? U_TEXT : U_MUT, uiEllipsizeW(UF16, ms, w - 28), x + 14, y + 46, UA_LEFT, UV_MID);
    // 12 根柱状条 (每根 5 分钟, 共 1 小时), 高度按最大值归一
    int n = wx.minN > 12 ? 12 : (int)wx.minN;
    int areaX = x + 13, areaW = w - 26, baseY = y + 118, maxH = 54;
    uint16_t mx = 0;
    for (int i = 0; i < n; ++i) if (wx.minP[i] > mx) mx = wx.minP[i];
    int bw = 12, bg = (areaW - 12 * bw) / 11;
    if (bg < 2) bg = 2;
    for (int i = 0; i < 12; ++i) {
      int bx = areaX + i * (bw + bg);
      uint16_t v = (i < n) ? wx.minP[i] : 0;
      if (n > 0 && mx > 0 && v > 0) {
        int bh = (int)((uint32_t)v * maxH / mx);
        if (bh < 4) bh = 4;
        canvas.fillRoundRect(bx, baseY - bh, bw, bh, 2, U_ACC);
      } else {
        canvas.fillRoundRect(bx, baseY - 2, bw, 2, 1, U_DIM);
      }
    }
  }

  // ---------- 中列: 天气指数 (原空气质量位置, 3 行宽松显示) ----------
  {
    int x = MX, y = 204, w = MW, h = 150;
    uiPanelFrame(x, y, w, h, true);
    uiText(UF20, U_TITLE, TXT_WX_INDICES, x + w / 2, y + 22, UA_CENTER, UV_MID);
    if (wx.idxN == 0) {
      uiText(UF20, U_MUT, TXT_WX_NODATA, x + w / 2, y + 82, UA_CENTER, UV_MID);
    } else {
      int n = wx.idxN > 3 ? 3 : (int)wx.idxN;
      for (int i = 0; i < n; ++i) {
        int iy = y + 58 + i * 30;
        String nm = wx.idx[i].name.length() ? wx.idx[i].name : String("--");
        String ct = wx.idx[i].cat.length() ? wx.idx[i].cat : String("--");
        uiText(UF20, U_MUT, uiEllipsizeW(UF20, nm, 104), x + 16, iy, UA_LEFT, UV_MID);
        uiText(UF20, U_TEXT, uiEllipsizeW(UF20, ct, w - 16 - 16 - 110), x + w - 16, iy, UA_RIGHT, UV_MID);
      }
    }
  }

  // ---------- 右列: 未来五天 ----------
  {
    int x = RX, y = 60, w = RW, h = 385;
    uiPanelFrame(x, y, w, h, true);
    uiText(UF20, U_TITLE, TXT_WX_FORECAST5, x + w / 2, y + 21, UA_CENTER, UV_MID);
    bool anyDay = false;
    for (int i = 0; i < 5; ++i) if (wx.day[i].date.length()) { anyDay = true; break; }
    if (!anyDay) {
      uiText(UF20, U_MUT, TXT_WX_NODAYS, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
    } else {
      static const char* const dayLabel3[3] = { TXT_WX_TODAY, TXT_WX_TOMORROW, TXT_WX_DAYAFTER };
      static const char* const wkCn[7] = { "周日", "周一", "周二", "周三", "周四", "周五", "周六" };
      int rowH = 61, gap = 6, sy = y + 42;
      for (int i = 0; i < 5; ++i) {
        if (!wx.day[i].date.length()) continue;
        int ry = sy + i * (rowH + gap);
        canvas.fillRoundRect(x + 12, ry, w - 24, rowH, 8, U_IN);
        canvas.drawRoundRect(x + 12, ry, w - 24, rowH, 8, U_LINE);
        String dtFull = wx.day[i].date;
        String dt = dtFull;
        if (dt.length() >= 10) dt = dt.substring(5, 7) + "/" + dt.substring(8, 10);
        String lbl = (i < 3) ? String(dayLabel3[i]) : String("--");
        if (i >= 3 && dtFull.length() >= 10) {
          int Y = dtFull.substring(0, 4).toInt(), M = dtFull.substring(5, 7).toInt(), D = dtFull.substring(8, 10).toInt();
          static const int t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
          int yy = Y - (M < 3 ? 1 : 0);
          int wd = (yy + yy / 4 - yy / 100 + yy / 400 + t[M - 1] + D) % 7;
          if (wd < 0) wd += 7;
          lbl = wkCn[wd];
        }
        uiText(UF16, U_TEXT, lbl, x + 22, ry + 18, UA_LEFT, UV_MID);
        uiText(UF16, U_MUT, dt, x + 22, ry + 40, UA_LEFT, UV_MID);
        String tx = wx.day[i].text;
        // 今天这一行与左侧实况保持一致 (避免左侧「晴」/ 右侧「今天 多云」矛盾)
        if (i == 0 && wx.text.length()) tx = wx.text;
        UiFontId cf = uiFitFont(tx, 78, 30, FIT_30_20, 3);
        uiText(cf, U_ACC, uiEllipsizeW(cf, tx, 78), x + 108, ry + rowH / 2, UA_CENTER, UV_MID);
        String hi = (wx.day[i].tmax.length() ? wx.day[i].tmax : String("--")) + "°";
        String lo = (wx.day[i].tmin.length() ? wx.day[i].tmin : String("--")) + "°";
        uiText(UF24, U_WARN, uiEllipsizeW(UF24, hi, 60), x + w - 24, ry + 18, UA_RIGHT, UV_MID);
        uiText(UF20, U_ACC, uiEllipsizeW(UF20, lo, 60), x + w - 24, ry + 40, UA_RIGHT, UV_MID);
      }
    }
  }

  // ---------- 中列: 天气预警 (天气指数下面) ----------
  {
    int x = MX, y = 362, w = MW, h = 83;
    uiPanelFrame(x, y, w, h, true);
    uiText(UF16, U_TITLE, TXT_WX_ALERT, x + w / 2, y + 14, UA_CENTER, UV_MID);
    if (wx.alertCount == 0 || !wx.alertTitle.length()) {
      uiText(UF16, U_MUT, TXT_WX_NOWARN, x + w / 2, y + 52, UA_CENTER, UV_MID);
    } else {
      uint16_t ac = uiAlertColor(wx.alertColor);
      UiFontId af = uiFitFont(wx.alertTitle, w - 24, 28, FIT_24_16, 3);
      uiText(af, ac, uiEllipsizeW(af, wx.alertTitle, w - 24), x + w / 2, y + 52, UA_CENTER, UV_MID);
      if (wx.alertCount > 1) {
        String more = String("共 ") + String(wx.alertCount) + "条";
        uiText(UF16, U_MUT, more, x + w - 12, y + 14, UA_RIGHT, UV_MID);
      }
    }
  }
}

// 弹框正文 (只绘制当前页的行, 裁剪在正文区域内)
static void uiDrawWxPopBody(const WxPopLayout& L) {
  int pg = gWxAlertPage;
  if (pg < 0) pg = 0;
  if (pg >= gWxPageCount) pg = gWxPageCount - 1;
  int i0 = gWxPageStart[pg], i1 = gWxPageEnd[pg], baseY = gWxPageBaseY[pg];
  uiSetClip(L.textX, L.bodyY, L.textW, L.bodyH);
  for (int i = i0; i < i1; ++i) {
    const WxPopLine& ln = gWxPopLines[i];
    int ly = L.bodyY + (int)ln.y - baseY;
    if (ly + ln.h < L.bodyY || ly > L.bodyY + L.bodyH) continue;
    if (ln.divider) {
      if (i > i0) canvas.fillRect(L.textX + 4, ly + ln.h / 2, L.textW - 8, 1, U_LINE);
    } else if (ln.text.length()) {
      uiText(ln.font, ln.color, ln.text.c_str(), L.textX, ly, UA_LEFT, UV_TOP);
    }
  }
  uiResetClip();
}

// 弹框底部翻页栏: 左侧页码, 右侧 上一页 / 下一页 按钮
static void uiDrawWxPager(const WxPopLayout& L) {
  if (!L.pager) return;
  int pg = gWxAlertPage;
  if (pg < 0) pg = 0;
  if (pg >= L.pages) pg = L.pages - 1;
  canvas.fillRect(L.boxX + 16, L.btnY - 6, L.boxW - 32, 1, U_LINE);
  char buf[28];
  snprintf(buf, sizeof(buf), "第 %d/%d 页", pg + 1, L.pages);
  uiText(UF16, U_MUT, buf, L.boxX + 20, L.btnY + WXP_BTN_H / 2, UA_LEFT, UV_MID);
  bool pEn = pg > 0, nEn = pg + 1 < L.pages;
  canvas.fillRoundRect(L.prevX, L.btnY, WXP_BTN_W, WXP_BTN_H, 8, U_IN);
  canvas.drawRoundRect(L.prevX, L.btnY, WXP_BTN_W, WXP_BTN_H, 8, U_LINE);
  uiText(UF20, pEn ? U_ACC : U_DIM, TXT_WX_PREV, L.prevX + WXP_BTN_W / 2, L.btnY + WXP_BTN_H / 2, UA_CENTER, UV_MID);
  canvas.fillRoundRect(L.nextX, L.btnY, WXP_BTN_W, WXP_BTN_H, 8, U_IN);
  canvas.drawRoundRect(L.nextX, L.btnY, WXP_BTN_W, WXP_BTN_H, 8, U_LINE);
  uiText(UF20, nEn ? U_ACC : U_DIM, TXT_WX_NEXT, L.nextX + WXP_BTN_W / 2, L.btnY + WXP_BTN_H / 2, UA_CENTER, UV_MID);
}

// 天气预警弹框: 居中卡片, 根据内容多少调整宽高, 右上角关闭按钮; 内容超过一页时用底部 上一页/下一页 翻页
static void uiDrawWxAlertPopup() {
  if (!gWxAlertOpen || gUiPage != 2 || !wxView.valid || wxView.alertN == 0) return;
  WxPopLayout L;
  wxPopLayout(L);
  if (gWxAlertPage < 0) gWxAlertPage = 0;
  if (gWxAlertPage >= L.pages) gWxAlertPage = L.pages - 1;

  int bx = L.boxX, by = L.boxY, bw = L.boxW, bh = L.boxH;
  uint16_t ac = uiAlertColor(wxView.alerts[0].color);
  canvas.fillRoundRect(bx, by, bw, bh, 16, U_CARD);
  canvas.drawRoundRect(bx, by, bw, bh, 16, U_LINE);
  canvas.drawRoundRect(bx + 1, by + 1, bw - 2, bh - 2, 15, ac);

  // 标题栏 + 右上角关闭按钮
  uiText(UF24, U_TITLE, TXT_WX_ALERT, bx + bw / 2, by + 23, UA_CENTER, UV_MID);
  canvas.fillRect(bx + 16, by + 46, bw - 32, 1, U_LINE);
  int ccx = L.closeX + WXP_CLOSE_S / 2, ccy = L.closeY + WXP_CLOSE_S / 2;
  canvas.fillRoundRect(L.closeX, L.closeY, WXP_CLOSE_S, WXP_CLOSE_S, 9, U_IN);
  canvas.drawRoundRect(L.closeX, L.closeY, WXP_CLOSE_S, WXP_CLOSE_S, 9, U_LINE);
  int r = 7;
  for (int d = 0; d < 2; ++d) {
    canvas.drawLine(ccx - r + d, ccy - r, ccx + r + d, ccy + r, U_TEXT);
    canvas.drawLine(ccx - r + d, ccy + r, ccx + r + d, ccy - r, U_TEXT);
  }

  uiDrawWxPopBody(L);
  uiDrawWxPager(L);
}

// ============================ 第 3 页: 万年历 ============================
static int32_t uiDaysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  int era = (y >= 0 ? y : y - 399) / 400;
  int yoe = y - era * 400;
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
static int uiWeekday(int y, int m, int d) {
  int32_t z = uiDaysFromCivil(y, m, d);
  int w = (int)((z + 4) % 7);
  if (w < 0) w += 7;
  return w;  // 0=周日 .. 6=周六
}
static int uiDaysInMonth(int y, int m) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (m == 2) return ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0) ? 29 : 28;
  return dm[m - 1];
}
static bool uiIsFestDay(int y, int m, int d) {
  int lo = 0, hi = CAL_FEST_OCC_N - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    const CalFestOcc& o = CAL_FEST_OCC[mid];
    int c = (o.year != y) ? (o.year < y ? -1 : 1) : (o.mon != m ? (o.mon < m ? -1 : 1) : (o.day < d ? -1 : (o.day > d ? 1 : 0)));
    if (c == 0) return true;
    if (c < 0) lo = mid + 1; else hi = mid - 1;
  }
  return false;
}
// 农历数据查询 (calendar_data.h 的每日表: bit9=闰月, bit5..8=月, bit0..4=日)
static bool uiLunarGet(int y, int m, int d, int& lm, int& ld, bool& leap) {
  int32_t off = uiDaysFromCivil(y, m, d) - uiDaysFromCivil(CAL_YEAR0, 1, 1);
  if (off < 0 || off >= CAL_DAYS) return false;
  uint16_t v = CAL_LUNAR_DAILY[off];
  leap = (v & 0x200) != 0;
  lm = (v >> 5) & 0x0F; ld = v & 0x1F;
  return lm >= 1 && lm <= 12 && ld >= 1 && ld <= 30;
}
static String uiLunarToday(int y, int m, int d) {
  int lm = 0, ld = 0; bool leap = false;
  if (!uiLunarGet(y, m, d, lm, ld, leap)) return "";
  String s;
  if (leap) s += TXT_CAL_RUN;
  s += TXT_LUNAR_MONTH[lm - 1];
  s += TXT_CAL_MONTH;
  s += TXT_LUNAR_DAY[ld];
  return s;
}
// 月历格子里显示的农历: 初一显示月名 (如「冬月」「闰冬月」), 其余显示 初二…三十
static String uiLunarCellText(int y, int m, int d) {
  int lm = 0, ld = 0; bool leap = false;
  if (!uiLunarGet(y, m, d, lm, ld, leap)) return "";
  if (ld == 1) {
    String s;
    if (leap) s += TXT_CAL_RUN;
    s += TXT_LUNAR_MONTH[lm - 1];
    s += TXT_CAL_MONTH;
    return s;
  }
  return String(TXT_LUNAR_DAY[ld]);
}

// 万年历布局常量 (绘制与触摸命中共用)
static constexpr int CAL_X = 10, CAL_Y = 60, CAL_W = 502, CAL_H = 372;
static constexpr int CAL_BTN_Y = CAL_Y + 13, CAL_BTN_H = 34;
static constexpr int CAL_BTN_GAP = 12;                               // 按钮间距 (加大防误触)
// 三个按钮 [‹] [今天] [›] 等宽, 在标题右侧剩余区域均分 (绘制与点击命中共用)
// 起点 = 最宽标题 ("2060年12月") 右缘 + 16, 终点 = 面板右缘 - 16; 宽度固定, 不随月份跳动
static void uiCalBtnRects(int xs[3], int ws[3]) {
  int tw = uiTextW(UF30, "2060年12月");
  int x0 = CAL_X + 18 + tw + 16;
  int x1 = CAL_X + CAL_W - 16;
  int bw = (x1 - x0 - 2 * CAL_BTN_GAP) / 3;
  xs[0] = x0;                                  // ‹ 上一月
  xs[1] = x0 + bw + CAL_BTN_GAP;               // 今天
  xs[2] = x0 + 2 * (bw + CAL_BTN_GAP);         // › 下一月
  ws[0] = ws[1] = ws[2] = bw;
}

// 左: 月历面板 (翻月时只需重绘这一块; 其余区域画面保持不变)
static void uiDrawCalMonthPanel() {
  time_t now = time(nullptr);
  struct tm tmv = {};
  if (now > 1700000000) localtime_r(&now, &tmv);
  else { tmv.tm_year = 126; tmv.tm_mon = 0; tmv.tm_mday = 1; }
  int todayY = tmv.tm_year + 1900, todayM = tmv.tm_mon + 1, todayD = tmv.tm_mday;
  int Y = (gCalYear >= CAL_YEAR0 && gCalYear <= CAL_YEAR1) ? gCalYear : todayY;
  int M = (gCalMonth >= 1 && gCalMonth <= 12) ? gCalMonth : todayM;
  if (Y < CAL_YEAR0) { Y = CAL_YEAR0; M = 1; }
  if (Y > CAL_YEAR1) { Y = CAL_YEAR1; M = 12; }
  bool isCurMonth = (Y == todayY && M == todayM);

  int x = CAL_X, y = CAL_Y, w = CAL_W, h = CAL_H;
  uiPanelFrame(x, y, w, h, true);
  String title = String(Y) + TXT_CAL_YEAR + String(M) + TXT_CAL_MONTH;
  uiText(UF30, U_TEXT, title, x + 18, y + 30, UA_LEFT, UV_MID);

  // 月份切换按钮: [‹] [今天] [›] 等宽均分在标题右侧, 间距加大防止误点
  int bxs[3], bws[3];
  uiCalBtnRects(bxs, bws);
  // ‹ 上一月
  canvas.fillRoundRect(bxs[0], CAL_BTN_Y, bws[0], CAL_BTN_H, 8, U_IN);
  canvas.drawRoundRect(bxs[0], CAL_BTN_Y, bws[0], CAL_BTN_H, 8, U_LINE);
  {
    int cxb = bxs[0] + bws[0] / 2, cyb = CAL_BTN_Y + CAL_BTN_H / 2;
    canvas.fillTriangle(cxb + 4, CAL_BTN_Y + 9, cxb + 4, CAL_BTN_Y + CAL_BTN_H - 9, cxb - 4, cyb, U_TEXT);
  }
  // 今天
  canvas.fillRoundRect(bxs[1], CAL_BTN_Y, bws[1], CAL_BTN_H, 8, isCurMonth ? U_IN : U_CARD);
  canvas.drawRoundRect(bxs[1], CAL_BTN_Y, bws[1], CAL_BTN_H, 8, isCurMonth ? U_LINE : U_ACC);
  uiText(UF20, isCurMonth ? U_MUT : U_ACC, TXT_CAL_TODAY, bxs[1] + bws[1] / 2, CAL_BTN_Y + CAL_BTN_H / 2, UA_CENTER, UV_MID);
  // › 下一月
  canvas.fillRoundRect(bxs[2], CAL_BTN_Y, bws[2], CAL_BTN_H, 8, U_IN);
  canvas.drawRoundRect(bxs[2], CAL_BTN_Y, bws[2], CAL_BTN_H, 8, U_LINE);
  {
    int cxb = bxs[2] + bws[2] / 2, cyb = CAL_BTN_Y + CAL_BTN_H / 2;
    canvas.fillTriangle(cxb - 4, CAL_BTN_Y + 9, cxb - 4, CAL_BTN_Y + CAL_BTN_H - 9, cxb + 4, cyb, U_TEXT);
  }

  canvas.fillRect(x + 16, y + 58, w - 32, 1, U_LINE);

  int colW = (w - 24) / 7;              // 68
  int gx = x + (w - colW * 7) / 2;
  int wy = y + 74;                      // 星期头
  for (int c = 0; c < 7; ++c) {
    char wc[4] = {0};                 // 3 字节 UTF-8 + 结束符
    const char* wk = TXT_CAL_WEEK;
    wc[0] = wk[c * 3]; wc[1] = wk[c * 3 + 1]; wc[2] = wk[c * 3 + 2];
    uint16_t col = (c == 0 || c == 6) ? U_WARN : U_MUT;
    uiText(UF20, col, wc, gx + c * colW + colW / 2, wy, UA_CENTER, UV_MID);
  }
  int gridTop = y + 94;
  int rowH = (h - 94 - 8) / 6;          // 45
  int firstW = uiWeekday(Y, M, 1);
  int dim = uiDaysInMonth(Y, M);
  int prevM = (M == 1) ? 12 : M - 1, prevY = (M == 1) ? Y - 1 : Y;
  int prevDim = uiDaysInMonth(prevY, prevM);
  for (int i = 0; i < 42; ++i) {
    int c = i % 7, r = i / 7;
    int dayNum, yy = Y, mm = M;
    bool cur = true;
    int dseq = i - firstW + 1;
    if (dseq < 1) { dayNum = prevDim + dseq; yy = prevY; mm = prevM; cur = false; }
    else if (dseq > dim) { dayNum = dseq - dim; mm = (M == 12) ? 1 : M + 1; yy = (M == 12) ? Y + 1 : Y; cur = false; }
    else dayNum = dseq;
    int cx = gx + c * colW + colW / 2;
    int cy = gridTop + r * rowH + rowH / 2;
    bool isToday = cur && yy == todayY && mm == todayM && dayNum == todayD;
    if (isToday) {
      canvas.fillRoundRect(cx - 26, cy - 21, 52, 42, 9, U_ACC);
    }
    uint16_t colNum, colLun;
    if (isToday)      { colNum = U_BG;  colLun = U_BG; }
    else if (!cur)    { colNum = U_DIM; colLun = U_DIM; }
    else {
      colNum = (c == 0 || c == 6) ? U_WARN : U_TEXT;
      colLun = uiIsFestDay(yy, mm, dayNum) ? U_ACC : U_MUT;
    }
    // 公历日 (上) + 农历日 (下)
    uiText(UF24, colNum, String(dayNum), cx, cy - 9, UA_CENTER, UV_MID);
    String ltxt = uiLunarCellText(yy, mm, dayNum);
    if (ltxt.length()) uiText(UF16, colLun, ltxt, cx, cy + 12, UA_CENTER, UV_MID);
  }
}

// 右: 节日倒计时 (始终以今天为基准, 与所选月份无关)
static void uiDrawCalFestPanel() {
  time_t now = time(nullptr);
  struct tm tmv = {};
  if (now > 1700000000) localtime_r(&now, &tmv);
  else { tmv.tm_year = 126; tmv.tm_mon = 0; tmv.tm_mday = 1; }
  int todayY = tmv.tm_year + 1900, todayM = tmv.tm_mon + 1, todayD = tmv.tm_mday;

  int fx = 522, fy = 60, fw = 268, fh = 372;
  uiPanelFrame(fx, fy, fw, fh, true);
  uiText(UF24, U_TITLE, TXT_CAL_FEST, fx + 16, fy + 25, UA_LEFT, UV_MID);
  canvas.fillRect(fx + 14, fy + 46, fw - 28, 1, U_LINE);
  int rowH2 = 51;
  int ly = fy + 54;
  int shown = 0;
  int32_t todaySerial = uiDaysFromCivil(todayY, todayM, todayD);
  // 二分找到第一个 >= 今天 的节日
  int lo = 0, hi = CAL_FEST_OCC_N;
  while (lo < hi) {
    int mid = (lo + hi) >> 1;
    const CalFestOcc& o = CAL_FEST_OCC[mid];
    int32_t os = uiDaysFromCivil(o.year, o.mon, o.day);
    if (os < todaySerial) lo = mid + 1; else hi = mid;
  }
  for (int i = lo; i < CAL_FEST_OCC_N && shown < 6; ++i, ++shown) {
    const CalFestOcc& o = CAL_FEST_OCC[i];
    int32_t os = uiDaysFromCivil(o.year, o.mon, o.day);
    int32_t diff = os - todaySerial;
    int ry = ly + shown * rowH2;
    if (shown) canvas.fillRect(fx + 16, ry, fw - 32, 1, U_LINE);
    String name = CAL_FEST_NAMES[o.fid];
    uiText(UF24, U_TEXT, name, fx + 16, ry + 15, UA_LEFT, UV_MID);
    String dt = String(o.mon) + TXT_CAL_MONTH + String(o.day) + TXT_CAL_DAY;
    uiText(UF16, U_MUT, dt, fx + 16, ry + 38, UA_LEFT, UV_MID);
    if (diff == 0) {
      uiText(UF24, U_OK, TXT_CAL_TODAY, fx + fw - 16, ry + 26, UA_RIGHT, UV_MID);
    } else {
      String txt = String(TXT_CAL_LEFT) + String((int)diff) + TXT_CAL_DAYSFX;
      uiText(UF24, U_ACC, txt, fx + fw - 16, ry + 26, UA_RIGHT, UV_MID);
    }
  }
}

static void uiDrawCalendarPage() {
  uiDrawCalMonthPanel();
  uiDrawCalFestPanel();
}

// ============================ 第 4 页: 系统信息 ============================
// 字段/格式与网页端「系统信息」保持同口径 (MB/KB 自动换算, 运行时间 HH:MM:SS)
static String uiFmtSize(uint32_t b) {
  char buf[24];
  if (b >= 1048576UL)   snprintf(buf, sizeof(buf), "%.2f MB", (double)b / 1048576.0);
  else if (b >= 1024UL) snprintf(buf, sizeof(buf), "%.1f KB", (double)b / 1024.0);
  else                  snprintf(buf, sizeof(buf), "%u B", (unsigned)b);
  return String(buf);
}

static String uiFmtUptime(uint32_t sec) {
  uint32_t d = sec / 86400UL, h = (sec % 86400UL) / 3600UL, m = (sec % 3600UL) / 60UL, s = sec % 60UL;
  char buf[32];
  if (d) snprintf(buf, sizeof(buf), "%u%s %02u:%02u:%02u", (unsigned)d, TXT_UI_AGE_D, (unsigned)h, (unsigned)m, (unsigned)s);
  else   snprintf(buf, sizeof(buf), "%02u:%02u:%02u", (unsigned)h, (unsigned)m, (unsigned)s);
  return String(buf);
}

// 12 个信息卡: 两列 x 六行 (每张卡 = 标签 + 数值); 数值优先 24px, 放不下自动降 20/16px
static void uiDrawSystemInfoPage() {
  String vFw    = FW_VERSION;
  String vBuilt = FW_BUILT;
  String vChip  = String(ESP.getChipModel()) + " × " + String((unsigned)ESP.getChipCores()) + " " + TXT_SYS_CORE +
                  " @ " + String((unsigned)ESP.getCpuFreqMHz()) + " MHz";
  String vFlash = uiFmtSize((uint32_t)ESP.getFlashChipSize()) + " @ " +
                  String((unsigned)(ESP.getFlashChipSpeed() / 1000000UL)) + " MHz";
  String vPsram = uiFmtSize((uint32_t)ESP.getPsramSize()) + "（" + TXT_SYS_FREE + " " +
                  uiFmtSize((uint32_t)ESP.getFreePsram()) + "）";
  String vHeap  = uiFmtSize((uint32_t)ESP.getFreeHeap()) + "/" + uiFmtSize((uint32_t)ESP.getHeapSize()) +
                  "(" + TXT_SYS_MIN + " " + uiFmtSize((uint32_t)ESP.getMinFreeHeap()) + ")";
  String vSketch = uiFmtSize((uint32_t)ESP.getSketchSize()) + "（" + TXT_SYS_WRITABLE + " " +
                   uiFmtSize((uint32_t)ESP.getFreeSketchSpace()) + "）";
  const esp_partition_t* rp = esp_ota_get_running_partition();
  const esp_partition_t* np = esp_ota_get_next_update_partition(nullptr);
  String vPart = rp ? (String(rp->label) + " " + uiFmtSize((uint32_t)rp->size)) : String("-");
  if (np) vPart += String(" → ") + TXT_SYS_SPARE + " " + String(np->label);
  String vNet = (WiFi.status() == WL_CONNECTED)
                  ? (WiFi.localIP().toString() + " · " + String(WiFi.RSSI()) + " dBm")
                  : String(TXT_SYS_NOCONN);
  String vMac = WiFi.macAddress();
  String vSdk = ESP.getSdkVersion();
  String vUp  = uiFmtUptime(millis() / 1000UL);

  struct SysItem { const char* label; String val; };
  SysItem items[12] = {
    { TXT_SYS_FW,     vFw },
    { TXT_SYS_BUILT,  vBuilt },
    { TXT_SYS_CHIP,   vChip },
    { TXT_SYS_FLASH,  vFlash },
    { TXT_SYS_PSRAM,  vPsram },
    { TXT_SYS_HEAP,   vHeap },
    { TXT_SYS_SKETCH, vSketch },
    { TXT_SYS_PART,   vPart },
    { TXT_SYS_WIFI,   vNet },
    { TXT_SYS_MAC,    vMac },
    { TXT_SYS_SDK,    vSdk },
    { TXT_SYS_UPTIME, vUp },
  };

  const int x0 = 10, y0 = 60, gapX = 10, gapY = 6, rows = 6;
  const int cw = (UI_W - 20 - gapX) / 2;                 // 385
  const int ch = (432 - y0 - gapY * (rows - 1)) / rows;  // 57
  for (int i = 0; i < 12; ++i) {
    int r = i / 2, c = i % 2;
    int x = x0 + c * (cw + gapX), y = y0 + r * (ch + gapY);
    canvas.fillRoundRect(x, y, cw, ch, 8, U_CARD);
    canvas.drawRoundRect(x, y, cw, ch, 8, U_LINE);
    uiText(UF16, U_MUT, items[i].label, x + 12, y + 15, UA_LEFT, UV_MID);
    int maxW = cw - 24;
    UiFontId vf = uiFitFont(items[i].val, maxW, 24, FIT_24_16, 3);
    String vs = items[i].val;
    if (uiTextW(vf, vs) > maxW) vs = uiEllipsizeW(vf, vs, maxW);
    uiText(vf, U_TEXT, vs, x + 12, y + 40, UA_LEFT, UV_MID);
  }
}

// ============================ 底部页码/提示 ============================
static String uiPageName(uint8_t p) {
  if (p == 0) return String(TXT_UI_PAGE0);
  if (p == 1) return String(TXT_UI_PAGE1);
  if (p == 2) return String(TXT_UI_PAGE2);
  if (p == 3) return String(TXT_UI_PAGE3);
  return String(TXT_UI_PAGE4);
}

// 右下角设置齿轮图标 (点击进入设置界面)
static constexpr int SET_GEAR_CX = UI_W - 28;   // 772
static constexpr int SET_GEAR_CY = 456;
static constexpr int SET_GEAR_R  = 11;

static void uiDrawGearIcon(int cx, int cy, uint16_t col) {
  // 8 个齿 (扇形) + 圆盘 + 中心孔, 纯画布图元绘制
  for (int k = 0; k < 8; ++k) {
    float a = k * 45.0f;
    canvas.fillArc(cx, cy, 7, 13, a - 11, a + 11, col);
  }
  canvas.fillCircle(cx, cy, 10, col);
  canvas.fillCircle(cx, cy, 4, U_BG);
}

// 设置图标点击热区 (右下角, 留出较大手指容错)
static bool uiGearHit(int x, int y) {
  return x >= UI_W - 62 && x <= UI_W - 2 && y >= UI_H - 46;
}

static void uiDrawFooter() {
  int cy = 456;
  uiText(UF20, U_MUT, uiPageName(gUiPage), 18, cy, UA_LEFT, UV_MID);

  int dw = 28, dh = 7, dg = 10;
  int totalW = UI_PAGES * dw + (UI_PAGES - 1) * dg;
  int sx = (UI_W - totalW) / 2;
  for (int i = 0; i < UI_PAGES; ++i) {
    canvas.fillRoundRect(sx + i * (dw + dg), cy - dh / 2, dw, dh, 3, (i == gUiPage) ? U_ACC : U_LINE);
  }

  // 右下角: 设置齿轮图标; 滑动提示文字左移让出位置
  uiText(UF16, U_MUT, TXT_UI_SWIPE, SET_GEAR_CX - SET_GEAR_R - 14, cy, UA_RIGHT, UV_MID);
  uiDrawGearIcon(SET_GEAR_CX, SET_GEAR_CY, U_MUT);
}

// 底部页面指示条: 返回触点 x 落在第几个指示条上 (0..UI_PAGES-1), 不在范围内返回 -1
static int uiPageDotAt(int x) {
  const int dw = 28, dg = 10;
  int totalW = UI_PAGES * dw + (UI_PAGES - 1) * dg;
  int sx = (UI_W - totalW) / 2;
  if (x >= sx - 8 && x <= sx + totalW + 8) {
    int i = (x - sx + dg / 2) / (dw + dg);
    if (i < 0) i = 0;
    if (i >= UI_PAGES) i = UI_PAGES - 1;
    return i;
  }
  return -1;
}

// ============================ 升级进度遮罩 ============================
// 在画面中央叠加升级卡片 (状态标题 + 详细提示 + 进度条 + 百分比), 底层看板保持不变
static void uiDrawOtaOverlay() {
  const int bw = 600, bh = 248;
  int x = (UI_W - bw) / 2, y = (UI_H - bh) / 2;
  uint8_t st = gOtaUiState;
  uint16_t acc = (st == 5) ? U_ERR : U_ACC;
  canvas.fillRoundRect(x, y, bw, bh, 18, U_CARD);
  canvas.drawRoundRect(x, y, bw, bh, 18, acc);
  // 状态标题
  const char* title = TXT_OTA_TITLE;
  if (st == 2)      title = TXT_OTA_CHECK;
  else if (st == 3) title = TXT_OTA_DL;
  else if (st == 4) title = TXT_OTA_OK;
  else if (st == 5) title = TXT_OTA_FAIL;
  else if (st == 6) title = TXT_OTA_LATEST;
  uiText(UF30, acc, title, UI_W / 2, y + 42, UA_CENTER, UV_MID);
  // 详细提示 (可能较长: 自动缩放 + 省略; 仅在"正在检测更新"时与标题重复则省略)
  if (gOtaUiText.length() && !(st == 2 && gOtaUiText.startsWith(title))) {
    UiFontId mf = uiFitFont(gOtaUiText, bw - 64, 26, FIT_30_20, 3);
    String mt = uiEllipsizeW(mf, gOtaUiText, bw - 56);
    uiText(mf, U_TEXT, mt, UI_W / 2, y + 90, UA_CENTER, UV_MID);
  }
  if (st == 3 || st == 4 || st == 5) {
    // 进度条 + 右侧百分比
    int px = x + 46, py = y + 128, ph = 28;
    int pw = bw - 46 - 46 - 92;
    int fill = (int)((long)pw * (int)gOtaUiProg / 100);
    canvas.fillRoundRect(px, py, pw, ph, 14, U_IN);
    canvas.drawRoundRect(px, py, pw, ph, 14, U_LINE);
    if (fill > 6) canvas.fillRoundRect(px, py, fill, ph, 14, acc);
    char pb[16]; snprintf(pb, sizeof(pb), "%u%%", (unsigned)gOtaUiProg);
    uiText(UF30, U_TEXT, pb, x + bw - 46, py + ph / 2, UA_RIGHT, UV_MID);
  } else if (st == 1 || st == 2) {
    uiText(UF20, U_MUT, TXT_OTA_WAIT, UI_W / 2, y + 142, UA_CENTER, UV_MID);
  }
  // 底部提示
  uiText(UF16, U_MUT, TXT_OTA_HINT, UI_W / 2, y + bh - 26, UA_CENTER, UV_MID);
}

// ============================ 整屏渲染 ============================
// 整屏填充纯色: 直接 64 位写画布缓冲 (PSRAM), 比 LovyanGFX fillSprite 逐行 16 位 memset 快 3~4 倍 (50ms -> ~12ms)
// 画布为 rgb565_nonswapped, 缓冲里就是原生 RGB565 值; 纯色填充与 180° 旋转无关
static inline void uiFillScreen(uint16_t color) {
  uint16_t* p = (uint16_t*)canvas.getBuffer();
  if (!p) return;
  uint32_t c32 = ((uint32_t)color << 16) | color;
  uint64_t v64 = ((uint64_t)c32 << 32) | c32;
  uint64_t* p64 = (uint64_t*)p;
  const int n64 = (800 * 480) / 4;
  for (int i = 0; i < n64; ++i) p64[i] = v64;
}

// ============================ 设置界面 (右下角齿轮进入) ============================
// 5 行布局 (返回按钮在右上角):
//   1) 屏幕: 屏幕方向 0°/180° + 屏幕亮度滑块
//   2) 语音: 语音开关 + 播报音量滑块
//   3) 播报时间: 时刻列表(最多6个, 点击选中) + / - 每次 ±30 分钟
//   4) 夜晚: 夜晚降亮 + 夜晚开始/结束时间 (±30 分钟)
//   5) 夜晚亮度滑块
// 触摸交互在 .ino touchPoll() 中处理 (可访问 saveConfig / lightApply / gRotDirty 等)
static const char TXT_SET_TITLE[]   = "设置";
static const char TXT_SET_BACK[]    = "返回";
static const char TXT_SET_ROT[]     = "屏幕方向";
static const char TXT_SET_BRIGHT_S[]= "亮度";
static const char TXT_SET_VOICE[]   = "语音开关";
static const char TXT_SET_VOL[]     = "播报音量";
static const char TXT_SET_VOL_S[]   = "音量";
static const char TXT_SET_BRIGHT[]  = "屏幕亮度";
static const char TXT_SET_VTIME[]   = "播报时间";
static const char TXT_SET_VNONE[]   = "未设定";
static const char TXT_SET_NIGHT[]   = "夜晚降亮";
static const char TXT_SET_NFROM[]   = "夜晚开始";
static const char TXT_SET_NTO[]     = "夜晚结束";
static const char TXT_SET_NBRIGHT[] = "夜晚亮度";
static const char TXT_SET_ON[]      = "开启";
static const char TXT_SET_OFF[]     = "关闭";
static const char TXT_SET_DEG0[]    = "0°";
static const char TXT_SET_DEG180[]  = "180°";
static const char TXT_SET_ADD[]     = "添加";
static const char TXT_SET_DEL[]     = "删除";

enum SetRow : uint8_t {
  SET_ROW_SCREEN = 0,   // 屏幕方向 + 屏幕亮度
  SET_ROW_VOICE,        // 语音开关 + 播报音量
  SET_ROW_VTIME,        // 播报时间设定
  SET_ROW_NIGHT,        // 夜晚降亮 + 夜晚开始/结束
  SET_ROW_NBRIGHT,      // 夜晚亮度
  SET_ROW_COUNT
};
static constexpr int SET_X = 12, SET_W = UI_W - 24, SET_H = 72, SET_GAP = 8, SET_Y0 = 62;
static constexpr int SET_SL_X0 = 360, SET_SL_W = 364, SET_SL_H = 14;   // 滑块轨道
static constexpr int SET_PCT_X = 778;                                  // 百分比右对齐位置
static constexpr int SET_BTN_Y_OFF = 18, SET_BTN_H = 36;               // 开关按钮
// 屏幕行: 方向 0°/180°
static constexpr int SET_ROT0_X = 118, SET_ROT0_W = 64, SET_ROT1_X = 188, SET_ROT1_W = 78;
// 语音行: 开启/关闭
static constexpr int SET_VOICE_B0_X = 118, SET_VOICE_B1_X = 196, SET_VOICE_BW = 72;
// 夜晚行: 开启/关闭 (较小) + 开始/结束时间
static constexpr int SET_NIGHT_B0_X = 118, SET_NIGHT_B1_X = 186, SET_NIGHT_BW = 64;
static constexpr int SET_NT_BTN_W = 44;
static constexpr int SET_NT_START_MINUS_X = 268, SET_NT_START_CX = 360, SET_NT_START_PLUS_X = 408;
static constexpr int SET_NT_TILDE_CX = 478;
static constexpr int SET_NT_END_MINUS_X = 506, SET_NT_END_CX = 598, SET_NT_END_PLUS_X = 646;
// 播报时间行: 时间片(最多6个) + [−][+] 调选中项 ±30 分钟 + [添加][删除]
static constexpr int SET_CHIP_X0 = 122, SET_CHIP_W = 68, SET_CHIP_GAP = 4, SET_CHIP_H = 36;
static constexpr int SET_VT_MINUS_X = 560, SET_VT_PLUS_X = 608, SET_VT_BTN_W = 44;
static constexpr int SET_VT_ADD_X = 658, SET_VT_DEL_X = 720, SET_VT_ACT_W = 56;
static constexpr int SET_VTIME_MAX = 6;
// 返回按钮在右上角
static constexpr int SET_BACK_W = 96, SET_BACK_H = 40;
static constexpr int SET_BACK_X = UI_W - 12 - SET_BACK_W, SET_BACK_Y = 6;

static inline int uiSetRowY(int r) { return SET_Y0 + r * (SET_H + SET_GAP); }

// 解析 "07:30,12:00" 时间列表 -> 分钟数组; 返回个数
static int uiSetParseTimes(const String& s, uint16_t* out, int maxN) {
  int cnt = 0;
  String t = s;
  while (t.length() && cnt < maxN) {
    int comma = t.indexOf(',');
    String one = (comma >= 0) ? t.substring(0, comma) : t;
    t = (comma >= 0) ? t.substring(comma + 1) : String("");
    one.trim();
    if (!one.length()) continue;
    int h = -1, m = -1;
    if (sscanf(one.c_str(), "%d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60)
      out[cnt++] = (uint16_t)(h * 60 + m);
  }
  return cnt;
}

// 播报时间行当前选中的时间片序号 (点击时间片切换; 调整 ±30 分钟作用在选中项)
static uint8_t gSetVTimeSel = 0;

static void uiSetDrawBtn(int x, int y, int w, int h, const char* label, bool on, uint16_t onCol) {
  if (on) {
    canvas.fillRoundRect(x, y, w, h, 8, onCol);
    uiText(UF20, U_BG, label, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
  } else {
    canvas.fillRoundRect(x, y, w, h, 8, U_IN);
    canvas.drawRoundRect(x, y, w, h, 8, U_LINE);
    uiText(UF20, U_MUT, label, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
  }
}

static void uiSetDrawSlider(int y, uint8_t val) {
  if (val > 100) val = 100;
  int cy = y + SET_H / 2;
  int ty = cy - SET_SL_H / 2;
  canvas.fillRoundRect(SET_SL_X0, ty, SET_SL_W, SET_SL_H, 7, U_IN);
  canvas.drawRoundRect(SET_SL_X0, ty, SET_SL_W, SET_SL_H, 7, U_LINE);
  int fill = (int)((long)SET_SL_W * val / 100);
  if (fill > 0) {
    if (fill >= SET_SL_H) canvas.fillRoundRect(SET_SL_X0, ty, fill, SET_SL_H, 7, U_ACC);
    else                  canvas.fillRect(SET_SL_X0, ty, fill, SET_SL_H, U_ACC);
  }
  int tx = SET_SL_X0 + fill;
  if (tx < SET_SL_X0 + 9) tx = SET_SL_X0 + 9;
  if (tx > SET_SL_X0 + SET_SL_W - 9) tx = SET_SL_X0 + SET_SL_W - 9;
  canvas.fillCircle(tx, cy, 11, U_WHITE);
  canvas.fillCircle(tx, cy, 6, U_ACC);
  char b[8];
  snprintf(b, sizeof(b), "%u%%", (unsigned)val);
  uiText(UF20, U_TEXT, b, SET_PCT_X, cy, UA_RIGHT, UV_MID);
}

static void uiSetDrawStepBtn(int x, int y, int w, int h, const char* label) {
  canvas.fillRoundRect(x, y, w, h, 8, U_IN);
  canvas.drawRoundRect(x, y, w, h, 8, U_LINE);
  uiText(UF24, U_TEXT, label, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
}

// 文字动作按钮 (添加/删除): 启用时文字高亮, 禁用(满/空)时文字变灰
static void uiSetDrawActBtn(int x, int y, int w, int h, const char* label, bool enabled, uint16_t col) {
  canvas.fillRoundRect(x, y, w, h, 8, U_IN);
  canvas.drawRoundRect(x, y, w, h, 8, U_LINE);
  uiText(UF20, enabled ? col : U_MUT, label, x + w / 2, y + h / 2, UA_CENTER, UV_MID);
}

// 时间调节控件: [-] HH:MM [+]
static void uiSetDrawTimeCtl(int y, uint16_t mins, int minusX, int cx, int plusX, int btnW) {
  int by = y + SET_BTN_Y_OFF;
  uiSetDrawStepBtn(minusX, by, btnW, SET_BTN_H, "-");
  char b[8];
  snprintf(b, sizeof(b), "%02u:%02u", (unsigned)((mins / 60) % 24), (unsigned)(mins % 60));
  uiText(UF24, U_TEXT, b, cx, y + SET_H / 2, UA_CENTER, UV_MID);
  uiSetDrawStepBtn(plusX, by, btnW, SET_BTN_H, "+");
}

static void uiDrawSettingsRow(int r) {
  if (r < 0 || r >= SET_ROW_COUNT) return;
  int y = uiSetRowY(r);
  int cy = y + SET_H / 2;
  int by = y + SET_BTN_Y_OFF;
  canvas.fillRoundRect(SET_X, y, SET_W, SET_H, 12, U_CARD);
  canvas.drawRoundRect(SET_X, y, SET_W, SET_H, 12, U_LINE);
  switch (r) {
    case SET_ROW_SCREEN:
      // 一行: 屏幕方向 [0°][180°] + 亮度 滑块
      uiText(UF20, U_TEXT, TXT_SET_ROT, 28, cy, UA_LEFT, UV_MID);
      uiSetDrawBtn(SET_ROT0_X, by, SET_ROT0_W, SET_BTN_H, TXT_SET_DEG0,   !cfg.rot180, U_ACC);
      uiSetDrawBtn(SET_ROT1_X, by, SET_ROT1_W, SET_BTN_H, TXT_SET_DEG180,  cfg.rot180, U_ACC);
      uiText(UF16, U_MUT, TXT_SET_BRIGHT_S, 286, cy, UA_LEFT, UV_MID);
      uiSetDrawSlider(y, cfg.bright);
      break;
    case SET_ROW_VOICE:
      // 一行: 语音开关 [开启][关闭] + 音量 滑块
      uiText(UF20, U_TEXT, TXT_SET_VOICE, 28, cy, UA_LEFT, UV_MID);
      uiSetDrawBtn(SET_VOICE_B0_X, by, SET_VOICE_BW, SET_BTN_H, TXT_SET_ON,  cfg.voiceOn,  U_OK);
      uiSetDrawBtn(SET_VOICE_B1_X, by, SET_VOICE_BW, SET_BTN_H, TXT_SET_OFF, !cfg.voiceOn, U_WARN);
      uiText(UF16, U_MUT, TXT_SET_VOL_S, 286, cy, UA_LEFT, UV_MID);
      uiSetDrawSlider(y, cfg.voiceVol);
      break;
    case SET_ROW_VTIME: {
      uiText(UF20, U_TEXT, TXT_SET_VTIME, 28, cy, UA_LEFT, UV_MID);
      uint16_t arr[SET_VTIME_MAX];
      int cnt = uiSetParseTimes(cfg.voiceTimes, arr, SET_VTIME_MAX);
      int chipY = y + (SET_H - SET_CHIP_H) / 2;
      if (cnt <= 0) {
        uiText(UF16, U_MUT, TXT_SET_VNONE, SET_CHIP_X0, cy, UA_LEFT, UV_MID);
      } else {
        if (gSetVTimeSel >= cnt) gSetVTimeSel = 0;
        for (int i = 0; i < cnt; ++i) {
          int cx = SET_CHIP_X0 + i * (SET_CHIP_W + SET_CHIP_GAP);
          char tb[8];
          snprintf(tb, sizeof(tb), "%02u:%02u", (unsigned)(arr[i] / 60), (unsigned)(arr[i] % 60));
          if (i == gSetVTimeSel) {
            canvas.fillRoundRect(cx, chipY, SET_CHIP_W, SET_CHIP_H, 8, U_ACC);
            uiText(UF16, U_BG, tb, cx + SET_CHIP_W / 2, chipY + SET_CHIP_H / 2, UA_CENTER, UV_MID);
          } else {
            canvas.fillRoundRect(cx, chipY, SET_CHIP_W, SET_CHIP_H, 8, U_IN);
            canvas.drawRoundRect(cx, chipY, SET_CHIP_W, SET_CHIP_H, 8, U_LINE);
            uiText(UF16, U_TEXT, tb, cx + SET_CHIP_W / 2, chipY + SET_CHIP_H / 2, UA_CENTER, UV_MID);
          }
        }
      }
      uiSetDrawStepBtn(SET_VT_MINUS_X, chipY, SET_VT_BTN_W, SET_CHIP_H, "-");
      uiSetDrawStepBtn(SET_VT_PLUS_X,  chipY, SET_VT_BTN_W, SET_CHIP_H, "+");
      uiSetDrawActBtn(SET_VT_ADD_X, chipY, SET_VT_ACT_W, SET_CHIP_H, TXT_SET_ADD, cnt < SET_VTIME_MAX, U_ACC);
      uiSetDrawActBtn(SET_VT_DEL_X, chipY, SET_VT_ACT_W, SET_CHIP_H, TXT_SET_DEL, cnt > 0, U_WARN);
      break;
    }
    case SET_ROW_NIGHT:
      // 一行: 夜晚降亮 [开启][关闭] + 开始 - HH:MM + ~ 结束 - HH:MM +
      uiText(UF20, U_TEXT, TXT_SET_NIGHT, 28, cy, UA_LEFT, UV_MID);
      uiSetDrawBtn(SET_NIGHT_B0_X, by, SET_NIGHT_BW, SET_BTN_H, TXT_SET_ON,  cfg.nightOn,  U_OK);
      uiSetDrawBtn(SET_NIGHT_B1_X, by, SET_NIGHT_BW, SET_BTN_H, TXT_SET_OFF, !cfg.nightOn, U_WARN);
      uiSetDrawTimeCtl(y, cfg.nightFrom, SET_NT_START_MINUS_X, SET_NT_START_CX, SET_NT_START_PLUS_X, SET_NT_BTN_W);
      uiText(UF20, U_MUT, "~", SET_NT_TILDE_CX, cy, UA_CENTER, UV_MID);
      uiSetDrawTimeCtl(y, cfg.nightTo,   SET_NT_END_MINUS_X,   SET_NT_END_CX,   SET_NT_END_PLUS_X,   SET_NT_BTN_W);
      break;
    case SET_ROW_NBRIGHT:
      uiText(UF20, U_TEXT, TXT_SET_NBRIGHT, 28, cy, UA_LEFT, UV_MID);
      uiSetDrawSlider(y, cfg.nightBright);
      break;
  }
}

static void uiDrawSettingsScreen() {
  if (!gUiReady) return;
  gUiScreen = UI_SCR_SETTINGS;
  uiFillScreen(U_BG);
  // 顶栏: 居中标题 + 右上角返回按钮
  uiText(UF24, U_TEXT, TXT_SET_TITLE, UI_W / 2, 26, UA_CENTER, UV_MID);
  canvas.fillRoundRect(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, 10, U_CARD);
  canvas.drawRoundRect(SET_BACK_X, SET_BACK_Y, SET_BACK_W, SET_BACK_H, 10, U_LINE);
  uiText(UF20, U_TEXT, TXT_SET_BACK, SET_BACK_X + SET_BACK_W / 2, SET_BACK_Y + SET_BACK_H / 2, UA_CENTER, UV_MID);
  canvas.fillRect(0, 52, UI_W, 1, U_LINE);
  for (int r = 0; r < SET_ROW_COUNT; ++r) uiDrawSettingsRow(r);
  flushCanvas();
}

// ---- 设置界面命中检测 (逻辑坐标) ----
static int uiSetRowAtY(int y) {
  if (y < SET_Y0) return -1;
  int r = (y - SET_Y0) / (SET_H + SET_GAP);
  if (r < 0 || r >= SET_ROW_COUNT) return -1;
  if (y > uiSetRowY(r) + SET_H) return -1;   // 落在行间空隙
  return r;
}
static bool uiSetBackHit(int x, int y) {
  return x >= SET_BACK_X - 8 && x <= SET_BACK_X + SET_BACK_W + 8 &&
         y >= SET_BACK_Y - 6 && y <= SET_BACK_Y + SET_BACK_H + 10;
}
static bool uiSetSliderRow(int r) {
  return r == SET_ROW_SCREEN || r == SET_ROW_VOICE || r == SET_ROW_NBRIGHT;
}
// 命中滑块行 (轨道左右各扩 16px, 整行高度都可按下拖动) -> *rowOut 返回行号
static bool uiSetSliderHit(int x, int y, int* rowOut) {
  int r = uiSetRowAtY(y);
  if (r < 0 || !uiSetSliderRow(r)) return false;
  if (x < SET_SL_X0 - 16 || x > SET_SL_X0 + SET_SL_W + 16) return false;
  *rowOut = r;
  return true;
}
static uint8_t uiSetSliderPct(int x) {
  int p = (int)((long)(x - SET_SL_X0) * 100 / SET_SL_W);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return (uint8_t)p;
}
// 命中开关行按钮: 返回行号, *which = 0(左按钮) / 1(右按钮); 未命中返回 -1
// 屏幕行: 左=0° 右=180°; 语音行: 左=开启 右=关闭; 夜晚行: 左=开启 右=关闭
static int uiSetToggleHit(int x, int y, int* which) {
  int r = uiSetRowAtY(y);
  if (r != SET_ROW_SCREEN && r != SET_ROW_VOICE && r != SET_ROW_NIGHT) return -1;
  int by = uiSetRowY(r) + SET_BTN_Y_OFF;
  if (y < by - 8 || y > by + SET_BTN_H + 8) return -1;
  int ax, aw, bx, bw;
  if (r == SET_ROW_SCREEN) { ax = SET_ROT0_X; aw = SET_ROT0_W; bx = SET_ROT1_X; bw = SET_ROT1_W; }
  else if (r == SET_ROW_VOICE) { ax = SET_VOICE_B0_X; aw = SET_VOICE_BW; bx = SET_VOICE_B1_X; bw = SET_VOICE_BW; }
  else { ax = SET_NIGHT_B0_X; aw = SET_NIGHT_BW; bx = SET_NIGHT_B1_X; bw = SET_NIGHT_BW; }
  if (x >= ax - 3 && x <= ax + aw + 3) { *which = 0; return r; }
  if (x >= bx - 3 && x <= bx + bw + 3) { *which = 1; return r; }
  return -1;
}
// 夜晚行时间按钮: *which 0=开始- 1=开始+ 2=结束- 3=结束+; 命中返回 SET_ROW_NIGHT, 否则 -1
static int uiSetNightTimeHit(int x, int y, int* which) {
  int r = uiSetRowAtY(y);
  if (r != SET_ROW_NIGHT) return -1;
  int ry = uiSetRowY(r);
  if (y < ry + 6 || y > ry + SET_H - 6) return -1;
  const int bx[4] = { SET_NT_START_MINUS_X, SET_NT_START_PLUS_X, SET_NT_END_MINUS_X, SET_NT_END_PLUS_X };
  for (int i = 0; i < 4; ++i) {
    if (x >= bx[i] - 4 && x <= bx[i] + SET_NT_BTN_W + 4) { *which = i; return r; }
  }
  return -1;
}
// 播报时间行: 点击某个时间片 -> 返回序号; 未命中返回 -1
static int uiSetVTimeChipHit(int x, int y) {
  int r = uiSetRowAtY(y);
  if (r != SET_ROW_VTIME) return -1;
  int ry = uiSetRowY(r);
  if (y < ry + 10 || y > ry + SET_H - 10) return -1;
  uint16_t arr[SET_VTIME_MAX];
  int cnt = uiSetParseTimes(cfg.voiceTimes, arr, SET_VTIME_MAX);
  for (int i = 0; i < cnt; ++i) {
    int cx = SET_CHIP_X0 + i * (SET_CHIP_W + SET_CHIP_GAP);
    if (x >= cx - 2 && x <= cx + SET_CHIP_W + 2) return i;
  }
  return -1;
}
// 播报时间行: 命中功能按钮 -> *which 0=选中项-30 1=选中项+30 2=添加新项 3=删除选中项
// 返回 SET_ROW_VTIME; 未命中返回 -1
static int uiSetVTimeBtnHit(int x, int y, int* which) {
  int r = uiSetRowAtY(y);
  if (r != SET_ROW_VTIME) return -1;
  int ry = uiSetRowY(r);
  if (y < ry + 10 || y > ry + SET_H - 10) return -1;
  if (x >= SET_VT_MINUS_X - 4 && x <= SET_VT_MINUS_X + SET_VT_BTN_W + 4) { *which = 0; return r; }
  if (x >= SET_VT_PLUS_X  - 4 && x <= SET_VT_PLUS_X  + SET_VT_BTN_W + 4) { *which = 1; return r; }
  if (x >= SET_VT_ADD_X   - 4 && x <= SET_VT_ADD_X   + SET_VT_ACT_W + 4) { *which = 2; return r; }
  if (x >= SET_VT_DEL_X   - 4 && x <= SET_VT_DEL_X   + SET_VT_ACT_W + 4) { *which = 3; return r; }
  return -1;
}

static void uiRender() {
  if (!gUiReady || !gPanel) return;
  if (gUiScreen == UI_SCR_SETUP)   { return; }   // 配网/连接/IP 引导画面独立绘制, 不被数据刷新覆盖
  if (gUiScreen == UI_SCR_CONNECT) { return; }
  if (gUiScreen == UI_SCR_IP)      { return; }
  if (gUiScreen == UI_SCR_SETTINGS){ return; }   // 设置界面独立绘制, 不被数据刷新覆盖
  gUiScreen = UI_SCR_DASH;
  uint32_t tDraw0 = micros();
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  for (uint8_t i = 0; i < cfg.devCount && i < MAX_DEVICES; ++i) updateStale(devData[i]);
  uint32_t tmA = micros();
  uiFillScreen(U_BG);
  uint32_t tmB = micros();
  uiTopBar(nullptr, 0);
  uint32_t tmC = micros();
  if (gUiPage == 0)      uiDrawOverviewPage();
  else if (gUiPage == 1) uiDrawBatteryPage();
  else if (gUiPage == 2) uiDrawWeatherPage();
  else if (gUiPage == 3) uiDrawCalendarPage();
  else                   uiDrawSystemInfoPage();
  uint32_t tmD = micros();
  uiDrawFooter();
  uint32_t tmE = micros();
  gDbgFillUs = tmB - tmA; gDbgTopUs = tmC - tmB; gDbgPageUs = tmD - tmC; gDbgFootUs = tmE - tmD;
  if (gUiPage == 2 && gWxAlertOpen) {
    if (gOtaUiActive || !wxView.valid || wxView.alertN == 0 || !wxView.alertTitle.length()) {
      gWxAlertOpen = false;                 // 数据失效/进入升级: 自动关闭弹框
      gWxAlertPage = 0;
      wxPopClear();
    } else {
      uiDrawWxAlertPopup();                 // 天气预警弹框叠加在天气页之上
    }
  } else if (gUiPage != 2) {
    if (gWxAlertOpen) { gWxAlertOpen = false; gWxAlertPage = 0; wxPopClear(); }   // 离开天气页自动关闭弹框
  }
  if (gOtaUiActive) uiDrawOtaOverlay();     // 升级中: 叠加进度卡片
  if (gDataMux) xSemaphoreGive(gDataMux);
  gDbgDrawUs = micros() - tDraw0;
  flushCanvas();
  gUiRenderMs = millis();
}

// 只重绘顶栏并推顶栏那一条横带 (~9ms), 用于电量/充电状态/分钟变化:
// 之前这几种变化都走整屏 flushCanvas() (~82ms, 约 5 帧), 单帧缓冲原地覆盖 + 面板扫描同时读 PSRAM,
// 会看到画面周期性「抖一下/闪一下」; 只推顶栏 53 行即可 (与 uiTopBar 填充区域一致)。
static void uiTopBarRefresh() {
  if (!gUiReady || gUiScreen != UI_SCR_DASH || gOtaUiActive) return;
  if (gUiPage == 2 && gWxAlertOpen) { uiRender(); return; }   // 天气预警弹框可能盖到顶栏 -> 整屏重绘
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  uiTopBar(nullptr, 0);                     // 内部会先填充 0..52 区域
  if (gDataMux) xSemaphoreGive(gDataMux);
  flushCanvasBand(0, 53);
}

// 分钟级刷新: 仅当分钟变化时重绘顶栏 (时间显示 HH:MM, 不显示秒), 只推顶栏横带, 不重绘整页
static void uiClockTick() {
  static int lastMin = -1;
  static uint32_t lastChkMs = 0;
  if (!gUiReady || gUiScreen != UI_SCR_DASH || gOtaUiActive) return;
  uint32_t nowMs = millis();
  if (nowMs - lastChkMs < 500) return;      // 500ms 轮询一次即可
  lastChkMs = nowMs;
  time_t t = time(nullptr);
  if (t <= 1700000000) return;              // 尚未对时
  struct tm tv = {};
  localtime_r(&t, &tv);
  int curMin = tv.tm_hour * 60 + tv.tm_min;
  if (curMin == lastMin) return;
  lastMin = curMin;
  uiTopBarRefresh();
}

// 任意交互 (触摸/翻页/翻月) 都重新开始无操作倒计时
static inline void uiMarkActivity() { gUiLastActMs = millis(); }

static void uiSetPage(uint8_t p) {
  if (gUiScreen != UI_SCR_DASH || gOtaUiActive) return;   // 升级中不切页
  if (p >= UI_PAGES) p = UI_PAGES - 1;
  uiMarkActivity();
  bool hadPopup = gWxAlertOpen;
  if (hadPopup) { gWxAlertOpen = false; gWxAlertPage = 0; wxPopClear(); }   // 切换页面时自动关闭预警弹框
  if (p == gUiPage) {
    if (hadPopup) uiRender();
    return;
  }
  gUiPage = p;
  uiRender();
}

static void uiSwitchPage(bool next) {
  if (gUiScreen != UI_SCR_DASH) return;
  uint8_t p = next ? (uint8_t)((gUiPage + 1) % UI_PAGES) : (uint8_t)((gUiPage + UI_PAGES - 1) % UI_PAGES);
  uiSetPage(p);
}

// 万年历翻月后只重绘左侧月历面板, 其余区域 (顶栏/底栏/右侧节日) 画面保持不变, 再整屏刷出
static void uiCalRedraw() {
  if (!gUiReady || gUiScreen != UI_SCR_DASH || gUiPage != 3 || gOtaUiActive) { uiRender(); return; }
  uint32_t tDraw0 = micros();
  uiDrawCalMonthPanel();
  gDbgDrawUs = micros() - tDraw0;
  flushCanvas();
}

// 万年历翻月 / 返回当月 (触摸点击处理)
static void uiCalShiftMonth(int dm) {
  uiMarkActivity();
  int y = (gCalYear >= CAL_YEAR0 && gCalYear <= CAL_YEAR1) ? gCalYear : 0;
  int m = (gCalMonth >= 1 && gCalMonth <= 12) ? gCalMonth : 0;
  if (!y || !m) {
    time_t now = time(nullptr);
    struct tm tv = {};
    if (now > 1700000000) localtime_r(&now, &tv);
    else { tv.tm_year = 126; tv.tm_mon = 0; }
    y = tv.tm_year + 1900; m = tv.tm_mon + 1;
  }
  m += dm;
  if (m < 1)  { m = 12; y--; }
  if (m > 12) { m = 1;  y++; }
  if (y < CAL_YEAR0) { y = CAL_YEAR0; m = 1; }
  if (y > CAL_YEAR1) { y = CAL_YEAR1; m = 12; }
  gCalYear = y; gCalMonth = m;
  uiCalRedraw();
}
// 返回 true 表示点击落在日历导航区域并被处理
static bool uiCalTap(int px, int py) {
  if (gUiScreen != UI_SCR_DASH || gUiPage != 3) return false;
  uiMarkActivity();
  if (py < CAL_BTN_Y || py > CAL_BTN_Y + CAL_BTN_H) return false;
  int bxs[3], bws[3];
  uiCalBtnRects(bxs, bws);
  if (px >= bxs[0] && px <= bxs[0] + bws[0]) {
    Serial.println("[TP] calendar -> prev month");
    uiCalShiftMonth(-1);
    return true;
  }
  if (px >= bxs[1] && px <= bxs[1] + bws[1]) {
    gCalYear = 0; gCalMonth = 0;     // 0 = 跟随今天 (返回当月)
    Serial.println("[TP] calendar -> today");
    uiCalRedraw();
    return true;
  }
  if (px >= bxs[2] && px <= bxs[2] + bws[2]) {
    Serial.println("[TP] calendar -> next month");
    uiCalShiftMonth(1);
    return true;
  }
  return false;
}

// ============================ 配网 / 连接 / IP引导 画面 ============================
static void uiDrawQr(int x, int y, int scale) {
  const int n = QR_SETUP_N;
  const int size = n * scale;
  const int pad = 10;
  canvas.fillRoundRect(x - pad, y - pad, size + pad * 2, size + pad * 2, 10, RGB565(0xffffff));
  for (int r = 0; r < n; ++r) {
    const char* row = QR_SETUP_ROWS[r];
    int c = 0;
    while (c < n) {
      if (row[c] == '1') {
        int c0 = c;
        while (c < n && row[c] == '1') ++c;
        canvas.fillRect(x + c0 * scale, y + r * scale, (c - c0) * scale, scale, RGB565(0x000000));
      } else {
        ++c;
      }
    }
  }
}

static void uiDrawSetupScreen() {
  if (!gUiReady) return;
  gUiScreen = UI_SCR_SETUP;
  canvas.fillSprite(U_BG);
  uiTopBar(TXT_SETUP_TITLE, U_WARN);

  uiText(UF30, U_ACC, TXT_SETUP_TITLE, 34, 86, UA_LEFT, UV_MID);

  uiText(UF24, U_TEXT, TXT_STEP1, 34, 136, UA_LEFT, UV_MID);
  uiText(UF30, U_WARN, gApSsid, 56, 176, UA_LEFT, UV_MID);

  uiText(UF24, U_TEXT, TXT_STEP2, 34, 240, UA_LEFT, UV_MID);
  uiText(UF24, U_TEXT, TXT_STEP3, 34, 288, UA_LEFT, UV_MID);

  uiText(UF24, U_OK, TXT_NOTE1, 34, 360, UA_LEFT, UV_MID);

  // 右侧: 配网网址二维码
  const int qrScale = 6;
  int qrX = UI_W - 26 - QR_SETUP_N * qrScale;
  int qrY = 128;
  uiDrawQr(qrX, qrY, qrScale);
  uiText(UF24, U_TEXT, TXT_QR_HINT, qrX + QR_SETUP_N * qrScale / 2, qrY + QR_SETUP_N * qrScale + 28, UA_CENTER, UV_MID);
  flushCanvas();
}

// 配网完成 (已连上路由器, 但 API Key / 设备尚未配置完): 居中大字显示设备 IP
static void uiDrawIpScreen() {
  if (!gUiReady) return;
  gUiScreen = UI_SCR_IP;
  gUiBatHitW = 0; gUiTimeHitW = 0;          // 本画面无顶栏, 清掉上一画面的顶栏热区
  canvas.fillSprite(U_BG);

  String ip = WiFi.localIP().toString();
  String sIp = String("IP:") + ip;
  int cx = UI_W / 2;

  uiText(UF30, U_OK, TXT_IP_DONE, cx, 58, UA_CENTER, UV_MID);
  uiText(UF30, U_ACC, String(TXT_IP_SSID) + "：" + cfg.ssid, cx, 108, UA_CENTER, UV_MID);

  canvas.fillRoundRect(40, 146, UI_W - 80, 126, 18, U_CARD);
  canvas.drawRoundRect(40, 146, UI_W - 80, 126, 18, U_ACC);
  // 整个 "IP:xxx" 用同一字体绘制, 字号按卡片宽度自动选择
  UiFontId f = uiFitFont(sIp, UI_W - 80 - 40, 100, FIT_76_38, 3);
  uiText(f, U_ACC, sIp, cx, 209, UA_CENTER, UV_MID);

  uiText(UF24, U_TEXT, TXT_IP_VISIT, cx, 314, UA_CENTER, UV_MID);
  uiText(UF24, U_WARN, TXT_IP_TODO1, cx, 356, UA_CENTER, UV_MID);
  uiText(UF20, U_MUT, TXT_IP_TODO2, cx, 406, UA_CENTER, UV_MID);
  flushCanvas();
}

static void uiDrawConnectingScreen() {
  if (!gUiReady) return;
  gUiScreen = UI_SCR_CONNECT;
  canvas.fillSprite(U_BG);
  uiTopBar(TXT_CONNECTING, U_WARN);
  uiText(UF30, U_TEXT, TXT_CONNECTING, UI_W / 2, 212, UA_CENTER, UV_MID);
  uiText(UF20, U_MUT, String("SSID: ") + cfg.ssid, UI_W / 2, 256, UA_CENTER, UV_MID);
  flushCanvas();
}

#endif // DASH_UI_H
