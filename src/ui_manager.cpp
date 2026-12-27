#include "ui_manager.h"

#include <Arduino.h>
#include <math.h>
#include <stdio.h>

namespace {

// RGB888 High-Contrast Dark FPV Field Theme
constexpr uint32_t COL_BG        = 0x000000u;
constexpr uint32_t COL_CARD      = 0x121820u;
constexpr uint32_t COL_BORDER    = 0x334155u;
constexpr uint32_t COL_TEXT      = 0xF8FAFCu;
constexpr uint32_t COL_MUTED     = 0x94A3B8u;
constexpr uint32_t COL_CYAN      = 0x38BDF8u;
constexpr uint32_t COL_CYAN_DK   = 0x0C2D48u;
constexpr uint32_t COL_ICE       = 0x8CE8FFu;
constexpr uint32_t COL_PURPLE    = 0xA78BFAu;
constexpr uint32_t COL_PURPLE_DK = 0x241B4Bu;
constexpr uint32_t COL_GREEN     = 0x22C55Eu;
constexpr uint32_t COL_GREEN_DK  = 0x0A331Bu;
constexpr uint32_t COL_AMBER     = 0xF59E0Bu;
constexpr uint32_t COL_AMBER_DK  = 0x3D2605u;
constexpr uint32_t COL_RED       = 0xEF4444u;
constexpr uint32_t COL_RED_DK    = 0x3F1215u;
constexpr uint32_t COL_BTN_OFF   = 0x1E293Bu;

// Header left button hitbox
constexpr int HDR_BTN_X = 4;
constexpr int HDR_BTN_Y = 3;
constexpr int HDR_BTN_W = 64;
constexpr int HDR_BTN_H = 26;

// Dashboard button hitboxes
constexpr int BTN_Y  = 170;
constexpr int BTN_H  = 64;
constexpr int BTN_W  = 98;
constexpr int BTN1_X = 6;
constexpr int BTN2_X = 111;
constexpr int BTN3_X = 216;

constexpr int STRIP_Y = 122;
constexpr int STRIP_H = 42;

bool hitRect(int16_t tx, int16_t ty, int x, int y, int w, int h) {
    return (tx >= x && tx <= (x + w) && ty >= y && ty <= (y + h));
}

// Unified UTF-8 font helpers (supports DE äöüß, EN, ES áéíóúñ, ZH 中文)
const lgfx::IFont* fontSmall() { return &fonts::efontCN_12; }
const lgfx::IFont* fontMed()   { return &fonts::efontCN_16; }

} // namespace

bool UiManager::begin(uint8_t brightness, bool flipped) {
    M5.Display.setRotation(flipped ? 2 : 0);
    M5.Display.setBrightness(brightness);
    M5.Display.fillScreen(COL_BG);

    _canvas.setColorDepth(16);
    if (!_canvas.createSprite(320, 240)) {
        _ready = false;
        return false;
    }

    _canvas.setTextWrap(false);
    _ready = true;
    return true;
}

void UiManager::setBrightness(uint8_t brightness) {
    M5.Display.setBrightness(brightness);
}

void UiManager::setRotationFlipped(bool flipped) {
    M5.Display.setRotation(flipped ? 2 : 0);
}

void UiManager::formatBytes(uint64_t bytes, char* out, size_t outSize) {
    if (bytes < 1024ULL) {
        snprintf(out, outSize, "%llu B", static_cast<unsigned long long>(bytes));
    } else if (bytes < 1024ULL * 1024ULL) {
        snprintf(out, outSize, "%.1f KB", static_cast<double>(bytes) / 1024.0);
    } else if (bytes < 1024ULL * 1024ULL * 1024ULL) {
        snprintf(out, outSize, "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else {
        snprintf(out, outSize, "%.1f GB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    }
}

void UiManager::formatBytesShort(uint64_t bytes, char* out, size_t outSize) {
    if (bytes < 1024ULL) {
        snprintf(out, outSize, "%lluB", static_cast<unsigned long long>(bytes));
    } else if (bytes < 1024ULL * 1024ULL) {
        snprintf(out, outSize, "%.0fK", static_cast<double>(bytes) / 1024.0);
    } else {
        snprintf(out, outSize, "%.1fM", static_cast<double>(bytes) / (1024.0 * 1024.0));
    }
}

void UiManager::drawHeader(const UiState& s, const char* title, bool showMenuBtn, bool backDisabled) {
    const auto& tr = getUiStrings(s.sysCfg.language);

    _canvas.fillRect(0, 0, 320, 32, COL_CARD);
    _canvas.drawFastHLine(0, 32, 320, COL_BORDER);

    // Left navigation pill
    uint32_t pillFill   = backDisabled ? COL_CARD : (showMenuBtn ? COL_CYAN_DK : COL_BTN_OFF);
    uint32_t pillBorder = backDisabled ? COL_BORDER : (showMenuBtn ? COL_CYAN : COL_MUTED);
    uint32_t pillText   = backDisabled ? COL_BORDER : (showMenuBtn ? COL_CYAN : COL_TEXT);

    _canvas.fillRoundRect(HDR_BTN_X, HDR_BTN_Y, HDR_BTN_W, HDR_BTN_H, 6, pillFill);
    _canvas.drawRoundRect(HDR_BTN_X, HDR_BTN_Y, HDR_BTN_W, HDR_BTN_H, 6, pillBorder);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(pillText);
    _canvas.drawString(showMenuBtn ? tr.btnMenu : tr.btnBack,
                       HDR_BTN_X + HDR_BTN_W / 2, HDR_BTN_Y + HDR_BTN_H / 2);

    // Title
    _canvas.setTextDatum(middle_left);
    _canvas.setFont(fontMed());
    _canvas.setTextColor(COL_CYAN);
    _canvas.drawString(title, 74, 16);

    // Small Wi-Fi badge if Web-UI is active
    if (s.wifiMode != AppConfig::WifiMode::OFF) {
        const bool wOk = s.wifiConnected;
        _canvas.fillRoundRect(194, 8, 22, 16, 4, wOk ? COL_PURPLE_DK : COL_AMBER_DK);
        _canvas.drawRoundRect(194, 8, 22, 16, 4, wOk ? COL_PURPLE : COL_AMBER);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(wOk ? COL_PURPLE : COL_AMBER);
        _canvas.drawString(s.wifiMode == AppConfig::WifiMode::HOTSPOT ? "AP" : "WF", 205, 16);
    }

    // Small SD badge if mounted
    if (s.sdMounted) {
        _canvas.fillRoundRect(220, 8, 24, 16, 4, COL_GREEN_DK);
        _canvas.drawRoundRect(220, 8, 24, 16, 4, COL_GREEN);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_GREEN);
        _canvas.drawString("SD", 232, 16);
    }

    // Battery indicator on right
    int32_t pct = s.batteryPct;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;

    uint32_t batCol = COL_GREEN;
    if (pct <= 20) batCol = COL_RED;
    else if (pct <= 45) batCol = COL_AMBER;

    const int bx = 286;
    const int by = 9;
    _canvas.drawRect(bx, by, 24, 14, COL_MUTED);
    _canvas.fillRect(bx + 24, by + 4, 3, 6, COL_MUTED);
    int fillW = (pct * 20) / 100;
    if (fillW > 0) {
        _canvas.fillRect(bx + 2, by + 2, fillW, 10, batCol);
    }

    char batTxt[12];
    snprintf(batTxt, sizeof(batTxt), "%s%ld%%", s.isCharging ? "+" : "", static_cast<long>(pct));
    _canvas.setTextDatum(middle_right);
    _canvas.setFont(&fonts::Font0);
    _canvas.setTextColor(s.isCharging ? COL_CYAN : COL_TEXT);
    _canvas.drawString(batTxt, bx - 4, 16);
}

void UiManager::drawFcCard(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    const int x = 6, y = 38, w = 151, h = 78;

    uint32_t borderCol = s.fcConnected ? COL_GREEN : COL_BORDER;
    _canvas.fillRoundRect(x, y, w, h, 8, COL_CARD);
    _canvas.drawRoundRect(x, y, w, h, 8, borderCol);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_MUTED);
    if (s.fcConnected && s.fcHasVersion) {
        _canvas.drawString("FC", x + 8, y + 5);
        _canvas.setTextDatum(top_right);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_CYAN);
        _canvas.drawString(s.fcVersion, x + w - 7, y + 7);
        _canvas.setTextDatum(top_left);
    } else {
        _canvas.drawString("FC (USB-OTG)", x + 8, y + 5);
    }

    uint32_t pillFill = s.fcConnected ? COL_GREEN_DK : COL_BTN_OFF;
    uint32_t pillCol  = s.fcConnected ? COL_GREEN : COL_AMBER;
    _canvas.fillRoundRect(x + 8, y + 21, 90, 18, 4, pillFill);
    _canvas.drawRoundRect(x + 8, y + 21, 90, 18, 4, pillCol);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(pillCol);
    _canvas.drawString(s.fcConnected ? tr.lblConnected : tr.lblWaiting, x + 53, y + 30);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_TEXT);

    char line1[24];
    const char* boardTxt = s.fcConnected
                               ? (s.fcHasTarget ? s.fcTarget : s.fcName)
                               : s.fcStatus;
    snprintf(line1, sizeof(line1), "%.19s", boardTxt);
    _canvas.drawString(line1, x + 8, y + 44);

    _canvas.setFont(&fonts::Font0);
    if (s.fcConnected) {
        if (s.fcHasMcu) {
            char mcuLine[26];
            snprintf(mcuLine, sizeof(mcuLine), "MCU: %.16s", s.fcMcu);
            _canvas.setTextColor(COL_CYAN);
            _canvas.drawString(mcuLine, x + 8, y + 63);
        } else {
            char vidPid[24];
            snprintf(vidPid, sizeof(vidPid), "VID:%04X PID:%04X", s.fcVid, s.fcPid);
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString(vidPid, x + 8, y + 63);
        }
    } else {
        char diagLine[28];
        snprintf(diagLine, sizeof(diagLine), "VBUS:%.1fV DEV:%d",
                 static_cast<float>(s.vbusMv > 0 ? s.vbusMv : 0) / 1000.0f,
                 s.usbDevCount);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(diagLine, x + 8, y + 63);
    }
}

void UiManager::drawWirelessCard(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    const int x = 163, y = 38, w = 151, h = 78;

    const uint32_t borderCol = s.wirelessClientConnected ? COL_GREEN : COL_CYAN;
    _canvas.fillRoundRect(x, y, w, h, 8, COL_CARD);
    _canvas.drawRoundRect(x, y, w, h, 8, borderCol);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_CYAN);
    _canvas.drawString("BLUETOOTH BLE", x + 8, y + 5);

    uint32_t pillFill = s.wirelessClientConnected ? COL_GREEN_DK : COL_CYAN_DK;
    uint32_t pillCol  = s.wirelessClientConnected ? COL_GREEN : COL_CYAN;
    const char* pillTxt = tr.lblAdvertising;
    if (s.wirelessClientConnected && s.bleSubscribed) pillTxt = tr.lblActive;
    else if (s.wirelessClientConnected) pillTxt = tr.lblLinked;

    _canvas.fillRoundRect(x + 8, y + 21, 96, 18, 4, pillFill);
    _canvas.drawRoundRect(x + 8, y + 21, 96, 18, 4, pillCol);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(pillCol);
    _canvas.drawString(pillTxt, x + 56, y + 30);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_TEXT);
    char nameBuf[22];
    snprintf(nameBuf, sizeof(nameBuf), "%.19s", s.bleName);
    _canvas.drawString(nameBuf, x + 8, y + 44);

    _canvas.setFont(&fonts::Font0);
    if (s.wifiMode != AppConfig::WifiMode::OFF && s.wifiConnected && s.wifiIp[0]) {
        char webBuf[26];
        snprintf(webBuf, sizeof(webBuf), "Web: %.17s", s.wifiIp);
        _canvas.setTextColor(COL_PURPLE);
        _canvas.drawString(webBuf, x + 8, y + 63);
    } else if (s.wirelessClientConnected) {
        char subBuf[26];
        snprintf(subBuf, sizeof(subBuf), "NUS BLE | MTU %u", s.bleMtu);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(subBuf, x + 8, y + 63);
    } else {
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("Nordic UART (MSP)", x + 8, y + 63);
    }
}

