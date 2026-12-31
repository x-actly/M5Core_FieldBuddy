#include "device_clock.h"

#include <M5Unified.h>
#include <sys/time.h>

namespace {

constexpr time_t MIN_VALID = 1767225600; // 2026-01-01
constexpr time_t MAX_VALID = 4102444800; // 2100-01-01

bool plausible(time_t t) {
    return t >= MIN_VALID && t < MAX_VALID;
}

void setSystemTime(time_t t) {
    const timeval tv = {t, 0};
    settimeofday(&tv, nullptr);
}

} // namespace

void DeviceClock::begin() {
    setSystemTime(0); // Drop whatever was there: only a trusted RTC value counts
    m5::rtc_datetime_t dt;
    if (!M5.Rtc.isEnabled() || M5.Rtc.getVoltLow() || !M5.Rtc.getDateTime(&dt)) {
        return; // No RTC, or it lost power since it was last set
    }
    tm t = {};
    t.tm_year = dt.date.year - 1900;
    t.tm_mon  = dt.date.month - 1;
    t.tm_mday = dt.date.date;
    t.tm_hour = dt.time.hours;
    t.tm_min  = dt.time.minutes;
    t.tm_sec  = dt.time.seconds;
    const time_t local = mktime(&t);
    if (plausible(local)) {
        setSystemTime(local);
    }
}

bool DeviceClock::setLocal(time_t localEpoch) {
    if (!plausible(localEpoch)) {
        return false;
    }
    setSystemTime(localEpoch);
    if (M5.Rtc.isEnabled()) {
        tm t;
        gmtime_r(&localEpoch, &t);
        M5.Rtc.setDateTime(&t);
    }
    return true;
}

bool DeviceClock::isValid() {
    return plausible(time(nullptr));
}

bool DeviceClock::formatDate(char* out, size_t outSize) {
    if (!out || outSize == 0) {
        return false;
    }
    out[0] = '\0';
    const time_t now = time(nullptr);
    if (!plausible(now)) {
        return false;
    }
    tm t;
    gmtime_r(&now, &t);
    return strftime(out, outSize, "%Y-%m-%d", &t) > 0;
}
