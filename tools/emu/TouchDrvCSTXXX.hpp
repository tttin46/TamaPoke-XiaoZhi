// Emulator: cảm ứng giả, toạ độ chuột ghi thẳng ở hệ logic 466x466.
#pragma once
#include "Arduino.h"
extern volatile int g_touchX, g_touchY;
extern volatile bool g_touchDown;
class XzTouch {
public:
  bool logRaw = false;
  struct Cal { bool ok = true; bool swap = false; float a = 1, b = 0, c = 1, d = 0; } cal;
  void setPins(int, int) {}
  template <class W> bool begin(W &, uint8_t = 0, int = -1, int = -1) { return true; }
  void reset() {}
  void setMaxCoordinates(int, int) {}
  void setMirrorXY(bool, bool) {}
  bool readRaw(int *x, int *y) { if (!g_touchDown) return false; *x = g_touchX; *y = g_touchY; return true; }
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t) {
    if (!g_touchDown) return 0;
    *x = g_touchX; *y = g_touchY;
    return 1;
  }
};
