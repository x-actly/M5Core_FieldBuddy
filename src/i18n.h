#pragma once

#include "config.h"

struct UiStrings {
    const char* langCode;
    const char* langNative;

    // Navigation & headers
    const char* btnMenu;
    const char* btnBack;
    const char* hdrMenu;
    const char* hdrBlackbox;
    const char* hdrGps;
    const char* hdrWeather;
    const char* hdrDiag;
    const char* hdrSdCard;
    const char* hdrTelemetry;
    const char* hdrSystem;
    const char* hdrDisplayIdle;
    const char* hdrWifi;
    const char* hdrConfirm;

    // Dashboard
    const char* lblConnected;
    const char* lblWaiting;
    const char* lblReady;
    const char* lblActive;
    const char* lblLinked;
    const char* lblAdvertising;
    const char* lblTcpLinked;
    const char* lblApActive;
    const char* telemHiddenHint;
    const char* btnModeTop;
    const char* btnFcTempTop;
    const char* btnBlackboxTop;
    const char* btnBlackboxMain;
    const char* btnElrsTop;
    const char* btnElrsMain;
    const char* btnElrsActive;
    const char* btnElrsBound;
    const char* btnOtgTop;
    const char* lblOn;
    const char* lblOff;

    // Main Menu tiles
    const char* menuBridge;
    const char* menuBridgeSub;
    const char* menuBlackbox;
    const char* menuBlackboxSub;
    const char* menuGps;
    const char* menuGpsSub;
    const char* menuWeather;
    const char* menuWeatherSub;
    const char* menuWifi;
    const char* menuSd;
    const char* menuSdOk;
    const char* menuSdNone;
    const char* menuTelem;
    const char* menuTelemSub;
    const char* menuSystem;
    const char* menuSystemSub;

    // Diagnose menu & 6 sub-screens
    const char* diagBtnTop;
    const char* diagBtnMain;
    const char* diagT1;
    const char* diagT1Sub;
    const char* diagT2;
    const char* diagT2Sub;
    const char* diagT3;
    const char* diagT3Sub;
    const char* diagT4;
    const char* diagT4Sub;
    const char* diagT5;
    const char* diagT5Sub;
    const char* diagT6;
    const char* diagT6Sub;
    const char* diagOk;
    const char* diagHint;
    const char* diagBlocked;
    const char* diagCalBtn;
    const char* diagCalHint;
    const char* diagCalSent;
    const char* diagNoFc;
    const char* diagBleBusy;

    // Blackbox screen
    const char* bblFcNone;
    const char* bblFcReading;
    const char* bblFcNoFlash;
    const char* bblSdNone;
    const char* bblDisconnectHint;
    const char* bblPathHint;
    const char* bblWebHint;
    const char* bblBusyTop;
    const char* bblCancel;
    const char* bblDownloadTop;
    const char* bblDownloadMain;
    const char* bblEraseTop;
    const char* bblEraseMain;

    // GPS Warm-Up screen
    const char* gpsSearching;
    const char* gpsFix2d;
    const char* gpsFix3d;
    const char* gpsReady;
    const char* gpsNoSignal;
    const char* gpsTimeTop;
    const char* gpsStartMain;
    const char* gpsStopMain;
    const char* gpsStartTop;
    const char* gpsStopTop;
    const char* gpsSatsFound;
    const char* gpsSatsLost;
    const char* gpsPaused;

    // Weather screen
    const char* wxGood;
    const char* wxCaution;
    const char* wxWarn;
    const char* wxRefresh;
    const char* wxLoading;
    const char* wxNoLoc;
    const char* wxNoWifi;
    const char* wxJustNow;
    const char* wxAgoMinFmt;
    const char* wxWindLbl;
    const char* wxGustLbl;
    const char* wxRainLbl;

    // SD Card screen
    const char* sdNotMounted;
    const char* sdInsertHint;
    const char* sdWebHint;
    const char* sdCardTop;
    const char* sdDetectMain;
    const char* sdDebugLogTop;
    const char* sdFormatTop;
    const char* sdFormatMain;
    const char* sdFreeFmt;
    const char* sdLogFmt;

