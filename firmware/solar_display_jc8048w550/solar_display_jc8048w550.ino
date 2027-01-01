/*
 * 光伏智控 多设备看板 (最多 6 台设备) + 网页配网 —— JC8048W550 (5.0" 800x480) + ESP32-S3 + GT911 触摸
 *
 * 硬件 (见桌面 JC8048W550-C3774 规格书 / 官方 Arduino 示例):
 *   - 主控 ESP32-S3-WROOM-1 (16MB Flash + 8MB OPI PSRAM), 5V 供电
 *   - 显示屏 ST7262 IPS 800x480, 16 位 RGB565 并口 (ESP32-S3 LCD_CAM RGB 外设)
 *       DE=40  VSYNC=41  HSYNC=39  PCLK=42  BL=2
 *       R0..R4 = 45,48,47,21,14   G0..G5 = 5,6,7,15,16,4   B0..B4 = 8,3,46,9,1
 *       时序: hsync 8/4/8, vsync 8/4/8, pclk_active_neg=1, PCLK 12MHz
 *   - 触摸 GT911 (电容): I2C SDA=19 SCL=20 RST=38, 支持左右滑动切页
 *   - TF 卡: CS=10 SCK=12 MISO=11 MOSI=13 (本固件未用)
 *   - 音频 I2S: DOUT=17 BCLK=0 LRC=18 (16kHz 单声道 u-law 语音播报)
 *   - 背光: BL=2 (LEDC PWM 调光)
 *
 * 功能 (与原 ESP32-C3 + 4.0" 版一致):
 *   1) 首次上电 / 修改 Wi-Fi 后连接失败 / 网页点「重新配网」 -> 开放热点 XIYUAN-GFZN,
 *      手机连上后自动弹出配网页面 (captive portal, 或手动访问 http://192.168.4.1):
 *      Wi-Fi 配置 / API 配置 / 设备管理 / 看板 / 实时数据 五个标签页, 右侧显示配网网址二维码。
 *      配网模式仅需填 Wi-Fi; 保存后重启连路由器, 屏幕居中大字显示设备 IP,
 *      用同一 Wi-Fi 下的手机/电脑访问该 IP 完成 API Key 填写与设备绑定, 之后屏幕切到看板。
 *   2) 正常模式: 连路由器, 每 N 秒依次调开放 API
 *        GET https://api.solarahorizon.cn/open/devices/{device_id}/data   (X-API-Key: sk_xxx)
 *      设备自带时间戳超过 180 秒未更新判为掉线; 同一 Wi-Fi 下浏览器访问设备 IP 可看全部数据/配置。
 *   3) 屏幕显示网页版「看板」内容, 分 2 页, 左右滑动切换 (底部页码点亦可点选):
 *      第 1 页: 逆变一体机 (发电/负载/温度/PV1/PV2 + 电池容量大字/电压/电流/功率) + 电表
 *      第 2 页: 电池组 (2x2 面板: 电池电压/电池功率 + 剩余电量大字)
 *      电量配色: 0-30 红, 31-60 黄, 61-100 绿; 掉线设备面板红框/数值置灰。
 *   调试: GET /api/screen 返回当前画布原始 RGB565 (800x480x2), GET /api/page?n=0|1 切页。
 *
 * 依赖库 (Arduino IDE 或 arduino-cli --library 指定):
 *   - LovyanGFX   (lovyan03)  仅用其离屏画布 LGFX_Sprite 做中文渲染
 *   - ArduinoJson (bblanchon, 7.x)
 *   RGB 显示直接用 ESP32 Arduino Core 自带的 esp_lcd (esp_lcd_panel_rgb.h), 无需额外显示库。
 *
 * 开发板: ESP32S3 Dev Module
 *   USB CDC On Boot: Disabled (日志走 UART0/CH340; GPIO19/20 留给触摸 I2C)
 *   Flash Size: 16MB, PSRAM: OPI PSRAM, Partition Scheme: Huge APP (3MB No OTA)
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <LovyanGFX.hpp>
#include <Wire.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <esp_heap_caps.h>
#include <vector>
#include <new>
#include <cstdlib>
#include <time.h>
#include <driver/i2s_std.h>

#include "ca_bundle.h"

// ============================ 屏幕/触摸 接线 (JC8048W550) ============================
static constexpr int PIN_LCD_BL    = 2;
static constexpr int PIN_LCD_DE    = 40;
static constexpr int PIN_LCD_VSYNC = 41;
static constexpr int PIN_LCD_HSYNC = 39;
static constexpr int PIN_LCD_PCLK  = 42;
// RGB565 数据线 (esp_lcd 约定: d0..d4=B0..B4, d5..d10=G0..G5, d11..d15=R0..R4)
static constexpr int PIN_LCD_B0 = 8,  PIN_LCD_B1 = 3,  PIN_LCD_B2 = 46, PIN_LCD_B3 = 9,  PIN_LCD_B4 = 1;
static constexpr int PIN_LCD_G0 = 5,  PIN_LCD_G1 = 6,  PIN_LCD_G2 = 7,  PIN_LCD_G3 = 15, PIN_LCD_G4 = 16, PIN_LCD_G5 = 4;
static constexpr int PIN_LCD_R0 = 45, PIN_LCD_R1 = 48, PIN_LCD_R2 = 47, PIN_LCD_R3 = 21, PIN_LCD_R4 = 14;

static constexpr int TP_SDA = 19;
static constexpr int TP_SCL = 20;
static constexpr int TP_RST = 38;

// 音频 I2S 功放引脚 (与官方 HAL.h 一致)
static constexpr int I2S_DOUT = 17;
static constexpr int I2S_BCLK = 0;
static constexpr int I2S_LRC  = 18;

// 前置声明 (arduino 自动原型插在文件开头, 早于下方结构体定义, 需要提前声明类型)
struct KV;
struct DeviceData;

// ============================ PSRAM 常驻小字符串 ============================
// 设备字段 / 原始返回 / 预警正文这类"一直占着"的文本以前全在内部 RAM 堆里, 几百个小块把可用堆压到 ~60KB。
// 这里把字符内容分配到 PSRAM (分配失败自动回退内部堆), 内部 RAM 里每个字符串只留 8 字节头。
// 只实现业务里用到的 String 子集, 语义与 Arduino String 一致 (拷贝 = 深拷贝)。
class PStr {
public:
  // PSRAM 分配 (失败回退内部堆); 也供 PsramAlloc / 其它常驻缓冲复用
  static void* allocRaw(size_t n) {
    void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) p = heap_caps_malloc(n, MALLOC_CAP_8BIT);
    return p;
  }
private:
  char*    p_   = nullptr;
  uint16_t len_ = 0;
  uint16_t cap_ = 0;
  void assign(const char* s, size_t n) {
    if (!s) { s = ""; n = 0; }
    if (n > 65535) n = 65535;
    if (n == 0) { if (p_) p_[0] = 0; len_ = 0; return; }   // 清空但保留已分配缓冲, 下次复用
    if (cap_ < n + 1) {
      char* np = (char*)PStr::allocRaw(n + 1);
      if (!np) { len_ = 0; return; }
      if (p_) heap_caps_free(p_);
      p_ = np; cap_ = (uint16_t)(n + 1);
    }
    memcpy(p_, s, n);
    p_[n] = 0;
    len_ = (uint16_t)n;
  }
public:
  PStr() {}
  PStr(const char* s) { assign(s, s ? strlen(s) : 0); }
  PStr(const String& s) { assign(s.c_str(), s.length()); }
  PStr(const PStr& o) { assign(o.c_str(), o.len_); }
  PStr(PStr&& o) noexcept : p_(o.p_), len_(o.len_), cap_(o.cap_) { o.p_ = nullptr; o.len_ = 0; o.cap_ = 0; }
  ~PStr() { if (p_) heap_caps_free(p_); }
  PStr& operator=(const PStr& o) { if (this != &o) assign(o.c_str(), o.len_); return *this; }
  PStr& operator=(PStr&& o) noexcept {
    if (this != &o) {
      if (p_) heap_caps_free(p_);
      p_ = o.p_; len_ = o.len_; cap_ = o.cap_;
      o.p_ = nullptr; o.len_ = 0; o.cap_ = 0;
    }
    return *this;
  }
  PStr& operator=(const char* s) { assign(s, s ? strlen(s) : 0); return *this; }
  PStr& operator=(const String& s) { assign(s.c_str(), s.length()); return *this; }
  const char* c_str() const { return p_ ? p_ : ""; }
  size_t length() const { return len_; }
  void truncate(size_t n) { if (n < len_) { len_ = (uint16_t)n; p_[len_] = 0; } }
  bool startsWith(const char* pre) const {
    size_t n = pre ? strlen(pre) : 0;
    return n <= len_ && memcmp(c_str(), pre, n) == 0;
  }
  bool operator==(const char* s) const { return strcmp(c_str(), s ? s : "") == 0; }
  bool operator==(const String& s) const { return strcmp(c_str(), s.c_str()) == 0; }
  bool operator!=(const char* s) const { return !(*this == s); }
  operator String() const { return String(c_str()); }
};

// 用 PSRAM 分配元素的 std::vector 分配器 (给常驻字段表用)
template <typename T>
struct PsramAlloc {
  using value_type = T;
  PsramAlloc() noexcept = default;
  template <typename U> PsramAlloc(const PsramAlloc<U>&) noexcept {}
  template <typename U> struct rebind { using other = PsramAlloc<U>; };
  T* allocate(std::size_t n) {
    void* p = PStr::allocRaw(n * sizeof(T));
    if (!p) std::abort();
    return (T*)p;
  }
  void deallocate(T* p, std::size_t) noexcept { if (p) heap_caps_free(p); }
  template <typename U> bool operator==(const PsramAlloc<U>&) const noexcept { return true; }
  template <typename U> bool operator!=(const PsramAlloc<U>&) const noexcept { return false; }
};

struct KV { PStr k, v; bool num; };
using KvVec = std::vector<KV, PsramAlloc<KV>>;


// ============================ 业务常量 ============================
static constexpr uint8_t  MAX_DEVICES = 6;    // 最多 6 台设备
static constexpr uint16_t MAX_FIELDS  = 110;  // 每台设备最多显示 110 个字段 (逆变器约 94 个, 电池含单体约 81 个)
static constexpr uint8_t  MAX_WIFI    = 5;    // 最多记住 5 组 Wi-Fi 账号密码

static constexpr const char* BASE_CN       = "api.solarahorizon.cn";
static constexpr const char* BASE_OVERSEAS = "esa-api.solarahorizon.cn";

// ============================ 屏幕: ESP-IDF RGB 面板 + LovyanGFX 离屏画布 ============================
// 画布负责所有中文/图形渲染 (800x480 RGB565, 放 PSRAM), 画完由 flushCanvas() 推到 RGB 面板。
static esp_lcd_panel_handle_t gPanel  = nullptr;
static bool                   gUiReady = false;
static lgfx::LGFX_Sprite      canvas;
static uint16_t*              gPanelFb = nullptr;    // RGB 面板帧缓冲 0 (PSRAM)
static uint16_t*              gPanelFb2 = nullptr;   // RGB 面板帧缓冲 1 (PSRAM, 双缓冲用)
static int8_t                 gPanelFbCur = 0;       // 当前在扫描的帧缓冲下标 (与驱动 cur_fb_index 同步)
static uint32_t               gDbgDrawUs = 0, gDbgFlushUs = 0, gDbgSwapUs = 0, gDbgPushUs = 0;   // 渲染耗时诊断 (us)
static bool                   gRot180 = false;      // 屏幕内容旋转 180° (网页「显示语音」开关): 绘制时由画布 setRotation(2) + ui_text 坐标翻转实现
static volatile bool          gRotDirty = false;    // 旋转设置变更, 等待 loop 任务重绘/重刷

static bool initRgbPanel() {
  esp_lcd_rgb_panel_config_t c = {};
  c.clk_src = LCD_CLK_SRC_PLL160M;
  c.timings.pclk_hz            = 12 * 1000 * 1000;
  c.timings.h_res              = 800;
  c.timings.v_res              = 480;
  c.timings.hsync_pulse_width  = 4;
  c.timings.hsync_back_porch   = 8;
  c.timings.hsync_front_porch  = 8;
  c.timings.vsync_pulse_width  = 4;
  c.timings.vsync_back_porch   = 8;
  c.timings.vsync_front_porch  = 8;
  c.timings.flags.hsync_idle_low  = 1;
  c.timings.flags.vsync_idle_low  = 1;
  c.timings.flags.de_idle_high    = 0;
  c.timings.flags.pclk_active_neg = 1;
  c.timings.flags.pclk_idle_high  = 0;
  c.data_width            = 16;
  c.bits_per_pixel        = 16;
  c.num_fbs               = 2;
  // 双帧缓冲 (各 800x480 RGB565 ≈ 768KB, 放 PSRAM): 整屏刷新时先画进「另一块」帧缓冲,
  // 再把这块帧缓冲的地址作为 color_data 传给 draw_bitmap, 驱动置 cur_fb_index 后由
  // bounce buffer 在帧首 (绕回 bounce_pos=0 时取 bb_fb_index=cur_fb_index) 原子切到新帧,
  // 屏上不会出现原地覆盖单缓冲造成的半旧半新撕裂/抖动。
  // 帧缓冲在 PSRAM 里, 仍启用 DRAM bounce buffer 供 DMA 搬运 (两块 800x10 行 ≈ 32KB 内部 RAM),
  // 否则 Wi-Fi 等抢占 PSRAM 带宽时 LCD 取数不及时会整屏闪烁
  c.bounce_buffer_size_px = 800 * 20;
  c.dma_burst_size        = 64;
  c.hsync_gpio_num = PIN_LCD_HSYNC;
  c.vsync_gpio_num = PIN_LCD_VSYNC;
  c.de_gpio_num    = PIN_LCD_DE;
  c.pclk_gpio_num  = PIN_LCD_PCLK;
  c.disp_gpio_num  = -1;
  c.data_gpio_nums[0]  = PIN_LCD_B0;
  c.data_gpio_nums[1]  = PIN_LCD_B1;
  c.data_gpio_nums[2]  = PIN_LCD_B2;
  c.data_gpio_nums[3]  = PIN_LCD_B3;
  c.data_gpio_nums[4]  = PIN_LCD_B4;
  c.data_gpio_nums[5]  = PIN_LCD_G0;
  c.data_gpio_nums[6]  = PIN_LCD_G1;
  c.data_gpio_nums[7]  = PIN_LCD_G2;
  c.data_gpio_nums[8]  = PIN_LCD_G3;
  c.data_gpio_nums[9]  = PIN_LCD_G4;
  c.data_gpio_nums[10] = PIN_LCD_G5;
  c.data_gpio_nums[11] = PIN_LCD_R0;
  c.data_gpio_nums[12] = PIN_LCD_R1;
  c.data_gpio_nums[13] = PIN_LCD_R2;
  c.data_gpio_nums[14] = PIN_LCD_R3;
  c.data_gpio_nums[15] = PIN_LCD_R4;
  c.flags.fb_in_psram = 1;

  esp_err_t e = esp_lcd_new_rgb_panel(&c, &gPanel);
  if (e != ESP_OK) {
    gPanel = nullptr;
    Serial.printf("[LCD] esp_lcd_new_rgb_panel failed: %d\n", (int)e);
    return false;
  }
  e = esp_lcd_panel_reset(gPanel);
  if (e == ESP_OK) e = esp_lcd_panel_init(gPanel);
  void* fb0 = nullptr; void* fb1 = nullptr;
  esp_lcd_rgb_panel_get_frame_buffer(gPanel, 2, &fb0, &fb1);
  gPanelFb  = (uint16_t*)fb0;
  gPanelFb2 = (uint16_t*)fb1;
  // 画布已改为 rgb565_nonswapped (原生小端), 与面板帧缓冲同格式, 无需中转/字节交换缓冲
  Serial.printf("[LCD] ST7262 800x480 RGB565 ready (12MHz), fb0=%p fb1=%p, init=%d\n", fb0, fb1, (int)e);
  return e == ESP_OK;
}

// 整屏刷新 (双缓冲): 把画布整幅拷进「当前未在扫描」的那块帧缓冲, 再把该帧缓冲地址交给
// draw_bitmap -> 驱动把 cur_fb_index 指过去, bounce buffer 在下一帧帧首切到新帧 (无撕裂)。
// 没有第二块帧缓冲时退回原来的单缓冲原地覆盖。
static void flushCanvas() {
  if (!gPanel || !gUiReady) return;
  uint32_t t0 = micros();
  const uint16_t* src = (const uint16_t*)canvas.getBuffer();
  if (!src) return;
  if (gPanelFb2) {
    int nb = gPanelFbCur ^ 1;
    uint16_t* dst = (nb == 0) ? gPanelFb : gPanelFb2;
    if (dst != src) memcpy(dst, src, (size_t)800 * 480 * 2);
    gPanelFbCur = nb;
    esp_lcd_panel_draw_bitmap(gPanel, 0, 0, 800, 480, dst);
  } else {
    esp_lcd_panel_draw_bitmap(gPanel, 0, 0, 800, 480, src);
  }
  uint32_t t1 = micros();
  gDbgSwapUs = 0;
  gDbgPushUs = t1 - t0;
  gDbgFlushUs = t1 - t0;
}

// 局部刷屏: 只把画布中一条整宽横带 (逻辑坐标 y..y+h) 推到面板。
// 旋转 180° 时逻辑横带对应物理上相反位置的一条连续横带, 缓冲行仍连续, 直接推带即可。
// 用于设置界面拖动滑块时只刷新当前行 (~70KB), 避免整屏 85ms 推屏造成拖动卡顿。
static void flushCanvasBand(int y, int h) {
  if (!gPanel || !gUiReady) return;
  const int W = 800, H = 480;            // 与 UI_W/UI_H 一致 (此处早于 dash_ui.h 包含)
  if (y < 0) { h += y; y = 0; }
  if (y + h > H) h = H - y;
  if (h <= 0) return;
  const uint16_t* src = (const uint16_t*)canvas.getBuffer();
  if (!src) return;
  int py = gRot180 ? (H - y - h) : y;
  uint32_t t0 = micros();
  esp_lcd_panel_draw_bitmap(gPanel, 0, py, W, py + h, src + (size_t)py * W);
  uint32_t t1 = micros();
  gDbgSwapUs = 0;
  gDbgPushUs = t1 - t0;
  gDbgFlushUs = t1 - t0;
}

static void touchPoll();   // 定义在后面 (GT911 轮询, 在 idleDelay 里也会调用)

// ============================ 运行状态 ============================
enum RunMode : uint8_t { MODE_STA = 0, MODE_SETUP = 1 };

struct Config {
  String   ssid, pass;              // 当前(最近)连接成功的 Wi-Fi, 供显示; 真正重连用下面的列表
  String   wifiSsid[MAX_WIFI];      // 记住的 Wi-Fi 列表 (最多 5 个, [0] = 最近保存/优先)
  String   wifiPass[MAX_WIFI];
  uint8_t  wifiCount = 0;
  String   apiKey;
  String   devId[MAX_DEVICES];      // 设备 ID (device_id)
  String   devName[MAX_DEVICES];    // 备注名, 可空
  uint8_t  devCount  = 0;
  uint8_t  region    = 0;           // 0 中国, 1 海外
  uint16_t interval  = 30;          // 刷新间隔 (秒)
  uint16_t rotateSec = 8;           // 屏幕每页停留 (秒)
  // ---- 和风天气 ----
  String   wKey, wCity, wCityName, wHost;   // API Key / LocationID / 显示城市名 / API Host
  String   wLon, wLat;                      // 城市经纬度 (搜索点选时保存; 分钟降水/空气质量/预警接口需要)
  // ---- 界面 ----
  uint8_t  defaultPage = 0;         // 默认界面 0~3 (总览/电池组/天气/万年历)
  uint8_t  idleMin     = 0;         // 其它界面无操作超时返回默认界面 (分钟, 0=关闭, 1~10)
  // ---- 显示 ----
  uint8_t  bright      = 100;       // 白天亮度 0~100 (%)
  bool     nightOn     = false;     // 夜晚时段自动降亮
  uint16_t nightFrom   = 22 * 60;   // 夜晚开始 (分钟, 0..1439)
  uint16_t nightTo     = 6 * 60;    // 夜晚结束
  uint8_t  nightBright = 25;        // 夜间亮度 0~100 (%)
  bool     rot180      = false;     // 屏幕内容旋转 180° (倒装/旋转安装)
  // ---- 语音 ----
  bool     voiceOn     = true;      // 定时播报总开关
  uint8_t  voiceVol    = 80;        // 播报音量 0~100 (%)
  String   voiceTimes  = "07:30,12:00,18:30";   // 播报时刻列表 "HH:MM,HH:MM"
};

struct DeviceData {
  bool     ok = false;
  PStr     error;
  PStr     raw;
  uint32_t lastOkMs = 0;
  uint32_t dataTs = 0;              // 设备上报时间戳 (云端缓存里自带的 timestamp)
  int32_t  dataAge = -1;            // 数据距现在的秒数, -1 = 未知
  bool     stale = false;           // 数据时间戳过旧 => 设备已掉线(云端仍返回旧的缓存数据)
  KvVec    fields;                  // 该设备的全部字段 (已扁平化, 字段表与文本都在 PSRAM)
};

// ---- 和风天气数据 (给 dash_ui.h 的天气页使用) ----
struct WxDay {
  String date, text, tmax, tmin;
};
struct WxIdx {                      // 天气指数 (如 穿衣指数 / 较冷)
  String name, cat;
};
#define WX_ALERT_MAX 6
struct WxAlertInfo {                // 单条天气预警完整信息 (供弹框展示 / 语音播报)
  String title;                     // 如 "寒潮蓝色预警"
  String color;                     // 颜色代码: blue / yellow / orange / red ...
  String eventName;                 // 事件类型 (如 大风 / 寒潮), 语音按类型+颜色朗读
  String sender;                    // 发布单位
  String issued;                    // 发布时间 "MM-DD HH:MM"
  time_t issuedEpoch = 0;           // 发布时间 (UTC 秒, 0=解析失败), 用于判断 5 小时内新预警
  PStr   desc;                      // 预警详细描述 (最长 1200 字节, 常驻 PSRAM)
  PStr   instr;                     // 防御指南 (最长 1200 字节, 常驻 PSRAM)
};
struct WeatherData {
  bool     valid = false;
  String   temp, feels, text, icon, windDir, windScale, humidity, pressure;
  String   updateTime;              // "MM-DD HH:MM"
  String   error;                   // 最近一次失败原因 / "未配置"
  WxDay    day[5];
  // 分钟降水 (12 个 5 分钟点, 单位 0.01mm)
  String   minSummary;
  uint8_t  minN = 0;
  uint16_t minP[12] = {0};
  // 空气质量 (实时)
  String   airAqi, airCat, airPrimary, pm25, pm10;
  // 天气预警
  String   alertTitle, alertColor, alertFrom;   // 如 "大风黄色预警" / "yellow" / 发布单位
  uint8_t  alertCount = 0;
  uint8_t  alertN = 0;                          // 已保存的完整预警条数 (最多 WX_ALERT_MAX)
  WxAlertInfo alerts[WX_ALERT_MAX];
  // 天气指数 (穿衣/运动/紫外线 等, 最多 3 条)
  uint8_t  idxN = 0;
  WxIdx    idx[3];
  // 天文 (今日)
  String   sunrise, sunset, moonPhase, moonrise, moonset;
  // 时光机 (昨日实况)
  String   histDate, histText, histTmax, histTmin, histPrecip, histHumid;
};

// 设备正常约每 60 秒上报一次; 超过该秒数没有新数据即视为掉线
static constexpr int32_t DATA_STALE_SEC = 180;

static Config     cfg;
static DeviceData devData[MAX_DEVICES];      // 设备数据 (由 gDataMux 保护; 屏幕绘制也直接读取, 省掉整份拷贝占用的 ~50KB 内部内存)
static WeatherData wxView;
static SemaphoreHandle_t gDataMux = nullptr; // 数据互斥锁 (屏幕渲染/网页读取/轮询写入)
static SemaphoreHandle_t gCfgMux  = nullptr; // 配置互斥锁 (网页保存配置 与 后台网络任务读取 之间)
static volatile TaskHandle_t gLoopTask = nullptr;  // Arduino loop 任务句柄 (用于判断当前是否在 loop 任务里)
static volatile bool gWxDue       = false;   // 立即拉取一次天气 (网页保存后置位, 由网络任务消费)
static volatile bool gNetDirty    = false;   // 设备数据已更新, 需要重绘看板
static volatile bool gWxDirty     = false;   // 天气数据已更新 (当前在天气页时重绘)
static uint32_t   gWxLastMs    = 0;          // 上次拉取天气的 millis (仅网络任务访问)
static uint32_t   gWxOkMs      = 0;          // 上次天气成功的 millis
static uint32_t   gLastPollMs  = 0;          // 上次设备轮询开始的 millis (仅网络任务访问)
static uint32_t   gApiNextMs   = 0;          // 下一次允许向开放 API 发请求的 millis (全局限频, 仅网络任务访问)
static constexpr uint32_t WX_PERIOD_MS = 10UL * 60UL * 1000UL;   // 天气 10 分钟刷新一次
static bool       gVoiceTestPending = false; // 网页点「试听」后立即播报
static RunMode    gMode        = MODE_STA;
static bool       gServerOn    = false;
static bool       gOnline      = false;
static uint32_t   gLastOkMs    = 0;   // 最近一次有设备成功的拉取周期
static uint32_t   gRebootAt    = 0;
static String     gLastError   = "";
static String     gApSsid      = "";
// 已记忆的 Wi-Fi: 当前实际连上的是第几组 / 断线重连下一次要试第几组
static int8_t  gWifiActive = -1;
static uint8_t gWifiTryIdx = 0;


static Preferences prefs;
static WebServer   server(80);
static DNSServer   dns;

#include "web_page.h"   // 内嵌网页 + 中文界面文字 (UTF-8)
#include "field_cn.h"   // 字段名中文化映射 (UTF-8)

// ============================ 配置存取 (NVS) ============================
static void loadConfig() {
  prefs.begin("solar", true);
  // ---- Wi-Fi 记忆列表 (最多 5 组) ----
  cfg.wifiCount = 0;
  for (uint8_t i = 0; i < MAX_WIFI; ++i) { cfg.wifiSsid[i] = ""; cfg.wifiPass[i] = ""; }
  {
    uint8_t wn = prefs.getUChar("wcnt", 0);
    if (wn > MAX_WIFI) wn = MAX_WIFI;
    for (uint8_t i = 0; i < wn; ++i) {
      String s = prefs.getString((String("ws") + String((int)i)).c_str(), "");
      String p = prefs.getString((String("wp") + String((int)i)).c_str(), "");
      if (s.length() && cfg.wifiCount < MAX_WIFI) {
        cfg.wifiSsid[cfg.wifiCount] = s;
        cfg.wifiPass[cfg.wifiCount] = p;
        cfg.wifiCount++;
      }
    }
  }
  // 兼容旧固件: 只有单个 ssid/pass
  if (cfg.wifiCount == 0) {
    String s = prefs.getString("ssid", "");
    String p = prefs.getString("pass", "");
    if (s.length()) { cfg.wifiSsid[0] = s; cfg.wifiPass[0] = p; cfg.wifiCount = 1; }
  }
  cfg.ssid      = cfg.wifiCount ? cfg.wifiSsid[0] : String("");
  cfg.pass      = cfg.wifiCount ? cfg.wifiPass[0] : String("");
  cfg.apiKey    = prefs.getString("key", "");
  cfg.region    = prefs.getUChar("region", 0);
  cfg.interval  = prefs.getUShort("intv", 30);
  cfg.rotateSec = prefs.getUShort("rot", 8);
  // 和风天气
  cfg.wKey     = prefs.getString("wkey", "");
  cfg.wCity    = prefs.getString("wcity", "");
  cfg.wCityName = prefs.getString("wcname", "");
  cfg.wHost    = prefs.getString("whost", "devapi.qweather.com");
  cfg.wLon     = prefs.getString("wlon", "");
  cfg.wLat     = prefs.getString("wlat", "");
  // 界面
  cfg.defaultPage = prefs.getUChar("defpg", 0);
  cfg.idleMin     = prefs.getUChar("idlemin", 0);
  // 显示 / 语音
  cfg.bright      = prefs.getUChar("bright", 100);
  cfg.nightOn     = prefs.getBool("nighton", false);
  cfg.nightFrom   = prefs.getUShort("ngfrom", 22 * 60);
  cfg.nightTo     = prefs.getUShort("ngto", 6 * 60);
  cfg.nightBright = prefs.getUChar("ngbr", 25);
  cfg.rot180      = prefs.getBool("rot180", false);
  cfg.voiceOn     = prefs.getBool("voiceon", true);
  cfg.voiceVol    = prefs.getUChar("vvol", 80);
  cfg.voiceTimes  = prefs.getString("vtm", "07:30,12:00,18:30");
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
  if (cfg.bright > 100) cfg.bright = 100;                 // 0~100 可调 (0 = 背光关闭)
  if (cfg.nightBright > 100) cfg.nightBright = 25;        // 0~100 可调
  if (cfg.voiceVol > 100) cfg.voiceVol = 80;              // 0~100 可调
  if (cfg.nightFrom >= 1440) cfg.nightFrom = 22 * 60;
  if (cfg.nightTo >= 1440) cfg.nightTo = 6 * 60;
  if (!cfg.wHost.length()) cfg.wHost = "devapi.qweather.com";
  if (cfg.defaultPage >= 4) cfg.defaultPage = 0;
  if (cfg.idleMin > 10) cfg.idleMin = 10;
}

static void saveConfig() {
  prefs.begin("solar", false);
  prefs.putString("ssid", cfg.ssid);
  prefs.putString("pass", cfg.pass);
  prefs.putUChar("wcnt", cfg.wifiCount);
  for (uint8_t i = 0; i < MAX_WIFI; ++i) {
    prefs.putString((String("ws") + String((int)i)).c_str(), (i < cfg.wifiCount) ? cfg.wifiSsid[i] : String(""));
    prefs.putString((String("wp") + String((int)i)).c_str(), (i < cfg.wifiCount) ? cfg.wifiPass[i] : String(""));
  }
  prefs.putString("key", cfg.apiKey);
  prefs.putUChar("region", cfg.region);
  prefs.putUShort("intv", cfg.interval);
  prefs.putUShort("rot", cfg.rotateSec);
  prefs.putString("wkey", cfg.wKey);
  prefs.putString("wcity", cfg.wCity);
  prefs.putString("wcname", cfg.wCityName);
  prefs.putString("whost", cfg.wHost);
  prefs.putString("wlon", cfg.wLon);
  prefs.putString("wlat", cfg.wLat);
  prefs.putUChar("defpg", cfg.defaultPage);
  prefs.putUChar("idlemin", cfg.idleMin);
  prefs.putUChar("bright", cfg.bright);
  prefs.putBool("nighton", cfg.nightOn);
  prefs.putUShort("ngfrom", cfg.nightFrom);
  prefs.putUShort("ngto", cfg.nightTo);
  prefs.putUChar("ngbr", cfg.nightBright);
  prefs.putBool("rot180", cfg.rot180);
  prefs.putBool("voiceon", cfg.voiceOn);
  prefs.putUChar("vvol", cfg.voiceVol);
  prefs.putString("vtm", cfg.voiceTimes);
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

static void flattenJson(JsonVariant v, const String& prefix, KvVec& out) {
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
  // 复用同一条 TLS 连接 (HTTP keep-alive): 每次请求都重新握手会频繁申请/释放 ~40KB 内部内存,
  // 几个回合后内存碎片化导致 esp-aes/握手失败 (connection refused)。只有出错时才断开重建。
  String url = String("https://") + base + "/open/devices/" + deviceId + "/data";
  if (!https.begin(client, url)) { err = "HTTPClient 初始化失败"; return false; }
  https.addHeader("X-API-Key", key);
  https.addHeader("Accept", "application/json");

  int code = https.GET();
  if (code <= 0) {
    err = String("连接失败: ") + HTTPClient::errorToString(code);
    https.end();
    client.stop();               // 对端已关闭/握手失败: 断开, 下次请求 (或重试) 重新握手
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
static bool parsePayload(const String& payload, KvVec& out, String& err, uint32_t& outTs) {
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

// 网络任务里的等待: 直接用 delay 让出 CPU (网页/触摸由 loop 任务独立处理, 不再互相阻塞)
static void idleDelay(uint32_t ms) {
  if (ms) delay(ms);
}

// 开放 API 限频: 每秒最多 1 次请求; 所有请求 (含重试) 发出前统一在此排队,
// 保证任意两次请求起点间隔 >= 1.25 秒, 避免 429 级联和服务器拒连
static void apiPaceWait() {
  uint32_t t = millis();
  if ((int32_t)(gApiNextMs - t) > 0) idleDelay(gApiNextMs - t);
  gApiNextMs = millis() + 1250UL;
}

static bool pollDevice(WiFiClientSecure& client, uint8_t i, const String& apiKey, const String& devId, const char* base) {
  DeviceData& d = devData[i];
  String payload, err;
  apiPaceWait();
  bool ok = apiFetch(client, apiKey, devId, base, payload, err);
  // 失败重试 (429 限频 / connection refused / 超时抖动): 统一走限频排队, 最多再试 2 次
  for (int attempt = 0; attempt < 2 && !ok; ++attempt) {
    Serial.printf("[POLL] %s fail (%s), retry %d\n", devId.c_str(), err.c_str(), attempt + 1);
    apiPaceWait();
    ok = apiFetch(client, apiKey, devId, base, payload, err);
  }
  KvVec fields;
  uint32_t dataTs = 0;
  if (ok) ok = parsePayload(payload, fields, err, dataTs);
  if (payload.length() > 1200) payload = payload.substring(0, 1200) + "\n...(截断)";

  // 写回数据 (持锁)
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  d.raw = payload;
  if (ok) {
    d.fields.swap(fields);
    d.dataTs = dataTs;
    d.ok = true;
    d.error = "";
    d.lastOkMs = millis();
    updateStale(d);
  } else {
    // 单次拉取失败 (429/超时/网络抖动) 不代表设备离线:
    // 保留上一次的有效数据, 由数据自带时间戳 dataAge 判断是否真正离线 (超过 DATA_STALE_SEC 才置 stale)。
    d.error = err;
    if (d.fields.empty()) d.ok = false;
    updateStale(d);
  }
  uint32_t nFields = (uint32_t)d.fields.size();
  int32_t  dAge = d.dataAge;
  bool     dStale = d.stale;
  if (gDataMux) xSemaphoreGive(gDataMux);

  if (!ok) {
    Serial.printf("[POLL] %u/%u %s fail: %s\n", i + 1, (unsigned)cfg.devCount, devId.c_str(), err.c_str());
    gNetDirty = true;          // 单台返回即刷新屏幕, 不必等整轮结束
    return false;
  }
  Serial.printf("[POLL] %u/%u %s ok, %u fields, dataAge=%ds%s, heap=%u\n",
                i + 1, (unsigned)cfg.devCount, devId.c_str(),
                (unsigned)nFields, (int)dAge,
                dStale ? " [STALE/离线]" : "",
                (unsigned)ESP.getFreeHeap());
  for (auto& kv : d.fields) Serial.printf("   %s = %s\n", kv.k.c_str(), kv.v.c_str());
  gNetDirty = true;            // 单台返回即刷新屏幕, 不必等整轮结束
  return true;
}

// 依次拉取所有已配置设备 (在网络任务里运行; 配置快照在 gCfgMux 保护下读取)
static uint8_t pollAll() {
  String apiKey, ids[MAX_DEVICES];
  uint8_t cnt = 0, region = 0;
  if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
  apiKey = cfg.apiKey;
  region = cfg.region;
  cnt   = cfg.devCount;
  for (uint8_t i = 0; i < MAX_DEVICES; ++i) ids[i] = (i < cnt) ? cfg.devId[i] : String();
  if (gCfgMux) xSemaphoreGive(gCfgMux);
  if (cnt > MAX_DEVICES) cnt = MAX_DEVICES;

  uint8_t okCount = 0;
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  gLastError = "";
  if (gDataMux) xSemaphoreGive(gDataMux);

  WiFiClientSecure client;
  client.setCACert(CA_BUNDLE);
  client.setHandshakeTimeout(12);
  const char* base = region ? BASE_OVERSEAS : BASE_CN;
  for (uint8_t i = 0; i < cnt; ++i) {
    if (!ids[i].length()) continue;
    bool ok = pollDevice(client, i, apiKey, ids[i], base);
    if (ok) okCount++;
    else {
      String msg;
      if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
      if (!gLastError.length()) gLastError = String("设备") + String(i + 1) + ": " + devData[i].error.c_str();
      msg = gLastError;
      if (gDataMux) xSemaphoreGive(gDataMux);
      (void)msg;
    }
  }
  client.stop();
  // 整体在线状态按"仍在使用期限内(未 stale)的设备数"判断, 避免单轮拉取失败让全部设备闪成离线
  uint8_t liveCount = 0, totalCount = 0;
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  for (uint8_t i = 0; i < cnt; ++i) {
    if (!ids[i].length()) continue;
    totalCount++;
    updateStale(devData[i]);
    if (devData[i].ok && !devData[i].stale) liveCount++;
  }
  if (gDataMux) xSemaphoreGive(gDataMux);
  gOnline = (liveCount > 0);
  if (okCount > 0) gLastOkMs = millis();
  Serial.printf("[POLL] cycle done, ok=%u/%u live=%u/%u, heap=%u\n",
                okCount, cnt, liveCount, totalCount, (unsigned)ESP.getFreeHeap());
  return okCount;
}

// ============================ 和风天气 (实况 + 3 天预报) ============================
static String wxCodeMsg(const char* code) {
  if (!strcmp(code, "400")) return "请求参数错误 (400)";
  if (!strcmp(code, "401")) return "认证失败: API Key 无效 (401)";
  if (!strcmp(code, "402")) return "超过访问次数或余额不足 (402)";
  if (!strcmp(code, "403")) return "无访问权限, 请检查订阅 (403)";
  if (!strcmp(code, "404")) return "查询的城市不存在 (404)";
  if (!strcmp(code, "429")) return "请求过于频繁被限频 (429)";
  if (!strcmp(code, "500")) return "和风天气服务无响应 (500)";
  return String("和风天气返回错误码 ") + code;
}

// miniz (miniz_tinfl.c) 的 gzip/deflate 解压入口: 和风天气 CDN 会强制返回 gzip 压缩的 JSON
extern "C" void* wxtinfl_mem_to_heap(const void* pSrc_buf, size_t src_buf_len, size_t* pOut_len, int flags);

// 若数据是 gzip 流 (1f 8b 08 ...) 则解压成明文文本, 否则按原文返回 (二进制安全: 显式传指针+长度)
static String wxMaybeGunzip(const uint8_t* p, size_t n) {
  if (n < 18 || p[0] != 0x1f || p[1] != 0x8b || p[2] != 8) {
    String r;
    r.concat((const char*)p, n);
    return r;
  }
  uint8_t flg = p[3];
  size_t off = 10;
  if (flg & 0x04) {                       // FEXTRA
    if (off + 2 > n) return "";
    size_t xlen = (size_t)p[off] | ((size_t)p[off + 1] << 8);
    off += 2 + xlen;
  }
  if (flg & 0x08) { while (off < n && p[off]) off++; off++; }   // FNAME
  if (flg & 0x10) { while (off < n && p[off]) off++; off++; }   // FCOMMENT
  if (flg & 0x02) off += 2;               // FHCRC
  if (off >= n - 8) { Serial.println("[WX] gzip header invalid"); return ""; }
  size_t outLen = 0;
  void* out = wxtinfl_mem_to_heap(p + off, n - off - 8, &outLen, 0);
  if (!out || outLen == 0) {
    Serial.printf("[WX] gunzip fail: in=%u off=%u out=%p outLen=%u\n",
                  (unsigned)n, (unsigned)off, out, (unsigned)outLen);
    if (out) free(out);
    return "";
  }
  String s;
  s.reserve(outLen + 1);
  s.concat((const char*)out, outLen);
  free(out);
  return s;
}

static inline bool wxInLoopTask() {
  return gLoopTask && (xTaskGetCurrentTaskHandle() == (TaskHandle_t)gLoopTask);
}
// 在 loop 任务里做耗时的 HTTPS (如网页点「搜索城市」) 时顺便轮询触摸, 保证屏幕滑动不卡
static inline void wxServiceTouch() {
  if (wxInLoopTask()) touchPoll();
}

// 原始 HTTPS GET: 自己解析状态行/响应头 (Content-Length / chunked), 二进制安全读取 body, 再按需 gunzip。
// 不用 HTTPClient::getString() —— 对含 NUL 字节的 gzip 流不可靠, 且便于打印调试日志。
static String wxRawGet(WiFiClientSecure& c, const String& host, const String& path, int& outCode, String& err) {
  outCode = 0;
  c.setTimeout(8000);
  if (!c.connect(host.c_str(), 443)) { err = "天气服务器连接失败"; Serial.printf("[WX] connect %s fail heap=%u\n", host.c_str(), (unsigned)ESP.getFreeHeap()); return ""; }
  String req = String("GET ") + path + " HTTP/1.1\r\nHost: " + host +
               "\r\nUser-Agent: ESP32-SolarDisplay/1.0\r\nAccept: application/json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
  c.print(req);

  // ---- 状态行 ----
  String status;
  uint32_t t0 = millis();
  while (millis() - t0 < 8000) {
    if (c.available()) { status = c.readStringUntil('\n'); break; }
    if (!c.connected()) break;
    wxServiceTouch();
    delay(1);
  }
  status.trim();
  int code = 0;
  { int sp = status.indexOf(' '); if (sp > 0) code = status.substring(sp + 1).toInt(); }
  if (code == 0) { c.stop(); err = "天气服务器无响应"; return ""; }
  outCode = code;

  // ---- 响应头 ----
  int contentLen = -1;
  bool chunked = false, gzHdr = false;
  t0 = millis();
  while (millis() - t0 < 8000) {
    if (!c.available()) {
      if (!c.connected()) break;
      wxServiceTouch();
      delay(1);
      continue;
    }
    String h = c.readStringUntil('\n');
    h.trim();
    t0 = millis();
    if (!h.length()) break;
    String hl = h; hl.toLowerCase();
    if (hl.startsWith("content-length:")) contentLen = hl.substring(15).toInt();
    else if (hl.startsWith("transfer-encoding:")) { if (hl.indexOf("chunked") >= 0) chunked = true; }
    else if (hl.startsWith("content-encoding:")) { if (hl.indexOf("gzip") >= 0) gzHdr = true; }
  }

  // ---- 响应体 (二进制安全) ----
  String body;
  uint8_t tmp[512];
  uint32_t lastAct = millis();
  if (chunked) {
    while (millis() - lastAct < 8000) {
      String cl;
      while (millis() - lastAct < 8000) {
        if (c.available()) { cl = c.readStringUntil('\n'); break; }
        if (!c.connected()) break;
        wxServiceTouch();
        delay(1);
      }
      cl.trim();
      if (!cl.length()) break;
      long sz = strtol(cl.c_str(), nullptr, 16);
      if (sz <= 0) break;
      long got = 0;
      while (got < sz) {
        int want = (int)((sz - got) < (long)sizeof(tmp) ? (sz - got) : (long)sizeof(tmp));
        int n = c.readBytes((char*)tmp, want);
        if (n <= 0) break;
        body.concat((const char*)tmp, n);
        got += n;
        lastAct = millis();
      }
      if (got < sz) break;
      // 块尾 CRLF (读到 '\n' 为止)
      if (c.available() || c.connected()) {
        uint32_t tc = millis();
        while (millis() - tc < 1500 && !c.available() && c.connected()) delay(1);
        if (c.available()) { String crlf = c.readStringUntil('\n'); (void)crlf; }
      }
      lastAct = millis();
    }
  } else {
    int rem = contentLen;
    while (true) {
      int want = (int)sizeof(tmp);
      if (rem >= 0) {
        if (rem == 0) break;
        if (want > rem) want = rem;
      }
      int av = c.available();
      if (av <= 0) {
        if (!c.connected()) break;
        if (millis() - lastAct > 8000) break;         // 无 Content-Length 时: 太久没新数据就结束
        wxServiceTouch();
        delay(1);
        continue;
      }
      if (av < want) want = av;
      int n = c.read(tmp, want);
      if (n <= 0) continue;
      body.concat((const char*)tmp, n);
      if (rem >= 0) rem -= n;
      lastAct = millis();
    }
  }
  c.stop();

  Serial.printf("[WX] http %d %s%s%u bytes, first=%02X%02X%02X%02X, heap=%u\n",
                code, chunked ? "chunked " : "", gzHdr ? "gzip " : "", (unsigned)body.length(),
                body.length() > 0 ? (uint8_t)body[0] : 0, body.length() > 1 ? (uint8_t)body[1] : 0,
                body.length() > 2 ? (uint8_t)body[2] : 0, body.length() > 3 ? (uint8_t)body[3] : 0,
                (unsigned)ESP.getFreeHeap());
  if (code != 200) { err = String("天气 HTTP ") + code; return ""; }
  if (!body.length()) { err = "天气响应为空"; return ""; }
  String out = wxMaybeGunzip((const uint8_t*)body.c_str(), body.length());
  if (!out.length()) err = "天气响应解压失败";
  return out;
}

static String wxHttpGet(WiFiClientSecure& client, const String& url, String& err) {
  if (!url.startsWith("https://")) { err = "天气地址格式错误"; return ""; }
  String rest = url.substring(8);
  int slash = rest.indexOf('/');
  String host = (slash >= 0) ? rest.substring(0, slash) : rest;
  String path = (slash >= 0) ? rest.substring(slash) : String("/");
  int code = 0;
  return wxRawGet(client, host, path, code, err);
}

static String wxNormHost(String host) {
  host.trim();
  if (host.startsWith("https://")) host = host.substring(8);
  if (host.startsWith("http://"))  host = host.substring(7);
  while (host.endsWith("/")) host.remove(host.length() - 1);
  if (!host.length()) host = "devapi.qweather.com";
  return host;
}

static String wxUrlEncode(const String& s) {
  static const char* hex = "0123456789ABCDEF";
  String o;
  o.reserve(s.length() * 3);
  for (size_t i = 0; i < s.length(); ++i) {
    uint8_t c = (uint8_t)s[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
      o += (char)c;
    else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
  }
  return o;
}

static void wxSetError(const String& e) {
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  wxView = WeatherData();
  wxView.error = e;
  if (gDataMux) xSemaphoreGive(gDataMux);
}

static String wxFmtCoord(const String& s) {
  String t = s; t.trim();
  return String(t.toFloat(), 2);
}
// 按字节上限截断但保证 UTF-8 字符完整 (避免半个汉字)
static void wxTrimUtf8(String& s, size_t maxBytes) {
  if (s.length() <= maxBytes) return;
  size_t n = maxBytes;
  while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) --n;   // 回退到下一个字符起始字节
  s.remove(n);
}
static void wxTrimUtf8(PStr& s, size_t maxBytes) {
  if (s.length() <= maxBytes) return;
  size_t n = maxBytes;
  const char* p = s.c_str();
  while (n > 0 && ((uint8_t)p[n] & 0xC0) == 0x80) --n;   // 回退到下一个字符起始字节
  s.truncate(n);
}
static String wxColorCn(const String& c) {
  if (c == "red")    return "红色";
  if (c == "orange") return "橙色";
  if (c == "yellow") return "黄色";
  if (c == "blue")   return "蓝色";
  if (c == "white")  return "白色";
  if (c == "black")  return "黑色";
  if (c == "amber")  return "琥珀色";
  if (c == "gray")   return "灰色";
  if (c == "green")  return "绿色";
  if (c == "purple") return "紫色";
  return "";
}

// 解析 ISO8601 时间 (如 2026-12-26T14:20+08:00) -> UTC epoch 秒; 解析失败返回 0
static time_t wxParseIsoEpoch(const String& s) {
  if (s.length() < 16) return 0;
  struct tm tv = {};
  tv.tm_year = s.substring(0, 4).toInt() - 1900;
  tv.tm_mon  = s.substring(5, 7).toInt() - 1;
  tv.tm_mday = s.substring(8, 10).toInt();
  tv.tm_hour = s.substring(11, 13).toInt();
  tv.tm_min  = s.substring(14, 16).toInt();
  tv.tm_sec  = (s.length() >= 19 && s[16] == ':') ? s.substring(17, 19).toInt() : 0;
  if (tv.tm_mon < 0 || tv.tm_mon > 11 || tv.tm_mday < 1 || tv.tm_mday > 31) return 0;
  // 自己算 UTC epoch (days-from-civil), 不依赖 timegm
  int y = tv.tm_year + 1900, m = tv.tm_mon + 1, d = tv.tm_mday;
  y -= (m <= 2);
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
  unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
  long long days = (long long)era * 146097LL + (long long)doe - 719468LL;
  time_t t = (time_t)(days * 86400LL + (long long)tv.tm_hour * 3600LL + (long long)tv.tm_min * 60LL + tv.tm_sec);
  int p = s.indexOf('+', 16);
  int sign = 1;
  if (p < 0) { p = s.indexOf('-', 16); sign = -1; }
  if (p > 0 && s.length() >= (unsigned)(p + 6)) {
    int oh = s.substring(p + 1, p + 3).toInt();
    int om = s.substring(p + 4, p + 6).toInt();
    t -= (time_t)sign * (oh * 3600 + om * 60);
  }
  return t;
}

// 拉取天气: 成功更新 wxView; 失败写入 wxView.error (valid=false)
// 数据项: 实况 / 未来三天 / 分钟降水 / 空气质量 / 天气预警 / 天气指数 / 天文 / 时光机(昨日实况)
static void pollWeather() {
  String wKey, wCity, wHost, wLon, wLat;
  if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
  wKey = cfg.wKey; wCity = cfg.wCity; wHost = cfg.wHost; wLon = cfg.wLon; wLat = cfg.wLat;
  if (gCfgMux) xSemaphoreGive(gCfgMux);
  wKey.trim(); wCity.trim();
  if (!wKey.length() || !wCity.length()) {
    wxSetError("未配置");
    Serial.println("[WX] weather not configured");
    return;
  }
  String host = wxNormHost(wHost);
  String qs = String("?location=") + wCity + "&key=" + wKey;
  String base = String("https://") + host;
  String lastErr = "天气获取失败";

  for (int attempt = 0; attempt < 2; ++attempt) {
    WiFiClientSecure client;
    client.setInsecure();              // 和风 CDN 证书链较新, 内置 CA 校验通不过; 走 TLS 加密不校验证书
    client.setHandshakeTimeout(10);

    String err;
    String body = wxHttpGet(client, base + "/v7/weather/now" + qs, err);
    if (!body.length()) {
      lastErr = err.length() ? err : String("请求失败");
      Serial.printf("[WX] now attempt %d fail: %s\n", attempt, lastErr.c_str());
      continue;
    }
    JsonDocument doc;
    if (deserializeJson(doc, body)) { lastErr = "天气数据解析失败"; continue; }
    const char* code = doc["code"] | "";
    if (strcmp(code, "200") != 0) {
      wxSetError(wxCodeMsg(code));
      Serial.printf("[WX] now error: %s\n", code);
      return;
    }
    WeatherData w;
    w.valid = true;
    JsonObject now = doc["now"].as<JsonObject>();
    w.temp      = now["temp"] | "";
    w.feels     = now["feelsLike"] | "";
    w.text      = now["text"] | "";
    w.icon      = now["icon"] | "";
    w.windDir   = now["windDir"] | "";
    w.windScale = now["windScale"] | "";
    w.humidity  = now["humidity"] | "";
    w.pressure  = now["pressure"] | "";
    String ut   = doc["updateTime"] | "";
    if (ut.length() >= 16) w.updateTime = ut.substring(5, 10) + " " + ut.substring(11, 16);
    else                   w.updateTime = ut;

    auto getDoc = [&](const String& path, JsonDocument& d) -> bool {
      String e2;
      String b = wxHttpGet(client, base + path, e2);
      if (!b.length()) { Serial.printf("[WX] %s -> %s\n", path.c_str(), e2.c_str()); return false; }
      if (deserializeJson(d, b)) { Serial.printf("[WX] %s parse fail\n", path.c_str()); return false; }
      const char* c = d["code"] | "";
      if (c[0] && strcmp(c, "200") != 0) { Serial.printf("[WX] %s code=%s\n", path.c_str(), c); return false; }
      return true;
    };

    // ---- 未来五天 (7d 接口, 失败时回退 3d) + 今日天文: 日出日落/月相 ----
    {
      JsonDocument d3;
      bool okD = getDoc("/v7/weather/7d" + qs, d3);
      if (!okD || d3["daily"].as<JsonArray>().size() == 0) okD = getDoc("/v7/weather/3d" + qs, d3);
      if (okD) {
        JsonArray daily = d3["daily"].as<JsonArray>();
        int i = 0;
        for (JsonObject d : daily) {
          if (i >= 5) break;
          w.day[i].date = d["fxDate"] | "";
          w.day[i].text = d["textDay"] | "";
          w.day[i].tmax = d["tempMax"] | "";
          w.day[i].tmin = d["tempMin"] | "";
          if (i == 0) {
            w.sunrise   = d["sunrise"]   | "";
            w.sunset    = d["sunset"]    | "";
            w.moonPhase = d["moonPhase"] | "";
            w.moonrise  = d["moonrise"]  | "";
            w.moonset   = d["moonset"]   | "";
          }
          i++;
        }
      }
    }

    // ---- 坐标: 老配置没有经纬度时用 GeoAPI 按 LocationID 解析一次并保存 (分钟降水/空气质量/预警需要) ----
    if (!wLon.length() || !wLat.length()) {
      String gb = wxHttpGet(client, base + "/geo/v2/city/lookup?location=" + wCity + "&key=" + wKey + "&lang=zh", err);
      if (gb.length()) {
        JsonDocument gd;
        if (!deserializeJson(gd, gb)) {
          JsonObject l0 = gd["location"][0];
          if (!l0.isNull()) { wLon = l0["lon"] | ""; wLat = l0["lat"] | ""; }
        }
      }
      if (wLon.length() && wLat.length()) {
        if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
        cfg.wLon = wLon; cfg.wLat = wLat;
        if (gCfgMux) xSemaphoreGive(gCfgMux);
        saveConfig();
        Serial.printf("[WX] geo resolved lon=%s lat=%s\n", wLon.c_str(), wLat.c_str());
      }
    }
    String lon2 = wxFmtCoord(wLon), lat2 = wxFmtCoord(wLat);
    bool hasCoord = wLon.length() && wLat.length();

    // ---- 分钟降水 (12 个 5 分钟点) ----
    if (hasCoord) {
      JsonDocument d;
      if (getDoc("/v7/minutely/5m?location=" + lon2 + "," + lat2 + "&key=" + wKey, d)) {
        w.minSummary = d["summary"] | "";
        int n = 0;
        for (JsonObject m : d["minutely"].as<JsonArray>()) {
          if (n >= 12) break;
          String ps = m["precip"] | "0";
          w.minP[n++] = (uint16_t)(ps.toFloat() * 100.0f + 0.5f);
        }
        w.minN = (uint8_t)n;
      }
    }

    // ---- 空气质量 (新版 /airquality/v1/current) ----
    if (hasCoord) {
      JsonDocument d;
      if (getDoc("/airquality/v1/current/" + lat2 + "/" + lon2 + "?key=" + wKey + "&lang=zh", d)) {
        JsonObject ix;
        for (JsonObject o : d["indexes"].as<JsonArray>()) {
          if (ix.isNull() || !strcmp(o["code"] | "", "cn-mee")) ix = o;
        }
        if (!ix.isNull()) {
          const char* ad = ix["aqiDisplay"] | "";
          if (ad[0]) w.airAqi = ad;
          else { int v = ix["aqi"] | 0; if (v) w.airAqi = String(v); }
          w.airCat = ix["category"] | "";
          JsonObject pp = ix["primaryPollutant"];
          if (!pp.isNull()) w.airPrimary = pp["name"] | "";
        }
        for (JsonObject o : d["pollutants"].as<JsonArray>()) {
          const char* c = o["code"] | "";
          double v = o["concentration"]["value"] | 0.0;
          String vs = String(v, 0);
          if (!strcmp(c, "pm2p5")) w.pm25 = vs;
          else if (!strcmp(c, "pm10")) w.pm10 = vs;
        }
      }
    }

    // ---- 天气预警 (新版 /weatheralert/v1/current) ----
    if (hasCoord) {
      JsonDocument d;
      if (getDoc("/weatheralert/v1/current/" + lat2 + "/" + lon2 + "?key=" + wKey + "&lang=zh&localTime=true", d)) {
        JsonArray al = d["alerts"].as<JsonArray>();
        w.alertCount = (uint8_t)al.size();
        w.alertN = 0;
        for (JsonObject a : al) {
          if (w.alertN >= WX_ALERT_MAX) break;
          String ev  = a["eventType"]["name"] | "";
          String col = a["color"]["code"] | "";
          String title = ev + wxColorCn(col) + "预警";
          String sender = a["senderName"] | "";
          String issuedRaw = a["issuedTime"] | "";
          String issued;
          if (issuedRaw.length() >= 16)
            issued = issuedRaw.substring(5, 7) + "-" + issuedRaw.substring(8, 10) + " " + issuedRaw.substring(11, 16);
          WxAlertInfo& ai = w.alerts[w.alertN++];
          ai.title = title;
          ai.color = col;
          ai.eventName = ev;
          ai.sender = sender;
          ai.issued = issued;
          ai.issuedEpoch = wxParseIsoEpoch(issuedRaw);
          ai.desc = a["description"] | "";
          ai.instr = a["instruction"] | "";
          wxTrimUtf8(ai.desc, 1200);
          wxTrimUtf8(ai.instr, 1200);
          if (w.alertN == 1) {
            w.alertColor = col;
            w.alertTitle = title;
            w.alertFrom  = sender;
          }
        }
      }
    }

    // ---- 天气指数 (穿衣 / 运动 / 紫外线) ----
    {
      JsonDocument d;
      if (getDoc("/v7/indices/1d?location=" + wCity + "&key=" + wKey + "&type=0&lang=zh", d)) {
        const char* want[3] = {"3", "1", "5"};
        for (int k = 0; k < 3; ++k) {
          for (JsonObject o : d["daily"].as<JsonArray>()) {
            if (!strcmp(o["type"] | "", want[k])) {
              if (w.idxN < 3) {
                w.idx[w.idxN].name = o["name"] | "";
                w.idx[w.idxN].cat  = o["category"] | "";
                w.idxN++;
              }
              break;
            }
          }
        }
      }
    }

    // ---- 时光机 (昨日实况) ----
    if (clockValid()) {
      time_t yt = time(nullptr) - 86400;
      struct tm tv = {};
      localtime_r(&yt, &tv);
      char ds[16];
      snprintf(ds, sizeof(ds), "%04d%02d%02d", tv.tm_year + 1900, tv.tm_mon + 1, tv.tm_mday);
      JsonDocument d;
      if (getDoc("/v7/historical/weather?location=" + wCity + "&key=" + wKey + "&date=" + ds, d)) {
        JsonObject wd = d["weatherDaily"];
        if (!wd.isNull()) {
          String dt = wd["date"] | "";
          w.histDate = dt.length() >= 10 ? dt.substring(5, 10) : dt;
          w.histTmax = wd["tempMax"] | "";
          w.histTmin = wd["tempMin"] | "";
          w.histPrecip = wd["precip"] | "";
          w.histHumid = wd["humidity"] | "";
        }
        for (JsonObject o : d["weatherHourly"].as<JsonArray>()) {
          String tm = o["time"] | "";
          if (tm.length() >= 13 && tm.substring(11, 13) == "12") { w.histText = o["text"] | ""; break; }
        }
      }
    }

    if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
    wxView = w;
    if (gDataMux) xSemaphoreGive(gDataMux);
    gWxOkMs = millis();
    Serial.printf("[WX] ok: %s %s° (体感%s) 湿度%s%% %s%s 更新%s | 降水:%s(%u) 空气:%s %s PM2.5=%s 预警:%s(%u) 指数:%u 日出%s 昨日%s %s\n",
                  w.text.c_str(), w.temp.c_str(), w.feels.c_str(), w.humidity.c_str(),
                  w.windDir.c_str(), w.windScale.c_str(), w.updateTime.c_str(),
                  w.minSummary.c_str(), (unsigned)w.minN, w.airAqi.c_str(), w.airCat.c_str(), w.pm25.c_str(),
                  w.alertTitle.c_str(), (unsigned)w.alertCount, (unsigned)w.idxN,
                  w.sunrise.c_str(), w.histText.c_str(), w.histTmax.c_str());
    return;
  }
  wxSetError(lastErr);
  Serial.printf("[WX] fail: %s\n", lastErr.c_str());
}

// ============================ 设备自身锂电池采样 (IO10 / ADC1_CH9) ============================
// 硬件: BAT+ -- R32 33K --(分压中点)-- R33 100K -- GND, 分压比 100/133 = 0.752;
// 原 R31 空位把中点接到 IO17, 已改为飞线到 IO10 (TF_CS, 本固件未用 SD 卡; IO10 属 ADC1, 不受 Wi-Fi 影响).
// 4.2V 满电 -> 3.16V 略超 12dB 衰减满量程 (~3.1V), 顶部会轻微削顶, 所以 >=4.12V 一律按 100% 计.
static constexpr int   BAT_ADC_PIN = 10;
static constexpr float BAT_DIV_K   = 133.0f / 100.0f;    // BAT = pin * 1.33
static bool     gBatOk   = false;    // 已采到有效电压
static float    gBatV    = 0.0f;     // 平滑后的电池电压 V
static int      gBatPct  = -1;       // 0~100
static uint8_t  gBatChg  = 0;        // 0 电池供电, 1 已接外接电源/充电中
// 放电黑匣子 (V0.0.30): 每 5 分钟把"窗口内最低电池电压 / 末值 / uptime / 亮度 / 充电状态 / RSSI"
// 写入 NVS (diag), 整机掉电重启后仍能从 /api/sysinfo 的 bb_* 读到关机前最后一段运行数据,
// 用于区分"电池真的放空了"还是"电压瞬时被拉塌触发保护关断"(后者会看到最低值只掉了几十 mV)。
static constexpr uint32_t BB_WIN_MS = 300000UL;   // 5 分钟落盘一次
static int16_t  gBatSessMinMv = 32767;   // 本次上电以来电池电压最低原始值 (电池端 mV)
static int16_t  gBatWinMinMv  = 32767;   // 当前黑匣子窗口内最低原始值 (电池端 mV)
static int16_t  gBatRawMv     = 0;       // 最近一次中值采样的电池电压 (mV)
static uint32_t gBbSaveMs     = 0;       // 上次落盘时刻 (millis)
static int16_t  gBbMinMv = 0, gBbLastMv = 0;   // 上一窗口: 最低 / 末值 (mV)
static int32_t  gBbUp    = 0;            // 落盘时的 uptime (s)
static int16_t  gBbBri   = -1;           // 落盘时实际亮度 (0~100)
static int16_t  gBbChg   = -1;           // 落盘时是否外接电源 (0/1)
static int16_t  gBbRssi  = 0;
static uint32_t gBbCnt   = 0;            // 已落盘窗口计数

// 充电(外接电源)检测: 板上 IP5306 没有把充电状态/VBUS 接到 MCU, 靠电压趋势判断不可靠
// (满电 4.1V 后电压不再上升, 插电也不显示; 而屏幕/语音负载变化会让电池电压回升, 误判成充电中导致闪电乱跳).
// 改为硬件检测脚: USB 5V (VIN) -- 4.7K --(节点)-- 6.8K -- GND, 节点接 IO12 (P2 排座 pin3 / TF_CLK, 5V 时约 2.96V);
// 未接线时 IO12 走内部下拉保持低电平, 不会误报; 接线后读到高电平 = 已接外接电源.
// (不用 IO11/IO13: 实测被板上电阻上拉为高, 不能作检测脚)
static constexpr int   CHG_DET_PIN = 12;
static bool     gChgRaw    = false;  // 去抖后的检测脚电平
static uint8_t  gChgCnt    = 0;
static uint32_t gChgLastMs = 0;
static uint32_t gChgEvt    = 0;      // 插拔电源状态切换次数 (诊断)
static uint32_t gChgChgMs  = 0;      // 最近一次切换时刻
// 复位诊断: 记录本次启动的复位原因与累计启动次数 (NVS), 用于排查拔掉外接电时设备重启
static int      gRstReason = -1;
static uint32_t gBootCnt   = 0;
static const char* rstReasonStr(int r) {
  switch (r) {
    case 1: return "POWERON";
    case 2: return "EXT_PIN";
    case 3: return "SW";
    case 4: return "PANIC";
    case 5: return "INT_WDT";
    case 6: return "TASK_WDT";
    case 7: return "WDT";
    case 8: return "DEEPSLEEP";
    case 9: return "BROWNOUT";
    case 10: return "SDIO";
    case 11: return "USB_UART";
    case 12: return "JTAG";
    default: return "UNKNOWN";
  }
}

// ============================ 看板界面 (dash_ui.h) ============================
static const char FW_VERSION[] = "V0.0.32";
static const char FW_BUILT[]   = __DATE__ " " __TIME__;   // 编译时间 (状态栏/系统信息页/网页共用)
#include "dash_ui.h"

// 电压 -> 锂电电量 (静置电压曲线, 分段线性)
static int batPctFromV(float v) {
  // 满电平台 4.10~4.16V: 顶部阈值降到 4.08V, 避免在 4.12V 附近 99%/100% 来回跳
  static const float tv[] = { 4.08f, 4.04f, 4.00f, 3.93f, 3.87f, 3.82f, 3.78f, 3.74f, 3.70f, 3.66f, 3.62f, 3.56f, 3.48f, 3.38f, 3.25f };
  static const int   tp[] = { 100,   96,    90,    80,    72,    65,    58,    50,    43,    35,    28,    18,    10,    5,     0    };
  const int n = (int)(sizeof(tv) / sizeof(tv[0]));
  if (v >= tv[0]) return 100;
  if (v <= tv[n - 1]) return 0;
  for (int i = 1; i < n; ++i) {
    if (v >= tv[i]) {
      float f = (v - tv[i]) / (tv[i - 1] - tv[i]);
      return (int)(tp[i] + f * (tp[i - 1] - tp[i]) + 0.5f);
    }
  }
  return 0;
}

// 中值滤波采样: 7 次 analogReadMilliVolts 取中值, 抑制单次 ADC 噪声 (实测 ±50~100mV 抖动)
static int batReadPinMv() {
  int s[7];
  for (int i = 0; i < 7; ++i) s[i] = (int)analogReadMilliVolts(BAT_ADC_PIN);
  for (int i = 1; i < 7; ++i) {
    int v = s[i], j = i - 1;
    while (j >= 0 && s[j] > v) { s[j + 1] = s[j]; --j; }
    s[j + 1] = v;
  }
  return s[3];
}

// 每 5 秒采一次: 中值 + 一阶平滑得到电池电压/电量; 电量变化限速防止显示跳动
static void batSample() {
  static uint32_t lastMs = 0;
  uint32_t now = millis();
  if (lastMs && now - lastMs < 5000) return;
  lastMs = now;
  int bmv = (int)(batReadPinMv() * BAT_DIV_K + 0.5f);
  gBatRawMv = (int16_t)bmv;
  if (bmv < gBatSessMinMv) gBatSessMinMv = (int16_t)bmv;
  if (bmv < gBatWinMinMv)  gBatWinMinMv  = (int16_t)bmv;
  float v = bmv / 1000.0f;
  if (!gBatOk) { gBatV = v; gBatOk = true; }
  else gBatV = gBatV * 0.65f + v * 0.35f;
  int np = batPctFromV(gBatV);
  if (gBatPct < 0) {
    gBatPct = np;
  } else if (np != gBatPct) {
    // 迟滞 20mV: 电量跨过分段点后要再走 20mV 才更新, 防止在阈值附近来回跳 1%
    int ph = batPctFromV(gBatV + (np < gBatPct ? 0.02f : -0.02f));
    if (np < gBatPct ? (ph < gBatPct) : (ph > gBatPct)) {
      if (np > gBatPct) gBatPct += 1;                              // 上升 +1%/5s (充电显示平滑爬升)
      else gBatPct = (np < gBatPct - 4) ? (gBatPct - 4) : np;     // 下降最多 -4%/5s (负载突变时跟得上)
    }
  }
}

// 外接电源检测脚: 每 250ms 读一次, 连续 3 次一致才切换状态 (约 0.75s 去抖)
static void batChgPoll() {
  uint32_t now = millis();
  if (now - gChgLastMs < 250) return;
  gChgLastMs = now;
  bool hi = (digitalRead(CHG_DET_PIN) == HIGH);
  if (hi == gChgRaw) { if (gChgCnt < 3) gChgCnt++; }
  else { gChgRaw = hi; gChgCnt = 1; }
  uint8_t nv = (gChgCnt >= 3 && gChgRaw) ? 1 : 0;
  if (nv != gBatChg) {
    gBatChg = nv;
    gChgEvt++;
    gChgChgMs = now;
    Serial.printf("[CHG] %s (io%d=%d, evt#%u)\n", gBatChg ? "PLUG" : "UNPLUG", CHG_DET_PIN, (int)gChgRaw, (unsigned)gChgEvt);
  }
}

// ============================ 背光亮度 (LEDC PWM) ============================
// PIN_LCD_BL=2, 20kHz 10bit; 亮度 0~100% (0=背光关闭), 夜晚时段自动切换到夜间亮度
static bool     gLightReady = false;
static uint8_t  gLightCur   = 0;
static uint32_t gLightPreviewUntil = 0;   // 网页拖动「夜间亮度」时的即时预览截止时刻

static void lightBegin() {
  gLightReady = ledcAttach(PIN_LCD_BL, 20000, 10);
  if (gLightReady) ledcWrite(PIN_LCD_BL, 0);    // 先熄灭, 首帧画好后再点亮
  Serial.printf("[LIGHT] ledc attach %s\n", gLightReady ? "ok" : "FAIL");
}

static void lightApply(uint8_t pct) {
  if (!gLightReady) return;
  if (pct > 100) pct = 100;
  ledcWrite(PIN_LCD_BL, (uint32_t)pct * 1023 / 100);
  gLightCur = pct;
}

// 当前应使用的亮度: 白天 bright, 夜晚时段 (若开启) 用 nightBright
static uint8_t lightTarget() {
  uint8_t b = cfg.bright;
  if (cfg.nightOn && clockValid()) {
    time_t t = time(nullptr);
    struct tm tv = {};
    localtime_r(&t, &tv);
    uint16_t m = (uint16_t)tv.tm_hour * 60 + tv.tm_min;
    bool night;
    if (cfg.nightFrom <= cfg.nightTo) night = (m >= cfg.nightFrom && m < cfg.nightTo);
    else                              night = (m >= cfg.nightFrom || m < cfg.nightTo);
    if (night) b = cfg.nightBright;
  }
  return b;
}

static bool gLightBlank = false;   // 升级写 Flash 期间临时熄背光 (写/擦 Flash 会短暂挂起 PSRAM, 避免画面滚动)

// 临时熄灭/恢复背光 (不修改用户亮度配置; 期间 lightService 不会把背光重新点亮)
static void lightBlank(bool on) {
  gLightBlank = on;
  if (!gLightReady) return;
  if (on) {
    ledcWrite(PIN_LCD_BL, 0);
    gLightCur = 0;
  } else {
    uint8_t want = lightTarget();
    ledcWrite(PIN_LCD_BL, (uint32_t)want * 1023 / 100);
    gLightCur = want;
  }
}

static void lightService(bool force) {
  if (gLightBlank) return;                                       // 升级落盘熄屏期间不要自动恢复背光
  uint32_t now = millis();
  uint8_t want = lightTarget();
  if (!force && (int32_t)(now - gLightPreviewUntil) < 0) return;   // 预览期间保持预览亮度
  if (force || want != gLightCur) {
    lightApply(want);
    Serial.printf("[LIGHT] brightness -> %u%%\n", (unsigned)want);
  }
}

// ============================ 放电黑匣子 (V0.0.30) ============================
// 每个 5 分钟窗口结束把上一窗口的最低电压/末值/状态写入 NVS, 掉电重启后仍可查
static void bbLoad() {
  Preferences dp;
  if (!dp.begin("diag", true)) return;
  if (dp.isKey("bb_up")) {
    gBbMinMv  = (int16_t)dp.getInt("bb_mv", 0);
    gBbLastMv = (int16_t)dp.getInt("bb_last", 0);
    gBbUp     = dp.getInt("bb_up", 0);
    gBbBri    = (int16_t)dp.getInt("bb_bri", -1);
    gBbChg    = (int16_t)dp.getInt("bb_chg", -1);
    gBbRssi   = (int16_t)dp.getInt("bb_rssi", 0);
    gBbCnt    = dp.getUInt("bb_cnt", 0);
  }
  dp.end();
}

static void bbService() {
  uint32_t now = millis();
  if (!gBbSaveMs) { gBbSaveMs = now; return; }
  if (now - gBbSaveMs < BB_WIN_MS) return;
  gBbSaveMs = now;
  if (!gBatOk || gBatWinMinMv == 32767) return;      // 本窗口没采到样本 (刚开机等)
  Preferences dp;
  if (!dp.begin("diag", false)) return;
  gBbMinMv  = gBatWinMinMv;
  gBbLastMv = gBatRawMv;
  gBbUp     = (int32_t)(now / 1000);
  gBbBri    = (int16_t)gLightCur;
  gBbChg    = (int16_t)gBatChg;
  gBbRssi   = (int16_t)(WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0);
  gBbCnt   += 1;
  dp.putInt("bb_mv", gBbMinMv);
  dp.putInt("bb_last", gBbLastMv);
  dp.putInt("bb_up", gBbUp);
  dp.putInt("bb_bri", gBbBri);
  dp.putInt("bb_chg", gBbChg);
  dp.putInt("bb_rssi", gBbRssi);
  dp.putUInt("bb_cnt", gBbCnt);
  dp.end();
  gBatWinMinMv = 32767;                               // 开始新窗口
  Serial.printf("[BB] win#%u min=%dmV last=%dmV up=%ld bri=%d chg=%d rssi=%d\n",
                (unsigned)gBbCnt, (int)gBbMinMv, (int)gBbLastMv, (long)gBbUp, (int)gBbBri, (int)gBbChg, (int)gBbRssi);
}

// ============================ 语音播报 (I2S + u-law 片段) ============================
#include "voice_data.h"

static i2s_chan_handle_t gVoiceI2S = nullptr;
static bool              gVoiceI2sOn = false;     // I2S 通道已使能 (常开)
static bool              gVoiceReady = false;     // 语音模块可用 (队列 + 播报任务已就绪)
static bool              gVoicePlaying = false;   // 已入队/正在播报
static QueueHandle_t     gVoiceQueue = nullptr;
static String            gVoiceSpokeStamp = "";   // "YYYYMMDDHHMM" 已播报过的时刻

static constexpr int VOICE_SEQ_MAX = 48;
struct VoiceJob { uint8_t n; uint8_t seq[VOICE_SEQ_MAX]; };

// I2S 初始化 (语音任务启动时调用一次) + 使能: 本板功放 NS4168 的 CTRL 硬件常使能 (常选右声道),
// 它靠 I2S 时钟驱动内部 DAC/PDM 调制器; 一旦停掉 BCLK (i2s_channel_disable) 功放就进入无时钟
// 异常静态: 上电未播报前实测喇叭两端 1.7V 直流压差, 停钟后虽为 0V 差分但仍从喇叭听到电流声。
// 因此 I2S 通道上电初始化后一直保持使能, DMA 自动补零持续输出静音 (8kHz 16bit 单声道,
// BCLK 256kHz, 功耗可忽略), 功放始终停在正常静态 (2.5V 共模 / 0V 差分 / 无底噪)。
static bool voiceI2sInit() {
  if (gVoiceI2S) return true;
  i2s_chan_config_t cc = {};
  cc.id = I2S_NUM_0;
  cc.role = I2S_ROLE_MASTER;
  cc.dma_desc_num = 6;
  cc.dma_frame_num = 480;             // 6*480 样本 = 180ms 缓冲 (语音任务独立运行, 足够抗打断, 同时省内部 RAM)
  cc.auto_clear_after_cb = true;     // 播完自动补零, 避免尾巴重复
  cc.auto_clear_before_cb = false;
  cc.allow_pd = false;
  cc.intr_priority = 0;
  esp_err_t e = i2s_new_channel(&cc, &gVoiceI2S, nullptr);
  if (e != ESP_OK) {
    gVoiceI2S = nullptr;
    Serial.printf("[VOICE] i2s_new_channel fail %d\n", (int)e);
    return false;
  }
  i2s_std_config_t sc = {};
  sc.clk_cfg.sample_rate_hz = VOICE_SAMPLE_RATE;
  sc.clk_cfg.clk_src = I2S_CLK_SRC_DEFAULT;
  sc.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
  sc.clk_cfg.bclk_div = 8;
  sc.slot_cfg.data_bit_width = I2S_DATA_BIT_WIDTH_16BIT;
  sc.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO;
  sc.slot_cfg.slot_mode = I2S_SLOT_MODE_MONO;
  sc.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;
  sc.slot_cfg.ws_width = 16;
  sc.slot_cfg.ws_pol = false;
  sc.slot_cfg.bit_shift = true;
  sc.slot_cfg.left_align = true;
  sc.slot_cfg.big_endian = false;
  sc.slot_cfg.bit_order_lsb = false;
  sc.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  sc.gpio_cfg.bclk = (gpio_num_t)I2S_BCLK;
  sc.gpio_cfg.ws   = (gpio_num_t)I2S_LRC;
  sc.gpio_cfg.dout = (gpio_num_t)I2S_DOUT;
  sc.gpio_cfg.din  = I2S_GPIO_UNUSED;
  e = i2s_channel_init_std_mode(gVoiceI2S, &sc);
  if (e != ESP_OK) {
    Serial.printf("[VOICE] i2s init fail %d\n", (int)e);
    i2s_del_channel(gVoiceI2S); gVoiceI2S = nullptr;
    return false;
  }
  Serial.printf("[VOICE] I2S init: BCLK=%d LRC=%d DOUT=%d, %d Hz u-law, clips=%d, %u bytes\n",
                I2S_BCLK, I2S_LRC, I2S_DOUT, VOICE_SAMPLE_RATE, (int)V_COUNT, (unsigned)sizeof(VOICE_DATA));
  return true;
}

static inline int16_t ulaw2lin(uint8_t u) {
  u = (uint8_t)~u;
  int t = ((u & 0x0F) << 3) + 0x84;
  t <<= (u & 0x70) >> 4;
  return (int16_t)((u & 0x80) ? (0x84 - t) : (t - 0x84));
}

// 播放一个语音片段; 按 cfg.voiceVol (0~100) 做软件音量缩放
// 仅在独立语音任务 (voiceTask) 中调用: 不在这里处理网页/触摸, 保证严格按时喂数据, 不会断音。
static void voicePlayClip(uint8_t id) {
  if (!gVoiceReady || !gVoiceI2S || id >= V_COUNT) return;
  const VoiceClip& c = VOICE_CLIPS[id];
  const uint8_t* p = (const uint8_t*)VOICE_DATA + c.off;
  int16_t buf[160];                   // 10ms @16kHz
  uint8_t vol = cfg.voiceVol;
  if (vol > 100) vol = 100;
  uint32_t i = 0;
  uint32_t t0 = millis();
  while (i < c.len) {
    int n = 0;
    while (n < 160 && i < c.len) {
      int32_t s = (int32_t)ulaw2lin(p[i++]) * (int32_t)vol / 100;
      if (s > 32767) s = 32767; else if (s < -32768) s = -32768;
      buf[n++] = (int16_t)s;
    }
    size_t wr = 0;
    // portMAX_DELAY: 宁可等也不丢样本 (超时返回会丢数据 -> 断音)
    i2s_channel_write(gVoiceI2S, buf, (size_t)n * 2, &wr, portMAX_DELAY);
    if (millis() - t0 > 60000UL) break;   // 保护: 单片最长 60 秒
  }
}

// 写静音样本 (分 10ms 块), 用于播报前预填缓冲与播报后把 DMA 排空
static void voiceWriteSilence(int samples) {
  int16_t z[160] = {0};
  while (samples > 0) {
    int n = samples > 160 ? 160 : samples;
    size_t wr = 0;
    i2s_channel_write(gVoiceI2S, z, (size_t)n * 2, &wr, portMAX_DELAY);
    samples -= n;
  }
}

// 使能 I2S 通道 (只做一次, 之后常开不关闭)
static bool voiceI2sStart() {
  if (gVoiceI2sOn) return true;
  if (!voiceI2sInit()) return false;
  if (i2s_channel_enable(gVoiceI2S) != ESP_OK) {
    Serial.println("[VOICE] i2s enable failed");
    return false;
  }
  gVoiceI2sOn = true;
  return true;
}

// 播放整段播报序列: 预填静音 -> 逐片段连播 -> 末尾排空静音; 通道保持使能, 之后 DMA 自动补零继续静音
static void voicePlaySeq(const uint8_t* seq, int n) {
  if (!voiceI2sStart()) return;
  voiceWriteSilence(480);              // 30ms 预静音: 填 DMA + 让功放稳定后再出声音
  for (int i = 0; i < n; ++i) voicePlayClip(seq[i]);
  // 末尾静音要盖过整个 DMA 缓冲 (6*480=2880 样本) + 60ms, 保证最后一句完整播完 (写完后 DMA 自动续零)
  voiceWriteSilence(6 * 480 + 960);
}

// 上电预偏置: 使能 I2S 并送 1.2s 静音 (DMA 自动补零保持静音时钟), 让 NS4168 完成上电/NCN 释放
// (tRL 约 1.1s) 进入正常静态; 之后不关通道, 空闲期间 BCLK/LRC 持续、数据为 0 -> 无电流声。
static void voiceAmpPrime() {
  if (!voiceI2sStart()) return;
  voiceWriteSilence(480);
  vTaskDelay(pdMS_TO_TICKS(1200));
  Serial.println("[VOICE] amp prime done, idle clock kept running (zero data)");
}

// 独立语音播报任务 (Core 0): 与主循环的页面重绘/网页请求/网络任务完全解耦, 不会中途断音
static void voiceTask(void*) {
  VoiceJob job;
  voiceAmpPrime();              // 先让功放进入正常静态 (喇叭两端 0V 差分), 再等播报任务
  for (;;) {
    if (xQueueReceive(gVoiceQueue, &job, portMAX_DELAY) != pdTRUE) continue;
    voicePlaySeq(job.seq, job.n);
    gVoicePlaying = false;
  }
}

static bool voiceBegin() {
  if (gVoiceQueue) return gVoiceReady;
  // 注意: 这里只建队列和任务; I2S 由语音任务启动后 voiceAmpPrime() 初始化并预送静音 (setup 开头已把三脚拉低)
  gVoiceQueue = xQueueCreate(2, sizeof(VoiceJob));
  if (!gVoiceQueue) {
    Serial.println("[VOICE] queue alloc fail");
    return false;
  }
  if (xTaskCreatePinnedToCore(voiceTask, "voice", 4096, nullptr, 5, nullptr, 0) != pdPASS) {
    Serial.println("[VOICE] task create fail");
    vQueueDelete(gVoiceQueue);
    gVoiceQueue = nullptr;
    return false;
  }
  gVoiceReady = true;
  Serial.printf("[VOICE] ready: BCLK=%d LRC=%d DOUT=%d (amp primed at boot), %d Hz u-law, clips=%d, %u bytes\n",
                I2S_BCLK, I2S_LRC, I2S_DOUT, VOICE_SAMPLE_RATE, (int)V_COUNT, (unsigned)sizeof(VOICE_DATA));
  return true;
}

// 中文数字读法片段: 0~10 单段; 11~99 -> 十/二十/二十五
static void voicePushNum(uint8_t* seq, int& n, int v) {
  if (n > 36) return;
  if (v < 0) v = 0;
  if (v <= 10) {
    seq[n++] = (uint8_t)(V_0 + v);
    return;
  }
  if (v > 99) v = 99;
  int tens = v / 10, ones = v % 10;
  seq[n++] = (uint8_t)(V_0 + tens);
  seq[n++] = (uint8_t)V_10;
  if (ones) seq[n++] = (uint8_t)(V_0 + ones);
}

static uint8_t voiceCondId(const String& text) {
  for (int i = 0; i < VOICE_CONDS_N; ++i)
    if (text == VOICE_CONDS[i].text) return VOICE_CONDS[i].id;
  for (int i = 0; i < VOICE_CONDS_N; ++i)
    if (text.length() && text.indexOf(VOICE_CONDS[i].text) >= 0) return VOICE_CONDS[i].id;
  return V_C_36;   // 未知
}

// 预警事件类型 -> 语音片段 (常见类型单独合成; 其余用 "气象预警" 兜底; 复用已有的天气状况片段节省 Flash)
static uint8_t voiceAlertEventId(const String& ev) {
  if (ev == "台风")     return (uint8_t)V_ALERT_E_TAIFENG;
  if (ev == "暴雨")     return (uint8_t)V_C_13;
  if (ev == "暴雪")     return (uint8_t)V_C_21;
  if (ev == "寒潮")     return (uint8_t)V_ALERT_E_HANCHAO;
  if (ev == "大风")     return (uint8_t)V_C_30;
  if (ev == "沙尘暴")   return (uint8_t)V_C_25;
  if (ev == "高温")     return (uint8_t)V_ALERT_E_GAOWEN;
  if (ev == "干旱")     return (uint8_t)V_ALERT_E_GANHAN;
  if (ev == "雷电")     return (uint8_t)V_ALERT_E_LEIDIAN;
  if (ev == "冰雹")     return (uint8_t)V_ALERT_E_BINGBAO;
  if (ev == "霜冻")     return (uint8_t)V_ALERT_E_SHUANGDONG;
  if (ev == "大雾")     return (uint8_t)V_ALERT_E_DAWU;
  if (ev == "霾")       return (uint8_t)V_C_28;
  if (ev == "道路结冰") return (uint8_t)V_ALERT_E_LUJIEBING;
  if (ev == "雷雨大风") return (uint8_t)V_ALERT_E_LEIYUDAFENG;
  if (ev == "强对流")   return (uint8_t)V_ALERT_E_QIANGDUILIU;
  if (ev == "森林火险") return (uint8_t)V_ALERT_E_SENLINGHUOXIAN;
  if (ev == "重污染")   return (uint8_t)V_ALERT_E_ZHONGWURAN;
  if (ev == "海上大风") return (uint8_t)V_ALERT_E_HAISHANGDAFENG;
  if (ev == "低温")     return (uint8_t)V_ALERT_E_DIWEN;
  return (uint8_t)V_ALERT_WEATHER;
}
static uint8_t voiceAlertColorId(const String& c) {
  if (c == "blue")   return (uint8_t)V_ALERT_C_BLUE;
  if (c == "yellow") return (uint8_t)V_ALERT_C_YELLOW;
  if (c == "orange") return (uint8_t)V_ALERT_C_ORANGE;
  if (c == "red")    return (uint8_t)V_ALERT_C_RED;
  if (c == "white")  return (uint8_t)V_ALERT_C_WHITE;
  if (c == "black")  return (uint8_t)V_ALERT_C_BLACK;
  return 255;
}

// 播报: 叮咚 -> 今天是X月X日 星期X -> 天气XX -> 温度X度 -> (5 小时内发布的预警: 如 大风橙色预警) -> 剩余电量百分之X
static constexpr long VOICE_ALERT_FRESH_SEC = 5L * 3600L;   // 仅播报发布 5 小时内的预警
static void speakWeather() {
  if (!gVoiceReady || gVoicePlaying) return;
  gVoicePlaying = true;
  String wtext, wtemp;
  bool wvalid = false;
  // 5 小时内发布的预警 (最多播报 2 条, 同一标题去重)
  String aEv[2], aCol[2], aTitle[2];
  int aN = 0;
  time_t nowT = time(nullptr);
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  wvalid = wxView.valid;
  wtext = wxView.text;
  wtemp = wxView.temp;
  if (wxView.valid && nowT > 1700000000) {
    int nA = wxView.alertN > WX_ALERT_MAX ? WX_ALERT_MAX : (int)wxView.alertN;
    for (int i = 0; i < nA && aN < 2; ++i) {
      const WxAlertInfo& al = wxView.alerts[i];
      if (al.issuedEpoch <= 0) continue;
      long age = (long)(nowT - al.issuedEpoch);
      if (age < -120 || age > VOICE_ALERT_FRESH_SEC) continue;    // 仅 5 小时内新发布的预警
      bool dup = false;
      for (int k = 0; k < aN; ++k) if (aTitle[k] == al.title) { dup = true; break; }
      if (dup) continue;
      aEv[aN] = al.eventName;
      aCol[aN] = al.color;
      aTitle[aN] = al.title;
      ++aN;
    }
  }
  if (gDataMux) xSemaphoreGive(gDataMux);

  uint8_t seq[48];
  int n = 0;
  seq[n++] = (uint8_t)V_DINGDONG;

  time_t t = nowT;
  if (t > 1700000000) {
    struct tm tv = {};
    localtime_r(&t, &tv);
    seq[n++] = (uint8_t)V_TODAY_IS;
    voicePushNum(seq, n, tv.tm_mon + 1);
    seq[n++] = (uint8_t)V_MONTH;
    voicePushNum(seq, n, tv.tm_mday);
    seq[n++] = (uint8_t)V_DAY;
    // tm_wday: 0=周日 -> V_WEEK7 ... 6=周六 -> V_WEEK6
    uint8_t wk = (tv.tm_wday == 0) ? (uint8_t)V_WEEK7 : (uint8_t)(V_WEEK1 + tv.tm_wday - 1);
    seq[n++] = wk;
  }

  if (wvalid && wtext.length()) {
    seq[n++] = (uint8_t)V_WEATHER;
    seq[n++] = voiceCondId(wtext);
    int temp = wtemp.toInt();
    bool hasTemp = wtemp.length() > 0;
    if (hasTemp) {
      seq[n++] = (uint8_t)V_TEMP;
      if (temp < 0) { seq[n++] = (uint8_t)V_MINUS; temp = -temp; }
      voicePushNum(seq, n, temp);
      seq[n++] = (uint8_t)V_DEG;
    }
  } else {
    seq[n++] = (uint8_t)V_NO_DATA;
  }

  // 预警播报: 温度后面紧接着念 5 小时内发布的预警 (如 "大风橙色预警")
  for (int k = 0; k < aN; ++k) {
    uint8_t evId = voiceAlertEventId(aEv[k]);
    seq[n++] = evId;
    if (evId != (uint8_t)V_ALERT_WEATHER) {          // 已知事件: 事件 + 颜色 + "预警"; 未知事件: "气象预警"
      uint8_t cId = voiceAlertColorId(aCol[k]);
      if (cId != 255) seq[n++] = cId;
      seq[n++] = (uint8_t)V_ALERT;
    }
  }

  // 剩余电量: 取总览页「逆变一体机」面板里的大号「电池容量」数值 (batteryCapacity), 与其他面板显示口径一致
  bool batValid = false;
  int batPct = 0;
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  {
    int invIdx = -1, meterIdx = -1, batIdx[MAX_DEVICES], batN = 0;
    uiClassify(invIdx, meterIdx, batIdx, batN);
    if (invIdx >= 0) {
      const DeviceData& d = devData[invIdx];
      double cap = 0;
      if (d.ok && !d.stale && uiNum(d, {TXT_UI_K_BATCAP, "batteryCapacity"}, cap)) {
        long v = lround(cap);
        if (v < 0) v = 0;
        if (v > 100) v = 100;
        batPct = (int)v;
        batValid = true;
      }
    }
  }
  if (gDataMux) xSemaphoreGive(gDataMux);
  seq[n++] = (uint8_t)V_BATTERY;
  if (batValid) {
    seq[n++] = (uint8_t)V_PERCENT;
    if (batPct >= 100) {
      seq[n++] = (uint8_t)V_HUNDRED;
    } else {
      voicePushNum(seq, n, batPct);
    }
  } else {
    seq[n++] = (uint8_t)V_NO_BAT;
  }

  Serial.printf("[VOICE] speak: chime + date + weather(%s/%s) + alert(%d:%s) + battery(%d%%) -> %d clips\n",
                wvalid ? wtext.c_str() : "--", wtemp.c_str(), aN, aN ? aTitle[0].c_str() : "-", batValid ? batPct : -1, n);
  if (n <= 0 || n > VOICE_SEQ_MAX) { gVoicePlaying = false; return; }
  VoiceJob job;
  job.n = (uint8_t)n;
  memcpy(job.seq, seq, (size_t)n);
  if (xQueueSend(gVoiceQueue, &job, 0) != pdTRUE) { gVoicePlaying = false; return; }
  // 立即返回, 由独立语音任务播放 (不阻塞页面绘制/网页响应); gVoicePlaying 在播完后由任务清零
}

// 解析 "07:30,12:00" -> 分钟数组, 返回个数
static constexpr int MAX_VOICE_TIMES = 6;
static int parseVoiceTimes(const String& s, uint16_t* out) {
  return uiSetParseTimes(s, out, MAX_VOICE_TIMES);
}

// 定时播报检查 (loop 每 ~0.4 秒调用): 到点且 voiceOn 时播报一次
static void voiceCheckSchedule() {
  if (!clockValid() || gVoicePlaying) return;
  time_t t = time(nullptr);
  struct tm tv = {};
  localtime_r(&t, &tv);
  uint16_t mins = (uint16_t)tv.tm_hour * 60 + tv.tm_min;
  uint16_t arr[MAX_VOICE_TIMES];
  int cnt = parseVoiceTimes(cfg.voiceTimes, arr);
  bool hit = false;
  for (int i = 0; i < cnt; ++i) if (arr[i] == mins) { hit = true; break; }
  if (!hit) { if (gVoiceSpokeStamp.length()) gVoiceSpokeStamp = ""; return; }
  char stamp[24];
  snprintf(stamp, sizeof(stamp), "%04d%02d%02d%02d%02d",
           tv.tm_year + 1900, tv.tm_mon + 1, tv.tm_mday, tv.tm_hour, tv.tm_min);
  if (gVoiceSpokeStamp == stamp) return;
  gVoiceSpokeStamp = stamp;
  if (!cfg.voiceOn) {
    Serial.printf("[VOICE] %s scheduled but voice off\n", stamp);
    return;
  }
  Serial.printf("[VOICE] schedule hit %s\n", stamp);
  speakWeather();
}

// ============================ 设置界面交互 (右下角齿轮进入) ============================
static int8_t  gSetDragRow = -1;     // 正在拖动的滑块行 (-1 = 未拖动)
static uint8_t gSetDragPct = 0;

static void settingsOpen() {
  if (gUiScreen != UI_SCR_DASH || gOtaUiActive) return;
  gSetDragRow = -1;
  gUiLastActMs = millis();
  Serial.println("[TP] open settings");
  uiDrawSettingsScreen();
}

static void settingsClose() {
  gSetDragRow = -1;
  gUiLastActMs = millis();
  gUiScreen = UI_SCR_DASH;
  Serial.println("[TP] close settings");
  uiRender();
}

// 设置行重绘 + 只推这一行横带 (局部刷屏, 拖动滑块不卡)
static void settingsRedrawRow(int row) {
  if (!gUiReady || gUiScreen != UI_SCR_SETTINGS) return;
  uiDrawSettingsRow(row);
  flushCanvasBand(uiSetRowY(row), SET_H);
}

// 应用滑块值: finalize=false 拖动中即时预览, true 松手落盘
static void settingsApplySlider(int row, uint8_t pct, bool finalize) {
  if (pct > 100) pct = 100;
  if (row == SET_ROW_VOICE) {
    cfg.voiceVol = pct;
    if (finalize) {
      saveConfig();
      Serial.printf("[SET] voice volume -> %u%%\n", (unsigned)pct);
    }
  } else if (row == SET_ROW_SCREEN) {
    cfg.bright = pct;
    gLightPreviewUntil = 0;
    lightApply(pct);                   // 拖动即时生效
    if (finalize) {
      saveConfig();
      lightService(true);              // 松手后按当前时段目标亮度重新生效
      Serial.printf("[SET] brightness -> %u%%\n", (unsigned)pct);
    }
  } else if (row == SET_ROW_NBRIGHT) {
    cfg.nightBright = pct;
    lightApply(pct);                   // 预览夜间亮度 (2 秒后 loop 恢复目标亮度)
    gLightPreviewUntil = millis() + 2000;
    if (finalize) {
      saveConfig();
      Serial.printf("[SET] night brightness -> %u%%\n", (unsigned)pct);
    }
  }
}

static void settingsTap(int x, int y) {
  gUiLastActMs = millis();
  if (uiSetBackHit(x, y)) { settingsClose(); return; }
  int which = -1;
  int row = uiSetToggleHit(x, y, &which);
  if (row == SET_ROW_SCREEN) {
    bool nv = (which == 1);            // 左按钮 0°, 右按钮 180°
    if (nv != cfg.rot180) {
      cfg.rot180 = nv;
      gRot180 = nv;
      saveConfig();
      gRotDirty = true;                // loop 切换画布旋转并重绘设置界面
      Serial.printf("[SET] rot180 -> %d\n", nv ? 1 : 0);
    }
    return;
  }
  if (row == SET_ROW_VOICE) {
    bool nv = (which == 0);            // 左按钮 开启, 右按钮 关闭
    if (nv != cfg.voiceOn) {
      cfg.voiceOn = nv;
      saveConfig();
      gVoiceSpokeStamp = "";
      settingsRedrawRow(row);
      Serial.printf("[SET] voice %s\n", nv ? "on" : "off");
    }
    return;
  }
  if (row == SET_ROW_NIGHT) {
    bool nv = (which == 0);
    if (nv != cfg.nightOn) {
      cfg.nightOn = nv;
      saveConfig();
      gLightPreviewUntil = 0;
      lightService(true);
      settingsRedrawRow(row);
      Serial.printf("[SET] night mode %s\n", nv ? "on" : "off");
    }
    return;
  }
  // 夜晚行: 开始/结束时间 ±30 分钟 (which 0=开始- 1=开始+ 2=结束- 3=结束+)
  row = uiSetNightTimeHit(x, y, &which);
  if (row == SET_ROW_NIGHT) {
    bool isFrom = (which < 2);
    int delta = ((which & 1) == 0) ? -30 : 30;
    uint16_t v = isFrom ? cfg.nightFrom : cfg.nightTo;
    int nv = ((int)v + delta) % 1440;
    if (nv < 0) nv += 1440;
    if (isFrom) cfg.nightFrom = (uint16_t)nv;
    else        cfg.nightTo   = (uint16_t)nv;
    saveConfig();
    gLightPreviewUntil = 0;
    lightService(true);
    settingsRedrawRow(SET_ROW_NIGHT);
    Serial.printf("[SET] %s -> %02d:%02d\n", isFrom ? "night from" : "night to", nv / 60, nv % 60);
    return;
  }
  // 播报时间行: 点击时间片切换选中项
  int chip = uiSetVTimeChipHit(x, y);
  if (chip >= 0) {
    if (gSetVTimeSel != (uint8_t)chip) {
      gSetVTimeSel = (uint8_t)chip;
      settingsRedrawRow(SET_ROW_VTIME);
      Serial.printf("[SET] voice time select #%d\n", chip);
    }
    return;
  }
  // 播报时间行: -/+ 调整选中时刻 ±30 分钟; 添加新时间片; 删除选中时间片
  row = uiSetVTimeBtnHit(x, y, &which);
  if (row == SET_ROW_VTIME) {
    uint16_t arr[SET_VTIME_MAX];
    int cnt = uiSetParseTimes(cfg.voiceTimes, arr, SET_VTIME_MAX);
    if (cnt > SET_VTIME_MAX) cnt = SET_VTIME_MAX;
    bool changed = false;
    if (which == 2) {                      // 添加新时间片
      if (cnt < SET_VTIME_MAX) {
        uint16_t nv;
        if (cnt <= 0) {
          nv = 8 * 60;                                        // 空列表从 08:00 开始
        } else {
          nv = (uint16_t)((arr[cnt - 1] + 180) % 1440);       // 末项 + 3 小时
          for (int k = 0; k < 48; ++k) {                      // 避开已有时间
            bool dup = false;
            for (int i = 0; i < cnt; ++i) if (arr[i] == nv) { dup = true; break; }
            if (!dup) break;
            nv = (uint16_t)((nv + 30) % 1440);
          }
        }
        arr[cnt++] = nv;
        gSetVTimeSel = (uint8_t)(cnt - 1);
        changed = true;
        Serial.printf("[SET] voice time add #%d -> %02u:%02u\n", cnt - 1, (unsigned)nv / 60, (unsigned)nv % 60);
      }
    } else if (which == 3) {               // 删除选中时间片
      if (cnt > 0) {
        int sel = gSetVTimeSel;
        if (sel >= cnt) sel = cnt - 1;
        for (int i = sel; i < cnt - 1; ++i) arr[i] = arr[i + 1];
        cnt--;
        gSetVTimeSel = (cnt > 0) ? (uint8_t)((sel >= cnt) ? cnt - 1 : sel) : 0;
        changed = true;
        Serial.printf("[SET] voice time del #%d (remain %d)\n", sel, cnt);
      }
    } else {                               // 0=减 1=加 (作用在选中项)
      if (cnt <= 0) {
        if (which == 1) {
          cfg.voiceTimes = "08:00";
          saveConfig();
          gSetVTimeSel = 0;
          settingsRedrawRow(SET_ROW_VTIME);
          Serial.println("[SET] voice time add 08:00");
        }
        return;
      }
      if (gSetVTimeSel >= cnt) gSetVTimeSel = 0;
      int nv = (int)arr[gSetVTimeSel] + ((which == 0) ? -30 : 30);
      nv = ((nv % 1440) + 1440) % 1440;
      arr[gSetVTimeSel] = (uint16_t)nv;
      changed = true;
      Serial.printf("[SET] voice time #%u -> %02d:%02d\n", (unsigned)gSetVTimeSel, nv / 60, nv % 60);
    }
    if (changed) {
      String s;
      for (int i = 0; i < cnt; ++i) {
        char tb[8];
        snprintf(tb, sizeof(tb), "%02u:%02u", (unsigned)(arr[i] / 60), (unsigned)(arr[i] % 60));
        if (i) s += ",";
        s += tb;
      }
      cfg.voiceTimes = s;
      saveConfig();
      gVoiceSpokeStamp = "";
      settingsRedrawRow(SET_ROW_VTIME);
      Serial.printf("[SET] voice times = [%s]\n", cfg.voiceTimes.c_str());
    }
    return;
  }
}

// ============================ GT911 触摸 (I2C) + 左右滑动切页 ============================
static uint8_t gTpAddr = 0;
static bool    gTpDown = false, gTpSwiped = false;
static uint16_t gTpX0 = 0, gTpY0 = 0, gTpLX = 0, gTpLY = 0;
static uint32_t gTpDownMs = 0, gTpSampleMs = 0, gTpCooldownUntil = 0;
static int8_t   gTpLastZone = 0;        // 顶栏热区上次单击: 1=电池 2=时间 (双击判定用)
static uint32_t gTpLastZoneMs = 0;
static constexpr uint32_t TP_DBL_TAP_MS = 500;   // 双击最大间隔 (ms)

static bool tpProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
static bool tpRead(uint8_t addr, uint16_t reg, uint8_t* buf, size_t n) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, (int)n) != (int)n) return false;
  for (size_t i = 0; i < n; ++i) buf[i] = Wire.read();
  return true;
}
static bool tpWrite(uint8_t addr, uint16_t reg, uint8_t v) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)(reg & 0xFF));
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

static void touchBegin() {
  Wire.begin(TP_SDA, TP_SCL);
  Wire.setClock(400000);
  pinMode(TP_RST, OUTPUT);
  for (int attempt = 0; attempt < 2 && !gTpAddr; ++attempt) {
    digitalWrite(TP_RST, LOW);
    delay(12);
    digitalWrite(TP_RST, HIGH);
    delay(80);
    if (tpProbe(0x5D))      gTpAddr = 0x5D;
    else if (tpProbe(0x14)) gTpAddr = 0x14;
  }
  if (gTpAddr) {
    uint8_t st = 0;
    tpRead(gTpAddr, 0x814E, &st, 1);
    tpWrite(gTpAddr, 0x814E, 0);
    Serial.printf("[TP] GT911 found, addr=0x%02X, status=0x%02X\n", gTpAddr, st);
  } else {
    Serial.println("[TP] GT911 not found (SDA=19 SCL=20); swipe disabled, /api/page still works");
  }
}

// 触摸参数 (为了「丝滑」: 8ms 采样, 小位移/快速轻扫都能触发, 冷却缩短到 160ms)
static constexpr uint8_t  TP_SAMPLE_MS      = 8;
static constexpr int      TP_SWIPE_DIST     = 34;    // 正常滑动判定位移 (px)
static constexpr int      TP_FLICK_DIST     = 18;    // 快速轻扫判定位移 (px)
static constexpr uint32_t TP_FLICK_MS       = 260;   // 快速轻扫时限
static constexpr uint32_t TP_SWIPE_COOLDOWN = 160;   // 翻页后冷却 (ms)
static constexpr uint32_t TP_TAP_COOLDOWN   = 140;
static constexpr uint32_t TP_CAL_COOLDOWN   = 50;    // 万年历翻月/今天按钮: 按下即响应, 冷却只需防抖

static void touchPoll() {
  if (!gTpAddr) return;
  uint32_t now = millis();
  if (now - gTpSampleMs < TP_SAMPLE_MS) return;
  gTpSampleMs = now;

  uint8_t st = 0;
  if (!tpRead(gTpAddr, 0x814E, &st, 1)) return;
  if (!(st & 0x80)) return;                // 没有新采样
  uint8_t n = st & 0x0F;
  uint16_t x = 0, y = 0;
  if (n > 0) {
    uint8_t p[7];
    if (tpRead(gTpAddr, 0x814F, p, 7)) {
      x = (uint16_t)p[1] | ((uint16_t)p[2] << 8);
      y = (uint16_t)p[3] | ((uint16_t)p[4] << 8);
      if (x >= UI_W) x = UI_W - 1;
      if (y >= UI_H) y = UI_H - 1;
      // 屏幕内容旋转 180° 时: 画布把逻辑坐标映射到物理 (799-x, 479-y), 触摸坐标需同步翻转回逻辑坐标,
      // 这样底部页码条点击、滑动方向、预警弹框/日历按钮的命中位置才与画面一致
      if (gRot180) { x = (uint16_t)(UI_W - 1 - x); y = (uint16_t)(UI_H - 1 - y); }
    } else {
      n = 0;
    }
  }
  tpWrite(gTpAddr, 0x814E, 0);             // 清状态, 允许 GT911 写下一次坐标

  // 只要屏幕被触摸 (按下/移动/抬起) 就重置无操作倒计时
  if (n > 0 || gTpDown) gUiLastActMs = millis();

  if (n > 0) {
    if (!gTpDown) {
      gTpDown = true; gTpSwiped = false;
      gTpX0 = gTpLX = x; gTpY0 = gTpLY = y;
      gTpDownMs = now;
      // 设置界面: 按住滑块轨道立即进入拖动 (按下即定位并预览)
      if (gUiScreen == UI_SCR_SETTINGS && (int32_t)(now - gTpCooldownUntil) >= 0) {
        int row = -1;
        if (uiSetSliderHit(x, y, &row)) {
          gTpSwiped = true;                // 本次触摸已消费, 不再触发滑动/点击
          gSetDragRow = (int8_t)row;
          gSetDragPct = uiSetSliderPct(x);
          gTpCooldownUntil = now + TP_CAL_COOLDOWN;
          settingsApplySlider(row, gSetDragPct, false);
          settingsRedrawRow(row);
          return;
        }
      }
      // 万年历 [‹] [今天] [›]: 手指按下即响应 (不必等抬手, 消除按住时长和抬手延迟);
      // 本次触摸已被消费 -> 标记 gTpSwiped, 之后的移动/抬手不再触发滑动或二次点击。
      if (gUiScreen == UI_SCR_DASH && gUiPage == 3 &&
          (int32_t)(now - gTpCooldownUntil) >= 0 &&
          uiCalTap(x, y)) {
        gTpSwiped = true;
        gTpCooldownUntil = now + TP_CAL_COOLDOWN;
      }
    } else {
      gTpLX = x; gTpLY = y;
      // 设置界面: 拖动滑块 -> 实时改值并只刷当前行
      if (gUiScreen == UI_SCR_SETTINGS && gSetDragRow >= 0) {
        uint8_t p = uiSetSliderPct(x);
        if (p != gSetDragPct) {
          gSetDragPct = p;
          settingsApplySlider(gSetDragRow, p, false);
          settingsRedrawRow(gSetDragRow);
        }
        gUiLastActMs = millis();
        return;
      }
      if (!gTpSwiped && gUiScreen == UI_SCR_DASH && (int32_t)(now - gTpCooldownUntil) >= 0) {
        int dx = (int)x - (int)gTpX0, dy = (int)y - (int)gTpY0;
        uint32_t dur = now - gTpDownMs;
        bool horiz = abs(dx) > (abs(dy) * 5) / 4;      // 以横向为主, 且不偏离太大
        bool ok = horiz && (abs(dx) >= TP_SWIPE_DIST || (dur <= TP_FLICK_MS && abs(dx) >= TP_FLICK_DIST));
        if (ok) {
          gTpSwiped = true;
          gTpLastZone = 0;
          gTpCooldownUntil = now + TP_SWIPE_COOLDOWN;
          bool toNext = (dx < 0);            // 左滑 -> 下一页; 右滑 -> 上一页
          Serial.printf("[TP] swipe %s (%u,%u)->(%u,%u) %ums page %u\n",
                        toNext ? "left" : "right", gTpX0, gTpY0, x, y,
                        (unsigned)dur, gUiPage);
          uiSwitchPage(toNext);
        }
      }
    }
  } else if (gTpDown) {
    gTpDown = false;
    uint32_t dur = now - gTpDownMs;
    int dx = (int)gTpLX - (int)gTpX0, dy = (int)gTpLY - (int)gTpY0;
    bool tapLike = !gTpSwiped && dur < 600 && abs(dx) < 24 && abs(dy) < 24;
    // 设置界面: 松手落盘滑块值, 或处理按钮点击 (返回/方向/语音/夜晚/时间 +/-)
    if (gUiScreen == UI_SCR_SETTINGS) {
      if (gSetDragRow >= 0) {
        int row = gSetDragRow;
        gSetDragRow = -1;
        gTpCooldownUntil = now + TP_TAP_COOLDOWN;
        settingsApplySlider(row, gSetDragPct, true);
        Serial.printf("[TP] settings slider row %d -> %u%%\n", row, (unsigned)gSetDragPct);
        return;
      }
      if (tapLike && (int32_t)(now - gTpCooldownUntil) >= 0) {
        gTpCooldownUntil = now + TP_TAP_COOLDOWN;
        settingsTap(gTpLX, gTpLY);
      }
      return;
    }
    // 顶栏双击手势: 双击时间 -> 立即播报语音 (电池双击切换旋转已取消)。
    // 在冷却判断之前处理, 保证两下快速点击都能识别; 预警弹框/升级遮罩显示期间不响应。
    if (tapLike && !gOtaUiActive && !(gUiScreen == UI_SCR_DASH && uiWxPopupOpen())) {
      int zone = uiTopTapZone(gTpLX, gTpLY);
      if (zone) {
        gTpCooldownUntil = now + TP_TAP_COOLDOWN;
        if (gTpLastZone == zone && (uint32_t)(now - gTpLastZoneMs) <= TP_DBL_TAP_MS) {
          gTpLastZone = 0; gTpLastZoneMs = 0;
          gVoiceTestPending = true;         // 与网页「试听」同一路径: loop 语音检查时立即播报
          Serial.printf("[TP] double-tap time -> voice play%s\n", gVoicePlaying ? " (busy)" : "");
        } else {
          gTpLastZone = (int8_t)zone; gTpLastZoneMs = now;
          Serial.printf("[TP] top tap zone %d (%u,%u)\n", zone, gTpLX, gTpLY);
        }
        return;
      }
      gTpLastZone = 0;
    }
    if (tapLike && (int32_t)(now - gTpCooldownUntil) >= 0) {
      gTpCooldownUntil = now + TP_TAP_COOLDOWN;
      Serial.printf("[TP] tap (%u,%u)\n", gTpLX, gTpLY);
      if (gUiScreen == UI_SCR_DASH) {
        if (uiWxPopupOpen()) {
          // 弹框打开时: 右上角按钮关闭; 点击弹框内部(非按钮)不关闭; 点底部页码圆点切页(自动关闭); 点弹框外空白关闭
          if (uiWxPopupCloseHit(gTpLX, gTpLY)) {
            Serial.println("[TP] wx alert popup -> close");
            uiWxPopupClose();
          } else if (uiWxPopupPrevHit(gTpLX, gTpLY)) {
            Serial.println("[TP] wx alert popup -> prev page");
            uiWxPopupPrevPage();
          } else if (uiWxPopupNextHit(gTpLX, gTpLY)) {
            Serial.println("[TP] wx alert popup -> next page");
            uiWxPopupNextPage();
          } else if (uiWxPopupContains(gTpLX, gTpLY)) {
            // 点击弹框内部只算正在操作, 不误关闭
          } else if (gTpLY >= UI_H - 36) {
            int p = uiPageDotAt(gTpLX);
            if (p >= 0) uiSetPage((uint8_t)p); else uiWxPopupClose();
          } else {
            uiWxPopupClose();
          }
        } else if (uiGearHit(gTpLX, gTpLY)) {
          // 右下角设置齿轮 -> 打开设置界面
          settingsOpen();
        } else if (gTpLY >= UI_H - 36) {
          // 底部页码区: 只有精确点中 5 个指示条圆点才切页; 点在其它位置只重置无操作计时, 不切页
          int p = uiPageDotAt(gTpLX);
          if (p >= 0) uiSetPage((uint8_t)p);
        } else if (gUiPage == 3 && uiCalTap(gTpLX, gTpLY)) {
          // 万年历页: 上一月 / 下一月 / 今天 按钮 (内部已重绘)
        } else if (gUiPage == 2 && uiWxAlertPanelHit(gTpLX, gTpLY)) {
          // 天气页: 点击天气预警面板, 弹出预警完整内容
          uiWxPopupOpenEvent();
        }
        // 其余区域任意点击只算「正在操作」, 不切页 (翻页请左右滑动或点底部圆点),
        // 避免点屏幕重置倒计时时误触边缘/底部而跳回默认页。
      }
    }
  }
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

static String minToHM(uint16_t m) {
  char b[8];
  snprintf(b, sizeof(b), "%02u:%02u", (unsigned)((m / 60) % 24), (unsigned)(m % 60));
  return String(b);
}
static bool parseHM(const String& s, uint16_t& outMin) {
  String t = s; t.trim();
  int h = -1, m = -1;
  if (sscanf(t.c_str(), "%d:%d", &h, &m) != 2) return false;
  if (h < 0 || h > 23 || m < 0 || m > 59) return false;
  outMin = (uint16_t)(h * 60 + m);
  return true;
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
  {
    JsonArray wl = doc["wifilist"].to<JsonArray>();     // 已记忆的 Wi-Fi 名称 (密码不回传)
    for (uint8_t i = 0; i < cfg.wifiCount && i < MAX_WIFI; ++i) wl.add(cfg.wifiSsid[i]);
  }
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
  // 设备自身锂电池 (IO10 采样): 电压 mV / 电量 % / 充电中 (靠电压上升间接判断)
  doc["bat_mv"]   = gBatOk ? (int)(gBatV * 1000.0f + 0.5f) : 0;
  doc["bat_pct"]  = gBatOk ? gBatPct : -1;
  doc["bat_chg"]  = gBatOk ? (int)gBatChg : 0;
  // 界面: 默认屏 / 超时返回
  doc["defpage"]  = cfg.defaultPage;
  doc["idlemin"]  = cfg.idleMin;
  doc["page"]     = gUiPage;

  // 天气配置 / 状态 (wxView 由网络任务更新, 读取时持锁)
  doc["wkey"]   = cfg.wKey;
  doc["wcity"]  = cfg.wCity;
  doc["wcname"] = cfg.wCityName;
  doc["whost"]  = cfg.wHost;
  doc["wlon"]   = cfg.wLon;
  doc["wlat"]   = cfg.wLat;
  bool wxValid = false; String wxErr, wxText, wxTemp;
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  wxValid = wxView.valid; wxErr = wxView.error; wxText = wxView.text; wxTemp = wxView.temp;
  if (gDataMux) xSemaphoreGive(gDataMux);
  doc["wxvalid"] = wxValid;
  doc["wxerr"]  = wxErr;
  doc["wxtext"] = wxText;
  doc["wxtemp"] = wxTemp;
  // 显示 / 语音配置
  doc["bright"]      = cfg.bright;
  doc["nighton"]     = cfg.nightOn;
  doc["nightfrom"]   = minToHM(cfg.nightFrom);
  doc["nightto"]     = minToHM(cfg.nightTo);
  doc["nightbright"] = cfg.nightBright;
  doc["rot180"]      = cfg.rot180;
  doc["voiceon"]     = cfg.voiceOn;
  doc["voicevol"]    = cfg.voiceVol;
  doc["voicet"]      = cfg.voiceTimes;
  doc["voicebusy"]   = gVoicePlaying;
  doc["curbright"]   = gLightCur;

  JsonArray devs = doc["devs"].to<JsonArray>();
  if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
  for (uint8_t i = 0; i < cfg.devCount; ++i) {
    DeviceData& d = devData[i];
    updateStale(d);
    JsonObject o = devs.add<JsonObject>();
    o["id"]    = cfg.devId[i];
    o["name"]  = cfg.devName[i];
    o["ok"]    = d.ok;
    o["error"] = d.error.c_str();
    o["age"]   = d.lastOkMs ? (int)((millis() - d.lastOkMs) / 1000) : -1;
    o["stale"] = d.stale;         // true = 云端有返回但设备早已停止上报 => 掉线
    o["data_age"] = d.dataAge;    // 设备最后一次上报距今秒数, -1=未知
    o["data_ts"]  = d.dataTs;     // 设备上报时间戳
    JsonArray fs = o["fields"].to<JsonArray>();
    for (auto& kv : d.fields) {
      JsonObject f = fs.add<JsonObject>();
      f["k"] = kv.k.c_str();
      f["v"] = kv.v.c_str();
    }
    o["raw"] = d.raw.c_str();
  }
  if (gDataMux) xSemaphoreGive(gDataMux);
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

// 保存后统一回复; restart=true 时稍后重启 (保存/修改 Wi-Fi 后需重启去连路由器)。
// API Key 与设备配置保存后立即生效, 不需要重启: 配网完成后设备切到看板, 页面提示横幅消失。
static void replySaved(bool restart) {
  saveConfig();
  setForceAp(false);
  JsonDocument doc;
  doc["ok"] = true;
  doc["reboot"] = restart;
  JsonArray miss = doc["missing"].to<JsonArray>();
  if (!cfg.wifiCount)       miss.add("Wi-Fi");
  if (!cfg.apiKey.length()) miss.add("API Key");
  if (!cfg.devCount)        miss.add("设备 ID");
  sendJson(200, doc);
  if (restart) gRebootAt = millis() + 900;
}

static void handleWifi() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }

  // 删除一组已记忆的 Wi-Fi: 立即写入 NVS 生效, 不必重启
  String del = doc["del"] | ""; del.trim();
  if (del.length()) {
    bool found = false;
    for (uint8_t i = 0; i < cfg.wifiCount; ++i) {
      if (cfg.wifiSsid[i] == del) {
        for (uint8_t j = i; j + 1 < cfg.wifiCount; ++j) { cfg.wifiSsid[j] = cfg.wifiSsid[j + 1]; cfg.wifiPass[j] = cfg.wifiPass[j + 1]; }
        cfg.wifiCount--;
        cfg.wifiSsid[cfg.wifiCount] = ""; cfg.wifiPass[cfg.wifiCount] = "";
        found = true;
        break;
      }
    }
    if (cfg.wifiCount) {
      if (cfg.ssid == del) { cfg.ssid = cfg.wifiSsid[0]; cfg.pass = cfg.wifiPass[0]; }
      gWifiTryIdx = (gWifiTryIdx < cfg.wifiCount) ? gWifiTryIdx : 0;
    } else {
      cfg.ssid = ""; cfg.pass = "";
    }
    saveConfig();
    sendResult(200, found, found ? "" : "未找到该 Wi-Fi");
    return;
  }

  String ssid = doc["ssid"] | ""; ssid.trim();
  String pass = doc["pass"] | "";
  if (!ssid.length() || ssid.length() > 32) { sendResult(400, false, "Wi-Fi 名称不能为空且不超过 32 字符"); return; }
  if (pass.length() > 64)                   { sendResult(400, false, "Wi-Fi 密码过长"); return; }

  // 添加/更新一组: 已存在则更新密码 (密码留空 = 保持原密码) 并移到列表头;
  // 新账号插到列表头; 超过 5 组时淘汰排在最后 (最久没保存过的) 的那组
  int idx = -1;
  for (uint8_t i = 0; i < cfg.wifiCount; ++i) if (cfg.wifiSsid[i] == ssid) { idx = i; break; }
  if (idx >= 0) {
    String keep = pass.length() ? pass : cfg.wifiPass[idx];
    for (uint8_t j = (uint8_t)idx; j > 0; --j) { cfg.wifiSsid[j] = cfg.wifiSsid[j - 1]; cfg.wifiPass[j] = cfg.wifiPass[j - 1]; }
    cfg.wifiSsid[0] = ssid;
    cfg.wifiPass[0] = keep;
  } else {
    uint8_t last = (cfg.wifiCount < MAX_WIFI) ? cfg.wifiCount : (uint8_t)(MAX_WIFI - 1);
    for (uint8_t j = last; j > 0; --j) { cfg.wifiSsid[j] = cfg.wifiSsid[j - 1]; cfg.wifiPass[j] = cfg.wifiPass[j - 1]; }
    cfg.wifiSsid[0] = ssid;
    cfg.wifiPass[0] = pass;
    cfg.wifiCount = (uint8_t)(last + 1);
  }
  cfg.ssid = ssid;
  cfg.pass = cfg.wifiPass[0];
  replySaved(true);       // 重启后按实际能扫描到的已记忆 Wi-Fi 自动连接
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
  if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
  cfg.apiKey = key;
  cfg.region = region ? 1 : 0;
  cfg.interval = (uint16_t)interval;
  cfg.rotateSec = (uint16_t)rotate;
  if (gCfgMux) xSemaphoreGive(gCfgMux);
  replySaved(false);
}

// 和风天气配置: {key, city(LocationID), cname(显示城市名), host(可选 API Host)}
static void handleWeatherCfg() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  String key   = doc["key"]   | ""; key.trim();
  String city  = doc["city"]  | ""; city.trim();
  String cname = doc["cname"] | ""; cname.trim();
  String host  = doc["host"]  | ""; host.trim();
  String lon   = doc["lon"]   | ""; lon.trim();
  String lat   = doc["lat"]   | ""; lat.trim();
  // 经纬度只接受数字/小数/负号 (和风分钟降水、空气质量、预警接口需要), 非法则丢弃
  auto coordOk = [](const String& v) {
    if (!v.length() || v.length() > 12) return false;
    return v.indexOf(',') < 0 && v.indexOf(' ') < 0;
  };
  if (!coordOk(lon) || !coordOk(lat)) { lon = ""; lat = ""; }
  if (lon.length()) { char* ep = nullptr; strtod(lon.c_str(), &ep); if (ep == lon.c_str() || *ep) { lon = ""; lat = ""; } }
  if (lat.length()) { char* ep = nullptr; strtod(lat.c_str(), &ep); if (ep == lat.c_str() || *ep) { lon = ""; lat = ""; } }
  if (key.length() > 120)   { sendResult(400, false, "和风天气 API Key 过长"); return; }
  if (key.length() && key.length() < 16) { sendResult(400, false, "和风天气 API Key 格式不对"); return; }
  if (city.length() > 32)   { sendResult(400, false, "城市 LocationID 过长"); return; }
  for (size_t i = 0; i < city.length(); ++i) {
    char c = city[i];
    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_')) {
      sendResult(400, false, "城市 LocationID 只能包含数字/字母 (如 101010100)"); return;
    }
  }
  if ((key.length() && !city.length()) || (!key.length() && city.length())) {
    sendResult(400, false, "和风天气 API Key 与城市 LocationID 需同时填写"); return;
  }
  if (cname.length() > 24) cname = cname.substring(0, 24);
  if (host.length() > 80)  { sendResult(400, false, "API Host 过长"); return; }
  if (host.length()) {
    if (host.startsWith("https://")) host = host.substring(8);
    if (host.startsWith("http://"))  host = host.substring(7);
    while (host.endsWith("/")) host.remove(host.length() - 1);
    if (!host.length()) host = "devapi.qweather.com";
    if (host.indexOf('/') >= 0 || host.indexOf(' ') >= 0) { sendResult(400, false, "API Host 格式不对 (只填域名)"); return; }
  }
  if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
  cfg.wKey = key;
  cfg.wCity = city;
  cfg.wCityName = cname;
  cfg.wHost = host.length() ? host : String("devapi.qweather.com");
  // 城市变化时经纬度由网页点选候选带入 (空则天气拉取时自动按 LocationID 反查并保存)
  cfg.wLon = lon;
  cfg.wLat = lat;
  if (gCfgMux) xSemaphoreGive(gCfgMux);
  if (!key.length()) wxSetError("未配置");
  gWxDue = true;                 // 立即拉取一次
  replySaved(false);
}

// 城市搜索 (由网页提交, 实际 HTTPS 请求在 netTask 里执行 —— loop 任务上下文里可用堆偏小, TLS 握手易失败)
static SemaphoreHandle_t gWxsMux = nullptr;
static volatile uint8_t gWxsState = 0;     // 0=空闲 1=待处理 2=已完成
static String gWxsQ, gWxsKey, gWxsHost, gWxsResp;

static String wxSearchBody(const String& q, const String& key, const String& hostIn) {
  auto failJson = [](const String& msg) {
    JsonDocument d; d["ok"] = false; d["error"] = msg;
    String s; serializeJson(d, s); return s;
  };
  String host = wxNormHost(hostIn);
  String path = String("/geo/v2/city/lookup?location=") + wxUrlEncode(q) +
                "&key=" + wxUrlEncode(key) + "&number=10&lang=zh";
  Serial.printf("[WXS] q=%s host=%s heap=%u\n", q.c_str(), host.c_str(), (unsigned)ESP.getFreeHeap());
  String body, lastErr = "城市搜索失败";
  for (int attempt = 0; attempt < 2; ++attempt) {
    WiFiClientSecure client;
    client.setInsecure();              // 和风 CDN 证书链较新, 内置 CA 校验通不过; 走 TLS 加密不校验证书
    client.setHandshakeTimeout(10);
    int code = 0;
    String err;
    body = wxRawGet(client, host, path, code, err);
    Serial.printf("[WXS] try %d code=%d bodyLen=%u err=%s\n", attempt, code, (unsigned)body.length(), err.c_str());
    if (body.length()) { lastErr = ""; break; }
    lastErr = err.length() ? err : String("城市搜索失败");
  }
  if (!body.length()) return failJson(lastErr);
  JsonDocument doc;
  if (deserializeJson(doc, body)) return failJson("城市数据解析失败");
  const char* code = doc["code"] | "";
  if (strcmp(code, "200") != 0) return failJson(wxCodeMsg(code));
  JsonDocument out;
  out["ok"] = true;
  JsonArray arr = out["list"].to<JsonArray>();
  JsonArray locs = doc["location"].as<JsonArray>();
  int n = 0;
  for (JsonObject l : locs) {
    if (n >= 10) break;
    JsonObject o = arr.add<JsonObject>();
    o["id"]      = l["id"] | "";
    o["name"]    = l["name"] | "";
    o["adm1"]    = l["adm1"] | "";
    o["adm2"]    = l["adm2"] | "";
    o["country"] = l["country"] | "";
    o["lon"]     = l["lon"] | "";
    o["lat"]     = l["lat"] | "";
    n++;
  }
  if (n == 0) return failJson(String("没有找到「") + q + "」相关的城市");
  String s; serializeJson(out, s);
  Serial.printf("[WXS] ok n=%d\n", n);
  return s;
}

// 城市搜索: GET /api/wx_search?q=城市名[&key=..&host=..] -> 和风 GeoAPI /geo/v2/city/lookup
// 返回 {ok:true, list:[{id,name,adm1,adm2,country}]} 供网页端人工点选正确的城市
static void handleWxSearch() {
  String q = server.hasArg("q") ? server.arg("q") : String("");
  q.trim();
  if (!q.length()) { sendResult(400, false, "请输入城市名称"); return; }
  if (q.length() > 40) { sendResult(400, false, "城市名称过长"); return; }
  String key = server.hasArg("key") ? server.arg("key") : String("");
  key.trim();
  if (key.length() < 16) {
    if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
    key = cfg.wKey;
    if (gCfgMux) xSemaphoreGive(gCfgMux);
  }
  if (key.length() < 16) { sendResult(200, false, "请先填写和风天气 API Key"); return; }
  String host = server.hasArg("host") ? server.arg("host") : String("");
  if (!host.length()) {
    if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
    host = cfg.wHost;
    if (gCfgMux) xSemaphoreGive(gCfgMux);
  }
  if (gWxsState != 0) { sendResult(200, false, "正在搜索其他城市, 请稍候"); return; }
  if (gWxsMux) xSemaphoreTake(gWxsMux, portMAX_DELAY);
  gWxsQ = q; gWxsKey = key; gWxsHost = host; gWxsResp = "";
  gWxsState = 1;
  if (gWxsMux) xSemaphoreGive(gWxsMux);

  // 等 netTask 完成 (期间保持触摸响应)
  uint32_t t0 = millis();
  while (gWxsState != 2 && millis() - t0 < 25000) { touchPoll(); delay(2); }
  if (gWxsState != 2) { gWxsState = 0; sendResult(200, false, "城市搜索超时, 请重试"); return; }
  if (gWxsMux) xSemaphoreTake(gWxsMux, portMAX_DELAY);
  String resp = gWxsResp;
  gWxsState = 0;
  if (gWxsMux) xSemaphoreGive(gWxsMux);
  server.send(200, "application/json; charset=utf-8", resp);
}

// 亮度实时调节 + 自动保存: POST /api/bright  {bright:0~100} 或 {night_bright:0~100} (可同时)
static void handleBrightCfg() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  bool hasB  = !doc["bright"].isNull();
  bool hasNB = !doc["night_bright"].isNull();
  if (!hasB && !hasNB) { sendResult(400, false, "缺少亮度参数"); return; }
  int b = -1, nb = -1;
  if (hasB) {
    b = doc["bright"] | -1;
    if (b < 0 || b > 100) { sendResult(400, false, "亮度应在 0~100 之间"); return; }
  }
  if (hasNB) {
    nb = doc["night_bright"] | -1;
    if (nb < 0 || nb > 100) { sendResult(400, false, "夜间亮度应在 0~100 之间"); return; }
  }
  if (hasB)  cfg.bright = (uint8_t)b;
  if (hasNB) cfg.nightBright = (uint8_t)nb;
  saveConfig();                       // 自动保存到 NVS (仅亮度字段变化)
  if (hasB) {
    gLightPreviewUntil = 0;
    lightService(true);               // 立即按当前时段目标亮度生效
  } else {
    // 拖动「夜间亮度」: 无论当前是否在夜间时段都先即时预览, 2 秒后 loop 的 lightService 再恢复为目标亮度
    lightApply(cfg.nightBright);
    gLightPreviewUntil = millis() + 2000;
    Serial.printf("[LIGHT] preview night brightness -> %u%%\n", (unsigned)cfg.nightBright);
  }
  JsonDocument r;
  r["ok"] = true;
  r["bright"] = cfg.bright;
  r["night_bright"] = cfg.nightBright;
  r["curbright"] = gLightCur;
  sendJson(200, r);
}

// 屏幕旋转 180° 开关 (即时生效并自动保存): POST /api/rotate  {rot180:true/false}
static void handleRotateCfg() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  if (doc["rot180"].isNull()) { sendResult(400, false, "缺少 rot180 参数"); return; }
  bool on = doc["rot180"] | false;
  cfg.rot180 = on;
  gRot180 = on;
  saveConfig();
  gRotDirty = true;                   // 由 loop 任务重绘并重新刷屏 (避免跨任务同时操作画布)
  Serial.printf("[ROT] rot180=%d\n", on ? 1 : 0);
  JsonDocument r;
  r["ok"] = true;
  r["rot180"] = on;
  sendJson(200, r);
}

// 显示及语音配置 (不含亮度: 亮度由进度条拖动经 /api/bright 实时自动保存):
// {night_on, night_from, night_to, voice_on, voice_vol, voice_times}
static void handleDisplayCfg() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  bool nightOn    = doc["night_on"]     | false;
  bool voiceOn    = doc["voice_on"]     | false;
  int  voiceVol   = doc["voice_vol"]    | (int)cfg.voiceVol;
  String fstr     = doc["night_from"]   | "22:00";
  String tstr     = doc["night_to"]     | "06:00";
  String vtimes   = doc["voice_times"]  | "";
  if (voiceVol < 0 || voiceVol > 100) { sendResult(400, false, "音量应在 0~100 之间"); return; }
  uint16_t nf = 0, nt = 0;
  if (!parseHM(fstr, nf)) { sendResult(400, false, "夜晚开始时间格式应为 HH:MM"); return; }
  if (!parseHM(tstr, nt)) { sendResult(400, false, "夜晚结束时间格式应为 HH:MM"); return; }

  // 播报时间: 逗号/空格分隔的 HH:MM, 最多 6 个, 去重排序后规范化
  uint16_t arr[MAX_VOICE_TIMES];
  int cnt = 0;
  String rest = vtimes;
  rest.replace("，", ",");
  rest.replace(" ", ",");
  rest.replace(";", ",");
  while (rest.length() && cnt < MAX_VOICE_TIMES) {
    int comma = rest.indexOf(',');
    String one = (comma >= 0) ? rest.substring(0, comma) : rest;
    rest = (comma >= 0) ? rest.substring(comma + 1) : String("");
    one.trim();
    if (!one.length()) continue;
    uint16_t mm = 0;
    if (!parseHM(one, mm)) { sendResult(400, false, String("播报时间格式不对: ") + one + " (应为 HH:MM)"); return; }
    bool dup = false;
    for (int i = 0; i < cnt; ++i) if (arr[i] == mm) dup = true;
    if (!dup) arr[cnt++] = mm;
  }
  // 若输入里还有更多时间 (超过 6 个) 则拒绝
  {
    String chk = rest; chk.replace("，", ","); chk.replace(" ", ","); chk.replace(";", ","); chk.trim();
    // 去掉空片段后若还非空说明超出上限
    bool hasMore = false;
    for (size_t i = 0; i < chk.length(); ++i) if (chk[i] != ',') { hasMore = true; break; }
    if (hasMore) { sendResult(400, false, "定时播报时间最多 6 个"); return; }
  }
  for (int i = 0; i < cnt; ++i)
    for (int j = i + 1; j < cnt; ++j)
      if (arr[j] < arr[i]) { uint16_t t = arr[i]; arr[i] = arr[j]; arr[j] = t; }
  String norm;
  for (int i = 0; i < cnt; ++i) {
    if (i) norm += ",";
    norm += minToHM(arr[i]);
  }

  cfg.nightOn     = nightOn;
  cfg.nightFrom   = nf;
  cfg.nightTo     = nt;
  cfg.voiceOn     = voiceOn;
  cfg.voiceVol    = (uint8_t)voiceVol;
  cfg.voiceTimes  = norm;
  gLightPreviewUntil = 0;
  lightService(true);            // 夜晚开关/时段变更后立即按目标亮度生效
  gVoiceSpokeStamp = "";
  replySaved(false);
}

// 试听天气播报 (不等待播放完成, 回复后由 loop 立即播报)
static void handleVoiceTest() {
  if (!gVoiceReady) { sendResult(500, false, "语音模块未初始化"); return; }
  if (gVoicePlaying) { sendResult(409, false, "正在播报中, 请稍候"); return; }
  gVoiceTestPending = true;
  sendResult(200, true, "");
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
  if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
  cfg.devCount = cnt;
  for (uint8_t i = 0; i < MAX_DEVICES; ++i) {
    cfg.devId[i]   = (i < cnt) ? ids[i] : String();
    cfg.devName[i] = (i < cnt) ? names[i] : String();
  }
  if (gCfgMux) xSemaphoreGive(gCfgMux);
  replySaved(false);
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
      KvVec fields;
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
          f["k"] = kv.k.c_str();
          f["v"] = kv.v.c_str();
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

// 网络诊断: 依次检查 DNS / TCP 443 / TLS 握手, 定位轮询失败原因
static void handleNetTest() {
  JsonDocument doc;
  const char* host = BASE_CN;
  IPAddress ip;
  bool dnsOk = WiFi.hostByName(host, ip);
  doc["host"] = host;
  doc["dns_ok"] = dnsOk;
  if (dnsOk) doc["ip"] = ip.toString();
  doc["heap_before"] = ESP.getFreeHeap();
  WiFiClient plain;
  plain.setTimeout(5000);
  bool tcpOk = dnsOk && plain.connect(ip, 443);
  doc["tcp443"] = tcpOk;
  if (tcpOk) plain.stop();
  doc["heap_after_tcp"] = ESP.getFreeHeap();
  WiFiClientSecure tls;
  tls.setCACert(CA_BUNDLE);
  tls.setHandshakeTimeout(10);
  tls.setTimeout(8000);
  bool tlsOk = tls.connect(host, 443);
  doc["tls_ok"] = tlsOk;
  char eb[128] = {0};
  tls.lastError(eb, sizeof(eb));
  doc["tls_err"] = eb;
  if (tlsOk) tls.stop();
  tls.stop();
  doc["heap_after_tls"] = ESP.getFreeHeap();
  WiFiClientSecure tls2;
  tls2.setInsecure();
  tls2.setHandshakeTimeout(10);
  tls2.setTimeout(8000);
  bool tls2Ok = tls2.connect(host, 443);
  doc["tls_insecure_ok"] = tls2Ok;
  char eb2[128] = {0};
  tls2.lastError(eb2, sizeof(eb2));
  doc["tls_insecure_err"] = eb2;
  tls2.stop();
  doc["heap_after_tls2"] = ESP.getFreeHeap();
  doc["min_heap"] = ESP.getMinFreeHeap();
  doc["uptime"] = millis() / 1000;
  sendJson(200, doc);
}

static void handleSetup() {
  setForceAp(true);
  sendResult(200, true, "");
  gRebootAt = millis() + 600;
}

// ============================ 系统信息 / 在线升级 (OTA) ============================
#define OTA_REPO_OWNER "o364304975"
#define OTA_REPO_NAME  "XY-GF"
#define OTA_BRANCH     "main"
// 升级源镜像 (按顺序尝试): jsDelivr CDN -> ghproxy.net -> raw.githubusercontent.com
#define OTA_MIRROR_COUNT 3
static const char* const OTA_MIRROR_HOST[OTA_MIRROR_COUNT] = {
  "cdn.jsdelivr.net", "ghproxy.net", "raw.githubusercontent.com"
};
static String otaMirrorPath(uint8_t idx, const String& rel) {
  if (idx == 0) return String("/gh/") + OTA_REPO_OWNER + "/" + OTA_REPO_NAME + "@" + OTA_BRANCH + "/" + rel;
  if (idx == 1) return String("/https://raw.githubusercontent.com/") + OTA_REPO_OWNER + "/" + OTA_REPO_NAME + "/" + OTA_BRANCH + "/" + rel;
  return String("/") + OTA_REPO_OWNER + "/" + OTA_REPO_NAME + "/" + OTA_BRANCH + "/" + rel;
}
#define OTA_VERSION_REL "firmware/version.json"
static constexpr uint32_t OTA_AUTO_MS = 6UL * 3600UL * 1000UL;    // 自动检测周期: 6 小时

static SemaphoreHandle_t gOtaMux = nullptr;
static volatile uint8_t  gOtaState = 0;       // 0 空闲 1 手动请求 2 检测中 3 下载/写入 4 成功待重启 5 失败 6 已是最新
static volatile uint8_t  gOtaProgress = 0;    // 0~100
static String gOtaMsg = "尚未检查";
static String gOtaLastCheck = "";             // 上次检查时间 "MM-DD HH:MM"
static String gOtaAvail = "";                 // 远端最新版本
static uint32_t gOtaLastMs = 0;               // 上次检查的 millis (仅网络任务访问)
static bool gFactoryPending = false;          // 网页点「恢复出厂设置」后由 loop 执行清空并重启

static void otaSet(uint8_t st, uint8_t prog, const String& msg) {
  if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
  gOtaState = st; gOtaProgress = prog; gOtaMsg = msg;
  if (gOtaMux) xSemaphoreGive(gOtaMux);
}
static String otaNowStr() {
  time_t t = time(nullptr);
  if (t > 1700000000) {
    struct tm tv = {}; localtime_r(&t, &tv);
    char b[24]; snprintf(b, sizeof(b), "%02d-%02d %02d:%02d", tv.tm_mon + 1, tv.tm_mday, tv.tm_hour, tv.tm_min);
    return String(b);
  }
  return String(millis() / 1000) + "s";
}
// 版本号比较 (点分数字, 如 2026.12.25.2): a > b ?
static bool otaVerNewer(const String& a, const String& b) {
  // 版本命名分两套: 旧版为日期式 (2026.12.25.27), 新版为 V 前缀 (V0.0.1)。
  // V 前缀一律视为比日期式更新: 既能挡住 CDN 缓存里的旧日期版本被当成"新版本"把设备降级,
  // 也让仍在日期版本上的设备可以自动升到 V 系列。
  bool av = a.length() && (a[0] == 'V' || a[0] == 'v');
  bool bv = b.length() && (b[0] == 'V' || b[0] == 'v');
  if (av != bv) return av;
  int ia = 0, ib = 0, la = a.length(), lb = b.length();
  while (ia < la || ib < lb) {
    long va = 0, vb = 0;
    while (ia < la && a[ia] != '.') { if (a[ia] >= '0' && a[ia] <= '9') va = va * 10 + (a[ia] - '0'); ia++; }
    while (ib < lb && b[ib] != '.') { if (b[ib] >= '0' && b[ib] <= '9') vb = vb * 10 + (b[ib] - '0'); ib++; }
    if (va != vb) return va > vb;
    if (ia < la) ia++;
    if (ib < lb) ib++;
  }
  return false;
}

// 升级缓冲: 先把固件完整收到 PSRAM, 再一次性写入 Flash。
// 原因: ESP32-S3 擦/写 Flash 时会短暂挂起 PSRAM 访问, RGB 面板(DMA/刷新缓冲)取数不及时会导致整屏滚动。
// 接收阶段不写 Flash 画面稳定(可正常显示进度), 真正落盘时短暂熄灭背光遮住滚动, 写完立刻恢复背光显示结果。
static uint8_t* gOtaRam = nullptr;
static size_t   gOtaRamCap = 0;
static volatile bool gOtaFlashing = false;
static void otaRamFree() {
  if (gOtaRam) { free(gOtaRam); gOtaRam = nullptr; }
  gOtaRamCap = 0;
}
static bool otaRamAlloc(size_t cap) {
  otaRamFree();
  if (cap > 3145728UL) cap = 3145728UL;      // OTA 分区大小 (3MB)
  gOtaRam = (uint8_t*)heap_caps_malloc(cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!gOtaRam) { Serial.printf("[OTA] psram buffer alloc %u failed\n", (unsigned)cap); return false; }
  gOtaRamCap = cap;
  Serial.printf("[OTA] psram buffer %u KB ready\n", (unsigned)(cap / 1024));
  return true;
}
// 把 PSRAM 里的固件写入 OTA 分区 (落盘期间熄背光)
static bool otaFlashRam(const uint8_t* data, size_t len, String& err) {
  gOtaFlashing = true;
  lightBlank(true);
  bool ok = false;
  if (len == 0) {
    err = "固件内容为空";
  } else if (!Update.begin(len, U_FLASH)) {
    err = String("无法写入升级分区: ") + Update.errorString();
  } else {
    size_t off = 0;
    while (off < len) {
      size_t chunk = len - off; if (chunk > 32768) chunk = 32768;
      size_t wr = Update.write((uint8_t*)(data + off), chunk);
      if (wr != chunk) { err = String("写入固件失败: ") + Update.errorString(); break; }
      off += chunk;
      delay(1);
    }
    if (off == len) {
      if (!Update.end(true)) err = String("固件校验失败: ") + Update.errorString();
      else ok = true;
    } else {
      Update.abort();
    }
  }
  lightBlank(false);
  gOtaFlashing = false;
  Serial.printf("[OTA] flash ram %s: %u/%u bytes\n", ok ? "ok" : "fail", (unsigned)len, (unsigned)len);
  return ok;
}

// 下载固件并写入另一个 OTA 分区 (HTTPS, 不校验证书; 支持 Content-Length 与 chunked)
static bool otaDownload(const String& host, const String& path, String& err) {
  WiFiClientSecure c;
  c.setInsecure();
  c.setTimeout(15000);
  c.setHandshakeTimeout(12);
  if (!c.connect(host.c_str(), 443)) { err = "连接升级服务器失败"; return false; }
  String req = String("GET ") + path + " HTTP/1.1\r\nHost: " + host +
               "\r\nUser-Agent: ESP32-SolarDisplay/" + FW_VERSION +
               "\r\nAccept: */*\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n";
  c.print(req);
  String status;
  uint32_t t0 = millis();
  while (millis() - t0 < 10000) {
    if (c.available()) { status = c.readStringUntil('\n'); break; }
    if (!c.connected()) break;
    delay(1);
  }
  status.trim();
  int code = 0;
  { int sp = status.indexOf(' '); if (sp > 0) code = status.substring(sp + 1).toInt(); }
  if (code != 200) { c.stop(); err = String("固件下载失败 HTTP ") + code; return false; }
  int contentLen = -1; bool chunked = false, encoded = false;
  t0 = millis();
  while (millis() - t0 < 10000) {
    if (!c.available()) { if (!c.connected()) break; delay(1); continue; }
    String h = c.readStringUntil('\n'); h.trim(); t0 = millis();
    if (!h.length()) break;
    String hl = h; hl.toLowerCase();
    if (hl.startsWith("content-length:")) contentLen = hl.substring(15).toInt();
    else if (hl.startsWith("transfer-encoding:") && hl.indexOf("chunked") >= 0) chunked = true;
    else if (hl.startsWith("content-encoding:")) {
      if (hl.indexOf("identity") < 0) encoded = true;
    }
  }
  if (encoded) { c.stop(); err = "升级包被压缩(Content-Encoding)"; return false; }
  const size_t totalGuess = contentLen > 0 ? (size_t)contentLen : (size_t)3100000;
  // 优先缓存到 PSRAM 再落盘; 分配失败时退化为边收边写并全程熄背光
  bool ramMode = otaRamAlloc(totalGuess);
  bool upBegun = false;
  bool blanked = false;
  if (!ramMode) {
    lightBlank(true); blanked = true;
    if (!Update.begin(contentLen > 0 ? (size_t)contentLen : (size_t)UPDATE_SIZE_UNKNOWN, U_FLASH)) {
      err = String("无法写入升级分区: ") + Update.errorString();
      c.stop(); lightBlank(false); return false;
    }
    upBegun = true;
  }
  uint8_t buf[2048];
  size_t got = 0; uint32_t lastAct = millis();
  bool bad = false;
  auto putBytes = [&](const uint8_t* p, size_t n) -> bool {
    if (ramMode) {
      if (got + n > gOtaRamCap) { err = "固件超出升级分区容量"; return false; }
      memcpy(gOtaRam + got, p, n);
    } else {
      size_t wr = Update.write((uint8_t*)p, n);
      if (wr != n) { err = String("写入固件失败: ") + Update.errorString(); return false; }
    }
    got += n; lastAct = millis();
    uint8_t pg = (uint8_t)((uint64_t)got * 100ULL / (uint64_t)totalGuess);
    if (pg > 99) pg = 99;
    if (pg != gOtaProgress) {
      if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
      gOtaProgress = pg;
      if (gOtaMux) xSemaphoreGive(gOtaMux);
    }
    if ((got & 0x3FFFF) < 2048)
      Serial.printf("[OTA] downloaded %u/%d (%u%%)\n", (unsigned)got, contentLen, (unsigned)pg);
    return true;
  };

  if (chunked) {
    // 逐块解析: <hex size>\r\n<data>\r\n ... 0\r\n
    while (!bad) {
      String cl;
      uint32_t tl = millis();
      while (millis() - tl < 15000) {
        if (c.available()) { cl = c.readStringUntil('\n'); break; }
        if (!c.connected()) break;
        delay(1);
      }
      cl.trim();
      if (!cl.length()) break;
      long sz = strtol(cl.c_str(), nullptr, 16);
      if (sz <= 0) break;
      long need = sz;
      while (need > 0) {
        int want = need < (long)sizeof(buf) ? (int)need : (int)sizeof(buf);
        int av = c.available();
        if (av <= 0) {
          if (!c.connected()) { bad = true; err = "固件下载超时"; break; }
          if (millis() - lastAct > 15000) { bad = true; err = "固件下载超时"; break; }
          delay(1); continue;
        }
        if (av < want) want = av;
        int n = c.read(buf, want);
        if (n <= 0) continue;
        if (!putBytes(buf, (size_t)n)) { bad = true; break; }
        need -= n;
      }
      // 块尾 CRLF
      if (!bad) {
        uint32_t tc = millis();
        while (millis() - tc < 1500 && !c.available() && c.connected()) delay(1);
        if (c.available()) { String crlf = c.readStringUntil('\n'); (void)crlf; }
      }
    }
  } else {
    int rem = contentLen;
    while (rem > 0 && !bad) {
      int av = c.available();
      if (av <= 0) {
        if (!c.connected()) break;
        if (millis() - lastAct > 15000) { err = "固件下载超时"; bad = true; break; }
        delay(1); continue;
      }
      int want = rem < (int)sizeof(buf) ? rem : (int)sizeof(buf);
      if (av < want) want = av;
      int n = c.read(buf, want);
      if (n <= 0) continue;
      if (!putBytes(buf, (size_t)n)) { bad = true; break; }
      rem -= n;
    }
    if (!bad && rem > 0) { err = String("固件下载不完整 ") + (unsigned)got + "/" + contentLen; bad = true; }
  }
  c.stop();
  if (bad) {
    if (ramMode) otaRamFree();
    else if (upBegun) { Update.abort(); lightBlank(false); }
    return false;
  }
  if (contentLen > 0 && got != (size_t)contentLen) {
    err = String("固件下载不完整 ") + (unsigned)got + "/" + contentLen;
    if (ramMode) otaRamFree();
    else if (upBegun) { Update.abort(); lightBlank(false); }
    return false;
  }
  if (!ramMode) {
    if (!Update.end(true)) { err = String("固件校验失败: ") + Update.errorString(); lightBlank(false); return false; }
    if (blanked) lightBlank(false);
    Serial.printf("[OTA] downloaded ok (direct): %u bytes from %s\n", (unsigned)got, host.c_str());
    return true;
  }
  // 固件已完整收进 PSRAM: 熄背光短时落盘, 避免写 Flash 时画面滚动
  String ferr;
  bool ok = otaFlashRam(gOtaRam, got, ferr);
  otaRamFree();
  if (!ok) { err = ferr.length() ? ferr : String("固件写入失败"); return false; }
  Serial.printf("[OTA] downloaded ok: %u bytes from %s\n", (unsigned)got, host.c_str());
  return true;
}

