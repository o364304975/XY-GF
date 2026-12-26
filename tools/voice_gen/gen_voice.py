# -*- coding: utf-8 -*-
"""用微软 Edge 神经语音 (edge-tts) 生成天气播报语音片段 -> 16kHz mono u-law, 输出 voice_data.h"""
import asyncio, os, sys, json, math, wave, io
import edge_tts, miniaudio

OUT_DIR = os.path.dirname(os.path.abspath(__file__))
OUT_H = os.path.abspath(os.path.join(OUT_DIR, "..", "..", "firmware", "solar_display_jc8048w550", "voice_data.h"))
VOICE = "zh-CN-XiaoxiaoNeural"
RATE = "+8%"
SR = 8000   # 8kHz u-law: 省一半 Flash 给 UF20 全量 GB2312 字库 (弹窗正文微软雅黑)

# (C 枚举名, 文本)
ITEMS = [
    ("V_DINGDONG", "叮咚"),
    ("V_0", "零"), ("V_1", "一"), ("V_2", "二"), ("V_3", "三"), ("V_4", "四"),
    ("V_5", "五"), ("V_6", "六"), ("V_7", "七"), ("V_8", "八"), ("V_9", "九"), ("V_10", "十"),
    ("V_TODAY_IS", "今天是"),
    ("V_MONTH", "月"),
    ("V_DAY", "日"),
    ("V_WEEK1", "星期一"), ("V_WEEK2", "星期二"), ("V_WEEK3", "星期三"), ("V_WEEK4", "星期四"),
    ("V_WEEK5", "星期五"), ("V_WEEK6", "星期六"), ("V_WEEK7", "星期日"),
    ("V_WEATHER", "天气"),
    ("V_TEMP", "温度"),
    ("V_MINUS", "零下"),
    ("V_DEG", "度"),
    ("V_NO_DATA", "暂时无法获取天气数据"),
    ("V_BATTERY", "剩余电量"),
    ("V_PERCENT", "百分之"),
    ("V_HUNDRED", "百"),
    ("V_NO_BAT", "暂时无法获取电量数据"),
    # ---- 天气预警播报 (事件 + 颜色 + 预警; 暴雨/暴雪/大风/沙尘暴/霾 复用下面的天气状况片段) ----
    ("V_ALERT", "预警"),
    ("V_ALERT_WEATHER", "气象预警"),
    ("V_ALERT_C_BLUE", "蓝色"), ("V_ALERT_C_YELLOW", "黄色"), ("V_ALERT_C_ORANGE", "橙色"),
    ("V_ALERT_C_RED", "红色"), ("V_ALERT_C_WHITE", "白色"), ("V_ALERT_C_BLACK", "黑色"),
    ("V_ALERT_E_TAIFENG", "台风"), ("V_ALERT_E_HANCHAO", "寒潮"), ("V_ALERT_E_GAOWEN", "高温"),
    ("V_ALERT_E_GANHAN", "干旱"), ("V_ALERT_E_LEIDIAN", "雷电"), ("V_ALERT_E_BINGBAO", "冰雹"),
    ("V_ALERT_E_SHUANGDONG", "霜冻"), ("V_ALERT_E_DAWU", "大雾"),
    ("V_ALERT_E_LUJIEBING", "道路结冰"), ("V_ALERT_E_LEIYUDAFENG", "雷雨大风"),
    ("V_ALERT_E_QIANGDUILIU", "强对流"), ("V_ALERT_E_SENLINGHUOXIAN", "森林火险"),
    ("V_ALERT_E_ZHONGWURAN", "重污染"), ("V_ALERT_E_HAISHANGDAFENG", "海上大风"),
    ("V_ALERT_E_DIWEN", "低温"),
]

# 和风天气 now.text 常见取值
CONDITIONS = [
    "晴", "多云", "少云", "晴间多云", "阴", "阵雨", "强阵雨", "雷阵雨", "强雷阵雨",
    "雷阵雨伴有冰雹", "小雨", "中雨", "大雨", "暴雨", "大暴雨", "特大暴雨", "冻雨",
    "雨夹雪", "小雪", "中雪", "大雪", "暴雪", "阵雪", "浮尘", "扬沙", "沙尘暴",
    "强沙尘暴", "雾", "霾", "风", "大风", "飓风", "热带风暴", "龙卷风", "冷", "热", "未知",
]
for i, c in enumerate(CONDITIONS):
    ITEMS.append(("V_C_%d" % i, c))

# 短语调优: 单字/短词加句号让 TTS 自然收尾, 但音频里不应读出标点
TTS_TEXT = {}

def linear2ulaw(sample):
    BIAS = 0x84
    CLIP = 32635
    if sample < 0:
        sign = 0x80
        sample = -sample
    else:
        sign = 0
    if sample > CLIP:
        sample = CLIP
    sample += BIAS
    exp = 7
    mask = 0x4000
    while exp > 0 and not (sample & mask):
        exp -= 1
        mask >>= 1
    mant = (sample >> (exp + 3)) & 0x0F
    return (~(sign | (exp << 4) | mant)) & 0xFF

def pcm_to_ulaw(pcm_bytes):
    import array
    arr = array.array("h")
    arr.frombytes(pcm_bytes)
    out = bytearray(len(arr))
    for i, s in enumerate(arr):
        out[i] = linear2ulaw(s)
    return bytes(out)

async def synth(text):
    last = None
    for attempt in range(4):
        try:
            c = edge_tts.Communicate(text, VOICE, rate=RATE)
            data = b""
            async for ch in c.stream():
                if ch["type"] == "audio":
                    data += ch["data"]
            if len(data) > 500:
                return data
        except Exception as e:
            last = e
            await asyncio.sleep(1.0 + attempt)
    raise RuntimeError("tts failed: %s %s" % (text, last))

