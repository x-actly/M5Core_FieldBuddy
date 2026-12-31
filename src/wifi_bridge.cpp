#include "wifi_bridge.h"
#include "device_clock.h"
#include "robot_eyes.h"
#include "web_ui_html.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <SD.h>
#include <Update.h>

namespace {

bool isSafeSdPath(const String& p) {
    if (p.indexOf("..") >= 0 || p.indexOf('\\') >= 0) {
        return false;
    }
    return p.startsWith("/blackbox/") || p.startsWith("/logs/");
}

String escapeJson(const char* s) {
    String out;
    if (!s) return out;
    while (*s) {
        char c = *s++;
        if (c == '"' || c == '\\') {
            out += '\\';
        }
        if (static_cast<uint8_t>(c) >= 0x20) {
            out += c;
        }
    }
    return out;
}

} // namespace

void WifiBridge::init(UsbCdcHost* usbHost, BleBridge* bleBridge, MspTelemetry* telemetry,
                      SdManager* sdMgr, BlackboxDownloader* blackboxDl,
                      WeatherManager* weatherMgr,
                      const WifiWebCallbacks& callbacks) {
    _usb = usbHost;
    _ble = bleBridge;
    _telemetry = telemetry;
    _sd = sdMgr;
    _bbl = blackboxDl;
    _weather = weatherMgr;
    _cb = callbacks;
    setupWebRoutes();
}

void WifiBridge::stopAll() {
    if (_webRunning) {
        _web.stop();
        _webRunning = false;
    }
    if (_mdnsRunning) {
        MDNS.end();
        _mdnsRunning = false;
    }
    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    _staConnected = false;
    _ip[0] = '\0';
    _activeSsid[0] = '\0';
}

void WifiBridge::startHttpAndMdns() {
    if (!_webRunning) {
        _web.enableDelay(false);
        _web.begin();
        _webRunning = true;
    }
    if (!_mdnsRunning) {
        if (MDNS.begin(AppConfig::WIFI_MDNS_HOST)) {
            MDNS.addService("http", "tcp", 80);
            _mdnsRunning = true;
        }
    }
}

void WifiBridge::setHotspotCredentials(const char* apSsid, const char* apPass) {
    if (apSsid && apSsid[0] != '\0') {
        snprintf(_apSsid, sizeof(_apSsid), "%s", apSsid);
    } else {
        snprintf(_apSsid, sizeof(_apSsid), "%s", AppConfig::WIFI_AP_SSID);
    }

    if (apPass && strlen(apPass) >= 8) {
        snprintf(_apPass, sizeof(_apPass), "%s", apPass);
    } else {
        snprintf(_apPass, sizeof(_apPass), "%s", AppConfig::WIFI_AP_PASSWORD);
    }
}

bool WifiBridge::applyMode(AppConfig::WifiMode mode, const char* staSsid, const char* staPass) {
    _pendingModeSwitch = false;
    stopAll();
    _mode = mode;

    if (mode == AppConfig::WifiMode::OFF) {
        if (_sd) {
            _sd->logf("WIFI", "Wi-Fi deaktiviert");
        }
        return true;
    }

    WiFi.persistent(false);
    WiFi.setSleep(true); // Modem sleep plays nicely with BLE coexistence

    if (mode == AppConfig::WifiMode::HOTSPOT) {
        WiFi.mode(WIFI_AP);
        bool ok = WiFi.softAP(
            _apSsid,
            _apPass,
            AppConfig::WIFI_AP_CHANNEL,
            0,
            2
        );
        if (!ok) {
            _mode = AppConfig::WifiMode::OFF;
            return false;
        }

        IPAddress ip = WiFi.softAPIP();
        snprintf(_ip, sizeof(_ip), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
        snprintf(_activeSsid, sizeof(_activeSsid), "%s", _apSsid);
        startHttpAndMdns();

        if (_sd) {
            _sd->logf("WIFI", "Hotspot aktiv: %s (%s)", _activeSsid, _ip);
        }
        return true;
    }

    // STATION mode: join user's existing Wi-Fi network
    if (!staSsid || staSsid[0] == '\0') {
        _mode = AppConfig::WifiMode::OFF;
        return false;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(staSsid, staPass ? staPass : "");
    snprintf(_activeSsid, sizeof(_activeSsid), "%s", staSsid);
    _staConnected = false;
    _staConnectStartMs = millis();
    _ip[0] = '\0';

    if (_sd) {
        _sd->logf("WIFI", "Verbinde mit WLAN: %s", _activeSsid);
    }
    return true;
}

int WifiBridge::scanNetworksForUi(WifiScanEntry* outList, int maxCount) {
    if (!outList || maxCount <= 0) {
        return 0;
    }

    const AppConfig::WifiMode prevMode = _mode;
    bool pausedStaReconnect = false;

    if (prevMode == AppConfig::WifiMode::OFF) {
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        delay(120);
    } else if (prevMode == AppConfig::WifiMode::HOTSPOT) {
        WiFi.mode(WIFI_AP_STA);
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        delay(100);
    } else if (prevMode == AppConfig::WifiMode::STATION && !_staConnected) {
        // ESP32-S3 rejects esp_wifi_scan_start() immediately (-2) while STA is actively connecting!
        // Pause pending auto-reconnect without erasing STA config so we can cleanly scan.
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        pausedStaReconnect = true;
        delay(150);
    }

    WiFi.scanDelete();
    int rawCount = WiFi.scanNetworks(false, false);

    // Retry once if the ESP32 Wi-Fi driver was still busy switching state (e.g. while connected/roaming)
    if (rawCount < 0) {
        if (prevMode == AppConfig::WifiMode::STATION && !pausedStaReconnect) {
            WiFi.setAutoReconnect(false);
            WiFi.disconnect(false, false);
            pausedStaReconnect = true;
        }
        delay(200);
        WiFi.scanDelete();
        rawCount = WiFi.scanNetworks(false, false);
    }

    int count = 0;

    for (int i = 0; i < rawCount; ++i) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) {
            continue;
        }
        int32_t rssi = WiFi.RSSI(i);
        bool enc = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);

        // Deduplicate by SSID (keep strongest signal)
        int dupIdx = -1;
        for (int j = 0; j < count; ++j) {
            if (strcmp(outList[j].ssid, ssid.c_str()) == 0) {
                dupIdx = j;
                break;
            }
        }
        if (dupIdx >= 0) {
            if (rssi > outList[dupIdx].rssi) {
                outList[dupIdx].rssi = rssi;
                outList[dupIdx].encrypted = enc;
            }
            continue;
        }

        if (count < maxCount) {
            snprintf(outList[count].ssid, sizeof(outList[count].ssid), "%s", ssid.c_str());
            outList[count].rssi = rssi;
            outList[count].encrypted = enc;
            count++;
        }
    }

    WiFi.scanDelete();

    // Sort strongest signal first
    for (int i = 0; i < count; ++i) {
        for (int j = i + 1; j < count; ++j) {
            if (outList[j].rssi > outList[i].rssi) {
                WifiScanEntry tmp = outList[i];
                outList[i] = outList[j];
                outList[j] = tmp;
            }
        }
    }

    if (prevMode == AppConfig::WifiMode::OFF) {
        WiFi.mode(WIFI_OFF);
    } else if (prevMode == AppConfig::WifiMode::HOTSPOT) {
        WiFi.mode(WIFI_AP);
    } else if (prevMode == AppConfig::WifiMode::STATION && pausedStaReconnect) {
        WiFi.setAutoReconnect(true);
        WiFi.reconnect();
    }

    if (_sd) {
        _sd->logf("WIFI", "Touchscreen WLAN-Scan: %d Netzwerke gefunden (raw=%d)", count, rawCount);
    }
    return count;
}