// 检查更新; 有新版本则自动下载写入并重启 (网络任务里执行)
static void otaCheckAndUpdate(bool manual) {
  (void)manual;
  otaSet(2, 0, "正在检测更新…");
  gOtaLastMs = millis();
  gOtaLastCheck = otaNowStr();
  String lastErr, rv, rf;
  int startIdx = -1;
  // 依次向每个镜像取 version.json, 取所有可用结果中版本号最高的那个:
  // CDN (如 jsDelivr) 的 @main 缓存可能长时间滞后, 只看第一个成功的镜像会把旧版本误判成"已是最新"
  for (uint8_t i = 0; i < OTA_MIRROR_COUNT; ++i) {
    WiFiClientSecure c;
    c.setInsecure();
    c.setTimeout(8000);
    c.setHandshakeTimeout(8);
    int code = 0;
    String e2;
    // 加时间戳参数尽量绕开代理缓存
    String vpath = otaMirrorPath(i, OTA_VERSION_REL) + "?t=" + String(millis());
    String body = wxRawGet(c, OTA_MIRROR_HOST[i], vpath, code, e2);
    c.stop();
    if (!body.length()) {
      lastErr = e2;
      Serial.printf("[OTA] mirror %s check fail: %s\n", OTA_MIRROR_HOST[i], e2.c_str());
      continue;
    }
    JsonDocument md;
    if (deserializeJson(md, body)) {
      lastErr = "版本信息解析失败";
      Serial.printf("[OTA] mirror %s version json parse fail\n", OTA_MIRROR_HOST[i]);
      continue;
    }
    String v = md["version"] | "";
    String f = md["file"] | "";
    Serial.printf("[OTA] mirror %s version=%s\n", OTA_MIRROR_HOST[i], v.c_str());
    if (!v.length() || !f.length()) { lastErr = "版本信息不完整 (version/file)"; continue; }
    if (!rv.length() || otaVerNewer(v, rv)) { rv = v; rf = f; startIdx = (int)i; }
  }
  if (startIdx < 0) {
    otaSet(5, 0, String("检查更新失败: ") + (lastErr.length() ? lastErr : String("网络错误")));
    Serial.printf("[OTA] check fail: %s\n", lastErr.c_str());
    return;
  }
  if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
  gOtaAvail = rv;
  if (gOtaMux) xSemaphoreGive(gOtaMux);
  if (rf.startsWith("/")) rf = rf.substring(1);
  if (!otaVerNewer(rv, FW_VERSION)) {
    otaSet(6, 100, String("当前版本 ") + FW_VERSION);
    Serial.printf("[OTA] up to date: current=%s remote=%s\n", FW_VERSION, rv.c_str());
    return;
  }
  Serial.printf("[OTA] new version %s (current %s), file=%s\n", rv.c_str(), FW_VERSION, rf.c_str());
  otaSet(3, 0, String("发现新版本 ") + rv + ", 下载中…");
  String dlErr;
  bool ok = false;
  for (uint8_t k = 0; k < OTA_MIRROR_COUNT && !ok; ++k) {
    uint8_t i = (uint8_t)((startIdx + k) % OTA_MIRROR_COUNT);
    String e2;
    Serial.printf("[OTA] download try %s\n", OTA_MIRROR_HOST[i]);
    String fpath = otaMirrorPath(i, rf) + "?v=" + rv;
    if (otaDownload(OTA_MIRROR_HOST[i], fpath, e2)) { ok = true; break; }
    dlErr = e2;
    Serial.printf("[OTA] mirror %s download fail: %s\n", OTA_MIRROR_HOST[i], e2.c_str());
  }
  if (!ok) {
    otaSet(5, gOtaProgress, String("升级失败: ") + (dlErr.length() ? dlErr : String("下载失败")));
    Serial.printf("[OTA] fail: %s\n", dlErr.c_str());
    return;
  }
  otaSet(4, 100, String("升级成功 ") + rv + ", 即将重启…");
  Serial.println("[OTA] update ok, rebooting...");
  gRebootAt = millis() + 2500;
}

