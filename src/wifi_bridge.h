#pragma once

#include "blackbox_dl.h"
#include "ble_bridge.h"
#include "config.h"
#include "msp_telemetry.h"
#include "sd_manager.h"
#include "usb_cdc_host.h"
#include "weather_manager.h"

#include <WebServer.h>
#include <WiFi.h>
#include <functional>
#include <stdint.h>

struct WifiScanEntry {
    char ssid[33] = "";
    int32_t rssi = -100;
    bool encrypted = true;
};

struct DevicePerfSnapshot {
    uint8_t cpuLoadPct = 0;
    uint16_t maxLoopMs = 0;
    uint16_t loopHz = 0;
    int16_t vbatMv = 0;
    int16_t vbusMv = 0;
};

struct WifiWebCallbacks {
    std::function<int32_t()> getBatteryPct;
    std::function<bool()> isCharging;
    std::function<bool()> getOtgPower;
    std::function<bool(bool)> setOtgPower;

    std::function<AppConfig::TelemetrySettings()> getTelemSettings;
    std::function<void(const AppConfig::TelemetrySettings&)> setTelemSettings;

    std::function<AppConfig::SystemSettings()> getSysSettings;
    std::function<void(const AppConfig::SystemSettings&)> setSysSettings;

    std::function<bool(bool)> startBlackboxDownload; // arg: erase FC flash after verified save
    std::function<bool()> isBlackboxUnsaved;
    std::function<void()> cancelBlackbox;
    std::function<bool()> startBlackboxErase;

    std::function<void()> toggleGpsWarmup;
    std::function<bool()> isGpsWarmupActive;
    std::function<uint32_t()> getGpsElapsedSec;

    std::function<int(char*, size_t)> triggerRxBind;
    std::function<uint8_t()> getRxBindState;
    std::function<uint8_t()> getRxBindSecLeft;

    std::function<void(AppConfig::WifiMode, const char*, const char*)> applyWifiConfig;
    std::function<bool(const char*, const char*)> setHotspotConfig;
    std::function<const char*()> getSavedStaSsid;

    std::function<void(const char*, const char*, uint32_t)> showBanner;
    std::function<void(uint32_t, int8_t, bool, bool, const char*)> renderOtaEyes;
    std::function<void()> requestUiRefresh;
    std::function<bool()> requestShutdown;
    std::function<void(uint8_t)> triggerEmote;
    std::function<uint8_t()> getActiveEmote;

    std::function<void(const char*, float, float)> setWeatherLocation;
    std::function<int(char*, size_t)> useQuadGpsForWeather;
    std::function<DevicePerfSnapshot()> getDevicePerf;

    std::function<void(uint8_t)> playAudioPreview;
    std::function<void(uint8_t)> playAudioSignal; // 1=ACC_OK, 2=OTA_OK, 3=OTA_ERR, 4=OTG_BLK
    std::function<void(uint8_t)> playProfilePips;
};

class WifiBridge {
public:
    WifiBridge() = default;

    void init(UsbCdcHost* usbHost, BleBridge* bleBridge, MspTelemetry* telemetry,
              SdManager* sdMgr, BlackboxDownloader* blackboxDl,
              WeatherManager* weatherMgr,
              const WifiWebCallbacks& callbacks);

    // Dynamically switch Wi-Fi mode without rebooting (OFF / HOTSPOT / STATION)
    bool applyMode(AppConfig::WifiMode mode, const char* staSsid = nullptr, const char* staPass = nullptr);

    // Configure custom SoftAP Hotspot SSID & password (empty falls back to AppConfig defaults)
    void setHotspotCredentials(const char* apSsid, const char* apPass);
    const char* getApSsid() const { return _apSsid; }
    const char* getApPass() const { return _apPass; }

    // Scan nearby Wi-Fi networks for the CoreS3 touchscreen UI (deduplicated & sorted by RSSI)
    int scanNetworksForUi(WifiScanEntry* outList, int maxCount);

    // Pump HTTP Web-UI server and STA connection state (call from main loop)
    void poll();

    AppConfig::WifiMode getMode() const { return _mode; }
    bool isActive() const { return _mode != AppConfig::WifiMode::OFF; }
    bool isConnected() const { return _webRunning; }
    bool isConnecting() const { return _mode == AppConfig::WifiMode::STATION && !_staConnected; }
    bool isOtaInProgress() const { return _otaInProgress; }
    bool isGpsViewActive(uint32_t nowMs) const {
        return _gpsViewUntilMs != 0 && static_cast<int32_t>(_gpsViewUntilMs - nowMs) > 0;
    }
    bool isDiagViewActive(uint32_t nowMs) const {
        return _diagViewUntilMs != 0 && static_cast<int32_t>(_diagViewUntilMs - nowMs) > 0;
    }
    uint8_t getStationCount() const { return (_mode == AppConfig::WifiMode::HOTSPOT) ? WiFi.softAPgetStationNum() : 0; }
    const char* getIp() const { return _ip; }
    const char* getActiveSsid() const { return _activeSsid; }

private:
    void startHttpAndMdns();
    void stopAll();
    void setupWebRoutes();

    void handleRoot();
    void handleStatusApi();
    void handleToggleOtg();
    void handleTelemSettings();
    void handleSysSettings();
    void handlePowerOff();
    void handleEyesEmote();
    void handleBlackboxDownload();
    void handleBlackboxCancel();
    void handleBlackboxErase();
    void handleGpsToggle();
    void handleTimeSync();
    void handleGpsSatsApi();
    void handleRxBind();
    void handleSdFilesApi();
    void handleSdDownload();
    void handleSdClearLog();
    void handleRecentLogsApi();
    void handleSdRemount();
    void handleSdFormat();
    void handleWifiScan();
    void handleWifiConfig();
    void handleHotspotConfig();
    void handleWeatherApi();
    void handleWeatherSearch();
    void handleWeatherLocation();
    void handleWeatherFromGps();
    void handleWeatherRefresh();
    void handleDiagApi();
    void handleDiagCalAcc();
    void handleDiagCalAccState();
    void handleDiagSelectProfile();
    void handleAudioTest();
    void handleOtaComplete();
    void handleOtaUpload();

    UsbCdcHost* _usb = nullptr;
    BleBridge* _ble = nullptr;
    MspTelemetry* _telemetry = nullptr;
    SdManager* _sd = nullptr;
    BlackboxDownloader* _bbl = nullptr;
    WeatherManager* _weather = nullptr;
    WifiWebCallbacks _cb;

    WebServer _web{80};
    bool _routesRegistered = false;
    bool _webRunning = false;
    bool _mdnsRunning = false;
    uint32_t _gpsViewUntilMs = 0;
    uint32_t _diagViewUntilMs = 0;

    AppConfig::WifiMode _mode = AppConfig::WifiMode::OFF;
    bool _staConnected = false;
    uint32_t _staConnectStartMs = 0;

    bool _otaInProgress = false;
    bool _otaOk = false;
    bool _otaRejected = false; // Blackbox transfer was running: nothing touched
    size_t _otaWritten = 0;
    size_t _otaTotal = 0;
    uint32_t _lastOtaBannerMs = 0;
    char _otaError[64] = "";

    char _ip[20] = "";
    char _activeSsid[36] = "";
    char _apSsid[36] = "FieldBuddy";
    char _apPass[68] = "fieldbuddy";
    char _pendingSsid[36] = "";
    char _pendingPass[68] = "";
    bool _pendingModeSwitch = false;
    AppConfig::WifiMode _pendingMode = AppConfig::WifiMode::OFF;
    uint32_t _pendingSwitchAtMs = 0;
};