void WifiBridge::setupWebRoutes() {
    if (_routesRegistered) {
        return;
    }
    _routesRegistered = true;

    _web.on("/", HTTP_GET, [this]() { handleRoot(); });
    _web.on("/api/status", HTTP_GET, [this]() { handleStatusApi(); });
    _web.on("/api/otg", HTTP_POST, [this]() { handleToggleOtg(); });
    _web.on("/api/settings/telemetry", HTTP_POST, [this]() { handleTelemSettings(); });
    _web.on("/api/settings/system", HTTP_POST, [this]() { handleSysSettings(); });
    _web.on("/api/system/poweroff", HTTP_POST, [this]() { handlePowerOff(); });
    _web.on("/api/eyes/emote", HTTP_POST, [this]() { handleEyesEmote(); });
    _web.on("/api/blackbox/download", HTTP_POST, [this]() { handleBlackboxDownload(); });
    _web.on("/api/blackbox/cancel", HTTP_POST, [this]() { handleBlackboxCancel(); });
    _web.on("/api/blackbox/erase", HTTP_POST, [this]() { handleBlackboxErase(); });
    _web.on("/api/gps/toggle", HTTP_POST, [this]() { handleGpsToggle(); });
    _web.on("/api/gps/sats", HTTP_GET, [this]() { handleGpsSatsApi(); });
    _web.on("/api/rx/bind", HTTP_POST, [this]() { handleRxBind(); });
    _web.on("/api/sd/files", HTTP_GET, [this]() { handleSdFilesApi(); });
    _web.on("/api/sd/download", HTTP_GET, [this]() { handleSdDownload(); });
    _web.on("/api/sd/clearlog", HTTP_POST, [this]() { handleSdClearLog(); });
    _web.on("/api/logs/recent", HTTP_GET, [this]() { handleRecentLogsApi(); });
    _web.on("/api/sd/remount", HTTP_POST, [this]() { handleSdRemount(); });
    _web.on("/api/sd/format", HTTP_POST, [this]() { handleSdFormat(); });
    _web.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
    _web.on("/api/wifi/config", HTTP_POST, [this]() { handleWifiConfig(); });
    _web.on("/api/wifi/hotspot", HTTP_POST, [this]() { handleHotspotConfig(); });
    _web.on("/api/weather", HTTP_GET, [this]() { handleWeatherApi(); });
    _web.on("/api/weather/search", HTTP_GET, [this]() { handleWeatherSearch(); });
    _web.on("/api/weather/location", HTTP_POST, [this]() { handleWeatherLocation(); });
    _web.on("/api/weather/from_gps", HTTP_POST, [this]() { handleWeatherFromGps(); });
    _web.on("/api/weather/refresh", HTTP_POST, [this]() { handleWeatherRefresh(); });
    _web.on("/api/time", HTTP_POST, [this]() { handleTimeSync(); });
    _web.on("/api/diag", HTTP_GET, [this]() { handleDiagApi(); });
    _web.on("/api/diag/cal_acc", HTTP_POST, [this]() { handleDiagCalAcc(); });
    _web.on("/api/diag/cal_acc", HTTP_GET, [this]() { handleDiagCalAccState(); });
    _web.on("/api/diag/profile", HTTP_POST, [this]() { handleDiagSelectProfile(); });
    _web.on("/api/audio/test", HTTP_POST, [this]() { handleAudioTest(); });
    _web.on(
        "/api/ota",
        HTTP_POST,
        [this]() { handleOtaComplete(); },
        [this]() { handleOtaUpload(); }
    );
}

void WifiBridge::handleRoot() {
    _web.sendHeader("Connection", "close");
    _web.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
}

