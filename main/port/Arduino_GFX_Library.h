// Thay thế "GFX Library for Arduino" cho board Xiaozhi 3st.
//
// Code game vẽ trong hệ toạ độ LOGIC 466x466 của màn tròn gốc. Canvas này
// không vẽ vào một ảnh 466x466 rồi thu nhỏ (làm chữ bị nhoè), mà đổi toạ độ
// của từng lệnh vẽ sang màn thật 296x240 rồi vẽ thẳng ở độ phân giải thật:
//
//   - vị trí, kích thước: nhân 240/466 (~0.515), lệch ngang 28 px để căn giữa;
//   - chữ: font 5x7 vẽ với tỉ lệ n*0.515 làm tròn (cỡ 2 -> 1:1, cỡ 4 -> 2:1);
//     cỡ 1 (quá nhỏ nếu thu theo tỉ lệ) dùng font 3x5 riêng; chuỗi được căn
//     lại để giữ tâm như bản gốc thiết kế;
//   - hình chữ nhật phủ hết bề ngang khung 466 (nền trời, đất, nền menu)
//     được kéo dài ra tới mép màn thật, nên không còn hai viền đen;
//   - đĩa nền tròn của các màn menu (fillCircle tâm 233,233 bán kính >= 220)
//     được vẽ thành nền chữ nhật phủ cả màn.
//
// Dùng chung cho firmware (xz_display.cpp) và emulator trên máy tính.
#pragma once
#include <Arduino.h>
#include <algorithm>
#include <string.h>
#include <stdlib.h>
#include "xz_display.h"

#define RGB565_BLACK 0x0000
#define RGB565_WHITE 0xFFFF
#define RGB565_RED 0xF800
#define RGB565_GREEN 0x07E0
#define RGB565_BLUE 0x001F

#ifndef XZ_PHYS_W
#define XZ_PHYS_W 296
#define XZ_PHYS_H 240
#endif

// Hệ số giãn ngang (x16) đang dùng cho màn hiện tại; cảm ứng đọc để đổi ngược.
inline int gXzW16 = 16;

extern const uint8_t GLCD_FONT[];   // font 5x7 cổ điển, y hệt bản gốc
extern const uint8_t XZ_FONT35[95][3];   // font 3x5 cho chữ cỡ 1 (font35.cpp)

// "Panel": chỉ còn điều khiển đèn nền. Giữ tên setBrightness() để
// updateBrightness() trong game chạy nguyên trạng.
class XzPanel {
public:
  void setBrightness(uint8_t b) { xzBacklight(b); brightness = b; }
  uint8_t brightness = 255;
};

class Arduino_Canvas {
public:
  int16_t _w, _h;                 // kích thước logic (466x466)
  static constexpr int PW = XZ_PHYS_W, PH = XZ_PHYS_H;
  uint16_t *fb = nullptr;         // framebuffer màn thật PW x PH
  int16_t cx = 0, cy = 0;
  uint16_t textColor = 0xFFFF;
  uint8_t textSize = 1;
  volatile bool frameReady = false;

  // tỉ lệ logic -> thật = SN/SD, lệch OX,OY
  int SN, SD, OX, OY;

  Arduino_Canvas(int16_t w, int16_t h, XzPanel * = nullptr) : _w(w), _h(h) {
    if ((long)w * PH > (long)h * PW) { SN = PW; SD = w; }
    else { SN = PH; SD = h; }
    OX = (PW - (int)((long)w * SN / SD)) / 2;
    OY = (PH - (int)((long)h * SN / SD)) / 2;
  }

