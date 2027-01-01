# XY-GF · ESP32-S3 光伏储能看板 / 天气显示屏

基于 **ESP32-S3-WROOM-1 (16MB Flash / 8MB OPI PSRAM)** 的 800×480 彩色触摸屏固件：
光伏储能多设备看板 + 和风天气全屏天气页 + 万年历 + 语音播报 + 网页配置 + 在线/本地固件升级。

## 硬件

| 项目 | 参数 |
| --- | --- |
| 主控 | ESP32-S3-WROOM-1，16MB Flash，8MB OPI PSRAM |
| 屏幕 | ST7262 800×480 RGB565 并口 RGB，12MHz（bounce 800×20；双帧缓冲 2×768KB 于 PSRAM，整屏刷新由 bounce 在帧边界原子切换，避免撕裂/抖动） |
| 触摸 | GT911（I2C SDA=19 / SCL=20 / RST=38，地址 0x5D） |
| 功放 | NS4168 I2S（DOUT=17 / BCLK=0 / LRC=18），CTRL 经 R24 1MΩ 上拉到 VOUT-BAT 常使能；I2S 时钟常开持续输出零数据保持正常静态 |
| 设备电池采样 | BAT+ 经 R32 33K / R33 100K 分压（中点原 R31 空位），飞线至 IO10（ADC1_CH9，占用 TF_CS，启用 TF 卡需改接）；顶栏最右侧电池图标内显示百分比 |
| 外接电源检测 | USB 5V（VIN）经 4.7K / 6.8K 分压到 IO12（P2 排座 pin3 / TF_CLK，5V 时约 2.96V），高电平 = 已接外接电源，顶栏电池左侧显示闪电；未接线时 IO12 内部下拉为低、不显示（IO11 被板上电阻上拉不可用） |
| 背光 | GPIO2（LEDC PWM 调光） |
| 烧录 | USB 串口（CH340），115200/460800 |

## 功能

- **看板第 1 屏 · 总览**：逆变一体机 / 电表实时字段，电池容量大数字卡片。
- **看板第 2 屏 · 电池组**：多电池组电压 / 功率 / 剩余电量。
- **看板第 3 屏 · 天气**（和风天气）：
  - 天气实况（温度 / 天气状况 / 体感 / 湿度 / 风向 / 风力 / 气压）
  - 分钟降水（未来 2 小时 5 分钟粒度柱状图）
  - 空气质量（AQI / 等级 / 首要污染物 / PM2.5 / PM10）
  - 未来五天预报、天气预警（点击面板弹出完整预警内容与防御指南，弹框按内容自适应大小，右上角关闭，切页自动关闭）、天气指数、天文（日出 / 日落 / 月相 / 月出）
  - 时光机（昨日实况：天气 / 高低温 / 降水 / 湿度）
- **看板第 4 屏 · 万年历**：公历 / 农历 / 节气 / 节日倒计时。
- **看板第 5 屏 · 系统信息**：固件版本 / 编译时间 / 主控芯片 / Flash / PSRAM / 内部内存 / 程序占用 / 分区 / Wi-Fi IP 与信号 / MAC / SDK / 运行时间（两列六行卡片）。
- **顶栏**：日期、星期、时间（按可用空间自动选 30/24/20px 微软雅黑），右侧在线设备数与更新时间。
- **顶栏双击手势**：双击时间区域立即播报一次语音（同网页「试听」）；电池双击切换旋转已取消（V0.0.24 起屏幕方向改在设置界面调整）。
- **屏幕设置界面**（V0.0.25）：看板右下角齿轮图标点击进入（右上角「返回」退出），5 行布局：① 屏幕方向 0° / 180° + 屏幕亮度；② 语音开关 + 播报音量；③ 播报时间（点选时间片，-/ + 每次 ±30 分钟，最多 6 个）；④ 夜晚降亮 + 夜晚开始 / 结束时间（±30 分钟）；⑤ 夜晚亮度。滑块拖动只局部刷新当前行，松手自动保存到 NVS，与网页配置同步。
- **WEB 配置页**（设备 IP 的 80 端口）：
  - 设备管理 / 天气配置（城市搜索自动带经纬度）/ 显示与语音 / 默认界面与超时返回
  - **系统升级**：系统信息、在线自动升级（每 6 小时自动检测）、手动检测升级、本地导入固件（.bin）、设备重启、恢复出厂设置
  - **手机 / 平板 / PC 自适应**（V0.0.22）：手机端标签栏 4 列两行网格（配网模式 3 列）、表单多列改单列纵向排列、设备管理每行分两行显示、看板右侧大数字整行展示；平板端标签栏可横向滑动；电脑端保持原双列布局。