void UiManager::drawTelemetryStrip(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    const int x = 6, y = STRIP_Y, w = 308, h = STRIP_H;

    _canvas.fillRoundRect(x, y, w, h, 8, COL_CARD);
    _canvas.drawRoundRect(x, y, w, h, 8, COL_BORDER);

    struct Cell {
        const char* label;
        char value[18];
        uint32_t color;
        bool isTraffic;
    };

    Cell cells[5];
    int count = 0;

    if (s.telemCfg.showFcTemp) {
        cells[count].label = "TEMP";
        cells[count].isTraffic = false;
        if (s.fcConnected && s.fcTempValid) {
            snprintf(cells[count].value, sizeof(cells[count].value), "%dC", static_cast<int>(s.fcTempC));
            if (s.fcTempC >= 75)      cells[count].color = COL_RED;
            else if (s.fcTempC >= 55) cells[count].color = COL_AMBER;
            else                      cells[count].color = COL_GREEN;
        } else {
            snprintf(cells[count].value, sizeof(cells[count].value), "--C");
            cells[count].color = COL_MUTED;
        }
        count++;
    }

    if (s.telemCfg.showVbat) {
        cells[count].label = "VBAT";
        cells[count].isTraffic = false;
        if (s.fcConnected && s.vbatValid && s.vbatV > 0.5f) {
            snprintf(cells[count].value, sizeof(cells[count].value), "%.1fV", s.vbatV);
            cells[count].color = COL_GREEN;
            if (s.cellCount > 0) {
                float perCell = s.vbatV / static_cast<float>(s.cellCount);
                if (perCell < 3.55f) cells[count].color = COL_RED;
                else if (perCell < 3.72f) cells[count].color = COL_AMBER;
            }
        } else {
            snprintf(cells[count].value, sizeof(cells[count].value), "-- V");
            cells[count].color = COL_MUTED;
        }
        count++;
    }

    if (s.telemCfg.showCpuLoad) {
        cells[count].label = "CPU";
        cells[count].isTraffic = false;
        if (s.fcConnected && s.cpuValid) {
            snprintf(cells[count].value, sizeof(cells[count].value), "%u%%", s.cpuLoadPct);
            cells[count].color = (s.cpuLoadPct >= 80) ? COL_RED : (s.cpuLoadPct >= 55 ? COL_AMBER : COL_CYAN);
        } else {
            snprintf(cells[count].value, sizeof(cells[count].value), "--%%");
            cells[count].color = COL_MUTED;
        }
        count++;
    }

    if (s.telemCfg.showVtxInfo) {
        cells[count].label = "VTX";
        cells[count].isTraffic = false;
        if (s.fcConnected && s.vtxValid) {
            snprintf(cells[count].value, sizeof(cells[count].value), "%.8s", s.vtxLabel);
            cells[count].color = s.vtxPitMode ? COL_AMBER : COL_PURPLE;
        } else {
            snprintf(cells[count].value, sizeof(cells[count].value), "--");
            cells[count].color = COL_MUTED;
        }
        count++;
    }

    if (s.telemCfg.showTraffic) {
        cells[count].label = "RX/TX";
        cells[count].isTraffic = true;
        char rxS[10], txS[10];
        formatBytesShort(s.rxBytes, rxS, sizeof(rxS));
        formatBytesShort(s.txBytes, txS, sizeof(txS));
        snprintf(cells[count].value, sizeof(cells[count].value), "%s/%s", rxS, txS);
        cells[count].color = (s.rxActive || s.txActive) ? COL_GREEN : COL_TEXT;
        count++;
    }

    if (count == 0) {
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(tr.telemHiddenHint, x + w / 2, y + h / 2);
        return;
    }

    if (count == 1 && cells[0].isTraffic) {
        char rxStr[20], txStr[20];
        formatBytes(s.rxBytes, rxStr, sizeof(rxStr));
        formatBytes(s.txBytes, txStr, sizeof(txStr));

        _canvas.fillCircle(x + 16, y + h / 2, 5, s.rxActive ? COL_GREEN : COL_BTN_OFF);
        _canvas.drawCircle(x + 16, y + h / 2, 5, COL_GREEN);
        _canvas.setTextDatum(middle_left);
        _canvas.setFont(&fonts::Font2);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("RX:", x + 28, y + h / 2);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(rxStr, x + 56, y + h / 2);

        _canvas.drawFastVLine(x + w / 2, y + 7, h - 14, COL_BORDER);

        const int txBase = x + w / 2 + 16;
        _canvas.fillCircle(txBase, y + h / 2, 5, s.txActive ? COL_CYAN : COL_BTN_OFF);
        _canvas.drawCircle(txBase, y + h / 2, 5, COL_CYAN);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("TX:", txBase + 12, y + h / 2);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(txStr, txBase + 40, y + h / 2);
        return;
    }

    const int cellW = w / count;
    for (int i = 0; i < count; ++i) {
        int cx = x + i * cellW;
        if (i > 0) {
            _canvas.drawFastVLine(cx, y + 6, h - 12, COL_BORDER);
        }

        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(cells[i].label, cx + cellW / 2, y + 11);

        if (count >= 5 || (count >= 4 && cells[i].isTraffic)) {
            _canvas.setFont(&fonts::Font0);
        } else {
            _canvas.setFont(&fonts::Font2);
        }
        _canvas.setTextColor(cells[i].color);
        _canvas.drawString(cells[i].value, cx + cellW / 2, y + 29);
    }
}

void UiManager::drawButton(int x, int y, int w, int h,
                           const char* topLabel, const char* mainLabel,
                           uint32_t fillColor, uint32_t borderColor, uint32_t textColor) {
    _canvas.fillRoundRect(x, y, w, h, 8, fillColor);
    _canvas.drawRoundRect(x, y, w, h, 8, borderColor);

    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_MUTED);
    _canvas.drawString(topLabel, x + w / 2, y + h / 3 - 2);

    _canvas.setFont(fontMed());
    _canvas.setTextColor(textColor);
    _canvas.drawString(mainLabel, x + w / 2, y + (h * 2) / 3 + 2);
}

void UiManager::drawDashboardButtons(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);

    // Bottom left: ELRS / RX Bind Mode (MSP2_BETAFLIGHT_BIND + live RXLOSS confirmation)
    const bool canBind = s.fcConnected && !s.wirelessClientConnected;
    uint32_t bindFill = COL_BTN_OFF;
    uint32_t bindBd   = COL_BORDER;
    uint32_t bindTxt  = COL_MUTED;
    char bindTop[16];
    const char* bindMain = tr.btnElrsMain;
    snprintf(bindTop, sizeof(bindTop), "%s", tr.btnElrsTop);

    if (s.fcConnected && s.elrsBindState == ElrsBindState::BOUND) {
        bindFill = COL_GREEN_DK;
        bindBd   = COL_GREEN;
        bindTxt  = COL_GREEN;
        bindMain = tr.btnElrsBound;
    } else if (s.fcConnected && s.elrsBindState == ElrsBindState::BINDING) {
        bindFill = COL_CYAN_DK;
        bindBd   = COL_CYAN;
        bindTxt  = COL_CYAN;
        snprintf(bindTop, sizeof(bindTop), "ELRS %us", static_cast<unsigned>(s.elrsBindSecLeft));
        bindMain = tr.btnElrsActive;
    } else if (canBind) {
        bindFill = COL_PURPLE_DK;
        bindBd   = COL_PURPLE;
        bindTxt  = COL_PURPLE;
    }
    drawButton(BTN1_X, BTN_Y, BTN_W, BTN_H, bindTop, bindMain, bindFill, bindBd, bindTxt);

    // Bottom center (permanent): GPS Warm-Up shortcut + live active status
    if (s.gpsWarmupActive) {
        char topBuf[16];
        char mainBuf[16];
        uint32_t mins = s.gpsElapsedSec / 60;
        uint32_t secs = s.gpsElapsedSec % 60;
        snprintf(topBuf, sizeof(topBuf), "GPS %02lu:%02lu",
                 static_cast<unsigned long>(mins), static_cast<unsigned long>(secs));

        const bool locked = s.fcConnected && s.gpsValid && s.gpsFixType >= 1 && s.gpsNumSat >= 8;
        uint32_t fillCol = 0x0B2B38u;
        uint32_t bdCol   = COL_ICE;
        uint32_t txCol   = COL_ICE;

        if (locked) {
            snprintf(mainBuf, sizeof(mainBuf), "%u SATS!", static_cast<unsigned>(s.gpsNumSat));
            fillCol = COL_GREEN_DK; bdCol = COL_GREEN; txCol = COL_GREEN;
        } else if (s.fcConnected && s.gpsNumSat > 0) {
            snprintf(mainBuf, sizeof(mainBuf), "%u SATS", static_cast<unsigned>(s.gpsNumSat));
            fillCol = COL_CYAN_DK; bdCol = COL_CYAN; txCol = COL_CYAN;
        } else if (s.fcConnected && s.gpsMaxSat > 0) {
            snprintf(mainBuf, sizeof(mainBuf), "0 (M%u)", static_cast<unsigned>(s.gpsMaxSat));
            fillCol = COL_AMBER_DK; bdCol = COL_AMBER; txCol = COL_AMBER;
        } else {
            snprintf(mainBuf, sizeof(mainBuf), "0 SATS");
            fillCol = 0x0B2B38u; bdCol = COL_ICE; txCol = COL_ICE;
        }

        drawButton(BTN2_X, BTN_Y, BTN_W, BTN_H, topBuf, mainBuf, fillCol, bdCol, txCol);
    } else {
        drawButton(BTN2_X, BTN_Y, BTN_W, BTN_H, tr.menuGps, tr.menuGpsSub,
                   0x0B2B38u, COL_ICE, COL_ICE);
    }

    // Bottom right: 5V OTG Output
    drawButton(
        BTN3_X, BTN_Y, BTN_W, BTN_H,
        tr.btnOtgTop,
        s.otgPowerOn ? tr.lblOn : tr.lblOff,
        s.otgPowerOn ? COL_AMBER_DK : COL_BTN_OFF,
        s.otgPowerOn ? COL_AMBER : COL_BORDER,
        s.otgPowerOn ? COL_AMBER : COL_MUTED
    );
}

void UiManager::drawDashboard(const UiState& s) {
    drawHeader(s, "FIELDBUDDY", true);
    drawFcCard(s);
    drawWirelessCard(s);
    drawTelemetryStrip(s);
    drawDashboardButtons(s);
}

