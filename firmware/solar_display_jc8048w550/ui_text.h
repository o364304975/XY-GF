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

// 文本绘制裁剪区 (默认整屏; 弹框滚动正文时临时限制在正文区域内)
static int gUiClipX0 = 0, gUiClipY0 = 0, gUiClipX1 = 800, gUiClipY1 = 480;
static inline void uiSetClip(int x, int y, int w, int h) {
  gUiClipX0 = x < 0 ? 0 : x;
  gUiClipY0 = y < 0 ? 0 : y;
  gUiClipX1 = x + w > 800 ? 800 : x + w;
  gUiClipY1 = y + h > 480 ? 480 : y + h;
}
static inline void uiResetClip() { gUiClipX0 = 0; gUiClipY0 = 0; gUiClipX1 = 800; gUiClipY1 = 480; }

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

// 点阵字库按目标字号放大后的宽度: 汉字占 px 宽, 标点/ASCII 用目标字号字形宽度
static int uiFbWidthPx(const char* s, int px, UiFontId fid) {
  const UiFontDef& fm = UI_FONTS[fid];
  const UiFontDef& f16 = UI_FONTS[UF16];
  uint32_t total = 0;
  while (*s) {
    uint16_t cp = uiNextCp(s);
    if (uiFb16Bits(cp)) {
      total += (uint32_t)px << 4;
    } else {
      const UiGlyph* g = uiFindGlyph(fm, cp);
      if (!g) g = uiFindGlyph(f16, cp);
      if (!g) g = uiFindGlyph(fm, '?');
      if (g) total += g->adv;
    }
  }
  return (int)((total + 8) >> 4);
}

static uint32_t uiFbGlyphAdv(UiFontId fid, uint16_t cp);

static int uiTextW(UiFontId fid, const char* s) {
  const UiFontDef& f = UI_FONTS[fid];
  if (!uiFontHasAll(f, s) && uiFbCoversAll(s)) {
    // UF20/UF24: 兜底点阵按目标字号放大显示 (比缩成 16px 更大更清晰), 宽度同步放大
    if ((fid == UF20 || fid == UF24) && f.px > 16) return uiFbWidthPx(s, (int)f.px, fid);
    return uiFbWidth(s);
  }
  uint32_t total = 0;
  while (*s) {
    uint16_t cp = uiNextCp(s);
    const UiGlyph* g = uiFindGlyph(f, cp);
    if (!g) {
      // 主字库缺字: 逐字回退到点阵字库 (避免整串变 '?')
      uint32_t fa = uiFbGlyphAdv(fid, cp);
      if (fa) { total += fa; continue; }
      g = uiFindGlyph(f, '?');
    }
    if (g) total += g->adv;
  }
  return (int)((total + 8) >> 4);
}
static inline int uiTextW(UiFontId fid, const String& s) { return uiTextW(fid, s.c_str()); }

