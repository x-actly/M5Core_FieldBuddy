#include "robot_eyes.h"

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

RobotEyes::BatteryTier RobotEyes::classifyBattery(int32_t batteryPct, bool isCharging) {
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

    _nextGazeMs = nowMs + static_cast<uint32_t>(
        tier == BatteryTier::ANGRY_RED ? random(900, 2200) : random(1100, 3200)
    );
}

void RobotEyes::scheduleNextBlink(uint32_t nowMs, BatteryTier tier) {
    if (tier == BatteryTier::SCARED_RED) {
        _nextBlinkMs = nowMs + static_cast<uint32_t>(random(1200, 2800));
    } else {
        _nextBlinkMs = nowMs + static_cast<uint32_t>(random(2400, 5600));
    }
}

void RobotEyes::updateAnimation(uint32_t nowMs, BatteryTier tier) {
    float dt = static_cast<float>(nowMs - _lastUpdateMs) / 1000.0f;
    if (dt < 0.001f) dt = 0.001f;
    if (dt > 0.1f) dt = 0.1f;
    _lastUpdateMs = nowMs;

    if (static_cast<int32_t>(nowMs - _nextGazeMs) >= 0) {
        scheduleNextGaze(nowMs, tier);
    }

    const float speed = (tier == BatteryTier::SCARED_RED) ? 15.0f : 11.5f;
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

    const EyePalette* pal = &PAL_CYAN;
    switch (tier) {
        case BatteryTier::CHARGING_GRN: pal = &PAL_GREEN;  break;
        case BatteryTier::GRUMPY_YEL:   pal = &PAL_YELLOW; break;
        case BatteryTier::ANGRY_RED:    pal = &PAL_RED;    break;
        case BatteryTier::SCARED_RED:   pal = &PAL_SCARED; break;
        case BatteryTier::NORMAL:
        default:                        pal = &PAL_CYAN;   break;
    }

    if (h > 14) {
        canvas.fillRoundRect(x - 3, y - 3, w + 6, h + 6, r + 3, pal->glowOut);
        canvas.fillRoundRect(x - 1, y - 1, w + 2, h + 2, r + 1, pal->glowMid);
    }
    canvas.fillRoundRect(x, y, w, h, r, pal->core);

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
    const EyePalette* pal = &PAL_CYAN;
    switch (tier) {
        case BatteryTier::CHARGING_GRN: pal = &PAL_GREEN;  break;
        case BatteryTier::GRUMPY_YEL:   pal = &PAL_YELLOW; break;
        case BatteryTier::ANGRY_RED:    pal = &PAL_RED;    break;
        case BatteryTier::SCARED_RED:   pal = &PAL_SCARED; break;
        case BatteryTier::NORMAL:
        default:                        pal = &PAL_CYAN;   break;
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
        canvas.setFont((i == 0) ? &fonts::Font2 : &fonts::Font4);
        canvas.setTextColor(col);
        if (zy > 14 && zx < 306) {
            canvas.drawString(zChars[i], zx, zy);
        }
    }
}

void RobotEyes::render(M5Canvas& canvas, uint32_t nowMs, int32_t batteryPct,
                       bool isCharging, bool sleeping, WifiIndicator wifiInd) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);

    canvas.fillSprite(EYE_BG);

    if (sleeping) {
        drawSleepingEyes(canvas, nowMs, tier);

        // Still show critical <= 5% pulsing battery warning even while snoozing
        if (tier == BatteryTier::SCARED_RED && batteryPct >= 0) {
            int32_t pct = batteryPct;
            if (pct > 5) pct = 5;
            char batBuf[12];
            snprintf(batBuf, sizeof(batBuf), "%ld%%", static_cast<long>(pct));
            const uint32_t txtCol = (((nowMs / 450) % 2) == 0) ? 0xFF453Au : 0x7A1814u;
            canvas.setTextDatum(top_right);
            canvas.setFont(&fonts::Font2);
            canvas.setTextColor(txtCol);
            canvas.drawString(batBuf, 314, 6);
        }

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

    const bool hasWifi = (wifiInd != WifiIndicator::OFF);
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

    if (hasWifi) {
        drawWifiWaves(canvas, SCREEN_CX + (gx / 3), 42, wifiInd, nowMs);
    }

    // Top-right battery % display ONLY when battery <= 5% (and not charging)
    if (tier == BatteryTier::SCARED_RED && batteryPct >= 0) {
        int32_t pct = batteryPct;
        if (pct > 5) pct = 5;

        char batBuf[12];
        snprintf(batBuf, sizeof(batBuf), "%ld%%", static_cast<long>(pct));

        // Gentle urgent pulse at <= 5%
        const uint32_t txtCol = (((nowMs / 450) % 2) == 0) ? 0xFF453Au : 0x7A1814u;

        canvas.setTextDatum(top_right);
        canvas.setFont(&fonts::Font2);
        canvas.setTextColor(txtCol);
        canvas.drawString(batBuf, 314, 6);
    }

    canvas.pushSprite(0, 0);
}

namespace {

const EyePalette* paletteForTier(int tierIdx) {
    switch (tierIdx) {
        case 1: return &PAL_GREEN;  // CHARGING_GRN
        case 2: return &PAL_YELLOW; // GRUMPY_YEL
        case 3: return &PAL_RED;    // ANGRY_RED
        case 4: return &PAL_SCARED; // SCARED_RED
        case 0:
        default: return &PAL_CYAN;  // NORMAL
    }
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
    canvas.setFont(&fonts::Font2);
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
    const EyePalette* pal = paletteForTier(static_cast<int>(tier));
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

        // Subtle FieldBuddy signature at bottom during boot wink
        if (el >= 220UL) {
            const uint32_t sigCol = (el < 420UL) ? pal->glowOut : pal->glowMid;
            canvas.setTextDatum(bottom_center);
            canvas.setFont(&fonts::Font2);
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

void RobotEyes::playSnoozeWake(M5Canvas& canvas, int32_t batteryPct, bool isCharging,
                               uint8_t fromBrightness, uint8_t toBrightness) {
    const BatteryTier tier = classifyBattery(batteryPct, isCharging);
    const EyePalette* pal = paletteForTier(static_cast<int>(tier));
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
    const EyePalette* pal = paletteForTier(static_cast<int>(tier));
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
                canvas.setFont(&fonts::Font4);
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

        canvas.pushSprite(0, 0);
        delay(24);
    }

    canvas.fillSprite(EYE_BG);
    canvas.pushSprite(0, 0);
    M5.Display.setBrightness(0);
}
