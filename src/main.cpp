#include "blackbox_dl.h"
#include "device_clock.h"
#include "ble_bridge.h"
#include "config.h"
#include "i18n.h"
#include "msp_telemetry.h"
#include "sd_manager.h"
#include "sound_manager.h"
#include "ui_manager.h"
#include "usb_cdc_host.h"
#include "weather_manager.h"
#include "wifi_bridge.h"

#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <esp_flash.h>
#include <string.h>

namespace {

Preferences prefs;
UsbCdcHost usbHost;
SdManager sdMgr;
MspTelemetry mspTelem;
BlackboxDownloader blackboxDl;
BleBridge bleBridge;
WifiBridge wifiWeb;
WeatherManager weatherMgr;
SoundManager soundMgr;
UiManager ui;

struct SavedWifiNet {
  char ssid[36] = "";
  char pass[68] = "";
};

AppConfig::TelemetrySettings telemCfg;
AppConfig::SystemSettings sysCfg;
SavedWifiNet savedNets[AppConfig::MAX_SAVED_WIFI];
uint8_t savedNetCount = 0;
char savedStaSsid[36] = "";
char savedStaPass[68] = "";
char savedApSsid[36] = "FieldBuddy";
char savedApPass[68] = "fieldbuddy";

constexpr int MAX_WIFI_SCAN = 16;
WifiScanEntry wifiScanList[MAX_WIFI_SCAN];
int wifiScanCount = 0;
int wifiScanPage = 0;
char kbTargetSsid[36] = "";
char kbPassBuf[68] = "";

UiScreen currentScreen = UiScreen::MENU;
UiScreen screenBeforeEyes = UiScreen::MENU;
UiScreen gpsReturnScreen = UiScreen::MENU;
UiScreen telemReturnScreen = UiScreen::MENU;
bool otgPowerEnabled = false;
ElrsBindState elrsBindState = ElrsBindState::IDLE;
uint32_t elrsBindStartMs = 0;
uint32_t elrsBindUntilMs = 0;
uint32_t elrsBannerUntilMs = 0;
uint32_t elrsLastRxSampleMs = 0;
bool elrsSawRxLoss = false;
uint8_t elrsGoodLinkStreak = 0;
bool prevFcConnected = false;
bool prevBleConnected = false;
bool bootCompleted = false;
bool gpsFixAnnounced = false;
bool gpsTargetAnnounced = false;
BlackboxState prevBblState = BlackboxState::IDLE;
bool eraseUnsaved = false;    // Snapshot for the open erase dialog
bool eraseCanSave = false;
bool accCalFromTouch = false; // Show the calibration result banner on the display
bool uiDirty = false;

uint32_t lastUiRefreshMs = 0;
uint32_t lastTouchPollMs = 0;
uint32_t lastActivityMs = 0;
uint32_t lastBatPollMs = 0;
uint32_t shutdownRequestedAtMs = 0;
bool gpsWarmupActive = false;
uint32_t gpsWarmupStartMs = 0;
uint32_t gpsWarmupFrozenSec = 0;
int32_t cachedBatteryPct = 100;
int16_t cachedVbatMv = 0;
int16_t cachedVbusMv = 0;
bool cachedIsCharging = false;
uint8_t cachedCpuLoadPct = 0;
uint16_t cachedMaxLoopMs = 0;
uint16_t cachedLoopHz = 0;
uint32_t perfWindowStartMs = 0;
uint32_t perfBusyUsAcc = 0;
uint32_t perfMaxLoopUs = 0;
uint16_t perfLoopCount = 0;
bool wirelessChargingDetected = false;
bool eyesModeActive = false;
bool emoteForcedEyes = false;
bool lowBatDimActive = false;

enum class PowerSleepState : uint8_t {
  AWAKE = 0,
  SNOOZE = 1, // 80 MHz, dim (50), 5V OTG off, BLE low-power, ~7 FPS sleeping
              // eyes + Zzz
};

PowerSleepState sleepState = PowerSleepState::AWAKE;
bool wifiPausedForSleep = false;
bool wifiPausedForBle = false;
uint32_t lastBleHeartbeatMs = 0;
uint32_t bleMaxLoopMs = 0;
uint32_t lastStallLogMs = 0;
uint32_t touchIgnoreUntilMs = 0;

constexpr uint8_t LOW_BAT_BRIGHTNESS = 80;
constexpr uint8_t SNOOZE_BRIGHTNESS = 50;

// Resting VBAT baseline tracker (sampled every 2s) to detect external Qi /
// TP4057 wireless charging bases that feed the LiPo BAT rail directly
// (bypassing AXP2101 VBUS), WITHOUT false-triggering on Wi-Fi / scan / OTG
// load-release voltage rebounds!
int16_t vbatRestMv = 0;
uint8_t wirelessRiseStreak = 0;
int16_t wirelessLatchPeakMv = 0;
int32_t wirelessLatchPeakBatPct = -1;
uint32_t wirelessLastRiseMs = 0;
uint32_t wirelessChargeInhibitUntilMs = 0;
uint8_t wirelessDropStreak = 0;

void resetWirelessChargeBaseline(uint32_t cooldownMs = 0) {
  vbatRestMv = 0;
  wirelessRiseStreak = 0;
  wirelessDropStreak = 0;
  wirelessLatchPeakMv = 0;
  wirelessLatchPeakBatPct = -1;
  wirelessLastRiseMs = 0;
  if (cooldownMs > 0) {
    uint32_t target = millis() + cooldownMs;
    if (static_cast<int32_t>(target - wirelessChargeInhibitUntilMs) > 0) {
      wirelessChargeInhibitUntilMs = target;
    }
  }
}

uint8_t getEffectiveBrightness() {
  if (sleepState == PowerSleepState::SNOOZE) {
    return (sysCfg.brightness < SNOOZE_BRIGHTNESS) ? sysCfg.brightness
                                                   : SNOOZE_BRIGHTNESS;
  }
  return (lowBatDimActive && !cachedIsCharging &&
          sysCfg.brightness > LOW_BAT_BRIGHTNESS)
             ? LOW_BAT_BRIGHTNESS
             : sysCfg.brightness;
}

void pollPowerState() {
  const uint32_t nowMs = millis();
  cachedBatteryPct = M5.Power.getBatteryLevel();
  const int16_t vbusMv = M5.Power.getVBUSVoltage();
  const int16_t vbatMv = M5.Power.getBatteryVoltage();
  cachedVbusMv = vbusMv;
  cachedVbatMv = vbatMv;

  const bool axpCharging =
      (M5.Power.isCharging() == m5::Power_Class::is_charging_t::is_charging);
  const bool extVbusPower = (!otgPowerEnabled && vbusMv > 4300);

  if (axpCharging || extVbusPower) {
    wirelessChargingDetected = false;
    // Wait 15s after unplugging USB/VBUS so freshly charged 4.2V resting cell
    // doesn't immediately false-trigger wireless dock detection
    resetWirelessChargeBaseline(15000UL);
  } else if (otgPowerEnabled) {
    // Heavy 5V OTG boost load sags VBAT deeply; disable wireless heuristic
    // while OTG is ON and for 15s after turning OFF so load-release rebound
    // settles completely before capturing the resting baseline.
    if (wirelessChargingDetected) {
      wirelessChargingDetected = false;
      sdMgr.logf("PWR", "Wireless/Base charging cleared (5V OTG active)");
    }
    resetWirelessChargeBaseline(15000UL);
  } else if (wirelessChargeInhibitUntilMs != 0 &&
             static_cast<int32_t>(nowMs - wirelessChargeInhibitUntilMs) < 0) {
    // Cooldown after load/power transitions (OTG off, FC unplug, Wi-Fi scan, USB unplug)
    wirelessChargingDetected = false;
    resetWirelessChargeBaseline(0);
  } else if (vbatMv > 2500 && vbatMv < 4600) {
    wirelessChargeInhibitUntilMs = 0;
    if (vbatRestMv == 0) {
      vbatRestMv = vbatMv;
    }

    if (!wirelessChargingDetected) {
      // Require a sustained lift ABOVE resting VBAT (+55 mV) or active CV float
      // (>=4210 mV) for 2 consecutive samples (4 s) so Wi-Fi/BLE load rebounds
      // never false-trigger.
      const bool strongRise = (vbatMv >= vbatRestMv + 55);
      const bool nearFullFloat = (vbatMv >= 4210);
      if (strongRise || nearFullFloat) {
        wirelessRiseStreak++;
        if (wirelessRiseStreak >= 2) {
          wirelessChargingDetected = true;
          wirelessLatchPeakMv = vbatMv;
          wirelessLatchPeakBatPct = cachedBatteryPct;
          wirelessLastRiseMs = nowMs;
          wirelessDropStreak = 0;
          sdMgr.logf("PWR",
                     "Wireless/Base charging detected (VBAT=%dmV, rest=%dmV)",
                     static_cast<int>(vbatMv), static_cast<int>(vbatRestMv));
        }
      } else {
        wirelessRiseStreak = 0;
        if (vbatMv > vbatRestMv) {
          // Track voltage recovery right back to resting level without latching
          // charging
          vbatRestMv = vbatMv;
        } else if (vbatMv < vbatRestMv) {
          // Relax baseline slowly downward so short Wi-Fi/screen sags cannot
          // cause rebound triggers
          int16_t diff = vbatRestMv - vbatMv;
          int16_t step = (diff / 4) + 1;
          if (step > 6)
            step = 6;
          vbatRestMv -= step;
        }
      }
    } else {
      if (vbatMv > wirelessLatchPeakMv) {
        wirelessLatchPeakMv = vbatMv;
        wirelessLastRiseMs = nowMs;
        wirelessDropStreak = 0;
      }
      if (cachedBatteryPct > wirelessLatchPeakBatPct) {
        wirelessLatchPeakBatPct = cachedBatteryPct;
        wirelessLastRiseMs = nowMs;
      }

      if (cachedBatteryPct >= 0 && wirelessLatchPeakBatPct >= 0 &&
          cachedBatteryPct < wirelessLatchPeakBatPct) {
        // Real charger never loses % while idle; unlatch immediately on drop
        const int32_t peakPct = wirelessLatchPeakBatPct;
        wirelessChargingDetected = false;
        resetWirelessChargeBaseline(6000UL);
        vbatRestMv = vbatMv;
        sdMgr.logf("PWR",
                   "Wireless/Base charging ended (Bat drop %ld%%->%ld%%, VBAT=%dmV)",
                   static_cast<long>(peakPct),
                   static_cast<long>(cachedBatteryPct),
                   static_cast<int>(vbatMv));
      } else if ((wirelessLatchPeakMv - vbatMv) >= 40) {
        wirelessChargingDetected = false;
        resetWirelessChargeBaseline(4000UL);
        vbatRestMv = vbatMv;
        sdMgr.logf("PWR", "Wireless/Base charging ended (VBAT=%dmV)",
                   static_cast<int>(vbatMv));
      } else if ((wirelessLatchPeakMv - vbatMv) >= 20 && vbatMv < 4150) {
        wirelessDropStreak++;
        if (wirelessDropStreak >= 2) {
          wirelessChargingDetected = false;
          resetWirelessChargeBaseline(4000UL);
          vbatRestMv = vbatMv;
          sdMgr.logf("PWR", "Wireless/Base charging ended (sag VBAT=%dmV)",
                     static_cast<int>(vbatMv));
        }
      } else if (vbatMv < 4165 &&
                 (nowMs - wirelessLastRiseMs) >= 90000UL) {
        // No upward VBAT or % progress for 90s while below float voltage
        wirelessChargingDetected = false;
        resetWirelessChargeBaseline(6000UL);
        vbatRestMv = vbatMv;
        sdMgr.logf("PWR", "Wireless/Base charging ended (plateau VBAT=%dmV)",
                   static_cast<int>(vbatMv));
      } else {
        wirelessDropStreak = 0;
      }
    }
  }

  const bool nowCharging =
      axpCharging || extVbusPower || wirelessChargingDetected;
  if (nowCharging != cachedIsCharging) {
    cachedIsCharging = nowCharging;
    if (bootCompleted && cachedIsCharging) {
      soundMgr.play(SoundEvent::CHARGE_START);
    }
    sdMgr.logf(
        "PWR", "Charging=%s (AXP=%d VBUS=%dmV VBAT=%dmV WL=%d Bat=%ld%%)",
        cachedIsCharging ? "ON" : "OFF", axpCharging ? 1 : 0,
        static_cast<int>(vbusMv), static_cast<int>(vbatMv),
        wirelessChargingDetected ? 1 : 0, static_cast<long>(cachedBatteryPct));
    ui.setBrightness(getEffectiveBrightness());
  }

  if (!cachedIsCharging && cachedBatteryPct >= 0 && cachedBatteryPct <= 5) {
    if (!lowBatDimActive) {
      lowBatDimActive = true;
      ui.setBrightness(getEffectiveBrightness());
      if (bootCompleted) {
        soundMgr.play(SoundEvent::BAT_CRITICAL);
      }
      sdMgr.logf("PWR", "Battery <=5%% (%ld%%): brightness dimmed to LOW",
                 static_cast<long>(cachedBatteryPct));
    }
  } else if (cachedIsCharging || cachedBatteryPct >= 7) {
    if (lowBatDimActive) {
      lowBatDimActive = false;
      ui.setBrightness(getEffectiveBrightness());
      sdMgr.logf("PWR", "Brightness restored (Bat=%ld%%, Chg=%d)",
                 static_cast<long>(cachedBatteryPct), cachedIsCharging ? 1 : 0);
    }
  }
}

struct FlashConfigSeed {
  bool valid = false;
  bool isV2 = false;
  AppConfig::Language lang = AppConfig::Language::DE;
  uint32_t crc32 = 0;
  bool hasStaWifi = false;
  char staSsid[36] = "";
  char staPass[68] = "";
  bool hasCustomAp = false;
  char apSsid[36] = "";
  char apPass[68] = "";
};

uint32_t calcCrc32(const uint8_t *data, size_t len) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int b = 0; b < 8; ++b) {
      crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
    }
  }
  return ~crc;
}