void UiManager::drawMainMenu(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrMenu, false);

    // Balanced 3x2 grid: Bridge, Blackbox, Weather / SD-Card, Telemetry, System
    struct Tile {
        int x, y, w, h;
        const char* title;
        const char* sub;
        uint32_t fill, border, text;
    };

    char wxSub[20];
    uint32_t wxFill = 0x0B2B38u;
    uint32_t wxBd   = COL_ICE;
    uint32_t wxTxt  = COL_ICE;
    if (s.weather.valid) {
        snprintf(wxSub, sizeof(wxSub), "%.0fC %s", s.weather.tempC,
                 (s.weather.rating == FpvFlightRating::GOOD) ? "OK"
                 : (s.weather.rating == FpvFlightRating::CAUTION ? "!" : "!!"));
        if (s.weather.rating == FpvFlightRating::GOOD) {
            wxFill = COL_GREEN_DK; wxBd = COL_GREEN; wxTxt = COL_GREEN;
        } else if (s.weather.rating == FpvFlightRating::CAUTION) {
            wxFill = COL_AMBER_DK; wxBd = COL_AMBER; wxTxt = COL_AMBER;
        } else if (s.weather.rating == FpvFlightRating::WARN) {
            wxFill = COL_RED_DK; wxBd = COL_RED; wxTxt = COL_RED;
        }
    } else {
        snprintf(wxSub, sizeof(wxSub), "%s", tr.menuWeatherSub);
    }

    const Tile tiles[6] = {
        {  8,  42, 96, 88, tr.menuBridge,   tr.menuBridgeSub,   COL_CYAN_DK,   COL_CYAN,   COL_CYAN   },
        {112,  42, 96, 88, tr.menuBlackbox, tr.menuBlackboxSub, COL_GREEN_DK,  COL_GREEN,  COL_GREEN  },
        {216,  42, 96, 88, tr.menuWeather,  wxSub,              wxFill,        wxBd,       wxTxt      },
        {  8, 140, 96, 88, tr.menuSd,       s.sdMounted ? tr.menuSdOk : tr.menuSdNone,
                                                                COL_AMBER_DK,  COL_AMBER,  COL_AMBER  },
        {112, 140, 96, 88, tr.menuTelem,    tr.menuTelemSub,    COL_PURPLE_DK, COL_PURPLE, COL_PURPLE },
        {216, 140, 96, 88, tr.menuSystem,   tr.menuSystemSub,   COL_BTN_OFF,   COL_BORDER, COL_TEXT   },
    };

    for (const auto& t : tiles) {
        _canvas.fillRoundRect(t.x, t.y, t.w, t.h, 10, t.fill);
        _canvas.drawRoundRect(t.x, t.y, t.w, t.h, 10, t.border);

        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(t.text);
        _canvas.drawString(t.title, t.x + t.w / 2, t.y + 34);

        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(t.sub, t.x + t.w / 2, t.y + 62);
    }
}

void UiManager::drawBlackboxScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    const bool busy = (s.bblState == BlackboxState::DOWNLOADING || s.bblState == BlackboxState::ERASING);
    drawHeader(s, tr.hdrBlackbox, false, busy);

    _canvas.fillRoundRect(8, 38, 304, 98, 8, COL_CARD);
    _canvas.drawRoundRect(8, 38, 304, 98, 8, busy ? COL_CYAN : COL_BORDER);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());

    // Line 1 (left side, leaves space for live FC Temp badge on right): FC Dataflash
    char fcLine[48];
    if (!s.fcConnected) {
        snprintf(fcLine, sizeof(fcLine), "%s", tr.bblFcNone);
        _canvas.setTextColor(COL_AMBER);
    } else if (!s.flashValid) {
        snprintf(fcLine, sizeof(fcLine), "%s", tr.bblFcReading);
        _canvas.setTextColor(COL_MUTED);
    } else if (!s.flashSupported || s.flashTotalBytes == 0) {
        snprintf(fcLine, sizeof(fcLine), "%s", tr.bblFcNoFlash);
        _canvas.setTextColor(COL_AMBER);
    } else {
        char usedS[16], totS[16];
        formatBytes(s.flashUsedBytes, usedS, sizeof(usedS));
        formatBytes(s.flashTotalBytes, totS, sizeof(totS));
        snprintf(fcLine, sizeof(fcLine), "FC: %s / %s", usedS, totS);
        _canvas.setTextColor(COL_TEXT);
    }
    _canvas.drawString(fcLine, 16, 46);

    // Line 2 (left side): MicroSD
    char sdLine[48];
    if (s.sdMounted) {
        char freeS[16];
        formatBytes(s.sdFreeBytes, freeS, sizeof(freeS));
        snprintf(sdLine, sizeof(sdLine), "SD: %s (%u BBL)", freeS, s.sdBblCount);
        _canvas.setTextColor(COL_GREEN);
    } else {
        snprintf(sdLine, sizeof(sdLine), "%s", tr.bblSdNone);
        _canvas.setTextColor(COL_RED);
    }
    _canvas.drawString(sdLine, 16, 66);

    // Live color-coded FC Temperature pill on the right (always visible during Blackbox download!)
    {
        const int tx = 232, ty = 42, tw = 74, th = 42;
        char tempStr[12];
        uint32_t tFill = COL_BG, tBorder = COL_BORDER, tCol = COL_MUTED;
        if (s.fcConnected && s.fcTempValid) {
            snprintf(tempStr, sizeof(tempStr), "%d°C", static_cast<int>(s.fcTempC));
            if (s.fcTempC >= 75) {
                tFill = COL_RED_DK; tBorder = COL_RED; tCol = COL_RED;
            } else if (s.fcTempC >= 55) {
                tFill = COL_AMBER_DK; tBorder = COL_AMBER; tCol = COL_AMBER;
            } else {
                tFill = COL_GREEN_DK; tBorder = COL_GREEN; tCol = COL_GREEN;
            }
        } else {
            snprintf(tempStr, sizeof(tempStr), "--°C");
        }
        _canvas.fillRoundRect(tx, ty, tw, th, 6, tFill);
        _canvas.drawRoundRect(tx, ty, tw, th, 6, tBorder);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("FC TEMP", tx + tw / 2, ty + 11);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(tCol);
        _canvas.drawString(tempStr, tx + tw / 2, ty + 29);
        _canvas.setTextDatum(top_left);
    }

    // Line 3: Progress bar OR status message
    if (s.bblState == BlackboxState::DOWNLOADING) {
        const int bx = 16, by = 92, bw = 288, bh = 16;
        _canvas.fillRoundRect(bx, by, bw, bh, 5, COL_BG);
        _canvas.drawRoundRect(bx, by, bw, bh, 5, COL_CYAN);
        int fw = (static_cast<int>(s.bblProgressPct) * (bw - 4)) / 100;
        if (fw > 0) {
            _canvas.fillRoundRect(bx + 2, by + 2, fw, bh - 4, 3, COL_GREEN);
        }

        char progTxt[56];
        snprintf(progTxt, sizeof(progTxt), "%u%% | %.1f KB/s | %s",
                 s.bblProgressPct, s.bblSpeedKbps, s.bblStatusMsg);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(progTxt, 16, 114);
    } else {
        _canvas.setFont(fontSmall());
        uint32_t msgCol = COL_MUTED;
        const char* msg = s.bblStatusMsg;
        if (s.wirelessClientConnected) {
            msg = tr.bblDisconnectHint;
            msgCol = COL_AMBER;
        } else if (s.bblState == BlackboxState::DONE) {
            msgCol = COL_GREEN;
        } else if (s.bblState == BlackboxState::ERROR) {
            msgCol = COL_RED;
        } else if (s.bblState == BlackboxState::ERASING) {
            msgCol = COL_AMBER;
        }
        _canvas.setTextColor(msgCol);
        _canvas.drawString(msg, 16, 94);

        if (s.wifiMode != AppConfig::WifiMode::OFF && s.wifiConnected && s.wifiIp[0]) {
            char webHint[48];
            snprintf(webHint, sizeof(webHint), "Web-UI: http://%s", s.wifiIp);
            _canvas.setTextColor(COL_PURPLE);
            _canvas.drawString(webHint, 16, 114);
        } else {
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString(tr.bblPathHint, 16, 114);
        }
    }

    if (busy) {
        drawButton(50, 152, 220, 74, tr.bblBusyTop, tr.bblCancel, COL_RED_DK, COL_RED, COL_RED);
    } else {
        const bool canDownload = s.fcConnected && !s.wirelessClientConnected &&
                                 s.sdMounted && s.flashSupported && s.flashReady &&
                                 s.flashUsedBytes > 0;
        const bool canErase = s.fcConnected && !s.wirelessClientConnected &&
                              s.flashSupported && s.flashTotalBytes > 0;

        drawButton(
            8, 146, 148, 84,
            tr.bblDownloadTop, tr.bblDownloadMain,
            canDownload ? COL_GREEN_DK : COL_BTN_OFF,
            canDownload ? COL_GREEN : COL_BORDER,
            canDownload ? COL_GREEN : COL_MUTED
        );

        drawButton(
            164, 146, 148, 84,
            tr.bblEraseTop, tr.bblEraseMain,
            canErase ? COL_AMBER_DK : COL_BTN_OFF,
            canErase ? COL_AMBER : COL_BORDER,
            canErase ? COL_AMBER : COL_MUTED
        );
    }
}

