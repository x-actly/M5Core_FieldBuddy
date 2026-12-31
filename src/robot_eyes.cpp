#include "robot_eyes.h"
#include "ui_fonts.h"

#include <Arduino.h>
#include <math.h>

namespace {

constexpr uint32_t EYE_BG = 0x000000u;

struct EyePalette {
    uint32_t glowOut;
    uint32_t glowMid;
    uint32_t core;
};

constexpr EyePalette PAL_CYAN   = { 0x0B2E3Au, 0x266E85u, 0x9AEFFFu }; // > 20%
constexpr EyePalette PAL_GREEN  = { 0x072E16u, 0x16803Cu, 0x4ADE80u }; // Charging (happy!)
constexpr EyePalette PAL_YELLOW = { 0x332302u, 0x8A6208u, 0xFACC15u }; // 10..20%
constexpr EyePalette PAL_RED    = { 0x380806u, 0x8F1A14u, 0xFF3B30u }; // 6..9%
constexpr EyePalette PAL_SCARED = { 0x2E0706u, 0x7A1814u, 0xFF453Au }; // 0..5%
// Fiery retro orange-red palette for LED-Matrix low-battery expressions
constexpr EyePalette PAL_MAT_RED = { 0x3A0D02u, 0xA82E06u, 0xFF4D14u };
constexpr EyePalette PAL_PINK    = { 0x450B23u, 0xB81D5Au, 0xFF4D8Du }; // Love / Heart eyes

// User-selectable default eye color palettes (0=Ice, 1=Green, 2=Purple, 3=Amber, 4=Pink, 5=White)
constexpr EyePalette BASE_PALS[6] = {
    { 0x0B2E3Au, 0x266E85u, 0x9AEFFFu }, // 0: Ice Blue
    { 0x072E16u, 0x16803Cu, 0x4ADE80u }, // 1: Neon Green
    { 0x26104Au, 0x7E22CEu, 0xC084FCu }, // 2: Cyber Purple
    { 0x381A04u, 0xB45309u, 0xFBBF24u }, // 3: Amber Orange
    { 0x450B23u, 0xB81D5Au, 0xFF4D8Du }, // 4: Hot Pink
    { 0x1E2530u, 0x78889Cu, 0xF8FAFCu }, // 5: Pure White
};

const EyePalette* getBasePalette(uint8_t idx) {
    return &BASE_PALS[(idx < 6) ? idx : 0];
}

struct WifiPalette {
    uint32_t ring;
    uint32_t waveDim;
    uint32_t waveMid;
    uint32_t waveBright;
};

constexpr WifiPalette WIFI_PAL_AP   = { 0xA855F7u, 0x2E1065u, 0x7E22CEu, 0xE9D5FFu }; // Hotspot: Purple
constexpr WifiPalette WIFI_PAL_STA  = { 0x22C55Eu, 0x052E16u, 0x16A34Au, 0xBBF7D0u }; // Station: Green
constexpr WifiPalette WIFI_PAL_WAIT = { 0xF59E0Bu, 0x3B1D02u, 0xB45309u, 0xFDE68Au }; // Connecting: Amber

const WifiPalette* getWifiPalette(RobotEyes::WifiIndicator ind) {
    switch (ind) {
        case RobotEyes::WifiIndicator::HOTSPOT:  return &WIFI_PAL_AP;
        case RobotEyes::WifiIndicator::STA_CONN: return &WIFI_PAL_STA;
        case RobotEyes::WifiIndicator::STA_WAIT: return &WIFI_PAL_WAIT;
        case RobotEyes::WifiIndicator::OFF:
        default:                                 return nullptr;
    }
}

constexpr int SCREEN_CX   = 160;
constexpr int SCREEN_CY   = 124;
constexpr int BASE_EYE_W  = 84;
constexpr int BASE_EYE_H  = 122;
constexpr int EYE_SPACING = 98;

constexpr uint32_t BLINK_CLOSE_MS = 75;
constexpr uint32_t BLINK_HOLD_MS  = 30;
constexpr uint32_t BLINK_OPEN_MS  = 95;
constexpr uint32_t BLINK_TOTAL_MS = BLINK_CLOSE_MS + BLINK_HOLD_MS + BLINK_OPEN_MS;

} // namespace

void RobotEyes::applySettings(const AppConfig::SystemSettings& cfg) {
    _style = cfg.eyeStyle;
    _baseColorIdx = (cfg.eyeColor < 6) ? cfg.eyeColor : 0;
    _speedMode = (cfg.eyeSpeed <= 2) ? cfg.eyeSpeed : 1;
    _idleBatMode = (cfg.idleBatMode <= 2) ? cfg.idleBatMode : 0;
    _showWifiIcon = cfg.showWifiIcon;
    _weatherEyesEnabled = cfg.weatherEyes;
    _batMoodEnabled = cfg.batMoodEnabled;
}

RobotEyes::BatteryTier RobotEyes::classifyBattery(int32_t batteryPct, bool isCharging) const {
    if (!_batMoodEnabled) {
        return BatteryTier::NORMAL;
    }
    if (isCharging) {
        return BatteryTier::CHARGING_GRN;
    }
    if (batteryPct < 0 || batteryPct > 20) {
        return BatteryTier::NORMAL;
    }
    if (batteryPct >= 10) {
        return BatteryTier::GRUMPY_YEL;
    }
    if (batteryPct > 5) {
        return BatteryTier::ANGRY_RED;
    }
    return BatteryTier::SCARED_RED;
}

void RobotEyes::triggerEmote(Emote emote, uint32_t nowMs, uint32_t durationMs) {
    if (emote == Emote::NONE) {
        clearEmote();
        return;
    }
    _activeEmote = emote;
    _emoteStartMs = nowMs;
    _emotePermanent = (durationMs == 0);
    _emoteUntilMs = _emotePermanent ? 0 : (nowMs + durationMs);
}

void RobotEyes::clearEmote() {
    _activeEmote = Emote::NONE;
    _emotePermanent = false;
    _emoteStartMs = 0;
    _emoteUntilMs = 0;
}

RobotEyes::Emote RobotEyes::getActiveEmote(uint32_t nowMs) const {
    if (_activeEmote == Emote::NONE) {
        return Emote::NONE;
    }
    if (!_emotePermanent && static_cast<int32_t>(_emoteUntilMs - nowMs) <= 0) {
        return Emote::NONE;
    }
    return _activeEmote;
}

void RobotEyes::reset(uint32_t nowMs) {
    _gazeX = 0.0f;
    _gazeY = 0.0f;
    _targetX = 0.0f;
    _targetY = 0.0f;
    _openness = 1.0f;
    _blinking = false;
    _doubleBlinkPending = false;
    _mood = Mood::NORMAL;
    _lastUpdateMs = nowMs;

    _nextGazeMs = nowMs + 900;
    _nextBlinkMs = nowMs + 1800;
}

void RobotEyes::scheduleNextGaze(uint32_t nowMs, BatteryTier tier) {
    if (tier == BatteryTier::CHARGING_GRN) {
        // Content, cheerful, smiley glances while charging
        const int roll = random(0, 100);
        if (roll < 45) {
            _targetX = static_cast<float>(random(-10, 11));
            _targetY = static_cast<float>(random(-10, 4));
            _mood = Mood::HAPPY;
        } else if (roll < 72) {
            _targetX = static_cast<float>(random(-32, -14));
            _targetY = static_cast<float>(random(-14, 6));
            _mood = (random(0, 100) < 70) ? Mood::HAPPY : Mood::NORMAL;
        } else {
            _targetX = static_cast<float>(random(14, 32));
            _targetY = static_cast<float>(random(-14, 6));
            _mood = (random(0, 100) < 70) ? Mood::HAPPY : Mood::NORMAL;
        }
        _nextGazeMs = nowMs + static_cast<uint32_t>(random(1400, 3200));
        return;
    }

    if (tier == BatteryTier::SCARED_RED) {
        // Quick nervous glances around & slightly downward
        const int roll = random(0, 100);
        if (roll < 38) {
            _targetX = static_cast<float>(random(-40, -18));
            _targetY = static_cast<float>(random(-4, 18));
        } else if (roll < 76) {
            _targetX = static_cast<float>(random(18, 40));
            _targetY = static_cast<float>(random(-4, 18));
        } else {
            _targetX = static_cast<float>(random(-10, 11));
            _targetY = static_cast<float>(random(6, 20));
        }
        _mood = Mood::NORMAL;
        _nextGazeMs = nowMs + static_cast<uint32_t>(random(650, 1500));
        return;
    }

    const int roll = random(0, 100);
    if (roll < 24) {
        _targetX = static_cast<float>(random(-44, -22));
        _targetY = static_cast<float>(random(-16, 14));
        _mood = (tier == BatteryTier::NORMAL && random(0, 100) < 35) ? Mood::CURIOUS : Mood::NORMAL;
    } else if (roll < 48) {
        _targetX = static_cast<float>(random(22, 44));
        _targetY = static_cast<float>(random(-16, 14));
        _mood = (tier == BatteryTier::NORMAL && random(0, 100) < 35) ? Mood::CURIOUS : Mood::NORMAL;
    } else if (roll < 72) {
        _targetX = static_cast<float>(random(-8, 9));
        _targetY = static_cast<float>(random(-8, 8));
        _mood = (tier == BatteryTier::NORMAL && random(0, 100) < 22) ? Mood::HAPPY : Mood::NORMAL;
    } else if (roll < 86) {
        _targetX = static_cast<float>(random(-30, 31));
        _targetY = static_cast<float>(random(-26, -12));
        _mood = Mood::NORMAL;
    } else {
        _targetX = static_cast<float>(random(-26, 27));
        _targetY = static_cast<float>(random(10, 22));
        _mood = Mood::NORMAL;
    }

    const uint32_t baseWait = static_cast<uint32_t>(
        tier == BatteryTier::ANGRY_RED ? random(900, 2200) : random(1100, 3200)
    );
    const uint32_t scaledWait = (_speedMode == 0) ? ((baseWait * 165u) / 100u)
                                : ((_speedMode == 2) ? ((baseWait * 62u) / 100u) : baseWait);
    _nextGazeMs = nowMs + scaledWait;
}