void WifiBridge::handleStatusApi() {
    char vidPid[16] = "0000:0000";
    if (_usb && _usb->isConnected()) {
        snprintf(vidPid, sizeof(vidPid), "%04X:%04X", _usb->getVid(), _usb->getPid());
    }

    int32_t bat = _cb.getBatteryPct ? _cb.getBatteryPct() : -1;
    bool chg = _cb.isCharging ? _cb.isCharging() : false;
    bool otg = _cb.getOtgPower ? _cb.getOtgPower() : false;

    AppConfig::TelemetrySettings tCfg = _cb.getTelemSettings ? _cb.getTelemSettings() : AppConfig::TelemetrySettings{};
    AppConfig::SystemSettings sCfg = _cb.getSysSettings ? _cb.getSysSettings() : AppConfig::SystemSettings{};

    const uint32_t nowMs = millis();
    const bool tempValid = _telemetry && _telemetry->hasValidTemp(nowMs);
    const int16_t tempC  = tempValid ? _telemetry->getTempC() : 0;
    const bool vbatValid = _telemetry && _telemetry->hasValidVbat(nowMs);
    const float vbat     = vbatValid ? _telemetry->getVbatV() : 0.0f;
    const uint8_t cells  = vbatValid ? _telemetry->getCellCount() : 0;
    const bool cpuValid  = _telemetry && _telemetry->hasValidCpu(nowMs);
    const uint16_t cpu   = cpuValid ? _telemetry->getCpuLoadPct() : 0;
    const bool vtxValid  = _telemetry && _telemetry->hasValidVtx(nowMs);
    const char* vtx      = vtxValid ? _telemetry->getVtxLabel() : "--";

    const char* fcVer    = (_telemetry && _telemetry->hasFcVersion()) ? _telemetry->getFcVersion() : "";
    const char* fcTarget = (_telemetry && _telemetry->hasFcTarget()) ? _telemetry->getFcTarget() : "";
    const char* fcMcu    = (_telemetry && _telemetry->hasFcMcu()) ? _telemetry->getFcMcu() : "";

    const bool flashSup  = _telemetry && _telemetry->isFlashSupported();
    const uint32_t flTot = _telemetry ? _telemetry->getFlashTotalBytes() : 0;
    const uint32_t flUsd = _telemetry ? _telemetry->getFlashUsedBytes() : 0;

    const bool bblBusy   = _bbl && _bbl->isBusy();
    const uint8_t bblSt  = _bbl ? static_cast<uint8_t>(_bbl->getState()) : 0;
    const uint8_t bblPct = _bbl ? _bbl->getProgressPct() : 0;
    const float bblKbps  = _bbl ? _bbl->getSpeedKbps() : 0.0f;
    const char* bblMsg   = _bbl ? _bbl->getStatusMsg() : "Bereit";

    const bool gpsAct    = _cb.isGpsWarmupActive ? _cb.isGpsWarmupActive() : false;
    const uint8_t gpsFix = _telemetry ? _telemetry->getGpsFixType() : 0;
    const uint8_t gpsSat = _telemetry ? _telemetry->getGpsNumSat() : 0;
    const uint8_t gpsMax = _telemetry ? _telemetry->getGpsMaxSat() : 0;
    const int16_t gpsAlt = _telemetry ? _telemetry->getGpsAltM() : 0;
    const uint16_t gpsHd = _telemetry ? _telemetry->getGpsHdopX100() : 0;
    const uint32_t gpsPk = _telemetry ? _telemetry->getGpsPacketCount() : 0;
    const uint32_t gpsSc = _cb.getGpsElapsedSec ? _cb.getGpsElapsedSec() : 0;

    const bool sdMounted = _sd && _sd->isMounted();
    const unsigned long sdFreeMb = sdMounted ? static_cast<unsigned long>(_sd->getFreeBytes() / (1024ULL * 1024ULL)) : 0;
    const unsigned int bblCount  = sdMounted ? _sd->getBlackboxFileCount() : 0;
    const char* sdErr    = _sd ? _sd->getLastError() : "";

    const bool bleConn   = _ble && _ble->isClientConnected();
    const uint16_t bleM  = _ble ? _ble->getMtu() : 23;
    const char* savedSsid = _cb.getSavedStaSsid ? _cb.getSavedStaSsid() : "";
    const uint8_t rxBindSt  = _cb.getRxBindState ? _cb.getRxBindState() : 0;
    const uint8_t rxBindSec = _cb.getRxBindSecLeft ? _cb.getRxBindSecLeft() : 0;
    const bool rxSignal     = _telemetry && _telemetry->hasValidRxState(nowMs) && _telemetry->isRxSignalActive();
    const uint8_t emoteId   = _cb.getActiveEmote ? _cb.getActiveEmote() : 0;
    const WeatherData wx    = _weather ? _weather->getSnapshot() : WeatherData{};
    const DevicePerfSnapshot perf = _cb.getDevicePerf ? _cb.getDevicePerf() : DevicePerfSnapshot{};

    static bool s_staticInfoInit = false;
    static uint32_t s_heapTot = 0;
    static uint32_t s_psramTot = 0;
    static uint32_t s_flashUsed = 0;
    static uint32_t s_flashTot = 0;
    if (!s_staticInfoInit) {
        s_staticInfoInit = true;
        s_heapTot   = ESP.getHeapSize();
        s_psramTot  = ESP.getPsramSize();
        s_flashUsed = ESP.getSketchSize(); // Note: runs esp_image_verify (~200 ms), so cache ONCE!
        s_flashTot  = ESP.getFreeSketchSpace();
        if (s_flashTot < s_flashUsed) s_flashTot = s_flashUsed;
    }

    static float s_chipTempC = 0.0f;
    static uint32_t s_lastTempReadMs = 0;
    if (s_lastTempReadMs == 0 || (nowMs - s_lastTempReadMs) >= 5000UL) {
        s_lastTempReadMs = nowMs;
        s_chipTempC = temperatureRead();
    }

    const uint32_t heapTot   = s_heapTot;
    const uint32_t heapFree  = ESP.getFreeHeap();
    const uint32_t heapMin   = ESP.getMinFreeHeap();
    const uint32_t heapBlk   = ESP.getMaxAllocHeap();
    const uint32_t psramTot  = s_psramTot;
    const uint32_t psramFree = ESP.getFreePsram();
    const uint32_t flashUsed = s_flashUsed;
    const uint32_t flashTot  = s_flashTot;
    const float chipTempC    = s_chipTempC;
    const uint32_t cpuMhz    = getCpuFrequencyMhz();
    const uint32_t uptimeSec = nowMs / 1000UL;
    const int wifiRssi       = (_mode == AppConfig::WifiMode::STATION && _staConnected) ? WiFi.RSSI() : 0;
    const uint8_t apClients  = (_mode == AppConfig::WifiMode::HOTSPOT) ? WiFi.softAPgetStationNum() : 0;

    char json[2304];
    snprintf(
        json,
        sizeof(json),
        "{\"fw\":\"%s\",\"wifiMode\":%u,\"wifiConnected\":%s,\"wifiIp\":\"%s\",\"wifiSsid\":\"%s\",\"savedSsid\":\"%s\",\"apSsid\":\"%s\","
        "\"bleConnected\":%s,\"bleMtu\":%u,"
        "\"fcConnected\":%s,\"fcName\":\"%s\",\"fcVidPid\":\"%s\","
        "\"fcVer\":\"%s\",\"fcTarget\":\"%s\",\"fcMcu\":\"%s\","
        "\"fcTempValid\":%s,\"fcTempC\":%d,\"vbatValid\":%s,\"vbat\":%.2f,\"cells\":%u,"
        "\"cpuValid\":%s,\"cpu\":%u,\"vtxValid\":%s,\"vtx\":\"%s\","
        "\"rxBytes\":%lu,\"txBytes\":%lu,\"battery\":%ld,\"charging\":%s,\"otgPower\":%s,"
        "\"rxBindState\":%u,\"rxBindSec\":%u,\"rxSignal\":%s,"
        "\"sdMounted\":%s,\"sdFreeMb\":%lu,\"bblCount\":%u,\"sdError\":\"%s\","
        "\"flashSupported\":%s,\"flashTotal\":%lu,\"flashUsed\":%lu,"
        "\"bblBusy\":%s,\"bblState\":%u,\"bblPct\":%u,\"bblKbps\":%.1f,\"bblMsg\":\"%s\","
        "\"gpsActive\":%s,\"gpsFix\":%u,\"gpsSats\":%u,\"gpsMaxSat\":%u,\"gpsAlt\":%d,\"gpsHdop\":%u,\"gpsPkt\":%lu,\"gpsSec\":%lu,"
        "\"telem\":{\"showFcTemp\":%s,\"showVbat\":%s,\"showCpuLoad\":%s,\"showVtxInfo\":%s,\"showTraffic\":%s},"
        "\"sys\":{\"lang\":%u,\"idle\":%u,\"eyeStyle\":%u,\"eyeColor\":%u,\"eyeSpeed\":%u,\"emoteDur\":%u,"
        "\"idleBat\":%u,\"showWifi\":%s,\"weatherEyes\":%s,\"batMood\":%s,\"bootAnim\":%s,\"flip\":%s,\"otgAutoOff\":%s,\"pauseWifiOnBle\":%s,"
        "\"gpsTarget\":%u,\"sleep\":%u,\"bright\":%u,\"sdLog\":%s,"
        "\"soundVol\":%u,\"soundSig\":%s,\"soundBud\":%s,\"soundTch\":%s},\"emote\":%u,"
        "\"wxValid\":%s,\"wxTemp\":%.1f,\"wxRating\":%u,\"wxEffect\":%u,"
        "\"dev\":{\"cpu\":%u,\"mhz\":%lu,\"maxLoop\":%u,\"loopHz\":%u,"
        "\"heapTot\":%lu,\"heapFree\":%lu,\"heapMin\":%lu,\"heapBlk\":%lu,"
        "\"psramTot\":%lu,\"psramFree\":%lu,\"flashUsed\":%lu,\"flashTot\":%lu,"
        "\"chipTemp\":%.1f,\"uptime\":%lu,\"rssi\":%d,\"apClients\":%u,\"vbatMv\":%d,\"vbusMv\":%d}}",
        AppConfig::FW_VERSION,
        static_cast<unsigned>(_mode),
        isConnected() ? "true" : "false",
        _ip,
        escapeJson(_activeSsid).c_str(),
        escapeJson(savedSsid).c_str(),
        escapeJson(_apSsid).c_str(),
        bleConn ? "true" : "false",
        static_cast<unsigned>(bleM),
        (_usb && _usb->isConnected()) ? "true" : "false",
        (_usb ? _usb->getDeviceName() : "No FC"),
        vidPid,
        fcVer,
        fcTarget,
        fcMcu,
        tempValid ? "true" : "false",
        static_cast<int>(tempC),
        vbatValid ? "true" : "false",
        vbat,
        static_cast<unsigned>(cells),
        cpuValid ? "true" : "false",
        static_cast<unsigned>(cpu),
        vtxValid ? "true" : "false",
        vtx,
        static_cast<unsigned long>(_usb ? _usb->getRxBytes() : 0),
        static_cast<unsigned long>(_usb ? _usb->getTxBytes() : 0),
        static_cast<long>(bat),
        chg ? "true" : "false",
        otg ? "true" : "false",
        static_cast<unsigned>(rxBindSt),
        static_cast<unsigned>(rxBindSec),
        rxSignal ? "true" : "false",
        sdMounted ? "true" : "false",
        sdFreeMb,
        bblCount,
        escapeJson(sdErr).c_str(),
        flashSup ? "true" : "false",
        static_cast<unsigned long>(flTot),
        static_cast<unsigned long>(flUsd),
        bblBusy ? "true" : "false",
        static_cast<unsigned>(bblSt),
        static_cast<unsigned>(bblPct),
        bblKbps,
        escapeJson(bblMsg).c_str(),
        gpsAct ? "true" : "false",
        static_cast<unsigned>(gpsFix),
        static_cast<unsigned>(gpsSat),
        static_cast<unsigned>(gpsMax),
        static_cast<int>(gpsAlt),
        static_cast<unsigned>(gpsHd),
        static_cast<unsigned long>(gpsPk),
        static_cast<unsigned long>(gpsSc),
        tCfg.showFcTemp ? "true" : "false",
        tCfg.showVbat ? "true" : "false",
        tCfg.showCpuLoad ? "true" : "false",
        tCfg.showVtxInfo ? "true" : "false",
        tCfg.showTraffic ? "true" : "false",
        static_cast<unsigned>(sCfg.language),
        static_cast<unsigned>(sCfg.eyesIdleSec),
        static_cast<unsigned>(sCfg.eyeStyle),
        static_cast<unsigned>(sCfg.eyeColor),
        static_cast<unsigned>(sCfg.eyeSpeed),
        static_cast<unsigned>(sCfg.emoteDurSec),
        static_cast<unsigned>(sCfg.idleBatMode),
        sCfg.showWifiIcon ? "true" : "false",
        sCfg.weatherEyes ? "true" : "false",
        sCfg.batMoodEnabled ? "true" : "false",
        sCfg.bootAnimEnabled ? "true" : "false",
        sCfg.flipDisplay ? "true" : "false",
        sCfg.otgAutoOff ? "true" : "false",
        sCfg.pauseWifiOnBle ? "true" : "false",
        static_cast<unsigned>(sCfg.gpsTargetSats),
        static_cast<unsigned>(sCfg.sleepTimeoutMin),
        static_cast<unsigned>(sCfg.brightness),
        sCfg.sdDebugLog ? "true" : "false",
        static_cast<unsigned>(sCfg.soundVolume),
        sCfg.soundSignals ? "true" : "false",
        sCfg.soundBuddy ? "true" : "false",
        sCfg.soundTouch ? "true" : "false",
        static_cast<unsigned>(emoteId),
        wx.valid ? "true" : "false",
        wx.tempC,
        static_cast<unsigned>(wx.rating),
        static_cast<unsigned>(wx.effect),
        static_cast<unsigned>(perf.cpuLoadPct),
        static_cast<unsigned long>(cpuMhz),
        static_cast<unsigned>(perf.maxLoopMs),
        static_cast<unsigned>(perf.loopHz),
        static_cast<unsigned long>(heapTot),
        static_cast<unsigned long>(heapFree),
        static_cast<unsigned long>(heapMin),
        static_cast<unsigned long>(heapBlk),
        static_cast<unsigned long>(psramTot),
        static_cast<unsigned long>(psramFree),
        static_cast<unsigned long>(flashUsed),
        static_cast<unsigned long>(flashTot),
        chipTempC,
        static_cast<unsigned long>(uptimeSec),
        wifiRssi,
        static_cast<unsigned>(apClients),
        static_cast<int>(perf.vbatMv),
        static_cast<int>(perf.vbusMv)
    );

    _web.sendHeader("Cache-Control", "no-store");
    _web.sendHeader("Connection", "close");
    _web.send(200, "application/json", json);
}