- **默认界面与超时返回**：可设置默认第几屏（0~3）与无操作超时时间（1~10 分钟，0=关闭），超时自动返回默认屏。
- **Wi-Fi 记忆（最多 5 组）**：开机或断线时先扫描附近实际存在的已记忆 Wi-Fi，按信号从强到弱依次尝试连接（扫不到的按记忆顺序兜底）；网页可添加 / 更新（密码留空保持原密码）/ 删除，超过 5 组自动淘汰最早保存的一组。
- **功放使能还原（V0.0.29）**：撤销 V0.0.27/28 的 IO13 功放使能控制与 `/api/amp` 调试接口，恢复 V0.0.26 的语音播放逻辑（解决飞线后无声）。未开机时的喇叭电流声仍存在，保持原硬件（CTRL 经 R24 上拉到 VOUT-BAT）。
- **电量采样稳定 + 放电黑匣子（V0.0.30）**：电池 ADC 改为 7 次中值采样（抑制 ±50~100mV 抖动），电量上升限速 +1%/5s、下降最多 -4%/5s，充电时不再 86↔92 乱跳；每 5 分钟把「窗口内最低电池电压 / 末值 / uptime / 实际亮度 / 充电状态 / RSSI」写入 NVS（diag 命名空间），掉电重启后可从 `/api/sysinfo` 的 `bb_mv / bb_last / bb_up / bb_bri / bb_chg / bb_rssi / bb_cnt` 读到关机前最后一段运行数据，另加 `bat_min`（本次上电最低电压），用于区分「电池放空」与「电压瞬时拉塌触发 IP5306/保护板关断」。
- **播报时间增删（V0.0.32）**：设置页「播报时间」行改为 6 个时间片自适应收窄（68px）+ 四个按钮 `[−][+][添加][删除]`；`添加` 在末尾追加新播报时刻（空列表从 08:00 起，否则取末项 +3 小时后避开已有项，最多 6 个，自动选中新增项），`删除` 移除当前选中的时间片（可删空恢复「未设定」），两者都立即保存到 NVS。\n- **WiFi 降功率（V0.0.31）**：STA 模式下把 WiFi 发射功率限制为 11dBm（默认约 20dBm），降低轮询/TLS 握手时的瞬时电流峰值，缓解电池供电时 5V 升压被拉塌触发 IP5306 过流保护（VOUT<4.4V 持续 30~50ms 即锁断）导致的无规律关机；`/api/sysinfo` 增加 `txpwr`（0.25dBm 单位，44 即 11dBm）。
- **弹窗字体**：天气预警弹窗正文用微软雅黑 20px 渲染（UF20 内嵌 GB2312 一级汉字 3755 字 + 常见地名二级字，缺字逐字回退 16px 点阵），不再出现 `?`；语音片段为 8kHz u-law 以节省 Flash。
- **内部内存优化**：常驻数据（设备字段表、原始返回、预警正文、弹框行缓存）放 PSRAM，空出的内部 RAM 留给 HTTPS 等峰值使用。
- **OTA 双分区**：`app0 @0x10000` / `app1 @0x310000`（各 3MB），NVS/otadata 与旧 `huge_app` 布局一致，升级不丢配置。

## 目录结构

