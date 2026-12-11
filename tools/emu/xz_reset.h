#pragma once
// [xiaozhi] host stand-in for port/xz_reset.h: no buttons, never opens.
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"
bool xzResetComboFired();
bool xzButtonDown(int i);
inline void xzButtonsFlush() {}
inline bool xzFactoryResetMenu(Arduino_Canvas *, XzTouch &) { return false; }