void WifiBridge::handleToggleOtg() {
    bool ok = true;
    if (_cb.setOtgPower) {
        bool enable = true;
        if (_web.hasArg("on")) {
            enable = (_web.arg("on") == "1" || _web.arg("on") == "true");
        } else if (_cb.getOtgPower) {
            enable = !_cb.getOtgPower();
        }
        ok = _cb.setOtgPower(enable);
    }
    if (ok) {
        _web.send(200, "text/plain", "OK");
    } else {
        if (_cb.playAudioSignal) _cb.playAudioSignal(4); // OTG_BLOCKED
        _web.send(409, "text/plain", "Externes 5V aktiv - OTG 5V bleibt sicherheitshalber AUS");
    }
}

void WifiBridge::handleTelemSettings() {
    if (_cb.getTelemSettings && _cb.setTelemSettings) {
        auto cfg = _cb.getTelemSettings();
        if (_web.hasArg("temp")) cfg.showFcTemp  = (_web.arg("temp") == "1");
        if (_web.hasArg("vbat")) cfg.showVbat    = (_web.arg("vbat") == "1");
        if (_web.hasArg("cpu"))  cfg.showCpuLoad = (_web.arg("cpu") == "1");
        if (_web.hasArg("vtx"))  cfg.showVtxInfo = (_web.arg("vtx") == "1");
        if (_web.hasArg("traf")) cfg.showTraffic = (_web.arg("traf") == "1");
        _cb.setTelemSettings(cfg);
    }
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleSysSettings() {
    if (_cb.getSysSettings && _cb.setSysSettings) {
        auto cfg = _cb.getSysSettings();
        if (_web.hasArg("lang")) {
            int l = _web.arg("lang").toInt();
            if (l >= 0 && l <= 3) cfg.language = static_cast<AppConfig::Language>(l);
        }
        if (_web.hasArg("idle")) {
            int i = _web.arg("idle").toInt();
            if (i == 0 || i == 10 || i == 30 || i == 60) cfg.eyesIdleSec = static_cast<uint16_t>(i);
        }
        if (_web.hasArg("eyeStyle")) {
            int es = _web.arg("eyeStyle").toInt();
            if (es >= 0 && es < static_cast<int>(AppConfig::EYE_STYLE_COUNT)) {
                cfg.eyeStyle = static_cast<AppConfig::EyeStyle>(es);
            }
        }
        if (_web.hasArg("eyeColor")) {
            int ec = _web.arg("eyeColor").toInt();
            if (ec >= 0 && ec < 6) cfg.eyeColor = static_cast<uint8_t>(ec);
        }
        if (_web.hasArg("eyeSpeed")) {
            int sp = _web.arg("eyeSpeed").toInt();
            if (sp >= 0 && sp <= 2) cfg.eyeSpeed = static_cast<uint8_t>(sp);
        }
        if (_web.hasArg("emoteDur")) {
            int ed = _web.arg("emoteDur").toInt();
            if (ed == 0 || ed == 6 || ed == 15 || ed == 30) cfg.emoteDurSec = static_cast<uint8_t>(ed);
        }
        if (_web.hasArg("idleBat")) {
            int ib = _web.arg("idleBat").toInt();
            if (ib >= 0 && ib <= 2) cfg.idleBatMode = static_cast<uint8_t>(ib);
        }
        if (_web.hasArg("showWifi"))    cfg.showWifiIcon    = (_web.arg("showWifi") == "1");
        if (_web.hasArg("weatherEyes")) cfg.weatherEyes     = (_web.arg("weatherEyes") == "1");
        if (_web.hasArg("batMood"))     cfg.batMoodEnabled  = (_web.arg("batMood") == "1");
        if (_web.hasArg("bootAnim"))   cfg.bootAnimEnabled = (_web.arg("bootAnim") == "1");
        if (_web.hasArg("flip"))           cfg.flipDisplay     = (_web.arg("flip") == "1");
        if (_web.hasArg("otgAutoOff"))     cfg.otgAutoOff      = (_web.arg("otgAutoOff") == "1");
        if (_web.hasArg("pauseWifiOnBle")) cfg.pauseWifiOnBle  = (_web.arg("pauseWifiOnBle") == "1");
        if (_web.hasArg("gpsTarget")) {
            int gt = _web.arg("gpsTarget").toInt();
            if (gt == 8 || gt == 10 || gt == 12 || gt == 16) cfg.gpsTargetSats = static_cast<uint8_t>(gt);
        }
        if (_web.hasArg("sleep")) {
            int sm = _web.arg("sleep").toInt();
            if (sm == 0 || sm == 3 || sm == 5 || sm == 10) cfg.sleepTimeoutMin = static_cast<uint8_t>(sm);
        }
        if (_web.hasArg("bright")) {
            int b = _web.arg("bright").toInt();
            if (b >= 40 && b <= 255) cfg.brightness = static_cast<uint8_t>(b);
        }
        if (_web.hasArg("sdlog")) {
            cfg.sdDebugLog = (_web.arg("sdlog") == "1");
        }
        if (_web.hasArg("soundVol")) {
            int sv = _web.arg("soundVol").toInt();
            if (sv >= 0 && sv <= 3) cfg.soundVolume = static_cast<uint8_t>(sv);
        }
        if (_web.hasArg("soundSig")) cfg.soundSignals = (_web.arg("soundSig") == "1");
        if (_web.hasArg("soundBud")) cfg.soundBuddy   = (_web.arg("soundBud") == "1");
        if (_web.hasArg("soundTch")) cfg.soundTouch   = (_web.arg("soundTch") == "1");
        _cb.setSysSettings(cfg);
    }
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handlePowerOff() {
    bool ok = _cb.requestShutdown ? _cb.requestShutdown() : false;
    if (ok) {
        _web.send(200, "text/plain; charset=utf-8", "FieldBuddy fährt herunter...");
    } else {
        _web.send(409, "text/plain; charset=utf-8", "Ausschalten während aktivem Transfer nicht möglich");
    }
}

void WifiBridge::handleEyesEmote() {
    int id = _web.hasArg("id") ? _web.arg("id").toInt() : 0;
    if (id < 0 || id >= static_cast<int>(RobotEyes::EMOTE_COUNT)) {
        _web.send(400, "text/plain; charset=utf-8", "Ungültige Emotion");
        return;
    }
    if (_web.hasArg("dur") && _cb.getSysSettings && _cb.setSysSettings) {
        int ed = _web.arg("dur").toInt();
        if (ed == 0 || ed == 6 || ed == 15 || ed == 30) {
            auto cfg = _cb.getSysSettings();
            if (cfg.emoteDurSec != static_cast<uint8_t>(ed)) {
                cfg.emoteDurSec = static_cast<uint8_t>(ed);
                _cb.setSysSettings(cfg);
            }
        }
    }
    if (_cb.triggerEmote) {
        _cb.triggerEmote(static_cast<uint8_t>(id));
    }
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleBlackboxDownload() {
    bool ok = _cb.startBlackboxDownload ? _cb.startBlackboxDownload(_web.arg("erase") == "1") : false;
    _web.send(ok ? 200 : 400, "text/plain", ok ? "OK" : "Nicht bereit");
}

void WifiBridge::handleBlackboxCancel() {
    if (_cb.cancelBlackbox) _cb.cancelBlackbox();
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleBlackboxErase() {
    if (_web.arg("force") != "1" && _bbl && !_bbl->isBusy() &&
        _cb.isBlackboxUnsaved && _cb.isBlackboxUnsaved()) {
        _web.send(412, "text/plain; charset=utf-8", "Blackbox-Log ist noch nicht vollständig auf SD gesichert");
        return;
    }
    bool ok = _cb.startBlackboxErase ? _cb.startBlackboxErase() : false;
    _web.send(ok ? 200 : 400, "text/plain", ok ? "OK" : "Nicht bereit");
}

void WifiBridge::handleTimeSync() {
    // Local time of the browser in seconds, sent once per page load
    const time_t local = static_cast<time_t>(strtoll(_web.arg("local").c_str(), nullptr, 10));
    const bool ok = DeviceClock::setLocal(local);
    _web.send(ok ? 200 : 400, "text/plain", ok ? "OK" : "Ungueltige Zeit");
}

void WifiBridge::handleGpsToggle() {
    if (_cb.toggleGpsWarmup) _cb.toggleGpsWarmup();
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleGpsSatsApi() {
    const uint32_t nowMs = millis();
    _gpsViewUntilMs = nowMs + 6000UL;

    const bool fcConn   = _usb && _usb->isConnected();
    const bool gpsValid = fcConn && _telemetry && _telemetry->hasValidGps(nowMs);
    const bool stValid  = fcConn && _telemetry && _telemetry->hasGpsStats(nowMs);
    const bool svValid  = fcConn && _telemetry && _telemetry->hasValidGpsSvInfo(nowMs);

    const uint8_t fix     = gpsValid ? _telemetry->getGpsFixType() : 0;
    const uint8_t sats    = gpsValid ? _telemetry->getGpsNumSat() : 0;
    const uint8_t maxSat  = (_telemetry && fcConn) ? _telemetry->getGpsMaxSat() : 0;
    const double lat      = (gpsValid && fix >= 1 && sats >= 4)
                                ? (static_cast<double>(_telemetry->getGpsLatE7()) / 10000000.0)
                                : 0.0;
    const double lon      = (gpsValid && fix >= 1 && sats >= 4)
                                ? (static_cast<double>(_telemetry->getGpsLonE7()) / 10000000.0)
                                : 0.0;
    const int16_t alt     = gpsValid ? _telemetry->getGpsAltM() : 0;
    const float speedMs   = (gpsValid && fix >= 1 && sats >= 4)
                                ? (static_cast<float>(_telemetry->getGpsSpeedCmS()) * 0.01f)
                                : 0.0f;
    const float courseDeg = (gpsValid && fix >= 1 && sats >= 4)
                                ? (static_cast<float>(_telemetry->getGpsCourseDeg10()) * 0.1f)
                                : 0.0f;
    const uint16_t hdop   = (gpsValid || stValid) ? _telemetry->getGpsHdopX100() : 0;
    const uint32_t pkt    = stValid ? _telemetry->getGpsPacketCount() : 0;
    const uint32_t err    = stValid ? _telemetry->getGpsErrors() : 0;
    const uint32_t to     = stValid ? _telemetry->getGpsTimeouts() : 0;
    const uint16_t dt     = stValid ? _telemetry->getGpsLastMsgDtMs() : 0;

    String out;
    out.reserve(1280);

    char hdr[320];
    snprintf(
        hdr,
        sizeof(hdr),
        "{\"fc\":%s,\"valid\":%s,\"fix\":%u,\"sats\":%u,\"maxSat\":%u,"
        "\"lat\":%.7f,\"lon\":%.7f,\"alt\":%d,\"speed\":%.1f,\"course\":%.1f,"
        "\"hdop\":%u,\"pkt\":%lu,\"err\":%lu,\"to\":%lu,\"dt\":%u,"
        "\"svValid\":%s,\"list\":[",
        fcConn ? "true" : "false",
        gpsValid ? "true" : "false",
        static_cast<unsigned>(fix),
        static_cast<unsigned>(sats),
        static_cast<unsigned>(maxSat),
        lat,
        lon,
        static_cast<int>(alt),
        speedMs,
        courseDeg,
        static_cast<unsigned>(hdop),
        static_cast<unsigned long>(pkt),
        static_cast<unsigned long>(err),
        static_cast<unsigned long>(to),
        static_cast<unsigned>(dt),
        svValid ? "true" : "false"
    );
    out += hdr;

    if (svValid) {
        const uint8_t cnt = _telemetry->getGpsSatCount();
        const GpsSatInfo* list = _telemetry->getGpsSats();
        char item[48];
        for (uint8_t i = 0; i < cnt; ++i) {
            if (i > 0) out += ',';
            snprintf(item, sizeof(item), "{\"g\":%u,\"id\":%u,\"q\":%u,\"c\":%u}",
                     static_cast<unsigned>(list[i].chn),
                     static_cast<unsigned>(list[i].svid),
                     static_cast<unsigned>(list[i].quality),
                     static_cast<unsigned>(list[i].cno));
            out += item;
        }
    }
    out += "]}";

    _web.send(200, "application/json", out);
}

void WifiBridge::handleRxBind() {
    char msg[96] = "Nicht verfuegbar";
    int code = 500;
    if (_cb.triggerRxBind) {
        code = _cb.triggerRxBind(msg, sizeof(msg));
    }
    _web.send(code, "text/plain; charset=utf-8", msg);
}

void WifiBridge::handleSdFilesApi() {
    if (!_sd || !_sd->isMounted()) {
        String err = _sd ? escapeJson(_sd->getLastError()) : "Keine SD";
        _web.send(200, "application/json",
                  "{\"mounted\":false,\"freeMb\":0,\"totalMb\":0,\"error\":\"" + err + "\",\"files\":[]}");
        return;
    }

    _sd->flushLogs();
    _sd->refreshStats();

    String out;
    out.reserve(2048);
    unsigned long freeMb  = static_cast<unsigned long>(_sd->getFreeBytes() / (1024ULL * 1024ULL));
    unsigned long totalMb = static_cast<unsigned long>(_sd->getTotalBytes() / (1024ULL * 1024ULL));
    out += "{\"mounted\":true,\"freeMb\":";
    out += String(freeMb);
    out += ",\"totalMb\":";
    out += String(totalMb);
    out += ",\"files\":[";

    bool first = true;
    auto appendDir = [&](const char* dirPath) {
        File dir = SD.open(dirPath);
        if (!dir || !dir.isDirectory()) {
            if (dir) dir.close();
            return;
        }
        int count = 0;
        File entry = dir.openNextFile();
        while (entry && count < 60) {
            if (!entry.isDirectory()) {
                const char* rawName = entry.name();
                const char* base = strrchr(rawName, '/');
                base = base ? (base + 1) : rawName;

                String fullPath = String(dirPath) + "/" + String(base);
                if (!first) out += ",";
                first = false;
                out += "{\"name\":\"";
                out += escapeJson(base);
                out += "\",\"path\":\"";
                out += escapeJson(fullPath.c_str());
                out += "\",\"size\":";
                out += String(static_cast<unsigned long>(entry.size()));
                out += "}";
                count++;
            }
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    };

    appendDir(AppConfig::SD_LOGS_DIR);
    appendDir(AppConfig::SD_BLACKBOX_DIR);

    out += "]}";
    _web.send(200, "application/json", out);
}

void WifiBridge::handleSdDownload() {
    if (!_sd || !_sd->isMounted()) {
        _web.send(404, "text/plain", "SD nicht gemountet");
        return;
    }

    String path = _web.arg("path");
    if (!isSafeSdPath(path)) {
        _web.send(400, "text/plain", "Ungueltiger Dateipfad");
        return;
    }

    if (path.startsWith("/logs/")) {
        _sd->flushLogs();
    }

    File f = SD.open(path.c_str(), FILE_READ);
    if (!f || f.isDirectory()) {
        if (f) f.close();
        _web.send(404, "text/plain", "Datei nicht gefunden");
        return;
    }

    int slash = path.lastIndexOf('/');
    String fname = (slash >= 0) ? path.substring(slash + 1) : path;
    _web.sendHeader("Content-Disposition", "attachment; filename=\"" + fname + "\"");

    const char* contentType = path.endsWith(".log") ? "text/plain; charset=utf-8" : "application/octet-stream";
    _web.streamFile(f, contentType);
    f.close();
}

void WifiBridge::handleSdClearLog() {
    if (_sd) {
        _sd->clearDebugLog();
    }
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleRecentLogsApi() {
    _web.sendHeader("Cache-Control", "no-store");
    _web.sendHeader("Connection", "close");
    if (!_sd) {
        _web.send(200, "text/plain; charset=utf-8", "");
        return;
    }
    char* buf = static_cast<char*>(malloc(6144));
    if (!buf) {
        _web.send(500, "text/plain; charset=utf-8", "Kein RAM fuer Log-Abruf");
        return;
    }
    _sd->copyRecentLogs(buf, 6144);
    _web.send(200, "text/plain; charset=utf-8", buf);
    free(buf);
}

void WifiBridge::handleSdRemount() {
    bool ok = _sd ? _sd->mount() : false;
    if (_cb.requestUiRefresh) _cb.requestUiRefresh();
    _web.send(200, "text/plain", ok ? "SD bereit" : (_sd ? _sd->getLastError() : "Fehler"));
}

void WifiBridge::handleSdFormat() {
    if (!_sd) {
        _web.send(500, "text/plain", "SD Manager fehlt");
        return;
    }
    if (_bbl && _bbl->isBusy()) {
        _web.send(409, "text/plain", "Blackbox Vorgang laeuft");
        return;
    }
    if (_cb.showBanner) {
        _cb.showBanner("Formatiere FAT32...", "Web-UI Auftrag laeuft...", 0xF59E0Bu);
    }
    char err[64] = "";
    bool ok = _sd->formatFat32(err, sizeof(err));
    if (_cb.requestUiRefresh) _cb.requestUiRefresh();
    if (ok) {
        _web.send(200, "text/plain", "SD erfolgreich als FAT32 formatiert!");
    } else {
        _web.send(500, "text/plain", err[0] ? err : "Format fehlgeschlagen");
    }
}

void WifiBridge::handleWifiScan() {
    // Enable AP+STA temporarily if currently in pure AP mode so scanNetworks works cleanly
    if (_mode == AppConfig::WifiMode::HOTSPOT) {
        WiFi.mode(WIFI_AP_STA);
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        delay(100);
    }

    WiFi.scanDelete();
    int n = WiFi.scanNetworks(false, false);
    if (n < 0) {
        delay(180);
        WiFi.scanDelete();
        n = WiFi.scanNetworks(false, false);
    }
    String out = "[";
    int added = 0;
    for (int i = 0; i < n && added < 15; ++i) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) continue;
        if (added > 0) out += ",";
        out += "{\"ssid\":\"";
        out += escapeJson(ssid.c_str());
        out += "\",\"rssi\":";
        out += String(WiFi.RSSI(i));
        out += "}";
        added++;
    }
    out += "]";
    WiFi.scanDelete();

    if (_mode == AppConfig::WifiMode::HOTSPOT) {
        WiFi.mode(WIFI_AP);
    }

    _web.send(200, "application/json", out);
}

void WifiBridge::handleWifiConfig() {
    int modeInt = _web.arg("mode").toInt();
    if (modeInt < 0 || modeInt > 2) {
        _web.send(400, "text/plain", "Ungueltiger Modus");
        return;
    }

    String ssid = _web.arg("ssid");
    String pass = _web.arg("pass");

    _pendingMode = static_cast<AppConfig::WifiMode>(modeInt);
    snprintf(_pendingSsid, sizeof(_pendingSsid), "%s", ssid.c_str());
    snprintf(_pendingPass, sizeof(_pendingPass), "%s", pass.c_str());
    _pendingModeSwitch = true;
    _pendingSwitchAtMs = millis() + 350;

    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleHotspotConfig() {
    String apSsid = _web.hasArg("apSsid") ? _web.arg("apSsid") : "";
    String apPass = _web.hasArg("apPass") ? _web.arg("apPass") : "";
    apSsid.trim();

    if (apPass.length() > 0 && apPass.length() < 8) {
        _web.send(400, "text/plain; charset=utf-8", "Hotspot-Passwort braucht mind. 8 Zeichen (WPA2)");
        return;
    }

    _web.send(200, "text/plain; charset=utf-8", "Hotspot-Daten gespeichert!");
    delay(150);

    if (_cb.setHotspotConfig) {
        _cb.setHotspotConfig(apSsid.length() > 0 ? apSsid.c_str() : nullptr,
                             apPass.length() > 0 ? apPass.c_str() : nullptr);
    }
}

void WifiBridge::handleWeatherApi() {
    const bool hasInternet = (_mode == AppConfig::WifiMode::STATION && _staConnected);
    const bool hasLoc = _weather && _weather->hasLocation();
    const char* locName = _weather ? _weather->getLocationName() : "";
    const float lat = _weather ? _weather->getLat() : 0.0f;
    const float lon = _weather ? _weather->getLon() : 0.0f;
    const WeatherData w = _weather ? _weather->getSnapshot() : WeatherData{};
    const uint32_t ageSec = w.valid ? ((millis() - w.updatedAtMs) / 1000UL) : 0;

    String out;
    out.reserve(1024);

    char hdr[512];
    snprintf(
        hdr, sizeof(hdr),
        "{\"hasInternet\":%s,\"hasLoc\":%s,\"locName\":\"%s\",\"lat\":%.5f,\"lon\":%.5f,"
        "\"valid\":%s,\"fetching\":%s,\"hasError\":%s,\"err\":\"%s\","
        "\"tempC\":%.1f,\"hum\":%u,\"precip\":%.2f,\"wmo\":%u,"
        "\"wind\":%.1f,\"gust\":%.1f,\"dir\":%u,\"compass\":\"%s\",\"isDay\":%s,"
        "\"rainProb\":%u,\"rating\":%u,\"effect\":%u,\"ageSec\":%lu,\"hourly\":[",
        hasInternet ? "true" : "false",
        hasLoc ? "true" : "false",
        escapeJson(locName).c_str(),
        lat, lon,
        w.valid ? "true" : "false",
        w.fetching ? "true" : "false",
        w.hasError ? "true" : "false",
        escapeJson(w.errorMsg).c_str(),
        w.tempC,
        static_cast<unsigned>(w.humidityPct),
        w.precipMm,
        static_cast<unsigned>(w.wmoCode),
        w.windKmh,
        w.gustKmh,
        static_cast<unsigned>(w.windDirDeg),
        WeatherManager::windDirToCompass(w.windDirDeg),
        w.isDay ? "true" : "false",
        static_cast<unsigned>(w.nextHourRainProb),
        static_cast<unsigned>(w.rating),
        static_cast<unsigned>(w.effect),
        static_cast<unsigned long>(ageSec)
    );
    out += hdr;

    for (uint8_t i = 0; i < w.hourlyCount && i < 4; ++i) {
        if (i > 0) out += ',';
        char item[128];
        snprintf(item, sizeof(item),
                 "{\"t\":\"%s\",\"temp\":%.1f,\"rain\":%u,\"wmo\":%u,\"wind\":%.1f}",
                 escapeJson(w.hourly[i].label).c_str(),
                 w.hourly[i].tempC,
                 static_cast<unsigned>(w.hourly[i].rainProbPct),
                 static_cast<unsigned>(w.hourly[i].wmoCode),
                 w.hourly[i].windKmh);
        out += item;
    }
    out += "]}";
    _web.send(200, "application/json", out);
}

void WifiBridge::handleWeatherSearch() {
    if (_mode != AppConfig::WifiMode::STATION || !_staConnected) {
        _web.send(200, "application/json", "{\"error\":\"no_internet\",\"results\":[]}");
        return;
    }
    String q = _web.hasArg("q") ? _web.arg("q") : "";
    q.trim();
    if (q.length() < 2) {
        _web.send(200, "application/json", "{\"results\":[]}");
        return;
    }
    char arr[1024];
    WeatherManager::searchLocationJson(q.c_str(), arr, sizeof(arr));
    String out = "{\"results\":";
    out += arr;
    out += "}";
    _web.send(200, "application/json", out);
}

void WifiBridge::handleWeatherLocation() {
    String name = _web.hasArg("name") ? _web.arg("name") : "";
    String latS = _web.hasArg("lat") ? _web.arg("lat") : "";
    String lonS = _web.hasArg("lon") ? _web.arg("lon") : "";
    name.trim();
    latS.trim();
    lonS.trim();

    if (latS.length() == 0 || lonS.length() == 0) {
        _web.send(400, "text/plain; charset=utf-8", "Breitengrad und Längengrad erforderlich");
        return;
    }
    latS.replace(',', '.');
    lonS.replace(',', '.');
    float lat = latS.toFloat();
    float lon = lonS.toFloat();
    if (lat < -90.0f || lat > 90.0f || lon < -180.0f || lon > 180.0f) {
        _web.send(400, "text/plain; charset=utf-8", "Ungültige Koordinaten");
        return;
    }
    if (name.length() == 0) {
        name = String(lat, 2) + ", " + String(lon, 2);
    }
    if (_cb.setWeatherLocation) {
        _cb.setWeatherLocation(name.c_str(), lat, lon);
    }
    _web.send(200, "text/plain; charset=utf-8", "Standort gespeichert!");
}

void WifiBridge::handleWeatherFromGps() {
    char msg[96] = "Kein Quad-GPS verfügbar";
    int code = 409;
    if (_cb.useQuadGpsForWeather) {
        code = _cb.useQuadGpsForWeather(msg, sizeof(msg));
    }
    _web.send(code, "text/plain; charset=utf-8", msg);
}

void WifiBridge::handleWeatherRefresh() {
    if (_mode != AppConfig::WifiMode::STATION || !_staConnected) {
        _web.send(409, "text/plain; charset=utf-8", "WLAN mit Internet erforderlich");
        return;
    }
    if (!_weather || !_weather->hasLocation()) {
        _web.send(409, "text/plain; charset=utf-8", "Bitte zuerst einen Standort festlegen");
        return;
    }
    _weather->requestRefresh();
    _web.send(200, "text/plain; charset=utf-8", "Wetter wird aktualisiert...");
}

void WifiBridge::handleDiagApi() {
    const uint32_t nowMs = millis();
    _diagViewUntilMs = nowMs + 4500UL;

    const bool fcConn  = _usb && _usb->isConnected();
    const bool bleBusy = _ble && _ble->isClientConnected();
    const bool bblBusy = _bbl && _bbl->isBusy();

    String out;
    out.reserve(1536);

    const bool stValid  = fcConn && _telemetry && _telemetry->hasValidRxState(nowMs);
    const bool tmpValid = fcConn && _telemetry && _telemetry->hasValidTemp(nowMs);
    const bool batValid = fcConn && _telemetry && _telemetry->hasValidVbat(nowMs);
    const bool vtxValid = fcConn && _telemetry && _telemetry->hasValidVtx(nowMs);
    const bool rcValid  = fcConn && _telemetry && _telemetry->hasValidRc(nowMs);
    const bool imuValid = fcConn && _telemetry && _telemetry->hasValidImu(nowMs);
    const bool attValid = fcConn && _telemetry && _telemetry->hasValidAttitude(nowMs);

    char hdr[768];
    snprintf(
        hdr, sizeof(hdr),
        "{\"fc\":%s,\"bleBusy\":%s,\"bblBusy\":%s,\"fcTarget\":\"%s\",\"fcVer\":\"%s\",\"fcMcu\":\"%s\","
        "\"statusValid\":%s,\"armFlags\":%lu,\"sensors\":%u,\"cycleUs\":%u,\"i2cErr\":%u,"
        "\"cpu\":%u,\"tempValid\":%s,\"tempC\":%d,\"pidProf\":%u,\"rateProf\":%u,"
        "\"vbatValid\":%s,\"vbat\":%.2f,\"cells\":%u,\"amps\":%.2f,\"mah\":%u,\"rssi\":%u,"
        "\"vtxValid\":%s,\"vtx\":\"%s\",\"vtxPit\":%s,"
        "\"flashSup\":%s,\"flashTotal\":%lu,\"flashUsed\":%lu,"
        "\"imuValid\":%s,\"attValid\":%s,\"roll\":%.1f,\"pitch\":%.1f,\"yaw\":%d,"
        "\"advValid\":%s,\"motorProto\":%u,\"pidDenom\":%u,\"gyroDenom\":%u,"
        "\"rxCfgValid\":%s,\"rxProto\":%u,\"rcValid\":%s,\"serialValid\":%s,",
        fcConn ? "true" : "false",
        bleBusy ? "true" : "false",
        bblBusy ? "true" : "false",
        escapeJson((_telemetry && _telemetry->hasFcTarget()) ? _telemetry->getFcTarget() : (_usb ? _usb->getDeviceName() : "")).c_str(),
        escapeJson((_telemetry && _telemetry->hasFcVersion()) ? _telemetry->getFcVersion() : "").c_str(),
        escapeJson((_telemetry && _telemetry->hasFcMcu()) ? _telemetry->getFcMcu() : "").c_str(),
        stValid ? "true" : "false",
        static_cast<unsigned long>(_telemetry ? _telemetry->getArmingDisableFlags() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getActiveSensorsMask() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getCycleTimeUs() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getI2cErrors() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getCpuLoadPct() : 0),
        tmpValid ? "true" : "false",
        static_cast<int>(_telemetry ? _telemetry->getTempC() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getPidProfile() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getRateProfile() : 0),
        batValid ? "true" : "false",
        _telemetry ? _telemetry->getVbatV() : 0.0f,
        static_cast<unsigned>(_telemetry ? _telemetry->getCellCount() : 0),
        _telemetry ? _telemetry->getCurrentA() : 0.0f,
        static_cast<unsigned>(_telemetry ? _telemetry->getMahDrawn() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getRssiRaw() : 0),
        vtxValid ? "true" : "false",
        escapeJson(vtxValid ? _telemetry->getVtxLabel() : "--").c_str(),
        (vtxValid && _telemetry->isVtxPitMode()) ? "true" : "false",
        (_telemetry && _telemetry->isFlashSupported()) ? "true" : "false",
        static_cast<unsigned long>(_telemetry ? _telemetry->getFlashTotalBytes() : 0),
        static_cast<unsigned long>(_telemetry ? _telemetry->getFlashUsedBytes() : 0),
        imuValid ? "true" : "false",
        attValid ? "true" : "false",
        _telemetry ? _telemetry->getRollDeg() : 0.0f,
        _telemetry ? _telemetry->getPitchDeg() : 0.0f,
        static_cast<int>(_telemetry ? _telemetry->getYawDeg() : 0),
        (fcConn && _telemetry && _telemetry->hasAdvConfig()) ? "true" : "false",
        static_cast<unsigned>(_telemetry ? _telemetry->getMotorProtocol() : 0),
        static_cast<unsigned>(_telemetry ? _telemetry->getPidDenom() : 1),
        static_cast<unsigned>(_telemetry ? _telemetry->getGyroDenom() : 1),
        (fcConn && _telemetry && _telemetry->hasRxConfig()) ? "true" : "false",
        static_cast<unsigned>(_telemetry ? _telemetry->getSerialRxProvider() : 0),
        rcValid ? "true" : "false",
        (fcConn && _telemetry && _telemetry->hasSerialConfig()) ? "true" : "false"
    );
    out += hdr;

    // IMU raw arrays
    char imuBuf[96];
    if (imuValid) {
        const int16_t* a = _telemetry->getAccRaw();
        const int16_t* g = _telemetry->getGyroRaw();
        snprintf(imuBuf, sizeof(imuBuf), "\"acc\":[%d,%d,%d],\"gyro\":[%d,%d,%d],",
                 a[0], a[1], a[2], g[0], g[1], g[2]);
    } else {
        snprintf(imuBuf, sizeof(imuBuf), "\"acc\":[0,0,0],\"gyro\":[0,0,0],");
    }
    out += imuBuf;

    // RC channels (up to 12: R,P,Y,T + AUX1..AUX8)
    out += "\"rc\":[";
    if (rcValid) {
        uint8_t n = _telemetry->getRcChannelCount();
        if (n > 12) n = 12;
        const uint16_t* ch = _telemetry->getRcChannels();
        for (uint8_t i = 0; i < n; ++i) {
            if (i > 0) out += ',';
            out += String(ch[i]);
        }
    }
    out += "],\"activeModes\":[";
    if (stValid && _telemetry->hasBoxIds()) {
        const uint64_t mf = _telemetry->getFlightModeFlags();
        const uint8_t bcnt = _telemetry->getBoxIdCount();
        const uint8_t* bids = _telemetry->getBoxIds();
        bool first = true;
        for (uint8_t i = 0; i < bcnt && i < 64; ++i) {
            if ((mf & (1ULL << i)) != 0) {
                if (!first) out += ',';
                first = false;
                out += String(bids[i]);
            }
        }
    }
    out += "],\"ports\":[";
    if (fcConn && _telemetry && _telemetry->hasSerialConfig()) {
        const uint8_t pcnt = _telemetry->getSerialPortCount();
        const SerialPortEntry* ports = _telemetry->getSerialPorts();
        char pbuf[48];
        for (uint8_t i = 0; i < pcnt; ++i) {
            if (i > 0) out += ',';
            snprintf(pbuf, sizeof(pbuf), "{\"id\":%u,\"m\":%lu}",
                     static_cast<unsigned>(ports[i].id),
                     static_cast<unsigned long>(ports[i].funcMask));
            out += pbuf;
        }
    }
    out += "]}";
    _web.send(200, "application/json", out);
}

void WifiBridge::handleDiagCalAcc() {
    if (!_usb || !_usb->isConnected()) {
        _web.send(409, "text/plain; charset=utf-8", "Kein FC verbunden");
        return;
    }
    if ((_ble && _ble->isClientConnected()) || (_bbl && _bbl->isBusy())) {
        _web.send(409, "text/plain; charset=utf-8", "Erst Betaflight-App / Blackbox trennen");
        return;
    }
    if (_telemetry) {
        _telemetry->sendAccCalibration(*_usb);
    }
    if (_sd) {
        _sd->logf("DIAG", "Accelerometer-Kalibrierung (MSP_ACC_CALIBRATION) gestartet");
    }
    // Result (FC reply or timeout) is polled via GET /api/diag/cal_acc
    _web.send(202, "text/plain; charset=utf-8", "Acc-Kalibrierung gesendet – Quad ruhig halten!");
}

void WifiBridge::handleDiagCalAccState() {
    // 0 = none, 1 = waiting for FC, 2 = confirmed by FC, 3 = failed / no reply
    char json[24];
    snprintf(json, sizeof(json), "{\"state\":%u}",
             _telemetry ? static_cast<unsigned>(_telemetry->getAccCalState()) : 0u);
    _web.send(200, "application/json", json);
}

void WifiBridge::handleDiagSelectProfile() {
    if (!_usb || !_usb->isConnected()) {
        _web.send(409, "text/plain; charset=utf-8", "Kein FC verbunden");
        return;
    }
    if ((_ble && _ble->isClientConnected()) || (_bbl && _bbl->isBusy())) {
        _web.send(409, "text/plain; charset=utf-8", "Erst Betaflight-App / Blackbox trennen");
        return;
    }
    if (_web.hasArg("pid")) {
        int p = _web.arg("pid").toInt();
        if (p < 0 || p > 2) {
            _web.send(400, "text/plain; charset=utf-8", "Ungültiges PID-Profil");
            return;
        }
        if (_telemetry) _telemetry->sendSelectPidProfile(*_usb, static_cast<uint8_t>(p));
        if (_cb.playProfilePips) _cb.playProfilePips(static_cast<uint8_t>(p + 1));
        if (_sd) _sd->logf("DIAG", "PID-Profil -> %d (gespeichert)", p + 1);
        _web.send(200, "text/plain; charset=utf-8", "PID-Profil " + String(p + 1) + " aktiviert & gespeichert!");
        return;
    }
    if (_web.hasArg("rate")) {
        int r = _web.arg("rate").toInt();
        if (r < 0 || r > 3) {
            _web.send(400, "text/plain; charset=utf-8", "Ungültiges Rate-Profil");
            return;
        }
        if (_telemetry) _telemetry->sendSelectRateProfile(*_usb, static_cast<uint8_t>(r));
        if (_cb.playProfilePips) _cb.playProfilePips(static_cast<uint8_t>(r + 1));
        if (_sd) _sd->logf("DIAG", "Rate-Profil -> %d (gespeichert)", r + 1);
        _web.send(200, "text/plain; charset=utf-8", "Rate-Profil " + String(r + 1) + " aktiviert & gespeichert!");
        return;
    }
    _web.send(400, "text/plain; charset=utf-8", "Parameter pid oder rate fehlt");
}

void WifiBridge::handleAudioTest() {
    uint8_t kind = _web.hasArg("kind") ? static_cast<uint8_t>(_web.arg("kind").toInt()) : 0;
    if (_cb.playAudioPreview) {
        _cb.playAudioPreview(kind);
    }
    _web.send(200, "text/plain", "OK");
}

void WifiBridge::handleOtaUpload() {
    HTTPUpload& upload = _web.upload();

    if (upload.status == UPLOAD_FILE_START) {
        _otaRejected = _bbl && _bbl->isBusy();
        if (_otaRejected) {
            _otaOk = false;
            snprintf(_otaError, sizeof(_otaError), "Blackbox-Vorgang laeuft - bitte erst abwarten");
            if (_sd) {
                _sd->logf("OTA", "Upload abgelehnt: Blackbox-Vorgang laeuft");
            }
            return;
        }
        _otaInProgress = true;
        _otaOk = false;
        _otaWritten = 0;
        _otaTotal = _web.hasArg("size") ? static_cast<size_t>(_web.arg("size").toInt()) : 0;
        _otaError[0] = '\0';
        _lastOtaBannerMs = 0;

        if (_cb.renderOtaEyes) {
            _cb.renderOtaEyes(0, _otaTotal > 0 ? 0 : -1, false, false, "STARTE UPDATE...");
        } else if (_cb.showBanner) {
            _cb.showBanner("Web-OTA Update", "Empfange Firmware...", 0x38BDF8u);
        }
        if (_sd) {
            _sd->logf("OTA", "Upload gestartet: %s (size=%u)", upload.filename.c_str(), static_cast<unsigned>(_otaTotal));
        }

        String fname = upload.filename;
        fname.toLowerCase();
        if (fname.indexOf("merged") >= 0) {
            snprintf(_otaError, sizeof(_otaError),
                     "Falscher Dateityp: bitte fieldbuddy-cores3-ota.bin nutzen!");
            return;
        }

        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
            snprintf(_otaError, sizeof(_otaError), "Update.begin fehlgeschlagen: %s", Update.errorString());
        }
    } else if (_otaRejected) {
        return; // Drain the request body without touching the flash
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (_otaError[0] == '\0') {
            if (_otaWritten == 0 && upload.currentSize > 0 && upload.buf[0] != 0xE9) {
                snprintf(_otaError, sizeof(_otaError),
                         "Ungueltige Datei (bitte fieldbuddy-cores3-ota.bin nutzen)");
                Update.abort();
                return;
            }

            if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                snprintf(_otaError, sizeof(_otaError), "Flash-Schreibfehler: %s", Update.errorString());
            } else {
                _otaWritten += upload.currentSize;
                uint32_t now = millis();
                if (now - _lastOtaBannerMs >= 80) {
                    _lastOtaBannerMs = now;
                    int8_t pct = -1;
                    if (_otaTotal > 0) {
                        uint32_t p = static_cast<uint32_t>((static_cast<uint64_t>(_otaWritten) * 100ULL) / _otaTotal);
                        if (p > 99) p = 99;
                        pct = static_cast<int8_t>(p);
                    }
                    if (_cb.renderOtaEyes) {
                        _cb.renderOtaEyes(static_cast<uint32_t>(_otaWritten), pct, false, false, nullptr);
                    } else if (_cb.showBanner) {
                        char sub[32];
                        snprintf(sub, sizeof(sub), "%.1f KB geschrieben", static_cast<float>(_otaWritten) / 1024.0f);
                        _cb.showBanner("Web-OTA Update", sub, 0x38BDF8u);
                    }
                }
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (_otaError[0] == '\0') {
            if (Update.end(true)) {
                _otaOk = true;
            } else {
                snprintf(_otaError, sizeof(_otaError), "Update.end fehlgeschlagen: %s", Update.errorString());
            }
        }
        _otaInProgress = false;
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.abort();
        snprintf(_otaError, sizeof(_otaError), "Upload abgebrochen");
        _otaInProgress = false;
        _otaOk = false;
    }
}

void WifiBridge::handleOtaComplete() {
    if (_otaRejected) {
        _otaRejected = false;
        _web.sendHeader("Connection", "close");
        _web.send(409, "text/plain", _otaError);
        return;
    }
    if (_otaOk) {
        if (_sd) {
            _sd->logf("OTA", "Update erfolgreich (%u B), Neustart...", static_cast<unsigned>(_otaWritten));
            _sd->flushLogs();
        }
        _web.sendHeader("Connection", "close");
        _web.send(200, "text/plain", "OK");
        if (_cb.playAudioSignal) {
            _cb.playAudioSignal(2); // OTA_OK
        }
        if (_cb.renderOtaEyes) {
            // Play joyful ~1.1 s green celebration eyes animation before restarting!
            const uint32_t t0 = millis();
            while (millis() - t0 < 1100UL) {
                _cb.renderOtaEyes(static_cast<uint32_t>(_otaWritten), 100, true, false, "UPDATE OK! NEUSTART...");
                delay(30);
            }
        } else if (_cb.showBanner) {
            _cb.showBanner("OTA erfolgreich!", "Starte CoreS3 neu...", 0x22C55Eu);
            delay(600);
        }
        ESP.restart();
    } else {
        _web.sendHeader("Connection", "close");
        _web.send(400, "text/plain", _otaError[0] ? _otaError : "OTA fehlgeschlagen");
        if (_cb.playAudioSignal) {
            _cb.playAudioSignal(3); // OTA_ERROR
        }
        if (_cb.renderOtaEyes) {
            const uint32_t t0 = millis();
            while (millis() - t0 < 1500UL) {
                _cb.renderOtaEyes(static_cast<uint32_t>(_otaWritten), 0, false, true, "OTA FEHLER!");
                delay(40);
            }
            if (_cb.requestUiRefresh) _cb.requestUiRefresh();
        }
    }
}

void WifiBridge::poll() {
    // Handle deferred Wi-Fi mode switch requested via HTTP so browser receives 200 OK first
    if (_pendingModeSwitch && static_cast<int32_t>(millis() - _pendingSwitchAtMs) >= 0) {
        _pendingModeSwitch = false;
        if (_cb.applyWifiConfig) {
            _cb.applyWifiConfig(_pendingMode, _pendingSsid, _pendingPass);
        }
        return;
    }

    if (_mode == AppConfig::WifiMode::OFF) {
        return;
    }

    // Track STATION DHCP connection state
    if (_mode == AppConfig::WifiMode::STATION) {
        const bool connectedNow = (WiFi.status() == WL_CONNECTED);
        if (connectedNow && !_staConnected) {
            _staConnected = true;
            IPAddress ip = WiFi.localIP();
            snprintf(_ip, sizeof(_ip), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
            startHttpAndMdns();
            if (_sd) {
                _sd->logf("WIFI", "WLAN verbunden: %s (%s)", _activeSsid, _ip);
            }
            if (_cb.requestUiRefresh) {
                _cb.requestUiRefresh();
            }
        } else if (!connectedNow && _staConnected) {
            _staConnected = false;
            _ip[0] = '\0';
            if (_sd) {
                _sd->logf("WIFI", "WLAN getrennt (%s), verbinde neu...", _activeSsid);
            }
            if (_cb.requestUiRefresh) {
                _cb.requestUiRefresh();
            }
        }
    }

    if (_webRunning) {
        _web.handleClient();
    }
}
