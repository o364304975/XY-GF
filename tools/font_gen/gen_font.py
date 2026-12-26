# -*- coding: utf-8 -*-
"""
扫描屏幕界面源码中的中文字符, 用微软雅黑粗体 (msyhbd.ttc) 生成 4bpp 抗锯齿点阵字库 -> ui_font.h
- UF16 / UF20 / UF24 / UF30 / UF38 : 源码全部字符(+常用符号)
- UF24 / UF30 额外包含 GB2312 一级汉字 3755 个 (支持任意常见中文地名/备注)
- UF52 / UF76 / UF96 : 仅 ASCII + 常用符号 (用于超大数字/百分比/温度)
重新生成: python tools/font_gen/gen_font.py
"""
import os, re, sys, math, json, zlib
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTCollection

HERE = os.path.dirname(os.path.abspath(__file__))
SKETCH = os.path.abspath(os.path.join(HERE, "..", "..", "firmware", "solar_display_jc8048w550"))
OUT = os.path.join(SKETCH, "ui_font.h")
FONT_PATH = r"C:\Windows\Fonts\msyhbd.ttc"

SIZES = [("UF16", 16), ("UF20", 20), ("UF24", 24), ("UF30", 30), ("UF38", 38), ("UF52", 52), ("UF76", 76), ("UF88", 88), ("UF100", 100)]
FULL_SIZES = {"UF16", "UF20", "UF24", "UF30", "UF38"}
BIG_SIZES = {"UF52", "UF76", "UF88", "UF100"}
GB_SIZES = {"UF20"}   # UF20 内嵌 GB2312 一级汉字 (弹窗正文用微软雅黑 20px 渲染任意预警文本)
EXTRA_FILE = "field_cn.h"   # 设备字段名(会在屏幕上显示)也纳入语料

ASCII = [chr(c) for c in range(0x20, 0x7F)]
SYMBOLS = "°℃%·—…×÷±：；，。、！？（）【】《》“”‘’｜～￥"
# 动态出现的文本 (天气现象 / 节日 / 农历 / 星期 等), 避免源码没写全
EXTRA = (
    "晴多云少云晴间多云阴阵雨强雷雷伴有冰雹小中大暴雨特冻夹雪浮尘扬沙暴雾霾风飓热带龙卷冷热未知"
    "元旦情人节妇女植树愚人劳动青年儿童建党军教师国庆万圣圣诞春节元宵端午七夕中秋重阳除夕母亲父亲感恩"
    "正冬腊初十廿卅一二三四五六七八九日年月号星期周"
    "零下一二三四五六七八九十百千万度天气温度今天明后"
    "光伏智控多设备看板逆变一体机电表电池在线离线等待拉取未配置前更新台秒分钟小时未检测到总览组"
    # 和风天气现象全集
    "晴多云少云间阴阵雨强雷伴有冰雹小中大暴雨特冻夹雪浮尘扬沙雾霾风飓热带龙卷冷热未知"
    "无持续风向东北南西南西北 局部大部 雷阵雨 冻雨 浓强特 沙尘暴 暴风 风暴 超强"
    # 天气预警类型/级别/颜色
    "台风暴雨暴雪寒潮大风沙尘暴高温干旱雷电冰雹霜冻大雾霾道路结冰雷雨大风严寒森林草原火险低温灰霾养路海上"
    "海洋臭氧重污染强对流地质灾害洪水山洪中小河流城市内涝风暴潮海浪海啸潮位海冰中暑电力交通农业"
    "蓝色橙色红色白色黑色黄色"
    # 月相 / 空气质量 / 天气指数 / 指数等级
    "新月蛾眉上弦盈凸满亏下弦残月"
    "优良轻度中度重度严重污染"
    "运动洗车穿衣钓鱼紫外线旅游花粉过敏舒适度感冒空气扩散条件太阳镜化妆晾晒防晒"
    "适宜较不冷热寒凉暖舒适干燥潮湿中等很强弱极极易发少发一般差好"
    # 时光机 / 系统升级 / 各类单位与提示
    "初末昨前天昨 时区 版本 固件 升级 检测 重启 恢复 出厂 默认 超时 返回 界面 在线 自动 手动 本地 导入 上传"
    "已最新 检查 更新 下载 开始 完成 失败 原因 错误 状态 正常 未知 无预警 首要 污染 物 湿度 降水 月出 日落 日出"
    # 常见二级字 (地名/预警正文用字, 不在 GB2312 一级点阵库里)
    "胥鄞嵊岱缙婺黟歙濉埇砀亳涡泗沭盱眙邗睢甪溧滁枞"
)

