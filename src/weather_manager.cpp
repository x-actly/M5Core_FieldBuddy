#include "weather_manager.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

constexpr uint32_t AUTO_REFRESH_MS    = 20UL * 60UL * 1000UL; // 20 minutes
constexpr uint32_t RETRY_AFTER_ERR_MS = 2UL * 60UL * 1000UL;  // 2 minutes on failure
constexpr uint32_t MIN_MANUAL_GAP_MS  = 5000UL;

SemaphoreHandle_t weatherMutex = nullptr;

void ensureMutex() {
    if (!weatherMutex) {
        weatherMutex = xSemaphoreCreateMutex();
    }
}

// Lightweight JSON helpers (zero external dependencies)
const char* findJsonKey(const char* json, const char* key, const char* endLimit = nullptr) {
    if (!json || !key) return nullptr;
    char pat[48];
    snprintf(pat, sizeof(pat), "\"%s\":", key);
    const char* p = strstr(json, pat);
    if (!p) return nullptr;
    if (endLimit && p >= endLimit) return nullptr;
    p += strlen(pat);
    while (*p == ' ' || *p == '\t') p++;
    return p;
}

bool parseJsonFloat(const char* json, const char* key, float* out, const char* endLimit = nullptr) {
    const char* p = findJsonKey(json, key, endLimit);
    if (!p || !out) return false;
    char* endPtr = nullptr;
    float v = strtof(p, &endPtr);
    if (endPtr == p) return false;
    *out = v;
    return true;
}

// "Thu, 31 Dec 2026 06:55:58 GMT" -> UTC epoch, 0 if malformed
time_t parseHttpDate(const char* s) {
    char mon[4] = "";
    tm t = {};
    if (!s || sscanf(s, "%*3s, %d %3s %d %d:%d:%d", &t.tm_mday, mon, &t.tm_year,
                     &t.tm_hour, &t.tm_min, &t.tm_sec) != 6) {
        return 0;
    }
    static constexpr const char* MONTHS = "JanFebMarAprMayJunJulAugSepOctNovDec";
    const char* m = strstr(MONTHS, mon);
    if (!m || (m - MONTHS) % 3 != 0) {
        return 0;
    }
    t.tm_mon = static_cast<int>(m - MONTHS) / 3;
    t.tm_year -= 1900;
    return mktime(&t); // no TZ configured: mktime works in UTC
}

bool parseJsonInt(const char* json, const char* key, int* out, const char* endLimit = nullptr) {
    const char* p = findJsonKey(json, key, endLimit);
    if (!p || !out) return false;
    char* endPtr = nullptr;
    long v = strtol(p, &endPtr, 10);
    if (endPtr == p) return false;
    *out = static_cast<int>(v);
    return true;
}

bool parseJsonString(const char* json, const char* key, char* out, size_t outSize, const char* endLimit = nullptr) {
    if (!out || outSize == 0) return false;
    out[0] = '\0';
    const char* p = findJsonKey(json, key, endLimit);
    if (!p || *p != '"') return false;
    p++;
    size_t n = 0;
    while (*p && *p != '"' && (!endLimit || p < endLimit)) {
        if (*p == '\\' && p[1]) {
            p++;
        }
        if (n + 1 < outSize) {
            out[n++] = *p;
        }
        p++;
    }
    out[n] = '\0';
    return n > 0;
}

int parseFloatArray(const char* json, const char* key, float* outArr, int maxCount, const char* endLimit = nullptr) {
    const char* p = findJsonKey(json, key, endLimit);
    if (!p || *p != '[') return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < maxCount && (!endLimit || p < endLimit)) {
        while (*p == ' ' || *p == ',' || *p == '\t') p++;
        if (*p == ']' || !*p) break;
        char* endPtr = nullptr;
        float v = strtof(p, &endPtr);
        if (endPtr == p) {
            // Skip null/invalid token
            while (*p && *p != ',' && *p != ']') p++;
            outArr[count++] = 0.0f;
        } else {
            outArr[count++] = v;
            p = endPtr;
        }
    }
    return count;
}