void RobotEyes::scheduleNextBlink(uint32_t nowMs, BatteryTier tier) {
    uint32_t base = (tier == BatteryTier::SCARED_RED)
                        ? static_cast<uint32_t>(random(1200, 2800))
                        : static_cast<uint32_t>(random(2400, 5600));
    if (_speedMode == 0) base = (base * 150u) / 100u;
    else if (_speedMode == 2) base = (base * 72u) / 100u;
    _nextBlinkMs = nowMs + base;
}

void RobotEyes::updateAnimation(uint32_t nowMs, BatteryTier tier) {
    float dt = static_cast<float>(nowMs - _lastUpdateMs) / 1000.0f;
    if (dt < 0.001f) dt = 0.001f;
    if (dt > 0.1f) dt = 0.1f;
    _lastUpdateMs = nowMs;

    if (static_cast<int32_t>(nowMs - _nextGazeMs) >= 0) {
        scheduleNextGaze(nowMs, tier);
    }

    float speed = (tier == BatteryTier::SCARED_RED) ? 15.0f : 11.5f;
    if (_speedMode == 0) speed *= 0.65f;
    else if (_speedMode == 2) speed *= 1.38f;
    const float alpha = 1.0f - expf(-speed * dt);
    _gazeX += (_targetX - _gazeX) * alpha;
    _gazeY += (_targetY - _gazeY) * alpha;

    if (!_blinking && static_cast<int32_t>(nowMs - _nextBlinkMs) >= 0) {
        _blinking = true;
        _blinkStartMs = nowMs;
        const int dblChance = (tier == BatteryTier::SCARED_RED) ? 40 : 20;
        if (!_doubleBlinkPending && random(0, 100) < dblChance) {
            _doubleBlinkPending = true;
        }
    }

    if (_blinking) {
        uint32_t elapsed = nowMs - _blinkStartMs;
        if (elapsed < BLINK_CLOSE_MS) {
            float t = static_cast<float>(elapsed) / static_cast<float>(BLINK_CLOSE_MS);
            _openness = 1.0f - 0.94f * (t * t);
        } else if (elapsed < BLINK_CLOSE_MS + BLINK_HOLD_MS) {
            _openness = 0.06f;
        } else if (elapsed < BLINK_TOTAL_MS) {
            float t = static_cast<float>(elapsed - BLINK_CLOSE_MS - BLINK_HOLD_MS) /
                      static_cast<float>(BLINK_OPEN_MS);
            float ease = 1.0f - (1.0f - t) * (1.0f - t);
            _openness = 0.06f + 0.94f * ease;
        } else {
            _openness = 1.0f;
            _blinking = false;
            if (_doubleBlinkPending) {
                _doubleBlinkPending = false;
                _nextBlinkMs = nowMs + 130;
            } else {
                scheduleNextBlink(nowMs, tier);
            }
        }
    } else {
        _openness = 1.0f;
    }
}

void RobotEyes::drawEye(M5Canvas& canvas, int cx, int cy, int w, int h,
                        Mood mood, BatteryTier tier, bool isRight) {
    if (w < 8) w = 8;
    if (h < 6) h = 6;

    int r = (w < h ? w : h) / 2;
    if (r > 40) r = 40;

    const int x = cx - w / 2;
    const int y = cy - h / 2;

    const bool isMatrixStyle = (_style == AppConfig::EyeStyle::LED_MATRIX ||
                                _style == AppConfig::EyeStyle::DOT_MATRIX);
    const EyePalette* pal = getBasePalette(_baseColorIdx);
    switch (tier) {
        case BatteryTier::CHARGING_GRN: pal = &PAL_GREEN;  break;
        case BatteryTier::GRUMPY_YEL:   pal = &PAL_YELLOW; break;
        case BatteryTier::ANGRY_RED:
            pal = isMatrixStyle ? &PAL_MAT_RED : &PAL_RED;
            break;
        case BatteryTier::SCARED_RED:
            pal = isMatrixStyle ? &PAL_MAT_RED : &PAL_SCARED;
            break;
        case BatteryTier::NORMAL:
        default:                        pal = getBasePalette(_baseColorIdx); break;
    }

    if (_style == AppConfig::EyeStyle::NEON_HOLO) {
        // Hollow double cyber-visor neon outline
        if (h > 18) {
            canvas.fillRoundRect(x - 3, y - 3, w + 6, h + 6, r + 3, pal->glowOut);
            canvas.fillRoundRect(x, y, w, h, r, pal->core);
            const int inW = w - 10;
            const int inH = h - 10;
            if (inW > 4 && inH > 4) {
                const int inR = (r > 5) ? (r - 5) : 2;
                canvas.fillRoundRect(x + 5, y + 5, inW, inH, inR, EYE_BG);
            }
            if (w > 24 && h > 28) {
                const int hiR = (r > 10) ? (r - 10) : 2;
                canvas.drawRoundRect(x + 10, y + 10, w - 20, h - 20, hiR, pal->glowMid);
            }
            if (h > 50) {
                canvas.fillRoundRect(cx - 10, cy - 2, 20, 4, 2, pal->glowMid);
            }
        } else {
            canvas.fillRoundRect(x, y, w, h, r, pal->core);
        }
    } else if (_style == AppConfig::EyeStyle::FPV_HUD) {
        // Camera lens / FPV targeting optic that shutters smoothly during blinks
        if (h > 30) {
            int rad = (w < h ? w : h) / 2;
            if (rad > 46) rad = 46;
            canvas.fillCircle(cx, cy, rad + 3, pal->glowOut);
            canvas.fillCircle(cx, cy, rad, pal->core);
            canvas.fillCircle(cx, cy, rad - 4, EYE_BG);
            // Inner aperture ring + 4 cardinal OSD reticle ticks
            const int innerR = (rad * 64) / 100;
            if (innerR > 8) {
                canvas.drawCircle(cx, cy, innerR, pal->glowMid);
                canvas.drawFastVLine(cx, cy - rad + 2, 7, pal->core);
                canvas.drawFastVLine(cx, cy + rad - 8, 7, pal->core);
                canvas.drawFastHLine(cx - rad + 2, cy, 7, pal->core);
                canvas.drawFastHLine(cx + rad - 8, cy, 7, pal->core);
            }
            // Live-tracking optical sensor core
            int ox = static_cast<int>(roundf(_gazeX * 0.16f));
            int oy = static_cast<int>(roundf(_gazeY * 0.16f));
            if (ox > 8) ox = 8; else if (ox < -8) ox = -8;
            if (oy > 6) oy = 6; else if (oy < -6) oy = -6;
            const int coreR = (tier == BatteryTier::SCARED_RED) ? 7 : 11;
            canvas.fillCircle(cx + ox, cy + oy, coreR + 3, pal->glowOut);
            canvas.fillCircle(cx + ox, cy + oy, coreR, pal->core);
            canvas.fillCircle(cx + ox, cy + oy, coreR / 2, EYE_BG);
            // Tiny lens glass reflection dot
            canvas.fillCircle(cx + ox - 5, cy + oy - 5, 2, 0xFFFFFFu);
        } else {
            // Shutter slit mid-blink
            canvas.fillRoundRect(x - 2, y, w + 4, h, r, pal->glowMid);
            canvas.fillRoundRect(x + 2, y + 1, w - 4, h > 2 ? h - 2 : h, r, pal->core);
        }
    } else {
        if (h > 14) {
            canvas.fillRoundRect(x - 3, y - 3, w + 6, h + 6, r + 3, pal->glowOut);
            canvas.fillRoundRect(x - 1, y - 1, w + 2, h + 2, r + 1, pal->glowMid);
        }
        canvas.fillRoundRect(x, y, w, h, r, pal->core);

        if (_style == AppConfig::EyeStyle::PUPILS && h > 36) {
            // Expressive dark pupil with colored iris rim & twin white sparkles (WALL-E / EVE style)
            int pox = static_cast<int>(roundf(_gazeX * 0.24f));
            int poy = static_cast<int>(roundf(_gazeY * 0.20f));
            const int maxOx = (w / 2) - 22;
            const int maxOy = (h / 2) - 24;
            if (maxOx > 0) {
                if (pox > maxOx) pox = maxOx;
                if (pox < -maxOx) pox = -maxOx;
            } else {
                pox = 0;
            }
            if (maxOy > 0) {
                if (poy > maxOy) poy = maxOy;
                if (poy < -maxOy) poy = -maxOy;
            } else {
                poy = 0;
            }

            int pRad = 18;
            if (tier == BatteryTier::SCARED_RED) pRad = 12;
            else if (tier == BatteryTier::CHARGING_GRN || mood == Mood::HAPPY) pRad = 20;
            if (pRad > (h / 2) - 6) pRad = (h / 2) - 6;
            if (pRad >= 8) {
                const int pcx = cx + pox;
                const int pcy = cy + poy;
                canvas.fillCircle(pcx, pcy, pRad + 2, pal->glowMid);
                canvas.fillCircle(pcx, pcy, pRad, EYE_BG);
                // Soft lower iris reflection inside pupil
                canvas.fillCircle(pcx + 2, pcy + pRad / 3, pRad / 3, pal->glowOut);
                // Crisp twin white catchlights
                const int hiR = (pRad >= 16) ? 6 : 4;
                canvas.fillCircle(pcx - pRad / 3, pcy - pRad / 3, hiR, 0xFFFFFFu);
                canvas.fillCircle(pcx + pRad / 3, pcy + pRad / 3, 2, 0xFFFFFFu);
            }
        }
    }

    if (h <= 32) {
        return; // Mid-blink: keep blink slit clean
    }

    if (tier == BatteryTier::CHARGING_GRN) {
        // Happy smiling crescent eyes while charging!
        if (h > 46) {
            const int smileLift = (mood == Mood::HAPPY) ? 34 : 24;
            const int cutR = w / 2 + 12;
            canvas.fillCircle(cx, y + h + cutR - smileLift, cutR, EYE_BG);
        }
    } else if (tier == BatteryTier::GRUMPY_YEL) {
        // Moderately angry V-brows (\  /)
        const int outerDrop = h / 14;
        const int innerCut  = (h * 27) / 100;
        canvas.fillRect(x - 4, y - 4, w + 8, outerDrop + 4, EYE_BG);
        if (!isRight) {
            canvas.fillTriangle(x - 4, y + outerDrop,
                                x + w + 4, y + outerDrop,
                                x + w + 4, y + innerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - 4, y + outerDrop,
                                x + w + 4, y + outerDrop,
                                x - 4, y + innerCut, EYE_BG);
        }
    } else if (tier == BatteryTier::ANGRY_RED) {
        // Noticeably angrier steeper V-brows (\  /) + subtle lower scowl
        const int outerDrop = h / 9;
        const int innerCut  = (h * 42) / 100;
        canvas.fillRect(x - 4, y - 4, w + 8, outerDrop + 4, EYE_BG);
        if (!isRight) {
            canvas.fillTriangle(x - 4, y + outerDrop,
                                x + w + 4, y + outerDrop,
                                x + w + 4, y + innerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - 4, y + outerDrop,
                                x + w + 4, y + outerDrop,
                                x - 4, y + innerCut, EYE_BG);
        }
        const int botCut = h / 11;
        canvas.fillRect(x - 4, y + h - botCut, w + 8, botCut + 5, EYE_BG);
    } else if (tier == BatteryTier::SCARED_RED) {
        // Scared / anxious inverted-V brows (/  \)
        const int outerCut = (h * 34) / 100;
        if (!isRight) {
            canvas.fillTriangle(x - 4, y - 4,
                                x + w + 4, y - 4,
                                x - 4, y + outerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - 4, y - 4,
                                x + w + 4, y - 4,
                                x + w + 4, y + outerCut, EYE_BG);
        }
    } else if (mood == Mood::HAPPY && h > 50) {
        const int cutR = w / 2 + 12;
        canvas.fillCircle(cx, y + h + cutR - 26, cutR, EYE_BG);
    }
}

