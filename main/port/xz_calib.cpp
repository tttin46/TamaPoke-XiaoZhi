// Màn hiệu chỉnh cảm ứng 4 điểm cho board Xiaozhi 3st.
//
// Không biết trước chip CST816S trên board báo toạ độ theo hướng nào (xoay,
// lật, tỉ lệ), nên lần chạy đầu tiên yêu cầu chạm 4 dấu "+" ở 4 góc. Với mỗi
// cách đổi trục, khớp tuyến tính từng trục bằng bình phương tối thiểu rồi chọn
// cách có sai số nhỏ nhất. Kết quả lưu vào NVS ("xztouch").

#include "xz_calib.h"
#include "pin_config.h"
#include "xz_display.h"
#include <Preferences.h>
#include <math.h>

static void drawTarget(Arduino_Canvas *g, int x, int y, int idx) {
  g->fillScreen(0x0000);
  g->setTextSize(3);
  g->setTextColor(0xFFFF);
  const char *t1 = "TOUCH CALIBRATION";
  g->setCursor((g->_w - (int)strlen(t1) * 18) / 2, g->_h / 2 - 40);
  g->print(t1);
  char t2[24];
  snprintf(t2, sizeof(t2), "TAP THE + (%d/4)", idx + 1);
  g->setCursor((g->_w - (int)strlen(t2) * 18) / 2, g->_h / 2 + 10);
  g->print(t2);
  const uint16_t c = 0xFD20;  // cam
  g->fillRect(x - 30, y - 3, 61, 7, c);
  g->fillRect(x - 3, y - 30, 7, 61, c);
  g->drawCircle(x, y, 18, 0xFFFF);
  g->flush();
}

// Chờ một lần chạm-thả, trả về trung bình toạ độ thô trong lúc chạm.
static void waitTap(XzTouch &t, float *rx, float *ry) {
  int x, y;
  for (;;) {
    while (t.readRaw(&x, &y)) delay(10);        // chờ nhả ngón trước
    while (!t.readRaw(&x, &y)) delay(10);       // chờ chạm
    long sx = 0, sy = 0; int n = 0;
    uint32_t t0 = millis();
    while (t.readRaw(&x, &y)) {
      if (millis() - t0 > 60) { sx += x; sy += y; n++; }  // bỏ 60 ms đầu cho ổn định
      delay(10);
    }
    if (n >= 2) { *rx = (float)sx / n; *ry = (float)sy / n; return; }
  }
}

// khớp out = a*in + b, trả về tổng bình phương sai số
static float fit(const float *in, const float *out, int n, float *a, float *b) {
  float mi = 0, mo = 0;
  for (int i = 0; i < n; i++) { mi += in[i]; mo += out[i]; }
  mi /= n; mo /= n;
  float num = 0, den = 0;
  for (int i = 0; i < n; i++) { num += (in[i] - mi) * (out[i] - mo); den += (in[i] - mi) * (in[i] - mi); }
  if (den < 1e-3f) { *a = 0; *b = mo; return 1e9f; }
  *a = num / den; *b = mo - *a * mi;
  float err = 0;
  for (int i = 0; i < n; i++) { float e = *a * in[i] + *b - out[i]; err += e * e; }
  return err;
}

bool xzTouchCalibrate(Arduino_Canvas *g, XzTouch &t) {
  // 4 dấu trong canvas logic, đổi sang toạ độ màn vật lý để khớp
  const int m = g->_w / 7;
  const int lx[4] = {m, g->_w - 1 - m, g->_w - 1 - m, m};
  const int ly[4] = {m, m, g->_h - 1 - m, g->_h - 1 - m};
  int vx, vy, vw, vh;
  float px[4], py[4], rx[4], ry[4];
  for (int i = 0; i < 4; i++) {
    drawTarget(g, lx[i], ly[i], i);
    xzDisplayViewport(&vx, &vy, &vw, &vh);
    px[i] = vx + (float)lx[i] * vw / g->_w;
    py[i] = vy + (float)ly[i] * vh / g->_h;
    waitTap(t, &rx[i], &ry[i]);
    Serial.printf("cal %d: raw=%.0f,%.0f panel=%.0f,%.0f\n", i, rx[i], ry[i], px[i], py[i]);
  }

  XzTouch::Cal best;
  float bestErr = 1e18f;
  for (int sw = 0; sw < 2; sw++) {
    const float *u = sw ? ry : rx, *v = sw ? rx : ry;
    XzTouch::Cal c;
    c.swap = sw;
    float e = fit(u, px, 4, &c.a, &c.b) + fit(v, py, 4, &c.c, &c.d);
    if (e < bestErr) { bestErr = e; best = c; }
  }
  float rms = sqrtf(bestErr / 8);
  bool sane = rms < 15 && fabsf(best.a) > 0.2f && fabsf(best.a) < 5 &&
              fabsf(best.c) > 0.2f && fabsf(best.c) < 5;
  Serial.printf("cal: swap=%d a=%.3f b=%.1f c=%.3f d=%.1f rms=%.1fpx %s\n", best.swap,
                best.a, best.b, best.c, best.d, rms, sane ? "OK" : "FAIL");

  g->fillScreen(0x0000);
  g->setTextSize(3);
  g->setTextColor(sane ? 0x07E0 : 0xF800);
  const char *msg = sane ? "OK!" : "FAILED - AGAIN";
  g->setCursor((g->_w - (int)strlen(msg) * 18) / 2, g->_h / 2 - 12);
  g->print(msg);
  g->flush();
  delay(800);
  if (!sane) return false;

  best.ok = true;
  t.cal = best;
  Preferences p;
  p.begin("xztouch", false);
  p.putBool("sw", best.swap);
  p.putFloat("a", best.a); p.putFloat("b", best.b);
  p.putFloat("c", best.c); p.putFloat("d", best.d);
  p.putBool("ok", true);
  p.end();
  return true;
}

void xzTouchSetup(Arduino_Canvas *g, XzTouch &t) {
  Preferences p;
  p.begin("xztouch", true);
  if (p.getBool("ok", false)) {
    t.cal.swap = p.getBool("sw", false);
    t.cal.a = p.getFloat("a", 1); t.cal.b = p.getFloat("b", 0);
    t.cal.c = p.getFloat("c", 1); t.cal.d = p.getFloat("d", 0);
    t.cal.ok = true;
  }
  p.end();
  pinMode(BTN_VOL_DOWN, INPUT_PULLUP);
  bool force = digitalRead(BTN_VOL_DOWN) == LOW;
  if (!t.cal.ok || force) {
    for (int tries = 0; tries < 3; tries++)
      if (xzTouchCalibrate(g, t)) break;
  }
}
