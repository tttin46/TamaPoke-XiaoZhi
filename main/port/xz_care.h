// [xiaozhi] Care calls: status sounds and LED that tell you what the Pokemon
// needs, timed from the game's own decay rates. See xz_care.cpp.
#pragma once
#include <stdint.h>

void xzCareBegin();                                   // reads the setting
void xzCareTick(uint32_t now, bool screenOff, bool busy);
bool xzCareCalls();                                   // the settings switch
void xzCareSetCalls(bool on);
