#include "sound_manager.h"

#include <M5Unified.h>

uint8_t SoundManager::volumeLevelToGain(uint8_t level) const {
    switch (level) {
        case 1:  return 55;   // Leise (angenehm am Schreibtisch)
        case 2:  return 115;  // Mittel (Alltag / Werkbank)
        case 3:  return 185;  // Laut (draußen am Flugfeld)
        default: return 0;    // Stumm
    }
}

void SoundManager::init() {
    auto cfg = M5.Speaker.config();
    cfg.sample_rate = 24000;
    cfg.task_pinned_core = 0; // Keep I2S audio task off Core 1 main loop!
    M5.Speaker.config(cfg);
    M5.Speaker.begin();
    _initialized = true;
    M5.Speaker.setVolume(_snoozeMuted ? 0 : volumeLevelToGain(_volumeLevel));

    if (!_taskHdl) {
        xTaskCreatePinnedToCore(taskEntry, "fb_audio", 2048, this, 1, &_taskHdl, 0);
    }
}

void SoundManager::taskEntry(void* arg) {
    static_cast<SoundManager*>(arg)->taskLoop();
}

void SoundManager::taskLoop() {
    ToneStep local[MAX_STEPS];
    for (;;) {
        // Sleep with 0% CPU until a new sound sequence is queued
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        for (;;) {
            size_t count = 0;
            uint32_t myGen = 0;
            uint8_t gain = 0;

            portENTER_CRITICAL(&_mux);
            count = _stepCount;
            myGen = _seqGen;
            gain = _snoozeMuted ? 0 : volumeLevelToGain(_volumeLevel);
            if (count > MAX_STEPS) count = MAX_STEPS;
            for (size_t i = 0; i < count; ++i) {
                local[i] = _queue[i];
            }
            _active = (count > 0 && gain > 0);
            portEXIT_CRITICAL(&_mux);

            if (count == 0 || gain == 0) {
                _active = false;
                break;
            }

            M5.Speaker.setVolume(gain);

            bool preempted = false;
            for (size_t i = 0; i < count; ++i) {
                portENTER_CRITICAL(&_mux);
                const bool changed = (_seqGen != myGen) || _snoozeMuted || (_volumeLevel == 0);
                portEXIT_CRITICAL(&_mux);
                if (changed) {
                    preempted = true;
                    break;
                }

                const ToneStep& st = local[i];
                if (st.freqHz > 0 && st.durMs > 0) {
                    M5.Speaker.tone(static_cast<float>(st.freqHz), st.durMs, 0, true);
                }
                const uint32_t waitMs = static_cast<uint32_t>(st.durMs) + static_cast<uint32_t>(st.gapMs);
                if (waitMs > 0) {
                    // Wait for duration+gap, waking immediately if a higher-priority sound arrives!
                    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs)) > 0) {
                        preempted = true;
                        break;
                    }
                }
            }

            if (preempted) {
                // Immediately check whether a fresh sequence replaced this one
                portENTER_CRITICAL(&_mux);
                const bool hasNew = (_seqGen != myGen) && (_stepCount > 0) && !_snoozeMuted && (_volumeLevel > 0);
                portEXIT_CRITICAL(&_mux);
                if (hasNew) {
                    continue;
                }
            }

            portENTER_CRITICAL(&_mux);
            if (_seqGen == myGen) {
                _stepCount = 0;
                _active = false;
            }
            portEXIT_CRITICAL(&_mux);
            break;
        }
    }
}

void SoundManager::applySettings(uint8_t volumeLevel, bool signals, bool buddy, bool touch) {
    portENTER_CRITICAL(&_mux);
    _volumeLevel = (volumeLevel <= 3) ? volumeLevel : 2;
    _signalsOn   = signals;
    _buddyOn     = buddy;
    _touchOn     = touch;
    const uint8_t gain = _snoozeMuted ? 0 : volumeLevelToGain(_volumeLevel);
    portEXIT_CRITICAL(&_mux);

    if (_initialized) {
        M5.Speaker.setVolume(gain);
        if (gain == 0) {
            stop();
        }
    }
}