void RobotEyes::drawWifiWaves(M5Canvas& canvas, int cx, int cy,
                              WifiIndicator wifiInd, uint32_t nowMs) {
    const WifiPalette* wpal = getWifiPalette(wifiInd);
    if (!wpal) {
        return;
    }

    // Gentle outward-traveling radio wave pulse above the eyes
    const uint32_t periodMs = (wifiInd == WifiIndicator::STA_WAIT) ? 1000UL : 1800UL;
    const float phase = static_cast<float>(nowMs % periodMs) / static_cast<float>(periodMs);

    auto pickShade = [&](float idxNorm) -> uint32_t {
        float d = phase - idxNorm;
        if (d < 0.0f) d += 1.0f;
        if (d < 0.22f) return wpal->waveBright;
        if (d < 0.50f) return wpal->ring;
        if (d < 0.75f) return wpal->waveMid;
        return wpal->waveDim;
    };

    // Origin dot + 3 upward-opening concentric Wi-Fi arcs (228..312 deg = top 84 deg fan)
    canvas.fillCircle(cx, cy, 3, pickShade(0.00f));
    canvas.fillArc(cx, cy,  8, 11, 230.0f, 310.0f, pickShade(0.18f));
    canvas.fillArc(cx, cy, 16, 19, 226.0f, 314.0f, pickShade(0.36f));
    canvas.fillArc(cx, cy, 24, 27, 223.0f, 317.0f, pickShade(0.54f));
}

void RobotEyes::drawSleepingEyes(M5Canvas& canvas, uint32_t nowMs, BatteryTier tier) {
    const bool isMatrixStyle = (_style == AppConfig::EyeStyle::LED_MATRIX ||
                                _style == AppConfig::EyeStyle::DOT_MATRIX);
    const EyePalette* pal = getBasePalette(_baseColorIdx);
    switch (tier) {
        case BatteryTier::CHARGING_GRN: pal = &PAL_GREEN;  break;
        case BatteryTier::GRUMPY_YEL:   pal = &PAL_YELLOW; break;
        case BatteryTier::ANGRY_RED:
            pal = isMatrixStyle ? &PAL_MAT_RED : &PAL_RED;
            break;
        case BatteryTier::SCARED_RED:
            pal = isMatrixStyle ? &PAL_MAT_RED : &PAL_SCARED;
            break;
        case BatteryTier::NORMAL:
        default:                        pal = getBasePalette(_baseColorIdx); break;
    }

    // Slow, calm breathing cycle (~5.5 s period)
    const float breath = sinf(static_cast<float>(nowMs) * 0.00115f);
    const int breathY  = static_cast<int>(roundf(breath * 4.0f));
    const int eyeCy    = SCREEN_CY + 10 + breathY;
    const int leftCx   = SCREEN_CX - (EYE_SPACING / 2);
    const int rightCx  = SCREEN_CX + (EYE_SPACING / 2);

    // Draw two peaceful closed downward-curving sleeping crescents (︶  ︶)
    auto drawSleepCrescent = [&](int cx) {
        const int rOuter = 38;
        const int rCut   = 37;
        const int cutOff = 12; // Positive offset shifts mask UP -> leaves soft bottom arc!

        // Soft glow layers
        canvas.fillCircle(cx, eyeCy, rOuter + 2, pal->glowOut);
        canvas.fillCircle(cx, eyeCy, rOuter, pal->glowMid);
        canvas.fillCircle(cx, eyeCy, rOuter - 2, pal->core);

        // Mask upper portion with pure black to create a clean sleeping eyelid curve
        canvas.fillCircle(cx, eyeCy - cutOff, rCut, EYE_BG);
        canvas.fillRect(cx - rOuter - 4, eyeCy - rOuter - 6, (rOuter + 4) * 2, rOuter - 4, EYE_BG);
    };

    drawSleepCrescent(leftCx);
    drawSleepCrescent(rightCx);

    // Gently drifting "z  Z  Z" floating upward-right from the right eye
    const float phase = fmodf(static_cast<float>(nowMs) * 0.00032f, 1.0f);
    const char* zChars[3] = {"z", "Z", "Z"};
    for (int i = 0; i < 3; ++i) {
        float p = fmodf(phase + static_cast<float>(i) * 0.33f, 1.0f);
        int zx = rightCx + 28 + static_cast<int>(p * 34.0f) + static_cast<int>(sinf(p * 6.28f) * 4.0f);
        int zy = eyeCy - 18 - static_cast<int>(p * 74.0f);

        // Fade in & fade out using the eye palette shades
        uint32_t col = pal->core;
        if (p < 0.18f || p > 0.80f) {
            col = pal->glowOut;
        } else if (p < 0.32f || p > 0.65f) {
            col = pal->glowMid;
        }

        canvas.setTextDatum(middle_center);
        canvas.setFont((i == 0) ? UiFonts::label() : UiFonts::big());
        canvas.setTextColor(col);
        if (zy > 14 && zx < 306) {
            canvas.drawString(zChars[i], zx, zy);
        }
    }
}

void RobotEyes::drawIdleBatteryOverlay(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                                       BatteryTier tier, uint32_t nowMs) const {
    if (batteryPct < 0 || _idleBatMode == 2) {
        return; // OFF
    }
    const bool isCritical = (!isCharging && batteryPct <= 5);
    if (_idleBatMode == 0 && !isCritical) {
        return; // Only <= 5% mode
    }

    char batBuf[14];
    if (isCharging && _idleBatMode == 1) {
        snprintf(batBuf, sizeof(batBuf), "+%ld%%", static_cast<long>(batteryPct));
    } else {
        snprintf(batBuf, sizeof(batBuf), "%ld%%", static_cast<long>(batteryPct));
    }

    uint32_t txtCol = getBasePalette(_baseColorIdx)->glowMid;
    if (isCritical) {
        txtCol = (((nowMs / 450) % 2) == 0) ? 0xFF453Au : 0x7A1814u;
    } else if (isCharging) {
        txtCol = PAL_GREEN.core;
    } else if (batteryPct <= 20) {
        txtCol = PAL_YELLOW.core;
    } else if (tier == BatteryTier::ANGRY_RED) {
        txtCol = PAL_RED.core;
    }

    canvas.setTextDatum(top_right);
    canvas.setFont(UiFonts::label());
    canvas.setTextColor(txtCol);
    canvas.drawString(batBuf, 314, 6);
}

void RobotEyes::render(M5Canvas& canvas, uint32_t nowMs, int32_t batteryPct,
                       bool isCharging, bool sleeping, WifiIndicator wifiInd) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);

    canvas.fillSprite(EYE_BG);

    const Emote activeEmote = getActiveEmote(nowMs);
    const bool hasWifi = _showWifiIcon && (wifiInd != WifiIndicator::OFF);

    if (activeEmote != Emote::NONE) {
        drawEmoteFrame(canvas, nowMs, activeEmote, hasWifi);
        if (hasWifi) {
            drawWifiWaves(canvas, SCREEN_CX, 42, wifiInd, nowMs);
        }
        applyPostStylePass(canvas, nowMs, tier);
        drawIdleBatteryOverlay(canvas, batteryPct, isCharging, tier, nowMs);
        canvas.pushSprite(0, 0);
        return;
    }

    if (sleeping) {
        drawSleepingEyes(canvas, nowMs, tier);

        applyPostStylePass(canvas, nowMs, tier);
        drawIdleBatteryOverlay(canvas, batteryPct, isCharging, tier, nowMs);

        canvas.pushSprite(0, 0);
        return;
    }

    updateAnimation(nowMs, tier);

    // Organic breathing (joyful gentle bounce when charging, nervous tremble at <= 5%)
    const float breathFreq = (tier == BatteryTier::CHARGING_GRN) ? 0.0036f : 0.0022f;
    const float breathAmp  = (tier == BatteryTier::CHARGING_GRN) ? 4.2f : 2.5f;
    const float breathY    = sinf(static_cast<float>(nowMs) * breathFreq) * breathAmp;

    float shiverX = 0.0f;
    float shiverY = 0.0f;
    if (tier == BatteryTier::SCARED_RED) {
        shiverX = sinf(static_cast<float>(nowMs) * 0.048f) * 2.0f;
        shiverY = cosf(static_cast<float>(nowMs) * 0.061f) * 1.1f;
    }

    const int gx = static_cast<int>(roundf(_gazeX + shiverX));
    int gy = static_cast<int>(roundf(_gazeY + breathY + shiverY));
    if (hasWifi && gy < -14) {
        gy = -14; // Keep clean headroom above eyes for the Wi-Fi wave arcs
    }

    const float pan = _gazeX / 44.0f;
    float baseWScale = 1.0f;
    float baseHScale = 1.0f;
    if (tier == BatteryTier::CHARGING_GRN) {
        baseWScale = 1.04f;
        baseHScale = 0.96f;
    } else if (tier == BatteryTier::GRUMPY_YEL) {
        baseHScale = 0.90f;
    } else if (tier == BatteryTier::ANGRY_RED) {
        baseHScale = 0.82f;
    } else if (tier == BatteryTier::SCARED_RED) {
        baseWScale = 0.90f;
        baseHScale = 0.86f;
    }

    const int leftW  = static_cast<int>(roundf(BASE_EYE_W * baseWScale * (1.0f - pan * 0.07f)));
    const int rightW = static_cast<int>(roundf(BASE_EYE_W * baseWScale * (1.0f + pan * 0.07f)));

    float leftScaleH  = baseHScale * (1.0f - pan * 0.05f);
    float rightScaleH = baseHScale * (1.0f + pan * 0.05f);
    if (tier == BatteryTier::NORMAL && _mood == Mood::CURIOUS) {
        if (pan > 0.2f) rightScaleH += 0.08f;
        else if (pan < -0.2f) leftScaleH += 0.08f;
    }

    const int leftH  = static_cast<int>(roundf(BASE_EYE_H * leftScaleH * _openness));
    const int rightH = static_cast<int>(roundf(BASE_EYE_H * rightScaleH * _openness));

    const int baseCy  = hasWifi ? (SCREEN_CY + 12) : SCREEN_CY;

    const int leftCx  = SCREEN_CX - (EYE_SPACING / 2) + gx;
    const int rightCx = SCREEN_CX + (EYE_SPACING / 2) + gx;
    const int eyeCy   = baseCy + gy;

    drawEye(canvas, leftCx, eyeCy, leftW, leftH, _mood, tier, false);
    drawEye(canvas, rightCx, eyeCy, rightW, rightH, _mood, tier, true);

    if (_weatherEyesEnabled && _weatherEffect != WeatherEffect::NONE &&
        tier != BatteryTier::SCARED_RED) {
        drawWeatherOverlay(canvas, nowMs, leftCx, rightCx, eyeCy,
                           (leftW + rightW) / 2, (leftH + rightH) / 2);
    }

    if (hasWifi) {
        drawWifiWaves(canvas, SCREEN_CX + (gx / 3), 42, wifiInd, nowMs);
    }

    applyPostStylePass(canvas, nowMs, tier);
    drawIdleBatteryOverlay(canvas, batteryPct, isCharging, tier, nowMs);

    canvas.pushSprite(0, 0);
}