  bool begin(int32_t = 0) {
    if (!fb) fb = (uint16_t *)xzAllocFrame((size_t)PW * PH * 2);
    if (!fb) return false;
    std::fill(fb, fb + (size_t)PW * PH, 0);
    xzDisplaySetViewport(OX, OY, (int)((long)_w * SN / SD), (int)((long)_h * SN / SD));
    return xzDisplayBegin();
  }
  // vẽ thêm lên mọi khung hình ngay trước khi đẩy ra màn (vd. thông báo âm lượng)
  static inline void (*overlay)(Arduino_Canvas *) = nullptr;
  void flush() {
    if (overlay) {
      int w = W16, t = T16, ax = spAx;
      W16 = 16; T16 = 16; spAx = -32768;
      overlay(this);
      W16 = w; T16 = t; spAx = ax;
    }
    xzDisplayPresent(fb, PW, PH);
    frameReady = true;
  }
  const uint16_t *buffer() const { return fb; }
  int16_t width() const { return _w; }
  int16_t height() const { return _h; }

  // ---- đổi toạ độ ----
  inline int fdiv(long a, long b) const { return (int)(a >= 0 ? a / b : -((-a + b - 1) / b)); }
  // Chế độ "giãn" cho các màn phụ: bản gốc dồn nội dung vào giữa màn tròn,
  // trên màn chữ nhật thì kéo giãn ngang quanh tâm (W16/16 lần) cho lấp màn,
  // và phóng chữ T16/16 lần. Hình pixel (sprite) không bị kéo méo: trong
  // spriteBegin(ax) chỉ điểm neo ax bị dời, còn kích thước giữ nguyên.
  int W16 = 16, T16 = 16;
  int spAx = -32768;
  void setWiden(int w16, int t16) { W16 = w16; T16 = t16; gXzW16 = w16; }
  void spriteBegin(int ax) { spAx = ax; }
  void spriteEnd() { spAx = -32768; }
  inline long WX16(int x) const {   // x logic sau khi giãn, x16
    const int C = 233;
    if (W16 == 16) return (long)x * 16;
    if (spAx != -32768) return (long)C * 16 + (long)(spAx - C) * W16 + (long)(x - spAx) * 16;
    return (long)C * 16 + (long)(x - C) * W16;
  }
  inline int X(int x) const { return OX + fdiv(WX16(x) * SN, (long)SD * 16); }
  inline int Y(int y) const { return OY + fdiv((long)y * SN, SD); }
  inline int S(int v) const { return fdiv((long)v * SN + SD / 2, SD); }   // độ dài, làm tròn

