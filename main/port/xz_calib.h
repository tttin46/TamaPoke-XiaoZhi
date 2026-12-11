#pragma once
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"

// Nạp hiệu chỉnh cảm ứng từ NVS. Chạy màn hiệu chỉnh 4 điểm nếu chưa có,
// hoặc nếu giữ nút VOL- lúc khởi động. Gọi sau gfx->begin() và touch.begin().
void xzTouchSetup(Arduino_Canvas *gfx, XzTouch &touch);
// Chạy lại màn hiệu chỉnh (lệnh serial TOUCHCAL).
bool xzTouchCalibrate(Arduino_Canvas *gfx, XzTouch &touch);
