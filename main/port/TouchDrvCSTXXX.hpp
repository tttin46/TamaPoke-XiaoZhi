// Cảm ứng CST816S (I2C 0x15) của board Xiaozhi 3st, với cùng API mà code game
// gọi trên CST9217 của bản gốc (SensorLib). Board không nối INT/RST, nên game
// đọc theo kiểu hỏi vòng.
//
// Toạ độ: chip trả về theo hướng gốc của tấm kính. Chuyển sang màn 296x240
// (đổi trục, lật X, lật Y; mỗi bước bật/tắt được trong menuconfig), sau đó
// ánh xạ ngược từ viewport về canvas logic của game.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "sdkconfig.h"
#include "pin_config.h"
#include "xz_display.h"
#include "Arduino_GFX_Library.h"   // gXzW16

#ifndef CONFIG_XZ_TOUCH_SWAP_XY
#define CONFIG_XZ_TOUCH_SWAP_XY 0
#endif
#ifndef CONFIG_XZ_TOUCH_MIRROR_X
#define CONFIG_XZ_TOUCH_MIRROR_X 0
#endif
#ifndef CONFIG_XZ_TOUCH_MIRROR_Y
#define CONFIG_XZ_TOUCH_MIRROR_Y 0
#endif

class XzTouch {
public:
  static constexpr uint8_t ADDR = 0x15;
  bool logRaw = false;            // bật bằng lệnh TOUCHLOG trên cổng serial

  void setPins(int, int) {}
  bool begin(TwoWire &w, uint8_t = ADDR, int = -1, int = -1) {
    _w = &w;
    // tắt chế độ tự ngủ: khi ngủ chip không trả lời I2C cho tới lúc có chạm
    write(0xFE, 0x01);
    _w->beginTransmission(ADDR);
    return _w->endTransmission() == 0;
  }
  void reset() {}
  void setMaxCoordinates(int w, int h) { _lw = w; _lh = h; }
  void setMirrorXY(bool, bool) {}

  // Đọc toạ độ thô của chip (chưa xoay). true nếu đang có ngón chạm.
  bool readRaw(int *rx, int *ry) {
    if (!_w) return false;
    uint8_t b[6];
    _w->beginTransmission(ADDR);
    _w->write(0x01);
    if (_w->endTransmission(false) != 0) return false;
    if (_w->requestFrom(ADDR, (uint8_t)6) != 6) return false;
    for (int i = 0; i < 6; i++) b[i] = _w->read();
    if ((b[1] & 0x0F) == 0) return false;
    *rx = ((b[2] & 0x0F) << 8) | b[3];
    *ry = ((b[4] & 0x0F) << 8) | b[5];
    return true;
  }

  // Hiệu chỉnh: màn vật lý = a*u + b, c*v + d, với (u,v) = (rx,ry) hoặc (ry,rx).
  // Lưu trong NVS, do màn hiệu chỉnh (xz_calib.cpp) tính ra.
  struct Cal { bool ok = false; bool swap = false; float a = 1, b = 0, c = 1, d = 0; };
  Cal cal;

  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t) {
    int rx, ry;
    if (!readRaw(&rx, &ry)) return 0;
    int px, py;
    if (cal.ok) {
      float u = cal.swap ? ry : rx, v = cal.swap ? rx : ry;
      px = (int)(cal.a * u + cal.b + 0.5f);
      py = (int)(cal.c * v + cal.d + 0.5f);
    } else {
      // mặc định từ menuconfig: đổi trục trước, rồi lật trong hệ màn ngang 296x240
      px = CONFIG_XZ_TOUCH_SWAP_XY ? ry : rx;
      py = CONFIG_XZ_TOUCH_SWAP_XY ? rx : ry;
      if (CONFIG_XZ_TOUCH_MIRROR_X) px = (LCD_PANEL_W - 1) - px;
      if (CONFIG_XZ_TOUCH_MIRROR_Y) py = (LCD_PANEL_H - 1) - py;
    }

    // màn vật lý -> canvas logic
    int vx, vy, vw, vh;
    xzDisplayViewport(&vx, &vy, &vw, &vh);
    long lx = (long)(px - vx) * _lw / (vw > 0 ? vw : 1);
    long ly = (long)(py - vy) * _lh / (vh > 0 ? vh : 1);
    // không kẹp X vào 0..465: phần màn hai bên (x logic -54..520) cũng chạm được
    if (ly < 0) ly = 0; if (ly >= _lh) ly = _lh - 1;
    // màn đang giãn ngang (Arduino_Canvas::setWiden): đổi ngược về toạ độ game
    if (gXzW16 != 16) lx = 233 + (lx - 233) * 16 / gXzW16;
    *x = (int16_t)lx;
    *y = (int16_t)ly;
    if (logRaw) Serial.printf("touch raw=%d,%d panel=%d,%d game=%ld,%ld\n", rx, ry, px, py, lx, ly);
    return 1;
  }

private:
  TwoWire *_w = nullptr;
  int _lw = LCD_WIDTH, _lh = LCD_HEIGHT;
  void write(uint8_t reg, uint8_t v) {
    _w->beginTransmission(ADDR);
    _w->write(reg);
    _w->write(v);
    _w->endTransmission();
  }
};