void RobotEyes::drawWeatherOverlay(M5Canvas& canvas, uint32_t nowMs,
                                   int leftCx, int rightCx, int eyeCy,
                                   int eyeW, int eyeH) const {
    switch (_weatherEffect) {
        case WeatherEffect::SUNNY: {
            // Cool aviator/cyber sunglasses sliding over the upper half of the eyes
            const int gw = eyeW + 16;
            const int gh = (eyeH > 64) ? 58 : (eyeH > 32 ? eyeH - 6 : 26);
            const int gy = eyeCy - (eyeH / 3) - 6;
            const int lx = leftCx - gw / 2;
            const int rx = rightCx - gw / 2;

            const uint32_t frameCol = 0xFACC15u; // Warm sunny gold frame
            const uint32_t rimCol   = 0x38BDF8u; // Subtle cyan reflection rim
            const uint32_t lensCol  = 0x0B1522u; // Dark tinted lens

            // Bridge bar + side temples
            canvas.fillRect(lx + gw - 2, gy + 12, (rx - (lx + gw)) + 4, 6, frameCol);
            canvas.fillRect(lx - 18, gy + 10, 20, 5, frameCol);
            canvas.fillRect(rx + gw - 2, gy + 10, 20, 5, frameCol);

            auto drawLens = [&](int x) {
                canvas.fillRoundRect(x, gy, gw, gh, 12, frameCol);
                canvas.fillRoundRect(x + 3, gy + 3, gw - 6, gh - 6, 10, lensCol);
                canvas.drawRoundRect(x + 4, gy + 4, gw - 8, gh - 8, 9, rimCol);

                // Animated diagonal specular sun-glint sweeping across lens every ~4s
                const uint32_t cyc = nowMs % 4200UL;
                int shift = 16;
                if (cyc < 900UL) {
                    shift = static_cast<int>((cyc * (gw - 24)) / 900UL);
                }
                const int sx = x + 10 + shift;
                const int sy1 = gy + 7;
                const int sy2 = gy + gh - 9;
                if (sx + 10 < x + gw - 6) {
                    canvas.drawLine(sx + 8, sy1, sx, sy2, 0xE0F2FEu);
                    canvas.drawLine(sx + 9, sy1, sx + 1, sy2, 0xFFFFFFu);
                    canvas.drawLine(sx + 14, sy1, sx + 7, sy2, 0x7DD3FCu);
                }
            };
            drawLens(lx);
            drawLens(rx);
            break;
        }

        case WeatherEffect::RAIN:
        case WeatherEffect::STORM: {
            const bool isStorm = (_weatherEffect == WeatherEffect::STORM);
            // Animated diagonal raindrops falling across frame
            const uint32_t t = nowMs / 16UL;
            constexpr int COUNT = 14;
            for (int i = 0; i < COUNT; ++i) {
                const int baseX = (i * 25 + 11) % 320;
                const int spd = 4 + (i % 3);
                const int y = static_cast<int>((t * spd + static_cast<uint32_t>(i * 37)) % 260) - 16;
                const int x = (baseX - (y / 6) + 320) % 320;
                const int len = 10 + (i % 3) * 4;
                const uint32_t col = (i % 2 == 0) ? 0x38BDF8u : 0x0284C7u;
                canvas.drawLine(x, y, x - 3, y + len, col);
                canvas.drawLine(x + 1, y, x - 2, y + len, col);
            }

            if (isStorm) {
                // Periodic dramatic lightning bolt on top corner every ~4.6s
                const uint32_t cyc = nowMs % 4600UL;
                if (cyc < 160UL || (cyc >= 230UL && cyc < 320UL)) {
                    const int bx = ((nowMs / 4600UL) % 2 == 0) ? 44 : 272;
                    const uint32_t boltCol = (cyc < 160UL) ? 0xFEF08Au : 0xFACC15u;
                    canvas.drawLine(bx, 6, bx - 10, 34, boltCol);
                    canvas.drawLine(bx + 1, 6, bx - 9, 34, boltCol);
                    canvas.drawLine(bx - 10, 34, bx + 4, 34, boltCol);
                    canvas.drawLine(bx - 10, 35, bx + 4, 35, boltCol);
                    canvas.drawLine(bx + 4, 34, bx - 12, 68, boltCol);
                    canvas.drawLine(bx + 5, 34, bx - 11, 68, boltCol);
                }
            }
            break;
        }

        case WeatherEffect::SNOW: {
            const float tf = static_cast<float>(nowMs) * 0.001f;
            constexpr int COUNT = 16;
            for (int i = 0; i < COUNT; ++i) {
                const float speed = 22.0f + static_cast<float>(i % 4) * 8.0f;
                const int y = static_cast<int>(fmodf(tf * speed + static_cast<float>(i * 23), 246.0f)) - 4;
                const float sway = sinf(tf * (1.4f + static_cast<float>(i % 3) * 0.4f) + static_cast<float>(i)) * 10.0f;
                const int x = ((i * 21 + 9) % 310) + 5 + static_cast<int>(sway);
                const int r = (i % 3 == 0) ? 3 : 2;
                const uint32_t col = (i % 2 == 0) ? 0xF8FAFCu : 0xBAE6FDu;
                canvas.fillCircle(x, y, r, col);
            }
            break;
        }

        case WeatherEffect::WINDY: {
            const uint32_t t = nowMs / 10UL;
            constexpr int COUNT = 8;
            static constexpr int ROW_Y[COUNT] = {20, 44, 72, 178, 198, 218, 32, 208};
            for (int i = 0; i < COUNT; ++i) {
                const int spd = 5 + (i % 3) * 2;
                const int len = 34 + (i % 3) * 18;
                const int x = static_cast<int>((t * spd + static_cast<uint32_t>(i * 67)) % 390) - len;
                const int y = ROW_Y[i];
                const uint32_t col = (i % 2 == 0) ? 0x7DD3FCu : 0x38BDF8u;
                canvas.drawFastHLine(x, y, len, col);
                canvas.drawFastHLine(x + 6, y + 1, len - 10, 0x0EA5E9u);
            }
            break;
        }

        case WeatherEffect::NONE:
        default:
            break;
    }
}