void UiManager::drawGpsWarmupScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrGps, false);

    const bool gpsLocked = s.fcConnected && s.gpsValid && s.gpsFixType >= 1 && s.gpsNumSat >= 8;

    // Main GPS info card
    _canvas.fillRoundRect(8, 38, 304, 110, 8, COL_CARD);
    _canvas.drawRoundRect(8, 38, 304, 110, 8,
                          gpsLocked ? COL_GREEN : (s.gpsWarmupActive ? COL_CYAN : COL_BORDER));

    // Fix / satellite discovery status pill (top-left)
    const char* fixTxt = s.gpsWarmupActive ? tr.gpsSearching : tr.gpsPaused;
    uint32_t fixFill = COL_BTN_OFF, fixCol = s.gpsWarmupActive ? COL_AMBER : COL_MUTED;
    if (!s.fcConnected) {
        fixTxt = tr.bblFcNone;
        fixFill = COL_AMBER_DK; fixCol = COL_AMBER;
    } else if (s.wirelessClientConnected) {
        fixTxt = tr.bblDisconnectHint;
        fixFill = COL_AMBER_DK; fixCol = COL_AMBER;
    } else if (gpsLocked) {
        fixTxt = tr.gpsReady;
        fixFill = COL_GREEN_DK; fixCol = COL_GREEN;
    } else if (s.gpsValid && s.gpsFixType >= 1) {
        fixTxt = tr.gpsFix3d;
        fixFill = COL_GREEN_DK; fixCol = COL_GREEN;
    } else if (s.gpsNumSat > 0) {
        fixTxt = tr.gpsSatsFound;
        fixFill = COL_CYAN_DK; fixCol = COL_CYAN;
    } else if (s.gpsMaxSat > 0) {
        fixTxt = tr.gpsSatsLost;
        fixFill = COL_AMBER_DK; fixCol = COL_AMBER;
    }

    _canvas.fillRoundRect(16, 44, 206, 20, 5, fixFill);
    _canvas.drawRoundRect(16, 44, 206, 20, 5, fixCol);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(fixCol);
    _canvas.drawString(fixTxt, 119, 54);

    // Satellite big live readout
    _canvas.setTextDatum(middle_left);
    _canvas.setFont(&fonts::Font4);
    _canvas.setTextColor(gpsLocked ? COL_GREEN : (s.gpsNumSat > 0 ? COL_CYAN : COL_TEXT));
    char satNum[16];
    snprintf(satNum, sizeof(satNum), "%u", static_cast<unsigned>(s.fcConnected ? s.gpsNumSat : 0));
    _canvas.drawString(satNum, 18, 82);

    _canvas.setFont(fontMed());
    _canvas.setTextColor(COL_MUTED);
    _canvas.drawString("SATS", 64, 84);

    // Always show peak seen satellites (or HDOP once locked) so lost satellites stay visible!
    if (s.fcConnected) {
        char accStr[24] = "";
        uint32_t accCol = COL_CYAN;
        if (s.gpsFixType >= 1 && s.gpsHdopX100 > 0) {
            snprintf(accStr, sizeof(accStr), "HDOP %.1f", static_cast<float>(s.gpsHdopX100) / 100.0f);
        } else if (s.gpsMaxSat > 0) {
            snprintf(accStr, sizeof(accStr), "Max: %u", static_cast<unsigned>(s.gpsMaxSat));
            accCol = (s.gpsNumSat == 0) ? COL_AMBER : COL_CYAN;
        }
        if (accStr[0]) {
            _canvas.setTextDatum(middle_right);
            _canvas.setFont(fontSmall());
            _canvas.setTextColor(accCol);
            _canvas.drawString(accStr, 220, 84);
        }
    }

    // Satellite lock progress bar (user-configurable target: 8 / 10 / 12 / 16 sats)
    const uint8_t targetSats = (s.sysCfg.gpsTargetSats >= 8) ? s.sysCfg.gpsTargetSats : 12;
    const int bx = 16, by = 102, bw = 206, bh = 14;
    _canvas.fillRoundRect(bx, by, bw, bh, 4, COL_BG);
    _canvas.drawRoundRect(bx, by, bw, bh, 4, gpsLocked ? COL_GREEN : COL_BORDER);
    uint8_t cappedSat = s.fcConnected ? (s.gpsNumSat > targetSats ? targetSats : s.gpsNumSat) : 0;
    int fillW = (static_cast<int>(cappedSat) * (bw - 4)) / static_cast<int>(targetSats);
    if (fillW > 0) {
        _canvas.fillRoundRect(bx + 2, by + 2, fillW, bh - 4, 3,
                              gpsLocked ? COL_GREEN : (cappedSat >= 4 ? COL_CYAN : COL_AMBER));
    }

    // Bottom info line (packets / altitude / hint)
    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    if (!s.fcConnected) {
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("USB-C → FC (Bridge: 5V OTG)", 16, 124);
    } else if (s.gpsHasStats && s.gpsPackets == 0 && s.gpsNumSat == 0 && s.gpsMaxSat == 0) {
        _canvas.setTextColor(COL_AMBER);
        _canvas.drawString(tr.gpsNoSignal, 16, 124);
    } else {
        char infoLine[44];
        if (s.gpsFixType >= 1) {
            snprintf(infoLine, sizeof(infoLine), "PKT:%lu | ALT:%dm | M:%u",
                     static_cast<unsigned long>(s.gpsPackets),
                     static_cast<int>(s.gpsAltM),
                     static_cast<unsigned>(s.gpsMaxSat));
        } else {
            snprintf(infoLine, sizeof(infoLine), "PKT:%lu | ALT:-- | Max:%u",
                     static_cast<unsigned long>(s.gpsPackets),
                     static_cast<unsigned>(s.gpsMaxSat));
        }
        _canvas.setTextColor(s.gpsPackets > 0 ? COL_GREEN : COL_MUTED);
        _canvas.drawString(infoLine, 16, 124);
    }

    // Right column: Live FC Temp pill (top) + Warm-Up Timer pill (bottom)
    {
        const int rx = 232, rw = 74;

        char tempStr[12];
        uint32_t tFill = COL_BG, tBorder = COL_BORDER, tCol = COL_MUTED;
        if (s.fcConnected && s.fcTempValid) {
            snprintf(tempStr, sizeof(tempStr), "%d°C", static_cast<int>(s.fcTempC));
            if (s.fcTempC >= 75)      { tFill = COL_RED_DK;   tBorder = COL_RED;   tCol = COL_RED;   }
            else if (s.fcTempC >= 55) { tFill = COL_AMBER_DK; tBorder = COL_AMBER; tCol = COL_AMBER; }
            else                      { tFill = COL_GREEN_DK; tBorder = COL_GREEN; tCol = COL_GREEN; }
        } else {
            snprintf(tempStr, sizeof(tempStr), "--°C");
        }
        _canvas.fillRoundRect(rx, 44, rw, 44, 6, tFill);
        _canvas.drawRoundRect(rx, 44, rw, 44, 6, tBorder);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("FC TEMP", rx + rw / 2, 55);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(tCol);
        _canvas.drawString(tempStr, rx + rw / 2, 74);

        uint32_t mins = s.gpsElapsedSec / 60;
        uint32_t secs = s.gpsElapsedSec % 60;
        char timeStr[12];
        snprintf(timeStr, sizeof(timeStr), "%02lu:%02lu",
                 static_cast<unsigned long>(mins), static_cast<unsigned long>(secs));
        _canvas.fillRoundRect(rx, 94, rw, 46, 6, COL_BG);
        _canvas.drawRoundRect(rx, 94, rw, 46, 6, s.gpsWarmupActive ? COL_CYAN : COL_BORDER);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(tr.gpsTimeTop, rx + rw / 2, 106);
        _canvas.setFont(&fonts::Font2);
        _canvas.setTextColor(s.gpsWarmupActive ? COL_CYAN : COL_MUTED);
        _canvas.drawString(timeStr, rx + rw / 2, 126);
    }

    // Single large Start / Stop Warm-Up toggle button (OTG controlled on Bridge!)
    drawButton(
        24, 158, 272, 72,
        s.gpsWarmupActive ? tr.gpsStopTop : tr.gpsStartTop,
        s.gpsWarmupActive ? tr.gpsStopMain : tr.gpsStartMain,
        s.gpsWarmupActive ? COL_RED_DK : COL_GREEN_DK,
        s.gpsWarmupActive ? COL_RED : COL_GREEN,
        s.gpsWarmupActive ? COL_RED : COL_GREEN
    );
}

void UiManager::drawWeatherIcon(int cx, int cy, uint8_t wmoCode, bool isDay) {
    auto drawSun = [&](int x, int y, int r) {
        _canvas.fillCircle(x, y, r, 0xFACC15u);
        for (int a = 0; a < 8; ++a) {
            const float rad = static_cast<float>(a) * 0.785398f;
            const int x1 = x + static_cast<int>(roundf(cosf(rad) * (r + 3)));
            const int y1 = y + static_cast<int>(roundf(sinf(rad) * (r + 3)));
            const int x2 = x + static_cast<int>(roundf(cosf(rad) * (r + 7)));
            const int y2 = y + static_cast<int>(roundf(sinf(rad) * (r + 7)));
            _canvas.drawLine(x1, y1, x2, y2, 0xFACC15u);
        }
    };

    auto drawMoon = [&](int x, int y, int r) {
        _canvas.fillCircle(x, y, r, 0xBAE6FDu);
        _canvas.fillCircle(x + r / 2, y - r / 4, r - 1, COL_CARD);
    };

    auto drawCloud = [&](int x, int y, uint32_t col) {
        _canvas.fillCircle(x - 10, y + 2, 8, col);
        _canvas.fillCircle(x, y - 3, 10, col);
        _canvas.fillCircle(x + 11, y + 2, 7, col);
        _canvas.fillRect(x - 10, y + 2, 22, 8, col);
    };

    if (wmoCode == 0 || wmoCode == 1) {
        if (isDay) drawSun(cx, cy, 11);
        else drawMoon(cx, cy, 11);
    } else if (wmoCode == 2) {
        if (isDay) drawSun(cx - 8, cy - 8, 7);
        else drawMoon(cx - 8, cy - 8, 7);
        drawCloud(cx + 3, cy + 5, 0xCBD5E1u);
    } else if (wmoCode == 3) {
        drawCloud(cx, cy, 0x94A3B8u);
    } else if (wmoCode == 45 || wmoCode == 48) {
        drawCloud(cx, cy - 6, 0x94A3B8u);
        _canvas.drawFastHLine(cx - 14, cy + 8, 28, COL_MUTED);
        _canvas.drawFastHLine(cx - 10, cy + 13, 22, COL_MUTED);
    } else if ((wmoCode >= 51 && wmoCode <= 67) || (wmoCode >= 80 && wmoCode <= 82)) {
        drawCloud(cx, cy - 7, 0x94A3B8u);
        for (int i = -1; i <= 1; ++i) {
            int rx = cx + i * 9;
            _canvas.drawLine(rx, cy + 6, rx - 3, cy + 15, COL_CYAN);
            _canvas.drawLine(rx + 1, cy + 6, rx - 2, cy + 15, COL_CYAN);
        }
    } else if ((wmoCode >= 71 && wmoCode <= 77) || wmoCode == 85 || wmoCode == 86) {
        drawCloud(cx, cy - 7, 0xCBD5E1u);
        _canvas.fillCircle(cx - 9, cy + 10, 2, 0xF8FAFCu);
        _canvas.fillCircle(cx,     cy + 14, 2, 0xF8FAFCu);
        _canvas.fillCircle(cx + 9, cy + 10, 2, 0xF8FAFCu);
    } else if (wmoCode >= 95) {
        drawCloud(cx, cy - 8, 0x64748Bu);
        _canvas.drawLine(cx + 1, cy + 3, cx - 5, cy + 11, 0xFACC15u);
        _canvas.drawLine(cx - 5, cy + 11, cx + 2, cy + 11, 0xFACC15u);
        _canvas.drawLine(cx + 2, cy + 11, cx - 4, cy + 19, 0xFACC15u);
    } else {
        drawCloud(cx, cy, 0x94A3B8u);
    }
}