void copyNullTerm(char *dst, size_t dstSize, const uint8_t *src,
                  size_t maxSrcLen) {
  if (!dst || dstSize == 0)
    return;
  size_t n = 0;
  while (n < maxSrcLen && n + 1 < dstSize && src[n] != 0 && src[n] != 0xFF) {
    dst[n] = static_cast<char>(src[n]);
    n++;
  }
  dst[n] = '\0';
}

bool readFlashConfigSeed(FlashConfigSeed *out) {
  if (!out)
    return false;
  *out = FlashConfigSeed{};

  uint8_t buf[256] = {};
  if (esp_flash_read(nullptr, buf, AppConfig::FLASH_LANG_SEED_OFFSET,
                     sizeof(buf)) != ESP_OK) {
    return false;
  }
  if (memcmp(buf, "M5BFLANG", 8) != 0) {
    return false;
  }
  const uint8_t code = buf[8];
  const uint8_t check = buf[9];
  if (code > static_cast<uint8_t>(AppConfig::Language::ZH) ||
      check != static_cast<uint8_t>(code ^ 0xA5)) {
    return false;
  }

  out->valid = true;
  out->lang = static_cast<AppConfig::Language>(code);

  // Check for v2 extended Web-Flasher seed (language + optional Wi-Fi STA +
  // custom Hotspot)
  if (buf[10] == 0x02) {
    const uint32_t storedCrc = static_cast<uint32_t>(buf[12]) |
                               (static_cast<uint32_t>(buf[13]) << 8) |
                               (static_cast<uint32_t>(buf[14]) << 16) |
                               (static_cast<uint32_t>(buf[15]) << 24);
    uint8_t verify[256];
    memcpy(verify, buf, sizeof(verify));
    verify[12] = verify[13] = verify[14] = verify[15] = 0;
    if (calcCrc32(verify, sizeof(verify)) == storedCrc) {
      out->isV2 = true;
      out->crc32 = storedCrc;
      const uint8_t flags = buf[11];
      if ((flags & 0x01u) != 0) {
        copyNullTerm(out->staSsid, sizeof(out->staSsid), buf + 16, 35);
        copyNullTerm(out->staPass, sizeof(out->staPass), buf + 52, 67);
        out->hasStaWifi = (out->staSsid[0] != '\0');
      }
      if ((flags & 0x02u) != 0) {
        copyNullTerm(out->apSsid, sizeof(out->apSsid), buf + 120, 35);
        copyNullTerm(out->apPass, sizeof(out->apPass), buf + 156, 67);
        out->hasCustomAp = (out->apSsid[0] != '\0' || strlen(out->apPass) >= 8);
      }
    }
  }
  return true;
}

const char *findSavedPassword(const char *ssid) {
  if (!ssid || !ssid[0])
    return nullptr;
  for (uint8_t i = 0; i < savedNetCount; ++i) {
    if (strcmp(savedNets[i].ssid, ssid) == 0) {
      return savedNets[i].pass;
    }
  }
  return nullptr;
}

void upsertSavedWifi(const char *ssid, const char *pass) {
  if (!ssid || !ssid[0])
    return;

  int existing = -1;
  for (uint8_t i = 0; i < savedNetCount; ++i) {
    if (strcmp(savedNets[i].ssid, ssid) == 0) {
      existing = static_cast<int>(i);
      break;
    }
  }

  SavedWifiNet entry;
  snprintf(entry.ssid, sizeof(entry.ssid), "%s", ssid);
  snprintf(entry.pass, sizeof(entry.pass), "%s", pass ? pass : "");

  if (existing >= 0) {
    // Update & move to slot 0 (most recently used)
    for (int i = existing; i > 0; --i) {
      savedNets[i] = savedNets[i - 1];
    }
    savedNets[0] = entry;
  } else {
    uint8_t limit = (savedNetCount < AppConfig::MAX_SAVED_WIFI)
                        ? savedNetCount
                        : static_cast<uint8_t>(AppConfig::MAX_SAVED_WIFI - 1);
    for (int i = static_cast<int>(limit); i > 0; --i) {
      savedNets[i] = savedNets[i - 1];
    }
    savedNets[0] = entry;
    if (savedNetCount < AppConfig::MAX_SAVED_WIFI) {
      savedNetCount++;
    }
  }
}

void savePreferences() {
  prefs.begin(AppConfig::NVS_NAMESPACE, false);
  prefs.putUChar("cfg_ver", 4);

  prefs.putBool("t_temp", telemCfg.showFcTemp);
  prefs.putBool("t_vbat", telemCfg.showVbat);
  prefs.putBool("t_cpu", telemCfg.showCpuLoad);
  prefs.putBool("t_vtx", telemCfg.showVtxInfo);
  prefs.putBool("t_traf", telemCfg.showTraffic);

  prefs.putUChar("s_lang", static_cast<uint8_t>(sysCfg.language));
  prefs.putUChar("s_wifi", static_cast<uint8_t>(sysCfg.wifiMode));
  prefs.putUShort("s_idle", sysCfg.eyesIdleSec);
  prefs.putUChar("s_style", static_cast<uint8_t>(sysCfg.eyeStyle));
  prefs.putUChar("s_ecol", sysCfg.eyeColor);
  prefs.putUChar("s_espd", sysCfg.eyeSpeed);
  prefs.putUChar("s_edur", sysCfg.emoteDurSec);
  prefs.putUChar("s_ibat", sysCfg.idleBatMode);
  prefs.putBool("s_ewifi", sysCfg.showWifiIcon);
  prefs.putBool("s_weyes", sysCfg.weatherEyes);
  prefs.putBool("s_emood", sysCfg.batMoodEnabled);
  prefs.putBool("s_ebani", sysCfg.bootAnimEnabled);
  prefs.putBool("s_flip", sysCfg.flipDisplay);
  prefs.putBool("s_otgo", sysCfg.otgAutoOff);
  prefs.putBool("s_pwble", sysCfg.pauseWifiOnBle);
  prefs.putUChar("s_gsat", sysCfg.gpsTargetSats);
  prefs.putUChar("s_sleep", sysCfg.sleepTimeoutMin);
  prefs.putBool("s_sdlog", sysCfg.sdDebugLog);
  prefs.putUChar("s_bright", sysCfg.brightness);
  prefs.putUChar("s_svol", sysCfg.soundVolume);
  prefs.putBool("s_ssig", sysCfg.soundSignals);
  prefs.putBool("s_sbud", sysCfg.soundBuddy);
  prefs.putBool("s_stch", sysCfg.soundTouch);

  prefs.putString("sta_ssid", savedStaSsid);
  prefs.putString("sta_pass", savedStaPass);
  prefs.putString("ap_ssid", savedApSsid);
  prefs.putString("ap_pass", savedApPass);

  prefs.putBool("wx_has", weatherMgr.hasLocation());
  prefs.putString("wx_name", weatherMgr.getLocationName());
  prefs.putFloat("wx_lat", weatherMgr.getLat());
  prefs.putFloat("wx_lon", weatherMgr.getLon());

  prefs.putUChar("w_cnt", savedNetCount);
  for (uint8_t i = 0; i < savedNetCount; ++i) {
    char ks[8], kp[8];
    snprintf(ks, sizeof(ks), "w%u_s", static_cast<unsigned>(i));
    snprintf(kp, sizeof(kp), "w%u_p", static_cast<unsigned>(i));
    prefs.putString(ks, savedNets[i].ssid);
    prefs.putString(kp, savedNets[i].pass);
  }
  prefs.end();
}

void loadPreferences() {
  prefs.begin(AppConfig::NVS_NAMESPACE, true);

  const uint8_t cfgVer = prefs.getUChar("cfg_ver", 0);

  telemCfg.showFcTemp = prefs.getBool("t_temp", true);
  telemCfg.showVbat = prefs.getBool("t_vbat", true);
  telemCfg.showCpuLoad = prefs.getBool("t_cpu", true);
  telemCfg.showVtxInfo = (cfgVer < 2) ? false : prefs.getBool("t_vtx", false);
  telemCfg.showTraffic = prefs.getBool("t_traf", true);

  uint8_t langVal =
      prefs.getUChar("s_lang", static_cast<uint8_t>(AppConfig::Language::DE));
  if (langVal > static_cast<uint8_t>(AppConfig::Language::ZH)) {
    langVal = static_cast<uint8_t>(AppConfig::Language::DE);
  }
  sysCfg.language = static_cast<AppConfig::Language>(langVal);

  uint8_t wifiVal =
      prefs.getUChar("s_wifi", static_cast<uint8_t>(AppConfig::WifiMode::OFF));
  if (wifiVal > static_cast<uint8_t>(AppConfig::WifiMode::STATION)) {
    wifiVal = static_cast<uint8_t>(AppConfig::WifiMode::OFF);
  }
  sysCfg.wifiMode = static_cast<AppConfig::WifiMode>(wifiVal);

  String ssidStr = prefs.getString("sta_ssid", "");
  String passStr = prefs.getString("sta_pass", "");
  snprintf(savedStaSsid, sizeof(savedStaSsid), "%s", ssidStr.c_str());
  snprintf(savedStaPass, sizeof(savedStaPass), "%s", passStr.c_str());

  String apSsidStr = prefs.getString("ap_ssid", AppConfig::WIFI_AP_SSID);
  String apPassStr = prefs.getString("ap_pass", AppConfig::WIFI_AP_PASSWORD);
  snprintf(savedApSsid, sizeof(savedApSsid), "%s",
           apSsidStr.length() > 0 ? apSsidStr.c_str()
                                  : AppConfig::WIFI_AP_SSID);
  snprintf(savedApPass, sizeof(savedApPass), "%s",
           apPassStr.length() >= 8 ? apPassStr.c_str()
                                   : AppConfig::WIFI_AP_PASSWORD);

  // Load saved Wi-Fi networks list
  savedNetCount = 0;
  uint8_t cnt = prefs.getUChar("w_cnt", 0);
  if (cnt > AppConfig::MAX_SAVED_WIFI)
    cnt = AppConfig::MAX_SAVED_WIFI;
  for (uint8_t i = 0; i < cnt; ++i) {
    char ks[8], kp[8];
    snprintf(ks, sizeof(ks), "w%u_s", static_cast<unsigned>(i));
    snprintf(kp, sizeof(kp), "w%u_p", static_cast<unsigned>(i));
    String s = prefs.getString(ks, "");
    String p = prefs.getString(kp, "");
    if (s.length() > 0) {
      snprintf(savedNets[savedNetCount].ssid,
               sizeof(savedNets[savedNetCount].ssid), "%s", s.c_str());
      snprintf(savedNets[savedNetCount].pass,
               sizeof(savedNets[savedNetCount].pass), "%s", p.c_str());
      savedNetCount++;
    }
  }

  const uint8_t lastSeed = prefs.getUChar("f_lang", 0xFF);
  const uint32_t lastSeedCrc = prefs.getULong("f_crc", 0);
  const bool hadSavedLang = prefs.isKey("s_lang");

  sysCfg.eyesIdleSec = prefs.getUShort("s_idle", 30);
  if (sysCfg.eyesIdleSec != 0 && sysCfg.eyesIdleSec != 10 &&
      sysCfg.eyesIdleSec != 30 && sysCfg.eyesIdleSec != 60) {
    sysCfg.eyesIdleSec = 30;
  }

  uint8_t styleVal = prefs.getUChar(
      "s_style", static_cast<uint8_t>(AppConfig::EyeStyle::SMOOTH));
  if (styleVal >= AppConfig::EYE_STYLE_COUNT) {
    styleVal = static_cast<uint8_t>(AppConfig::EyeStyle::SMOOTH);
  }
  sysCfg.eyeStyle = static_cast<AppConfig::EyeStyle>(styleVal);

  sysCfg.eyeColor = prefs.getUChar("s_ecol", 0);
  if (sysCfg.eyeColor >= 6) sysCfg.eyeColor = 0;

  sysCfg.eyeSpeed = prefs.getUChar("s_espd", 1);
  if (sysCfg.eyeSpeed > 2) sysCfg.eyeSpeed = 1;

  sysCfg.emoteDurSec = prefs.getUChar("s_edur", 6);
  if (sysCfg.emoteDurSec != 0 && sysCfg.emoteDurSec != 6 &&
      sysCfg.emoteDurSec != 15 && sysCfg.emoteDurSec != 30) {
    sysCfg.emoteDurSec = 6;
  }

  sysCfg.idleBatMode = prefs.getUChar("s_ibat", 0);
  if (sysCfg.idleBatMode > 2) sysCfg.idleBatMode = 0;

  sysCfg.showWifiIcon = prefs.getBool("s_ewifi", true);
  sysCfg.weatherEyes = prefs.getBool("s_weyes", true);
  sysCfg.batMoodEnabled = prefs.getBool("s_emood", true);
  sysCfg.bootAnimEnabled = prefs.getBool("s_ebani", true);
  sysCfg.flipDisplay = prefs.getBool("s_flip", false);
  sysCfg.otgAutoOff = prefs.getBool("s_otgo", false);
  sysCfg.pauseWifiOnBle = prefs.getBool("s_pwble", true);

  sysCfg.gpsTargetSats = prefs.getUChar("s_gsat", 12);
  if (sysCfg.gpsTargetSats != 8 && sysCfg.gpsTargetSats != 10 &&
      sysCfg.gpsTargetSats != 12 && sysCfg.gpsTargetSats != 16) {
    sysCfg.gpsTargetSats = 12;
  }

  sysCfg.sleepTimeoutMin = prefs.getUChar("s_sleep", 3);
  if (sysCfg.sleepTimeoutMin != 0 && sysCfg.sleepTimeoutMin != 3 &&
      sysCfg.sleepTimeoutMin != 5 && sysCfg.sleepTimeoutMin != 10) {
    sysCfg.sleepTimeoutMin = 3;
  }

  sysCfg.sdDebugLog = prefs.getBool("s_sdlog", true);
  sysCfg.brightness = prefs.getUChar("s_bright", 160);
  if (sysCfg.brightness < 40) {
    sysCfg.brightness = 160;
  }
  sysCfg.soundVolume = prefs.getUChar("s_svol", 2);
  if (sysCfg.soundVolume > 3) {
    sysCfg.soundVolume = 2;
  }
  sysCfg.soundSignals = prefs.getBool("s_ssig", true);
  sysCfg.soundBuddy = prefs.getBool("s_sbud", true);
  sysCfg.soundTouch = prefs.getBool("s_stch", false);

  if (prefs.getBool("wx_has", false)) {
    String wxName = prefs.getString("wx_name", "");
    float wxLat = prefs.getFloat("wx_lat", 0.0f);
    float wxLon = prefs.getFloat("wx_lon", 0.0f);
    if (wxLat >= -90.0f && wxLat <= 90.0f && wxLon >= -180.0f && wxLon <= 180.0f) {
      weatherMgr.setLocation(wxName.c_str(), wxLat, wxLon);
    }
  }

  prefs.end();

  bool needSave = (cfgVer < 4);

  // Ensure any legacy single sta_ssid is preserved in the multi-network list
  if (savedStaSsid[0] != '\0' && !findSavedPassword(savedStaSsid)) {
    upsertSavedWifi(savedStaSsid, savedStaPass);
    needSave = true;
  }

  // Pre-seed default test Wi-Fi credentials so they are immediately available
  if (AppConfig::DEFAULT_STA_SSID[0] != '\0' &&
      !findSavedPassword(AppConfig::DEFAULT_STA_SSID)) {
    upsertSavedWifi(AppConfig::DEFAULT_STA_SSID, AppConfig::DEFAULT_STA_PASS);
    if (savedStaSsid[0] == '\0') {
      snprintf(savedStaSsid, sizeof(savedStaSsid), "%s",
               AppConfig::DEFAULT_STA_SSID);
      snprintf(savedStaPass, sizeof(savedStaPass), "%s",
               AppConfig::DEFAULT_STA_PASS);
    }
    needSave = true;
  }

  FlashConfigSeed seed;
  if (readFlashConfigSeed(&seed)) {
    const uint8_t seedCode = static_cast<uint8_t>(seed.lang);
    if (seed.isV2) {
      if (seed.crc32 != lastSeedCrc) {
        sysCfg.language = seed.lang;
        if (seed.hasStaWifi && seed.staSsid[0] != '\0') {
          snprintf(savedStaSsid, sizeof(savedStaSsid), "%s", seed.staSsid);
          snprintf(savedStaPass, sizeof(savedStaPass), "%s", seed.staPass);
          upsertSavedWifi(savedStaSsid, savedStaPass);
        }
        if (seed.hasCustomAp) {
          if (seed.apSsid[0] != '\0') {
            snprintf(savedApSsid, sizeof(savedApSsid), "%s", seed.apSsid);
          }
          if (strlen(seed.apPass) >= 8) {
            snprintf(savedApPass, sizeof(savedApPass), "%s", seed.apPass);
          }
        }
        prefs.begin(AppConfig::NVS_NAMESPACE, false);
        prefs.putUChar("f_lang", seedCode);
        prefs.putULong("f_crc", seed.crc32);
        prefs.end();
        needSave = true;
      }
    } else if (!hadSavedLang || seedCode != lastSeed) {
      sysCfg.language = seed.lang;
      prefs.begin(AppConfig::NVS_NAMESPACE, false);
      prefs.putUChar("f_lang", seedCode);
      prefs.end();
      needSave = true;
    }
  }

  if (needSave) {
    savePreferences();
  }

  otgPowerEnabled = false;
}

