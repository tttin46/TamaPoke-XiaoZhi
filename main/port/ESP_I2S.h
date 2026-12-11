// Bản thu gọn của thư viện ESP_I2S (Arduino) mà audio.cpp dùng: chỉ phát (TX)
// chuẩn I2S Philips qua driver i2s_std của ESP-IDF. Thay cho thư viện thật để
// khỏi kéo theo bộ giải mã MP3 (libhelix) và để chạy được khi bật
// "selective compilation" của Arduino.
#pragma once
#include <Arduino.h>
#include <driver/i2s_std.h>

typedef enum { I2S_MODE_STD = 0 } i2s_mode_t;

class I2SClass {
public:
  void setPins(int bclk, int ws, int dout, int din = -1, int mclk = -1) {
    _bclk = bclk; _ws = ws; _dout = dout; _din = din; _mclk = mclk;
  }

  bool begin(i2s_mode_t, uint32_t rate, i2s_data_bit_width_t bits,
             i2s_slot_mode_t slots, i2s_std_slot_mask_t mask = I2S_STD_SLOT_BOTH) {
    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    cc.auto_clear = true;   // hết dữ liệu thì phát im lặng, không lặp lại khung cũ
    if (i2s_new_channel(&cc, &_tx, nullptr) != ESP_OK) return false;
    i2s_std_config_t sc = {};
    sc.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate);
    sc.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(bits, slots);
    sc.slot_cfg.slot_mask = mask;
    sc.gpio_cfg.mclk = (gpio_num_t)_mclk;
    sc.gpio_cfg.bclk = (gpio_num_t)_bclk;
    sc.gpio_cfg.ws = (gpio_num_t)_ws;
    sc.gpio_cfg.dout = (gpio_num_t)_dout;
    sc.gpio_cfg.din = I2S_GPIO_UNUSED;   // mic ES7210 không dùng
    if (i2s_channel_init_std_mode(_tx, &sc) != ESP_OK) return false;
    return i2s_channel_enable(_tx) == ESP_OK;
  }

  size_t write(const uint8_t *buf, size_t len) {
    if (!_tx) return 0;
    size_t done = 0;
    i2s_channel_write(_tx, buf, len, &done, portMAX_DELAY);
    return done;
  }

private:
  i2s_chan_handle_t _tx = nullptr;
  int _bclk = -1, _ws = -1, _dout = -1, _din = -1, _mclk = -1;
};