void UiManager::drawWeatherScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrWeather, false);

    const bool hasInternet = (s.wifiMode == AppConfig::WifiMode::STATION && s.wifiConnected);
    const WeatherData& w = s.weather;

    if (!s.weatherHasLoc) {
        _canvas.fillRoundRect(12, 46, 296, 134, 10, COL_CARD);
        _canvas.drawRoundRect(12, 46, 296, 134, 10, COL_AMBER);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(COL_AMBER);
        _canvas.drawString(tr.wxNoLoc, 160, 92);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("Web-UI -> Wetter / GPS", 160, 126);
        _canvas.setTextColor(COL_CYAN);
        _canvas.drawString("http://fieldbuddy.local", 160, 152);
        return;
    }

    // Top-left card: Weather icon, temperature, location name
    _canvas.fillRoundRect(8, 36, 148, 96, 8, COL_CARD);
    _canvas.drawRoundRect(8, 36, 148, 96, 8, w.valid ? COL_CYAN : COL_BORDER);

    if (w.valid) {
        drawWeatherIcon(38, 72, w.wmoCode, w.isDay);

        char tempStr[14];
        snprintf(tempStr, sizeof(tempStr), "%.1fC", w.tempC);
        _canvas.setTextDatum(middle_left);
        _canvas.setFont(&fonts::Font4);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(tempStr, 68, 68);

        char locBuf[22];
        snprintf(locBuf, sizeof(locBuf), "%.19s", s.weatherLocName ? s.weatherLocName : "");
        _canvas.setTextDatum(bottom_left);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_ICE);
        _canvas.drawString(locBuf, 16, 124);
    } else {
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(w.fetching ? COL_CYAN : COL_AMBER);
        _canvas.drawString(w.fetching ? tr.wxLoading : (hasInternet ? "--" : tr.wxNoWifi), 82, 76);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        char locBuf[22];
        snprintf(locBuf, sizeof(locBuf), "%.19s", s.weatherLocName ? s.weatherLocName : "");
        _canvas.drawString(locBuf, 82, 112);
    }

    // Top-right card: FPV Flight Rating pill + Wind/Gusts/Rain + Age
    uint32_t rateCol  = COL_MUTED;
    uint32_t rateFill = COL_BTN_OFF;
    const char* rateTxt = "--";
    if (w.valid) {
        if (w.rating == FpvFlightRating::GOOD) {
            rateCol = COL_GREEN; rateFill = COL_GREEN_DK; rateTxt = tr.wxGood;
        } else if (w.rating == FpvFlightRating::CAUTION) {
            rateCol = COL_AMBER; rateFill = COL_AMBER_DK; rateTxt = tr.wxCaution;
        } else if (w.rating == FpvFlightRating::WARN) {
            rateCol = COL_RED;   rateFill = COL_RED_DK;   rateTxt = tr.wxWarn;
        }
    }

    _canvas.fillRoundRect(160, 36, 152, 96, 8, COL_CARD);
    _canvas.drawRoundRect(160, 36, 152, 96, 8, w.valid ? rateCol : COL_BORDER);

    // Rating pill
    _canvas.fillRoundRect(168, 42, 136, 20, 5, rateFill);
    _canvas.drawRoundRect(168, 42, 136, 20, 5, rateCol);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(rateCol);
    _canvas.drawString(rateTxt, 236, 52);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontSmall());
    if (w.valid) {
        char windLine[32], gustLine[32], rainLine[32];
        snprintf(windLine, sizeof(windLine), "%s: %.0f km/h %s",
                 tr.wxWindLbl, w.windKmh, WeatherManager::windDirToCompass(w.windDirDeg));
        snprintf(gustLine, sizeof(gustLine), "%s: %.0f km/h", tr.wxGustLbl, w.gustKmh);
        snprintf(rainLine, sizeof(rainLine), "%s: %u%% (%.1fmm)",
                 tr.wxRainLbl, static_cast<unsigned>(w.nextHourRainProb), w.precipMm);

        _canvas.setTextColor(w.windKmh >= 24.0f ? COL_AMBER : COL_TEXT);
        _canvas.drawString(windLine, 168, 68);
        _canvas.setTextColor(w.gustKmh >= 38.0f ? COL_RED : (w.gustKmh >= 28.0f ? COL_AMBER : COL_MUTED));
        _canvas.drawString(gustLine, 168, 86);
        _canvas.setTextColor((w.precipMm > 0.1f || w.nextHourRainProb >= 50) ? COL_CYAN : COL_MUTED);
        _canvas.drawString(rainLine, 168, 104);

        // Tiny update age on bottom-right corner
        uint32_t ageMin = (millis() - w.updatedAtMs) / 60000UL;
        char ageBuf[16];
        if (ageMin == 0) snprintf(ageBuf, sizeof(ageBuf), "%s", tr.wxJustNow);
        else snprintf(ageBuf, sizeof(ageBuf), tr.wxAgoMinFmt, static_cast<unsigned>(ageMin));
        _canvas.setTextDatum(bottom_right);
        _canvas.setFont(&fonts::Font0);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(ageBuf, 306, 128);
    } else if (w.hasError) {
        _canvas.setTextColor(COL_RED);
        _canvas.drawString(w.errorMsg, 168, 76);
    } else if (!hasInternet) {
        _canvas.setTextColor(COL_AMBER);
        _canvas.drawString(tr.wxNoWifi, 168, 76);
    }

    // Middle strip: 3-hour forecast
    _canvas.fillRoundRect(8, 138, 304, 54, 8, COL_CARD);
    _canvas.drawRoundRect(8, 138, 304, 54, 8, COL_BORDER);
    if (w.valid && w.hourlyCount > 0) {
        const int slots = (w.hourlyCount > 3) ? 3 : w.hourlyCount;
        const int colW = 304 / slots;
        for (int i = 0; i < slots; ++i) {
            const int cx = 8 + i * colW + colW / 2;
            if (i > 0) {
                _canvas.drawFastVLine(8 + i * colW, 144, 42, COL_BORDER);
            }
            const auto& h = w.hourly[i];
            _canvas.setTextDatum(middle_center);
            _canvas.setFont(&fonts::Font0);
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString(h.label, cx, 149);

            char tBuf[12];
            snprintf(tBuf, sizeof(tBuf), "%.0fC", h.tempC);
            _canvas.setFont(&fonts::Font2);
            _canvas.setTextColor(COL_TEXT);
            _canvas.drawString(tBuf, cx - 22, 168);

            char mBuf[16];
            snprintf(mBuf, sizeof(mBuf), "%u%% %.0fk",
                     static_cast<unsigned>(h.rainProbPct), h.windKmh);
            _canvas.setFont(&fonts::Font0);
            _canvas.setTextColor(h.rainProbPct >= 45 ? COL_CYAN : COL_ICE);
            _canvas.drawString(mBuf, cx + 18, 168);

            // Subtle rain bar at bottom of slot
            int barW = (h.rainProbPct * (colW - 20)) / 100;
            if (barW > 0) {
                _canvas.fillRoundRect(8 + i * colW + 10, 184, barW, 3, 1, COL_CYAN);
            }
        }
    } else {
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(hasInternet ? "Open-Meteo Forecast" : tr.wxNoWifi, 160, 165);
    }

    // Bottom Refresh button
    const bool canRefresh = hasInternet && !w.fetching;
    _canvas.fillRoundRect(8, 198, 304, 36, 8, canRefresh ? COL_CYAN_DK : COL_BTN_OFF);
    _canvas.drawRoundRect(8, 198, 304, 36, 8, canRefresh ? COL_CYAN : COL_BORDER);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontMed());
    _canvas.setTextColor(w.fetching ? COL_CYAN : (canRefresh ? COL_CYAN : COL_MUTED));
    _canvas.drawString(w.fetching ? tr.wxLoading : (hasInternet ? tr.wxRefresh : tr.wxNoWifi), 160, 216);
}

void UiManager::drawSdCardScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrSdCard, false);

    _canvas.fillRoundRect(8, 38, 304, 100, 8, COL_CARD);
    _canvas.drawRoundRect(8, 38, 304, 100, 8, s.sdMounted ? COL_GREEN : COL_AMBER);

    _canvas.setTextDatum(top_left);
    _canvas.setFont(fontMed());
    if (s.sdMounted) {
        char totS[16], freeS[16], logS[16];
        formatBytes(s.sdTotalBytes, totS, sizeof(totS));
        formatBytes(s.sdFreeBytes, freeS, sizeof(freeS));
        formatBytes(s.sdLogSize, logS, sizeof(logS));

        char l1[56], l2[56], l3[56];
        snprintf(l1, sizeof(l1), "%s (%s FAT32)", s.sdCardType, totS);
        snprintf(l2, sizeof(l2), tr.sdFreeFmt, freeS, s.sdBblCount);
        snprintf(l3, sizeof(l3), tr.sdLogFmt, logS);

        _canvas.setTextColor(COL_GREEN);
        _canvas.drawString(l1, 16, 44);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(l2, 16, 66);
        _canvas.setTextColor(COL_CYAN);
        _canvas.drawString(l3, 16, 88);
    } else {
        _canvas.setTextColor(COL_AMBER);
        _canvas.drawString(tr.sdNotMounted, 16, 46);
        _canvas.setFont(fontSmall());
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(s.sdLastError, 16, 72);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(tr.sdInsertHint, 16, 92);
    }

    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_MUTED);
    _canvas.drawString(tr.sdWebHint, 16, 116);

    drawButton(8, 148, 96, 82, tr.sdCardTop, tr.sdDetectMain, COL_CYAN_DK, COL_CYAN, COL_CYAN);
    drawButton(
        112, 148, 96, 82,
        tr.sdDebugLogTop,
        s.sysCfg.sdDebugLog ? tr.lblOn : tr.lblOff,
        s.sysCfg.sdDebugLog ? COL_GREEN_DK : COL_BTN_OFF,
        s.sysCfg.sdDebugLog ? COL_GREEN : COL_BORDER,
        s.sysCfg.sdDebugLog ? COL_GREEN : COL_MUTED
    );
    drawButton(216, 148, 96, 82, tr.sdFormatTop, tr.sdFormatMain, COL_RED_DK, COL_RED, COL_RED);
}

void UiManager::drawToggleRow(int y, int h, const char* label, const char* badgeText,
                              bool active, uint32_t activeCol) {
    _canvas.fillRoundRect(8, y, 304, h, 7, COL_CARD);
    _canvas.drawRoundRect(8, y, 304, h, 7, active ? activeCol : COL_BORDER);

    _canvas.setTextDatum(middle_left);
    _canvas.setFont(fontMed());
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(label, 18, y + h / 2);

    const int pw = 76;
    const int vPad = (h <= 28) ? 3 : 5;
    const int ph = h - (vPad * 2);
    const int px = 304 - pw;
    const int py = y + vPad;
    _canvas.fillRoundRect(px, py, pw, ph, 5, active ? COL_GREEN_DK : COL_BTN_OFF);
    _canvas.drawRoundRect(px, py, pw, ph, 5, active ? activeCol : COL_BORDER);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(active ? activeCol : COL_MUTED);
    _canvas.drawString(badgeText, px + pw / 2, py + ph / 2);
}

void UiManager::drawTelemetryConfigScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrTelemetry, false);

    drawToggleRow( 39, 35, tr.cfgTemp,    s.telemCfg.showFcTemp  ? tr.lblOn : tr.lblOff, s.telemCfg.showFcTemp,  COL_GREEN);
    drawToggleRow( 78, 35, tr.cfgVbat,    s.telemCfg.showVbat    ? tr.lblOn : tr.lblOff, s.telemCfg.showVbat,    COL_GREEN);
    drawToggleRow(117, 35, tr.cfgCpu,     s.telemCfg.showCpuLoad ? tr.lblOn : tr.lblOff, s.telemCfg.showCpuLoad, COL_CYAN);
    drawToggleRow(156, 35, tr.cfgVtx,     s.telemCfg.showVtxInfo ? tr.lblOn : tr.lblOff, s.telemCfg.showVtxInfo, COL_PURPLE);
    drawToggleRow(195, 35, tr.cfgTraffic, s.telemCfg.showTraffic ? tr.lblOn : tr.lblOff, s.telemCfg.showTraffic, COL_CYAN);
}