// 本地固件导入 (网页 multipart 上传 .bin, 写入另一个 OTA 分区)
static bool   gOtaUpOk = false;
static String gOtaUpErr;
static size_t gOtaUpSize = 0;
static size_t gOtaUpTotal = 0;      // 预估固件总大小 (Content-Length 去掉 multipart 头部开销)
static bool   gOtaUpStarted = false;
static bool   gOtaUpBlanked = false; // 退化模式: 边收边写时全程熄背光
static size_t gOtaUpRamLen = 0;

static void handleOtaUploadData() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    gOtaUpOk = false; gOtaUpErr = ""; gOtaUpSize = 0; gOtaUpStarted = false; gOtaUpBlanked = false;
    gOtaUpRamLen = 0;
    otaRamFree();
    int cl = server.header("Content-Length").toInt();
    gOtaUpTotal = (cl > 300) ? (size_t)(cl - 300) : (size_t)0;
    Serial.printf("[OTA] local upload start: %s (total~%u)\n", up.filename.c_str(), (unsigned)gOtaUpTotal);
    // 优先缓存到 PSRAM: 接收阶段不写 Flash, 屏幕不会滚动, 还能正常显示进度遮罩
    if (otaRamAlloc(3145728UL)) {
      gOtaUpStarted = true;
    } else {
      // 退化: 边收边写, 全程熄背光遮住写 Flash 导致的滚屏
      lightBlank(true); gOtaUpBlanked = true;
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) gOtaUpErr = String("无法开始升级: ") + Update.errorString();
      else gOtaUpStarted = true;
    }
    if (gOtaUpStarted) {
      otaSet(3, 0, "正在接收新固件…");
      gOtaUiActive = true; gOtaUiState = 3; gOtaUiProg = 0; gOtaUiText = "正在接收新固件…";
      if (gUiScreen == UI_SCR_DASH) uiRender();       // 静态显示遮罩 (上传期间 loop 被 WebServer 占用, 进度在完成后显示结果)
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!gOtaUpStarted) return;
    if (gOtaRam) {
      if (gOtaUpRamLen + up.currentSize > gOtaRamCap) {
        gOtaUpErr = "固件超出升级分区容量";
        gOtaUpStarted = false;
        otaRamFree();
        return;
      }
      if (up.currentSize) memcpy(gOtaRam + gOtaUpRamLen, up.buf, up.currentSize);
      gOtaUpRamLen += up.currentSize;
      gOtaUpSize = gOtaUpRamLen;
    } else {
      gOtaUpSize += up.currentSize;
      if (Update.write(up.buf, up.currentSize) != up.currentSize) {
        gOtaUpErr = String("写入固件失败: ") + Update.errorString();
        gOtaUpStarted = false;
        Update.abort();
        return;
      }
    }
    if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
    uint8_t pg = (uint8_t)(gOtaUpSize / 4000);
    if (pg >= 100) pg = 99;
    gOtaProgress = pg;
    if (gOtaMux) xSemaphoreGive(gOtaMux);
  } else if (up.status == UPLOAD_FILE_END) {
    if (gOtaRam && gOtaUpStarted) {
      gOtaUpSize = gOtaUpRamLen;
      String ferr;
      if (otaFlashRam(gOtaRam, gOtaUpRamLen, ferr)) {
        gOtaUpOk = true;
        Serial.printf("[OTA] local upload ok: %u bytes\n", (unsigned)gOtaUpSize);
      } else {
        gOtaUpErr = ferr.length() ? ferr : String("固件写入失败");
      }
      otaRamFree();
    } else if (gOtaUpStarted) {
      if (Update.end(true)) {
        gOtaUpOk = true;
        Serial.printf("[OTA] local upload ok (direct): %u bytes\n", (unsigned)gOtaUpSize);
      } else gOtaUpErr = String("固件校验失败: ") + Update.errorString();
    } else if (!gOtaUpErr.length()) gOtaUpErr = "固件写入未开始";
    gOtaUpStarted = false;
    if (gOtaUpBlanked) { lightBlank(false); gOtaUpBlanked = false; }
    if (!gOtaUpOk) otaSet(5, 0, String("升级失败: ") + (gOtaUpErr.length() ? gOtaUpErr : String("写入失败")));
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (gOtaRam) { otaRamFree(); gOtaUpStarted = false; }
    else if (gOtaUpStarted) { Update.abort(); gOtaUpStarted = false; }
    if (gOtaUpBlanked) { lightBlank(false); gOtaUpBlanked = false; }
    if (!gOtaUpErr.length()) gOtaUpErr = "上传被中断";
    otaSet(5, 0, String("升级失败: ") + gOtaUpErr);
    Serial.println("[OTA] local upload aborted");
  }
}
static void handleOtaUploadDone() {
  JsonDocument d;
  d["ok"] = gOtaUpOk;
  if (gOtaUpOk) {
    d["size"] = (unsigned)gOtaUpSize;
    d["reboot"] = true;
  } else {
    d["error"] = gOtaUpErr.length() ? gOtaUpErr : String("升级失败");
  }
  String out; serializeJson(d, out);
  server.send(200, "application/json; charset=utf-8", out);
  if (gOtaUpOk) {
    otaSet(4, 100, String("本地固件写入成功 ") + String((unsigned)(gOtaUpSize / 1024)) + "KB, 即将重启…");
    gRebootAt = millis() + 2500;
  }
}