namespace {

const EyePalette* paletteForTier(int tierIdx, uint8_t baseColorIdx = 0) {
    switch (tierIdx) {
        case 1: return &PAL_GREEN;  // CHARGING_GRN
        case 2: return &PAL_YELLOW; // GRUMPY_YEL
        case 3: return &PAL_RED;    // ANGRY_RED
        case 4: return &PAL_SCARED; // SCARED_RED
        case 0:
        default: return getBasePalette(baseColorIdx);
    }
}

void drawHeart(M5Canvas& canvas, int cx, int cy, int scale, uint32_t col) {
    // Crisp plump heart centered at (cx, cy), scale ~= 32..40
    const int lobeR = (scale * 54) / 100;
    const int lobeDx = (scale * 46) / 100;
    const int lobeY = cy - (scale * 22) / 100;
    const int tipY = cy + (scale * 92) / 100;
    const int sideX = (scale * 96) / 100;

    canvas.fillCircle(cx - lobeDx, lobeY, lobeR, col);
    canvas.fillCircle(cx + lobeDx, lobeY, lobeR, col);
    canvas.fillTriangle(cx - sideX, lobeY + (lobeR / 3),
                        cx + sideX, lobeY + (lobeR / 3),
                        cx, tipY, col);
}

void drawClosedArc(M5Canvas& canvas, int cx, int cy, const EyePalette* pal, bool happyUp) {
    const int rOuter = 38;
    const int rCut   = 37;
    const int cutOff = happyUp ? -12 : 12; // -12 = happy (^), +12 = sleepy (︶)

    canvas.fillCircle(cx, cy, rOuter + 2, pal->glowOut);
    canvas.fillCircle(cx, cy, rOuter, pal->glowMid);
    canvas.fillCircle(cx, cy, rOuter - 2, pal->core);

    canvas.fillCircle(cx, cy - cutOff, rCut, EYE_BG);
    if (happyUp) {
        canvas.fillRect(cx - rOuter - 4, cy + 6, (rOuter + 4) * 2, rOuter + 6, EYE_BG);
    } else {
        canvas.fillRect(cx - rOuter - 4, cy - rOuter - 6, (rOuter + 4) * 2, rOuter - 4, EYE_BG);
    }
}

void drawTopDroopLid(M5Canvas& canvas, int cx, int cy, int w, int h, float droopFrac) {
    if (droopFrac <= 0.01f) return;
    if (droopFrac > 0.92f) droopFrac = 0.92f;
    const int x = cx - w / 2;
    const int y = cy - h / 2;
    const int cutH = static_cast<int>(roundf(static_cast<float>(h) * droopFrac));
    canvas.fillRect(x - 6, y - 6, w + 12, cutH + 6, EYE_BG);
}

void drawCriticalPct(M5Canvas& canvas, int32_t batteryPct, uint32_t nowMs) {
    if (batteryPct < 0) return;
    int32_t pct = (batteryPct > 5) ? 5 : batteryPct;
    char batBuf[12];
    snprintf(batBuf, sizeof(batBuf), "%ld%%", static_cast<long>(pct));
    const uint32_t txtCol = (((nowMs / 350) % 2) == 0) ? 0xFF453Au : 0x7A1814u;
    canvas.setTextDatum(top_right);
    canvas.setFont(UiFonts::label());
    canvas.setTextColor(txtCol);
    canvas.drawString(batBuf, 314, 6);
}

float clamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

float smoothstep01(float t) {
    t = clamp01(t);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace

void RobotEyes::playBootWink(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                             uint8_t targetBrightness) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);
    const EyePalette* pal = paletteForTier(static_cast<int>(tier), _baseColorIdx);
    const uint32_t totalMs = (tier == BatteryTier::SCARED_RED) ? 1350UL : 1450UL;
    const uint32_t startMs = millis();

    const int leftBaseCx  = SCREEN_CX - (EYE_SPACING / 2);
    const int rightBaseCx = SCREEN_CX + (EYE_SPACING / 2);

    while (true) {
        const uint32_t nowMs = millis();
        const uint32_t el = nowMs - startMs;
        if (el >= totalMs) break;

        // Smooth backlight ramp-up over first 280 ms
        if (el < 280UL) {
            const float f = smoothstep01(static_cast<float>(el) / 280.0f);
            M5.Display.setBrightness(static_cast<uint8_t>(roundf(f * static_cast<float>(targetBrightness))));
        } else {
            M5.Display.setBrightness(targetBrightness);
        }

        canvas.fillSprite(EYE_BG);

        // Open eyes smoothly from a sleek horizontal light slit
        float leftOpen = 1.0f;
        float rightOpen = 1.0f;
        int gx = 0;
        int gy = 0;
        Mood leftMood = (tier == BatteryTier::CHARGING_GRN) ? Mood::HAPPY : Mood::NORMAL;
        Mood rightMood = leftMood;
        bool rightHappyWink = false;

        if (el < 320UL) {
            const float f = smoothstep01(static_cast<float>(el) / 320.0f);
            leftOpen = 0.06f + 0.94f * f;
            rightOpen = leftOpen;
        } else if (tier == BatteryTier::SCARED_RED) {
            // <= 5%: nervous shiver & anxious glance instead of a cocky wink
            gx = static_cast<int>(roundf(sinf(static_cast<float>(el) * 0.055f) * 3.0f));
            gy = 8 + static_cast<int>(roundf(cosf(static_cast<float>(el) * 0.045f) * 1.5f));
            if (el >= 640UL && el < 860UL) {
                const float bt = static_cast<float>(el - 640UL) / 220.0f;
                const float dip = sinf(bt * 3.14159f);
                leftOpen = 1.0f - 0.85f * dip;
                rightOpen = leftOpen;
            }
        } else {
            // Slight playful glance then right-eye wink!
            if (el >= 360UL && el < 1120UL) {
                const float gPhase = smoothstep01(static_cast<float>(el - 360UL) / 220.0f);
                const float gOut = (el > 920UL) ? (1.0f - smoothstep01(static_cast<float>(el - 920UL) / 200.0f)) : 1.0f;
                gx = static_cast<int>(roundf(10.0f * gPhase * gOut));
                gy = static_cast<int>(roundf(-6.0f * gPhase * gOut));
            }
            if (el >= 560UL && el < 1040UL) {
                const uint32_t wEl = el - 560UL;
                if (wEl < 110UL) {
                    rightOpen = 1.0f - 0.90f * smoothstep01(static_cast<float>(wEl) / 110.0f);
                } else if (wEl < 340UL) {
                    rightOpen = 0.10f;
                    rightHappyWink = (tier == BatteryTier::NORMAL || tier == BatteryTier::CHARGING_GRN);
                    if (tier == BatteryTier::NORMAL) leftMood = Mood::HAPPY;
                } else {
                    rightOpen = 0.10f + 0.90f * smoothstep01(static_cast<float>(wEl - 340UL) / 140.0f);
                }
            }
        }

        const int eyeCy = SCREEN_CY - 4 + gy;
        const int leftH = static_cast<int>(roundf(BASE_EYE_H * leftOpen));
        const int rightH = static_cast<int>(roundf(BASE_EYE_H * rightOpen));

        drawEye(canvas, leftBaseCx + gx, eyeCy, BASE_EYE_W, leftH, leftMood, tier, false);
        if (rightHappyWink) {
            drawClosedArc(canvas, rightBaseCx + gx, eyeCy + 10, pal, true);
        } else {
            drawEye(canvas, rightBaseCx + gx, eyeCy, BASE_EYE_W, rightH, rightMood, tier, true);
        }

        applyPostStylePass(canvas, nowMs, tier);

        // Subtle FieldBuddy signature at bottom during boot wink
        if (el >= 220UL) {
            const uint32_t sigCol = (el < 420UL) ? pal->glowOut : pal->glowMid;
            canvas.setTextDatum(bottom_center);
            canvas.setFont(UiFonts::label());
            canvas.setTextColor(sigCol);
            canvas.drawString("FieldBuddy", SCREEN_CX, 232);
        }

        if (tier == BatteryTier::SCARED_RED) {
            drawCriticalPct(canvas, batteryPct, nowMs);
        }

        canvas.pushSprite(0, 0);
        delay(22);
    }

    M5.Display.setBrightness(targetBrightness);
}