def make_chime():
    """提示音 叮咚: 两个带泛音与指数衰减的钟声 (B5 -> G5), 16kHz -> u-law (不依赖 TTS)"""
    import array, math
    out = []
    def bell(freq, dur, amp):
        n = int(SR * dur)
        for i in range(n):
            t = i / SR
            env = min(1.0, t / 0.004) * math.exp(-t / 0.115)
            s = (math.sin(2 * math.pi * freq * t)
                 + 0.32 * math.sin(2 * math.pi * freq * 2 * t)
                 + 0.14 * math.sin(2 * math.pi * freq * 3 * t)
                 + 0.06 * math.sin(2 * math.pi * freq * 4.2 * t))
            out.append(int(max(-1.0, min(1.0, s * env * amp)) * 26000))
    bell(987.77, 0.42, 0.95)
    out.extend([0] * int(SR * 0.025))
    bell(783.99, 0.62, 0.90)
    return pcm_to_ulaw(array.array("h", out).tobytes())

def decode_trim_ulaw(mp3):
    dec = miniaudio.decode(mp3, output_format=miniaudio.SampleFormat.SIGNED16, nchannels=1, sample_rate=SR)
    import array
    a = array.array("h")
    a.frombytes(bytes(dec.samples))
    # 去首尾静音 (阈值 350, 保留 30ms 余量)
    th = 350
    n = len(a)
    s = 0
    while s < n and abs(a[s]) < th:
        s += 1
    e = n - 1
    while e > s and abs(a[e]) < th:
        e -= 1
    pad = int(SR * 0.03)
    s = max(0, s - pad)
    e = min(n - 1, e + pad)
    # 轻微淡入淡出 5ms
    f = int(SR * 0.005)
    for i in range(min(f, e - s + 1)):
        k = i / f
        a[s + i] = int(a[s + i] * k)
        a[e - i] = int(a[e - i] * k)
    seg = a[s:e + 1]
    return pcm_to_ulaw(seg.tobytes())

async def main():
    cache = os.path.join(OUT_DIR, "mp3_cache")
    os.makedirs(cache, exist_ok=True)
    clips = []
    total = 0
    for idx, (name, text) in enumerate(ITEMS):
        if name == "V_DINGDONG":
            raw = make_chime()
            clips.append((name, text, raw))
            total += len(raw)
            print("  %-10s %-12s %5.2fs %6d B  (合成提示音)" % (name, text, len(raw) / SR, len(raw)), flush=True)
            continue
        mp3p = os.path.join(cache, "%s.mp3" % name)
        if not os.path.exists(mp3p) or os.path.getsize(mp3p) < 500:
            mp3 = await synth(text)
            open(mp3p, "wb").write(mp3)
            print("synth", name, text, len(mp3), flush=True)
        else:
            mp3 = open(mp3p, "rb").read()
        raw = decode_trim_ulaw(mp3)
        clips.append((name, text, raw))
        total += len(raw)
        print("  %-10s %-12s %5.2fs %6d B" % (name, text, len(raw) / SR, len(raw)), flush=True)
    print("TOTAL %.1fs  %d bytes (%.1f KB)" % (total / SR, total, total / 1024.0))

    # 写 header
    lines = []
    lines.append("#pragma once")
    lines.append("// 由 tools/voice_gen/gen_voice.py 自动生成: 微软 Edge TTS (%s) -> 16kHz mono u-law" % VOICE)
    lines.append("// 请勿手改; 重新生成: python tools/voice_gen/gen_voice.py")
    lines.append("#include <stdint.h>")
    lines.append("")
    lines.append("enum VoiceId : uint8_t {")
    for i, (name, text, _) in enumerate(clips):
        lines.append("  %s = %d," % (name, i))
    lines.append("  V_COUNT = %d" % len(clips))
    lines.append("};")
    lines.append("")
    lines.append("struct VoiceClip { uint32_t off; uint16_t len; };")
    lines.append("static constexpr uint32_t VOICE_SAMPLE_RATE = %d;" % SR)
    lines.append("static const VoiceClip VOICE_CLIPS[V_COUNT] = {")
    off = 0
    for name, text, raw in clips:
        lines.append("  { %uu, %uu },  // %s" % (off, len(raw), name))
        off += len(raw)
    lines.append("};")
    lines.append("")
    lines.append("// 天气状况文本 -> VoiceId 映射")
    lines.append("struct VoiceCondMap { const char* text; uint8_t id; };")
    lines.append("static const VoiceCondMap VOICE_CONDS[] = {")
    for i, c in enumerate(CONDITIONS):
        lines.append('  { "%s", V_C_%d },' % (c, i))
    lines.append("};")
    lines.append("static constexpr int VOICE_CONDS_N = %d;" % len(CONDITIONS))
    lines.append("")
    # 二进制数据写成转义字符串字面量 (远快于几十万个大括号初始化元素; 末尾多一个 NUL)
    lines.append("static const char VOICE_DATA[] =")
    blob = b"".join(raw for _, _, raw in clips)
    step = 2400
    for i in range(0, len(blob), step):
        chunk = blob[i:i + step]
        lines.append('  "' + "".join("\\x%02x" % b for b in chunk) + '"')
    lines.append(";")
    lines.append("static constexpr uint32_t VOICE_DATA_LEN = %u;" % len(blob))
    lines.append("")
    open(OUT_H, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
    print("wrote", OUT_H, os.path.getsize(OUT_H), "bytes")

if __name__ == "__main__":
    asyncio.run(main())