```
firmware/
  solar_display_jc8048w550/   固件源码（Arduino ESP32 core）
    solar_display_jc8048w550.ino  主程序（网络/天气/OTA/WEB/语音）
    dash_ui.h                     800×480 界面绘制（总览/电池组/天气/万年历/系统信息/设置/顶栏）
    web_page.h                    内嵌 WEB 配置页（HTML/CSS/JS）
    ui_text.h / ui_font.h / ui_fb16.h  字库（微软雅黑 30px/16px，zlib 压缩存 Flash，启动解压到 PSRAM）
    miniz*.h/.c                   zlib 解压（符号重命名 wxtinfl_* 避免与 ROM 冲突）
    calendar_data.h               万年历农历数据
    voice_data.h                  语音播报音频（u-law）
    field_cn.h                    设备字段中文名映射
    partitions.csv                16MB 双 OTA 分区表
    qr_setup.h                    配网二维码点阵（http://192.168.4.1）
  solar_display_6ch/              旧版 6 路看板固件源码（历史版本，备用）
  release/                        发布固件
    solar_display_jc8048w550_app.bin        应用固件（OTA 用，烧录到 0x10000）
    solar_display_jc8048w550_merged.bin     整包 16MB（烧录到 0x0）
    solar_display_jc8048w550_bootloader.bin 引导程序（0x0）
    solar_display_jc8048w550_partitions.bin 分区表（0x8000）
    boot_app0.bin                           OTA 初始数据（0xe000）
  version.json                    在线升级版本清单
tools/
  font_gen/                       字库生成脚本（gen_font.py / gen_fb16.py / city_chars.txt）
  voice_gen/gen_voice.py          语音合成脚本
  cal_gen/gen_cal.py              农历数据生成脚本
  raw565_to_png.py                /api/screen 原始 RGB565 抓图转 PNG（--le 小端）
  grab_ap.py                      临时切换电脑到设备配网热点抓取状态/截图
  qr_setup.svg / qr_setup_uri.txt 配网二维码图形与编码内容
bridge/bridge.py                  调试桥接脚本
```

## 编译

Arduino CLI + esp32 core（`esp32:esp32:esp32s3`），依赖库：`LovyanGFX`、`ArduinoJson`。

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=default,FlashSize=16M,PSRAM=opi,PartitionScheme=huge_app" \
  --library <path>/LovyanGFX --library <path>/ArduinoJson \
  --build-path firmware/build_s3 \
  firmware/solar_display_jc8048w550
```

> sketch 目录自带 `partitions.csv`，Arduino 会自动优先使用它（双 3MB OTA 分区）。

## 烧录

整包烧录（会清空 NVS 配置）：

```bash
esptool --chip esp32s3 -p COM19 -b 460800 write_flash 0x0 firmware/release/solar_display_jc8048w550_merged.bin
```

保留配置升级（分区表与旧布局一致时只需写 app）：

```bash
esptool --chip esp32s3 -p COM19 -b 460800 write_flash 0x10000 firmware/release/solar_display_jc8048w550_app.bin
```

## 在线升级（OTA）

设备每 6 小时自动检查一次，也可在 WEB「系统升级」页手动检测或本地上传 `.bin`。

版本清单 `firmware/version.json`：

```json
{
  "version": "V0.0.32",
  "file": "firmware/release/solar_display_jc8048w550_app.bin"
}
```

- 版本号格式：点分数字，如 `2026.12.25.3`；仅当远端版本 **大于** 当前固件版本时升级。
- 下载源按顺序自动尝试镜像：`cdn.jsdelivr.net` → `ghproxy.net` → `raw.githubusercontent.com`。
- 升级包必须是 **应用固件**（`*_app.bin`，不是 merged.bin），写入另一个 OTA 分区后自动重启生效。
- `/api/sysinfo` 附带运行诊断：`chg_raw`（IO12 外接电检测脚实时电平）、`chg_evt`（插拔切换次数）、`chg_last_s`（距上次切换秒数）、`rst_reason`（本次复位原因）、`boot_cnt`（NVS 累计启动次数）。

## WEB 接口（部分）

| 路径 | 方法 | 说明 |
| --- | --- | --- |
| `/api/status` | GET | 设备 / 天气 / 界面状态 |
| `/api/sysinfo` | GET | 系统信息 + OTA 状态 |
| `/api/ota/check` | POST | 立即检测升级 |
| `/api/ota_upload` | POST | multipart 上传固件 `.bin`（字段名 `file`） |
| `/api/factory` | POST | 恢复出厂设置（清空 NVS 并重启进入配网） |
| `/api/screen?page=N` | GET | 返回当前屏幕 800×480 RGB565 原始像素（调试） |
| `/api/page?n=N` | GET | 切换看板页面 |

## 配网

- 首次使用 / 恢复出厂后设备开启热点 `XIYUAN-GFZN`（开放），浏览器访问 `http://192.168.4.1/` 完成 Wi-Fi、API Key 与设备配置。
- 正常联网后访问设备 IP（如 `http://192.168.11.100/`）。