void SoundManager::setSnoozeMuted(bool muted) {
    portENTER_CRITICAL(&_mux);
    const bool changed = (_snoozeMuted != muted);
    _snoozeMuted = muted;
    const uint8_t gain = _snoozeMuted ? 0 : volumeLevelToGain(_volumeLevel);
    portEXIT_CRITICAL(&_mux);

    if (!changed || !_initialized) {
        return;
    }
    if (muted) {
        stop();
        M5.Speaker.setVolume(0);
    } else {
        M5.Speaker.setVolume(gain);
    }
}

void SoundManager::stop() {
    portENTER_CRITICAL(&_mux);
    _stepCount = 0;
    _seqGen++;
    _active = false;
    portEXIT_CRITICAL(&_mux);

    if (_taskHdl) {
        xTaskNotifyGive(_taskHdl);
    }
    if (_initialized) {
        M5.Speaker.stop();
    }
}

void SoundManager::enqueueSteps(const ToneStep* steps, size_t count, bool highPriority) {
    if (!_initialized || !_taskHdl || !steps || count == 0) {
        return;
    }
    if (count > MAX_STEPS) {
        count = MAX_STEPS;
    }

    bool wake = false;
    portENTER_CRITICAL(&_mux);
    if (!_snoozeMuted && _volumeLevel > 0) {
        if (!_active || highPriority) {
            for (size_t i = 0; i < count; ++i) {
                _queue[i] = steps[i];
            }
            _stepCount = count;
            _seqGen++;
            _active = true;
            wake = true;
        }
    }
    portEXIT_CRITICAL(&_mux);

    if (wake) {
        xTaskNotifyGive(_taskHdl);
    }
}