static void handleOtaCheck() {
  // 手动触发检测并升级: 由网络任务执行 (避免阻塞网页与触摸)
  if (gOtaState == 3 || gOtaState == 4) { sendResult(200, false, "正在升级中，请稍候"); return; }
  otaSet(1, 0, "已提交手动检查请求…");
  sendResult(200, true, "");
}

static void handleSysInfo() {
  JsonDocument doc;
  doc["fw"]        = FW_VERSION;
  doc["built"]     = FW_BUILT;
  doc["chip"]      = ESP.getChipModel();
  doc["chiprev"]   = ESP.getChipRevision();
  doc["cores"]     = ESP.getChipCores();
  doc["cpu_mhz"]   = ESP.getCpuFreqMHz();
  doc["flash_size"]= ESP.getFlashChipSize();
  doc["flash_mhz"] = ESP.getFlashChipSpeed() / 1000000;
  doc["sdk"]       = ESP.getSdkVersion();
  doc["heap_free"] = ESP.getFreeHeap();
  doc["heap_min"]  = ESP.getMinFreeHeap();
  doc["heap_total"]= ESP.getHeapSize();
  doc["psram_size"]= ESP.getPsramSize();
  doc["psram_free"]= ESP.getFreePsram();
  doc["render_us"] = gDbgDrawUs;    // 最近一次页面绘制耗时
  doc["fill_us"]   = gDbgFillUs;    // 其中: 清屏
  doc["top_us"]    = gDbgTopUs;     // 其中: 顶栏
  doc["page_us"]   = gDbgPageUs;    // 其中: 页面内容
  doc["foot_us"]   = gDbgFootUs;    // 其中: 底栏
  doc["flush_us"]  = gDbgFlushUs;   // 最近一次刷屏耗时 (字节序转换 + 推屏)
  doc["swap_us"]   = gDbgSwapUs;    // 其中字节序转换耗时
  doc["push_us"]   = gDbgPushUs;    // 其中推屏调用耗时
  doc["fb"]        = (uint32_t)(uintptr_t)gPanelFb;
  doc["sketch_size"] = ESP.getSketchSize();
  doc["sketch_free"] = ESP.getFreeSketchSpace();
  uint32_t up = millis() / 1000;
  doc["uptime"]    = up;
  doc["mac"]       = WiFi.macAddress();
  doc["ip"]        = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("");
  doc["rssi"]      = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
  doc["txpwr"]     = (int)WiFi.getTxPower();   // 当前 WiFi 发射功率 (0.25dBm 单位; 52=13dBm/11dBm 档)
  doc["ntp"]       = clockValid();
  doc["bat_mv"]    = gBatOk ? (int)(gBatV * 1000.0f + 0.5f) : 0;
  doc["bat_pct"]   = gBatOk ? gBatPct : -1;
  doc["bat_chg"]   = gBatOk ? (int)gBatChg : 0;
  doc["chg_raw"]   = (int)digitalRead(CHG_DET_PIN);
  doc["chg_evt"]   = gChgEvt;
  doc["chg_last_s"]= gChgChgMs ? (int)((millis() - gChgChgMs) / 1000) : -1;
  doc["rst_reason"]= rstReasonStr(gRstReason);
  doc["boot_cnt"]  = gBootCnt;
  doc["bat_min"]   = (gBatSessMinMv == 32767) ? 0 : (int)gBatSessMinMv;   // 本次上电以来电池电压最低值
  doc["bb_mv"]     = (int)gBbMinMv;      // 黑匣子: 上一 5 分钟窗口最低电池电压 (mV)
  doc["bb_last"]   = (int)gBbLastMv;     // 黑匣子: 该窗口末值 (mV)
  doc["bb_up"]     = (long)gBbUp;        // 黑匣子: 落盘时 uptime (s)
  doc["bb_bri"]    = (int)gBbBri;        // 黑匣子: 落盘时实际亮度
  doc["bb_chg"]    = (int)gBbChg;        // 黑匣子: 落盘时外接电源状态
  doc["bb_rssi"]   = (int)gBbRssi;
  doc["bb_cnt"]    = (unsigned)gBbCnt;
  doc["rot180"]    = gRot180 ? 1 : 0;
  {   // 顶栏双击热区 (逻辑坐标 x,y,w,h): 电池 / 时间 (诊断用)
    char hb[48];
    snprintf(hb, sizeof(hb), "%d,%d,%d,%d", gUiBatHitX, gUiBatHitY, gUiBatHitW, gUiBatHitH);
    doc["bat_hit"] = hb;
    snprintf(hb, sizeof(hb), "%d,%d,%d,%d", gUiTimeHitX, gUiTimeHitY, gUiTimeHitW, gUiTimeHitH);
    doc["time_hit"] = hb;
  }
  const esp_partition_t* rp = esp_ota_get_running_partition();
  if (rp) { doc["part"] = rp->label; doc["part_size"] = rp->size; doc["part_addr"] = (uint32_t)rp->address; }
  const esp_partition_t* np = esp_ota_get_next_update_partition(nullptr);
  if (np) { doc["nextpart"] = np->label; doc["nextpart_size"] = np->size; }
  // OTA 状态快照
  if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
  uint8_t st = gOtaState, pg = gOtaProgress;
  String msg = gOtaMsg, lc = gOtaLastCheck, av = gOtaAvail;
  if (gOtaMux) xSemaphoreGive(gOtaMux);
  doc["ota_state"] = st;
  doc["ota_progress"] = pg;
  doc["ota_msg"] = msg;
  doc["ota_last"] = lc;
  doc["ota_avail"] = av;
  doc["ota_repo"] = String(OTA_REPO_OWNER) + "/" + OTA_REPO_NAME;
  doc["ota_auto_h"] = 6;
  doc["ota_auto_left_s"] = (gOtaLastMs && millis() - gOtaLastMs < OTA_AUTO_MS) ? (uint32_t)((OTA_AUTO_MS - (millis() - gOtaLastMs)) / 1000) : 0;
  doc["defpage"] = cfg.defaultPage;
  doc["idlemin"] = cfg.idleMin;
  doc["page"] = gUiPage;
  doc["ui_scr"] = (int)gUiScreen;    // 0=无 1=配网 2=连接 3=IP引导 4=看板 5=设置
  doc["brief"] = (WiFi.status() == WL_CONNECTED) ? (WiFi.localIP().toString() + " (" + WiFi.RSSI() + "dBm)") : String("");
  sendJson(200, doc);
}
// 保存: 默认界面 + 超时返回默认界面
static void handleUiCfg() {
  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) { sendResult(400, false, "请求格式错误"); return; }
  int dp = doc["default_page"] | -1;
  int im = doc["idle_min"] | -1;
  if (dp < 0 || dp > 3)  { sendResult(400, false, "默认界面应为 0~3 (总览/电池组/天气/万年历)"); return; }
  if (im < 0 || im > 10) { sendResult(400, false, "超时时间应为 1~10 分钟 (0=关闭)"); return; }
  cfg.defaultPage = (uint8_t)dp;
  cfg.idleMin = (uint8_t)im;
  saveConfig();
  gUiLastActMs = millis();
  JsonDocument r;
  r["ok"] = true;
  r["default_page"] = cfg.defaultPage;
  r["idle_min"] = cfg.idleMin;
  sendJson(200, r);
}

