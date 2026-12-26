#pragma once
// ui_text.h — 微软雅黑点阵字库绘制 (4bpp alpha 混合) 到 LovyanGFX 画布
// 画布为 rgb565_2Byte: 内存里是大端字节序 (高字节在前), 这里直接读写 canvas.getBuffer() 做透明混合,
// 比逐字符调用 canvas.drawString 更省时且支持任意字号抗锯齿。
#include "ui_font.h"
#include "ui_fb16.h"

enum UiFontId : uint8_t { UF16 = 0, UF20, UF24, UF30, UF38, UF52, UF76, UF88, UF100, UF_COUNT };
enum UiAlign  : uint8_t { UA_LEFT = 0, UA_CENTER, UA_RIGHT };
enum UiValign : uint8_t { UV_TOP = 0, UV_MID, UV_BOT };

static uint16_t* gUiBuf = nullptr;   // canvas 像素缓冲 (800x480, uint16 大端)
// 压缩字库运行期解压后的位图 (放 PSRAM): 主字库 + 16px 兜底点阵字库
extern "C" size_t wxtinfl_mem_to_mem(void* pOut_buf, size_t out_buf_len, const void* pSrc_buf, size_t src_buf_len, int flags);
static const uint8_t* gUiFontBits = nullptr;
static const uint8_t* gUiFb16Bits = nullptr;

