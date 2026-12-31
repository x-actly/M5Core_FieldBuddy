#pragma once

#include <stddef.h>
#include <stdint.h>
#include <time.h>

enum class FpvFlightRating : uint8_t {
    UNKNOWN = 0,
    GOOD    = 1, // Dry, calm wind -> great to fly
    CAUTION = 2, // Windy / gusts / fog / high rain chance
    WARN    = 3, // Rain / snow / thunderstorm / high winds
};

enum class WeatherEffect : uint8_t {
    NONE   = 0,
    SUNNY  = 1, // Clear sunny day -> cool sunglasses
    RAIN   = 2, // Rain -> falling raindrops
    STORM  = 3, // Thunderstorm -> rain + occasional flash
    SNOW   = 4, // Snow -> drifting snowflakes
    WINDY  = 5, // Strong wind/gusts -> rushing wind streaks
};

struct WeatherHourSlot {
    char label[8] = "--h";
    float tempC = 0.0f;
    uint8_t rainProbPct = 0;
    uint8_t wmoCode = 0;
    float windKmh = 0.0f;
};

struct WeatherData {
    bool valid = false;
    bool fetching = false;
    bool hasError = false;
    char errorMsg[48] = "";

    float tempC = 0.0f;
    uint8_t humidityPct = 0;
    float precipMm = 0.0f;
    uint8_t wmoCode = 0;
    float windKmh = 0.0f;
    float gustKmh = 0.0f;
    uint16_t windDirDeg = 0;
    bool isDay = true;

    uint8_t nextHourRainProb = 0;
    WeatherHourSlot hourly[4];
    uint8_t hourlyCount = 0;

    FpvFlightRating rating = FpvFlightRating::UNKNOWN;
    WeatherEffect effect = WeatherEffect::NONE;
    uint32_t updatedAtMs = 0;
};

class WeatherManager {
public:
    WeatherManager() = default;

    void setLocation(const char* name, float lat, float lon);
    void clearLocation();
    bool hasLocation() const { return _hasLocation; }
    const char* getLocationName() const { return _locName; }
    float getLat() const { return _lat; }
    float getLon() const { return _lon; }

    // Non-blocking check in main loop: triggers async background fetch when due
    void poll(uint32_t nowMs, bool internetAvailable, bool busyWithRadioOrTransfer);

    // Queue an immediate async refresh (e.g. from touchscreen or Web-UI)
    bool requestRefresh();

    // Thread-safe snapshot copy of latest weather data
    WeatherData getSnapshot() const;

    // One-shot: local time at the flying spot, taken from the last weather response
    bool takeLocalTime(time_t* out);

    // Synchronous geocoding helper for Web-UI city search (returns JSON array string)
    // Format: [{"name":"Berlin","admin":"Berlin","country":"DE","lat":52.52,"lon":13.40}, ...]
    static void searchLocationJson(const char* query, char* outJson, size_t outSize);

    static uint8_t windDirToIndex(uint16_t deg); // 0 = N, 1 = NE ... 7 = NW
    static const char* windDirToCompass(uint16_t deg); // German, used by the web UI
    static WeatherEffect classifyEffect(uint8_t wmoCode, bool isDay, float windKmh, float gustKmh);
    static FpvFlightRating classifyFlightRating(uint8_t wmoCode, float precipMm,
                                                float windKmh, float gustKmh,
                                                uint8_t rainProbPct);

private:
    static void fetchTaskEntry(void* arg);
    void runFetchJob();

    bool _hasLocation = false;
    char _locName[36] = "";
    float _lat = 0.0f;
    float _lon = 0.0f;

    volatile bool _refreshRequested = false;
    volatile bool _taskRunning = false;
    uint32_t _lastAttemptMs = 0;

    WeatherData _data;
    time_t _localTime = 0; // 0 = nothing new
    uint32_t _localTimeAtMs = 0;
};
