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
    uint32_t halo;
    uint32_t ring;
    uint32_t waveDim;
    uint32_t waveMid;
    uint32_t waveBright;
};

constexpr WifiPalette WIFI_PAL_AP   = { 0x3B1D6Eu, 0xA855F7u, 0x2E1065u, 0x7E22CEu, 0xE9D5FFu }; // Hotspot: Purple
constexpr WifiPalette WIFI_PAL_STA  = { 0x064E3Bu, 0x22C55Eu, 0x052E16u, 0x16A34Au, 0xBBF7D0u }; // Station: Green
constexpr WifiPalette WIFI_PAL_WAIT = { 0x451A03u, 0xF59E0Bu, 0x3B1D02u, 0xB45309u, 0xFDE68Au }; // Connecting: Amber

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
                        Mood mood, BatteryTier tier, bool isRight,
                        WifiIndicator wifiInd, uint32_t nowMs) {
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

    const WifiPalette* wpal = getWifiPalette(wifiInd);
    if (wpal != nullptr) {
        // Color-coded glowing outline directly around each eye for active Wi-Fi
        uint32_t ringCol = wpal->ring;
        if (wifiInd == WifiIndicator::STA_WAIT) {
            ringCol = (((nowMs / 450) % 2) == 0) ? wpal->ring : wpal->waveMid;
        }
        if (h > 14) {
            canvas.fillRoundRect(x - 7, y - 7, w + 14, h + 14, r + 7, wpal->halo);
            canvas.fillRoundRect(x - 5, y - 5, w + 10, h + 10, r + 5, ringCol);
            // Crisp 2 px black gap so the Wi-Fi border stays unmistakable even on same-color eyes
            canvas.fillRoundRect(x - 2, y - 2, w + 4, h + 4, r + 2, EYE_BG);
        } else {
            canvas.fillRoundRect(x - 3, y - 3, w + 6, h + 6, r + 3, ringCol);
        }
    } else if (h > 14) {
        canvas.fillRoundRect(x - 3, y - 3, w + 6, h + 6, r + 3, pal->glowOut);
        canvas.fillRoundRect(x - 1, y - 1, w + 2, h + 2, r + 1, pal->glowMid);
    }
    canvas.fillRoundRect(x, y, w, h, r, pal->core);

    if (h <= 32) {
        return; // Mid-blink: keep blink slit clean
    }

    // Extra mask padding so eyebrows/smiles cleanly trim the 7 px Wi-Fi eye outline too
    const int pad = (wpal != nullptr) ? 10 : 4;

    if (tier == BatteryTier::CHARGING_GRN) {
        // Happy smiling crescent eyes while charging!
        if (h > 46) {
            const int smileLift = (mood == Mood::HAPPY) ? 34 : 24;
            const int cutR = w / 2 + 16;
            canvas.fillCircle(cx, y + h + cutR - smileLift, cutR, EYE_BG);
        }
    } else if (tier == BatteryTier::GRUMPY_YEL) {
        // Moderately angry V-brows (\  /)
        const int outerDrop = h / 14;
        const int innerCut  = (h * 27) / 100;
        canvas.fillRect(x - pad, y - pad, w + pad * 2, outerDrop + pad, EYE_BG);
        if (!isRight) {
            canvas.fillTriangle(x - pad, y + outerDrop,
                                x + w + pad, y + outerDrop,
                                x + w + pad, y + innerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - pad, y + outerDrop,
                                x + w + pad, y + outerDrop,
                                x - pad, y + innerCut, EYE_BG);
        }
    } else if (tier == BatteryTier::ANGRY_RED) {
        // Noticeably angrier steeper V-brows (\  /) + subtle lower scowl
        const int outerDrop = h / 9;
        const int innerCut  = (h * 42) / 100;
        canvas.fillRect(x - pad, y - pad, w + pad * 2, outerDrop + pad, EYE_BG);
        if (!isRight) {
            canvas.fillTriangle(x - pad, y + outerDrop,
                                x + w + pad, y + outerDrop,
                                x + w + pad, y + innerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - pad, y + outerDrop,
                                x + w + pad, y + outerDrop,
                                x - pad, y + innerCut, EYE_BG);
        }
        const int botCut = h / 11;
        canvas.fillRect(x - pad, y + h - botCut, w + pad * 2, botCut + pad + 1, EYE_BG);
    } else if (tier == BatteryTier::SCARED_RED) {
        // Scared / anxious inverted-V brows (/  \)
        const int outerCut = (h * 34) / 100;
        if (!isRight) {
            canvas.fillTriangle(x - pad, y - pad,
                                x + w + pad, y - pad,
                                x - pad, y + outerCut, EYE_BG);
        } else {
            canvas.fillTriangle(x - pad, y - pad,
                                x + w + pad, y - pad,
                                x + w + pad, y + outerCut, EYE_BG);
        }
    } else if (mood == Mood::HAPPY && h > 50) {
        const int cutR = w / 2 + 16;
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

    // Slightly wider eye spacing when Wi-Fi outline is active so the 7 px rings never collide
    const int spacing = hasWifi ? (EYE_SPACING + 8) : EYE_SPACING;
    const int baseCy  = hasWifi ? (SCREEN_CY + 14) : SCREEN_CY;

    const int leftCx  = SCREEN_CX - (spacing / 2) + gx;
    const int rightCx = SCREEN_CX + (spacing / 2) + gx;
    const int eyeCy   = baseCy + gy;

    drawEye(canvas, leftCx, eyeCy, leftW, leftH, _mood, tier, false, wifiInd, nowMs);
    drawEye(canvas, rightCx, eyeCy, rightW, rightH, _mood, tier, true, wifiInd, nowMs);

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