// setup() 里调用一次: 把 zlib 压缩的字库位图解压到 PSRAM (省 Flash 约 550KB+)
static void uiFontBoot() {
  if (!gUiFontBits) {
    uint8_t* p = (uint8_t*)heap_caps_malloc(UI_FONT_RAW_LEN, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    size_t n = 0;
    if (p) n = wxtinfl_mem_to_mem(p, UI_FONT_RAW_LEN, UI_FONT_Z, UI_FONT_Z_LEN, 1 /* zlib header */);
    if (p && n == (size_t)UI_FONT_RAW_LEN) gUiFontBits = p;
    Serial.printf("[FONT] ui inflate %u/%u (%p) heap=%u psramFree=%u\n", (unsigned)n, (unsigned)UI_FONT_RAW_LEN,
                  p, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
  }
  if (!gUiFb16Bits) {
    uint8_t* p = (uint8_t*)heap_caps_malloc(FB16_RAW_LEN, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    size_t n = 0;
    if (p) n = wxtinfl_mem_to_mem(p, FB16_RAW_LEN, FB16_Z, FB16_Z_LEN, 1);
    if (p && n == (size_t)FB16_RAW_LEN) gUiFb16Bits = p;
    Serial.printf("[FONT] fb16 inflate %u/%u (%p)\n", (unsigned)n, (unsigned)FB16_RAW_LEN, p);
  }
}

static const UiGlyph* uiFindGlyph(const UiFontDef& f, uint16_t cp) {
  int lo = 0, hi = (int)f.n - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t c = f.g[mid].cp;
    if (c == cp) return &f.g[mid];
    if (c < cp) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}

// UTF-8 解码 (返回码点并推进指针)
static uint16_t uiNextCp(const char*& p) {
  uint8_t c = (uint8_t)*p;
  if (c < 0x80) { ++p; return c; }
  if ((c & 0xE0) == 0xC0) {
    uint16_t cp = (uint16_t)((c & 0x1F) << 6) | (uint8_t)p[1] & 0x3F;
    p += 2; return cp;
  }
  if ((c & 0xF0) == 0xE0) {
    uint16_t cp = (uint16_t)((c & 0x0F) << 12) | ((uint16_t)(p[1] & 0x3F) << 6) | (uint8_t)p[2] & 0x3F;
    p += 3; return cp;
  }
  if ((c & 0xF8) == 0xF0) { p += 4; return '?'; }
  ++p; return '?';
}

// ---- 兜底点阵字库 (16px, GB2312 一级汉字): 主字库缺字时整串用它绘制, 例如任意城市名 "富阳" ----
static const uint8_t* uiFb16Bits(uint16_t cp) {
  if (!gUiFb16Bits) return nullptr;
  int lo = 0, hi = FB16_N - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t c = FB16_CPS[mid];
    if (c == cp) return gUiFb16Bits + (size_t)mid * 32;
    if (c < cp) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}
static bool uiFontHasAll(const UiFontDef& f, const char* s) {
  while (*s) {
    uint16_t cp = uiNextCp(s);
    if (!uiFindGlyph(f, cp)) return false;
  }
  return true;
}
// 兜底路径能否覆盖整串: 每个字符要么在点阵字库, 要么在 UF16 主字库里
static bool uiFbCoversAll(const char* s) {
  const UiFontDef& f16 = UI_FONTS[UF16];
  while (*s) {
    uint16_t cp = uiNextCp(s);
    if (!uiFb16Bits(cp) && !uiFindGlyph(f16, cp)) return false;
  }
  return true;
}
static int uiFbWidth(const char* s) {
  const UiFontDef& f16 = UI_FONTS[UF16];
  uint32_t total = 0;
  while (*s) {
    uint16_t cp = uiNextCp(s);
    if (uiFb16Bits(cp)) total += 16 << 4;
    else {
      const UiGlyph* g = uiFindGlyph(f16, cp);
      if (!g) g = uiFindGlyph(f16, '?');
      if (g) total += g->adv;
    }
  }
  return (int)((total + 8) >> 4);
}

static int uiTextW(UiFontId fid, const char* s) {
  const UiFontDef& f = UI_FONTS[fid];
  if (!uiFontHasAll(f, s) && uiFbCoversAll(s)) return uiFbWidth(s);
  uint32_t total = 0;
  while (*s) {
    uint16_t cp = uiNextCp(s);
    const UiGlyph* g = uiFindGlyph(f, cp);
    if (!g) g = uiFindGlyph(f, '?');
    if (g) total += g->adv;
  }
  return (int)((total + 8) >> 4);
}
static inline int uiTextW(UiFontId fid, const String& s) { return uiTextW(fid, s.c_str()); }

static inline void uiBlendPixel(int x, int y, uint16_t fg, uint8_t a) {
  if (x < 0 || x >= 800 || y < 0 || y >= 480) return;
  uint16_t* cell = &gUiBuf[y * 800 + x];
  uint16_t raw = *cell;
  if (a >= 15) { *cell = (uint16_t)((fg >> 8) | (fg << 8)); return; }
  uint16_t dst = (uint16_t)((raw >> 8) | (raw << 8));
  int fr = (fg >> 11) & 0x1F, fg6 = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  int dr = (dst >> 11) & 0x1F, dg = (dst >> 5) & 0x3F, db = dst & 0x1F;
  int inv = 15 - a;
  int r = (fr * a + dr * inv + 7) / 15;
  int g = (fg6 * a + dg * inv + 7) / 15;
  int b = (fb * a + db * inv + 7) / 15;
  uint16_t out = (uint16_t)((r << 11) | (g << 5) | b);
  *cell = (uint16_t)((out >> 8) | (out << 8));
}

// 把单个 4bpp 字形混合到画布 (左上角 gx, gy)
// 按行裁剪后直接操作行指针, 避免逐像素边界判断/乘法寻址 (整屏重绘时这是主要 CPU 开销)
static inline void uiBlitGlyph(const UiGlyph* g, uint16_t fg, int gx, int gy) {
  if (!g->w || !g->h || !gUiFontBits) return;
  int x0 = gx < 0 ? 0 : gx;
  int x1 = gx + g->w; if (x1 > 800) x1 = 800;
  int y0 = gy < 0 ? 0 : gy;
  int y1 = gy + g->h; if (y1 > 480) y1 = 480;
  if (x0 >= x1 || y0 >= y1) return;
  const uint8_t* bits = gUiFontBits + g->off;
  int rb = (g->w + 1) >> 1;
  const uint16_t fgBE = (uint16_t)((fg >> 8) | (fg << 8));
  const int fr = (fg >> 11) & 0x1F, fg6 = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  for (int yy = y0; yy < y1; ++yy) {
    const uint8_t* rp = bits + (yy - gy) * rb;
    uint16_t* cell = &gUiBuf[(size_t)yy * 800 + x0];
    int col = x0 - gx;
    for (int xx = x0; xx < x1; ++xx, ++cell, ++col) {
      uint8_t byte = rp[col >> 1];
      uint8_t a = (col & 1) ? (byte & 0x0F) : (byte >> 4);
      if (!a) continue;
      if (a >= 15) { *cell = fgBE; continue; }
      uint16_t raw = *cell;
      uint16_t dst = (uint16_t)((raw >> 8) | (raw << 8));
      int dr = (dst >> 11) & 0x1F, dg = (dst >> 5) & 0x3F, db = dst & 0x1F;
      int inv = 15 - a;
      int r = (fr * a + dr * inv + 7) / 15;
      int g6 = (fg6 * a + dg * inv + 7) / 15;
      int b = (fb * a + db * inv + 7) / 15;
      uint16_t out = (uint16_t)((r << 11) | (g6 << 5) | b);
      *cell = (uint16_t)((out >> 8) | (out << 8));
    }
  }
}

// 兜底绘制: 整串按 16px 点阵绘制 (汉字取点阵库, ASCII/符号取 UF16), 在目标字号的文本框内垂直居中
static void uiDrawFb16(uint16_t fg, const char* s, int x, int y, UiAlign ha, UiValign va, int boxPx) {
  if (!gUiBuf) {
    if (!gUiReady) return;
    gUiBuf = (uint16_t*)canvas.getBuffer();
    if (!gUiBuf) return;
  }
  if (!s || !*s) return;
  int top;
  if (va == UV_TOP)      top = y + (boxPx - 16) / 2;
  else if (va == UV_MID) top = y - 8;
  else                   top = y - boxPx + (boxPx - 16) / 2;
  int total = uiFbWidth(s);
  int px = x;
  if (ha == UA_CENTER) px -= total / 2;
  else if (ha == UA_RIGHT) px -= total;
  const UiFontDef& f16 = UI_FONTS[UF16];
  while (*s) {
    uint16_t cp = uiNextCp(s);
    const uint8_t* bits = uiFb16Bits(cp);
    if (bits) {
      for (int row = 0; row < 16; ++row) {
        int yy = top + row;
        if (yy < 0 || yy >= 480) continue;
        uint16_t b = ((uint16_t)bits[row * 2] << 8) | bits[row * 2 + 1];
        for (int col = 0; col < 16; ++col) if (b & (0x8000 >> col)) uiBlendPixel(px + col, yy, fg, 15);
      }
      px += 16;
    } else {
      const UiGlyph* g = uiFindGlyph(f16, cp);
      if (!g) g = uiFindGlyph(f16, '?');
      if (g) {
        int baseline = top + f16.asc;          // UF16 的基线相对顶部 asc
        uiBlitGlyph(g, fg, px + g->xo, baseline + g->yo);
        px += (g->adv + 8) >> 4;
      }
    }
  }
}

// 在 (x, y) 绘制文本; ha: 左/中/右对齐; va: 以字号行高为准 上/中/下对齐
static void uiDrawText(UiFontId fid, uint16_t fg, const char* s, int x, int y, UiAlign ha, UiValign va) {
  if (!gUiBuf) {
    if (!gUiReady) return;
    gUiBuf = (uint16_t*)canvas.getBuffer();
    if (!gUiBuf) return;
  }
  if (!s || !*s) return;
  const UiFontDef& f = UI_FONTS[fid];
  // 主字库缺字 (如生僻的城市用字) 且点阵库能完整覆盖 -> 整串改用 16px 点阵绘制, 避免出现 '?'
  if (!uiFontHasAll(f, s) && uiFbCoversAll(s)) {
    uiDrawFb16(fg, s, x, y, ha, va, (int)f.px);
    return;
  }
  // 宽度 (1/16 px)
  uint32_t total = 0;
  {
    const char* q = s;
    while (*q) {
      uint16_t cp = uiNextCp(q);
      const UiGlyph* g = uiFindGlyph(f, cp);
      if (!g) g = uiFindGlyph(f, '?');
      if (g) total += g->adv;
    }
  }
  int64_t pen = (int64_t)x * 16;
  if (ha == UA_CENTER) pen -= (int64_t)total / 2;
  else if (ha == UA_RIGHT) pen -= total;

  int py = UI_FONTS[fid].px;
  int baseline;
  if (va == UV_TOP)      baseline = y + f.asc;
  else if (va == UV_MID) baseline = y - py / 2 + f.asc;
  else                   baseline = y - py + f.asc;

  while (*s) {
    uint16_t cp = uiNextCp(s);
    const UiGlyph* g = uiFindGlyph(f, cp);
    if (!g) g = uiFindGlyph(f, '?');
    if (!g) continue;
    uiBlitGlyph(g, fg, (int)((pen + 8) >> 4) + g->xo, baseline + g->yo);
    pen += g->adv;
  }
}

static inline void uiText(UiFontId fid, uint16_t fg, const char* s, int x, int y,
                          UiAlign ha = UA_LEFT, UiValign va = UV_TOP) {
  uiDrawText(fid, fg, s, x, y, ha, va);
}
static inline void uiText(UiFontId fid, uint16_t fg, const String& s, int x, int y,
                          UiAlign ha = UA_LEFT, UiValign va = UV_TOP) {
  uiDrawText(fid, fg, s.c_str(), x, y, ha, va);
}

// 字库是否完整包含字符串里每个字符 (缺字时绘制会退化成 '?')
static bool uiFontCovers(UiFontId fid, const char* s) {
  const UiFontDef& f = UI_FONTS[fid];
  while (*s) {
    uint16_t cp = uiNextCp(s);
    if (!uiFindGlyph(f, cp)) return false;
  }
  return true;
}

// 自动选字号: 在候选数组里选第一个宽度<=maxW 且 字号<=maxH 且字形齐全的;
// 若都不满足宽度, 退而取能完整显示该串的最小字号 (避免小字库把中文画成 '?')
static UiFontId uiFitFont(const String& s, int maxW, int maxH, const UiFontId* cand, int n) {
  for (int i = 0; i < n; ++i) {
    if (!uiFontCovers(cand[i], s.c_str())) continue;
    if (uiTextW(cand[i], s) <= maxW && (int)UI_FONTS[cand[i]].px <= maxH) return cand[i];
  }
  for (int i = n - 1; i >= 0; --i)
    if (uiFontCovers(cand[i], s.c_str())) return cand[i];
  return cand[n - 1];
}

// 居中折行文本: 按字符宽度在 maxW 内分行, 每行居中, 行距 = 字号 + lineGap
static void uiTextWrap(UiFontId fid, uint16_t fg, const String& s, int cx, int y, int maxW, int lineGap) {
  const UiFontDef& f = UI_FONTS[fid];
  String line;
  int yy = y;
  const char* p = s.c_str();
  while (*p) {
    const char* start = p;
    uint16_t cp = uiNextCp(p);
    char buf[5] = {0};
    size_t n = (size_t)(p - start);
    for (size_t i = 0; i < n && i < 4; ++i) buf[i] = start[i];
    String cand = line + String(buf);
    if (line.length() && uiTextW(fid, cand) > maxW) {
      uiDrawText(fid, fg, line.c_str(), cx, yy, UA_CENTER, UV_TOP);
      yy += (int)f.px + lineGap;
      line = String(buf);
    } else {
      line = cand;
    }
  }
  if (line.length()) uiDrawText(fid, fg, line.c_str(), cx, yy, UA_CENTER, UV_TOP);
}
