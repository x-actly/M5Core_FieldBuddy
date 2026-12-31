#pragma once

#include "blackbox_dl.h"
#include "config.h"
#include "i18n.h"
#include "msp_telemetry.h"
#include "robot_eyes.h"
#include "weather_manager.h"
#include "wifi_bridge.h"

#include <M5Unified.h>
#include <stdint.h>

enum class UiScreen : uint8_t {
    DASHBOARD = 0,
    MENU,
    BLACKBOX,
    GPS_WARMUP,
    WEATHER,
    DIAG_MENU,
    DIAG_PREFLIGHT,
    DIAG_RC,
    DIAG_IMU,
    DIAG_ACC_CAL,
    DIAG_PROFILES,
    DIAG_UART,
    SD_CARD,
    TELEMETRY_CFG,
    SYSTEM_CFG,
    DISPLAY_IDLE_CFG,
    AUDIO_CFG,
    WIFI_CFG,
    WIFI_SCAN,
    WIFI_KEYBOARD,
    CONFIRM_FORMAT,
    CONFIRM_ERASE,
};

enum class UiAction : uint8_t {
    NONE = 0,
    // Navigation
    OPEN_MENU,
    OPEN_DASHBOARD,
    OPEN_BLACKBOX,
    OPEN_GPS_WARMUP,
    OPEN_WEATHER,
    OPEN_DIAG_MENU,
    OPEN_DIAG_PREFLIGHT,
    OPEN_DIAG_RC,
    OPEN_DIAG_IMU,
    OPEN_DIAG_ACC_CAL,
    OPEN_DIAG_PROFILES,
    OPEN_DIAG_UART,
    OPEN_SD_CARD,
    OPEN_TELEMETRY_CFG,
    OPEN_SYSTEM_CFG,
    OPEN_DISPLAY_IDLE_CFG,
    OPEN_AUDIO_CFG,
    OPEN_WIFI_CFG,
    GO_BACK,

    // GPS Warm-Up actions
    GPS_TOGGLE_WARMUP,

    // Weather actions
    WEATHER_REFRESH,

    // Diagnose actions
    DIAG_CAL_ACC,
    DIAG_SELECT_PID,
    DIAG_SELECT_RATE,

    // Dashboard controls
    TRIGGER_ELRS_BIND,
    TOGGLE_OTG_POWER,

    // Wi-Fi Web-UI mode selection & direct network join
    SET_WIFI_OFF,
    SET_WIFI_HOTSPOT,
    SET_WIFI_STATION,
    OPEN_WIFI_SCAN,
    WIFI_SCAN_RESCAN,
    WIFI_SCAN_PREV_PAGE,
    WIFI_SCAN_NEXT_PAGE,
    WIFI_SCAN_SELECT_NET,
    WIFI_KB_CHAR,
    WIFI_KB_BACKSPACE,
    WIFI_KB_SUBMIT,

    // Telemetry toggles
    TOGGLE_TELEM_TEMP,
    TOGGLE_TELEM_VBAT,
    TOGGLE_TELEM_CPU,
    TOGGLE_TELEM_VTX,
    TOGGLE_TELEM_TRAFFIC,

    // System & Display/Idle toggles
    CYCLE_SYS_LANGUAGE,
    CYCLE_SYS_IDLE_TIME,
    TOGGLE_SYS_EYE_STYLE,
    CYCLE_SYS_EYE_COLOR,
    CYCLE_SYS_SLEEP_TIME,
    TOGGLE_SYS_SD_LOG,
    CYCLE_SYS_BRIGHTNESS,
    TOGGLE_SYS_FLIP,

    // Audio settings toggles
    CYCLE_SYS_VOLUME,
    TOGGLE_SYS_SOUND_SIGNALS,
    TOGGLE_SYS_SOUND_BUDDY,
    TOGGLE_SYS_SOUND_TOUCH,
    PLAY_SOUND_TEST,

    // SD Card actions
    SD_REMOUNT,
    ASK_FORMAT_SD,
    CONFIRM_FORMAT_SD,

    // Blackbox actions
    BBL_START_DOWNLOAD,
    BBL_CANCEL,
    ASK_ERASE_FLASH,
    CONFIRM_ERASE_FLASH,
    CONFIRM_SAVE_ERASE_FLASH,
};

enum class ElrsBindState : uint8_t {
    IDLE = 0,
    BINDING = 1,
    BOUND = 2,
    TIMEOUT = 3,
};

struct UiState {
    UiScreen screen = UiScreen::DASHBOARD;

    // FC / USB state
    bool fcConnected = false;
    const char* fcName = "No FC";
    const char* fcStatus = "Plug in FC";
    uint16_t fcVid = 0;
    uint16_t fcPid = 0;
    bool fcHasVersion = false;
    const char* fcVersion = "";
    bool fcHasTarget = false;
    const char* fcTarget = "";
    bool fcHasMcu = false;
    const char* fcMcu = "";

