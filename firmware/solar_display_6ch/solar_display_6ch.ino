/*
 * 光伏智控 多设备看板 (最多 6 台设备) + 网页配网  ——  ESP32-C3 + 4.0" ST7796S (320x480 SPI) + LovyanGFX
 *
 * 功能:
 *   1) 首次上电 / Wi-Fi 连接失败 / 网页点「重新配网」 -> 开热点 SolarSetup-XXXX，
 *      手机连上后自动弹出（或浏览器打开 http://192.168.4.1）配网页面：
 *      分 4 个标签页: 实时数据 / Wi-Fi 配置 / API 配置 / 设备管理；
 *      Wi-Fi 下拉选择、API Key/服务器/刷新间隔/每台停留、最多 6 台设备 ID（可带备注名），
 *      三部分分别保存，全部齐全后自动重启。
 *   2) 正常模式: 连接路由器，每 N 秒依次调开放 API
 *        GET https://api.solarahorizon.cn/open/devices/{device_id}/data   (X-API-Key: sk_xxx)
 *      每台设备取回「全部字段」，字段名经 field_cn.h 映射为中文；屏幕按设备顺序轮播：
 *      一屏显示当前设备的所有字段（每页最多 20 个字段，2 列 x 10 行，字段多自动分页）；
 *      同一 Wi-Fi 下浏览器访问 http://设备IP/ 可看全部设备的全部字段、测试拉取、修改配置。
 *
 * 依赖库 (Arduino IDE 库管理器安装):
 *   - LovyanGFX   (lovyan03)
 *   - ArduinoJson (bblanchon, 7.x)
 * 开发板: ESP32C3 Dev Module (ESP32 Arduino Core 3.3.x)
 *   分区: Huge APP (3MB No OTA/1MB SPIFFS), USB CDC On Boot: Enabled
 *
 * 屏幕接线 (ESP32-C3, 3.3V 逻辑):
 *   屏 VCC -> 3V3     屏 GND -> GND
 *   屏 SCL/SCK -> GPIO4   屏 SDA/MOSI -> GPIO6   屏 CS -> GPIO7
 *   屏 DC/RS   -> GPIO5   屏 RES/RST  -> GPIO3   屏 BLK/LED -> GPIO10 (或直接接 3.3V)
 *   (MISO 不接；若模块 BLK 接 3.3V 不亮，把 PIN_BL 改成 -1 并检查模块背光脚定义)
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <LovyanGFX.hpp>
#include <vector>
#include <time.h>

#include "ca_bundle.h"

// ============================ 屏幕接线 ============================
static constexpr int PIN_SCK  = 4;
static constexpr int PIN_MOSI = 6;
static constexpr int PIN_MISO = -1;
static constexpr int PIN_CS   = 7;
static constexpr int PIN_DC   = 5;
static constexpr int PIN_RST  = 3;
static constexpr int PIN_BL   = 10;    // -1 表示背光不接 GPIO

// ============================ 业务常量 ============================
static constexpr uint8_t  MAX_DEVICES = 6;    // 最多 6 台设备
static constexpr uint16_t MAX_FIELDS  = 110;  // 每台设备最多显示 110 个字段 (逆变器约 94 个, 电池含单体约 81 个)
static constexpr uint8_t  COLS        = 2;
static constexpr uint8_t  ROWS        = 10;
static constexpr uint8_t  PER_PAGE    = COLS * ROWS;   // 每页 20 个字段
static constexpr int      HEADER_H    = 44;
static constexpr int      TITLE_Y     = 44;
static constexpr int      TITLE_H     = 36;
static constexpr int      BODY_Y      = 80;
static constexpr int      ROW_H       = 24;
static constexpr uint16_t C_TITLEBAR  = 0x10A4;        // 设备标题条底色
static constexpr uint16_t C_SEP       = 0x18C3;        // 字段分隔线

static constexpr const char* BASE_CN       = "api.solarahorizon.cn";
static constexpr const char* BASE_OVERSEAS = "esa-api.solarahorizon.cn";

// ============================ 颜色 (RGB565) ============================
static constexpr uint16_t C_BG     = 0x0000;
static constexpr uint16_t C_WHITE  = 0xFFFF;
static constexpr uint16_t C_LABEL  = 0x8C71;
static constexpr uint16_t C_DIM    = 0x630C;
static constexpr uint16_t C_LINE   = 0x3186;
static constexpr uint16_t C_ACCENT = 0x07FF;
static constexpr uint16_t C_OK     = 0x07E0;
static constexpr uint16_t C_WARN   = 0xFD20;
static constexpr uint16_t C_ERR    = 0xF800;

// ============================ 屏幕驱动 ============================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel;
  lgfx::Bus_SPI      _bus;
public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;   // 杜邦线 40MHz 稳妥；排线短可试 60000000
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = true;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_SCK;
      cfg.pin_mosi    = PIN_MOSI;
      cfg.pin_miso    = PIN_MISO;
      cfg.pin_dc      = PIN_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs          = PIN_CS;
      cfg.pin_rst         = PIN_RST;
      cfg.pin_busy        = -1;
      cfg.panel_width     = 320;
      cfg.panel_height    = 480;
      cfg.offset_x        = 0;
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.readable        = false;
      cfg.invert          = true;    // 颜色反了(黑底变白底)就改成 false
      cfg.rgb_order       = false;   // 红蓝反了就改成 true
      cfg.dlen_16bit      = false;
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

static LGFX lcd;

// ============================ 运行状态 ============================
enum RunMode : uint8_t { MODE_STA = 0, MODE_SETUP = 1 };

struct Config {
  String   ssid, pass, apiKey;
  String   devId[MAX_DEVICES];      // 设备 ID (device_id)
  String   devName[MAX_DEVICES];    // 备注名, 可空
  uint8_t  devCount  = 0;
  uint8_t  region    = 0;           // 0 中国, 1 海外
  uint16_t interval  = 30;          // 刷新间隔 (秒)
  uint16_t rotateSec = 8;           // 屏幕每页停留 (秒)
};

struct KV { String k, v; bool num; };

struct DeviceData {
  bool     ok = false;
  String   error;
  String   raw;
  uint32_t lastOkMs = 0;
  uint32_t dataTs = 0;              // 设备上报时间戳 (云端缓存里自带的 timestamp)
  int32_t  dataAge = -1;            // 数据距现在的秒数, -1 = 未知
  bool     stale = false;           // 数据时间戳过旧 => 设备已掉线(云端仍返回旧的缓存数据)
  std::vector<KV> fields;           // 该设备的全部字段 (已扁平化)
};

// 设备正常约每 60 秒上报一次; 超过该秒数没有新数据即视为掉线
static constexpr int32_t DATA_STALE_SEC = 180;

struct PageRef { uint8_t dev; uint16_t start; };

static Config     cfg;
static DeviceData devData[MAX_DEVICES];
static RunMode    gMode        = MODE_STA;
static bool       gServerOn    = false;
static bool       gOnline      = false;
static uint32_t   gLastOkMs    = 0;   // 最近一次有设备成功的拉取周期
static uint32_t   gRebootAt    = 0;
static String     gLastError   = "";
static String     gApSsid      = "";
static std::vector<PageRef> gPages;
static uint16_t   gPageIdx     = 0;

static Preferences prefs;
static WebServer   server(80);
static DNSServer   dns;

#include "web_page.h"   // 内嵌网页 + 中文界面文字 (UTF-8)
#include "field_cn.h"   // 字段名中文化映射 (UTF-8)

// ============================ 配置存取 (NVS) ============================
static void loadConfig() {
  prefs.begin("solar", true);
  cfg.ssid      = prefs.getString("ssid", "");
  cfg.pass      = prefs.getString("pass", "");
  cfg.apiKey    = prefs.getString("key", "");
  cfg.region    = prefs.getUChar("region", 0);
  cfg.interval  = prefs.getUShort("intv", 30);
  cfg.rotateSec = prefs.getUShort("rot", 8);
  cfg.devCount  = 0;
  for (uint8_t i = 0; i < MAX_DEVICES; ++i) {
    cfg.devId[i] = "";
    cfg.devName[i] = "";
  }
  uint8_t n = prefs.getUChar("devcnt", 0);
  if (n >= 1 && n <= MAX_DEVICES) {
    for (uint8_t i = 0; i < n; ++i) {
      String k = String("dev") + String(i);
      String m = String("name") + String(i);
      cfg.devId[i]   = prefs.getString(k.c_str(), "");
      cfg.devName[i] = prefs.getString(m.c_str(), "");
      if (cfg.devId[i].length()) cfg.devCount = i + 1;
    }
  } else {
    // 兼容旧固件: 单设备存在 "dev" 里
    String legacy = prefs.getString("dev", "");
    if (legacy.length()) {
      cfg.devId[0] = legacy;
      cfg.devCount = 1;
    }
  }
  prefs.end();
  if (cfg.interval < 3) cfg.interval = 3;   // 下限 3 秒; 小于一轮拉取耗时即连续轮询
  if (cfg.rotateSec < 3) cfg.rotateSec = 8;
}

static void saveConfig() {
  prefs.begin("solar", false);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("pass", cfg.pass);
  prefs.putString("key", cfg.apiKey);
  prefs.putUChar("region", cfg.region);
  prefs.putUShort("intv", cfg.interval);
  prefs.putUShort("rot", cfg.rotateSec);
  prefs.putUChar("devcnt", cfg.devCount);
  for (uint8_t i = 0; i < MAX_DEVICES; ++i) {
    String k = String("dev") + String(i);
    String m = String("name") + String(i);
    prefs.putString(k.c_str(), (i < cfg.devCount) ? cfg.devId[i] : String(""));
    prefs.putString(m.c_str(), (i < cfg.devCount) ? cfg.devName[i] : String(""));
  }
  prefs.end();
}

static void setForceAp(bool on) {
  prefs.begin("solar", false);
  prefs.putBool("force_ap", on);
  prefs.end();
}

static bool getForceAp() {
  prefs.begin("solar", true);
  bool v = prefs.getBool("force_ap", false);
  prefs.end();
  return v;
}

static const char* baseHost() { return cfg.region ? BASE_OVERSEAS : BASE_CN; }

// ============================ 画面: 通用 ============================
static String ellipsize(const String& s, int maxW) {
  if (lcd.textWidth(s) <= maxW) return s;
  String t = s;
  while (t.length() > 1 && lcd.textWidth(t + "..") > maxW) t.remove(t.length() - 1);
  return t + "..";
}

static void drawHeader() {
  lcd.fillRect(0, 0, 480, HEADER_H, C_BG);
  lcd.fillRect(0, 0, 6, HEADER_H, C_ACCENT);

  lcd.setFont(&lgfx::fonts::Font4);
  lcd.setTextColor(C_ACCENT, C_BG);
  lcd.drawString("SOLAR", 18, 6);

  if (cfg.devCount && !gPages.empty() && gPageIdx < gPages.size()) {
    uint8_t cur = gPages[gPageIdx].dev + 1;
    String d = String("设备 ") + String(cur) + "/" + String(cfg.devCount);
    lcd.setFont(&lgfx::fonts::efontCN_16);
    lcd.setTextColor(C_LABEL, C_BG);
    lcd.drawString(d.c_str(), 170, 13);
  }

  lcd.setFont(&lgfx::fonts::Font2);
  String s;
  uint16_t col;
  if (gMode == MODE_SETUP) {
    s = "SETUP AP";  col = C_WARN;
  } else if (WiFi.status() != WL_CONNECTED) {
    s = "WIFI...";   col = C_WARN;
  } else if (gOnline) {
    s = "OK " + String((millis() - gLastOkMs) / 1000) + "s";  col = C_OK;
  } else {
    s = "OFFLINE";   col = C_ERR;
  }
  int w = lcd.textWidth(s);
  lcd.setTextColor(col, C_BG);
  lcd.drawString(s.c_str(), 472 - w, 12);
}

static void drawWrapped(const String& s, int x, int y, int maxW, int lineH, int maxLines) {
  String line;
  int lines = 0;
  for (size_t i = 0; i < s.length() && lines < maxLines; ++i) {
    char c = s[i];
    if (c == '\r') continue;
    if (c == '\n') {
      lcd.drawString(line.c_str(), x, y + lines * lineH);
      lines++; line = "";
      continue;
    }
    String test = line + c;
    if (lcd.textWidth(test) > maxW && line.length()) {
      lcd.drawString(line.c_str(), x, y + lines * lineH);
      lines++; line = String(c);
    } else {
      line = test;
    }
  }
  if (line.length() && lines < maxLines) lcd.drawString(line.c_str(), x, y + lines * lineH);
}

static uint16_t pageCountOf(uint8_t dev) {
  size_t n = devData[dev].fields.size();
  return n ? (uint16_t)((n + PER_PAGE - 1) / PER_PAGE) : 1;
}

static void rebuildPages() {
  gPages.clear();
  for (uint8_t i = 0; i < cfg.devCount; ++i) {
    uint16_t pc = pageCountOf(i);
    for (uint16_t p = 0; p < pc; ++p) gPages.push_back({i, (uint16_t)(p * PER_PAGE)});
  }
  if (gPages.empty() || gPageIdx >= gPages.size()) gPageIdx = 0;
}

// ============================ 画面: 设备数据页 ============================
static void drawPage() {
  lcd.fillScreen(C_BG);
  lcd.drawFastHLine(0, HEADER_H, 480, C_LINE);

  if (gPages.empty()) {
    drawHeader();
    lcd.setFont(&lgfx::fonts::efontCN_16);
    lcd.setTextColor(C_LABEL, C_BG);
    lcd.drawString("尚未配置设备", 188, 160);
    return;
  }

  PageRef pg = gPages[gPageIdx];
  DeviceData& d = devData[pg.dev];

  // ---- 设备标题条 ----
  lcd.fillRect(0, TITLE_Y + 1, 480, TITLE_H - 1, C_TITLEBAR);
  lcd.setFont(&lgfx::fonts::efontCN_16);
  lcd.setTextColor(C_WHITE, C_TITLEBAR);
  String title = cfg.devName[pg.dev].length() ? cfg.devName[pg.dev] : (String("设备") + String(pg.dev + 1));
  title += "  " + cfg.devId[pg.dev];
  title = ellipsize(title, 300);
  lcd.drawString(title.c_str(), 12, TITLE_Y + 9);

  uint16_t pc  = pageCountOf(pg.dev);
  uint16_t pno = pg.start / PER_PAGE + 1;
  updateStale(d);
  bool live = d.ok && !d.stale;
  String st;
  uint16_t stCol;
  if (d.ok && d.stale)       { st = "离线";   stCol = C_ERR;  }
  else if (d.ok)             { st = "在线";   stCol = C_OK;   }
  else if (d.fields.empty()) { st = "无数据"; stCol = C_ERR;  }
  else                       { st = "离线";   stCol = C_WARN; }
  if (pc > 1) st = String(pno) + "/" + String(pc) + "  " + st;
  lcd.setTextColor(stCol, C_TITLEBAR);
  lcd.drawString(st.c_str(), 468 - lcd.textWidth(st), TITLE_Y + 9);

  // ---- 字段区 ----
  if (d.fields.empty()) {
    lcd.setFont(&lgfx::fonts::efontCN_16);
    lcd.setTextColor(C_ERR, C_BG);
    String msg = d.error.length() ? d.error : "等待首次拉取...";
    drawWrapped(msg, 20, 112, 440, 26, 5);
    drawHeader();
    return;
  }

  lcd.setFont(&lgfx::fonts::efontCN_16);
  for (uint8_t j = 0; j < PER_PAGE; ++j) {
    uint16_t idx = pg.start + j;
    if (idx >= d.fields.size()) break;
    uint8_t col = j % COLS;
    uint8_t row = j / COLS;
    int x0 = col * 240;
    int y  = BODY_Y + row * ROW_H;

    lcd.setTextColor(C_LABEL, C_BG);
    String lab = ellipsize(d.fields[idx].k, 96);
    lcd.drawString(lab.c_str(), x0 + 10, y + 4);

    lcd.setTextColor(live ? C_WHITE : C_DIM, C_BG);
    String val = ellipsize(d.fields[idx].v, 116);
    lcd.drawString(val.c_str(), x0 + 234 - lcd.textWidth(val), y + 4);

    lcd.drawFastHLine(x0 + 8, y + ROW_H - 1, 224, C_SEP);
  }
  lcd.drawFastVLine(240, BODY_Y, 320 - BODY_Y, C_LINE);
  drawHeader();
}

// ============================ 画面: 配网引导 ============================
static void drawSetupScreen() {
  lcd.fillScreen(C_BG);
  drawHeader();
  lcd.drawFastHLine(0, 44, 480, C_LINE);

  lcd.setFont(&lgfx::fonts::efontCN_24);
  lcd.setTextColor(C_ACCENT, C_BG);
  lcd.drawString(TXT_SETUP_TITLE, 24, 62);

  lcd.setFont(&lgfx::fonts::efontCN_16);
  lcd.setTextColor(C_LABEL, C_BG);
  lcd.drawString(TXT_STEP1, 24, 112);

  lcd.setFont(&lgfx::fonts::efontCN_24);
  lcd.setTextColor(C_WHITE, C_BG);
  lcd.drawString(gApSsid.c_str(), 44, 136);

  lcd.setFont(&lgfx::fonts::efontCN_16);
  lcd.setTextColor(C_WHITE, C_BG);
  lcd.drawString(TXT_STEP2, 24, 186);

  lcd.setTextColor(C_LABEL, C_BG);
  lcd.drawString(TXT_STEP3, 24, 214);

  lcd.setTextColor(C_DIM, C_BG);
  lcd.drawString(TXT_NOTE1, 24, 262);
  lcd.drawString(TXT_NOTE2, 24, 288);
}

static void drawConnectingScreen() {
  lcd.fillScreen(C_BG);
  drawHeader();
  lcd.drawFastHLine(0, 44, 480, C_LINE);
  lcd.setFont(&lgfx::fonts::efontCN_24);
  lcd.setTextColor(C_WHITE, C_BG);
  lcd.drawString(TXT_CONNECTING, 126, 146);
  lcd.setFont(&lgfx::fonts::efontCN_16);
  lcd.setTextColor(C_LABEL, C_BG);
  lcd.drawString("SSID: " + cfg.ssid, 150, 190);
}

// ============================ 开放 API 拉取 ============================
static String fmtDouble(double d) {
  char buf[32];
  if (d == (double)(long long)d && fabs(d) < 1e15) {
    snprintf(buf, sizeof(buf), "%lld", (long long)d);
    return String(buf);
  }
  snprintf(buf, sizeof(buf), "%.2f", d);
  String s(buf);
  while (s.endsWith("0")) s.remove(s.length() - 1);
  if (s.endsWith(".")) s.remove(s.length() - 1);
  return s;
}

static void flattenJson(JsonVariant v, const String& prefix, std::vector<KV>& out) {
  if (out.size() >= MAX_FIELDS) return;
  if (v.is<JsonObject>()) {
    for (JsonPair kv : v.as<JsonObject>()) {
      if (out.size() >= MAX_FIELDS) break;
      String key = kv.key().c_str();
      String full = prefix.length() ? prefix + "." + key : key;
      flattenJson(kv.value(), full, out);
    }
  } else if (v.is<JsonArray>()) {
    // 数组展开为 prefix.1, prefix.2 ... (如 cellVoltages -> 单体电压 1..16)
    uint16_t idx = 1;
    for (JsonVariant item : v.as<JsonArray>()) {
      if (out.size() >= MAX_FIELDS) break;
      flattenJson(item, prefix + "." + String(idx), out);
      idx++;
    }
  } else if (v.is<const char*>()) {
    String s = v.as<const char*>();
    s.trim();
    if (s.length() && s.length() <= 32) out.push_back({cnFieldName(prefix), s, false});
  } else if (v.is<bool>()) {
    out.push_back({cnFieldName(prefix), v.as<bool>() ? "是" : "否", false});
  } else if (v.is<long long>()) {
    out.push_back({cnFieldName(prefix), String(v.as<long long>()), true});
  } else if (v.is<double>()) {
    out.push_back({cnFieldName(prefix), fmtDouble(v.as<double>()), true});
  }
}

// 返回 true 表示 HTTP 200 拿到 payload；否则 err 里是原因（payload 仍可能是错误响应体）
static bool apiFetch(WiFiClientSecure& client, const String& key, const String& deviceId,
                     const String& base, String& payload, String& err) {
  payload = "";
  err = "";
  HTTPClient https;
  https.setConnectTimeout(6000);
  https.setTimeout(10000);
  String url = String("https://") + base + "/open/devices/" + deviceId + "/data";
  if (!https.begin(client, url)) { err = "HTTPClient 初始化失败"; return false; }
  https.addHeader("X-API-Key", key);
  https.addHeader("Accept", "application/json");

  int code = https.GET();
  if (code <= 0) {
    err = String("连接失败: ") + HTTPClient::errorToString(code);
    https.end();
    return false;
  }
  payload = https.getString();
  https.end();
  if (code == 200) return true;

  if (code == 401)      err = "API Key 无效或未提供 (401)";
  else if (code == 403) err = "非高级会员 / 会员已过期 / 账户被暂停 (403)";
  else if (code == 404) err = "设备不存在或不在你的账号下 (404)";
  else                  err = String("HTTP ") + code;
  String brief = payload;
  brief.replace("\n", " ");
  if (brief.length() > 160) brief = brief.substring(0, 160);
  if (brief.length()) err += " " + brief;
  return false;
}

// 系统时间是否已通过 NTP 同步 (未同步时无法判断数据新旧)
static bool clockValid() { return time(nullptr) > 1700000000; }

// 用数据自带时间戳刷新"数据年龄", 判断设备是否掉线
static void updateStale(DeviceData& d) {
  time_t now = time(nullptr);
  if (d.dataTs && now > 1700000000) {
    int64_t diff = (int64_t)now - (int64_t)d.dataTs;
    if (diff < 0) diff = 0;
    if (diff > 315360000LL) diff = 315360000LL;
    d.dataAge = (int32_t)diff;
    d.stale = (d.dataAge > DATA_STALE_SEC);
  } else {
    d.dataAge = -1;
    d.stale = false;
  }
}

// "2026-12-22 19:09:17" (北京时间) -> epoch 秒, 失败返回 0
static uint32_t parseTimeStr(const char* s) {
  if (!s) return 0;
  int Y, M, D, h, m, sc;
  if (sscanf(s, "%d-%d-%d %d:%d:%d", &Y, &M, &D, &h, &m, &sc) != 6) return 0;
  struct tm tmv = {};
  tmv.tm_year = Y - 1900; tmv.tm_mon = M - 1; tmv.tm_mday = D;
  tmv.tm_hour = h; tmv.tm_min = m; tmv.tm_sec = sc; tmv.tm_isdst = 0;
  time_t t = mktime(&tmv);
  return (t > 1700000000) ? (uint32_t)t : 0;
}

// 解析一个设备返回: 取 data.data 的全部字段 (扁平化, 最多 MAX_FIELDS 个)
// outTs: 设备数据自带的上报时间戳 (data.data.timestamp, 缺失时回退解析 data.data.time)
static bool parsePayload(const String& payload, std::vector<KV>& out, String& err, uint32_t& outTs) {
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, payload);
  if (e) { err = String("JSON 解析失败: ") + e.c_str(); return false; }

  int code = doc["code"] | 0;
  if (code != 200) {
    const char* msg = doc["message"] | "";
    err = String("业务码 ") + code + (msg[0] ? String(": ") + msg : "");
    return false;
  }
  JsonObject data = doc["data"]["data"].as<JsonObject>();
  out.clear();
  outTs = 0;
  if (data) {
    outTs = (uint32_t)(data["timestamp"] | 0LL);
    if (!outTs) outTs = parseTimeStr(data["time"] | "");
    flattenJson(data, "", out);
  }
  if (out.empty()) { err = "设备暂无上报数据 (data 为空)"; return false; }
  return true;
}

// 等待期间继续响应网页请求, 避免拉取多台设备时页面卡死
static void idleDelay(uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    if (gServerOn) server.handleClient();
    delay(5);
  }
}

static bool pollDevice(WiFiClientSecure& client, uint8_t i) {
  DeviceData& d = devData[i];
  String payload, err;
  bool ok = apiFetch(client, cfg.apiKey, cfg.devId[i], baseHost(), payload, err);
  // 开放 API 限频: 每秒最多请求一次, 触发 429 时等 1.4 秒重试一次
  if (!ok && payload.indexOf("429") >= 0) {
    Serial.printf("[POLL] %s 429 rate limited, retry after 1.4s\n", cfg.devId[i].c_str());
    idleDelay(1400);
    ok = apiFetch(client, cfg.apiKey, cfg.devId[i], baseHost(), payload, err);
  }
  if (ok) {
    std::vector<KV> fields;
    uint32_t dataTs = 0;
    ok = parsePayload(payload, fields, err, dataTs);
    if (ok) {
      d.fields.swap(fields);
      d.dataTs = dataTs;
    }
  }
  if (payload.length() > 1200) payload = payload.substring(0, 1200) + "\n...(截断)";
  d.raw = payload;

  if (!ok) {
    d.ok = false;
    d.error = err;
    Serial.printf("[POLL] %u/%u %s fail: %s\n", i + 1, cfg.devCount, cfg.devId[i].c_str(), err.c_str());
    return false;
  }
  d.ok = true;
  d.error = "";
  d.lastOkMs = millis();
  updateStale(d);
  Serial.printf("[POLL] %u/%u %s ok, %u fields, dataAge=%ds%s, heap=%u\n",
                i + 1, cfg.devCount, cfg.devId[i].c_str(),
                (unsigned)d.fields.size(), (int)d.dataAge,
                d.stale ? " [STALE/离线]" : "",
                (unsigned)ESP.getFreeHeap());
  for (auto& kv : d.fields) Serial.printf("   %s = %s\n", kv.k.c_str(), kv.v.c_str());
  return true;
}

// 依次拉取所有已配置设备; 设备之间让出 CPU 处理网页请求
static uint8_t pollAll() {
  uint8_t okCount = 0;
  gLastError = "";
  WiFiClientSecure client;
  client.setCACert(CA_BUNDLE);
  client.setHandshakeTimeout(12);
  uint32_t nextSlot = millis();          // 下一次请求允许发出的最早时刻
  for (uint8_t i = 0; i < cfg.devCount; ++i) {
    if (gServerOn) server.handleClient();
    if (pollDevice(client, i)) {
      okCount++;
    } else if (!gLastError.length()) {
      gLastError = String("设备") + String(i + 1) + ": " + devData[i].error;
    }
    if (i + 1 < cfg.devCount) {
      // 限频: 每秒最多请求一次。按"请求发出时刻"间隔 1.2 秒排程(1.05s 实测偶尔会被 429),
      // 而不是每次响应后再固定等 1.1 秒, 一轮约 6.6 秒。
      nextSlot += 1200;
      uint32_t t = millis();
      if ((int32_t)(nextSlot - t) > 0) idleDelay(nextSlot - t);
      else nextSlot = t;
    }
  }
  client.stop();
  gOnline = (okCount > 0);
  if (gOnline) gLastOkMs = millis();
  Serial.printf("[POLL] cycle done, ok=%u/%u, heap=%u\n",
                okCount, cfg.devCount, (unsigned)ESP.getFreeHeap());
  return okCount;
}

// ============================ 网页接口 ============================
static void sendJson(int code, JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json; charset=utf-8", out);
}

static void sendResult(int code, bool ok, const String& error) {
  JsonDocument doc;
  doc["ok"] = ok;
  if (error.length()) doc["error"] = error;
  sendJson(code, doc);
}

static void handleStatus() {
  JsonDocument doc;
  bool wifi = (WiFi.status() == WL_CONNECTED);
  doc["mode"]     = (gMode == MODE_SETUP) ? "setup" : "sta";
  doc["wifi"]     = wifi;
  doc["online"]   = gOnline;
  doc["age"]      = gOnline ? (int)((millis() - gLastOkMs) / 1000) : -1;
  doc["ip"]       = wifi ? WiFi.localIP().toString() : String("");
  doc["ssid"]     = cfg.ssid;
  doc["rssi"]     = wifi ? WiFi.RSSI() : 0;
  doc["apssid"]   = gApSsid;
  doc["error"]    = gLastError;
  doc["apikey"]   = cfg.apiKey;
  doc["region"]   = cfg.region;
  doc["interval"] = cfg.interval;
  doc["rotate"]   = cfg.rotateSec;
  doc["devcount"] = cfg.devCount;
  doc["ntp"]      = clockValid();
  doc["stale_thr"] = DATA_STALE_SEC;

  JsonArray devs = doc["devs"].to<JsonArray>();
  for (uint8_t i = 0; i < cfg.devCount; ++i) {
    DeviceData& d = devData[i];
    updateStale(d);
    JsonObject o = devs.add<JsonObject>();
    o["id"]    = cfg.devId[i];
    o["name"]  = cfg.devName[i];
    o["ok"]    = d.ok;
    o["error"] = d.error;
    o["age"]   = d.lastOkMs ? (int)((millis() - d.lastOkMs) / 1000) : -1;
    o["stale"] = d.stale;         // true = 云端有返回但设备早已停止上报 => 掉线
    o["data_age"] = d.dataAge;    // 设备最后一次上报距今秒数, -1=未知
    o["data_ts"]  = d.dataTs;     // 设备上报时间戳
    JsonArray fs = o["fields"].to<JsonArray>();
    for (auto& kv : d.fields) {
      JsonObject f = fs.add<JsonObject>();
      f["k"] = kv.k;
      f["v"] = kv.v;
    }
    o["raw"] = d.raw;
  }
  sendJson(200, doc);
}

static void handleScan() {
  int n = WiFi.scanNetworks(false, false);
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  String seen[20];
  int cnt = 0;
  for (int i = 0; i < n && cnt < 20; ++i) {
    String s = WiFi.SSID(i);
    if (!s.length()) continue;
    bool dup = false;
    for (int k = 0; k < cnt; ++k) if (seen[k] == s) { dup = true; break; }
    if (dup) continue;
    seen[cnt++] = s;
    JsonObject o = arr.add<JsonObject>();
    o["s"] = s;
    o["r"] = WiFi.RSSI(i);
    o["e"] = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
  }
  WiFi.scanDelete();
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json; charset=utf-8", out);
}

// 保存后统一回复: Wi-Fi / API / 设备 三部分都齐全才重启, 否则留在当前模式继续配置
static void replySaved() {
  saveConfig();
  setForceAp(false);
  bool done = cfg.ssid.length() && cfg.apiKey.length() && cfg.devCount > 0;
  JsonDocument doc;
  doc["ok"] = true;
  doc["reboot"] = done;
  JsonArray miss = doc["missing"].to<JsonArray>();
  if (!cfg.ssid.length())   miss.add("Wi-Fi");
  if (!cfg.apiKey.length()) miss.add("API Key");
  if (!cfg.devCount)        miss.add("设备 ID");
  sendJson(200, doc);
  if (done) gRebootAt = millis() + 900;
}

static void handleWifi() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  String ssid = doc["ssid"] | ""; ssid.trim();
  String pass = doc["pass"] | "";
  if (!ssid.length() || ssid.length() > 32) { sendResult(400, false, "Wi-Fi 名称不能为空且不超过 32 字符"); return; }
  if (pass.length() > 64)                   { sendResult(400, false, "Wi-Fi 密码过长"); return; }
  cfg.ssid = ssid;
  cfg.pass = pass;
  replySaved();
}

static void handleApi() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  String key = doc["api_key"] | ""; key.trim();
  int region   = doc["region"]   | 0;
  int interval = doc["interval"] | 30;
  int rotate   = doc["rotate"]   | 8;
  if (!key.startsWith("sk_") || key.length() < 20) { sendResult(400, false, "API Key 格式不对（应为 sk_ + 48 位十六进制）"); return; }
  if (key.length() > 100) { sendResult(400, false, "API Key 过长"); return; }
  if (interval < 3) interval = 3;
  if (interval > 3600) interval = 3600;
  if (rotate < 3) rotate = 3;
  if (rotate > 120) rotate = 120;
  cfg.apiKey = key;
  cfg.region = region ? 1 : 0;
  cfg.interval = (uint16_t)interval;
  cfg.rotateSec = (uint16_t)rotate;
  replySaved();
}

static void handleDevices() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  JsonArray arr = doc["devices"].as<JsonArray>();
  if (!arr) { sendResult(400, false, "缺少设备列表"); return; }
  String ids[MAX_DEVICES], names[MAX_DEVICES];
  uint8_t cnt = 0;
  for (JsonObject o : arr) {
    String id = o["id"]   | ""; id.trim();
    String nm = o["name"] | ""; nm.trim();
    if (!id.length()) continue;                    // 空行忽略
    if (id.length() > 64) { sendResult(400, false, "设备 ID 过长（最多 64 字符）"); return; }
    if (nm.length() > 20) nm = nm.substring(0, 20);
    if (cnt >= MAX_DEVICES) { sendResult(400, false, "最多只能添加 6 台设备"); return; }
    ids[cnt] = id; names[cnt] = nm; cnt++;
  }
  if (cnt == 0) { sendResult(400, false, "请至少填写 1 个设备 ID"); return; }
  for (uint8_t i = 0; i < cnt; ++i) {
    for (uint8_t j = i + 1; j < cnt; ++j) {
      if (ids[i] == ids[j]) { sendResult(400, false, String("设备 ID 重复: ") + ids[i]); return; }
    }
  }
  cfg.devCount = cnt;
  for (uint8_t i = 0; i < MAX_DEVICES; ++i) {
    cfg.devId[i]   = (i < cnt) ? ids[i] : String();
    cfg.devName[i] = (i < cnt) ? names[i] : String();
  }
  replySaved();
}

static void handleProbe() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }

  if (gMode != MODE_STA || WiFi.status() != WL_CONNECTED) {
    sendResult(200, false, "设备当前在配网模式，尚未联网：先填好 Wi-Fi 与 API Key 保存，重启连上路由器后再测试字段");
    return;
  }
  String key = doc["api_key"] | ""; key.trim();
  int region = doc["region"] | 0;
  JsonArray arr = doc["devices"].as<JsonArray>();
  if (!key.length() || !arr || arr.size() == 0) {
    sendResult(200, false, "请先填写 API Key 和至少一个设备 ID");
    return;
  }

  WiFiClientSecure client;
  client.setCACert(CA_BUNDLE);
  client.setHandshakeTimeout(12);

  JsonDocument r;
  JsonArray res = r["results"].to<JsonArray>();
  bool anyOk = false;
  uint8_t n = 0;
  for (JsonVariant v : arr) {
    if (n >= MAX_DEVICES) break;
    String dev = v.as<String>(); dev.trim();
    if (!dev.length()) continue;
    if (n > 0) delay(1100);   // 限频: 每秒最多请求一次
    n++;
    String payload, err;
    bool ok = apiFetch(client, key, dev, region ? BASE_OVERSEAS : BASE_CN, payload, err);
    JsonObject o = res.add<JsonObject>();
    o["id"] = dev;
    o["ok"] = ok;
    if (!ok) o["error"] = err;
    if (ok) {
      std::vector<KV> fields;
      String perr;
      uint32_t pts = 0;
      if (parsePayload(payload, fields, perr, pts)) {
        o["data_ts"] = pts;
        if (pts && clockValid()) {
          long long a = (long long)time(nullptr) - (long long)pts;
          if (a < 0) a = 0;
          o["data_age"] = (long)a;
          o["stale"] = (a > DATA_STALE_SEC);
        }
        JsonArray fs = o["fields"].to<JsonArray>();
        for (auto& kv : fields) {
          JsonObject f = fs.add<JsonObject>();
          f["k"] = kv.k;
          f["v"] = kv.v;
        }
      } else {
        o["parse_error"] = perr;
      }
    }
    String raw = payload;
    if (raw.length() > 1200) raw = raw.substring(0, 1200) + "\n...(截断)";
    o["raw"] = raw;
    anyOk = anyOk || ok;
  }
  client.stop();
  r["ok"] = anyOk;
  sendJson(200, r);
}

static void handleReboot() {
  sendResult(200, true, "");
  gRebootAt = millis() + 600;
}

static void handleSetup() {
  setForceAp(true);
  sendResult(200, true, "");
  gRebootAt = millis() + 600;
}

static void handleNotFound() {
  String uri = server.uri();
  if (uri.startsWith("/api/")) { sendResult(404, false, "not found"); return; }
  if (gMode == MODE_SETUP) {
    if (uri == "/" || uri == "/index.html") {
      server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
    } else {
      //  captive portal: 任何探测地址都跳到配置页
      server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
      server.send(302, "text/plain", "");
    }
    return;
  }
  if (uri == "/" || uri == "/index.html") { server.send_P(200, "text/html; charset=utf-8", PAGE_HTML); return; }
  server.send(404, "text/plain", "not found");
}

static void setupWebRoutes() {
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/scan",   HTTP_GET, handleScan);
  server.on("/api/wifi",    HTTP_POST, handleWifi);
  server.on("/api/api",     HTTP_POST, handleApi);
  server.on("/api/devices", HTTP_POST, handleDevices);
  server.on("/api/probe",  HTTP_POST, handleProbe);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/api/setup",  HTTP_POST, handleSetup);
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PAGE_HTML); });
  server.onNotFound(handleNotFound);
}

static void startWeb() {
  if (!gServerOn) { server.begin(); gServerOn = true; }
}

// ============================ 模式切换 ============================
static bool connectSTA(uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  uint32_t t0 = millis();
  while (millis() - t0 < timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) {
      // 联网后同步时间: 用于比对设备数据自带的时间戳, 判断设备是否掉线
      configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com", "pool.ntp.org");
      delay(150);
      return true;
    }
    delay(100);
  }
  return false;
}

static void startSetupAP() {
  gMode = MODE_SETUP;
  gPages.clear();
  char suffix[8];
  snprintf(suffix, sizeof(suffix), "%04X", (unsigned)(ESP.getEfuseMac() & 0xFFFF));  // MAC 后 2 字节
  gApSsid = String("SolarSetup-") + suffix;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(gApSsid.c_str());    // 开放热点，无需密码
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());
  startWeb();
  drawSetupScreen();
  Serial.printf("[AP] ssid=%s  url=http://%s/\n", gApSsid.c_str(), WiFi.softAPIP().toString().c_str());
}

// ============================ setup / loop ============================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[BOOT] solar multi-device dashboard (up to 6 devices)");
  loadConfig();

  if (PIN_BL >= 0) {
    pinMode(PIN_BL, OUTPUT);
    digitalWrite(PIN_BL, HIGH);
  }
  lcd.init();
  lcd.setRotation(1);              // 横屏 480 x 320
  lcd.fillScreen(C_BG);

  setupWebRoutes();

  bool configured = cfg.ssid.length() && cfg.apiKey.length() && cfg.devCount > 0;
  if (!configured || getForceAp()) {
    Serial.println("[SYS] not configured or force setup -> AP mode");
    startSetupAP();
    return;
  }

  gMode = MODE_STA;
  drawConnectingScreen();
  if (!connectSTA(15000)) {
    Serial.println("[WIFI] connect timeout -> AP mode");
    startSetupAP();
    return;
  }
  Serial.printf("[WIFI] connected, ip=%s, heap=%u\n", WiFi.localIP().toString().c_str(), (unsigned)ESP.getFreeHeap());
  startWeb();
  // 首次拉取在 loop 中立即触发
}

void loop() {
  static uint32_t lastWifiTry = 0, lastFetch = 0, lastHeader = 0, lastPageMs = 0;
  uint32_t now = millis();

  if (gRebootAt && (int32_t)(now - gRebootAt) >= 0) {
    Serial.println("[SYS] rebooting...");
    delay(50);
    ESP.restart();
  }

  if (gServerOn) server.handleClient();
  if (gMode == MODE_SETUP) dns.processNextRequest();

  if (gMode == MODE_STA) {
    if (WiFi.status() != WL_CONNECTED) {
      if (now - lastWifiTry > 10000) {
        lastWifiTry = now;
        WiFi.disconnect();
        WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
      }
    } else if (lastFetch == 0 || now - lastFetch >= (uint32_t)cfg.interval * 1000UL) {
      lastFetch = now;
      pollAll();
      rebuildPages();
      drawPage();
      lastPageMs = millis();
      now = millis();
    } else if (gPages.size() > 1 && now - lastPageMs >= (uint32_t)cfg.rotateSec * 1000UL) {
      lastPageMs = now;
      gPageIdx = (gPageIdx + 1) % gPages.size();
      drawPage();
    }
    if (now - lastHeader >= 500) {
      lastHeader = now;
      drawHeader();
    }
  }
  delay(2);
}