static void handleFactoryReset() {
  gFactoryPending = true;
  sendResult(200, true, "");
}

static void handleNotFound() {
  String uri = server.uri();
  if (uri.startsWith("/api/")) { sendResult(404, false, "not found"); return; }
  if (gMode == MODE_SETUP) {
    if (uri == "/" || uri == "/index.html") {
      server.send_P(200, "text/html; charset=utf-8", PAGE_HTML);
    } else if (uri == "/favicon.ico") {
      server.send(204, "text/plain", "");
    } else {
      //  captive portal: 任何探测/未知地址都 302 跳到配置页, 手机连上热点后自动弹出配网页面
      String loc = String("http://") + WiFi.softAPIP().toString() + "/";
      server.sendHeader("Location", loc, true);
      server.sendHeader("Cache-Control", "no-store");
      server.send(302, "text/html",
                  String("<!DOCTYPE html><meta charset=\"utf-8\"><meta http-equiv=\"refresh\" content=\"0;url=") + loc + "\">");
    }
    return;
  }
  if (uri == "/" || uri == "/index.html") { server.send_P(200, "text/html; charset=utf-8", PAGE_HTML); return; }
  server.send(404, "text/plain", "not found");
}

// 调试/兜底: 切换屏幕页面 (不带 n 则切到下一页; ?n=0..3 指定页)
static void handlePage() {
  if (gUiScreen != UI_SCR_DASH) { sendResult(200, false, "screen not ready"); return; }
  if (server.hasArg("n")) {
    int n = server.arg("n").toInt();
    if (n < 0) n = 0;
    if (n >= UI_PAGES) n = UI_PAGES - 1;
    uiSetPage((uint8_t)n);
  } else {
    uiSwitchPage(true);
  }
  sendResult(200, true, "");
}

