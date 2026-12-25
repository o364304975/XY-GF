# -*- coding: utf-8 -*-
"""生成日历数据头文件: 农历每日表 + 节日发生表 (2024~2060)"""
import os, datetime, warnings
warnings.filterwarnings("ignore")
from lunardate import LunarDate

OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "firmware", "solar_display_jc8048w550", "calendar_data.h"))
Y0, Y1 = 2024, 2060

def lunar(dt):
    return LunarDate.from_solar_date(dt.year, dt.month, dt.day)

def cny(y):
    for off in range(20, 60):
        dt = datetime.date(y, 1, 1) + datetime.timedelta(days=off)
        if dt.year != y:
            break
        l = lunar(dt)
        if l.month == 1 and l.day == 1 and not l.isLeapMonth:
            return dt
    raise RuntimeError("CNY not found %d" % y)

def nth_weekday(y, m, weekday, n):
    """第 n 个星期 weekday (0=Mon..6=Sun)"""
    d = datetime.date(y, m, 1)
    add = (weekday - d.weekday()) % 7
    return d + datetime.timedelta(days=add + 7 * (n - 1))

NAMED = [
    ("元旦", "solar", 1, 1),
    ("情人节", "solar", 2, 14),
    ("妇女节", "solar", 3, 8),
    ("植树节", "solar", 3, 12),
    ("愚人节", "solar", 4, 1),
    ("劳动节", "solar", 5, 1),
    ("青年节", "solar", 5, 4),
    ("儿童节", "solar", 6, 1),
    ("建党节", "solar", 7, 1),
    ("建军节", "solar", 8, 1),
    ("教师节", "solar", 9, 10),
    ("国庆节", "solar", 10, 1),
    ("万圣节", "solar", 10, 31),
    ("圣诞节", "solar", 12, 25),
    ("春节", "lunar", 1, 1),
    ("元宵节", "lunar", 1, 15),
    ("端午节", "lunar", 5, 5),
    ("七夕", "lunar", 7, 7),
    ("中秋节", "lunar", 8, 15),
    ("重阳节", "lunar", 9, 9),
    ("除夕", "eve", 0, 0),
    ("母亲节", "nth", 5, (6, 2)),   # 5月第2个周日
    ("父亲节", "nth", 6, (6, 3)),   # 6月第3个周日
    ("感恩节", "nth", 11, (3, 4)),  # 11月第4个周四
]

occ = []
for y in range(Y0, Y1 + 1):
    # 农历节日需要按农历年找: 春节等都在对应公历年内 (除夕 = 次年春节前一天)
    cny_dates = {yy: cny(yy) for yy in (y, y + 1)}
    for fid, (name, typ, a, b) in enumerate(NAMED):
        if typ == "solar":
            dt = datetime.date(y, a, b)
        elif typ == "eve":
            dt = cny_dates[y + 1] - datetime.timedelta(days=1)
        elif typ == "nth":
            dt = nth_weekday(y, a, b[0], b[1])
        else:  # lunar
            start = cny_dates[y]
            found = None
            cur = start
            for _ in range(400):
                if cur.year != y:
                    break
                l = lunar(cur)
                if l.month == a and l.day == b and not l.isLeapMonth:
                    found = cur
                    break
                cur += datetime.timedelta(days=1)
            dt = found
        if dt is not None and dt.year == y:
            occ.append((y, dt.month, dt.day, fid))

occ.sort()
# 农历每日表
start = datetime.date(Y0, 1, 1)
end = datetime.date(Y1, 12, 31)
daily = []
cur = start
while cur <= end:
    l = lunar(cur)
    v = (l.month << 5) | l.day | (0x200 if l.isLeapMonth else 0)
    daily.append(v)
    cur += datetime.timedelta(days=1)

# 校验节日排序
print("occurrences", len(occ), "daily", len(daily))
print("2026 first:", [(o[1], o[2], NAMED[o[3]][0]) for o in occ if o[0] == 2026][:12])

lines = []
lines.append("#pragma once")
lines.append("// 由 tools/cal_gen/gen_cal.py (lunardate 库) 自动生成, 范围 %d-%d" % (Y0, Y1))
lines.append("#include <stdint.h>")
lines.append("")
lines.append("static constexpr int CAL_YEAR0 = %d;" % Y0)
lines.append("static constexpr int CAL_YEAR1 = %d;" % Y1)
lines.append("static constexpr int CAL_DAYS = %d;" % len(daily))
lines.append("")
lines.append("// 节日名称 (顺序与 festival id 一致)")
lines.append("static const char* const CAL_FEST_NAMES[%d] = {" % len(NAMED))
for fid, (name, *_rest) in enumerate(NAMED):
    lines.append('  "%s",' % name)
lines.append("};")
lines.append("static constexpr int CAL_FEST_COUNT = %d;" % len(NAMED))
lines.append("")
lines.append("struct CalFestOcc { uint16_t year; uint8_t mon, day, fid; };")
lines.append("static const CalFestOcc CAL_FEST_OCC[%d] = {" % len(occ))
for (y, m, d, fid) in occ:
    lines.append("  { %d, %d, %d, %d }," % (y, m, d, fid))
lines.append("};")
lines.append("static constexpr int CAL_FEST_OCC_N = %d;" % len(occ))
lines.append("")
lines.append("// 农历每日表: 0x200=闰月, month=(v>>5)&0xF(1..12), day=v&0x1F(1..30)")
lines.append("static const uint16_t CAL_LUNAR_DAILY[%d] = {" % len(daily))
line = "  "
for i, v in enumerate(daily):
    s = "%d," % v
    if len(line) + len(s) > 150:
        lines.append(line)
        line = "  "
    line += s
if line.strip():
    lines.append(line)
lines.append("};")
lines.append("")
open(OUT, "w", encoding="utf-8", newline="\n").write("\n".join(lines))
print("wrote", OUT, os.path.getsize(OUT))