bool applyOtgPower(bool enable) {
  if (enable && !otgPowerEnabled) {
    int16_t vbusMv = M5.Power.getVBUSVoltage();
    if (vbusMv > 4200) {
      otgPowerEnabled = false;
      M5.Power.setUsbOutput(false);
      M5.Power.setExtOutput(false);
      sdMgr.logf("PWR", "5V OTG blocked: external VBUS=%dmV",
                 static_cast<int>(vbusMv));
      return false;
    }
  }
  otgPowerEnabled = enable;
  if (otgPowerEnabled) {
    M5.Power.setExtOutput(true);
    delay(30);
    M5.Power.setUsbOutput(true);
  } else {
    M5.Power.setUsbOutput(false);
    M5.Power.setExtOutput(false);
  }
  wirelessChargingDetected = false;
  resetWirelessChargeBaseline(15000UL);
  sdMgr.logf("PWR", "5V OTG -> %s", otgPowerEnabled ? "ON" : "OFF");
  return true;
}

void applyWifiSetting(AppConfig::WifiMode mode, const char *newSsid,
                      const char *newPass) {
  if (newSsid && newSsid[0]) {
    snprintf(savedStaSsid, sizeof(savedStaSsid), "%s", newSsid);
    if (newPass && newPass[0]) {
      snprintf(savedStaPass, sizeof(savedStaPass), "%s", newPass);
    } else {
      // Reuse saved password if user left password blank for an already-known
      // network
      const char *known = findSavedPassword(newSsid);
      snprintf(savedStaPass, sizeof(savedStaPass), "%s", known ? known : "");
    }
    upsertSavedWifi(savedStaSsid, savedStaPass);
  }

  if (mode == AppConfig::WifiMode::STATION && savedStaSsid[0] == '\0') {
    const auto &tr = getUiStrings(sysCfg.language);
    ui.showBanner(tr.hdrWifi, tr.wifiNoSsidHint, 0xF59E0Bu);
    delay(1200);
    uiDirty = true;
    return;
  }

  sysCfg.wifiMode = mode;
  wifiPausedForBle = false;
  savePreferences();
  wifiWeb.applyMode(mode, savedStaSsid, savedStaPass);
  bleBridge.setWifiConcurrentHint(mode != AppConfig::WifiMode::OFF &&
                                  !sysCfg.pauseWifiOnBle);
  wirelessChargingDetected = false;
  resetWirelessChargeBaseline();
  pollPowerState();
  bootCompleted = true;
  uiDirty = true;
}

uint32_t getGpsElapsedSeconds(uint32_t nowMs) {
  if (gpsWarmupActive && gpsWarmupStartMs > 0 && nowMs >= gpsWarmupStartMs) {
    return (nowMs - gpsWarmupStartMs) / 1000UL;
  }
  return gpsWarmupFrozenSec;
}

UiState buildUiState(uint32_t nowMs);

void enterSnoozeMode(uint32_t nowMs) {
  if (sleepState != PowerSleepState::AWAKE) {
    return;
  }

  if (!eyesModeActive) {
    screenBeforeEyes = currentScreen;
    eyesModeActive = true;
    ui.resetEyes(nowMs);
  }

  // Turn off 5V OTG boost converter if still active with no FC attached
  if (otgPowerEnabled && !usbHost.isConnected()) {
    applyOtgPower(false);
  }

  // Suspend endlessly scanning disconnected STA Wi-Fi radio during sleep
  wifiPausedForSleep = false;
  if (sysCfg.wifiMode == AppConfig::WifiMode::STATION &&
      !wifiWeb.isConnected()) {
    wifiWeb.applyMode(AppConfig::WifiMode::OFF, nullptr, nullptr);
    wifiPausedForSleep = true;
  }

  sdMgr.logf("PWR", "Schlummermodus aktiv (80MHz, Dim, BLE Sparmodus)");
  sdMgr.flushLogs();

  sleepState = PowerSleepState::SNOOZE;
  soundMgr.setSnoozeMuted(true);
  bleBridge.setLowPowerMode(true);
  setCpuFrequencyMhz(80);
  ui.setBrightness(getEffectiveBrightness());
  ui.renderEyes(nowMs, cachedBatteryPct, cachedIsCharging, true);
  lastUiRefreshMs = nowMs;
}

void performCleanShutdown() {
  if (blackboxDl.isBusy() || wifiWeb.isOtaInProgress()) {
    shutdownRequestedAtMs = 0;
    return;
  }

  if (sleepState != PowerSleepState::AWAKE) {
    setCpuFrequencyMhz(240);
    sleepState = PowerSleepState::AWAKE;
  }

  pollPowerState();
  const uint8_t startBr = getEffectiveBrightness();

  if (otgPowerEnabled) {
    applyOtgPower(false);
  }

  sdMgr.logf("PWR", "Clean shutdown (Bat=%ld%%, Chg=%d)",
             static_cast<long>(cachedBatteryPct), cachedIsCharging ? 1 : 0);
  sdMgr.flushLogs();

  if (wifiWeb.isActive()) {
    wifiWeb.applyMode(AppConfig::WifiMode::OFF, nullptr, nullptr);
  }

  soundMgr.setSnoozeMuted(false);
  soundMgr.play(SoundEvent::SHUTDOWN);
  if (sysCfg.bootAnimEnabled) {
    ui.playShutdown(cachedBatteryPct, cachedIsCharging, startBr);
  } else {
    M5.Display.fillScreen(0);
    M5.Display.setBrightness(0);
    delay(420);
  }
  delay(60);
  M5.Power.powerOff();
  delay(300);
  // Fallback if USB power prevents full AXP2101 rail cut: enter deep sleep
  // until button/reset
  esp_deep_sleep_start();
}

void exitSleepMode(uint32_t nowMs, bool restoreUiScreen) {
  const PowerSleepState prev = sleepState;
  if (prev == PowerSleepState::AWAKE && !eyesModeActive) {
    return;
  }

  if (prev != PowerSleepState::AWAKE) {
    setCpuFrequencyMhz(240);
    bleBridge.setLowPowerMode(false);
    sleepState = PowerSleepState::AWAKE;
    soundMgr.setSnoozeMuted(false);
    pollPowerState();

    // Sleepy groggy wake-up animation when waking from deep idle (Snooze)!
    soundMgr.play(SoundEvent::SNOOZE_WAKE);
    ui.playSnoozeWake(cachedBatteryPct, cachedIsCharging, SNOOZE_BRIGHTNESS,
                      getEffectiveBrightness());
    touchIgnoreUntilMs = millis() + 260UL;

    if (wifiPausedForSleep) {
      wifiPausedForSleep = false;
      if (sysCfg.wifiMode == AppConfig::WifiMode::STATION &&
          savedStaSsid[0] != '\0') {
        wifiWeb.applyMode(AppConfig::WifiMode::STATION, savedStaSsid,
                          savedStaPass);
      }
    }
    resetWirelessChargeBaseline();
    sdMgr.logf("PWR", "Aufgewacht (240MHz, Aktiv)");
  }

  const uint32_t doneMs = millis();
  if (restoreUiScreen && eyesModeActive) {
    eyesModeActive = false;
    currentScreen = screenBeforeEyes;
    lastActivityMs = doneMs;
    ui.render(buildUiState(doneMs));
    lastUiRefreshMs = doneMs;
    uiDirty = false;
  }
}

void toggleGpsWarmupState(uint32_t nowMs) {
  if (!gpsWarmupActive) {
    gpsWarmupActive = true;
    gpsWarmupStartMs = nowMs;
    gpsWarmupFrozenSec = 0;
    gpsFixAnnounced = false;
    gpsTargetAnnounced = false;
    mspTelem.resetGpsMaxSat();
    sdMgr.logf("GPS", "GPS Warm-Up gestartet");
  } else {
    gpsWarmupFrozenSec = getGpsElapsedSeconds(nowMs);
    gpsWarmupActive = false;
    sdMgr.logf("GPS", "GPS Warm-Up beendet (%lus, Sats=%u, Max=%u)",
               static_cast<unsigned long>(gpsWarmupFrozenSec),
               static_cast<unsigned>(mspTelem.getGpsNumSat()),
               static_cast<unsigned>(mspTelem.getGpsMaxSat()));
  }
  uiDirty = true;
}

void resetElrsBindState() {
  elrsBindState = ElrsBindState::IDLE;
  elrsBindStartMs = 0;
  elrsBindUntilMs = 0;
  elrsBannerUntilMs = 0;
  elrsLastRxSampleMs = 0;
  elrsSawRxLoss = false;
  elrsGoodLinkStreak = 0;
}

uint8_t getElrsBindSecLeft(uint32_t nowMs) {
  if (elrsBindState != ElrsBindState::BINDING || elrsBindUntilMs == 0) {
    return 0;
  }
  int32_t rem = static_cast<int32_t>(elrsBindUntilMs - nowMs);
  if (rem <= 0)
    return 0;
  return static_cast<uint8_t>((static_cast<uint32_t>(rem) + 999UL) / 1000UL);
}

