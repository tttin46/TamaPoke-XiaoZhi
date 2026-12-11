#pragma once
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"
inline void xzTouchSetup(Arduino_Canvas *, XzTouch &) {}
inline bool xzTouchCalibrate(Arduino_Canvas *, XzTouch &) { return true; }