CITY = (
    "北京天津上海重庆河北山西辽宁吉林黑龙江江苏浙江安徽福建江西山东河南湖北湖南广东海南四川贵州云南陕西甘肃青海台湾内蒙古广西西藏宁夏新疆香港澳门"
    "石家庄太原呼和浩特沈阳长春哈尔滨南京杭州合肥福州南昌济南郑州武汉长沙广州南宁海口成都贵阳昆明拉萨西安兰州西宁银川乌鲁木齐台北"
    "深圳苏州无锡宁波温州嘉兴绍兴金华台州丽水衢州舟山湖州常州徐州扬州南通盐城镇江泰州宿迁连云港淮安"
    "青岛烟台威海潍坊临沂淄博济宁泰安日照东营滨州德州聊城菏泽枣庄"
    "大连鞍山抚顺本溪丹东锦州营口阜新辽阳盘锦铁岭朝阳葫芦岛"
    "厦门泉州漳州莆田三明南平龙岩宁德"
    "珠海汕头佛山顺德东莞中山惠州江门湛江茂名肇庆清远韶关梅州河源阳江云浮揭阳潮州汕尾"
    "桂林柳州梧州北海玉林百色钦州贵港防城港"
    "三亚儋州琼海文昌万宁"
    "绵阳德阳乐山宜宾泸州南充达州自贡攀枝花"
    "遵义六盘水安顺凯里都匀兴义"
    "丽江大理曲靖玉溪保山昭通普洱临沧"
    "咸阳宝鸡渭南延安汉中榆林安康商洛铜川"
    "天水酒泉嘉峪关张掖武威平凉庆阳定西陇南"
    "格尔木德令哈海东"
    "石嘴山中卫固原吴忠"
    "克拉玛依喀什伊宁库尔勒阿克苏哈密吐鲁番和田阿勒泰塔城石河子"
    "市洲区县旗盟自治州新区开发区高新区"
)

BIG_CHARS = "0123456789.-+%°℃ "

def load_corpus():
    texts = []
    for fn in os.listdir(SKETCH):
        if fn in ("ui_font.h", "voice_data.h", "web_page.h", "qr_setup.h"):
            continue
        if fn.endswith((".h", ".ino", ".cpp")) and ".bak" not in fn:
            try:
                texts.append(open(os.path.join(SKETCH, fn), encoding="utf-8").read())
            except Exception as e:
                print("skip", fn, e)
    # calendar_data.h 中的节日名
    cal = os.path.join(SKETCH, "calendar_data.h")
    if os.path.exists(cal):
        texts.append(open(cal, encoding="utf-8").read())
    s = set()
    for t in texts:
        # 去掉注释 (粗略: 只保留字符串常量/字符) — 简单保留全部非 ASCII 字符, 多余的字符代价很小
        for ch in t:
            if ord(ch) > 0x7F and ord(ch) < 0xFFFF and not ch.isspace():
                s.add(ch)
    for ch in EXTRA:
        s.add(ch)
    return s

def gb2312_level1():
    out = []
    for hi in range(0xB0, 0xD8):
        for lo in range(0xA1, 0xFF):
            if hi == 0xD7 and lo > 0xF9:
                continue
            try:
                ch = bytes([hi, lo]).decode("gb2312")
                out.append(ch)
            except Exception:
                pass
    return out