void updateElrsBindMonitor(uint32_t nowMs, bool fcConnected, bool bleConnected,
                           bool bblBusy) {
  if (elrsBindState == ElrsBindState::IDLE) {
    return;
  }
  if (!fcConnected || bleConnected || bblBusy) {
    resetElrsBindState();
    uiDirty = true;
    return;
  }

  if (elrsBindState == ElrsBindState::BINDING) {
    // Watch MSP_STATUS_EX ARMING_DISABLED_RX_FAILSAFE ("RXLOSS"):
    // Once RXLOSS clears steadily after bind start, radio link is active ->
    // BOUND!
    const uint32_t sampleMs = mspTelem.getLastRxStateMs();
    if (mspTelem.hasValidRxState(nowMs) && sampleMs != elrsLastRxSampleMs) {
      elrsLastRxSampleMs = sampleMs;
      if (!mspTelem.isRxSignalActive()) {
        elrsSawRxLoss = true;
        elrsGoodLinkStreak = 0;
      } else if (elrsSawRxLoss && (nowMs - elrsBindStartMs >= 1200UL)) {
        elrsGoodLinkStreak++;
        if (elrsGoodLinkStreak >= 3) {
          elrsBindState = ElrsBindState::BOUND;
          elrsBindUntilMs = nowMs + 12000UL;
          elrsBannerUntilMs = nowMs + 2600UL;
          uiDirty = true;
          soundMgr.play(SoundEvent::ELRS_BIND_OK);
          sdMgr.logf(
              "RX", "ELRS Binding erfolgreich! RX-Signal aktiv nach %lus",
              static_cast<unsigned long>((nowMs - elrsBindStartMs) / 1000UL));
          return;
        }
      }
    }

    if (static_cast<int32_t>(nowMs - elrsBindUntilMs) >= 0) {
      elrsBindState = ElrsBindState::TIMEOUT;
      elrsBindUntilMs = nowMs + 2400UL;
      elrsBannerUntilMs = nowMs + 2200UL;
      uiDirty = true;
      soundMgr.play(SoundEvent::ELRS_BIND_TIMEOUT);
      sdMgr.logf("RX", "ELRS Bind Timeout (60s ohne RX-Signal)");
    }
    return;
  }

  // BOUND or TIMEOUT: automatically return to IDLE after display window
  if (static_cast<int32_t>(nowMs - elrsBindUntilMs) >= 0) {
    resetElrsBindState();
    uiDirty = true;
  }
}

int triggerElrsBind(bool showDisplayBanner, char *outMsg, size_t outMsgSize) {
  const auto &tr = getUiStrings(sysCfg.language);

  if (!usbHost.isConnected()) {
    if (outMsg && outMsgSize > 0)
      snprintf(outMsg, outMsgSize, "%s", tr.banElrsNoFcSub);
    if (showDisplayBanner) {
      ui.showBanner(tr.bblFcNone, tr.banElrsNoFcSub, 0xF59E0Bu);
      delay(1100);
    }
    return 409;
  }

  if (bleBridge.isClientConnected() || blackboxDl.isBusy()) {
    if (outMsg && outMsgSize > 0)
      snprintf(outMsg, outMsgSize, "%s", tr.bblDisconnectHint);
    if (showDisplayBanner) {
      ui.showBanner("ELRS BIND", tr.bblDisconnectHint, 0xF59E0Bu);
      delay(1200);
    }
    return 409;
  }

  // Drain any buffered FC telemetry before sending MSP2_BETAFLIGHT_BIND
  // (0x3000)
  uint8_t buf[128];
  size_t n = 0;
  while ((n = usbHost.read(buf, sizeof(buf), 0)) > 0) {
    mspTelem.feedFromFc(buf, n);
  }

  mspTelem.clearRxBindResult();
  mspTelem.sendRxBind(usbHost);

  const uint32_t startMs = millis();
  while (millis() - startMs < 400) {
    while ((n = usbHost.read(buf, sizeof(buf), 0)) > 0) {
      mspTelem.feedFromFc(buf, n);
    }
    if (mspTelem.getRxBindResult() != RxBindResult::PENDING) {
      break;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }

  const RxBindResult res = mspTelem.getRxBindResult();
  if (res == RxBindResult::OK) {
    const uint32_t nowMs = millis();
    elrsBindState = ElrsBindState::BINDING;
    elrsBindStartMs = nowMs;
    elrsBindUntilMs = nowMs + 60000UL;
    elrsBannerUntilMs = 0;
    elrsLastRxSampleMs = mspTelem.getLastRxStateMs();
    elrsSawRxLoss =
        !mspTelem.hasValidRxState(nowMs) || !mspTelem.isRxSignalActive();
    elrsGoodLinkStreak = 0;
    uiDirty = true;
    soundMgr.play(SoundEvent::ELRS_BIND_START);
    sdMgr.logf("RX", "ELRS Bind (MSP2_BETAFLIGHT_BIND 0x3000) -> OK "
                     "(ueberwache RXLOSS 60s)");
    if (outMsg && outMsgSize > 0) {
      snprintf(outMsg, outMsgSize, "%s - %s", tr.banElrsOkTitle,
               tr.banElrsOkSub);
    }
    if (showDisplayBanner) {
      ui.showBanner(tr.banElrsOkTitle, tr.banElrsOkSub, 0x38BDF8u);
      delay(1400);
    }
    return 200;
  }

  if (res == RxBindResult::UNSUPPORTED) {
    soundMgr.play(SoundEvent::ELRS_BIND_TIMEOUT);
    sdMgr.logf("RX", "ELRS Bind (MSP2_BETAFLIGHT_BIND 0x3000) -> ERROR (nicht "
                     "unterstuetzt)");
    if (outMsg && outMsgSize > 0) {
      snprintf(outMsg, outMsgSize, "%s (%s)", tr.banElrsErrTitle,
               tr.banElrsErrSub);
    }
    if (showDisplayBanner) {
      ui.showBanner(tr.banElrsErrTitle, tr.banElrsErrSub, 0xEF4444u);
      delay(1700);
    }
    return 422;
  }

  sdMgr.logf("RX", "ELRS Bind (MSP2_BETAFLIGHT_BIND 0x3000) -> Timeout");
  if (outMsg && outMsgSize > 0) {
    snprintf(outMsg, outMsgSize, "%s", tr.banElrsTimeoutSub);
  }
  if (showDisplayBanner) {
    ui.showBanner("ELRS BIND", tr.banElrsTimeoutSub, 0xF59E0Bu);
    delay(1300);
  }
  return 504;
}

RobotEyes::WifiIndicator getEyesWifiIndicator() {
  const AppConfig::WifiMode mode = wifiWeb.getMode();
  if (mode == AppConfig::WifiMode::HOTSPOT) {
    return RobotEyes::WifiIndicator::HOTSPOT;
  }
  if (mode == AppConfig::WifiMode::STATION) {
    return wifiWeb.isConnected() ? RobotEyes::WifiIndicator::STA_CONN
                                 : RobotEyes::WifiIndicator::STA_WAIT;
  }
  return RobotEyes::WifiIndicator::OFF;
}

UiState buildUiState(uint32_t nowMs) {
  UiState s;
  s.screen = currentScreen;

  s.fcConnected = usbHost.isConnected();
  s.fcName = usbHost.getDeviceName();
  s.fcStatus = usbHost.getStatusText();
  s.fcVid = usbHost.getVid();
  s.fcPid = usbHost.getPid();
  s.fcHasVersion = mspTelem.hasFcVersion();
  s.fcVersion = mspTelem.getFcVersion();
  s.fcHasTarget = mspTelem.hasFcTarget();
  s.fcTarget = mspTelem.getFcTarget();
  s.fcHasMcu = mspTelem.hasFcMcu();
  s.fcMcu = mspTelem.getFcMcu();

  s.gpsWarmupActive = gpsWarmupActive;
  s.gpsValid = mspTelem.hasValidGps(nowMs);
  s.gpsHasStats = mspTelem.hasGpsStats(nowMs);
  s.gpsFixType = mspTelem.getGpsFixType();
  s.gpsNumSat = mspTelem.getGpsNumSat();
  s.gpsMaxSat = mspTelem.getGpsMaxSat();
  s.gpsAltM = mspTelem.getGpsAltM();
  s.gpsHdopX100 = mspTelem.getGpsHdopX100();
  s.gpsPackets = mspTelem.getGpsPacketCount();
  s.gpsElapsedSec = getGpsElapsedSeconds(nowMs);

  s.fcTempValid = mspTelem.hasValidTemp(nowMs);
  s.fcTempC = mspTelem.getTempC();
  s.vbatValid = mspTelem.hasValidVbat(nowMs);
  s.vbatV = mspTelem.getVbatV();
  s.cellCount = mspTelem.getCellCount();
  s.cpuValid = mspTelem.hasValidCpu(nowMs);
  s.cpuLoadPct = mspTelem.getCpuLoadPct();
  s.vtxValid = mspTelem.hasValidVtx(nowMs);
  s.vtxLabel = mspTelem.getVtxLabel();
  s.vtxPitMode = mspTelem.isVtxPitMode();

  s.flashValid = mspTelem.hasValidFlash(nowMs);
  s.flashSupported = mspTelem.isFlashSupported();
  s.flashReady = mspTelem.isFlashReady();
  s.flashTotalBytes = mspTelem.getFlashTotalBytes();
  s.flashUsedBytes = mspTelem.getFlashUsedBytes();

  s.bblState = blackboxDl.getState();
  s.bblBytesDone = blackboxDl.getBytesDone();
  s.bblTotalBytes = blackboxDl.getTotalBytes();
  s.bblProgressPct = blackboxDl.getProgressPct();
  s.bblSpeedKbps = blackboxDl.getSpeedKbps();
  s.bblStatusMsg = blackboxDl.getStatusMsg();
  s.eraseUnsaved = eraseUnsaved;
  s.eraseCanSave = eraseCanSave;

  s.sdMounted = sdMgr.isMounted();
  s.sdCardType = sdMgr.getCardTypeName();
  s.sdLastError = sdMgr.getLastError();
  s.sdTotalBytes = sdMgr.getTotalBytes();
  s.sdFreeBytes = sdMgr.getFreeBytes();
  s.sdBblCount = sdMgr.getBlackboxFileCount();
  s.sdLogSize = sdMgr.getLogFileSize();

  s.bleName = bleBridge.getDeviceName();
  s.wirelessClientConnected = bleBridge.isClientConnected();
  s.bleSubscribed = bleBridge.isSubscribed();
  s.bleMtu = bleBridge.getMtu();

  s.wifiMode = wifiWeb.getMode();
  s.wifiConnected = wifiWeb.isConnected();
  s.wifiConnecting = wifiWeb.isConnecting();
  s.wifiIp = wifiWeb.getIp();
  s.wifiActiveSsid = wifiWeb.getActiveSsid();
  s.wifiSavedSsid = savedStaSsid;
  s.wifiApSsid = wifiWeb.getApSsid();
  s.wifiApPass = wifiWeb.getApPass();
  s.wifiStations = wifiWeb.getStationCount();

  s.scanResults = wifiScanList;
  s.scanCount = wifiScanCount;
  s.scanPage = wifiScanPage;
  s.kbSsid = kbTargetSsid;
  s.kbPass = kbPassBuf;

  s.rxBytes = usbHost.getRxBytes();
  s.txBytes = usbHost.getTxBytes();
  s.rxActive = (nowMs - usbHost.getLastRxMs()) < 180;
  s.txActive = (nowMs - usbHost.getLastTxMs()) < 180;

  s.otgPowerOn = otgPowerEnabled;
  s.elrsBindState = elrsBindState;
  s.elrsBindSecLeft = getElrsBindSecLeft(nowMs);
  s.elrsBannerVisible = (elrsBannerUntilMs != 0 &&
                         static_cast<int32_t>(elrsBannerUntilMs - nowMs) > 0);
  s.batteryPct = cachedBatteryPct;
  s.isCharging = cachedIsCharging;
  s.vbusMv = M5.Power.getVBUSVoltage();
  s.usbDevCount = usbHost.getUsbDeviceCount();

  s.telemCfg = telemCfg;
  s.sysCfg = sysCfg;

  s.weather = weatherMgr.getSnapshot();
  s.weatherHasLoc = weatherMgr.hasLocation();
  s.weatherLocName = weatherMgr.getLocationName();

  s.diagStatusValid = mspTelem.hasValidRxState(nowMs);
  s.diagArmFlags = mspTelem.getArmingDisableFlags();
  s.diagSensors = mspTelem.getActiveSensorsMask();
  s.diagCycleUs = mspTelem.getCycleTimeUs();
  s.diagI2cErr = mspTelem.getI2cErrors();
  s.diagModeFlags = mspTelem.getFlightModeFlags();
  s.diagPidProf = mspTelem.getPidProfile();
  s.diagRateProf = mspTelem.getRateProfile();
  s.diagCurrentA = mspTelem.getCurrentA();
  s.diagMah = mspTelem.getMahDrawn();
  s.diagRssi = mspTelem.getRssiRaw();
  s.diagRcValid = mspTelem.hasValidRc(nowMs);
  s.diagRcCount = mspTelem.getRcChannelCount();
  s.diagRcCh = mspTelem.getRcChannels();
  s.diagBoxValid = mspTelem.hasBoxIds();
  s.diagBoxCount = mspTelem.getBoxIdCount();
  s.diagBoxIds = mspTelem.getBoxIds();
  s.diagImuValid = mspTelem.hasValidImu(nowMs);
  if (s.diagImuValid) {
    const int16_t* g = mspTelem.getGyroRaw();
    s.diagGyro[0] = g[0];
    s.diagGyro[1] = g[1];
    s.diagGyro[2] = g[2];
  }
  s.diagAttValid = mspTelem.hasValidAttitude(nowMs);
  s.diagRollDeg = mspTelem.getRollDeg();
  s.diagPitchDeg = mspTelem.getPitchDeg();
  s.diagYawDeg = mspTelem.getYawDeg();
  s.diagAdvValid = mspTelem.hasAdvConfig();
  s.diagMotorProto = mspTelem.getMotorProtocol();
  s.diagPidDenom = mspTelem.getPidDenom();
  s.diagRxCfgValid = mspTelem.hasRxConfig();
  s.diagRxProto = mspTelem.getSerialRxProvider();
  s.diagSerialValid = mspTelem.hasSerialConfig();
  s.diagSerialCount = mspTelem.getSerialPortCount();
  s.diagSerialPorts = mspTelem.getSerialPorts();
  return s;
}

} // namespace