void UiManager::drawSystemConfigScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrSystem, false);

    const char* wifiBadge = tr.wifiModeOff;
    uint32_t wifiCol = COL_MUTED;
    bool wifiOn = false;
    if (s.wifiMode == AppConfig::WifiMode::HOTSPOT) {
        wifiBadge = tr.wifiModeAp;
        wifiCol = COL_PURPLE;
        wifiOn = true;
    } else if (s.wifiMode == AppConfig::WifiMode::STATION) {
        wifiBadge = tr.wifiModeSta;
        wifiCol = s.wifiConnected ? COL_GREEN : COL_AMBER;
        wifiOn = true;
    }

    drawToggleRow( 40, 44, tr.cfgLanguage,    tr.langNative, true,                COL_CYAN);
    drawToggleRow( 89, 44, tr.cfgWifi,        wifiBadge,     wifiOn,              wifiCol);
    drawToggleRow(138, 44, tr.cfgDisplayIdle, ">",           true,                COL_ICE);
    drawToggleRow(187, 44, tr.cfgSdLog,       s.sysCfg.sdDebugLog ? tr.lblOn : tr.lblOff,
                                                             s.sysCfg.sdDebugLog, COL_GREEN);
}

void UiManager::drawDisplayIdleConfigScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrDisplayIdle, false);

    char idleTxt[16];
    if (s.sysCfg.eyesIdleSec == 0) {
        snprintf(idleTxt, sizeof(idleTxt), "%s", tr.lblOff);
    } else {
        snprintf(idleTxt, sizeof(idleTxt), "%u s", static_cast<unsigned>(s.sysCfg.eyesIdleSec));
    }

    uint8_t stIdx = static_cast<uint8_t>(s.sysCfg.eyeStyle);
    if (stIdx >= AppConfig::EYE_STYLE_COUNT) stIdx = 0;
    static constexpr uint32_t STYLE_COLS[AppConfig::EYE_STYLE_COUNT] = {
        COL_ICE, COL_AMBER, COL_GREEN, COL_CYAN, COL_PURPLE, COL_ICE, COL_AMBER
    };

    uint8_t colIdx = (s.sysCfg.eyeColor < 6) ? s.sysCfg.eyeColor : 0;
    static constexpr uint32_t EYE_COL_PREVIEW[6] = {
        COL_ICE, COL_GREEN, COL_PURPLE, COL_AMBER, 0xFF4D8Du, COL_TEXT
    };

    char sleepTxt[16];
    if (s.sysCfg.sleepTimeoutMin == 0) {
        snprintf(sleepTxt, sizeof(sleepTxt), "%s", tr.lblOff);
    } else {
        snprintf(sleepTxt, sizeof(sleepTxt), "%u m", static_cast<unsigned>(s.sysCfg.sleepTimeoutMin));
    }

    const char* brTxt = tr.brightMed;
    if (s.sysCfg.brightness <= 100) brTxt = tr.brightLow;
    else if (s.sysCfg.brightness >= 200) brTxt = tr.brightHigh;

    drawToggleRow( 36, 30, tr.cfgEyesIdle,   idleTxt,                  s.sysCfg.eyesIdleSec > 0,     COL_ICE);
    drawToggleRow( 69, 30, tr.cfgEyeStyle,   tr.eyeStyles[stIdx],      true,                         STYLE_COLS[stIdx]);
    drawToggleRow(102, 30, tr.cfgEyeColor,   tr.eyeColors[colIdx],     true,                         EYE_COL_PREVIEW[colIdx]);
    drawToggleRow(135, 30, tr.cfgSleepMode,  sleepTxt,                 s.sysCfg.sleepTimeoutMin > 0, COL_PURPLE);
    drawToggleRow(168, 30, tr.cfgBrightness, brTxt,                    true,                         COL_AMBER);
    drawToggleRow(201, 30, tr.cfgRotation,   s.sysCfg.flipDisplay ? "180°" : "0°",
                                                                       s.sysCfg.flipDisplay,         COL_CYAN);
}

void UiManager::drawWifiConfigScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrWifi, false);

    uint32_t cardBorder = COL_BORDER;
    if (s.wifiMode == AppConfig::WifiMode::HOTSPOT) cardBorder = COL_PURPLE;
    else if (s.wifiMode == AppConfig::WifiMode::STATION) cardBorder = s.wifiConnected ? COL_GREEN : COL_AMBER;

    _canvas.fillRoundRect(8, 38, 304, 100, 8, COL_CARD);
    _canvas.drawRoundRect(8, 38, 304, 100, 8, cardBorder);

    _canvas.setTextDatum(top_left);
    if (s.wifiMode == AppConfig::WifiMode::OFF) {
        _canvas.setFont(fontMed());
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString(tr.wifiOffHint, 16, 48);

        _canvas.setFont(fontSmall());
        if (s.wifiSavedSsid && s.wifiSavedSsid[0]) {
            char savedLine[48];
            snprintf(savedLine, sizeof(savedLine), "WLAN: %.28s", s.wifiSavedSsid);
            _canvas.setTextColor(COL_CYAN);
            _canvas.drawString(savedLine, 16, 78);
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString(tr.wifiTapToScan, 16, 106);
        } else {
            _canvas.setTextColor(COL_AMBER);
            _canvas.drawString(tr.wifiNoSsidHint, 16, 78);
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString("Web-UI: Hotspot / WLAN", 16, 106);
        }
    } else if (s.wifiMode == AppConfig::WifiMode::HOTSPOT) {
        _canvas.setFont(fontMed());
        _canvas.setTextColor(COL_PURPLE);
        _canvas.drawString(tr.wifiApActive, 16, 44);

        _canvas.setFont(fontSmall());
        char l1[64], l2[48];
        snprintf(l1, sizeof(l1), "SSID: %.15s  PW: %.14s",
                 (s.wifiApSsid && s.wifiApSsid[0]) ? s.wifiApSsid : AppConfig::WIFI_AP_SSID,
                 (s.wifiApPass && s.wifiApPass[0]) ? s.wifiApPass : AppConfig::WIFI_AP_PASSWORD);
        snprintf(l2, sizeof(l2), "http://%s  (STA: %u)", s.wifiIp[0] ? s.wifiIp : "192.168.4.1", s.wifiStations);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(l1, 16, 68);
        _canvas.setTextColor(COL_CYAN);
        _canvas.drawString(l2, 16, 90);
        _canvas.setTextColor(COL_MUTED);
        _canvas.drawString("http://fieldbuddy.local", 16, 112);
    } else {
        _canvas.setFont(fontMed());
        _canvas.setTextColor(s.wifiConnected ? COL_GREEN : COL_AMBER);
        _canvas.drawString(s.wifiConnected ? tr.wifiConnected : tr.wifiConnecting, 16, 44);

        _canvas.setFont(fontSmall());
        char ssidLine[48];
        snprintf(ssidLine, sizeof(ssidLine), "WLAN: %.28s", s.wifiActiveSsid);
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(ssidLine, 16, 68);

        if (s.wifiConnected && s.wifiIp[0]) {
            char urlLine[48];
            snprintf(urlLine, sizeof(urlLine), "http://%s", s.wifiIp);
            _canvas.setTextColor(COL_CYAN);
            _canvas.drawString(urlLine, 16, 90);
            _canvas.setTextColor(COL_PURPLE);
            _canvas.drawString("http://fieldbuddy.local", 16, 112);
        } else {
            _canvas.setTextColor(COL_MUTED);
            _canvas.drawString(tr.wifiTapToScan, 16, 96);
        }
    }

    const bool isOff = (s.wifiMode == AppConfig::WifiMode::OFF);
    const bool isAp  = (s.wifiMode == AppConfig::WifiMode::HOTSPOT);
    const bool isSta = (s.wifiMode == AppConfig::WifiMode::STATION);

    drawButton(8,   148, 96, 82, tr.wifiBtnOffTop, tr.wifiModeOff,
               isOff ? COL_RED_DK : COL_BTN_OFF, isOff ? COL_RED : COL_BORDER, isOff ? COL_RED : COL_MUTED);
    drawButton(112, 148, 96, 82, tr.wifiBtnApTop,  tr.wifiModeAp,
               isAp ? COL_PURPLE_DK : COL_BTN_OFF, isAp ? COL_PURPLE : COL_BORDER, isAp ? COL_PURPLE : COL_TEXT);
    drawButton(216, 148, 96, 82,
               (isSta || !s.wifiSavedSsid || !s.wifiSavedSsid[0]) ? tr.wifiRescan : tr.wifiBtnStaTop,
               tr.wifiModeSta,
               isSta ? COL_GREEN_DK : COL_BTN_OFF, isSta ? COL_GREEN : COL_BORDER, isSta ? COL_GREEN : COL_TEXT);
}

void UiManager::drawWifiScanScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.wifiScanTitle, false);

    constexpr int PER_PAGE = 4;
    const int totalPages = (s.scanCount > 0) ? ((s.scanCount + PER_PAGE - 1) / PER_PAGE) : 1;
    const int startIdx = s.scanPage * PER_PAGE;

    if (!s.scanResults || s.scanCount <= 0) {
        _canvas.fillRoundRect(12, 58, 296, 96, 8, COL_CARD);
        _canvas.drawRoundRect(12, 58, 296, 96, 8, COL_BORDER);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(COL_AMBER);
        _canvas.drawString(tr.wifiNoNets, 160, 106);
    } else {
        for (int row = 0; row < PER_PAGE; ++row) {
            const int idx = startIdx + row;
            if (idx >= s.scanCount) break;
            const WifiScanEntry& e = s.scanResults[idx];
            const int y = 38 + row * 40;

            const bool isCurrent = (s.wifiMode == AppConfig::WifiMode::STATION &&
                                    strcmp(s.wifiActiveSsid, e.ssid) == 0);
            _canvas.fillRoundRect(8, y, 304, 36, 7, isCurrent ? COL_GREEN_DK : COL_CARD);
            _canvas.drawRoundRect(8, y, 304, 36, 7, isCurrent ? COL_GREEN : COL_BORDER);

            // SSID name on left
            char ssidBuf[26];
            snprintf(ssidBuf, sizeof(ssidBuf), "%.21s", e.ssid);
            _canvas.setTextDatum(middle_left);
            _canvas.setFont(fontMed());
            _canvas.setTextColor(isCurrent ? COL_GREEN : COL_TEXT);
            _canvas.drawString(ssidBuf, 16, y + 18);

            // RSSI + security badge on right
            uint32_t sigCol = (e.rssi >= -65) ? COL_GREEN : (e.rssi >= -78 ? COL_AMBER : COL_RED);
            char sigTxt[20];
            snprintf(sigTxt, sizeof(sigTxt), "%s %ld", e.encrypted ? "*" : "O", static_cast<long>(e.rssi));
            _canvas.setTextDatum(middle_right);
            _canvas.setFont(&fonts::Font0);
            _canvas.setTextColor(sigCol);
            _canvas.drawString(sigTxt, 304, y + 18);
        }
    }

    // Bottom pagination + rescan bar
    const bool hasPrev = (s.scanPage > 0);
    const bool hasNext = (s.scanPage + 1 < totalPages);

    _canvas.fillRoundRect(8, 200, 74, 34, 7, hasPrev ? COL_BTN_OFF : COL_CARD);
    _canvas.drawRoundRect(8, 200, 74, 34, 7, hasPrev ? COL_CYAN : COL_BORDER);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(hasPrev ? COL_TEXT : COL_BORDER);
    _canvas.drawString("<", 45, 217);

    _canvas.fillRoundRect(88, 200, 144, 34, 7, COL_CYAN_DK);
    _canvas.drawRoundRect(88, 200, 144, 34, 7, COL_CYAN);
    char midTxt[28];
    snprintf(midTxt, sizeof(midTxt), "%s (%d/%d)", tr.wifiRescan, s.scanPage + 1, totalPages);
    _canvas.setTextColor(COL_CYAN);
    _canvas.drawString(midTxt, 160, 217);

    _canvas.fillRoundRect(238, 200, 74, 34, 7, hasNext ? COL_BTN_OFF : COL_CARD);
    _canvas.drawRoundRect(238, 200, 74, 34, 7, hasNext ? COL_CYAN : COL_BORDER);
    _canvas.setTextColor(hasNext ? COL_TEXT : COL_BORDER);
    _canvas.drawString(">", 275, 217);
}