void RobotEyes::drawEmoteFrame(M5Canvas& canvas, uint32_t nowMs, Emote emote, bool hasWifi) {
    const uint32_t el = nowMs - _emoteStartMs;
    const float tSec = static_cast<float>(el) * 0.001f;
    const int baseCy = hasWifi ? (SCREEN_CY + 12) : SCREEN_CY;
    const int leftCx = SCREEN_CX - (EYE_SPACING / 2);
    const int rightCx = SCREEN_CX + (EYE_SPACING / 2);

    switch (emote) {
        case Emote::HAPPY: {
            const int bounce = static_cast<int>(roundf(sinf(tSec * 6.0f) * 6.0f));
            drawEye(canvas, leftCx,  baseCy + bounce, BASE_EYE_W + 4, BASE_EYE_H - 4,
                    Mood::HAPPY, BatteryTier::CHARGING_GRN, false);
            drawEye(canvas, rightCx, baseCy + bounce, BASE_EYE_W + 4, BASE_EYE_H - 4,
                    Mood::HAPPY, BatteryTier::CHARGING_GRN, true);
            break;
        }

        case Emote::WINK: {
            // Playful repeated wink every 1.4 s
            const uint32_t cycle = el % 1400UL;
            const bool winkClosed = (cycle >= 220UL && cycle < 760UL);
            const int gx = winkClosed ? 8 : 0;
            const int gy = winkClosed ? -4 : 0;
            drawEye(canvas, leftCx + gx, baseCy + gy, BASE_EYE_W, BASE_EYE_H,
                    winkClosed ? Mood::HAPPY : Mood::NORMAL, BatteryTier::NORMAL, false);
            if (winkClosed) {
                drawClosedArc(canvas, rightCx + gx, baseCy + gy + 10, &PAL_CYAN, true);
            } else {
                drawEye(canvas, rightCx + gx, baseCy + gy, BASE_EYE_W, BASE_EYE_H,
                        Mood::NORMAL, BatteryTier::NORMAL, true);
            }
            break;
        }

        case Emote::LOVE: {
            // Beating pink heart eyes (heartbeat double-pulse)
            const float beat = fmodf(tSec * 1.4f, 1.0f);
            float pulse = 0.0f;
            if (beat < 0.16f) pulse = sinf((beat / 0.16f) * 3.14159f);
            else if (beat >= 0.22f && beat < 0.36f) pulse = 0.65f * sinf(((beat - 0.22f) / 0.14f) * 3.14159f);
            const int sc = 36 + static_cast<int>(roundf(pulse * 7.0f));
            const int bob = static_cast<int>(roundf(sinf(tSec * 3.2f) * 3.0f));
            const int hCy = baseCy + bob - 4;

            auto drawGlowingHeart = [&](int cx) {
                drawHeart(canvas, cx, hCy, sc + 4, PAL_PINK.glowOut);
                drawHeart(canvas, cx, hCy, sc + 2, PAL_PINK.glowMid);
                drawHeart(canvas, cx, hCy, sc,     PAL_PINK.core);
                // Cute highlight dot on left lobe
                canvas.fillCircle(cx - (sc * 44) / 100, hCy - (sc * 26) / 100, 4, 0xFFD6E7u);
            };
            drawGlowingHeart(leftCx);
            drawGlowingHeart(rightCx);
            break;
        }

        case Emote::ANGRY: {
            const int rumbleX = static_cast<int>(roundf(sinf(tSec * 28.0f) * 1.6f));
            const int gx = static_cast<int>(roundf(sinf(tSec * 2.1f) * 10.0f)) + rumbleX;
            drawEye(canvas, leftCx + gx,  baseCy + 2, BASE_EYE_W, BASE_EYE_H - 16,
                    Mood::NORMAL, BatteryTier::ANGRY_RED, false);
            drawEye(canvas, rightCx + gx, baseCy + 2, BASE_EYE_W, BASE_EYE_H - 16,
                    Mood::NORMAL, BatteryTier::ANGRY_RED, true);
            break;
        }

        case Emote::SURPRISED: {
            // Wide startled pop-open eyes with initial spring overshoot
            float pop = 1.0f;
            if (el < 260UL) {
                const float f = static_cast<float>(el) / 260.0f;
                pop = 0.65f + 0.50f * sinf(f * 2.2f);
            }
            const int w = static_cast<int>(roundf(94.0f * pop));
            const int h = static_cast<int>(roundf(134.0f * pop));
            const int gy = -6 + static_cast<int>(roundf(sinf(tSec * 4.5f) * 2.0f));
            drawEye(canvas, leftCx,  baseCy + gy, w, h, Mood::NORMAL, BatteryTier::NORMAL, false);
            drawEye(canvas, rightCx, baseCy + gy, w, h, Mood::NORMAL, BatteryTier::NORMAL, true);
            // Surprised wide-eye inner pinpoint sparkle when using smooth/matrix styles
            if (_style != AppConfig::EyeStyle::FPV_HUD && _style != AppConfig::EyeStyle::NEON_HOLO) {
                canvas.fillCircle(leftCx,  baseCy + gy, 10, EYE_BG);
                canvas.fillCircle(rightCx, baseCy + gy, 10, EYE_BG);
                canvas.fillCircle(leftCx - 4,  baseCy + gy - 4, 3, 0xFFFFFFu);
                canvas.fillCircle(rightCx - 4, baseCy + gy - 4, 3, 0xFFFFFFu);
            }
            break;
        }

        case Emote::SCARED: {
            const int shX = static_cast<int>(roundf(sinf(tSec * 48.0f) * 2.8f));
            const int shY = static_cast<int>(roundf(cosf(tSec * 58.0f) * 1.4f));
            const int dartX = static_cast<int>(roundf(sinf(tSec * 3.4f) * 16.0f));
            drawEye(canvas, leftCx + dartX + shX,  baseCy + 6 + shY, BASE_EYE_W - 8, BASE_EYE_H - 16,
                    Mood::NORMAL, BatteryTier::SCARED_RED, false);
            drawEye(canvas, rightCx + dartX + shX, baseCy + 6 + shY, BASE_EYE_W - 8, BASE_EYE_H - 16,
                    Mood::NORMAL, BatteryTier::SCARED_RED, true);
            break;
        }

        case Emote::SLEEPY: {
            // Heavy drooping eyelids, slow drowsy sway + floating 'z'
            const float sway = sinf(tSec * 1.6f);
            const float droop = 0.44f + 0.16f * (0.5f + 0.5f * sway);
            const int gy = 8 + static_cast<int>(roundf(sway * 4.0f));
            const int h = BASE_EYE_H - 16;
            drawEye(canvas, leftCx,  baseCy + gy, BASE_EYE_W, h, Mood::NORMAL, BatteryTier::NORMAL, false);
            drawEye(canvas, rightCx, baseCy + gy, BASE_EYE_W, h, Mood::NORMAL, BatteryTier::NORMAL, true);
            drawTopDroopLid(canvas, leftCx,  baseCy + gy, BASE_EYE_W, h, droop);
            drawTopDroopLid(canvas, rightCx, baseCy + gy, BASE_EYE_W, h, droop);

            const float zPhase = fmodf(tSec * 0.45f, 1.0f);
            const int zx = rightCx + 30 + static_cast<int>(zPhase * 28.0f);
            const int zy = baseCy - 20 - static_cast<int>(zPhase * 52.0f);
            canvas.setTextDatum(middle_center);
            canvas.setFont(UiFonts::big());
            canvas.setTextColor((zPhase < 0.72f) ? PAL_CYAN.glowMid : PAL_CYAN.glowOut);
            if (zy > 14 && zx < 306) {
                canvas.drawString("z", zx, zy);
            }
            break;
        }

        case Emote::THINKING: {
            // Asymmetric "Hmm..." look + animated pulsing thought dots
            const int gx = 16 + static_cast<int>(roundf(sinf(tSec * 1.2f) * 8.0f));
            const int gy = -10 + static_cast<int>(roundf(cosf(tSec * 1.5f) * 3.0f));
            const int h = BASE_EYE_H - 8;
            drawEye(canvas, leftCx + gx,  baseCy + gy, BASE_EYE_W - 4, h, Mood::NORMAL, BatteryTier::NORMAL, false);
            drawEye(canvas, rightCx + gx, baseCy + gy, BASE_EYE_W - 4, h + 6, Mood::NORMAL, BatteryTier::NORMAL, true);
            // Left eye half-squinted flat
            drawTopDroopLid(canvas, leftCx + gx, baseCy + gy, BASE_EYE_W - 4, h, 0.36f);
            canvas.fillRect(leftCx + gx - (BASE_EYE_W / 2) - 4,
                            baseCy + gy + (h / 2) - 16,
                            BASE_EYE_W + 8, 22, EYE_BG);
            // Animated thought dots (• • •) top-right
            for (int i = 0; i < 3; ++i) {
                const float ph = sinf(tSec * 4.5f - static_cast<float>(i) * 0.85f);
                const uint32_t col = (ph > 0.25f) ? PAL_CYAN.core : ((ph > -0.35f) ? PAL_CYAN.glowMid : PAL_CYAN.glowOut);
                canvas.fillCircle(262 + i * 14, 24 - i * 3, 3 + i, col);
            }
            break;
        }

        case Emote::NONE:
        default:
            break;
    }
}

void RobotEyes::playSnoozeWake(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                               uint8_t fromBrightness, uint8_t toBrightness) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);
    const EyePalette* pal = paletteForTier(static_cast<int>(tier), _baseColorIdx);
    const uint32_t totalMs = 820UL;
    const uint32_t startMs = millis();

    const int leftCx  = SCREEN_CX - (EYE_SPACING / 2);
    const int rightCx = SCREEN_CX + (EYE_SPACING / 2);

    while (true) {
        const uint32_t nowMs = millis();
        const uint32_t el = nowMs - startMs;
        if (el >= totalMs) break;

        // Allow instant skip if user taps a second time while waking
        if (el > 180UL) {
            M5.update();
            if (M5.Touch.getDetail().wasClicked()) {
                break;
            }
        }

        // Gentle brightness wake-up ramp
        const float bFrac = smoothstep01(static_cast<float>(el) / 480.0f);
        const int br = static_cast<int>(roundf(
            static_cast<float>(fromBrightness) +
            bFrac * static_cast<float>(static_cast<int>(toBrightness) - static_cast<int>(fromBrightness))));
        M5.Display.setBrightness(static_cast<uint8_t>(br < 0 ? 0 : (br > 255 ? 255 : br)));

        canvas.fillSprite(EYE_BG);

        if (el < 200UL) {
            // Still peacefully closed crescents, slightly rising as Buddy stirs
            const int lift = static_cast<int>(roundf(smoothstep01(static_cast<float>(el) / 200.0f) * -6.0f));
            drawClosedArc(canvas, leftCx, SCREEN_CY + 10 + lift, pal, false);
            drawClosedArc(canvas, rightCx, SCREEN_CY + 10 + lift, pal, false);
        } else {
            // Sleepy half-open -> sluggish groggy blink -> fully awake!
            float open = 1.0f;
            float droop = 0.0f;
            int gy = 0;
            int gx = 0;

            if (el < 410UL) {
                const float f = smoothstep01(static_cast<float>(el - 200UL) / 210.0f);
                open = 0.14f + 0.56f * f;
                droop = 0.42f * (1.0f - 0.35f * f);
                gy = 6 - static_cast<int>(roundf(4.0f * f));
            } else if (el < 570UL) {
                // Slow sleepy blink
                const float bt = static_cast<float>(el - 410UL) / 160.0f;
                const float dip = sinf(bt * 3.14159f);
                open = 0.70f - 0.60f * dip;
                droop = 0.25f * (1.0f - bt);
                gy = 2;
            } else {
                // Wide awake & clear!
                const float f = smoothstep01(static_cast<float>(el - 570UL) / 250.0f);
                open = 0.72f + 0.28f * f;
                droop = (tier == BatteryTier::GRUMPY_YEL || tier == BatteryTier::ANGRY_RED)
                            ? (0.14f * (1.0f - f))
                            : 0.0f;
                gy = static_cast<int>(roundf(-3.0f * sinf(f * 3.14159f)));
            }

            if (tier == BatteryTier::SCARED_RED) {
                gx = static_cast<int>(roundf(sinf(static_cast<float>(el) * 0.06f) * 2.5f));
            }

            const int h = static_cast<int>(roundf(BASE_EYE_H * open));
            const Mood m = (tier == BatteryTier::CHARGING_GRN && el > 560UL) ? Mood::HAPPY : Mood::NORMAL;
            drawEye(canvas, leftCx + gx, SCREEN_CY + gy, BASE_EYE_W, h, m, tier, false);
            drawEye(canvas, rightCx + gx, SCREEN_CY + gy, BASE_EYE_W, h, m, tier, true);
            if (droop > 0.02f && h > 28) {
                drawTopDroopLid(canvas, leftCx + gx, SCREEN_CY + gy, BASE_EYE_W, h, droop);
                drawTopDroopLid(canvas, rightCx + gx, SCREEN_CY + gy, BASE_EYE_W, h, droop);
            }
        }

        applyPostStylePass(canvas, nowMs, tier);

        if (tier == BatteryTier::SCARED_RED) {
            drawCriticalPct(canvas, batteryPct, nowMs);
        }

        canvas.pushSprite(0, 0);
        delay(22);
    }

    M5.Display.setBrightness(toBrightness);
}