int parseStringArray(const char* json, const char* key, char outArr[][20], int maxCount, const char* endLimit = nullptr) {
    const char* p = findJsonKey(json, key, endLimit);
    if (!p || *p != '[') return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < maxCount && (!endLimit || p < endLimit)) {
        while (*p && *p != '"' && *p != ']') p++;
        if (*p != '"') break;
        p++;
        int n = 0;
        while (*p && *p != '"') {
            if (n < 19) outArr[count][n++] = *p;
            p++;
        }
        outArr[count][n] = '\0';
        if (*p == '"') p++;
        count++;
    }
    return count;
}

String urlEncode(const char* s) {
    String out;
    if (!s) return out;
    while (*s) {
        const unsigned char c = static_cast<unsigned char>(*s++);
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else if (c == ' ') {
            out += "%20";
        } else {
            char buf[4];
            snprintf(buf, sizeof(buf), "%%%02X", c);
            out += buf;
        }
    }
    return out;
}

void appendJsonEscaped(String& dst, const char* s) {
    if (!s) return;
    while (*s) {
        char c = *s++;
        if (c == '"' || c == '\\') dst += '\\';
        if (static_cast<unsigned char>(c) >= 0x20) dst += c;
    }
}

bool isRainWmo(uint8_t wmo) {
    return (wmo >= 51 && wmo <= 67) || (wmo >= 80 && wmo <= 82);
}

bool isSnowWmo(uint8_t wmo) {
    return (wmo >= 71 && wmo <= 77) || (wmo >= 85 && wmo <= 86);
}

bool isStormWmo(uint8_t wmo) {
    return (wmo >= 95);
}

} // namespace