void setup() {
  auto cfg = M5.config();
  cfg.internal_imu = false;
  cfg.internal_mic = false;
  cfg.internal_spk = true; // Enable built-in 1W CoreS3 speaker (AW88298)
  cfg.output_power = false;
  M5.begin(cfg);
  DeviceClock::begin();
  // Configure AXP2101 side Power key:
  // - Reg 0x27 = 0x04: Long-Press IRQ after 1.0 s (bits 1:0=00), Hardware
  // hard-off after 6 s (bits 3:2=01)
  // - Reg 0x41 |= 0x0C: Ensure PEK short & long press IRQ flags are enabled
  // - Reg 0x49 = 0x0C + M5.update(): Clear any latched power-on press from
  // booting
  M5.Power.Axp2101.writeRegister8(0x27, 0x04);
  M5.Power.Axp2101.bitOn(0x41, 0x0C);
  M5.Power.Axp2101.writeRegister8(0x49, 0x0C);
  M5.update();

  loadPreferences();
  cachedBatteryPct = M5.Power.getBatteryLevel();
  cachedIsCharging =
      (M5.Power.isCharging() == m5::Power_Class::is_charging_t::is_charging) ||
      (M5.Power.getVBUSVoltage() > 4300);
  lowBatDimActive =
      (!cachedIsCharging && cachedBatteryPct >= 0 && cachedBatteryPct <= 5);

  ui.begin(sysCfg.bootAnimEnabled ? 0 : getEffectiveBrightness(), sysCfg.flipDisplay);
  ui.applyEyeSettings(sysCfg);
  soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                         sysCfg.soundBuddy, sysCfg.soundTouch);
  soundMgr.init();
  soundMgr.play((!cachedIsCharging && cachedBatteryPct >= 0 && cachedBatteryPct <= 20)
                    ? SoundEvent::BOOT_LOW_BAT
                    : SoundEvent::BOOT_NORMAL);
  if (sysCfg.bootAnimEnabled) {
    // Expressive battery-aware boot wink animation right on power-on!
    ui.playBootWink(cachedBatteryPct, cachedIsCharging, getEffectiveBrightness());
  }

  sdMgr.begin(sysCfg.sdDebugLog);
  sdMgr.logf("SYS", "Boot v%s | Lang=%s | WiFi=%u | Bat=%ld%% | SD=%s",
             AppConfig::FW_VERSION, getLangCode(sysCfg.language),
             static_cast<unsigned>(sysCfg.wifiMode),
             static_cast<long>(cachedBatteryPct),
             sdMgr.isMounted() ? sdMgr.getCardTypeName() : "NONE");

  applyOtgPower(otgPowerEnabled);
  delay(100);

  usbHost.setLogger(&sdMgr);
  usbHost.begin();

  // Betaflight bridge always runs over BLE (Nordic UART Service)
  bleBridge.begin(&usbHost, &mspTelem, &sdMgr);
  bleBridge.setWifiConcurrentHint(sysCfg.wifiMode != AppConfig::WifiMode::OFF &&
                                  !sysCfg.pauseWifiOnBle);

  // Optional Wi-Fi Web Interaction Menu (Hotspot or Existing Wi-Fi Network)
  WifiWebCallbacks webCb;
  webCb.getBatteryPct = []() { return cachedBatteryPct; };
  webCb.isCharging = []() { return cachedIsCharging; };
  webCb.getOtgPower = []() { return otgPowerEnabled; };
  webCb.setOtgPower = [](bool enable) {
    bool ok = applyOtgPower(enable);
    uiDirty = true;
    return ok;
  };
  webCb.getTelemSettings = []() { return telemCfg; };
  webCb.setTelemSettings = [](const AppConfig::TelemetrySettings &c) {
    telemCfg = c;
    savePreferences();
    uiDirty = true;
  };
  webCb.getSysSettings = []() { return sysCfg; };
  webCb.setSysSettings = [](const AppConfig::SystemSettings &c) {
    const bool rotChanged = (sysCfg.flipDisplay != c.flipDisplay);
    sysCfg.language = c.language;
    sysCfg.eyesIdleSec = c.eyesIdleSec;
    sysCfg.eyeStyle = c.eyeStyle;
    sysCfg.eyeColor = c.eyeColor;
    sysCfg.eyeSpeed = c.eyeSpeed;
    sysCfg.emoteDurSec = c.emoteDurSec;
    sysCfg.idleBatMode = c.idleBatMode;
    sysCfg.showWifiIcon = c.showWifiIcon;
    sysCfg.weatherEyes = c.weatherEyes;
    sysCfg.batMoodEnabled = c.batMoodEnabled;
    sysCfg.bootAnimEnabled = c.bootAnimEnabled;
    sysCfg.flipDisplay = c.flipDisplay;
    sysCfg.otgAutoOff = c.otgAutoOff;
    sysCfg.pauseWifiOnBle = c.pauseWifiOnBle;
    sysCfg.gpsTargetSats = c.gpsTargetSats;
    sysCfg.sleepTimeoutMin = c.sleepTimeoutMin;
    sysCfg.brightness = c.brightness;
    sysCfg.sdDebugLog = c.sdDebugLog;
    sysCfg.soundVolume = c.soundVolume;
    sysCfg.soundSignals = c.soundSignals;
    sysCfg.soundBuddy = c.soundBuddy;
    sysCfg.soundTouch = c.soundTouch;
    soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                           sysCfg.soundBuddy, sysCfg.soundTouch);
    sdMgr.setDebugLogEnabled(sysCfg.sdDebugLog);
    bleBridge.setWifiConcurrentHint(wifiWeb.isActive() &&
                                    !sysCfg.pauseWifiOnBle);
    ui.applyEyeSettings(sysCfg);
    if (rotChanged) {
      ui.setRotationFlipped(sysCfg.flipDisplay);
    }
    ui.setBrightness(getEffectiveBrightness());
    savePreferences();
    uiDirty = true;
  };
  webCb.startBlackboxDownload = [](bool eraseAfter) {
    if (usbHost.isConnected() && !bleBridge.isClientConnected() &&
        sdMgr.isMounted() && mspTelem.isFlashSupported() &&
        mspTelem.getFlashUsedBytes() > 0) {
      currentScreen = UiScreen::BLACKBOX;
      uiDirty = true;
      return blackboxDl.startDownload(usbHost, sdMgr,
                                      mspTelem.getFlashUsedBytes(),
                                      mspTelem.getQuadName(), eraseAfter);
    }
    return false;
  };
  webCb.cancelBlackbox = []() {
    blackboxDl.cancel(&sdMgr);
    uiDirty = true;
  };
  webCb.isBlackboxUnsaved = []() {
    const uint32_t used = mspTelem.getFlashUsedBytes();
    return used > 0 && !blackboxDl.isBackedUp(sdMgr, used);
  };
  webCb.startBlackboxErase = []() {
    if (usbHost.isConnected() && !bleBridge.isClientConnected() &&
        mspTelem.isFlashSupported()) {
      currentScreen = UiScreen::BLACKBOX;
      uiDirty = true;
      return blackboxDl.startErase(usbHost, sdMgr);
    }
    return false;
  };
  webCb.toggleGpsWarmup = []() { toggleGpsWarmupState(millis()); };
  webCb.isGpsWarmupActive = []() { return gpsWarmupActive; };
  webCb.getGpsElapsedSec = []() -> uint32_t {
    return getGpsElapsedSeconds(millis());
  };
  webCb.triggerRxBind = [](char *outMsg, size_t outSize) -> int {
    return triggerElrsBind(false, outMsg, outSize);
  };
  webCb.getRxBindState = []() -> uint8_t {
    return static_cast<uint8_t>(elrsBindState);
  };
  webCb.getRxBindSecLeft = []() -> uint8_t {
    return getElrsBindSecLeft(millis());
  };
  webCb.applyWifiConfig = [](AppConfig::WifiMode mode, const char *ssid,
                             const char *pass) {
    applyWifiSetting(mode, ssid, pass);
  };
  webCb.setHotspotConfig = [](const char *apSsid, const char *apPass) -> bool {
    const char *newSsid = (apSsid && apSsid[0]) ? apSsid : AppConfig::WIFI_AP_SSID;
    const char *newPass = (apPass && strlen(apPass) >= 8) ? apPass : savedApPass;
    if (apPass && apPass[0] && strlen(apPass) < 8) {
      return false;
    }
    snprintf(savedApSsid, sizeof(savedApSsid), "%s", newSsid);
    snprintf(savedApPass, sizeof(savedApPass), "%s",
             (newPass && strlen(newPass) >= 8) ? newPass : AppConfig::WIFI_AP_PASSWORD);
    wifiWeb.setHotspotCredentials(savedApSsid, savedApPass);
    savePreferences();
    sdMgr.logf("WIFI", "Hotspot config updated: SSID='%s'", savedApSsid);
    if (sysCfg.wifiMode == AppConfig::WifiMode::HOTSPOT) {
      wifiWeb.applyMode(AppConfig::WifiMode::HOTSPOT, nullptr, nullptr);
    }
    uiDirty = true;
    return true;
  };
  webCb.getSavedStaSsid = []() -> const char * { return savedStaSsid; };
  webCb.showBanner = [](const char *title, const char *subtitle, uint32_t col) {
    ui.showBanner(title, subtitle, col);
  };
  webCb.renderOtaEyes = [](uint32_t bytesWritten, int8_t pct, bool done,
                           bool err, const char *sub) {
    ui.renderOtaEyes(bytesWritten, pct, done, err, sub);
  };
  webCb.requestUiRefresh = []() { uiDirty = true; };
  webCb.requestShutdown = []() {
    if (!blackboxDl.isBusy() && !wifiWeb.isOtaInProgress()) {
      shutdownRequestedAtMs = millis() + 260UL;
      return true;
    }
    return false;
  };
  webCb.triggerEmote = [](uint8_t emoteId) {
    const uint32_t now = millis();
    if (emoteId == 0) {
      ui.clearEmote();
      if (emoteForcedEyes && eyesModeActive) {
        emoteForcedEyes = false;
        eyesModeActive = false;
        currentScreen = screenBeforeEyes;
        lastActivityMs = now;
        uiDirty = true;
      }
      return;
    }
    if (emoteId >= RobotEyes::EMOTE_COUNT)
      return;
    const uint32_t durMs = static_cast<uint32_t>(sysCfg.emoteDurSec) * 1000UL;
    ui.triggerEmote(static_cast<RobotEyes::Emote>(emoteId), now, durMs);
    soundMgr.playEmote(emoteId);
    if (!blackboxDl.isBusy() && !wifiWeb.isOtaInProgress()) {
      if (sleepState != PowerSleepState::AWAKE) {
        setCpuFrequencyMhz(240);
        bleBridge.setLowPowerMode(false);
        sleepState = PowerSleepState::AWAKE;
        ui.setBrightness(getEffectiveBrightness());
      }
      if (!eyesModeActive) {
        screenBeforeEyes = currentScreen;
        eyesModeActive = true;
        emoteForcedEyes = true;
        ui.resetEyes(now);
      }
      ui.renderEyes(now, cachedBatteryPct, cachedIsCharging, false,
                    getEyesWifiIndicator());
      lastUiRefreshMs = now;
    }
  };
  webCb.getActiveEmote = []() -> uint8_t {
    return static_cast<uint8_t>(ui.getActiveEmote(millis()));
  };
  webCb.setWeatherLocation = [](const char *name, float lat, float lon) {
    weatherMgr.setLocation(name, lat, lon);
    savePreferences();
    sdMgr.logf("WX", "Standort gesetzt: %s (%.4f, %.4f)",
               weatherMgr.getLocationName(), lat, lon);
    uiDirty = true;
  };
  webCb.useQuadGpsForWeather = [](char *outMsg, size_t outSize) -> int {
    const uint32_t now = millis();
    if (!usbHost.isConnected() || !mspTelem.hasValidGps(now) ||
        mspTelem.getGpsFixType() < 1 || mspTelem.getGpsNumSat() < 4) {
      if (outMsg && outSize > 0) {
        snprintf(outMsg, outSize, "Kein aktiver 3D-GPS-Fix vom Quad");
      }
      return 409;
    }
    const float lat = static_cast<float>(mspTelem.getGpsLatE7()) / 10000000.0f;
    const float lon = static_cast<float>(mspTelem.getGpsLonE7()) / 10000000.0f;
    weatherMgr.setLocation("Quad GPS", lat, lon);
    savePreferences();
    sdMgr.logf("WX", "Standort aus Quad-GPS: %.4f, %.4f", lat, lon);
    uiDirty = true;
    if (outMsg && outSize > 0) {
      snprintf(outMsg, outSize, "Quad-GPS übernommen (%.4f, %.4f)", lat, lon);
    }
    return 200;
  };
  webCb.getDevicePerf = []() -> DevicePerfSnapshot {
    DevicePerfSnapshot s;
    s.cpuLoadPct = cachedCpuLoadPct;
    s.maxLoopMs = cachedMaxLoopMs;
    s.loopHz = cachedLoopHz;
    s.vbatMv = cachedVbatMv;
    s.vbusMv = cachedVbusMv;
    return s;
  };
  webCb.playAudioPreview = [](uint8_t kind) {
    soundMgr.playPreview(kind);
  };
  webCb.playAudioSignal = [](uint8_t sig) {
    if (sig == 1) soundMgr.play(SoundEvent::ACC_CAL_OK);
    else if (sig == 2) soundMgr.play(SoundEvent::OTA_OK);
    else if (sig == 3) soundMgr.play(SoundEvent::OTA_ERROR);
    else if (sig == 4) soundMgr.play(SoundEvent::OTG_BLOCKED);
  };
  webCb.playProfilePips = [](uint8_t profNum) {
    soundMgr.playProfilePips(profNum);
  };

  wifiWeb.init(&usbHost, &bleBridge, &mspTelem, &sdMgr, &blackboxDl, &weatherMgr,
               webCb);
  wifiWeb.setHotspotCredentials(savedApSsid, savedApPass);
  if (sysCfg.wifiMode != AppConfig::WifiMode::OFF) {
    wifiWeb.applyMode(sysCfg.wifiMode, savedStaSsid, savedStaPass);
  }
  resetWirelessChargeBaseline();
  pollPowerState();
  bootCompleted = true;

  sdMgr.flushLogs();

  const uint32_t now = millis();
  ui.render(buildUiState(now));
  lastUiRefreshMs = now;
  lastTouchPollMs = now;
  lastActivityMs = now;
  lastBatPollMs = now;
  eyesModeActive = false;
}

