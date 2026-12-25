# -*- coding: utf-8 -*-
"""
生成 16x16 1bpp 汉字点阵兜底字库 ui_fb16.h (GB2312 一级汉字 3755 字, 微软雅黑粗体栅格化)
用途: 大字号字库(UF30 等)缺字时 (例如和风天气返回的任意城市名 "富阳"), ui_text.h 会自动把整串
      改用该点阵字体按 16px 绘制, 避免显示成 '?'。
重新生成: python tools/font_gen/gen_fb16.py
"""
import os, zlib
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SKETCH = os.path.abspath(os.path.join(HERE, "..", "..", "firmware", "solar_display_jc8048w550"))
OUT = os.path.join(SKETCH, "ui_fb16.h")
FONT_PATH = r"C:\Windows\Fonts\msyhbd.ttc"
SIZE = 14          # 14px 墨迹范围 15x16, 恰好放进 16x16 点阵
DRAW_X, DRAW_Y = 0, -3
THRESH = 90

def main():
    chars = []
    for hi in range(0xB0, 0xD8):
        for lo in range(0xA1, 0xFF):
            try:
                chars.append(bytes([hi, lo]).decode("gb2312"))
            except Exception:
                pass
    assert len(chars) == 3755, len(chars)
    cps = sorted(set(ord(c) for c in chars))
    font = ImageFont.truetype(FONT_PATH, SIZE)

    glyphs = {}
    for cp in cps:
        ch = chr(cp)
        im = Image.new("L", (16, 16), 0)
        d = ImageDraw.Draw(im)
        d.text((DRAW_X, DRAW_Y), ch, font=font, fill=255)
        px = im.point(lambda v: 255 if v >= THRESH else 0)
        b = bytearray(32)
        for row in range(16):
            v = 0
            for col in range(16):
                if px.getpixel((col, row)):
                    v |= 0x8000 >> col
            b[row * 2] = (v >> 8) & 0xFF
            b[row * 2 + 1] = v & 0xFF
        glyphs[cp] = bytes(b)

    out = []
    out.append("#pragma once")
    out.append("// 由 tools/font_gen/gen_fb16.py 自动生成: 16x16 1bpp 汉字点阵兜底字库 (GB2312 一级汉字 3755 字, 勿手改)")
    out.append("// 界面主字库缺字时 (如任意城市名称), ui_text.h 将整串改用本点阵字体按 16px 绘制")
    out.append("#include <stdint.h>")
    out.append("")
    out.append("#define FB16_N %d" % len(cps))
    out.append("static const uint16_t FB16_CPS[FB16_N] = {")
    for i in range(0, len(cps), 20):
        out.append("  " + ",".join(str(c) for c in cps[i:i + 20]) + ",")
    out.append("};")
    blob = b"".join(glyphs[c] for c in cps)
    zblob = zlib.compress(blob, 9)
    out.append("// 位图 zlib 压缩, 运行时由 uiFontBoot() 解压到 PSRAM (原长 FB16_RAW_LEN)")
    out.append("static const uint32_t FB16_RAW_LEN = %d;" % len(blob))
    out.append("static const uint32_t FB16_Z_LEN = %d;" % len(zblob))
    out.append("static const char FB16_Z[] =")
    for i in range(0, len(zblob), 32):
        chunk = zblob[i:i + 32]
        out.append('  "' + "".join("\\x%02x" % b for b in chunk) + '"')
    out.append(";")
    out.append("")
    open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(out))
    print("fb16 glyphs:", len(cps), "blob bytes:", len(blob), "zlib:", len(zblob), "->", OUT, os.path.getsize(OUT), "bytes")

if __name__ == "__main__":
    main()