void WeatherManager::setLocation(const char* name, float lat, float lon) {
    ensureMutex();
    if (xSemaphoreTake(weatherMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        snprintf(_locName, sizeof(_locName), "%s", (name && name[0]) ? name : "Spot");
        _lat = lat;
        _lon = lon;
        _hasLocation = true;
        _data.hasError = false;
        _data.errorMsg[0] = '\0';
        xSemaphoreGive(weatherMutex);
    }
    _refreshRequested = true;
}

void WeatherManager::clearLocation() {
    ensureMutex();
    if (xSemaphoreTake(weatherMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        _hasLocation = false;
        _locName[0] = '\0';
        _lat = 0.0f;
        _lon = 0.0f;
        _data = WeatherData{};
        xSemaphoreGive(weatherMutex);
    }
}

bool WeatherManager::requestRefresh() {
    if (!_hasLocation) {
        return false;
    }
    _refreshRequested = true;
    return true;
}

WeatherData WeatherManager::getSnapshot() const {
    ensureMutex();
    WeatherData copy;
    if (xSemaphoreTake(weatherMutex, pdMS_TO_TICKS(30)) == pdTRUE) {
        copy = _data;
        copy.fetching = _taskRunning;
        xSemaphoreGive(weatherMutex);
    }
    return copy;
}

uint8_t WeatherManager::windDirToIndex(uint16_t deg) {
    return static_cast<uint8_t>((((deg + 22u) % 360u) / 45u) & 7u);
}

const char* WeatherManager::windDirToCompass(uint16_t deg) {
    static constexpr const char* DIRS[8] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
    return DIRS[windDirToIndex(deg)];
}

WeatherEffect WeatherManager::classifyEffect(uint8_t wmoCode, bool isDay,
                                             float windKmh, float gustKmh) {
    if (isStormWmo(wmoCode)) return WeatherEffect::STORM;
    if (isSnowWmo(wmoCode))  return WeatherEffect::SNOW;
    if (isRainWmo(wmoCode))  return WeatherEffect::RAIN;
    if (windKmh >= 26.0f || gustKmh >= 40.0f) return WeatherEffect::WINDY;
    if (wmoCode == 0 && isDay) return WeatherEffect::SUNNY;
    return WeatherEffect::NONE;
}

FpvFlightRating WeatherManager::classifyFlightRating(uint8_t wmoCode, float precipMm,
                                                     float windKmh, float gustKmh,
                                                     uint8_t rainProbPct) {
    if (isStormWmo(wmoCode) || isRainWmo(wmoCode) || isSnowWmo(wmoCode) ||
        precipMm >= 0.3f || windKmh >= 35.0f || gustKmh >= 50.0f) {
        return FpvFlightRating::WARN;
    }
    if (wmoCode == 45 || wmoCode == 48 ||
        windKmh >= 22.0f || gustKmh >= 34.0f || rainProbPct >= 50) {
        return FpvFlightRating::CAUTION;
    }
    return FpvFlightRating::GOOD;
}

void WeatherManager::poll(uint32_t nowMs, bool internetAvailable, bool busyWithRadioOrTransfer) {
    if (!_hasLocation || !internetAvailable || busyWithRadioOrTransfer || _taskRunning) {
        return;
    }

    bool shouldFetch = false;
    if (_refreshRequested) {
        if (_lastAttemptMs == 0 || (nowMs - _lastAttemptMs >= MIN_MANUAL_GAP_MS)) {
            shouldFetch = true;
        }
    } else if (!_data.valid) {
        if (_lastAttemptMs == 0 || (nowMs - _lastAttemptMs >= RETRY_AFTER_ERR_MS)) {
            shouldFetch = true;
        }
    } else if (nowMs - _data.updatedAtMs >= AUTO_REFRESH_MS &&
               nowMs - _lastAttemptMs >= RETRY_AFTER_ERR_MS) {
        // Stale data: respect the retry gap too, or failed fetches would loop back-to-back
        shouldFetch = true;
    }

    if (!shouldFetch) {
        return;
    }

    ensureMutex();
    _refreshRequested = false;
    _lastAttemptMs = nowMs;
    _taskRunning = true;

    BaseType_t ok = xTaskCreatePinnedToCore(
        fetchTaskEntry,
        "fb_weather",
        8192,
        this,
        1,
        nullptr,
        0
    );
    if (ok != pdPASS) {
        _taskRunning = false;
    }
}

bool WeatherManager::takeLocalTime(time_t* out) {
    if (!out || _localTime == 0 || xSemaphoreTake(weatherMutex, 0) != pdTRUE) {
        return false;
    }
    *out = _localTime + static_cast<time_t>((millis() - _localTimeAtMs) / 1000UL);
    _localTime = 0;
    xSemaphoreGive(weatherMutex);
    return true;
}

void WeatherManager::fetchTaskEntry(void* arg) {
    auto* self = static_cast<WeatherManager*>(arg);
    if (self) {
        self->runFetchJob();
    }
    vTaskDelete(nullptr);
}

void WeatherManager::runFetchJob() {
    float lat = 0.0f;
    float lon = 0.0f;
    if (xSemaphoreTake(weatherMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        lat = _lat;
        lon = _lon;
        xSemaphoreGive(weatherMutex);
    }

    char url[320];
    snprintf(
        url,
        sizeof(url),
        "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
        "&current=temperature_2m,relative_humidity_2m,precipitation,weather_code,"
        "wind_speed_10m,wind_gusts_10m,wind_direction_10m,is_day"
        "&hourly=temperature_2m,precipitation_probability,weather_code,wind_speed_10m"
        "&forecast_hours=5&timezone=auto",
        static_cast<double>(lat),
        static_cast<double>(lon)
    );

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(7000);

    HTTPClient http;
    http.setTimeout(7000);
    http.setReuse(false);

    WeatherData fresh;
    bool ok = false;
    time_t localTime = 0;
    uint32_t localTimeAtMs = 0;
    char err[48] = "";

    if (http.begin(client, url)) {
        const char* wantedHeaders[] = {"Date"};
        http.collectHeaders(wantedHeaders, 1);
        const int code = http.GET();
        if (code == 200) {
            localTimeAtMs = millis();
            String body = http.getString();
            const char* raw = body.c_str();

            // Server time (UTC) + offset of the flying spot = local time for the device clock
            int utcOffset = 0;
            const time_t utc = parseHttpDate(http.header("Date").c_str());
            if (utc > 0 && parseJsonInt(raw, "utc_offset_seconds", &utcOffset)) {
                localTime = utc + utcOffset;
            }

            const char* curObj = strstr(raw, "\"current\":{");
            const char* curEnd = curObj ? strchr(curObj, '}') : nullptr;
            if (curObj && curEnd) {
                float tempC = 0.0f, precip = 0.0f, wind = 0.0f, gust = 0.0f;
                int hum = 0, wmo = 0, wdir = 0, isDay = 1;

                bool gotT = parseJsonFloat(curObj, "temperature_2m", &tempC, curEnd);
                parseJsonInt(curObj, "relative_humidity_2m", &hum, curEnd);
                parseJsonFloat(curObj, "precipitation", &precip, curEnd);
                parseJsonInt(curObj, "weather_code", &wmo, curEnd);
                parseJsonFloat(curObj, "wind_speed_10m", &wind, curEnd);
                parseJsonFloat(curObj, "wind_gusts_10m", &gust, curEnd);
                parseJsonInt(curObj, "wind_direction_10m", &wdir, curEnd);
                parseJsonInt(curObj, "is_day", &isDay, curEnd);

                if (gotT) {
                    fresh.valid = true;
                    fresh.tempC = tempC;
                    fresh.humidityPct = static_cast<uint8_t>(hum < 0 ? 0 : (hum > 100 ? 100 : hum));
                    fresh.precipMm = precip < 0.0f ? 0.0f : precip;
                    fresh.wmoCode = static_cast<uint8_t>(wmo < 0 ? 0 : (wmo > 99 ? 99 : wmo));
                    fresh.windKmh = wind < 0.0f ? 0.0f : wind;
                    fresh.gustKmh = gust < 0.0f ? 0.0f : gust;
                    fresh.windDirDeg = static_cast<uint16_t>((wdir % 360 + 360) % 360);
                    fresh.isDay = (isDay != 0);
                    ok = true;
                }
            }

            // Parse hourly forecast slots (indices 1..4 = next 4 hours)
            const char* hrObj = strstr(raw, "\"hourly\":{");
            const char* hrEnd = hrObj ? strchr(hrObj, '}') : nullptr;
            if (ok && hrObj && hrEnd) {
                char times[5][20] = {};
                float hTemp[5] = {};
                float hRain[5] = {};
                float hWmo[5] = {};
                float hWind[5] = {};

                const int nTime = parseStringArray(hrObj, "time", times, 5, hrEnd);
                const int nTemp = parseFloatArray(hrObj, "temperature_2m", hTemp, 5, hrEnd);
                const int nRain = parseFloatArray(hrObj, "precipitation_probability", hRain, 5, hrEnd);
                const int nWmo  = parseFloatArray(hrObj, "weather_code", hWmo, 5, hrEnd);
                const int nWind = parseFloatArray(hrObj, "wind_speed_10m", hWind, 5, hrEnd);

                if (nRain >= 1) {
                    int rp0 = static_cast<int>(roundf(hRain[0]));
                    fresh.nextHourRainProb = static_cast<uint8_t>(rp0 < 0 ? 0 : (rp0 > 100 ? 100 : rp0));
                }

                uint8_t slots = 0;
                for (int i = 1; i < 5 && slots < 4; ++i) {
                    if (i >= nTime || i >= nTemp) break;
                    // Extract "HH" from "YYYY-MM-DDTHH:MM"
                    const char* tPtr = strchr(times[i], 'T');
                    if (tPtr && tPtr[1] && tPtr[2]) {
                        snprintf(fresh.hourly[slots].label, sizeof(fresh.hourly[slots].label),
                                 "%c%ch", tPtr[1], tPtr[2]);
                    } else {
                        snprintf(fresh.hourly[slots].label, sizeof(fresh.hourly[slots].label),
                                 "+%dh", i);
                    }
                    fresh.hourly[slots].tempC = hTemp[i];
                    int rp = (i < nRain) ? static_cast<int>(roundf(hRain[i])) : 0;
                    fresh.hourly[slots].rainProbPct = static_cast<uint8_t>(rp < 0 ? 0 : (rp > 100 ? 100 : rp));
                    int hw = (i < nWmo) ? static_cast<int>(roundf(hWmo[i])) : 0;
                    fresh.hourly[slots].wmoCode = static_cast<uint8_t>(hw < 0 ? 0 : (hw > 99 ? 99 : hw));
                    fresh.hourly[slots].windKmh = (i < nWind && hWind[i] > 0.0f) ? hWind[i] : 0.0f;
                    slots++;
                }
                fresh.hourlyCount = slots;
            }

            if (ok) {
                fresh.rating = classifyFlightRating(fresh.wmoCode, fresh.precipMm,
                                                    fresh.windKmh, fresh.gustKmh,
                                                    fresh.nextHourRainProb);
                fresh.effect = classifyEffect(fresh.wmoCode, fresh.isDay,
                                              fresh.windKmh, fresh.gustKmh);
                fresh.updatedAtMs = millis();
            } else {
                snprintf(err, sizeof(err), "Parse-Fehler");
            }
        } else {
            snprintf(err, sizeof(err), "HTTP %d", code);
        }
        http.end();
    } else {
        snprintf(err, sizeof(err), "Verbindung fehlgeschlagen");
    }

    if (xSemaphoreTake(weatherMutex, pdMS_TO_TICKS(150)) == pdTRUE) {
        if (localTime > 0) {
            _localTime = localTime;
            _localTimeAtMs = localTimeAtMs;
        }
        if (ok) {
            _data = fresh;
        } else {
            _data.hasError = true;
            snprintf(_data.errorMsg, sizeof(_data.errorMsg), "%s", err);
        }
        xSemaphoreGive(weatherMutex);
    }

    _taskRunning = false;
}

void WeatherManager::searchLocationJson(const char* query, char* outJson, size_t outSize) {
    if (!outJson || outSize < 4) return;
    snprintf(outJson, outSize, "[]");
    if (!query || !query[0]) return;

    String url = "https://geocoding-api.open-meteo.com/v1/search?name=";
    url += urlEncode(query);
    url += "&count=5&language=de&format=json";

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(6000);

    HTTPClient http;
    http.setTimeout(6000);
    http.setReuse(false);

    if (!http.begin(client, url)) {
        return;
    }

    const int code = http.GET();
    if (code != 200) {
        http.end();
        return;
    }

    String body = http.getString();
    http.end();

    const char* raw = body.c_str();
    const char* arr = strstr(raw, "\"results\":[");
    if (!arr) return;
    arr += 11;

    String out;
    out.reserve(512);
    out += "[";
    int count = 0;

    const char* p = arr;
    while (*p && count < 5) {
        const char* objStart = strchr(p, '{');
        if (!objStart) break;
        const char* objEnd = strchr(objStart, '}');
        if (!objEnd) break;

        char name[36] = "";
        char admin[32] = "";
        char country[16] = "";
        float lat = 0.0f, lon = 0.0f;

        bool hasName = parseJsonString(objStart, "name", name, sizeof(name), objEnd);
        bool hasLat  = parseJsonFloat(objStart, "latitude", &lat, objEnd);
        bool hasLon  = parseJsonFloat(objStart, "longitude", &lon, objEnd);
        parseJsonString(objStart, "admin1", admin, sizeof(admin), objEnd);
        parseJsonString(objStart, "country_code", country, sizeof(country), objEnd);

        if (hasName && hasLat && hasLon) {
            if (count > 0) out += ",";
            out += "{\"name\":\"";
            appendJsonEscaped(out, name);
            out += "\",\"admin\":\"";
            appendJsonEscaped(out, admin);
            out += "\",\"country\":\"";
            appendJsonEscaped(out, country);
            out += "\",\"lat\":";
            char num[32];
            snprintf(num, sizeof(num), "%.5f,\"lon\":%.5f}", static_cast<double>(lat), static_cast<double>(lon));
            out += num;
            count++;
        }
        p = objEnd + 1;
    }
    out += "]";
    snprintf(outJson, outSize, "%s", out.c_str());
}