void UiManager::drawWifiKeyboardScreen(const UiState& s) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    char hdr[28];
    snprintf(hdr, sizeof(hdr), "%.17s", (s.kbSsid && s.kbSsid[0]) ? s.kbSsid : tr.wifiPassTitle);
    drawHeader(s, hdr, false);

    // Password input box (top left) + Connect button (top right)
    _canvas.fillRoundRect(6, 36, 234, 28, 6, COL_CARD);
    _canvas.drawRoundRect(6, 36, 234, 28, 6, COL_CYAN);

    const char* pw = s.kbPass ? s.kbPass : "";
    size_t pwLen = strlen(pw);
    const char* vis = (pwLen > 22) ? (pw + pwLen - 22) : pw;
    char disp[32];
    snprintf(disp, sizeof(disp), "%s_", vis);
    _canvas.setTextDatum(middle_left);
    _canvas.setFont(&fonts::Font2);
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(disp, 12, 50);

    _canvas.fillRoundRect(244, 36, 70, 28, 6, COL_GREEN_DK);
    _canvas.drawRoundRect(244, 36, 70, 28, 6, COL_GREEN);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_GREEN);
    _canvas.drawString("OK", 279, 50);

    static constexpr const char* ROW0[4] = {
        "qwertyuiop",
        "QWERTYUIOP",
        "1234567890",
        "()[]{}<>\\|"
    };
    static constexpr const char* ROW1[4] = {
        "asdfghjkl",
        "ASDFGHJKL",
        "-_.!?@#$%&",
        "`'\"~^!?/:;"
    };
    static constexpr const char* ROW2[4] = {
        "zxcvbnm",
        "ZXCVBNM",
        "+=*/:;,",
        ".,-_+=*"
    };

    const uint8_t L = (_kbLayer < 4) ? _kbLayer : 0;

    auto drawKey = [&](int x, int y, int w, int h, const char* txt,
                       uint32_t fill = COL_BTN_OFF, uint32_t bd = COL_BORDER, uint32_t tc = COL_TEXT) {
        _canvas.fillRoundRect(x, y, w, h, 5, fill);
        _canvas.drawRoundRect(x, y, w, h, 5, bd);
        _canvas.setTextDatum(middle_center);
        _canvas.setFont(&fonts::Font2);
        _canvas.setTextColor(tc);
        _canvas.drawString(txt, x + w / 2, y + h / 2);
    };

    char chStr[2] = {0, 0};

    // Row 0 (10 keys)
    for (int i = 0; i < 10; ++i) {
        chStr[0] = ROW0[L][i];
        drawKey(5 + i * 31, 68, 30, 39, chStr);
    }

    // Row 1 (9 keys for letters, 10 keys for symbols)
    const int r1Count = (L < 2) ? 9 : 10;
    const int r1Step  = (L < 2) ? 34 : 31;
    const int r1W     = (L < 2) ? 33 : 30;
    const int r1X0    = (L < 2) ? 7 : 5;
    for (int i = 0; i < r1Count; ++i) {
        chStr[0] = ROW1[L][i];
        drawKey(r1X0 + i * r1Step, 110, r1W, 39, chStr);
    }

    // Row 2: [SHIFT / #+=] + 7 keys + [DEL]
    const char* leftLbl = (L == 0) ? "ABC" : (L == 1 ? "abc" : (L == 2 ? "#+=" : "123"));
    const bool shiftOn = (L == 1 || L == 3);
    drawKey(5, 152, 46, 39, leftLbl, shiftOn ? COL_CYAN_DK : COL_CARD, shiftOn ? COL_CYAN : COL_BORDER,
            shiftOn ? COL_CYAN : COL_TEXT);

    for (int i = 0; i < 7; ++i) {
        chStr[0] = ROW2[L][i];
        drawKey(54 + i * 31, 152, 30, 39, chStr);
    }

    drawKey(273, 152, 42, 39, "DEL", COL_RED_DK, COL_RED, COL_RED);

    // Row 3: [123/abc] [SPACE] [.] [CONNECT]
    drawKey(5, 194, 58, 39, (L < 2) ? "123" : "abc", COL_CARD, COL_CYAN, COL_CYAN);
    drawKey(66, 194, 126, 39, "SPACE", COL_BTN_OFF, COL_BORDER, COL_MUTED);
    drawKey(195, 194, 40, 39, (L < 2) ? "." : "-", COL_BTN_OFF, COL_BORDER, COL_TEXT);

    _canvas.fillRoundRect(238, 194, 77, 39, 5, COL_GREEN_DK);
    _canvas.drawRoundRect(238, 194, 77, 39, 5, COL_GREEN);
    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_GREEN);
    _canvas.drawString(tr.wifiConnectBtn, 276, 213);
}

void UiManager::drawConfirmScreen(const UiState& s, const char* title, const char* line1,
                                  const char* line2, const char* confirmLabel) {
    const auto& tr = getUiStrings(s.sysCfg.language);
    drawHeader(s, tr.hdrConfirm, false);

    _canvas.fillRoundRect(12, 46, 296, 102, 10, COL_RED_DK);
    _canvas.drawRoundRect(12, 46, 296, 102, 10, COL_RED);

    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontMed());
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(title, 160, 74);

    _canvas.setFont(fontSmall());
    _canvas.setTextColor(COL_AMBER);
    _canvas.drawString(line1, 160, 104);
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(line2, 160, 126);

    drawButton(12, 162, 142, 66, tr.confirmBackTop, tr.confirmCancel, COL_BTN_OFF, COL_BORDER, COL_TEXT);
    drawButton(166, 162, 142, 66, tr.confirmWarnTop, confirmLabel, COL_RED_DK, COL_RED, COL_RED);
}

void UiManager::render(const UiState& state) {
    if (!_ready) {
        return;
    }

    const auto& tr = getUiStrings(state.sysCfg.language);
    _canvas.fillSprite(COL_BG);

    switch (state.screen) {
        case UiScreen::DASHBOARD:
            drawDashboard(state);
            break;
        case UiScreen::MENU:
            drawMainMenu(state);
            break;
        case UiScreen::BLACKBOX:
            drawBlackboxScreen(state);
            break;
        case UiScreen::GPS_WARMUP:
            drawGpsWarmupScreen(state);
            break;
        case UiScreen::WEATHER:
            drawWeatherScreen(state);
            break;
        case UiScreen::SD_CARD:
            drawSdCardScreen(state);
            break;
        case UiScreen::TELEMETRY_CFG:
            drawTelemetryConfigScreen(state);
            break;
        case UiScreen::SYSTEM_CFG:
            drawSystemConfigScreen(state);
            break;
        case UiScreen::DISPLAY_IDLE_CFG:
            drawDisplayIdleConfigScreen(state);
            break;
        case UiScreen::WIFI_CFG:
            drawWifiConfigScreen(state);
            break;
        case UiScreen::WIFI_SCAN:
            drawWifiScanScreen(state);
            break;
        case UiScreen::WIFI_KEYBOARD:
            drawWifiKeyboardScreen(state);
            break;
        case UiScreen::CONFIRM_FORMAT:
            drawConfirmScreen(
                state,
                tr.confirmFmtTitle,
                tr.confirmFmtLine1,
                tr.confirmFmtLine2,
                tr.confirmFmtYes
            );
            break;
        case UiScreen::CONFIRM_ERASE:
            drawConfirmScreen(
                state,
                tr.confirmEraseTitle,
                tr.confirmEraseLine1,
                tr.confirmEraseLine2,
                tr.confirmEraseYes
            );
            break;
    }

    if (state.elrsBannerVisible &&
        (state.elrsBindState == ElrsBindState::BOUND || state.elrsBindState == ElrsBindState::TIMEOUT)) {
        const bool ok = (state.elrsBindState == ElrsBindState::BOUND);
        const uint32_t accent = ok ? COL_GREEN : COL_AMBER;
        const uint32_t fill   = ok ? COL_GREEN_DK : COL_AMBER_DK;
        _canvas.fillRoundRect(20, 76, 280, 88, 12, fill);
        _canvas.drawRoundRect(20, 76, 280, 88, 12, accent);
        _canvas.drawRoundRect(21, 77, 278, 86, 11, accent);

        _canvas.setTextDatum(middle_center);
        _canvas.setFont(fontMed());
        _canvas.setTextColor(COL_TEXT);
        _canvas.drawString(ok ? tr.banElrsBoundTitle : "ELRS BIND", 160, 106);

        _canvas.setFont(fontSmall());
        _canvas.setTextColor(accent);
        _canvas.drawString(ok ? tr.banElrsBoundSub : tr.banElrsNoSigSub, 160, 138);
    }

    _canvas.pushSprite(0, 0);
}

void UiManager::resetEyes(uint32_t nowMs) {
    _eyes.reset(nowMs);
}

void UiManager::renderEyes(uint32_t nowMs, int32_t batteryPct, bool isCharging,
                           bool sleeping, RobotEyes::WifiIndicator wifiInd) {
    if (!_ready) {
        return;
    }
    _eyes.render(_canvas, nowMs, batteryPct, isCharging, sleeping, wifiInd);
}

void UiManager::playBootWink(int32_t batteryPct, bool isCharging, uint8_t targetBrightness) {
    if (!_ready) {
        return;
    }
    _eyes.playBootWink(_canvas, batteryPct, isCharging, targetBrightness);
}

void UiManager::playSnoozeWake(int32_t batteryPct, bool isCharging,
                               uint8_t fromBrightness, uint8_t toBrightness) {
    if (!_ready) {
        return;
    }
    _eyes.playSnoozeWake(_canvas, batteryPct, isCharging, fromBrightness, toBrightness);
}

void UiManager::playShutdown(int32_t batteryPct, bool isCharging, uint8_t startBrightness) {
    if (!_ready) {
        return;
    }
    _eyes.playShutdown(_canvas, batteryPct, isCharging, startBrightness);
}

void UiManager::showBanner(const char* title, const char* subtitle, uint32_t accentColor) {
    if (!_ready) {
        return;
    }

    _canvas.fillSprite(COL_BG);
    _canvas.fillRoundRect(16, 72, 288, 96, 12, COL_CARD);
    _canvas.drawRoundRect(16, 72, 288, 96, 12, accentColor);

    _canvas.setTextDatum(middle_center);
    _canvas.setFont(fontMed());
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(title, 160, 106);

    _canvas.setFont(fontSmall());
    _canvas.setTextColor(accentColor);
    _canvas.drawString(subtitle, 160, 138);

    _canvas.pushSprite(0, 0);
}