// 调试: 把当前画布 (800x480 RGB565 原始像素) 返回, 用于在电脑上核对屏幕画面
static void handleScreen() {
  if (!gUiReady || !gPanel) { sendResult(500, false, "screen not ready"); return; }
  // 调试: /api/screen?view=ip 临时绘制 IP 引导屏用于抓图预览 (不写配置, loop 会自动切回看板)
  String view = server.hasArg("view") ? server.arg("view") : String();
  if (view == "ip") {
    uiDrawIpScreen();
  } else if (view == "settings") {
    // 调试: 抓图预览设置界面 (不改配置; 进入后需点返回或 view=dash 恢复看板)
    uiDrawSettingsScreen();
  } else if (view == "dash") {
    gUiScreen = UI_SCR_DASH;
    uiRender();
  } else if (gUiScreen == UI_SCR_DASH) {
    if (server.hasArg("page")) {
      int p = server.arg("page").toInt();
      if (p < 0) p = 0;
      if (p >= UI_PAGES) p = UI_PAGES - 1;
      gUiPage = (uint8_t)p;
    }
    // 调试: ?view=alert 打开天气预警弹框 (可带 &apage=N 查看第 N 页), ?view=normal 关闭
    if (view == "alert") {
      if (gUiPage == 2 && wxView.alertN > 0) {
        gWxAlertOpen = true;
        gWxAlertPage = server.hasArg("apage") ? server.arg("apage").toInt() : 0;
        if (gWxAlertPage < 0) gWxAlertPage = 0;
      }
    } else if (view == "normal") {
      gWxAlertOpen = false;
      gWxAlertPage = 0;
      wxPopClear();
    }
    uiRender();
  } else if (gUiScreen == UI_SCR_SETUP) {
    if (server.hasArg("page")) uiDrawSetupScreen();
  }
  const size_t bytes = (size_t)UI_W * UI_H * 2;
  server.setContentLength(bytes);
  server.send(200, "application/octet-stream", "");
  server.sendContent((const char*)canvas.getBuffer(), bytes);
}