    // GPS Warm-Up telemetry
    bool gpsWarmupActive = false;
    bool gpsValid = false;
    bool gpsHasStats = false;
    uint8_t gpsFixType = 0;
    uint8_t gpsNumSat = 0;
    uint8_t gpsMaxSat = 0;
    int16_t gpsAltM = 0;
    uint16_t gpsHdopX100 = 0;
    uint32_t gpsPackets = 0;
    uint32_t gpsElapsedSec = 0;

    // Live MSP telemetry
    bool fcTempValid = false;
    int16_t fcTempC = 0;
    bool vbatValid = false;
    float vbatV = 0.0f;
    uint8_t cellCount = 0;
    bool cpuValid = false;
    uint16_t cpuLoadPct = 0;
    bool vtxValid = false;
    const char* vtxLabel = "--";
    bool vtxPitMode = false;

    // Blackbox Dataflash & Download state
    bool flashValid = false;
    bool flashSupported = false;
    bool flashReady = false;
    uint32_t flashTotalBytes = 0;
    uint32_t flashUsedBytes = 0;

    BlackboxState bblState = BlackboxState::IDLE;
    uint32_t bblBytesDone = 0;
    uint32_t bblTotalBytes = 0;
    uint8_t bblProgressPct = 0;
    float bblSpeedKbps = 0.0f;
    const char* bblStatusMsg = "";
    bool eraseUnsaved = false; // Confirm dialog: FC log has no complete backup on SD
    bool eraseCanSave = false; // Confirm dialog: offer "save & erase"

    // SD Card state
    bool sdMounted = false;
    const char* sdCardType = "NONE";
    const char* sdLastError = "";
    uint64_t sdTotalBytes = 0;
    uint64_t sdFreeBytes = 0;
    uint16_t sdBblCount = 0;
    uint32_t sdLogSize = 0;

    // Wireless state (BLE Betaflight bridge + optional Wi-Fi Web-UI)
    const char* bleName = AppConfig::BLE_DEVICE_NAME;
    bool wirelessClientConnected = false;
    bool bleSubscribed = false;
    uint16_t bleMtu = 23;

    AppConfig::WifiMode wifiMode = AppConfig::WifiMode::OFF;
    bool wifiConnected = false;
    bool wifiConnecting = false;
    const char* wifiIp = "";
    const char* wifiActiveSsid = "";
    const char* wifiSavedSsid = "";
    const char* wifiApSsid = AppConfig::WIFI_AP_SSID;
    const char* wifiApPass = AppConfig::WIFI_AP_PASSWORD;
    uint8_t wifiStations = 0;

    // Wi-Fi touchscreen scan & password entry state
    const WifiScanEntry* scanResults = nullptr;
    int scanCount = 0;
    int scanPage = 0;
    const char* kbSsid = "";
    const char* kbPass = "";

    // Traffic counters
    uint32_t rxBytes = 0;
    uint32_t txBytes = 0;
    bool rxActive = false;
    bool txActive = false;

    // Power / Battery & RX
    bool otgPowerOn = false;
    ElrsBindState elrsBindState = ElrsBindState::IDLE;
    uint8_t elrsBindSecLeft = 0;
    bool elrsBannerVisible = false;
    int32_t batteryPct = -1;
    bool isCharging = false;
    int16_t vbusMv = 0;
    int usbDevCount = 0;

    // Persisted user settings
    AppConfig::TelemetrySettings telemCfg;
    AppConfig::SystemSettings sysCfg;

    // Weather state (Open-Meteo)
    WeatherData weather;
    bool weatherHasLoc = false;
    const char* weatherLocName = "";

    // Quad-Diagnose MSP state (Features 1-6)
    bool diagStatusValid = false;
    uint32_t diagArmFlags = 0;
    uint16_t diagSensors = 0;
    uint16_t diagCycleUs = 0;
    uint16_t diagI2cErr = 0;
    uint64_t diagModeFlags = 0;
    uint8_t diagPidProf = 0;
    uint8_t diagRateProf = 0;
    float diagCurrentA = 0.0f;
    uint16_t diagMah = 0;
    uint16_t diagRssi = 0;
    bool diagRcValid = false;
    uint8_t diagRcCount = 0;
    const uint16_t* diagRcCh = nullptr;
    bool diagBoxValid = false;
    uint8_t diagBoxCount = 0;
    const uint8_t* diagBoxIds = nullptr;
    bool diagImuValid = false;
    int16_t diagGyro[3] = {};
    bool diagAttValid = false;
    float diagRollDeg = 0.0f;
    float diagPitchDeg = 0.0f;
    int16_t diagYawDeg = 0;
    bool diagAdvValid = false;
    uint8_t diagMotorProto = 0;
    uint8_t diagPidDenom = 1;
    bool diagRxCfgValid = false;
    uint8_t diagRxProto = 0;
    bool diagSerialValid = false;
    uint8_t diagSerialCount = 0;
    const SerialPortEntry* diagSerialPorts = nullptr;
};

