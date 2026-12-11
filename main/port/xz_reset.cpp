// [xiaozhi] Factory reset screen. Opened by holding VOL+ and VOL- for 1.5 s.
// Touch RESET / CANCEL, or VOL+ = reset, VOL- = cancel. Nothing is touched
// for 20 s = cancel. Only the game save is erased (NVS "tamapoke"): touch
// calibration and the clock stay.
#include "xz_reset.h"
#include "audio.h"

static const int BW = 200, BH = 84, BY = 300;
static const int CX0 = 233 - 16 - BW, RX0 = 233 + 16;   // CANCEL left, RESET right

static void label(Arduino_Canvas *g, const char *t, int cx, int y, int size, uint16_t col) {
  g->setTextSize(size);
  g->setTextColor(col);
  g->setCursor(cx - (int)strlen(t) * 3 * size, y);
  g->print(t);
}

static void draw(Arduino_Canvas *g) {
  g->setWiden(16, 16);
  g->fillScreen(0x0000);
  label(g, "FACTORY RESET", 233, 90, 4, 0xFD20);
  label(g, "Erase the save and", 233, 170, 3, 0xFFFF);
  label(g, "pick a new Pokemon?", 233, 210, 3, 0xFFFF);
  g->fillRoundRect(CX0, BY, BW, BH, 16, 0x4208);
  label(g, "CANCEL", CX0 + BW / 2, BY + BH / 2 - 12, 3, 0xFFFF);
  g->fillRoundRect(RX0, BY, BW, BH, 16, 0xC000);
  label(g, "RESET", RX0 + BW / 2, BY + BH / 2 - 12, 3, 0xFFFF);
  label(g, "VOL+ reset  VOL- cancel", 233, 410, 2, 0x8410);
  g->flush();
}

// a VOL key used to answer must not also change the volume when released
static bool answer(bool reset) {
  sfxPlay(reset ? SFX_TAP : SFX_BACK);
  uint32_t t0 = millis();
  while ((xzButtonDown(1) || xzButtonDown(2)) && millis() - t0 < 5000) delay(10);
  delay(80);
  xzButtonsFlush();
  return reset;
}

bool xzFactoryResetMenu(Arduino_Canvas *g, XzTouch &t) {
  sfxPlay(SFX_DENY);
  draw(g);
  // wait until both combo buttons are released, so VOL+ is not read as "reset"
  uint32_t t0 = millis();
  while ((xzButtonDown(1) || xzButtonDown(2)) && millis() - t0 < 5000) delay(10);
  delay(80);
  xzButtonsFlush();
  bool was = true;   // ignore a finger already on the glass
  t0 = millis();
  while (millis() - t0 < 20000) {
    if (xzButtonDown(1)) return answer(true);
    if (xzButtonDown(2)) return answer(false);
    int16_t x, y;
    bool down = t.getPoint(&x, &y, 1) > 0;
    if (down && !was && y >= BY && y < BY + BH) {
      if (x >= RX0 && x < RX0 + BW) return answer(true);
      if (x >= CX0 && x < CX0 + BW) return answer(false);
    }
    was = down;
    delay(20);
  }
  return false;
}
