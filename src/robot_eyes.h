#pragma once

#include "config.h"
#include "weather_manager.h"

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

    enum class Emote : uint8_t {
        NONE      = 0, // Auto (normal battery / charging / idle behavior)
        HAPPY     = 1, // Joyful smiling eyes + bounce
        WINK      = 2, // Playful right-eye wink
        LOVE      = 3, // Pulsing pink heart eyes
        ANGRY     = 4, // Fierce red V-brow eyes
        SURPRISED = 5, // Wide startled pop-open eyes
        SCARED    = 6, // Trembling anxious eyes
        SLEEPY    = 7, // Heavy drowsy eyelids + floating z
        THINKING  = 8, // Asymmetric pondering look + thought dots
    };
    static constexpr uint8_t EMOTE_COUNT = 9;

    RobotEyes() = default;

    void setStyle(AppConfig::EyeStyle style) { _style = style; }
    AppConfig::EyeStyle getStyle() const { return _style; }
    void setWeatherEffect(WeatherEffect effect) { _weatherEffect = effect; }
    WeatherEffect getWeatherEffect() const { return _weatherEffect; }
    void applySettings(const AppConfig::SystemSettings& cfg);

    void triggerEmote(Emote emote, uint32_t nowMs, uint32_t durationMs = 6000UL);
    void clearEmote();
    Emote getActiveEmote(uint32_t nowMs) const;
    bool isEmoteActive(uint32_t nowMs) const { return getActiveEmote(nowMs) != Emote::NONE; }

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

    // Expressive Firmware Update / OTA flashing animation (tracks progress bar + celebration/error)
    void renderOta(M5Canvas& canvas, uint32_t bytesWritten, int8_t pct,
                   bool done, bool error, const char* subText, uint32_t nowMs);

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

    BatteryTier classifyBattery(int32_t batteryPct, bool isCharging) const;
    void updateAnimation(uint32_t nowMs, BatteryTier tier);
    void scheduleNextGaze(uint32_t nowMs, BatteryTier tier);
    void scheduleNextBlink(uint32_t nowMs, BatteryTier tier);
    void drawEye(M5Canvas& canvas, int cx, int cy, int w, int h,
                 Mood mood, BatteryTier tier, bool isRight);
    void drawWifiWaves(M5Canvas& canvas, int cx, int cy,
                       WifiIndicator wifiInd, uint32_t nowMs);
    void drawSleepingEyes(M5Canvas& canvas, uint32_t nowMs, BatteryTier tier);
    void drawEmoteFrame(M5Canvas& canvas, uint32_t nowMs, Emote emote, bool hasWifi);
    void drawIdleBatteryOverlay(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                                BatteryTier tier, uint32_t nowMs) const;
    void drawWeatherOverlay(M5Canvas& canvas, uint32_t nowMs,
                            int leftCx, int rightCx, int eyeCy,
                            int eyeW, int eyeH) const;
    void applyMatrixPass(M5Canvas& canvas, bool roundDots) const;
    void applyPostStylePass(M5Canvas& canvas, uint32_t nowMs, BatteryTier tier) const;

    AppConfig::EyeStyle _style = AppConfig::EyeStyle::SMOOTH;
    WeatherEffect _weatherEffect = WeatherEffect::NONE;
    uint8_t _baseColorIdx = 0;    // 0..5
    uint8_t _speedMode = 1;       // 0=Calm, 1=Normal, 2=Lively
    uint8_t _idleBatMode = 0;     // 0=Only<=5%, 1=Always, 2=Off
    bool _showWifiIcon = true;
    bool _weatherEyesEnabled = true;
    bool _batMoodEnabled = true;

    Emote _activeEmote = Emote::NONE;
    bool _emotePermanent = false;
    uint32_t _emoteStartMs = 0;
    uint32_t _emoteUntilMs = 0;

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