UiAction UiManager::handleTouch(const UiState& state) {
    auto detail = M5.Touch.getDetail();
    if (!detail.wasClicked()) {
        return UiAction::NONE;
    }

    const int16_t tx = detail.x;
    const int16_t ty = detail.y;

    // Header navigation button
    if (hitRect(tx, ty, 0, 0, 76, 34)) {
        if (state.screen == UiScreen::DASHBOARD) {
            return UiAction::OPEN_MENU;
        }
        bool busy = (state.bblState == BlackboxState::DOWNLOADING || state.bblState == BlackboxState::ERASING);
        if (!busy) {
            return UiAction::GO_BACK;
        }
        return UiAction::NONE;
    }

    switch (state.screen) {
        case UiScreen::DASHBOARD:
            if (hitRect(tx, ty, 6, STRIP_Y, 308, STRIP_H)) {
                return UiAction::OPEN_TELEMETRY_CFG;
            }
            if (hitRect(tx, ty, BTN1_X, BTN_Y, BTN_W, BTN_H)) {
                return UiAction::TRIGGER_ELRS_BIND;
            }
            if (hitRect(tx, ty, BTN2_X, BTN_Y, BTN_W, BTN_H)) {
                return UiAction::OPEN_GPS_WARMUP;
            }
            if (hitRect(tx, ty, BTN3_X, BTN_Y, BTN_W, BTN_H)) {
                return UiAction::TOGGLE_OTG_POWER;
            }
            break;

        case UiScreen::MENU:
            if (hitRect(tx, ty,   8,  42, 96, 88)) return UiAction::OPEN_DASHBOARD;
            if (hitRect(tx, ty, 112,  42, 96, 88)) return UiAction::OPEN_BLACKBOX;
            if (hitRect(tx, ty, 216,  42, 96, 88)) return UiAction::OPEN_WEATHER;
            if (hitRect(tx, ty,   8, 140, 96, 88)) return UiAction::OPEN_SD_CARD;
            if (hitRect(tx, ty, 112, 140, 96, 88)) return UiAction::OPEN_TELEMETRY_CFG;
            if (hitRect(tx, ty, 216, 140, 96, 88)) return UiAction::OPEN_SYSTEM_CFG;
            break;

        case UiScreen::GPS_WARMUP:
            if (hitRect(tx, ty, 24, 158, 272, 72)) return UiAction::GPS_TOGGLE_WARMUP;
            break;

        case UiScreen::WEATHER:
            if (hitRect(tx, ty, 8, 198, 304, 36)) return UiAction::WEATHER_REFRESH;
            break;

        case UiScreen::BLACKBOX: {
            bool busy = (state.bblState == BlackboxState::DOWNLOADING || state.bblState == BlackboxState::ERASING);
            if (busy) {
                if (hitRect(tx, ty, 50, 152, 220, 74)) return UiAction::BBL_CANCEL;
            } else {
                if (hitRect(tx, ty,   8, 146, 148, 84)) return UiAction::BBL_START_DOWNLOAD;
                if (hitRect(tx, ty, 164, 146, 148, 84)) return UiAction::ASK_ERASE_FLASH;
            }
            break;
        }

        case UiScreen::SD_CARD:
            if (hitRect(tx, ty,   8, 148, 96, 82)) return UiAction::SD_REMOUNT;
            if (hitRect(tx, ty, 112, 148, 96, 82)) return UiAction::TOGGLE_SYS_SD_LOG;
            if (hitRect(tx, ty, 216, 148, 96, 82)) return UiAction::ASK_FORMAT_SD;
            break;

        case UiScreen::TELEMETRY_CFG:
            if (hitRect(tx, ty, 8,  39, 304, 35)) return UiAction::TOGGLE_TELEM_TEMP;
            if (hitRect(tx, ty, 8,  78, 304, 35)) return UiAction::TOGGLE_TELEM_VBAT;
            if (hitRect(tx, ty, 8, 117, 304, 35)) return UiAction::TOGGLE_TELEM_CPU;
            if (hitRect(tx, ty, 8, 156, 304, 35)) return UiAction::TOGGLE_TELEM_VTX;
            if (hitRect(tx, ty, 8, 195, 304, 35)) return UiAction::TOGGLE_TELEM_TRAFFIC;
            break;

        case UiScreen::SYSTEM_CFG:
            if (hitRect(tx, ty, 8,  40, 304, 44)) return UiAction::CYCLE_SYS_LANGUAGE;
            if (hitRect(tx, ty, 8,  89, 304, 44)) return UiAction::OPEN_WIFI_CFG;
            if (hitRect(tx, ty, 8, 138, 304, 44)) return UiAction::OPEN_DISPLAY_IDLE_CFG;
            if (hitRect(tx, ty, 8, 187, 304, 44)) return UiAction::TOGGLE_SYS_SD_LOG;
            break;

        case UiScreen::DISPLAY_IDLE_CFG:
            if (hitRect(tx, ty, 8,  36, 304, 30)) return UiAction::CYCLE_SYS_IDLE_TIME;
            if (hitRect(tx, ty, 8,  69, 304, 30)) return UiAction::TOGGLE_SYS_EYE_STYLE;
            if (hitRect(tx, ty, 8, 102, 304, 30)) return UiAction::CYCLE_SYS_EYE_COLOR;
            if (hitRect(tx, ty, 8, 135, 304, 30)) return UiAction::CYCLE_SYS_SLEEP_TIME;
            if (hitRect(tx, ty, 8, 168, 304, 30)) return UiAction::CYCLE_SYS_BRIGHTNESS;
            if (hitRect(tx, ty, 8, 201, 304, 30)) return UiAction::TOGGLE_SYS_FLIP;
            break;

        case UiScreen::WIFI_CFG:
            // Tapping the status card opens the live Wi-Fi network scanner anytime
            if (hitRect(tx, ty,   8,  38, 304, 100)) return UiAction::OPEN_WIFI_SCAN;
            if (hitRect(tx, ty,   8, 148,  96,  82)) return UiAction::SET_WIFI_OFF;
            if (hitRect(tx, ty, 112, 148,  96,  82)) return UiAction::SET_WIFI_HOTSPOT;
            if (hitRect(tx, ty, 216, 148,  96,  82)) {
                // If no saved Wi-Fi or already in STATION mode, open network scanner directly!
                if (state.wifiMode == AppConfig::WifiMode::STATION ||
                    !state.wifiSavedSsid || !state.wifiSavedSsid[0]) {
                    return UiAction::OPEN_WIFI_SCAN;
                }
                return UiAction::SET_WIFI_STATION;
            }
            break;

        case UiScreen::WIFI_SCAN: {
            constexpr int PER_PAGE = 4;
            for (int row = 0; row < PER_PAGE; ++row) {
                const int y = 38 + row * 40;
                if (hitRect(tx, ty, 8, y, 304, 36)) {
                    int idx = state.scanPage * PER_PAGE + row;
                    if (idx < state.scanCount) {
                        _selectedScanIdx = idx;
                        return UiAction::WIFI_SCAN_SELECT_NET;
                    }
                }
            }
            if (hitRect(tx, ty,   8, 200,  74, 34)) return UiAction::WIFI_SCAN_PREV_PAGE;
            if (hitRect(tx, ty,  88, 200, 144, 34)) return UiAction::WIFI_SCAN_RESCAN;
            if (hitRect(tx, ty, 238, 200,  74, 34)) return UiAction::WIFI_SCAN_NEXT_PAGE;
            break;
        }

        case UiScreen::WIFI_KEYBOARD: {
            static constexpr const char* ROW0[4] = {
                "qwertyuiop",
                "QWERTYUIOP",
                "1234567890",
                "()[]{}<>\\|"
            };
            static constexpr const char* ROW1[4] = {
                "asdfghjkl",
                "ASDFGHJKL",
                "-_.!?@#$%&",
                "`'\"~^!?/:;"
            };
            static constexpr const char* ROW2[4] = {
                "zxcvbnm",
                "ZXCVBNM",
                "+=*/:;,",
                ".,-_+=*"
            };
            const uint8_t L = (_kbLayer < 4) ? _kbLayer : 0;

            // Top-right OK button
            if (hitRect(tx, ty, 244, 34, 72, 32)) return UiAction::WIFI_KB_SUBMIT;

            // Row 0 (10 keys)
            if (ty >= 66 && ty <= 108) {
                int i = (tx - 5) / 31;
                if (i >= 0 && i < 10) {
                    _typedChar = ROW0[L][i];
                    return UiAction::WIFI_KB_CHAR;
                }
            }
            // Row 1
            if (ty >= 109 && ty <= 150) {
                const int r1Count = (L < 2) ? 9 : 10;
                const int r1Step  = (L < 2) ? 34 : 31;
                const int r1X0    = (L < 2) ? 7 : 5;
                int i = (tx - r1X0) / r1Step;
                if (i >= 0 && i < r1Count) {
                    _typedChar = ROW1[L][i];
                    return UiAction::WIFI_KB_CHAR;
                }
            }
            // Row 2
            if (ty >= 151 && ty <= 192) {
                if (tx <= 52) {
                    // Toggle abc<->ABC or 123<->#+=
                    if (L == 0) _kbLayer = 1;
                    else if (L == 1) _kbLayer = 0;
                    else if (L == 2) _kbLayer = 3;
                    else _kbLayer = 2;
                    _typedChar = '\0';
                    return UiAction::WIFI_KB_CHAR; // '\0' redraws layer without appending char
                }
                if (tx >= 272) {
                    return UiAction::WIFI_KB_BACKSPACE;
                }
                int i = (tx - 54) / 31;
                if (i >= 0 && i < 7) {
                    _typedChar = ROW2[L][i];
                    return UiAction::WIFI_KB_CHAR;
                }
            }
            // Row 3
            if (ty >= 193 && ty <= 238) {
                if (tx <= 64) {
                    _kbLayer = (L < 2) ? 2 : 0;
                    _typedChar = '\0';
                    return UiAction::WIFI_KB_CHAR; // '\0' triggers keyboard redraw without appending
                }
                if (tx >= 65 && tx <= 193) {
                    _typedChar = ' ';
                    return UiAction::WIFI_KB_CHAR;
                }
                if (tx >= 194 && tx <= 236) {
                    _typedChar = (L < 2) ? '.' : '-';
                    return UiAction::WIFI_KB_CHAR;
                }
                if (tx >= 237) {
                    return UiAction::WIFI_KB_SUBMIT;
                }
            }
            break;
        }

        case UiScreen::CONFIRM_FORMAT:
            if (hitRect(tx, ty,  12, 162, 142, 66)) return UiAction::GO_BACK;
            if (hitRect(tx, ty, 166, 162, 142, 66)) return UiAction::CONFIRM_FORMAT_SD;
            break;

        case UiScreen::CONFIRM_ERASE:
            if (hitRect(tx, ty,  12, 162, 142, 66)) return UiAction::GO_BACK;
            if (hitRect(tx, ty, 166, 162, 142, 66)) return UiAction::CONFIRM_ERASE_FLASH;
            break;
    }

    return UiAction::NONE;
}

bool UiManager::wasScreenTapped() {
    auto d = M5.Touch.getDetail();
    return d.wasPressed() || d.wasClicked();
}