void SoundManager::play(SoundEvent evt) {
    if (!_initialized || _snoozeMuted || _volumeLevel == 0 || evt == SoundEvent::NONE) {
        return;
    }

    switch (evt) {
        // ---- Practical Field Signals ----
        case SoundEvent::GPS_FIX: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 1047, 70, 35 }, { 1568, 120, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::GPS_TARGET: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 1047, 65, 25 }, { 1319, 65, 25 }, { 1568, 70, 25 }, { 2093, 150, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case SoundEvent::ELRS_BIND_START: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 880, 55, 45 }, { 1175, 55, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::ELRS_BIND_OK: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 988, 65, 25 }, { 1319, 70, 25 }, { 1976, 150, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case SoundEvent::ELRS_BIND_TIMEOUT: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 440, 110, 45 }, { 330, 160, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::BBL_DONE: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 880, 65, 25 }, { 1109, 65, 25 }, { 1319, 75, 25 }, { 1760, 140, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case SoundEvent::BBL_ERROR:
        case SoundEvent::OTA_ERROR: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 466, 100, 40 }, { 349, 100, 40 }, { 277, 170, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case SoundEvent::ACC_CAL_OK: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 1319, 60, 30 }, { 1760, 110, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::FC_CONNECT: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 784, 48, 18 }, { 1175, 78, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::FC_DISCONNECT: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 988, 48, 18 }, { 659, 85, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::BLE_CONNECT: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 1175, 50, 20 }, { 1568, 90, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::OTG_BLOCKED: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 520, 75, 45 }, { 390, 110, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case SoundEvent::BAT_CRITICAL: {
            if (!_signalsOn) return;
            static constexpr ToneStep seq[] = {
                { 587, 90, 50 }, { 466, 90, 50 }, { 370, 150, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case SoundEvent::OTA_OK: {
            if (!_signalsOn && !_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 784, 65, 20 }, { 988, 65, 20 }, { 1319, 75, 20 }, { 1568, 80, 20 }, { 2093, 180, 0 }
            };
            enqueueSteps(seq, 5, true);
            break;
        }

        // ---- Buddy Voice (WALL-E / R2-D2 style chirps) ----
        case SoundEvent::BOOT_NORMAL: {
            if (!_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 520, 42, 10 }, { 680, 42, 10 }, { 920, 55, 35 }, { 1180, 48, 12 }, { 1480, 115, 0 }
            };
            enqueueSteps(seq, 5, true);
            break;
        }
        case SoundEvent::BOOT_LOW_BAT: {
            if (!_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 420, 70, 25 }, { 510, 75, 35 }, { 460, 120, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case SoundEvent::SHUTDOWN: {
            if (!_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 1040, 55, 18 }, { 820, 60, 18 }, { 610, 70, 20 }, { 410, 130, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case SoundEvent::SNOOZE_WAKE: {
            if (!_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 480, 55, 15 }, { 660, 55, 15 }, { 960, 95, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case SoundEvent::CHARGE_START: {
            if (!_buddyOn) return;
            static constexpr ToneStep seq[] = {
                { 660, 45, 15 }, { 990, 55, 15 }, { 1320, 95, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }

        // ---- Subtle UI Touch Click ----
        case SoundEvent::TOUCH_CLICK: {
            if (!_touchOn) return;
            static constexpr ToneStep seq[] = {
                { 2100, 10, 0 }
            };
            enqueueSteps(seq, 1, false);
            break;
        }

        // ---- Test / Volume Preview ----
        case SoundEvent::TEST_TONE: {
            static constexpr ToneStep seq[] = {
                { 660, 50, 18 }, { 988, 55, 18 }, { 1319, 100, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }

        default:
            break;
    }
}

void SoundManager::playProfilePips(uint8_t profileNum) {
    if (!_initialized || _snoozeMuted || _volumeLevel == 0 || !_signalsOn) {
        return;
    }
    uint8_t n = (profileNum < 1) ? 1 : (profileNum > 4 ? 4 : profileNum);
    ToneStep seq[4];
    for (uint8_t i = 0; i < n; ++i) {
        seq[i] = { static_cast<uint16_t>(1100 + i * 110), 45, static_cast<uint16_t>((i + 1 < n) ? 55 : 0) };
    }
    enqueueSteps(seq, n, true);
}

void SoundManager::playEmote(uint8_t emoteId) {
    if (!_initialized || _snoozeMuted || _volumeLevel == 0 || !_buddyOn) {
        return;
    }
    switch (emoteId) {
        case 1: { // Happy
            static constexpr ToneStep seq[] = {
                { 780, 45, 15 }, { 1050, 50, 15 }, { 1420, 65, 25 }, { 1680, 90, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case 2: { // Wink
            static constexpr ToneStep seq[] = {
                { 1180, 45, 25 }, { 1580, 80, 0 }
            };
            enqueueSteps(seq, 2, true);
            break;
        }
        case 3: { // Love
            static constexpr ToneStep seq[] = {
                { 880, 70, 20 }, { 1109, 70, 20 }, { 1319, 85, 20 }, { 1760, 130, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case 4: { // Angry
            static constexpr ToneStep seq[] = {
                { 310, 80, 25 }, { 260, 80, 25 }, { 210, 140, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case 5: { // Surprised ("Oh!")
            static constexpr ToneStep seq[] = {
                { 620, 35, 10 }, { 960, 35, 10 }, { 1560, 45, 10 }, { 2050, 85, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case 6: { // Scared (trembling pips)
            static constexpr ToneStep seq[] = {
                { 920, 35, 20 }, { 780, 35, 20 }, { 940, 35, 20 }, { 720, 70, 0 }
            };
            enqueueSteps(seq, 4, true);
            break;
        }
        case 7: { // Sleepy (yawn)
            static constexpr ToneStep seq[] = {
                { 640, 90, 20 }, { 520, 100, 20 }, { 390, 150, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        case 8: { // Thinking ("Hmm?")
            static constexpr ToneStep seq[] = {
                { 580, 65, 30 }, { 640, 55, 25 }, { 820, 105, 0 }
            };
            enqueueSteps(seq, 3, true);
            break;
        }
        default:
            break;
    }
}

void SoundManager::playPreview(uint8_t previewId) {
    if (!_initialized || _snoozeMuted || _volumeLevel == 0) {
        return;
    }
    const bool prevSig = _signalsOn;
    const bool prevBud = _buddyOn;
    const bool prevTch = _touchOn;
    _signalsOn = true;
    _buddyOn   = true;
    _touchOn   = true;

    switch (previewId) {
        case 1: play(SoundEvent::BOOT_NORMAL); break;
        case 2: play(SoundEvent::GPS_TARGET); break;
        case 3: play(SoundEvent::ELRS_BIND_OK); break;
        case 4: play(SoundEvent::BBL_DONE); break;
        case 5: playEmote(1); break;
        case 6: play(SoundEvent::OTG_BLOCKED); break;
        default: play(SoundEvent::TEST_TONE); break;
    }

    _signalsOn = prevSig;
    _buddyOn   = prevBud;
    _touchOn   = prevTch;
}
