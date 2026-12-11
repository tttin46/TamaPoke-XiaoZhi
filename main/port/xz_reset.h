#pragma once
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"

// [xiaozhi] Factory reset: hold VOL+ and VOL- together for 1.5 s while the game runs.
bool xzResetComboFired();        // port/rtcbat.cpp, true once per hold
bool xzButtonDown(int i);        // 0 BOOT, 1 VOL+, 2 VOL-
void xzButtonsFlush();           // drop pending volume / BOOT presses
// Confirmation screen. true = the player chose RESET (caller wipes and restarts).
bool xzFactoryResetMenu(Arduino_Canvas *gfx, XzTouch &touch);