static inline void uiBlendPixel(int x, int y, uint16_t fg, uint8_t a) {
  if (x < 0 || x >= 800 || y < 0 || y >= 480) return;
  if (x < gUiClipX0 || x >= gUiClipX1 || y < gUiClipY0 || y >= gUiClipY1) return;
  if (gRot180) { x = 799 - x; y = 479 - y; }   // 屏幕旋转 180°: 逻辑坐标 -> 画布物理坐标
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
  if (x0 < gUiClipX0) x0 = gUiClipX0;
  int x1 = gx + g->w; if (x1 > 800) x1 = 800;
  if (x1 > gUiClipX1) x1 = gUiClipX1;
  int y0 = gy < 0 ? 0 : gy;
  if (y0 < gUiClipY0) y0 = gUiClipY0;
  int y1 = gy + g->h; if (y1 > 480) y1 = 480;
  if (y1 > gUiClipY1) y1 = gUiClipY1;
  if (x0 >= x1 || y0 >= y1) return;
  const uint8_t* bits = gUiFontBits + g->off;
  int rb = (g->w + 1) >> 1;
  const uint16_t fgBE = (uint16_t)((fg >> 8) | (fg << 8));
  const int fr = (fg >> 11) & 0x1F, fg6 = (fg >> 5) & 0x3F, fb = fg & 0x1F;
  for (int yy = y0; yy < y1; ++yy) {
    const uint8_t* rp = bits + (yy - gy) * rb;
    // 屏幕旋转 180°: 行/列都反向写入 (画布物理坐标 799-x, 479-y)
    int drow = gRot180 ? (479 - yy) : yy;
    int dcol = gRot180 ? (799 - x0) : x0;
    int step = gRot180 ? -1 : 1;
    uint16_t* cell = &gUiBuf[(size_t)drow * 800 + dcol];
    int col = x0 - gx;
    for (int xx = x0; xx < x1; ++xx, cell += step, ++col) {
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

// 单个 16x16 点阵字按 16px 绘制 (左上角 px, top)
static void uiDrawFb16Bits(const uint8_t* bits, uint16_t fg, int px, int top) {
  for (int row = 0; row < 16; ++row) {
    int yy = top + row;
    if (yy < 0 || yy >= 480) continue;
    uint16_t b = ((uint16_t)bits[row * 2] << 8) | bits[row * 2 + 1];
    for (int col = 0; col < 16; ++col) if (b & (0x8000 >> col)) uiBlendPixel(px + col, yy, fg, 15);
  }
}

// 单个 16x16 点阵字双线性放大到 px x px 绘制 (左上角 penX, top)
static void uiDrawFbScaledBits(const uint8_t* bits, uint16_t fg, int penX, int top, int px) {
  if (px < 1 || px > 48) return;
  int xs0[48], xs1[48], xw0[48], xw1[48];
  int ys0[48], ys1[48], yw0[48], yw1[48];
  for (int d = 0; d < px; ++d) {
    float s = (d + 0.5f) * 16.0f / px - 0.5f;
    int i0 = (int)floorf(s);
    int w1 = (int)((s - i0) * 64.0f + 0.5f);
    if (w1 < 0) w1 = 0;
    if (w1 > 64) w1 = 64;
    int i1 = i0 + 1;
    xs0[d] = i0 < 0 ? 0 : (i0 > 15 ? 15 : i0);
    xs1[d] = i1 < 0 ? 0 : (i1 > 15 ? 15 : i1);
    xw0[d] = 64 - w1; xw1[d] = w1;
    ys0[d] = xs0[d]; ys1[d] = xs1[d]; yw0[d] = xw0[d]; yw1[d] = xw1[d];
  }
  for (int dy = 0; dy < px; ++dy) {
    int yy = top + dy;
    if (yy < gUiClipY0 || yy >= gUiClipY1) continue;
    uint16_t b0 = ((uint16_t)bits[ys0[dy] * 2] << 8) | bits[ys0[dy] * 2 + 1];
    uint16_t b1 = ((uint16_t)bits[ys1[dy] * 2] << 8) | bits[ys1[dy] * 2 + 1];
    int wy0 = yw0[dy], wy1 = yw1[dy];
    for (int dx = 0; dx < px; ++dx) {
      int xx = penX + dx;
      if (xx < gUiClipX0 || xx >= gUiClipX1) continue;
      int wx0 = xw0[dx], wx1 = xw1[dx];
      uint16_t m0 = (uint16_t)(0x8000 >> xs0[dx]);
      uint16_t m1 = (uint16_t)(0x8000 >> xs1[dx]);
      int topv = ((b0 & m0) ? wx0 : 0) + ((b0 & m1) ? wx1 : 0);
      int botv = ((b1 & m0) ? wx0 : 0) + ((b1 & m1) ? wx1 : 0);
      int v = topv * wy0 + botv * wy1;
      if (!v) continue;
      int alpha = (v * 15 + 2048) >> 12;
      if (alpha > 0) uiBlendPixel(xx, yy, fg, (uint8_t)(alpha > 15 ? 15 : alpha));
    }
  }
}

// 主字库缺字时, 单字符回退到点阵字库的宽度 (1/16 px); 点阵也没有返回 0
static uint32_t uiFbGlyphAdv(UiFontId fid, uint16_t cp) {
  if (!uiFb16Bits(cp)) return 0;
  const UiFontDef& f = UI_FONTS[fid];
  if ((fid == UF20 || fid == UF24) && f.px > 16) return (uint32_t)f.px << 4;
  return 16u << 4;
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

// 兜底点阵放大绘制: 把 16x16 点阵字库双线性放大到 px x px (用于 UF20/UF24 显示任意动态中文)
// 标点/ASCII 用目标字号字形绘制, 保证宽度与 uiTextW 一致
static void uiDrawFbScaled(uint16_t fg, const char* s, int x, int y, UiAlign ha, UiValign va, int px, UiFontId fid) {
  if (!gUiBuf) {
    if (!gUiReady) return;
    gUiBuf = (uint16_t*)canvas.getBuffer();
    if (!gUiBuf) return;
  }
  if (!s || !*s || px < 1 || px > 48) return;
  int top;
  if (va == UV_TOP)      top = y;
  else if (va == UV_MID) top = y - px / 2;
  else                   top = y - px;
  int total = uiFbWidthPx(s, px, fid);
  int penX = x;
  if (ha == UA_CENTER) penX -= total / 2;
  else if (ha == UA_RIGHT) penX -= total;

  // 预计算目标像素 -> 16x16 点阵的采样位置与权重 (定点数, 权重总和 64)
  int xs0[48], xs1[48], xw0[48], xw1[48];
  int ys0[48], ys1[48], yw0[48], yw1[48];
  for (int d = 0; d < px; ++d) {
    float s = (d + 0.5f) * 16.0f / px - 0.5f;   // 像素中心映射到源坐标
    int i0 = (int)floorf(s);
    int w1 = (int)((s - i0) * 64.0f + 0.5f);
    if (w1 < 0) w1 = 0;
    if (w1 > 64) w1 = 64;
    int i1 = i0 + 1;
    xs0[d] = i0 < 0 ? 0 : (i0 > 15 ? 15 : i0);
    xs1[d] = i1 < 0 ? 0 : (i1 > 15 ? 15 : i1);
    xw0[d] = 64 - w1; xw1[d] = w1;
    ys0[d] = xs0[d]; ys1[d] = xs1[d]; yw0[d] = xw0[d]; yw1[d] = xw1[d];
  }
  const UiFontDef& fm = UI_FONTS[fid];
  const UiFontDef& f16 = UI_FONTS[UF16];
  while (*s) {
    uint16_t cp = uiNextCp(s);
    const uint8_t* bits = uiFb16Bits(cp);
    if (bits) {
      for (int dy = 0; dy < px; ++dy) {
        int yy = top + dy;
        if (yy < gUiClipY0 || yy >= gUiClipY1) continue;
        uint16_t b0 = ((uint16_t)bits[ys0[dy] * 2] << 8) | bits[ys0[dy] * 2 + 1];
        uint16_t b1 = ((uint16_t)bits[ys1[dy] * 2] << 8) | bits[ys1[dy] * 2 + 1];
        int wy0 = yw0[dy], wy1 = yw1[dy];
        for (int dx = 0; dx < px; ++dx) {
          int xx = penX + dx;
          if (xx < gUiClipX0 || xx >= gUiClipX1) continue;
          int wx0 = xw0[dx], wx1 = xw1[dx];
          uint16_t m0 = (uint16_t)(0x8000 >> xs0[dx]);
          uint16_t m1 = (uint16_t)(0x8000 >> xs1[dx]);
          int topv = ((b0 & m0) ? wx0 : 0) + ((b0 & m1) ? wx1 : 0);   // 0..64
          int botv = ((b1 & m0) ? wx0 : 0) + ((b1 & m1) ? wx1 : 0);   // 0..64
          int v = topv * wy0 + botv * wy1;                            // 0..4096
          if (!v) continue;
          int alpha = (v * 15 + 2048) >> 12;                          // 0..15
          if (alpha > 0) uiBlendPixel(xx, yy, fg, (uint8_t)(alpha > 15 ? 15 : alpha));
        }
      }
      penX += px;
    } else {
      const UiGlyph* g = uiFindGlyph(fm, cp);
      if (!g) g = uiFindGlyph(f16, cp);
      if (!g) g = uiFindGlyph(fm, '?');
      if (g) {
        int baseline = top + fm.asc;
        uiBlitGlyph(g, fg, penX + g->xo, baseline + g->yo);
        penX += (g->adv + 8) >> 4;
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
  // 主字库缺字 (如生僻的城市用字) 且点阵库能完整覆盖:
  // UF20/UF24 按目标字号放大点阵绘制 (字体更大更清晰); 其它字号仍整串改用 16px 点阵, 避免出现 '?'
  if (!uiFontHasAll(f, s) && uiFbCoversAll(s)) {
    if ((fid == UF20 || fid == UF24) && f.px > 16) {
      uiDrawFbScaled(fg, s, x, y, ha, va, (int)f.px, fid);
    } else {
      uiDrawFb16(fg, s, x, y, ha, va, (int)f.px);
    }
    return;
  }
  // 宽度 (1/16 px); 主字库缺字逐字按点阵回退宽度计算, 与 uiTextW 一致
  uint32_t total = 0;
  {
    const char* q = s;
    while (*q) {
      uint16_t cp = uiNextCp(q);
      const UiGlyph* g = uiFindGlyph(f, cp);
      if (!g) {
        uint32_t fa = uiFbGlyphAdv(fid, cp);
        if (fa) { total += fa; continue; }
        g = uiFindGlyph(f, '?');
      }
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
    if (g) {
      uiBlitGlyph(g, fg, (int)((pen + 8) >> 4) + g->xo, baseline + g->yo);
      pen += g->adv;
      continue;
    }
    // 主字库缺字: 逐字回退点阵字库 (UF20/UF24 放大到目标字号, 其余 16px), 避免整串变 '?'
    const uint8_t* bits = uiFb16Bits(cp);
    if (bits) {
      int gx = (int)((pen + 8) >> 4);
      if ((fid == UF20 || fid == UF24) && f.px > 16) {
        uiDrawFbScaledBits(bits, fg, gx, baseline - f.asc, (int)f.px);
        pen += (int64_t)f.px * 16;
      } else {
        uiDrawFb16Bits(bits, fg, gx, baseline - f.asc + ((int)f.px - 16) / 2);
        pen += 16 * 16;
      }
      continue;
    }
    g = uiFindGlyph(f, '?');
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