static void setupWebRoutes() {
  server.on("/api/page",   HTTP_GET, handlePage);
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/scan",   HTTP_GET, handleScan);
  server.on("/api/wifi",    HTTP_POST, handleWifi);
  server.on("/api/api",     HTTP_POST, handleApi);
  server.on("/api/weather", HTTP_POST, handleWeatherCfg);
  server.on("/api/wx_search", HTTP_GET, handleWxSearch);
  server.on("/api/bright",  HTTP_POST, handleBrightCfg);
  server.on("/api/rotate",  HTTP_POST, handleRotateCfg);
  server.on("/api/display", HTTP_POST, handleDisplayCfg);
  server.on("/api/voice/test", HTTP_POST, handleVoiceTest);
  server.on("/api/devices", HTTP_POST, handleDevices);
  server.on("/api/probe",  HTTP_POST, handleProbe);
  server.on("/api/reboot", HTTP_POST, handleReboot);
  server.on("/api/nettest", HTTP_GET, handleNetTest);
  server.on("/api/setup",  HTTP_POST, handleSetup);
  server.on("/api/uicfg",  HTTP_POST, handleUiCfg);
  server.on("/api/sysinfo", HTTP_GET, handleSysInfo);
  server.on("/api/ota/check", HTTP_POST, handleOtaCheck);
  server.on("/api/ota_upload", HTTP_POST, handleOtaUploadDone, handleOtaUploadData);
  server.on("/api/factory", HTTP_POST, handleFactoryReset);
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PAGE_HTML); });
  server.onNotFound(handleNotFound);
}

