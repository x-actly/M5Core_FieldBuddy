#pragma once

#include <M5Unified.h>
#include <stdint.h>

class RobotEyes {
public:
    enum class WifiIndicator : uint8_t {
        OFF = 0,
        HOTSPOT,   // Purple animated Wi-Fi arcs above eyes
        STA_CONN,  // Green animated Wi-Fi arcs above eyes
        STA_WAIT,  // Amber animated Wi-Fi arcs above eyes
    };

    RobotEyes() = default;

    void reset(uint32_t nowMs);
    void render(M5Canvas& canvas, uint32_t nowMs, int32_t batteryPct,
                bool isCharging = false, bool sleeping = false,
                WifiIndicator wifiInd = WifiIndicator::OFF);

    // Expressive lifecycle animations (all adapt to battery level & charging state)
    void playBootWink(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                      uint8_t targetBrightness);
    void playSnoozeWake(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                        uint8_t fromBrightness, uint8_t toBrightness);
    void playShutdown(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                      uint8_t startBrightness);

private:
    enum class Mood : uint8_t {
        NORMAL = 0,
        HAPPY,
        CURIOUS,
    };

    enum class BatteryTier : uint8_t {
        NORMAL = 0,    // > 20%: ice-cyan, cheerful
        CHARGING_GRN,  // Charging (USB or Wireless): green, happy!
        GRUMPY_YEL,    // 10..20%: yellow, slightly angry
        ANGRY_RED,     // 6..9%: red, noticeably angrier
        SCARED_RED,    // 0..5%: red, scared / trembling
    };

    static BatteryTier classifyBattery(int32_t batteryPct, bool isCharging);
    void updateAnimation(uint32_t nowMs, BatteryTier tier);
    void scheduleNextGaze(uint32_t nowMs, BatteryTier tier);
    void scheduleNextBlink(uint32_t nowMs, BatteryTier tier);
    void drawEye(M5Canvas& canvas, int cx, int cy, int w, int h,
                 Mood mood, BatteryTier tier, bool isRight);
    void drawWifiWaves(M5Canvas& canvas, int cx, int cy,
                       WifiIndicator wifiInd, uint32_t nowMs);
    void drawSleepingEyes(M5Canvas& canvas, uint32_t nowMs, BatteryTier tier);

    // Current & target gaze offsets (pixels from center)
    float _gazeX = 0.0f;
    float _gazeY = 0.0f;
    float _targetX = 0.0f;
    float _targetY = 0.0f;

    // Blink animation state (1.0 = fully open, 0.06 = closed)
    float _openness = 1.0f;
    bool _blinking = false;
    bool _doubleBlinkPending = false;
    uint32_t _blinkStartMs = 0;
    uint32_t _nextBlinkMs = 0;

    // Gaze & mood scheduling
    uint32_t _nextGazeMs = 0;
    uint32_t _lastUpdateMs = 0;
    Mood _mood = Mood::NORMAL;
};