void RobotEyes::playShutdown(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                             uint8_t startBrightness) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);
    const EyePalette* pal = paletteForTier(static_cast<int>(tier), _baseColorIdx);
    const bool exhausted = (tier == BatteryTier::ANGRY_RED || tier == BatteryTier::SCARED_RED);
    const bool veryTired = (tier == BatteryTier::GRUMPY_YEL);
    const uint32_t totalMs = exhausted ? 1850UL : (veryTired ? 1650UL : 1380UL);
    const uint32_t startMs = millis();

    const int leftCx  = SCREEN_CX - (EYE_SPACING / 2);
    const int rightCx = SCREEN_CX + (EYE_SPACING / 2);

    while (true) {
        const uint32_t nowMs = millis();
        const uint32_t el = nowMs - startMs;
        if (el >= totalMs) break;

        canvas.fillSprite(EYE_BG);

        if (!exhausted && !veryTired) {
            // Normal / Charging: cheerful goodbye smile/wink -> soft close -> peaceful snooze + dim out
            if (el < 420UL) {
                const float f = smoothstep01(static_cast<float>(el) / 420.0f);
                const int gy = static_cast<int>(roundf(-4.0f * sinf(f * 3.14159f)));
                drawEye(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, BASE_EYE_H, Mood::HAPPY, tier, false);
                drawEye(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, BASE_EYE_H, Mood::HAPPY, tier, true);
            } else if (el < 840UL) {
                const float f = smoothstep01(static_cast<float>(el - 420UL) / 420.0f);
                const int h = static_cast<int>(roundf(BASE_EYE_H * (1.0f - 0.88f * f)));
                const int gy = static_cast<int>(roundf(10.0f * f));
                drawEye(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, false);
                drawEye(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, true);
                drawTopDroopLid(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, 0.35f * f);
                drawTopDroopLid(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, 0.35f * f);
            } else {
                const float f = smoothstep01(static_cast<float>(el - 840UL) / (totalMs - 840UL));
                drawClosedArc(canvas, leftCx, SCREEN_CY + 12, pal, false);
                drawClosedArc(canvas, rightCx, SCREEN_CY + 12, pal, false);
                // One quiet drifting "z" as Buddy nods off
                const int zx = rightCx + 34 + static_cast<int>(f * 18.0f);
                const int zy = SCREEN_CY - 12 - static_cast<int>(f * 34.0f);
                canvas.setTextDatum(middle_center);
                canvas.setFont(UiFonts::big());
                canvas.setTextColor((f < 0.65f) ? pal->glowMid : pal->glowOut);
                canvas.drawString("z", zx, zy);
                const uint8_t br = static_cast<uint8_t>(roundf(static_cast<float>(startBrightness) * (1.0f - f)));
                M5.Display.setBrightness(br);
            }
        } else if (veryTired) {
            // 10..20% Yellow: heavy eyelids struggling to stay open -> slow droop -> deep tired fade-out
            if (el < 640UL) {
                const float t = static_cast<float>(el) / 640.0f;
                // Heavy droop, brief tired micro-lift in the middle, then heavier droop
                const float droop = 0.22f + 0.42f * t - 0.14f * sinf(t * 3.14159f * 2.0f) * (1.0f - t);
                const int gy = static_cast<int>(roundf(12.0f * t));
                const int h = static_cast<int>(roundf(BASE_EYE_H * (0.88f - 0.25f * t)));
                drawEye(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, false);
                drawEye(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, true);
                drawTopDroopLid(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, droop);
                drawTopDroopLid(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, droop);
            } else if (el < 1050UL) {
                const float f = smoothstep01(static_cast<float>(el - 640UL) / 410.0f);
                const int h = static_cast<int>(roundf(BASE_EYE_H * (0.62f * (1.0f - 0.84f * f))));
                const int gy = 12 + static_cast<int>(roundf(6.0f * f));
                drawEye(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, false);
                drawEye(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, Mood::NORMAL, tier, true);
                drawTopDroopLid(canvas, leftCx, SCREEN_CY + gy, BASE_EYE_W, h, 0.55f + 0.30f * f);
                drawTopDroopLid(canvas, rightCx, SCREEN_CY + gy, BASE_EYE_W, h, 0.55f + 0.30f * f);
            } else {
                const float f = smoothstep01(static_cast<float>(el - 1050UL) / (totalMs - 1050UL));
                drawClosedArc(canvas, leftCx, SCREEN_CY + 18, pal, false);
                drawClosedArc(canvas, rightCx, SCREEN_CY + 18, pal, false);
                const uint8_t br = static_cast<uint8_t>(roundf(static_cast<float>(startBrightness) * (1.0f - f)));
                M5.Display.setBrightness(br);
            }
        } else {
            // < 10% / <= 5% Red: totally drained & exhausted slow slump to dark
            if (el < 850UL) {
                const float t = smoothstep01(static_cast<float>(el) / 850.0f);
                const int shX = (tier == BatteryTier::SCARED_RED && t < 0.65f)
                                    ? static_cast<int>(roundf(sinf(static_cast<float>(el) * 0.045f) * 2.0f * (1.0f - t)))
                                    : 0;
                const int gy = 6 + static_cast<int>(roundf(16.0f * t));
                const int h = static_cast<int>(roundf(BASE_EYE_H * (0.76f - 0.58f * t)));
                drawEye(canvas, leftCx + shX, SCREEN_CY + gy, BASE_EYE_W - 6, h, Mood::NORMAL, tier, false);
                drawEye(canvas, rightCx + shX, SCREEN_CY + gy, BASE_EYE_W - 6, h, Mood::NORMAL, tier, true);
                drawTopDroopLid(canvas, leftCx + shX, SCREEN_CY + gy, BASE_EYE_W - 6, h, 0.38f + 0.48f * t);
                drawTopDroopLid(canvas, rightCx + shX, SCREEN_CY + gy, BASE_EYE_W - 6, h, 0.38f + 0.48f * t);
                if (tier == BatteryTier::SCARED_RED) {
                    drawCriticalPct(canvas, batteryPct, nowMs);
                }
            } else {
                const float f = smoothstep01(static_cast<float>(el - 850UL) / (totalMs - 850UL));
                drawClosedArc(canvas, leftCx, SCREEN_CY + 22, pal, false);
                drawClosedArc(canvas, rightCx, SCREEN_CY + 22, pal, false);
                const uint8_t br = static_cast<uint8_t>(roundf(static_cast<float>(startBrightness) * (1.0f - f)));
                M5.Display.setBrightness(br);
            }
        }

        applyPostStylePass(canvas, nowMs, tier);

        canvas.pushSprite(0, 0);
        delay(24);
    }

    canvas.fillSprite(EYE_BG);
    canvas.pushSprite(0, 0);
    M5.Display.setBrightness(0);
}

void RobotEyes::applyPostStylePass(M5Canvas& canvas, uint32_t nowMs, BatteryTier tier) const {
    if (_style == AppConfig::EyeStyle::LED_MATRIX) {
        applyMatrixPass(canvas, false);
        return;
    }
    if (_style == AppConfig::EyeStyle::DOT_MATRIX) {
        applyMatrixPass(canvas, true);
        return;
    }
    if (_style == AppConfig::EyeStyle::CRT_SCAN) {
        // Retro Analog-FPV / CRT horizontal scanlines
        for (int y = 0; y < 240; y += 3) {
            canvas.drawFastHLine(0, y, 320, EYE_BG);
        }
        // Subtle rolling CRT vertical sync bar
        const int rollY = static_cast<int>((nowMs / 18UL) % 240UL);
        canvas.drawFastHLine(0, rollY, 320, 0x0A1A22u);

        // Brief authentic analog FPV static glitch (~90 ms every ~4.2 s)
        const uint32_t gPhase = nowMs % 4200UL;
        if (gPhase < 90UL) {
            const int bandY = 48 + static_cast<int>((nowMs / 7UL) % 140UL);
            canvas.drawFastHLine(0, bandY, 320, 0x1E3A4Cu);
            canvas.drawFastHLine(0, bandY + 4, 320, EYE_BG);
            canvas.drawFastHLine(0, bandY + 7, 320, 0x122634u);
        }

        // Subtle CRT curved bezel shadow frame
        canvas.drawRoundRect(0, 0, 320, 240, 18, 0x0C151Du);
        canvas.drawRoundRect(1, 1, 318, 238, 17, 0x070D14u);
        return;
    }
    if (_style == AppConfig::EyeStyle::FPV_HUD) {
        const EyePalette* pal = paletteForTier(static_cast<int>(tier), _baseColorIdx);
        const uint32_t hudCol = pal->glowMid;
        // 4 clean FPV OSD corner brackets (┌ ┐ └ ┘) + side horizon ticks
        constexpr int L = 18;
        canvas.drawFastHLine(8, 8, L, hudCol);
        canvas.drawFastVLine(8, 8, L, hudCol);
        canvas.drawFastHLine(312 - L, 8, L, hudCol);
        canvas.drawFastVLine(311, 8, L, hudCol);
        canvas.drawFastHLine(8, 231, L, hudCol);
        canvas.drawFastVLine(8, 232 - L, L, hudCol);
        canvas.drawFastHLine(312 - L, 231, L, hudCol);
        canvas.drawFastVLine(311, 232 - L, L, hudCol);
        // Side artificial-horizon ticks
        canvas.drawFastHLine(8, 120, 8, pal->glowOut);
        canvas.drawFastHLine(304, 120, 8, pal->glowOut);
    }
}