static void startWeb() {
  if (!gServerOn) { server.begin(); gServerOn = true; }
}

// ============================ 模式切换 ============================
// 连接成功后的收尾: 记下账号, 同步时间 (用于判断设备数据是否离线)
static void wifiConnected(uint8_t idx) {
  gWifiActive = (int8_t)idx;
  gWifiTryIdx = (uint8_t)((idx + 1) % (cfg.wifiCount ? cfg.wifiCount : 1));
  cfg.ssid = cfg.wifiSsid[idx];
  cfg.pass = cfg.wifiPass[idx];
  configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com", "pool.ntp.org");
  delay(150);
}

// 启动时连接: 扫描附近实际存在的已记忆 Wi-Fi, 扫到的按信号从强到弱优先尝试;
// 扫不到的 (隐藏 SSID / 扫描失败) 按记忆顺序排在后面兜底。成功返回 true。
static bool connectSTA(uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);   // 降低 WiFi 发射峰值电流 (默认 ~20dBm), 避免电池供电时 5V 升压被瞬间拉塌触发 IP5306 过流保护
  WiFi.setAutoReconnect(true);
  uint8_t n = (cfg.wifiCount > MAX_WIFI) ? MAX_WIFI : cfg.wifiCount;
  if (n == 0) return false;
  uint32_t t0 = millis();

  int8_t  rssi[MAX_WIFI];
  uint8_t order[MAX_WIFI];
  for (uint8_t i = 0; i < n; ++i) { rssi[i] = -128; order[i] = i; }
  int found = WiFi.scanNetworks(false, true);        // 同步扫描 (约 2~4 秒)
  if (found > 0) {
    for (uint8_t i = 0; i < n; ++i) {
      for (int k = 0; k < found; ++k) {
        if (WiFi.SSID(k) == cfg.wifiSsid[i]) {
          int r = WiFi.RSSI(k);
          if (r > (int)rssi[i]) rssi[i] = (int8_t)r;
        }
      }
    }
  }
  WiFi.scanDelete();
  // 按信号降序 (稳定冒泡: 信号相同或都没扫到的保持记忆顺序)
  for (uint8_t a = 0; a < n; ++a)
    for (uint8_t b = a + 1; b < n; ++b)
      if (rssi[order[b]] > rssi[order[a]]) { uint8_t t = order[a]; order[a] = order[b]; order[b] = t; }
  Serial.printf("[WIFI] scan=%d, try order:", found);
  for (uint8_t i = 0; i < n; ++i) Serial.printf(" #%u(%d)", (unsigned)order[i], (int)rssi[order[i]]);
  Serial.println();

  for (uint8_t c = 0; c < n; ++c) {
    uint8_t idx = order[c];
    uint32_t elapsed = millis() - t0;
    if (elapsed >= timeoutMs) break;
    uint32_t per = timeoutMs - elapsed;
    if (per > 10000) per = 10000;        // 单组最多等 10 秒
    WiFi.disconnect();
    WiFi.begin(cfg.wifiSsid[idx].c_str(), cfg.wifiPass[idx].c_str());
    uint32_t ts = millis();
    while (millis() - ts < per) {
      if (WiFi.status() == WL_CONNECTED) {
        wifiConnected(idx);
        Serial.printf("[WIFI] connected to saved #%u %s\n", (unsigned)idx, cfg.wifiSsid[idx].c_str());
        return true;
      }
      delay(100);
    }
  }
  WiFi.disconnect();
  return false;
}

static void startSetupAP() {
  gMode = MODE_SETUP;
  gApSsid = String("XIYUAN-GFZN");     // 固定热点名, 开放热点无需密码
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP);
  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(gApSsid.c_str());
  delay(200);
  dns.start(53, "*", WiFi.softAPIP()); // 所有域名都解析到本机 -> 手机连上热点后自动弹出配网页面
  startWeb();
  uiDrawSetupScreen();
  Serial.printf("[AP] ssid=%s  url=http://%s/\n", gApSsid.c_str(), WiFi.softAPIP().toString().c_str());
}

// ============================ 后台网络任务 (Core 0) ============================
// 设备轮询 / 天气拉取都在独立任务里做 (HTTPS 握手可能阻塞数秒), 这样 loop 任务可以持续响应
// 触摸滑动与网页请求, 屏幕不再因为后台拉数据而卡顿。
static void netTask(void* arg) {
  (void)arg;
  for (;;) {
    // 网页提交的城市搜索请求: 在本任务里做 HTTPS (堆更充足)
    if (gWxsState == 1) {
      String q, key, host;
      if (gWxsMux) xSemaphoreTake(gWxsMux, portMAX_DELAY);
      q = gWxsQ; key = gWxsKey; host = gWxsHost;
      if (gWxsMux) xSemaphoreGive(gWxsMux);
      String resp = wxSearchBody(q, key, host);
      if (gWxsMux) xSemaphoreTake(gWxsMux, portMAX_DELAY);
      gWxsResp = resp;
      gWxsState = 2;
      if (gWxsMux) xSemaphoreGive(gWxsMux);
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    if (gMode == MODE_STA && WiFi.status() == WL_CONNECTED) {
      String wKey, wCity, apiKey;
      uint32_t iv = 30000;
      uint8_t devCnt = 0;
      bool anyDev = false;
      if (gCfgMux) xSemaphoreTake(gCfgMux, portMAX_DELAY);
      wKey   = cfg.wKey;
      wCity  = cfg.wCity;
      apiKey = cfg.apiKey;
      iv     = (uint32_t)cfg.interval * 1000UL;
      devCnt = cfg.devCount;
      if (devCnt > MAX_DEVICES) devCnt = MAX_DEVICES;
      anyDev = apiKey.length() > 0 && devCnt > 0;
      for (uint8_t i = 0; i < devCnt && anyDev; ++i) if (!cfg.devId[i].length()) anyDev = false;
      if (gCfgMux) xSemaphoreGive(gCfgMux);
      if (iv < 3000) iv = 3000;

      uint32_t now = millis();
      bool wxCfgReady = wKey.length() && wCity.length();
      if (gWxDue || (wxCfgReady && (gWxLastMs == 0 || now - gWxLastMs >= WX_PERIOD_MS))) {
        gWxDue = false;
        gWxLastMs = millis();
        pollWeather();
        gWxDirty = true;
      }
      if (anyDev && (gLastPollMs == 0 || millis() - gLastPollMs >= iv)) {
        gLastPollMs = millis();
        // 按 WEB「API 刷新间隔」执行整轮刷新: 下一轮起点 = 本轮起点 + 间隔;
        // 若一轮拉取本身耗时超过间隔 (受接口 1 次/秒限频影响), 则本轮结束后立即开始下一轮
        pollAll();
        gNetDirty = true;
      }
      // 在线升级: 手动请求立即执行; 否则每 6 小时自动检测一次 (开机 20 秒后首次检测)
      if (gOtaState != 3 && gOtaState != 4) {
        bool manual = (gOtaState == 1);
        bool due = (gOtaLastMs == 0) ? (millis() > 20000) : ((millis() - gOtaLastMs) >= OTA_AUTO_MS);
        if (manual || due) otaCheckAndUpdate(manual);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(60));
  }
}

// ============================ setup / loop ============================
void setup() {
  // 上电最先做: 把 I2S 功放三根线拉低。启动早期它们处于高阻/strapping(GPIO0=BCLK) 状态,
  // 浮空抖动会被功放放大成"电咔咔"的爆音; 拉低后功放输入固定, 直到首次播报才交给 I2S。
  pinMode(I2S_DOUT, OUTPUT); digitalWrite(I2S_DOUT, LOW);
  pinMode(I2S_BCLK, OUTPUT); digitalWrite(I2S_BCLK, LOW);
  pinMode(I2S_LRC,  OUTPUT); digitalWrite(I2S_LRC,  LOW);
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[BOOT] solar multi-device dashboard (up to 6 devices) + weather/voice");
  uiFontBoot();                           // 解压点阵字库到 PSRAM (字库压缩存储省 Flash)
  // ---- 后台网络任务 (设备轮询 / 天气) 相关的共享状态 ----
  gDataMux  = xSemaphoreCreateMutex();
  gCfgMux   = xSemaphoreCreateMutex();
  gWxsMux   = xSemaphoreCreateMutex();
  gOtaMux   = xSemaphoreCreateMutex();
  gLoopTask = xTaskGetCurrentTaskHandle();
  loadConfig();
  gRot180 = cfg.rot180;                   // 恢复上次保存的屏幕旋转设置
  // 复位诊断: 读本次复位原因并累计启动次数 (NVS)
  gRstReason = (int)esp_reset_reason();
  {
    Preferences dp;
    if (dp.begin("diag", false)) {
      gBootCnt = dp.getUInt("boots", 0) + 1;
      dp.putUInt("boots", gBootCnt);
      dp.putInt("last_rst", gRstReason);
      dp.end();
    }
  }
  Serial.printf("[BOOT] #%u rst=%s(%d)\n", (unsigned)gBootCnt, rstReasonStr(gRstReason), gRstReason);
  bbLoad();
  if (gBbUp > 0) Serial.printf("[BB] prev win#%u min=%dmV last=%dmV up=%ld bri=%d chg=%d rssi=%d\n",
                               (unsigned)gBbCnt, (int)gBbMinMv, (int)gBbLastMv, (long)gBbUp, (int)gBbBri, (int)gBbChg, (int)gBbRssi);
  if (!cfg.wKey.length() || !cfg.wCity.length()) wxSetError("未配置");

  lightBegin();                          // 背光 LEDC PWM (先熄灭, 首帧画好再点亮)
  bool panelOk = initRgbPanel();
  bool uiOk = uiBegin();
  if (uiOk) {
    canvas.fillSprite(U_BG);
    flushCanvas();
  }
  lightService(true);                    // 首帧黑屏已刷好, 点亮到目标亮度
  touchBegin();
  // 设备自身锂电池采样脚 (IO10 / ADC1_CH9, 33K/100K 分压): 12dB 衰减 + 校准读数
  pinMode(BAT_ADC_PIN, INPUT);
  analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
  batSample();
  pinMode(CHG_DET_PIN, INPUT_PULLDOWN);          // 外接 5V 检测脚: 未接线时内部下拉防误触发
  gChgRaw = (digitalRead(CHG_DET_PIN) == HIGH);
  gChgCnt = 3;
  gBatChg = gChgRaw ? 1 : 0;
  Serial.printf("[BAT] adc io%d: %.2fV %d%%  chg io%d=%d\n", BAT_ADC_PIN, gBatV, gBatPct, CHG_DET_PIN, (int)gChgRaw);
  bool voiceOk = voiceBegin();
  Serial.printf("[SYS] panel=%s ui=%s voice=%s psram=%u heap=%u\n",
                panelOk ? "ok" : "FAIL", uiOk ? "ok" : "FAIL", voiceOk ? "ok" : "FAIL",
                (unsigned)ESP.getPsramSize(), (unsigned)ESP.getFreeHeap());

  setupWebRoutes();

  // 只要 Wi-Fi 已配好就直接连路由器; API Key / 设备未配完时显示 IP 引导页, 让用户访问该 IP 继续配置
  bool hasWifi = cfg.wifiCount > 0;
  if (!hasWifi || getForceAp()) {
    Serial.println("[SYS] no wifi config or force setup -> AP mode");
    startSetupAP();
    return;
  }

  gMode = MODE_STA;
  uiDrawConnectingScreen();
  if (!connectSTA(20000)) {
    Serial.println("[WIFI] connect timeout -> AP mode");
    startSetupAP();
    return;
  }
  Serial.printf("[WIFI] connected, ip=%s, heap=%u\n", WiFi.localIP().toString().c_str(), (unsigned)ESP.getFreeHeap());
  startWeb();
  xTaskCreatePinnedToCore(netTask, "netpoll", 20480, nullptr, 1, nullptr, 0);   // 后台轮询任务 (Core 0)
  bool fullCfg = cfg.apiKey.length() && cfg.devCount > 0;
  if (!fullCfg) {
    Serial.println("[SYS] wifi ok, waiting for API Key / devices -> show IP guidance screen");
    uiDrawIpScreen();
  } else {
    gUiScreen = UI_SCR_DASH;
    uiRender();          // 先画出看板骨架, 网络任务随后立即拉取并刷新
  }
}

void loop() {
  static uint32_t lastWifiTry = 0, lastLightMs = 0, lastVoiceChk = 0;
  uint32_t now = millis();

  if (gRebootAt && (int32_t)(now - gRebootAt) >= 0) {
    Serial.println("[SYS] rebooting...");
    delay(50);
    ESP.restart();
  }

  if (gFactoryPending) {
    gFactoryPending = false;
    Serial.println("[SYS] factory reset: clearing NVS config & WiFi...");
    if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
    prefs.begin("solar", false);
    prefs.clear();
    prefs.end();
    if (gDataMux) xSemaphoreGive(gDataMux);
    WiFi.disconnect(true, true);
    gRebootAt = millis() + 700;
  }

  if (gServerOn) server.handleClient();
  if (gMode == MODE_SETUP) dns.processNextRequest();
  touchPoll();

  // 其它界面无操作超时 -> 自动返回默认界面 (1~10 分钟; 0=关闭)
  // 注意: 这里必须取最新的 millis();  loop 顶部的 now 早于 handleClient/touchPoll,
  // 若直接用 now - gUiLastActMs 会因刚刷新过 gUiLastActMs 而出现无符号下溢, 导致立刻跳回默认页。
  if (cfg.idleMin > 0 && gUiScreen == UI_SCR_DASH && gUiPage != cfg.defaultPage) {
    uint32_t idleNow = millis();
    if (gTpDown) gUiLastActMs = idleNow;     // 手指仍按在屏幕上 = 正在操作, 不超时
    if ((uint32_t)(idleNow - gUiLastActMs) >= (uint32_t)cfg.idleMin * 60000UL) {
      Serial.printf("[UI] idle timeout %u min -> default page %u\n", (unsigned)cfg.idleMin, (unsigned)cfg.defaultPage);
      uiSetPage(cfg.defaultPage);
    }
  }

  // 亮度: 每秒检查一次, 到夜晚时段/白天自动切换亮度
  if (now - lastLightMs >= 1000) {
    lastLightMs = now;
    lightService(false);
  }

  // 网页切换「屏幕旋转 180°」: 旋转在绘制阶段完成 (画布 setRotation + 文字坐标翻转),
  // 这里切换画布旋转并重绘当前画面; 刷屏仍是正向顺序拷贝, 不增加耗时
  if (gRotDirty) {
    gRotDirty = false;
    canvas.setRotation(gRot180 ? 2 : 0);
    // 切换画布旋转后按当前画面重绘 (配网/引导屏也要重画, 否则停留在旧方向)
    if (gUiScreen == UI_SCR_SETUP) uiDrawSetupScreen();
    else if (gUiScreen == UI_SCR_IP) uiDrawIpScreen();
    else if (gUiScreen == UI_SCR_CONNECT) uiDrawConnectingScreen();
    else if (gUiScreen == UI_SCR_SETTINGS) uiDrawSettingsScreen();
    else uiRender();
  }

  // 设备自身锂电池采样 (每 5 秒): 电量/充电状态变化时刷新顶栏电池胶囊
  // (只重绘/推顶栏横带, 不再整屏重绘+推屏, 避免电量变化时画面抖动一下)
  {
    static int lastPct = -2; static uint8_t lastChg = 2;
    batChgPoll();
    batSample();
    bbService();
    if (gBatOk && gUiScreen == UI_SCR_DASH && !gOtaUiActive && (gBatPct != lastPct || gBatChg != lastChg)) {
      lastPct = gBatPct; lastChg = gBatChg;
      if (!gNetDirty && !gWxDirty) uiTopBarRefresh();
    }
  }

  // 语音: 试听优先, 其余按定时表检查 (每 0.4 秒)
  if (now - lastVoiceChk >= 400) {
    lastVoiceChk = now;
    if (gVoiceTestPending) {
      gVoiceTestPending = false;
      speakWeather();
    } else {
      voiceCheckSchedule();
    }
    now = millis();
  }

  if (gMode == MODE_STA) {
    if (WiFi.status() != WL_CONNECTED) {
      if (now - lastWifiTry > 10000) {
        lastWifiTry = now;
        // 断线 / 换了地方: 每 10 秒轮换下一组已记忆的 Wi-Fi, 哪个实际存在就能连上
        // (前 10 秒留给 autoReconnect 先试上次连上的那组)
        uint8_t n = (cfg.wifiCount > MAX_WIFI) ? MAX_WIFI : cfg.wifiCount;
        WiFi.disconnect();
        if (n == 0) {
          WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
        } else {
          uint8_t idx = (gWifiTryIdx < n) ? gWifiTryIdx : 0;
          WiFi.begin(cfg.wifiSsid[idx].c_str(), cfg.wifiPass[idx].c_str());
          gWifiTryIdx = (uint8_t)((idx + 1) % n);
          Serial.printf("[WIFI] retry saved #%u %s\n", (unsigned)idx, cfg.wifiSsid[idx].c_str());
        }
      }
    } else {
      // 连上后记录实际连的是哪组已记忆的 Wi-Fi (状态接口/网页显示当前 SSID 用)
      if (cfg.ssid != WiFi.SSID()) {
        cfg.ssid = WiFi.SSID();
        for (uint8_t i = 0; i < cfg.wifiCount; ++i) {
          if (cfg.wifiSsid[i] == cfg.ssid) { gWifiActive = (int8_t)i; cfg.pass = cfg.wifiPass[i]; break; }
        }
      }
      if (gUiScreen == UI_SCR_IP) {
        // IP 引导屏: 等待网页端保存 API Key 与设备列表, 配齐后立即切到看板 (网络任务随即可立即拉取)
        if (cfg.apiKey.length() && cfg.devCount > 0) {
          gUiScreen = UI_SCR_DASH;
          uiRender();
        }
      }
      // 后台任务拉到新数据/天气后重绘当前页 (设备数据 -> 任意看板页; 天气 -> 仅天气页)
      // 节流合并: 一次整屏重绘+推屏约 0.25s, 6 台设备陆续返回时若每次返回都重绘会连续卡顿/漏掉滑动,
      // 这里要求距上次整屏重绘至少 600ms 才再画 (脏标记保留, 下一轮循环合并生效);
      // 手指按在屏幕上时也不抢着重绘, 优先把滑动/点击响应完
      if ((gNetDirty || (gWxDirty && gUiPage == 2)) &&
          !gTpDown &&
          (uint32_t)(millis() - gUiRenderMs) >= 600UL) {
        gNetDirty = false;
        gWxDirty = false;
        if (gUiScreen == UI_SCR_DASH) {
          bool need = true;
          if (gUiPage == 3 && !gOtaUiActive) {
            // 万年历页与设备数据无关, 只有顶栏「在线 N/M 台」会变:
            // 在线台数没变就不整屏重绘, 避免后台每拉回一台设备就打断翻月/点击操作
            int live = 0, tot = 0;
            if (gDataMux) xSemaphoreTake(gDataMux, portMAX_DELAY);
            for (uint8_t i = 0; i < cfg.devCount && i < MAX_DEVICES; ++i) updateStale(devData[i]);
            uiOnlineStats(live, tot);
            if (gDataMux) xSemaphoreGive(gDataMux);
            need = (live != gUiTopLive || tot != gUiTopTot);
          }
          if (need) uiRender();
        }
      }
    }
  }
  // ---- 升级进度同步到显示屏: 网页手动检测 / 检测到新版本 / 下载写入 / 结果 都叠加显示在屏幕中央 ----
  {
    static uint8_t  lastSt = 255;
    static uint8_t  shownPg = 255;          // 已经画到屏幕上的进度
    static bool     surfacing = false;      // 本轮升级是否需要在屏幕上展示
    static uint32_t endMs = 0;              // 结果提示 (失败/已是最新) 的结束时刻
    static uint32_t lastDrawMs = 0;         // 上次绘制遮罩时刻 (节流, 避免频繁整屏重绘拖慢升级)
    uint8_t st = gOtaState, pg = gOtaProgress;
    if (st == 1) surfacing = true;              // 网页端手动「检查更新」
    if (st == 3 || st == 4) surfacing = true;   // 检测到新版本 / 写入成功: 必须显示
    if (st == 5 && gOtaUiActive) surfacing = true;   // 本地导入失败: 已弹出遮罩则显示失败原因 5 秒
    String msg;
    if (gOtaMux) xSemaphoreTake(gOtaMux, portMAX_DELAY);
    msg = gOtaMsg;
    if (gOtaMux) xSemaphoreGive(gOtaMux);
    uint32_t tnow = millis();
    bool busy   = (st == 1 || st == 2 || st == 3 || st == 4);
    bool result = (st == 5 || st == 6);
    if (result && lastSt != st) endMs = tnow + 5000UL;   // 结果提示显示 5 秒
    bool show = false;
    if (surfacing && busy) show = true;
    else if (surfacing && result && (int32_t)(endMs - tnow) > 0) show = true;
    else if (surfacing) surfacing = false;               // 结果已显示完 -> 收起遮罩
    bool stateChg = (!gOtaUiActive || st != lastSt || msg != gOtaUiText);
    bool progChg  = (st == 3) && (pg != shownPg) &&
                    ((int)pg >= (int)shownPg + 2 || (int32_t)(tnow - lastDrawMs) >= 900);
    if (show) {
      // 状态/文案变化立即画; 下载进度按 ≥2% 或 ≥0.9s 节流刷新 (整屏绘制+刷屏较重, 画太勤会拖慢升级)
      if ((stateChg || progChg) && !gOtaFlashing) {
        gOtaUiActive = true;
        gOtaUiState  = st;
        gOtaUiProg   = (st == 4) ? 100 : ((st == 3) ? pg : 0);
        gOtaUiText   = msg;
        shownPg      = pg;
        lastDrawMs   = tnow;
        if (stateChg || pg == 0 || (pg % 10) == 0)
          Serial.printf("[OTA-UI] st=%u pg=%u %s\n", (unsigned)st, (unsigned)pg, msg.c_str());
        if (gUiScreen == UI_SCR_DASH) uiRender();
      }
    } else if (gOtaUiActive && !gOtaFlashing) {
      gOtaUiActive = false;
      lastDrawMs = tnow;
      if (gUiScreen == UI_SCR_DASH) uiRender();
    }
    lastSt = st;
  }

  // 顶栏时间每分钟刷新 (分钟变化时只重绘顶栏)
  if (gUiScreen == UI_SCR_DASH) uiClockTick();

  delay(1);
}

// loopTask 默认栈只有 8KB: 天气 HTTPS 握手 + gzip 解压 + 界面绘制/语音播报都在 loop 任务里执行,
// 这里把 loop 任务栈加大到 16KB, 避免 "Stack canary watchpoint triggered (loopTask)"。
// (放在文件末尾, 避免影响 Arduino 自动生成的函数原型位置)
SET_LOOP_TASK_STACK_SIZE(16384);