    // Telemetry settings
    const char* cfgTemp;
    const char* cfgVbat;
    const char* cfgCpu;
    const char* cfgVtx;
    const char* cfgTraffic;

    // System & Display/Idle settings
    const char* cfgLanguage;
    const char* cfgWifi;
    const char* cfgDisplayIdle;
    const char* cfgEyesIdle;
    const char* cfgEyeStyle;
    const char* eyeStyles[7];
    const char* cfgEyeColor;
    const char* eyeColors[6];
    const char* cfgSleepMode;
    const char* cfgSdLog;
    const char* cfgBrightness;
    const char* cfgRotation;
    const char* brightLow;
    const char* brightMed;
    const char* brightHigh;

    // Wi-Fi Web-UI settings screen
    const char* wifiModeOff;
    const char* wifiModeAp;
    const char* wifiModeSta;
    const char* wifiConnecting;
    const char* wifiConnected;
    const char* wifiApActive;
    const char* wifiOffHint;
    const char* wifiNoSsidHint;
    const char* wifiBtnOffTop;
    const char* wifiBtnApTop;
    const char* wifiBtnStaTop;
    const char* wifiScanTitle;
    const char* wifiScanningSub;
    const char* wifiNoNets;
    const char* wifiRescan;
    const char* wifiPassTitle;
    const char* wifiConnectBtn;
    const char* wifiTapToScan;

    // Confirm dialogs
    const char* confirmFmtTitle;
    const char* confirmFmtLine1;
    const char* confirmFmtLine2;
    const char* confirmFmtYes;
    const char* confirmEraseTitle;
    const char* confirmEraseLine1;
    const char* confirmEraseLine2;
    const char* confirmEraseYes;
    const char* confirmBackTop;
    const char* confirmCancel;
    const char* confirmWarnTop;

    // Banners
    const char* banBootSub;
    const char* banSwitchMode;
    const char* banStartBle;
    const char* banStartWifi;
    const char* banExt5vTitle;
    const char* banExt5vSub;
    const char* banSdCheckTitle;
    const char* banSdCheckSub;
    const char* banSdReadyTitle;
    const char* banSdFailTitle;
    const char* banFmtRunTitle;
    const char* banFmtRunSub;
    const char* banFmtOkTitle;
    const char* banFmtOkSub;
    const char* banFmtFailTitle;
    const char* banElrsOkTitle;
    const char* banElrsOkSub;
    const char* banElrsErrTitle;
    const char* banElrsErrSub;
    const char* banElrsNoFcSub;
    const char* banElrsTimeoutSub;
    const char* banElrsBoundTitle;
    const char* banElrsBoundSub;
    const char* banElrsNoSigSub;

    // Audio settings submenu
    const char* hdrAudio;
    const char* cfgAudio;
    const char* cfgVolume;
    const char* volOff;
    const char* volLow;
    const char* volMed;
    const char* volHigh;
    const char* cfgSoundSignals;
    const char* cfgSoundBuddy;
    const char* cfgSoundTouch;
    const char* cfgSoundTest;
    const char* cfgSoundTestBadge;

    // Blackbox erase protection & calibration feedback
    const char* eraseUnsavedLine;
    const char* eraseSaveTop;
    const char* eraseSaveMain;
    const char* diagCalFail;

    // Weather: wind direction (N, NE, E ...)
    const char* compass[8];

    // Diagnose screens
    const char* diagNoBlockers;
    const char* diagReadStatus;
    const char* diagReadImu;
    const char* diagReadPorts;
    const char* diagSensorsLbl;
    const char* diagPowerLbl;
    const char* diagNoLipo;
    const char* diagUsedFmt;
    const char* diagModesHint;
    const char* diagPidTitle;
    const char* diagRateTitle;
    const char* diagProfActive;
    const char* diagProfSelect;
};

const UiStrings& getUiStrings(AppConfig::Language lang);
const char* getLangCode(AppConfig::Language lang);

// Status and error messages are created in German (the web UI and the logs use them as they are).
// Returns the text for the display; unknown messages are returned unchanged. buf may hold the result.
const char* localizeMsg(AppConfig::Language lang, const char* msg, char* buf, size_t bufSize);