void loop() {
  const uint32_t loopStartMs = millis();
  const uint32_t loopStartUs = micros();
  const bool bblBusy = blackboxDl.isBusy();

  // 1. High-priority USB <-> BLE forwarding or USB <-> SD Blackbox transfer
  bool trafficBusy = bleBridge.poll(bblBusy);

  if (bblBusy) {
    blackboxDl.poll(usbHost, sdMgr, mspTelem);
    trafficBusy = true;
  }

  // 2. Optional Wi-Fi Web Interaction Menu (runs smoothly alongside BLE)
  wifiWeb.poll();

  if (wifiWeb.isOtaInProgress()) {
    vTaskDelay(1);
    return;
  }

  const uint32_t nowMs = millis();
  const bool fcConnected = usbHost.isConnected();
  const bool bleConnected = bleBridge.isClientConnected();

  // Periodic background Open-Meteo weather fetch (only when STA Wi-Fi has internet & idle)
  const bool staInternet = (wifiWeb.getMode() == AppConfig::WifiMode::STATION &&
                            wifiWeb.isConnected());
  weatherMgr.poll(nowMs, staInternet, bleConnected || bblBusy);
  ui.setWeatherEffect(weatherMgr.getSnapshot().effect);
  time_t weatherTime;
  if (weatherMgr.takeLocalTime(&weatherTime)) {
    DeviceClock::setLocal(weatherTime);
  }

  if (!prevFcConnected && fcConnected) {
    resetWirelessChargeBaseline();
    gpsFixAnnounced = false;
    gpsTargetAnnounced = false;
    if (gpsWarmupActive) {
      gpsWarmupStartMs = nowMs;
    }
    soundMgr.play(SoundEvent::FC_CONNECT);
    sdMgr.logf("USB", "FC connected: %s (VID:%04X PID:%04X)",
               usbHost.getDeviceName(), usbHost.getVid(), usbHost.getPid());
  }
  if (prevFcConnected && !fcConnected) {
    resetWirelessChargeBaseline(12000UL);
    resetElrsBindState();
    gpsFixAnnounced = false;
    gpsTargetAnnounced = false;
    if (sysCfg.otgAutoOff && otgPowerEnabled) {
      applyOtgPower(false);
    }
    soundMgr.play(SoundEvent::FC_DISCONNECT);
    sdMgr.logf("USB", "FC disconnected");
    usbHost.resetCounters();
    mspTelem.reset();
    blackboxDl.forgetBackup();
  }
  if (prevBleConnected && !bleConnected) {
    sdMgr.logf("DIAG",
               "BLE-End VBUS=%dmV VBAT=%dmV OTG=%d Heap=%u(min=%u) maxLoop=%lums usbDrop=%luB usbErr=%lu bleDropN=%lu bleDropW=%luB",
               static_cast<int>(M5.Power.getVBUSVoltage()),
               static_cast<int>(M5.Power.getBatteryVoltage()),
               otgPowerEnabled ? 1 : 0,
               static_cast<unsigned>(ESP.getFreeHeap()),
               static_cast<unsigned>(ESP.getMinFreeHeap()),
               static_cast<unsigned long>(bleMaxLoopMs),
               static_cast<unsigned long>(usbHost.getRxDropBytes()),
               static_cast<unsigned long>(usbHost.getUsbErrorCount()),
               static_cast<unsigned long>(bleBridge.getNotifyDrops()),
               static_cast<unsigned long>(bleBridge.getWriteDrops()));
    usbHost.resetCounters();
    sdMgr.flushLogs(false);

    if (wifiPausedForBle) {
      wifiPausedForBle = false;
      if (sysCfg.wifiMode != AppConfig::WifiMode::OFF) {
        sdMgr.logf("WIFI", "Wi-Fi nach BLE-Session wieder aktiv (mode=%u)",
                   static_cast<unsigned>(sysCfg.wifiMode));
        wifiWeb.applyMode(sysCfg.wifiMode, savedStaSsid, savedStaPass);
        uiDirty = true;
      }
    }
  }
  if (!prevBleConnected && bleConnected) {
    usbHost.resetCounters();
    bleMaxLoopMs = 0;
    lastBleHeartbeatMs = nowMs;
    soundMgr.play(SoundEvent::BLE_CONNECT);
    sdMgr.logf("DIAG",
               "BLE-Start VBUS=%dmV VBAT=%dmV OTG=%d Heap=%u(min=%u,blk=%u) WiFi=%u pauseWifi=%d",
               static_cast<int>(M5.Power.getVBUSVoltage()),
               static_cast<int>(M5.Power.getBatteryVoltage()),
               otgPowerEnabled ? 1 : 0,
               static_cast<unsigned>(ESP.getFreeHeap()),
               static_cast<unsigned>(ESP.getMinFreeHeap()),
               static_cast<unsigned>(ESP.getMaxAllocHeap()),
               static_cast<unsigned>(wifiWeb.getMode()),
               sysCfg.pauseWifiOnBle ? 1 : 0);

    if (sysCfg.pauseWifiOnBle && wifiWeb.isActive()) {
      wifiPausedForBle = true;
      wifiWeb.applyMode(AppConfig::WifiMode::OFF, nullptr, nullptr);
      sdMgr.logf("WIFI", "Wi-Fi fuer BLE-Session pausiert");
      uiDirty = true;
    }
  }
  prevFcConnected = fcConnected;
  prevBleConnected = bleConnected;

  // Periodic lightweight diagnostic heartbeat during active BLE session (every 20s)
  if (bleConnected && (nowMs - lastBleHeartbeatMs >= 20000UL)) {
    lastBleHeartbeatMs = nowMs;
    sdMgr.logf("DIAG",
               "BLE-HB VBUS=%dmV VBAT=%dmV Heap=%u RSSI=%d MTU=%u RX=%luB TX=%luB maxLoop=%lums WiFi=%u",
               static_cast<int>(M5.Power.getVBUSVoltage()),
               static_cast<int>(M5.Power.getBatteryVoltage()),
               static_cast<unsigned>(ESP.getFreeHeap()),
               static_cast<int>(bleBridge.getRssi()),
               static_cast<unsigned>(bleBridge.getMtu()),
               static_cast<unsigned long>(usbHost.getRxBytes()),
               static_cast<unsigned long>(usbHost.getTxBytes()),
               static_cast<unsigned long>(bleMaxLoopMs),
               static_cast<unsigned>(wifiWeb.getMode()));
  }

  const bool onDiagScreen =
      (currentScreen == UiScreen::DIAG_MENU ||
       currentScreen == UiScreen::DIAG_PREFLIGHT ||
       currentScreen == UiScreen::DIAG_RC ||
       currentScreen == UiScreen::DIAG_IMU ||
       currentScreen == UiScreen::DIAG_ACC_CAL ||
       currentScreen == UiScreen::DIAG_PROFILES ||
       currentScreen == UiScreen::DIAG_UART);

  if (fcConnected && !bleConnected && !blackboxDl.isBusy()) {
    const bool onGpsScreen = (currentScreen == UiScreen::GPS_WARMUP);
    const bool webGpsView = wifiWeb.isGpsViewActive(nowMs);
    const bool webDiagView = wifiWeb.isDiagViewActive(nowMs);
    const bool pollGps = gpsWarmupActive || onGpsScreen || webGpsView;
    const bool gpsFocus = onGpsScreen || webGpsView;
    const bool bindFocus = (elrsBindState == ElrsBindState::BINDING);
    mspTelem.pollIdle(
        usbHost, nowMs,
        currentScreen == UiScreen::BLACKBOX || wifiWeb.isConnected(), pollGps,
        gpsFocus, bindFocus, webGpsView || gpsWarmupActive,
        webDiagView || onDiagScreen);
  }

  updateElrsBindMonitor(nowMs, fcConnected, bleConnected, bblBusy);

  // Report Acc calibration only once the FC has answered (or timed out)
  const auto accCalResult = mspTelem.pollAccCalResult(nowMs);
  if (accCalResult != MspTelemetry::AccCalState::NONE) {
    const bool accOk = (accCalResult == MspTelemetry::AccCalState::ACKED);
    soundMgr.play(accOk ? SoundEvent::ACC_CAL_OK : SoundEvent::BBL_ERROR);
    sdMgr.logf("DIAG", "Acc-Kalibrierung: %s",
               accOk ? "vom FC bestaetigt" : "keine Bestaetigung vom FC");
    if (accCalFromTouch && currentScreen == UiScreen::DIAG_ACC_CAL) {
      const auto &tr = getUiStrings(sysCfg.language);
      ui.showBanner(tr.diagT4, accOk ? tr.diagCalSent : tr.diagCalFail,
                    accOk ? 0x38BDF8u : 0xEF4444u);
      delay(1500);
      uiDirty = true;
    }
    accCalFromTouch = false;
  }

  // Audio alerts for GPS 3D-Fix, GPS target satellite count & Blackbox completion
  if (fcConnected && (gpsWarmupActive || currentScreen == UiScreen::GPS_WARMUP) &&
      mspTelem.hasValidGps(nowMs)) {
    const uint8_t fix = mspTelem.getGpsFixType();
    const uint8_t sats = mspTelem.getGpsNumSat();
    if (fix >= 1 && !gpsFixAnnounced) {
      gpsFixAnnounced = true;
      soundMgr.play(SoundEvent::GPS_FIX);
    }
    if (fix >= 1 && sats >= sysCfg.gpsTargetSats && !gpsTargetAnnounced) {
      gpsTargetAnnounced = true;
      soundMgr.play(SoundEvent::GPS_TARGET);
    }
  }

  const BlackboxState curBblState = blackboxDl.getState();
  if (curBblState != prevBblState) {
    if (curBblState == BlackboxState::DONE) {
      bool eraseStarted = false;
      if (blackboxDl.takeEraseAfterDownload()) {
        // "Save & erase": only erase once the complete file is verified on SD
        if (fcConnected && !bleConnected &&
            blackboxDl.isBackedUp(sdMgr, blackboxDl.getTotalBytes())) {
          eraseStarted = blackboxDl.startErase(usbHost, sdMgr);
        }
        if (!eraseStarted) {
          sdMgr.logf("BBL", "Gesichert, aber FC Dataflash nicht geleert");
        }
        uiDirty = true;
      }
      if (!eraseStarted) {
        soundMgr.play(SoundEvent::BBL_DONE);
      }
    } else if (curBblState == BlackboxState::ERROR) {
      soundMgr.play(SoundEvent::BBL_ERROR);
    }
    prevBblState = blackboxDl.getState();
  }

  if (!blackboxDl.isBusy() && sleepState == PowerSleepState::AWAKE) {
    sdMgr.flushLogs(bleConnected);
  }

  const uint32_t batPollMs =
      (sleepState != PowerSleepState::AWAKE) ? 5000UL : 2000UL;
  if (nowMs - lastBatPollMs >= batPollMs) {
    lastBatPollMs = nowMs;
    pollPowerState();
  }

  // Check delayed Web-UI shutdown request
  if (shutdownRequestedAtMs != 0 &&
      static_cast<int32_t>(nowMs - shutdownRequestedAtMs) >= 0) {
    shutdownRequestedAtMs = 0;
    performCleanShutdown();
  }

  // Auto-return to previous UI screen once a Web-UI triggered emote finishes
  const bool emoteActive = ui.isEmoteActive(nowMs);
  if (emoteForcedEyes && !emoteActive) {
    emoteForcedEyes = false;
    if (eyesModeActive) {
      eyesModeActive = false;
      currentScreen = screenBeforeEyes;
      lastActivityMs = nowMs;
      uiDirty = true;
    }
  }

  // Idle Robot Eyes + Power-Saving Snooze Mode
  // - FC, BLE client, Blackbox transfer, or active GPS Warm-Up block BOTH idle
  // eyes and snooze.
  //   (Exception: an active Web-UI emote may display for 6 s as long as no
  //   Blackbox transfer is busy.)
  // - Active Wi-Fi (Hotspot or Station) blocks snooze (keeps Web-UI
  // responsive),
  //   and uses the user's configured eyesIdleSec timeout with animated
  //   color-coded Wi-Fi arcs above the eyes.
  const bool wifiActive = (wifiWeb.getMode() != AppConfig::WifiMode::OFF);
  const bool idleBlocked =
      bblBusy ||
      (!emoteActive && (fcConnected || bleConnected || gpsWarmupActive));
  const bool sleepBlocked = idleBlocked || wifiActive || emoteActive;
  const bool screenAllowsIdle =
      (currentScreen == UiScreen::DASHBOARD ||
       currentScreen == UiScreen::MENU ||
       (wifiActive && currentScreen == UiScreen::WIFI_CFG));

  if (idleBlocked) {
    lastActivityMs = nowMs;
    if (emoteActive) {
      ui.clearEmote();
      emoteForcedEyes = false;
    }
    if (sleepState != PowerSleepState::AWAKE || eyesModeActive) {
      exitSleepMode(nowMs, true);
    }
  } else {
    if (sleepBlocked && sleepState != PowerSleepState::AWAKE) {
      exitSleepMode(nowMs, false);
    }

    const uint32_t idleMs = nowMs - lastActivityMs;

    // Snooze Mode (default 3 min, never when Wi-Fi is active) -> 80 MHz, dim,
    // OTG off, BLE low-power
    if (!sleepBlocked && sysCfg.sleepTimeoutMin > 0 &&
        sleepState == PowerSleepState::AWAKE) {
      const uint32_t snoozeAfterMs =
          static_cast<uint32_t>(sysCfg.sleepTimeoutMin) * 60000UL;
      if (idleMs >= snoozeAfterMs) {
        enterSnoozeMode(nowMs);
      }
    }

    // Normal Awake Idle Eyes (always respects user eyesIdleSec setting, incl.
    // when Wi-Fi is active)
    const uint32_t eyesAfterMs =
        static_cast<uint32_t>(sysCfg.eyesIdleSec) * 1000UL;
    if (sleepState == PowerSleepState::AWAKE && sysCfg.eyesIdleSec > 0 &&
        !eyesModeActive && screenAllowsIdle && idleMs >= eyesAfterMs) {
      screenBeforeEyes = currentScreen;
      eyesModeActive = true;
      ui.resetEyes(nowMs);
      ui.renderEyes(nowMs, cachedBatteryPct, cachedIsCharging, false,
                    getEyesWifiIndicator());
      lastUiRefreshMs = nowMs;
    }
  }

  // 3. Touch polling (slowed during sleep to save CPU/I2C power while staying
  // instant-wake)
  const uint32_t touchPollMs = (sleepState == PowerSleepState::SNOOZE)
                                   ? 80UL
                                   : (trafficBusy ? 50UL : 20UL);
  if (nowMs - lastTouchPollMs >= touchPollMs) {
    lastTouchPollMs = nowMs;
    M5.update();

    // Side Power button (~1 s hold): M5.update() polls AXP2101 PEK into
    // M5.BtnPWR
    if (!bblBusy && !wifiWeb.isOtaInProgress() && M5.BtnPWR.wasHold()) {
      performCleanShutdown();
    }

    if (eyesModeActive || sleepState != PowerSleepState::AWAKE) {
      if (ui.wasScreenTapped()) {
        ui.clearEmote();
        emoteForcedEyes = false;
        lastActivityMs = nowMs;
        touchIgnoreUntilMs = nowMs + 350UL;
        exitSleepMode(nowMs, true);
      }
    } else if (static_cast<int32_t>(nowMs - touchIgnoreUntilMs) >= 0) {
      UiState snap = buildUiState(nowMs);
      UiAction action = ui.handleTouch(snap);
      if (action != UiAction::NONE) {
        if (action != UiAction::PLAY_SOUND_TEST &&
            action != UiAction::CYCLE_SYS_VOLUME &&
            action != UiAction::DIAG_SELECT_PID &&
            action != UiAction::DIAG_SELECT_RATE &&
            action != UiAction::DIAG_CAL_ACC) {
          soundMgr.play(SoundEvent::TOUCH_CLICK);
        }
        lastActivityMs = nowMs;
        bool needsRedraw = true;
        const auto &tr = getUiStrings(sysCfg.language);

        switch (action) {
        case UiAction::OPEN_MENU:
          currentScreen = UiScreen::MENU;
          break;

        case UiAction::OPEN_DASHBOARD:
          currentScreen = UiScreen::DASHBOARD;
          break;

        case UiAction::OPEN_BLACKBOX:
          currentScreen = UiScreen::BLACKBOX;
          blackboxDl.clearResult();
          if (sdMgr.isMounted()) {
            sdMgr.refreshStats();
          }
          if (fcConnected && !bleConnected) {
            mspTelem.requestFlashSummary(usbHost);
          }
          break;

        case UiAction::OPEN_GPS_WARMUP:
          gpsReturnScreen = (currentScreen == UiScreen::DASHBOARD)
                                ? UiScreen::DASHBOARD
                                : UiScreen::MENU;
          currentScreen = UiScreen::GPS_WARMUP;
          break;

        case UiAction::GPS_TOGGLE_WARMUP:
          toggleGpsWarmupState(nowMs);
          break;

        case UiAction::OPEN_WEATHER:
          currentScreen = UiScreen::WEATHER;
          if (staInternet && weatherMgr.hasLocation() &&
              !weatherMgr.getSnapshot().valid) {
            weatherMgr.requestRefresh();
          }
          break;

        case UiAction::WEATHER_REFRESH:
          if (staInternet && weatherMgr.hasLocation()) {
            weatherMgr.requestRefresh();
          }
          break;

        case UiAction::OPEN_DIAG_MENU:
          currentScreen = UiScreen::DIAG_MENU;
          break;

        case UiAction::OPEN_DIAG_PREFLIGHT:
          currentScreen = UiScreen::DIAG_PREFLIGHT;
          break;

        case UiAction::OPEN_DIAG_RC:
          currentScreen = UiScreen::DIAG_RC;
          break;

        case UiAction::OPEN_DIAG_IMU:
          currentScreen = UiScreen::DIAG_IMU;
          break;

        case UiAction::OPEN_DIAG_ACC_CAL:
          currentScreen = UiScreen::DIAG_ACC_CAL;
          break;

        case UiAction::OPEN_DIAG_PROFILES:
          currentScreen = UiScreen::DIAG_PROFILES;
          break;

        case UiAction::OPEN_DIAG_UART:
          currentScreen = UiScreen::DIAG_UART;
          if (fcConnected && !bleConnected) {
            mspTelem.requestDiagStaticInfo(usbHost);
          }
          break;

        case UiAction::DIAG_CAL_ACC:
          if (fcConnected && !bleConnected) {
            accCalFromTouch = true;
            mspTelem.sendAccCalibration(usbHost);
            sdMgr.logf("DIAG", "Acc-Kalibrierung vom Touchscreen gestartet");
          }
          break;

        case UiAction::DIAG_SELECT_PID:
          if (fcConnected && !bleConnected) {
            int p = ui.getSelectedProfileIndex();
            if (p >= 0 && p <= 2) {
              mspTelem.sendSelectPidProfile(usbHost, static_cast<uint8_t>(p));
              soundMgr.playProfilePips(static_cast<uint8_t>(p + 1));
              sdMgr.logf("DIAG", "PID-Profil -> %d (Touchscreen)", p + 1);
            }
          }
          break;

        case UiAction::DIAG_SELECT_RATE:
          if (fcConnected && !bleConnected) {
            int r = ui.getSelectedProfileIndex();
            if (r >= 0 && r <= 3) {
              mspTelem.sendSelectRateProfile(usbHost, static_cast<uint8_t>(r));
              soundMgr.playProfilePips(static_cast<uint8_t>(r + 1));
              sdMgr.logf("DIAG", "Rate-Profil -> %d (Touchscreen)", r + 1);
            }
          }
          break;

        case UiAction::OPEN_SD_CARD:
          currentScreen = UiScreen::SD_CARD;
          if (sdMgr.isMounted()) {
            sdMgr.flushLogs();
            sdMgr.refreshStats();
          }
          break;

        case UiAction::OPEN_TELEMETRY_CFG:
          telemReturnScreen = (currentScreen == UiScreen::DASHBOARD)
                                  ? UiScreen::DASHBOARD
                                  : UiScreen::SYSTEM_CFG;
          currentScreen = UiScreen::TELEMETRY_CFG;
          break;

        case UiAction::OPEN_SYSTEM_CFG:
          currentScreen = UiScreen::SYSTEM_CFG;
          break;

        case UiAction::OPEN_DISPLAY_IDLE_CFG:
          currentScreen = UiScreen::DISPLAY_IDLE_CFG;
          break;

        case UiAction::OPEN_AUDIO_CFG:
          currentScreen = UiScreen::AUDIO_CFG;
          break;

        case UiAction::OPEN_WIFI_CFG:
          currentScreen = UiScreen::WIFI_CFG;
          break;

        case UiAction::GO_BACK:
          if (currentScreen == UiScreen::CONFIRM_FORMAT) {
            currentScreen = UiScreen::SD_CARD;
          } else if (currentScreen == UiScreen::CONFIRM_ERASE) {
            currentScreen = UiScreen::BLACKBOX;
          } else if (currentScreen == UiScreen::WIFI_KEYBOARD) {
            currentScreen = UiScreen::WIFI_SCAN;
          } else if (currentScreen == UiScreen::WIFI_SCAN) {
            currentScreen = UiScreen::WIFI_CFG;
          } else if (currentScreen == UiScreen::WIFI_CFG) {
            currentScreen = UiScreen::MENU;
          } else if (currentScreen == UiScreen::DISPLAY_IDLE_CFG ||
                     currentScreen == UiScreen::AUDIO_CFG ||
                     currentScreen == UiScreen::SD_CARD) {
            currentScreen = UiScreen::SYSTEM_CFG;
          } else if (currentScreen == UiScreen::TELEMETRY_CFG) {
            currentScreen = telemReturnScreen;
          } else if (currentScreen == UiScreen::DIAG_PREFLIGHT ||
                     currentScreen == UiScreen::DIAG_RC ||
                     currentScreen == UiScreen::DIAG_IMU ||
                     currentScreen == UiScreen::DIAG_ACC_CAL ||
                     currentScreen == UiScreen::DIAG_PROFILES ||
                     currentScreen == UiScreen::DIAG_UART) {
            currentScreen = UiScreen::DIAG_MENU;
          } else if (currentScreen == UiScreen::DIAG_MENU) {
            currentScreen = UiScreen::DASHBOARD;
          } else if (currentScreen == UiScreen::GPS_WARMUP) {
            currentScreen = gpsReturnScreen;
          } else if (currentScreen == UiScreen::MENU) {
            currentScreen = UiScreen::DASHBOARD;
          } else {
            currentScreen = UiScreen::MENU;
          }
          break;

        case UiAction::TRIGGER_ELRS_BIND:
          triggerElrsBind(true, nullptr, 0);
          break;

        case UiAction::TOGGLE_OTG_POWER:
          if (!applyOtgPower(!otgPowerEnabled)) {
            soundMgr.play(SoundEvent::OTG_BLOCKED);
            ui.showBanner(tr.banExt5vTitle, tr.banExt5vSub, 0xF59E0Bu);
            delay(1100);
          }
          break;

        // Telemetry settings
        case UiAction::TOGGLE_TELEM_TEMP:
          telemCfg.showFcTemp = !telemCfg.showFcTemp;
          savePreferences();
          break;
        case UiAction::TOGGLE_TELEM_VBAT:
          telemCfg.showVbat = !telemCfg.showVbat;
          savePreferences();
          break;
        case UiAction::TOGGLE_TELEM_CPU:
          telemCfg.showCpuLoad = !telemCfg.showCpuLoad;
          savePreferences();
          break;
        case UiAction::TOGGLE_TELEM_VTX:
          telemCfg.showVtxInfo = !telemCfg.showVtxInfo;
          savePreferences();
          break;
        case UiAction::TOGGLE_TELEM_TRAFFIC:
          telemCfg.showTraffic = !telemCfg.showTraffic;
          savePreferences();
          break;

        // System settings
        case UiAction::CYCLE_SYS_LANGUAGE: {
          uint8_t next = (static_cast<uint8_t>(sysCfg.language) + 1) % 4;
          sysCfg.language = static_cast<AppConfig::Language>(next);
          savePreferences();
          sdMgr.logf("SYS", "Language -> %s", getLangCode(sysCfg.language));
          break;
        }
        case UiAction::CYCLE_SYS_IDLE_TIME:
          if (sysCfg.eyesIdleSec == 0)
            sysCfg.eyesIdleSec = 10;
          else if (sysCfg.eyesIdleSec == 10)
            sysCfg.eyesIdleSec = 30;
          else if (sysCfg.eyesIdleSec == 30)
            sysCfg.eyesIdleSec = 60;
          else
            sysCfg.eyesIdleSec = 0;
          savePreferences();
          break;
        case UiAction::TOGGLE_SYS_EYE_STYLE: {
          uint8_t nextStyle = (static_cast<uint8_t>(sysCfg.eyeStyle) + 1) %
                              AppConfig::EYE_STYLE_COUNT;
          sysCfg.eyeStyle = static_cast<AppConfig::EyeStyle>(nextStyle);
          ui.applyEyeSettings(sysCfg);
          savePreferences();
          sdMgr.logf("SYS", "EyeStyle -> %u", static_cast<unsigned>(nextStyle));
          break;
        }
        case UiAction::CYCLE_SYS_EYE_COLOR:
          sysCfg.eyeColor = (sysCfg.eyeColor + 1) % 6;
          ui.applyEyeSettings(sysCfg);
          savePreferences();
          sdMgr.logf("SYS", "EyeColor -> %u", static_cast<unsigned>(sysCfg.eyeColor));
          break;
        case UiAction::CYCLE_SYS_SLEEP_TIME:
          if (sysCfg.sleepTimeoutMin == 0)
            sysCfg.sleepTimeoutMin = 3;
          else if (sysCfg.sleepTimeoutMin == 3)
            sysCfg.sleepTimeoutMin = 5;
          else if (sysCfg.sleepTimeoutMin == 5)
            sysCfg.sleepTimeoutMin = 10;
          else
            sysCfg.sleepTimeoutMin = 0;
          savePreferences();
          break;
        case UiAction::TOGGLE_SYS_SD_LOG:
          sysCfg.sdDebugLog = !sysCfg.sdDebugLog;
          sdMgr.setDebugLogEnabled(sysCfg.sdDebugLog);
          savePreferences();
          if (sysCfg.sdDebugLog) {
            sdMgr.logf("SYS", "SD debug logging enabled");
          }
          break;
        case UiAction::CYCLE_SYS_BRIGHTNESS:
          if (sysCfg.brightness <= 100)
            sysCfg.brightness = 160;
          else if (sysCfg.brightness <= 190)
            sysCfg.brightness = 230;
          else
            sysCfg.brightness = 80;
          ui.setBrightness(getEffectiveBrightness());
          savePreferences();
          break;
        case UiAction::TOGGLE_SYS_FLIP:
          sysCfg.flipDisplay = !sysCfg.flipDisplay;
          ui.setRotationFlipped(sysCfg.flipDisplay);
          savePreferences();
          sdMgr.logf("SYS", "Rotation -> %s", sysCfg.flipDisplay ? "180" : "0");
          break;

        case UiAction::CYCLE_SYS_VOLUME:
          sysCfg.soundVolume = (sysCfg.soundVolume + 1) % 4;
          soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                                 sysCfg.soundBuddy, sysCfg.soundTouch);
          savePreferences();
          if (sysCfg.soundVolume > 0) {
            soundMgr.play(SoundEvent::TEST_TONE);
          }
          sdMgr.logf("AUDIO", "Volume -> %u", static_cast<unsigned>(sysCfg.soundVolume));
          break;

        case UiAction::TOGGLE_SYS_SOUND_SIGNALS:
          sysCfg.soundSignals = !sysCfg.soundSignals;
          soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                                 sysCfg.soundBuddy, sysCfg.soundTouch);
          savePreferences();
          break;

        case UiAction::TOGGLE_SYS_SOUND_BUDDY:
          sysCfg.soundBuddy = !sysCfg.soundBuddy;
          soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                                 sysCfg.soundBuddy, sysCfg.soundTouch);
          savePreferences();
          break;

        case UiAction::TOGGLE_SYS_SOUND_TOUCH:
          sysCfg.soundTouch = !sysCfg.soundTouch;
          soundMgr.applySettings(sysCfg.soundVolume, sysCfg.soundSignals,
                                 sysCfg.soundBuddy, sysCfg.soundTouch);
          savePreferences();
          break;

        case UiAction::PLAY_SOUND_TEST:
          soundMgr.play(SoundEvent::TEST_TONE);
          break;

        // Wi-Fi Web-UI mode selection & direct touchscreen Wi-Fi join
        case UiAction::SET_WIFI_OFF:
          applyWifiSetting(AppConfig::WifiMode::OFF, nullptr, nullptr);
          break;
        case UiAction::SET_WIFI_HOTSPOT:
          applyWifiSetting(AppConfig::WifiMode::HOTSPOT, nullptr, nullptr);
          break;
        case UiAction::SET_WIFI_STATION:
          applyWifiSetting(AppConfig::WifiMode::STATION, nullptr, nullptr);
          break;

        case UiAction::OPEN_WIFI_SCAN:
        case UiAction::WIFI_SCAN_RESCAN:
          ui.showBanner(tr.wifiScanTitle, tr.wifiScanningSub, 0x38BDF8u);
          wifiScanCount =
              wifiWeb.scanNetworksForUi(wifiScanList, MAX_WIFI_SCAN);
          resetWirelessChargeBaseline(8000UL);
          wifiScanPage = 0;
          currentScreen = UiScreen::WIFI_SCAN;
          break;

        case UiAction::WIFI_SCAN_PREV_PAGE:
          if (wifiScanPage > 0)
            wifiScanPage--;
          break;

        case UiAction::WIFI_SCAN_NEXT_PAGE: {
          int totalPages = (wifiScanCount > 0) ? ((wifiScanCount + 3) / 4) : 1;
          if (wifiScanPage + 1 < totalPages)
            wifiScanPage++;
          break;
        }

        case UiAction::WIFI_SCAN_SELECT_NET: {
          int idx = ui.getSelectedScanIndex();
          if (idx >= 0 && idx < wifiScanCount) {
            const WifiScanEntry &picked = wifiScanList[idx];
            snprintf(kbTargetSsid, sizeof(kbTargetSsid), "%s", picked.ssid);
            if (!picked.encrypted) {
              kbPassBuf[0] = '\0';
              currentScreen = UiScreen::WIFI_CFG;
              applyWifiSetting(AppConfig::WifiMode::STATION, kbTargetSsid, "");
            } else {
              // Auto-fill saved password for ANY previously connected network!
              const char *knownPw = findSavedPassword(kbTargetSsid);
              if (knownPw) {
                snprintf(kbPassBuf, sizeof(kbPassBuf), "%s", knownPw);
              } else {
                kbPassBuf[0] = '\0';
              }
              ui.resetKeyboardLayer();
              currentScreen = UiScreen::WIFI_KEYBOARD;
            }
          }
          break;
        }

        case UiAction::WIFI_KB_CHAR: {
          char c = ui.getTypedChar();
          if (c != '\0') {
            size_t len = strlen(kbPassBuf);
            if (len + 1 < sizeof(kbPassBuf)) {
              kbPassBuf[len] = c;
              kbPassBuf[len + 1] = '\0';
            }
          }
          break;
        }

        case UiAction::WIFI_KB_BACKSPACE: {
          size_t len = strlen(kbPassBuf);
          if (len > 0) {
            kbPassBuf[len - 1] = '\0';
          }
          break;
        }

        case UiAction::WIFI_KB_SUBMIT:
          currentScreen = UiScreen::WIFI_CFG;
          applyWifiSetting(AppConfig::WifiMode::STATION, kbTargetSsid,
                           kbPassBuf);
          break;

        // SD card operations
        case UiAction::SD_REMOUNT:
          ui.showBanner(tr.banSdCheckTitle, tr.banSdCheckSub);
          if (sdMgr.mount()) {
            sdMgr.logf("SD", "Card mounted: %s", sdMgr.getCardTypeName());
            ui.showBanner(tr.banSdReadyTitle, sdMgr.getCardTypeName(),
                          0x22C55Eu);
          } else {
            char msgBuf[80];
            ui.showBanner(tr.banSdFailTitle,
                          localizeMsg(sysCfg.language, sdMgr.getLastError(), msgBuf, sizeof(msgBuf)),
                          0xF59E0Bu);
          }
          delay(900);
          break;

        case UiAction::ASK_FORMAT_SD:
          currentScreen = UiScreen::CONFIRM_FORMAT;
          break;

        case UiAction::CONFIRM_FORMAT_SD: {
          ui.showBanner(tr.banFmtRunTitle, tr.banFmtRunSub, 0xF59E0Bu);
          char err[64] = "";
          if (sdMgr.formatFat32(err, sizeof(err))) {
            ui.showBanner(tr.banFmtOkTitle, tr.banFmtOkSub, 0x22C55Eu);
          } else {
            char msgBuf[80];
            ui.showBanner(tr.banFmtFailTitle,
                          localizeMsg(sysCfg.language, err[0] ? err : "Fehler", msgBuf, sizeof(msgBuf)),
                          0xEF4444u);
          }
          delay(1500);
          currentScreen = UiScreen::SD_CARD;
          break;
        }

        // Blackbox operations
        case UiAction::BBL_START_DOWNLOAD:
          if (fcConnected && !bleConnected && sdMgr.isMounted() &&
              mspTelem.isFlashSupported() && mspTelem.getFlashUsedBytes() > 0) {
            blackboxDl.startDownload(usbHost, sdMgr,
                                     mspTelem.getFlashUsedBytes(),
                                     mspTelem.getQuadName());
          }
          break;

        case UiAction::BBL_CANCEL:
          blackboxDl.cancel(&sdMgr);
          break;

        case UiAction::ASK_ERASE_FLASH:
          if (fcConnected && !bleConnected && mspTelem.isFlashSupported()) {
            const uint32_t used = mspTelem.getFlashUsedBytes();
            eraseUnsaved = used > 0 && !blackboxDl.isBackedUp(sdMgr, used);
            eraseCanSave = sdMgr.isMounted();
            currentScreen = UiScreen::CONFIRM_ERASE;
          }
          break;

        case UiAction::CONFIRM_SAVE_ERASE_FLASH:
          currentScreen = UiScreen::BLACKBOX;
          if (fcConnected && !bleConnected && sdMgr.isMounted() &&
              mspTelem.isFlashSupported() && mspTelem.getFlashUsedBytes() > 0) {
            blackboxDl.startDownload(usbHost, sdMgr,
                                     mspTelem.getFlashUsedBytes(),
                                     mspTelem.getQuadName(), true);
          }
          break;

        case UiAction::CONFIRM_ERASE_FLASH:
          currentScreen = UiScreen::BLACKBOX;
          if (fcConnected && !bleConnected) {
            blackboxDl.startErase(usbHost, sdMgr);
          }
          break;

        case UiAction::NONE:
        default:
          needsRedraw = false;
          break;
        }

        if (needsRedraw) {
          ui.render(buildUiState(millis()));
          lastUiRefreshMs = millis();
          uiDirty = false;
        }
      }
    }
  }

  // 4. Display refresh (~7 FPS in SNOOZE, ~16-18 FPS awake eyes with guaranteed SPI rest gap)
  if (eyesModeActive) {
    const uint32_t eyeGapMs =
        (sleepState == PowerSleepState::SNOOZE) ? 140UL : 30UL;
    if (nowMs - lastUiRefreshMs >= eyeGapMs) {
      ui.renderEyes(nowMs, cachedBatteryPct, cachedIsCharging,
                    sleepState == PowerSleepState::SNOOZE,
                    getEyesWifiIndicator());
      // Stamp AFTER SPI push so at least eyeGapMs of genuine CPU/bus rest
      // happens between frames (prevents 320x240 SPI saturation).
      lastUiRefreshMs = millis();
    }
  } else {
    const bool fastDiagUi =
        (currentScreen == UiScreen::DIAG_RC || currentScreen == UiScreen::DIAG_IMU);
    const uint32_t uiIntervalMs = trafficBusy ? 250 : (fastDiagUi ? 75 : 120);
    if (uiDirty || (nowMs - lastUiRefreshMs >= uiIntervalMs)) {
      uiDirty = false;
      ui.render(buildUiState(nowMs));
      lastUiRefreshMs = millis();
    }
  }

  const uint32_t loopBusyUs = micros() - loopStartUs;
  perfBusyUsAcc += loopBusyUs;
  if (loopBusyUs > perfMaxLoopUs) {
    perfMaxLoopUs = loopBusyUs;
  }
  if (perfLoopCount < 65000U) {
    perfLoopCount++;
  }
  if (perfWindowStartMs == 0) {
    perfWindowStartMs = nowMs;
  } else if (nowMs - perfWindowStartMs >= 1000UL) {
    const uint32_t winUs = (nowMs - perfWindowStartMs) * 1000UL;
    uint32_t pct = (winUs > 0) ? ((perfBusyUsAcc * 100UL) / winUs) : 0;
    if (pct > 100UL) pct = 100UL;
    cachedCpuLoadPct = static_cast<uint8_t>(pct);
    cachedMaxLoopMs = static_cast<uint16_t>((perfMaxLoopUs + 500UL) / 1000UL);
    cachedLoopHz = perfLoopCount;
    perfWindowStartMs = nowMs;
    perfBusyUsAcc = 0;
    perfMaxLoopUs = 0;
    perfLoopCount = 0;
  }

  const uint32_t loopDurMs = millis() - loopStartMs;
  if (bleConnected) {
    if (loopDurMs > bleMaxLoopMs) {
      bleMaxLoopMs = loopDurMs;
    }
    if (loopDurMs >= 45UL && (nowMs - lastStallLogMs >= 1000UL)) {
      lastStallLogMs = nowMs;
      sdMgr.logf("PERF", "loop() stall=%lums (traffic=%d wifi=%u screen=%u)",
                 static_cast<unsigned long>(loopDurMs),
                 trafficBusy ? 1 : 0,
                 static_cast<unsigned>(wifiWeb.getMode()),
                 static_cast<unsigned>(currentScreen));
    }
  }

  if (sleepState == PowerSleepState::SNOOZE) {
    vTaskDelay(pdMS_TO_TICKS(25));
  } else if (!trafficBusy && !bleConnected) {
    vTaskDelay(pdMS_TO_TICKS(eyesModeActive ? 5 : 4));
  } else if (!trafficBusy) {
    vTaskDelay(1);
  } else {
    taskYIELD();
  }
}
