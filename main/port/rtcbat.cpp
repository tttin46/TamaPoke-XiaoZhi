// rtcbat cho board Xiaozhi 3st: thay PCF85063 (RTC) và AXP2101 (PMU) của bản gốc.
//
// - Đồng hồ: board không có chip RTC. Dùng đồng hồ hệ thống của ESP32-S3 (vẫn
//   chạy qua deep sleep và reset mềm) và lưu giờ vào NVS mỗi 10 phút. Sau khi
//   mất điện hẳn, giờ được khôi phục từ lần lưu cuối; người chơi chỉnh lại giờ
//   trong màn cài đặt của game như bình thường.
// - Pin: đọc ADC GPIO17 với bảng tra của firmware Xiaozhi; GPIO47 mức thấp = sạc.
// - Nút: BOOT (GPIO0) bấm ngắn = bật/tắt màn (thay nút PWR). VOL+/VOL- chỉnh
//   âm lượng 0..10 của game.

#include "rtcbat.h"
#include "pin_config.h"
#include "audio.h"
#include <Arduino.h>
#include "Arduino_GFX_Library.h"
#include <Preferences.h>
#include <sys/time.h>
#include <time.h>

#define EPOCH_MIN 1735689600UL   // 2025-01-01: nhỏ hơn mốc này là giờ chưa hợp lệ
#define SAVE_EVERY_S 600

static uint32_t gLastSaved = 0;

static void saveEpoch(uint32_t e) {
  Preferences p;
  p.begin("xzclk", false);
  p.putUInt("ep", e);
  p.end();
  gLastSaved = e;
}

bool rtcBegin() {
  time_t now = time(nullptr);
  if ((uint32_t)now < EPOCH_MIN) {
    Preferences p;
    p.begin("xzclk", true);
    uint32_t e = p.getUInt("ep", 0);
    p.end();
    if (e >= EPOCH_MIN) {
      struct timeval tv = {(time_t)e, 0};
      settimeofday(&tv, nullptr);
      Serial.println("RTC: mat dien, khoi phuc gio tu NVS");
    }
  }
  gLastSaved = (uint32_t)time(nullptr);
  return true;
}

uint32_t rtcEpoch() {
  uint32_t e = (uint32_t)time(nullptr);
  if (e < EPOCH_MIN) return 0;
  if (e - gLastSaved >= SAVE_EVERY_S) saveEpoch(e);
  return e;
}

void rtcSetEpoch(uint32_t e) {
  struct timeval tv = {(time_t)e, 0};
  settimeofday(&tv, nullptr);
  saveEpoch(e);
}

// ---------------- pin ----------------

static bool gBatOk = false;