void RobotEyes::applyMatrixPass(M5Canvas& canvas, bool roundDots) const {
    // Quantize the 320x240 eye canvas into a crisp 32x24 retro LED or Dot matrix (10x10 px cells)
    constexpr int CELL = 10;
    constexpr int COLS = 32;
    constexpr int ROWS = 24;
    constexpr uint32_t UNLIT_LED = 0x090C11u;

    static uint32_t cellCol[COLS * ROWS];
    static uint8_t  cellLit[COLS * ROWS];

    static constexpr int8_t SAMPLE_DX[5] = {5, 2, 7, 2, 7};
    static constexpr int8_t SAMPLE_DY[5] = {5, 2, 2, 7, 7};

    for (int gy = 0; gy < ROWS; ++gy) {
        const int oy = gy * CELL;
        for (int gx = 0; gx < COLS; ++gx) {
            const int ox = gx * CELL;
            uint8_t lit = 0;
            uint8_t bestR = 0, bestG = 0, bestB = 0;
            uint16_t bestLum = 0;

            for (int s = 0; s < 5; ++s) {
                const auto px = canvas.readPixelRGB(ox + SAMPLE_DX[s], oy + SAMPLE_DY[s]);
                const uint16_t lum = static_cast<uint16_t>(px.r) +
                                     static_cast<uint16_t>(px.g) +
                                     static_cast<uint16_t>(px.b);
                if (lum > 48) {
                    lit++;
                    if (lum > bestLum) {
                        bestLum = lum;
                        bestR = px.r;
                        bestG = px.g;
                        bestB = px.b;
                    }
                }
            }

            const int idx = gy * COLS + gx;
            cellLit[idx] = lit;
            if (lit == 0) {
                cellCol[idx] = 0;
            } else {
                // Soft hardware LED falloff on partially covered edge tiles
                uint32_t r = bestR;
                uint32_t g = bestG;
                uint32_t b = bestB;
                if (lit == 1) {
                    r = (r * 45u) / 100u;
                    g = (g * 45u) / 100u;
                    b = (b * 45u) / 100u;
                } else if (lit == 2) {
                    r = (r * 74u) / 100u;
                    g = (g * 74u) / 100u;
                    b = (b * 74u) / 100u;
                }
                cellCol[idx] = (r << 16) | (g << 8) | b;
            }
        }
    }

    canvas.fillSprite(EYE_BG);

    for (int gy = 0; gy < ROWS; ++gy) {
        const int oy = gy * CELL;
        for (int gx = 0; gx < COLS; ++gx) {
            const int ox = gx * CELL;
            const int idx = gy * COLS + gx;
            const uint8_t lit = cellLit[idx];
            if (lit == 0) {
                if (roundDots) {
                    canvas.fillCircle(ox + 5, oy + 5, 3, UNLIT_LED);
                } else {
                    canvas.fillRoundRect(ox + 1, oy + 1, 8, 8, 2, UNLIT_LED);
                }
            } else {
                const uint32_t col = cellCol[idx];
                if (roundDots) {
                    canvas.fillCircle(ox + 5, oy + 5, 4, col);
                    if (lit >= 3) {
                        uint32_t r = ((col >> 16) & 0xFFu);
                        uint32_t g = ((col >> 8) & 0xFFu);
                        uint32_t b = (col & 0xFFu);
                        r = r + ((255u - r) * 38u) / 100u;
                        g = g + ((255u - g) * 38u) / 100u;
                        b = b + ((255u - b) * 38u) / 100u;
                        canvas.fillCircle(ox + 5, oy + 5, 2, (r << 16) | (g << 8) | b);
                    }
                } else {
                    canvas.fillRoundRect(ox + 1, oy + 1, 8, 8, 2, col);
                    if (lit >= 3) {
                        uint32_t r = ((col >> 16) & 0xFFu);
                        uint32_t g = ((col >> 8) & 0xFFu);
                        uint32_t b = (col & 0xFFu);
                        r = r + ((255u - r) * 35u) / 100u;
                        g = g + ((255u - g) * 35u) / 100u;
                        b = b + ((255u - b) * 35u) / 100u;
                        canvas.fillRoundRect(ox + 3, oy + 3, 4, 4, 1, (r << 16) | (g << 8) | b);
                    }
                }
            }
        }
    }
}

// Roboto has no Chinese glyphs: switch to efontCN as soon as the text contains a CJK character
static const lgfx::IFont* otaFont(const char* text) {
    for (const char* p = text; p && *p; ++p) {
        const uint8_t c = static_cast<uint8_t>(*p);
        if (c >= 0xE4 && c <= 0xE9) return &fonts::efontCN_16;
    }
    return UiFonts::label();
}

void RobotEyes::renderOta(M5Canvas& canvas, uint32_t bytesWritten, int8_t pct,
                          bool done, bool error, const char* subText, uint32_t nowMs) {
    canvas.fillSprite(EYE_BG);

    const float tSec = static_cast<float>(nowMs) * 0.001f;
    const int baseCy = 104;

    if (error) {
        // Worried / startled red eyes on OTA error
        const int shX = static_cast<int>(roundf(sinf(tSec * 28.0f) * 3.0f));
        const int lcx = SCREEN_CX - (EYE_SPACING / 2) + shX;
        const int rcx = SCREEN_CX + (EYE_SPACING / 2) + shX;
        drawEye(canvas, lcx, baseCy, 78, 98, Mood::NORMAL, BatteryTier::SCARED_RED, false);
        drawEye(canvas, rcx, baseCy, 78, 98, Mood::NORMAL, BatteryTier::SCARED_RED, true);
        applyPostStylePass(canvas, nowMs, BatteryTier::SCARED_RED);

        canvas.setTextDatum(middle_center);
        canvas.setFont(otaFont(subText));
        canvas.setTextColor(0xEF4444u);
        canvas.drawString(subText && subText[0] ? subText : "UPDATE ERROR", 160, 212);
        canvas.pushSprite(0, 0);
        return;
    }

    if (done) {
        // Joyful green smiling eyes + dancing celebration sparkles before reboot!
        const int bounceY = static_cast<int>(roundf(sinf(tSec * 9.0f) * 7.0f));
        const int lcx = SCREEN_CX - (EYE_SPACING / 2);
        const int rcx = SCREEN_CX + (EYE_SPACING / 2);
        drawEye(canvas, lcx, baseCy + bounceY, 88, 108, Mood::HAPPY, BatteryTier::CHARGING_GRN, false);
        drawEye(canvas, rcx, baseCy + bounceY, 88, 108, Mood::HAPPY, BatteryTier::CHARGING_GRN, true);

        // Celebration star-sparkles around the eyes
        for (int i = 0; i < 6; ++i) {
            const float ang = tSec * 3.2f + static_cast<float>(i) * 1.047f;
            const int sx = SCREEN_CX + static_cast<int>(cosf(ang) * 124.0f);
            const int sy = 96 + static_cast<int>(sinf(ang) * 62.0f);
            const uint32_t scol = (i % 2 == 0) ? 0x4ADE80u : 0xFEF08Au;
            canvas.drawFastHLine(sx - 5, sy, 11, scol);
            canvas.drawFastVLine(sx, sy - 5, 11, scol);
            canvas.fillCircle(sx, sy, 2, 0xFFFFFFu);
        }

        applyPostStylePass(canvas, nowMs, BatteryTier::CHARGING_GRN);

        // Full green progress bar + success label
        canvas.fillRoundRect(24, 192, 272, 12, 6, 0x0A331Bu);
        canvas.fillRoundRect(24, 192, 272, 12, 6, 0x22C55Eu);
        canvas.setTextDatum(middle_center);
        canvas.setFont(otaFont(subText));
        canvas.setTextColor(0x4ADE80u);
        canvas.drawString(subText && subText[0] ? subText : "UPDATE OK!", 160, 222);
        canvas.pushSprite(0, 0);
        return;
    }

    // Active Firmware Flashing:
    // 1. Glowing cyan/purple data packets streaming down into the top of the screen
    const uint32_t tStep = nowMs / 18UL;
    for (int i = 0; i < 10; ++i) {
        const int dx = 28 + ((i * 29 + 13) % 264);
        const int dy = static_cast<int>((tStep * (3 + (i % 3)) + static_cast<uint32_t>(i * 31)) % 178) - 10;
        const uint32_t dcol = (i % 3 == 0) ? 0xA78BFAu : 0x38BDF8u;
        canvas.fillRoundRect(dx, dy, 3, 9, 1, dcol);
    }

    // 2. Curious eyes tracking the progress bar left-to-right (or scanning smoothly if unknown %)
    float norm = (pct >= 0 && pct <= 100)
                     ? (static_cast<float>(pct) / 100.0f)
                     : (0.5f + 0.5f * sinf(tSec * 2.2f));
    const int gx = static_cast<int>(roundf((norm - 0.5f) * 68.0f));
    const int gy = 14 + static_cast<int>(roundf(sinf(tSec * 4.0f) * 3.0f));

    // Periodic lively blink every ~2.6 s
    const uint32_t bCyc = nowMs % 2600UL;
    float open = 1.0f;
    if (bCyc < 70UL) open = 1.0f - 0.90f * (static_cast<float>(bCyc) / 70.0f);
    else if (bCyc < 110UL) open = 0.10f;
    else if (bCyc < 190UL) open = 0.10f + 0.90f * (static_cast<float>(bCyc - 110UL) / 80.0f);

    const int eyeH = static_cast<int>(roundf(102.0f * open));
    const int lcx = SCREEN_CX - (EYE_SPACING / 2) + gx;
    const int rcx = SCREEN_CX + (EYE_SPACING / 2) + gx;

    drawEye(canvas, lcx, baseCy + gy, 80, eyeH, Mood::CURIOUS, BatteryTier::NORMAL, false);
    drawEye(canvas, rcx, baseCy + gy, 80, eyeH, Mood::CURIOUS, BatteryTier::NORMAL, true);

    applyPostStylePass(canvas, nowMs, BatteryTier::NORMAL);

    // 3. Sleek glowing progress bar & status text cleanly below the eyes (drawn AFTER matrix pass so text stays razor-sharp!)
    constexpr int BX = 24, BY = 190, BW = 272, BH = 14;
    canvas.fillRoundRect(BX, BY, BW, BH, 7, 0x0B1522u);
    canvas.drawRoundRect(BX, BY, BW, BH, 7, 0x334155u);
    if (pct >= 0 && pct <= 100) {
        const int fw = (static_cast<int>(pct) * (BW - 4)) / 100;
        if (fw > 2) {
            canvas.fillRoundRect(BX + 2, BY + 2, fw, BH - 4, 5, 0x38BDF8u);
            if (fw > 10) {
                canvas.fillRoundRect(BX + fw - 8, BY + 2, 8, BH - 4, 4, 0xA78BFAu);
            }
        }
    } else {
        const int segW = 68;
        const int segX = BX + 2 + static_cast<int>(norm * static_cast<float>(BW - 4 - segW));
        canvas.fillRoundRect(segX, BY + 2, segW, BH - 4, 5, 0x38BDF8u);
    }

    char lbl[44];
    if (subText && subText[0]) {
        snprintf(lbl, sizeof(lbl), "%s", subText);
    } else if (pct >= 0 && pct <= 100) {
        snprintf(lbl, sizeof(lbl), "FLASHING %d%%  (%.0f KB)",
                 static_cast<int>(pct), static_cast<float>(bytesWritten) / 1024.0f);
    } else {
        snprintf(lbl, sizeof(lbl), "FLASHING  %.0f KB", static_cast<float>(bytesWritten) / 1024.0f);
    }
    canvas.setTextDatum(middle_center);
    canvas.setFont(otaFont(subText));
    canvas.setTextColor(0x8CE8FFu);
    canvas.drawString(lbl, 160, 222);

    canvas.pushSprite(0, 0);
}
