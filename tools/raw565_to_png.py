#!/usr/bin/env python3
"""把设备 /api/screen 返回的原始 RGB565 画布转成 PNG，便于在电脑上核对屏幕内容。
用法: python raw565_to_png.py <raw.bin> <out.png> [--le] [--width 800 --height 480]
LovyanGFX 画布(rgb565_2Byte)内存按大端存像素，即低地址字节是高字节 -> 默认大端；若固件曾用 rgb565_nonswapped 直写帧缓冲请加 --le。
"""
import sys, zlib, struct, argparse

def chunk(tag, data):
    c = struct.pack(">I", len(data)) + tag + data
    return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

def convert(raw, out, width, height, big_endian):
    n = width * height
    assert len(raw) >= n * 2, f"raw too short: {len(raw)} < {n*2}"
    rows = bytearray()
    for y in range(height):
        rows.append(0)  # filter type 0
        base = y * width * 2
        line = bytearray(width * 3)
        for x in range(width):
            b0 = raw[base + 2 * x]
            b1 = raw[base + 2 * x + 1]
            v = ((b0 << 8) | b1) if big_endian else (b0 | (b1 << 8))
            r5 = (v >> 11) & 0x1F
            g6 = (v >> 5) & 0x3F
            b5 = v & 0x1F
            line[3 * x] = (r5 * 255 + 15) // 31
            line[3 * x + 1] = (g6 * 255 + 31) // 63
            line[3 * x + 2] = (b5 * 255 + 15) // 31
        rows += line
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(rows), 6))
    png += chunk(b"IEND", b"")
    with open(out, "wb") as f:
        f.write(png)

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("raw"); ap.add_argument("png")
    ap.add_argument("--width", type=int, default=800)
    ap.add_argument("--height", type=int, default=480)
    ap.add_argument("--le", action="store_true", help="按小端解析(zeros-copy 帧缓冲画布)")
    a = ap.parse_args()
    raw = open(a.raw, "rb").read()
    convert(raw, a.png, a.width, a.height, not a.le)
    print("wrote", a.png, len(raw), "bytes in")
