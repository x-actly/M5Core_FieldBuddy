#pragma once

#include "config.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stddef.h>
#include <stdint.h>

// ============================================================================
// Non-blocking Audio & Robot-Voice Sequencer for M5Stack CoreS3 / CoreS3 SE
// Uses the built-in 1W speaker (AW88298 I2S Class-D amp) via M5.Speaker and an
// event-driven Core-0 FreeRTOS sequencer task (0% CPU when quiet).
// ============================================================================

enum class SoundEvent : uint8_t {
    NONE = 0,

    // Practical Field Signals (controlled by soundSignals)
    GPS_FIX,
    GPS_TARGET,
    ELRS_BIND_START,
    ELRS_BIND_OK,
    ELRS_BIND_TIMEOUT,
    BBL_DONE,
    BBL_ERROR,
    ACC_CAL_OK,
    FC_CONNECT,
    FC_DISCONNECT,
    BLE_CONNECT,
    OTG_BLOCKED,
    BAT_CRITICAL,
    OTA_OK,
    OTA_ERROR,

    // Buddy Personality / WALL-E Style Chirps (controlled by soundBuddy)
    BOOT_NORMAL,
    BOOT_LOW_BAT,
    SHUTDOWN,
    SNOOZE_WAKE,
    CHARGE_START,

    // UI Feedback (controlled by soundTouch)
    TOUCH_CLICK,

    // Direct preview / test sound (always plays when volume > 0)
    TEST_TONE
};

class SoundManager {
public:
    SoundManager() = default;

    void init();
    void applySettings(uint8_t volumeLevel, bool signals, bool buddy, bool touch);
    void setSnoozeMuted(bool muted);

    // Queue a named sound effect (100% non-blocking, returns immediately)
    void play(SoundEvent evt);

    // Queue 1..4 short Betaflight-style confirmation pips for PID/Rate profile switches
    void playProfilePips(uint8_t profileNum);

    // Queue expressive WALL-E style synth voice for Web-UI fullscreen emotions (1..8)
    void playEmote(uint8_t emoteId);

    // Trigger a named preview sound from Web-UI / settings (respects master volume > 0)
    void playPreview(uint8_t previewId);

    // Stop any running sequence immediately
    void stop();

    bool isBusy() const { return _active; }

private:
    struct ToneStep {
        uint16_t freqHz; // 0 = silent pause
        uint16_t durMs;
        uint16_t gapMs;
    };

    static constexpr size_t MAX_STEPS = 14;

    static void taskEntry(void* arg);
    void taskLoop();

    void enqueueSteps(const ToneStep* steps, size_t count, bool highPriority = false);
    uint8_t volumeLevelToGain(uint8_t level) const;

    uint8_t _volumeLevel  = 2;
    bool    _signalsOn    = true;
    bool    _buddyOn      = true;
    bool    _touchOn      = false;
    bool    _snoozeMuted  = false;
    bool    _initialized  = false;

    ToneStep         _queue[MAX_STEPS] = {};
    size_t           _stepCount        = 0;
    uint32_t         _seqGen           = 0;
    volatile bool    _active           = false;
    portMUX_TYPE     _mux              = portMUX_INITIALIZER_UNLOCKED;
    TaskHandle_t     _taskHdl          = nullptr;
};
