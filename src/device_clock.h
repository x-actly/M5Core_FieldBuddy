#pragma once

#include <stddef.h>
#include <time.h>

// Local wall clock for file names and SD timestamps.
// The CoreS3's battery-backed RTC keeps it across restarts. It is set from the browser
// (Web-UI) or from the weather response, so no extra time server is needed.
// The system time is kept in LOCAL time (no TZ configured).
// Use from the main loop task only: the RTC shares the internal I2C bus.
namespace DeviceClock {

void begin();
bool setLocal(time_t localEpoch); // false if the value is implausible
bool isValid();
bool formatDate(char* out, size_t outSize); // "2026-12-31", false (and "") if the time is unknown

} // namespace DeviceClock