def render_glyph(font, ch, px):
    """返回 (w,h,xo,yo,adv16,nibbles bytes), xo/yo 相对基线/笔位置"""
    adv = font.getlength(ch)
    adv16 = max(1, int(round(adv * 16.0)))
    box_w = int(math.ceil(adv)) + 12
    box_h = int(px * 1.7)
    base = int(round(px * 1.15))
    img = Image.new("L", (box_w, box_h), 0)
    d = ImageDraw.Draw(img)
    d.text((6, base), ch, font=font, fill=255, anchor="ls")
    bb = img.getbbox()
    if not bb:
        return (0, 0, 0, 0, adv16, b"")
    l, t, r, b = bb
    w, h = r - l, b - t
    if w > 250 or h > 250:
        return (0, 0, 0, 0, adv16, b"")
    crop = img.crop((l, t, r, b))
    data = crop.tobytes()
    rowbytes = (w + 1) // 2
    out = bytearray(rowbytes * h)
    for y in range(h):
        row = data[y * w:(y + 1) * w]
        o = y * rowbytes
        for x in range(w):
            a = row[x] >> 4
            if x & 1:
                out[o + x // 2] |= a
            else:
                out[o + x // 2] |= (a << 4)
    # 去掉全透明行/列? 先不处理
    xo = l - 6
    yo = t - base   # 相对基线 (负=上方)
    return (w, h, xo, yo, adv16, bytes(out))

def main():
    coll = TTCollection(FONT_PATH)
    print("font:", coll.fonts[0]["name"].getDebugName(4))
    corpus = load_corpus()
    print("corpus non-ascii:", len(corpus))
    gb = gb2312_level1()
    print("gb2312 L1:", len(gb))

    fonts = {}
    for name, px in SIZES:
        fonts[name] = ImageFont.truetype(FONT_PATH, px, index=0)

    # 每个字号字符集
    charset = {}
    # UF38 只用于: 电表/逆变器数值(数字+单位 度/℃/是否-) 与 天气状况文本
    uf38_zh = "晴多云少云间阴阵雨强雷伴有冰雹小中大暴雨特冻夹雪浮尘扬沙雾霾风飓热带龙卷冷热未知度是否无数据"
    # 全国省/市/区县名称用字 (来自行政区划表, 1300 字): 仅加入 UF30, 保证天气页城市名可用 30px 微软雅黑显示
    city_chars = ""
    cc_path = os.path.join(HERE, "city_chars.txt")
    if os.path.exists(cc_path):
        city_chars = open(cc_path, encoding="utf-8").read().strip()
    for name, px in SIZES:
        if name in BIG_SIZES:
            cs = set(BIG_CHARS)            # 超大字号只用于数字/温度/百分比
        elif name == "UF38":
            cs = set(ASCII) | set(SYMBOLS) | set(uf38_zh)
        else:
            cs = set(ASCII) | set(SYMBOLS) | corpus
            if name in GB_SIZES:
                cs |= set(gb)
            if name == "UF30":
                cs |= set(CITY) | set("·") | set("（）()") | set(city_chars)
        charset[name] = sorted(cs, key=lambda c: ord(c))

    # 渲染
    blob = bytearray()
    font_tables = {}
    for name, px in SIZES:
        f = fonts[name]
        glyphs = []
        font_start = len(blob)
        for ch in charset[name]:
            cp = ord(ch)
            if cp > 0xFFFF:
                continue
            w, h, xo, yo, adv16, bits = render_glyph(f, ch, px)
            off = len(blob)
            blob += bits
            glyphs.append((cp, off, adv16, xo, yo, w, h))
        font_tables[name] = glyphs
        print("%s %dpx: %d glyphs, %d bytes" % (name, px, len(glyphs), len(blob) - font_start))
    print("blob bytes: %d (%.1f KB)" % (len(blob), len(blob) / 1024.0))

    # 输出 header
    out = []
    out.append("#pragma once")
    out.append("// 由 tools/font_gen/gen_font.py 自动生成: 微软雅黑粗体 4bpp 点阵字库 (压缩存储, 勿手改)")
    out.append("// glyph: cp / bits_offset / adv(1/16 px) / xoff,yoff(相对笔位置与基线, 像素) / w,h(像素)")
    out.append("#include <stdint.h>")
    out.append("")
    out.append("struct UiGlyph { uint32_t off; uint16_t cp; uint16_t adv; int8_t xo, yo; uint8_t w, h; };")
    out.append("struct UiFontDef { uint8_t px; uint8_t asc; uint16_t n; const UiGlyph* g; };")
    out.append("")
    for name, px in SIZES:
        gl = font_tables[name]
        out.append("static const UiGlyph %s_G[%d] = {" % (name, len(gl)))
        line = "  "
        for (cp, off, adv16, xo, yo, w, h) in gl:
            item = "{ %du, %d, %d, %d, %d, %d, %d }," % (off, cp, adv16, xo, yo, w, h)
            if len(line) + len(item) > 170:
                out.append(line)
                line = "  "
            line += item
        if line.strip():
            out.append(line)
        out.append("};")
        out.append("")
    # 位图 zlib 压缩后存盘 (运行时在 PSRAM 中解压, 省 Flash: 4bpp 原始 ~965KB -> 压缩 ~400KB)
    zblob = zlib.compress(bytes(blob), 9)
    print("zlib compressed: %d bytes (%.1f%%), saved %d bytes" % (
        len(zblob), len(zblob) * 100.0 / max(1, len(blob)), len(blob) - len(zblob)))
    out.append("// 压缩位图 (zlib), 运行时由 uiFontBoot() 解压到 PSRAM (原长 UI_FONT_RAW_LEN)")
    out.append("static const uint32_t UI_FONT_RAW_LEN = %d;" % len(blob))
    out.append("static const uint32_t UI_FONT_Z_LEN = %d;" % len(zblob))
    out.append("static const char UI_FONT_Z[] =")
    step = 1200
    for i in range(0, len(zblob), step):
        chunk = zblob[i:i + step]
        out.append('  "' + "".join("\\x%02x" % b for b in chunk) + '"')
    out.append(";")
    out.append("")
    out.append("static const UiFontDef UI_FONTS[%d] = {" % len(SIZES))
    for name, px in SIZES:
        out.append("  { %d, %d, %d, %s_G }," % (px, int(round(px * 0.86)), len(font_tables[name]), name))
    out.append("};")
    out.append("")
    open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(out))
    print("wrote", OUT, os.path.getsize(OUT), "bytes")
    # 导出 glyph 统计供调试
    json.dump({n: len(font_tables[n]) for n, _ in SIZES}, open(os.path.join(HERE, "stats.json"), "w"))

if __name__ == "__main__":
    main()