  // ---- vẽ ở toạ độ thật ----
  inline void ppx(int x, int y, uint16_t c) {
    if ((unsigned)x >= (unsigned)PW || (unsigned)y >= (unsigned)PH) return;
    fb[y * PW + x] = c;
  }
  void pRect(int x0, int y0, int x1, int y1, uint16_t c) {   // [x0,x1) x [y0,y1)
    x0 = std::max(x0, 0); y0 = std::max(y0, 0);
    x1 = std::min(x1, PW); y1 = std::min(y1, PH);
    if (x0 >= x1 || y0 >= y1) return;
    for (int j = y0; j < y1; j++) std::fill(fb + j * PW + x0, fb + j * PW + x1, c);
  }
  void pFillCircle(int x0, int y0, int r, uint16_t c) {
    if (r < 0) return;
    for (int y = -r; y <= r; y++) {
      int span = 0;
      while ((span + 1) * (span + 1) + y * y <= r * r) span++;
      pRect(x0 - span, y0 + y, x0 + span + 1, y0 + y + 1, c);
    }
  }
  void pCircle(int x0, int y0, int r, uint16_t c) {
    if (r <= 0) { ppx(x0, y0, c); return; }
    int f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
    ppx(x0, y0 + r, c); ppx(x0, y0 - r, c); ppx(x0 + r, y0, c); ppx(x0 - r, y0, c);
    while (x < y) {
      if (f >= 0) { y--; ddy += 2; f += ddy; }
      x++; ddx += 2; f += ddx;
      ppx(x0 + x, y0 + y, c); ppx(x0 - x, y0 + y, c);
      ppx(x0 + x, y0 - y, c); ppx(x0 - x, y0 - y, c);
      ppx(x0 + y, y0 + x, c); ppx(x0 - y, y0 + x, c);
      ppx(x0 + y, y0 - x, c); ppx(x0 - y, y0 - x, c);
    }
  }
  void pLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;) {
      ppx(x0, y0, c);
      if (x0 == x1 && y0 == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }

  // ---- API mà game gọi (toạ độ logic) ----
  void drawPixel(int x, int y, uint16_t c) { fillRect(x, y, 1, 1, c); }

  void fillScreen(uint16_t c) { std::fill(fb, fb + (size_t)PW * PH, c); }

  void fillRect(int x, int y, int w, int h, uint16_t c) {
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    if (w == 0 || h == 0) return;
    int x0 = X(x), x1 = X(x + w), y0 = Y(y), y1 = Y(y + h);
    if (x1 == x0) x1 = x0 + 1;               // nét mảnh không được biến mất
    if (y1 == y0) y1 = y0 + 1;
    // phủ hết bề ngang khung logic (nền trời, đất, nền menu) -> kéo tới hai
    // mép màn thật, để không còn viền đen
    if (x <= 0 && x + w >= _w) { x0 = 0; x1 = PW; }
    pRect(x0, y0, x1, y1, c);
  }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) {
    int x0 = X(x), x1 = std::max(X(x + w), x0 + 1) - 1;
    int y0 = Y(y), y1 = std::max(Y(y + h), y0 + 1) - 1;
    pRect(x0, y0, x1 + 1, y0 + 1, c); pRect(x0, y1, x1 + 1, y1 + 1, c);
    pRect(x0, y0, x0 + 1, y1 + 1, c); pRect(x1, y0, x1 + 1, y1 + 1, c);
  }

  bool isBackdrop(int x0, int y0, int r) const {
    return r >= 220 && abs(x0 - _w / 2) <= 4 && abs(y0 - _h / 2) <= 4;
  }
  void fillCircle(int x0, int y0, int r, uint16_t c) {
    if (isBackdrop(x0, y0, r)) { fillScreen(c); return; }   // đĩa nền -> nền chữ nhật
    pFillCircle(X(x0), Y(y0), S(r), c);
  }
  void drawCircle(int x0, int y0, int r, uint16_t c) {
    if (isBackdrop(x0, y0, r)) return;                      // viền của màn tròn: bỏ
    pCircle(X(x0), Y(y0), S(r), c);
  }

  static bool inRR(int x, int y, int rx, int ry, int w, int h, int r) {
    if (x < rx || y < ry || x >= rx + w || y >= ry + h) return false;
    int dx = 0, dy = 0;
    if (x < rx + r) dx = rx + r - x; else if (x >= rx + w - r) dx = x - (rx + w - r - 1);
    if (y < ry + r) dy = ry + r - y; else if (y >= ry + h - r) dy = y - (ry + h - r - 1);
    if (dx == 0 || dy == 0) return true;
    return dx * dx + dy * dy <= r * r;
  }
  // khung bo góc ở toạ độ thật
  void pRoundRect(int px, int py, int pw, int ph, int r, uint16_t c, bool fill) {
    if (pw <= 0 || ph <= 0) return;
    r = std::min(r, std::min(pw / 2, ph / 2));
    for (int j = py; j < py + ph; j++) {
      if (j < 0 || j >= PH) continue;
      for (int i = px; i < px + pw; i++) {
        if (i < 0 || i >= PW) continue;
        if (!inRR(i, j, px, py, pw, ph, r)) continue;
        if (fill || !inRR(i, j, px + 1, py + 1, pw - 2, ph - 2, std::max(r - 1, 0)))
          fb[j * PW + i] = c;
      }
    }
  }
  void fillRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    int x0 = X(x), y0 = Y(y);
    pRoundRect(x0, y0, std::max(X(x + w) - x0, 1), std::max(Y(y + h) - y0, 1), S(r), c, true);
  }
  void drawRoundRect(int x, int y, int w, int h, int r, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    int x0 = X(x), y0 = Y(y);
    pRoundRect(x0, y0, std::max(X(x + w) - x0, 1), std::max(Y(y + h) - y0, 1), S(r), c, false);
  }

  void drawLine(int x0, int y0, int x1, int y1, uint16_t c) { pLine(X(x0), Y(y0), X(x1), Y(y1), c); }

  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    x0 = X(x0); y0 = Y(y0); x1 = X(x1); y1 = Y(y1); x2 = X(x2); y2 = Y(y2);
    int minx = std::min({ x0, x1, x2 }), maxx = std::max({ x0, x1, x2 });
    int miny = std::min({ y0, y1, y2 }), maxy = std::max({ y0, y1, y2 });
    auto sign = [](int ax, int ay, int bx, int by, int cx_, int cy_) {
      return (ax - cx_) * (by - cy_) - (bx - cx_) * (ay - cy_);
    };
    for (int y = miny; y <= maxy; y++)
      for (int x = minx; x <= maxx; x++) {
        int d1 = sign(x, y, x0, y0, x1, y1);
        int d2 = sign(x, y, x1, y1, x2, y2);
        int d3 = sign(x, y, x2, y2, x0, y0);
        bool neg = (d1 < 0) || (d2 < 0) || (d3 < 0);
        bool pos = (d1 > 0) || (d2 > 0) || (d3 > 0);
        if (!(neg && pos)) ppx(x, y, c);
      }
  }

  // ---- chữ ----
  void setTextColor(uint16_t c) { textColor = c; }
  void setTextSize(uint8_t s) { textSize = s ? s : 1; }
  void setCursor(int16_t x, int16_t y) { cx = x; cy = y; }

  // Tỉ lệ font trên màn thật, x16 (fixed point). Bản gốc thiết kế cho màn
  // 466 px; thu đúng tỉ lệ thì chữ quá nhỏ trên màn 2", nên phóng to khoảng
  // 1.5 lần (XZ_TEXT_BOOST=1). Mặc định 0: đúng tỉ lệ, và các màn đã bố trí
  // lại cho màn chữ nhật (XZ_RECT trong game) tự chọn cỡ chữ lớn hơn.