class UiManager {
public:
    UiManager() = default;

    bool begin(uint8_t brightness = 160, bool flipped = false);
    void setBrightness(uint8_t brightness);
    void setRotationFlipped(bool flipped);
    void render(const UiState& state);
    void resetEyes(uint32_t nowMs);
    void setEyeStyle(AppConfig::EyeStyle style) { _eyes.setStyle(style); }
    void setWeatherEffect(WeatherEffect fx) { _eyes.setWeatherEffect(fx); }
    void applyEyeSettings(const AppConfig::SystemSettings& cfg) { _eyes.applySettings(cfg); }
    void triggerEmote(RobotEyes::Emote emote, uint32_t nowMs, uint32_t durationMs = 6000UL) {
        _eyes.triggerEmote(emote, nowMs, durationMs);
    }
    void clearEmote() { _eyes.clearEmote(); }
    RobotEyes::Emote getActiveEmote(uint32_t nowMs) const { return _eyes.getActiveEmote(nowMs); }
    bool isEmoteActive(uint32_t nowMs) const { return _eyes.isEmoteActive(nowMs); }
    void renderEyes(uint32_t nowMs, int32_t batteryPct, bool isCharging = false,
                    bool sleeping = false,
                    RobotEyes::WifiIndicator wifiInd = RobotEyes::WifiIndicator::OFF);
    void playBootWink(int32_t batteryPct, bool isCharging, uint8_t targetBrightness);
    void playSnoozeWake(int32_t batteryPct, bool isCharging,
                        uint8_t fromBrightness, uint8_t toBrightness);
    void playShutdown(int32_t batteryPct, bool isCharging, uint8_t startBrightness);
    void renderOtaEyes(uint32_t bytesWritten, int8_t pct, bool done, bool error, const char* subText);
    void showBanner(const char* title, const char* subtitle, uint32_t accentColor = 0x38BDF8u);

    // Process touch input for the currently active screen (call after M5.update())
    UiAction handleTouch(const UiState& state);
    bool wasScreenTapped();
    int getSelectedScanIndex() const { return _selectedScanIdx; }
    int getSelectedProfileIndex() const { return _selectedProfIdx; }
    char getTypedChar() const { return _typedChar; }
    void resetKeyboardLayer() { _kbLayer = 0; }

private:
    static void formatBytes(uint64_t bytes, char* out, size_t outSize);
    static void formatBytesShort(uint64_t bytes, char* out, size_t outSize);

    void drawHeader(const UiState& s, const char* title, bool showMenuBtn, bool backDisabled = false);
    void drawDashboard(const UiState& s);
    void drawFcCard(const UiState& s);
    void drawWirelessCard(const UiState& s);
    void drawTelemetryStrip(const UiState& s);
    void drawDashboardButtons(const UiState& s);

    void drawMainMenu(const UiState& s);
    void drawBlackboxScreen(const UiState& s);
    void drawGpsWarmupScreen(const UiState& s);
    void drawWeatherScreen(const UiState& s);
    void drawWeatherIcon(int cx, int cy, uint8_t wmoCode, bool isDay);
    void drawDiagMenuScreen(const UiState& s);
    void drawDiagPreflightScreen(const UiState& s);
    void drawDiagRcScreen(const UiState& s);
    void drawDiagImuScreen(const UiState& s);
    void drawDiagAccCalScreen(const UiState& s);
    void drawDiagProfilesScreen(const UiState& s);
    void drawDiagUartScreen(const UiState& s);
    void drawSdCardScreen(const UiState& s);
    void drawTelemetryConfigScreen(const UiState& s);
    void drawSystemConfigScreen(const UiState& s);
    void drawDisplayIdleConfigScreen(const UiState& s);
    void drawAudioConfigScreen(const UiState& s);
    void drawWifiConfigScreen(const UiState& s);
    void drawWifiScanScreen(const UiState& s);
    void drawWifiKeyboardScreen(const UiState& s);
    void drawEraseUnsavedScreen(const UiState& s);
    void drawConfirmScreen(const UiState& s, const char* title, const char* line1,
                           const char* line2, const char* confirmLabel);

    void drawButton(int x, int y, int w, int h,
                    const char* topLabel, const char* mainLabel,
                    uint32_t fillColor, uint32_t borderColor, uint32_t textColor);
    void drawToggleRow(int y, int h, const char* label, const char* badgeText,
                       bool active, uint32_t activeCol);

    M5Canvas _canvas{&M5.Display};
    RobotEyes _eyes;
    bool _ready = false;
    int _selectedScanIdx = -1;
    int _selectedProfIdx = 0;
    char _typedChar = '\0';
    uint8_t _kbLayer = 0; // 0=abc, 1=ABC, 2=123, 3=#+=
};