bool batBegin() {
  pinMode(CHG_PIN, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
  gBatOk = true;
  return true;
}

void pmuEnablePanel() {}   // màn LCD không cần bật nguồn riêng

static uint32_t powerCacheT = 0;
static int cachedPct = -1;
static bool cachedCharging = false;

static int adcToPercent(int adc) {
  static const struct { uint16_t adc; uint8_t pct; } lv[] = {
    {1985, 0}, {2048, 20}, {2172, 40}, {2296, 60}, {2420, 80}, {2544, 100}};
  if (adc < lv[0].adc) return 0;
  if (adc >= lv[5].adc) return 100;
  for (int i = 0; i < 5; i++)
    if (adc < lv[i + 1].adc)
      return lv[i].pct + (adc - lv[i].adc) * (lv[i + 1].pct - lv[i].pct) / (lv[i + 1].adc - lv[i].adc);
  return 100;
}

static void refreshPower() {
  uint32_t now = millis();
  if (powerCacheT && now - powerCacheT < 2000) return;
  powerCacheT = now ? now : 1;
  if (!gBatOk) return;
  cachedCharging = digitalRead(CHG_PIN) == LOW;
  // ADC2 có thể bận khi Wi-Fi (ESP-NOW) đang chạy: giữ giá trị cũ nếu đọc lỗi
  int sum = 0, n = 0;
  for (int i = 0; i < 4; i++) {
    int v = analogRead(BAT_ADC_PIN);
    if (v > 0) { sum += v; n++; }
  }
  if (n == 0) return;
  int pct = adcToPercent(sum / n);
  // lọc nhẹ để số % không nhảy
  cachedPct = (cachedPct < 0) ? pct : (cachedPct * 3 + pct) / 4;
}

int batPercent() { refreshPower(); return cachedPct; }
bool batCharging() { refreshPower(); return cachedCharging; }
// Board chỉ báo "đang sạc"; khi đầy pin vẫn cắm USB thì không phân biệt được.
bool usbPresent() { refreshPower(); return cachedCharging; }

// ---------------- nút ----------------

static volatile bool gBootClick = false;
static volatile int8_t gVolDelta = 0;
static volatile bool gResetCombo = false;
static volatile bool gBtnDown[3] = {false, false, false};

// VOL+ và VOL- tác dụng lúc NHẢ nút, để giữ cả hai (tổ hợp Factory reset) không
// làm đổi âm lượng. BOOT tác dụng ngay lúc bấm (giữ lâu BOOT là mạch tắt nguồn).
#define COMBO_MS 1500

static void buttonTask(void *) {
  const uint8_t pins[3] = {BTN_BOOT, BTN_VOL_UP, BTN_VOL_DOWN};
  bool stable[3] = {false, false, false};
  uint8_t cnt[3] = {0, 0, 0};
  bool comboUsed = false;      // tổ hợp đã dính vào lần bấm này: nhả ra không làm gì
  uint32_t bothSince = 0;
  for (;;) {
    for (int i = 0; i < 3; i++) {
      bool down = digitalRead(pins[i]) == LOW;
      if (down != stable[i]) {
        if (++cnt[i] >= 3) {           // ổn định 30 ms
          stable[i] = down;
          gBtnDown[i] = down;
          cnt[i] = 0;
          Serial.printf("btn gpio%d %s\n", pins[i], down ? "down" : "up");
          if (i == 0 && down) gBootClick = true;
          if (!down && (i == 1 || i == 2)) {
            if (!comboUsed) gVolDelta = gVolDelta + (i == 1 ? 1 : -1);
            if (!stable[1] && !stable[2]) comboUsed = false;   // cả hai đã nhả
          }
        }
      } else {
        cnt[i] = 0;
      }
    }
    if (stable[1] && stable[2]) {
      comboUsed = true;
      uint32_t now = millis();
      if (!bothSince) bothSince = now ? now : 1;
      else if (now - bothSince >= COMBO_MS && bothSince != 0xFFFFFFFF) {
        gResetCombo = true;
        bothSince = 0xFFFFFFFF;        // một lần cho mỗi lần giữ
      }
    } else {
      bothSince = 0;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

bool xzResetComboFired() {
  if (!gResetCombo) return false;
  gResetCombo = false;
  return true;
}
void xzButtonsFlush() { gVolDelta = 0; gBootClick = false; }
bool xzButtonDown(int i) { return i >= 0 && i < 3 && gBtnDown[i]; }

// thông báo âm lượng trên màn (không phụ thuộc loa: thấy được nút có ăn không)
static uint32_t gToastUntil = 0;
static uint8_t gToastVol = 0;
static void volOverlay(Arduino_Canvas *g) {
  if (!gToastUntil || millis() > gToastUntil) { gToastUntil = 0; return; }
  const int x = 113, y = 196, w = 240, h = 74;
  g->fillRoundRect(x, y, w, h, 14, 0xFFFF);
  g->drawRoundRect(x, y, w, h, 14, 0x0000);
  g->setTextSize(3);
  g->setTextColor(0x0000);
  char b[12];
  snprintf(b, sizeof(b), "VOL %u", gToastVol);
  g->setCursor(233 - (int)strlen(b) * 9, y + 10);
  g->print(b);
  for (int i = 0; i < 10; i++)
    g->fillRect(x + 20 + i * 20, y + 46, 16, 16, i < gToastVol ? 0x2E8B : 0xC618);
}

void pwrSetup() {
  Arduino_Canvas::overlay = volOverlay;
  pinMode(BTN_BOOT, INPUT_PULLUP);
  pinMode(BTN_VOL_UP, INPUT_PULLUP);
  pinMode(BTN_VOL_DOWN, INPUT_PULLUP);
  xTaskCreatePinnedToCore(buttonTask, "buttons", 2048, nullptr, 2, nullptr, 0);
}

bool pwrShortPressed() {
  // âm lượng xử lý ở đây vì hàm này được game gọi đều đặn từ loop()
  int8_t d = gVolDelta;
  if (d) {
    gVolDelta = 0;
    int v = (int)audioVolume() + d;
    v = v < 0 ? 0 : v > 10 ? 10 : v;
    audioSetVolume((uint8_t)v);
    sfxPlay(SFX_TAP);
    gToastVol = (uint8_t)v;
    gToastUntil = millis() + 1500;
    Serial.printf("volume %d\n", v);
  }
  if (gBootClick) { gBootClick = false; return true; }
  return false;
}