#ifndef XZ_TEXT_BOOST
#define XZ_TEXT_BOOST 0
#endif
  int glyphScale16() const {
#if XZ_TEXT_BOOST
    static const uint8_t T[] = {16, 16, 24, 32, 40, 48, 56, 64};
    return textSize < 8 ? T[textSize] : textSize * 9;
#else
    // làm tròn về bội của 0.5 (cỡ 2 -> 1x, 3 -> 1.5x, 4 -> 2x, 5 -> 2.5x, 6 -> 3x)
    int s16 = (int)((long)textSize * SN * T16 / SD);
    s16 = ((s16 + 4) / 8) * 8;
    return std::max(s16, 16);
#endif
  }
  // vẽ một ký tự với góc trên-trái ở toạ độ thật (px16/16, py)
  void pChar(char ch, int px16, int py, int s16) {
    const uint8_t *g = GLCD_FONT + (uint8_t)ch * 5;
    for (int i = 0; i < 5; i++) {
      uint8_t line = g[i];
      int xa = (px16 + i * s16) >> 4, xb = (px16 + (i + 1) * s16) >> 4;
      for (int j = 0; j < 8; j++, line >>= 1)
        if (line & 1) {
          int ya = py + ((j * s16) >> 4), yb = py + (((j + 1) * s16) >> 4);
          pRect(xa, ya, xb, yb, textColor);
        }
    }
  }

  // bút ở toạ độ thật: in nối tiếp (print("Lv."); print(n)) không chồng chữ
  int16_t penLx = -32768, penLy = -32768;
  int penPx16 = 0;

  // chữ cỡ 1: font 3x5, bước 4 px
  void pChar35(char ch, int px, int py) {
    uint8_t c = (uint8_t)ch;
    if (c < 32 || c > 126) c = '?';
    const uint8_t *g = XZ_FONT35[c - 32];
    for (int i = 0; i < 3; i++)
      for (int j = 0; j < 5; j++)
        if (g[i] & (1 << j)) ppx(px + i, py + j, textColor);
  }

  void printStr(const char *s, size_t n) {
    const bool tiny = (textSize == 1) && !XZ_TEXT_BOOST;
    int s16 = tiny ? 64 : glyphScale16();   // tiny: bước 4 px = 64/16
    if (!tiny && T16 != 16) {
      // chữ phóng to không được rộng quá ~1/8 so với chỗ thiết kế dành cho nó
      // (tên dài trong ô): lùi từng nấc 0.5x, tối thiểu 1x
      long room16 = (long)n * 6 * textSize * SN * W16 / SD;
      while (s16 > 16 && (long)n * 6 * s16 * 8 > room16 * 9) s16 -= 8;
    }
    // không bao giờ rộng hơn màn thật (chuỗi dài ở cỡ chữ to): lùi từng nấc 0.5x
    while (!tiny && s16 > 16 && (long)n * 6 * s16 > (long)(PW - 8) * 16) s16 -= 8;
    int px16;
    if (cx == penLx && cy == penLy) {
      px16 = penPx16;
    } else {
      // Chữ to hơn bản thiết kế: chuỗi căn giữa màn (tâm gần x=233) thì giữ
      // tâm; chuỗi khác giữ mép trái như bản gốc (nhãn trong ô, danh sách).
      long designW16 = (long)n * 6 * textSize * SN * W16 / SD;
      long realW16 = tiny ? (long)n * 64 : (long)n * 6 * s16;
      int centerL = cx + (int)(n * 3 * textSize);
      bool centred = abs(centerL - _w / 2) <= 10;
      // màn giãn: chữ bắt đầu ở nửa phải (số liệu sát mép phải ô) giữ mép phải
      bool right = W16 != 16 && !centred && cx > _w / 2 + 30;
      px16 = X(cx) * 16 + (centred ? (int)((designW16 - realW16) / 2)
                           : right ? (int)(designW16 - realW16) : 0);
      if (px16 < 0) px16 = 0;
      if (px16 + realW16 > PW * 16) px16 = std::max(0L, PW * 16 - realW16);
    }
    int py = Y(cy);
    if (T16 != 16 && !tiny) {   // chữ phóng to: giữ tâm dọc như thiết kế
      int designH = 8 * textSize * SN / SD, realH = (8 * s16) >> 4;
      py += (designH - realH) / 2;
    }
    for (size_t k = 0; k < n; k++) {
      char ch = s[k];
      if (ch == '\n') { cy += 8 * textSize; cx = 0; py = Y(cy); px16 = X(0) * 16; continue; }
      if (tiny) { pChar35(ch, px16 >> 4, py + 1); px16 += 64; }
      else { pChar(ch, px16, py, s16); px16 += 6 * s16; }
      cx += 6 * textSize;
    }
    penLx = cx; penLy = cy; penPx16 = px16;
  }

  void drawChar(char ch, int x, int y) {
    if (textSize == 1 && !XZ_TEXT_BOOST) pChar35(ch, X(x), Y(y) + 1);
    else pChar(ch, X(x) * 16, Y(y), glyphScale16());
  }
  void print(char ch) { printStr(&ch, 1); }
  void print(const char *s) { printStr(s, strlen(s)); }
  void print(const String &s) { print(s.c_str()); }
  void print(int v) { printf("%d", v); }
  void print(unsigned v) { printf("%u", v); }
  void print(long v) { printf("%ld", v); }
  void print(unsigned long v) { printf("%lu", v); }
  template <typename... A> void printf(const char *f, A... a) {
    char buf[256];
    snprintf(buf, sizeof(buf), f, a...);
    print(buf);
  }
};
