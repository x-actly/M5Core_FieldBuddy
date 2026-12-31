#pragma once

#include <stddef.h>
#include <stdint.h>

// ============================================================================
// M5Stack CoreS3 / CoreS3 SE - FieldBuddy FPV Field Station Configuration
// ============================================================================

namespace AppConfig {

// Firmware info
constexpr const char* FW_VERSION = "2.26.0";

// Supported UI languages (persisted in NVS & selectable in Web-Flasher)
enum class Language : uint8_t {
    DE = 0, // Deutsch
    EN = 1, // English
    ES = 2, // Español
    ZH = 3, // 中文
};

// Wi-Fi Web-UI operating modes (Betaflight bridge always uses BLE!)
enum class WifiMode : uint8_t {
    OFF     = 0, // Wi-Fi disabled (max battery, zero BLE interference)
    HOTSPOT = 1, // CoreS3 SoftAP (M5-Betaflight / 192.168.4.1)
    STATION = 2, // Join existing Wi-Fi network (DHCP IP + m5betaflight.local)
};

// User-configurable telemetry visibility (persisted in NVS)
struct TelemetrySettings {
    bool showFcTemp  = true;
    bool showVbat    = true;
    bool showCpuLoad = true;
    bool showVtxInfo = false; // OFF by default on fresh flash
    bool showTraffic = true;
};

// Idle robot eye visual style (persisted in NVS)
enum class EyeStyle : uint8_t {
    SMOOTH     = 0, // Classic smooth glowing robot eyes
    LED_MATRIX = 1, // Retro 32x24 square LED-matrix pixel tiles
    CRT_SCAN   = 2, // Analog FPV / CRT scanlines + subtle sync glitch
    NEON_HOLO  = 3, // Hollow glowing cyber-visor neon outlines
    FPV_HUD    = 4, // Camera lens optics + FPV OSD corner brackets
    PUPILS     = 5, // Expressive pupils with iris highlight & sparkles (WALL-E style)
    DOT_MATRIX = 6, // 32x24 round dot-matrix LED points
};
constexpr uint8_t EYE_STYLE_COUNT = 7;

// User-configurable system settings (persisted in NVS)
struct SystemSettings {
    Language language        = Language::DE;
    WifiMode wifiMode        = WifiMode::OFF;
    uint16_t eyesIdleSec     = 30;   // 0 (OFF), 10, 30, 60 seconds
    EyeStyle eyeStyle        = EyeStyle::SMOOTH;
    uint8_t  eyeColor        = 0;    // 0=Ice, 1=Green, 2=Purple, 3=Amber, 4=Pink, 5=White
    uint8_t  eyeSpeed        = 1;    // 0=Calm, 1=Normal, 2=Lively
    uint8_t  emoteDurSec     = 6;    // 6, 15, 30, or 0 (permanent until Auto/touch)
    uint8_t  idleBatMode     = 0;    // 0=Only <=5%, 1=Always, 2=Off
    bool     showWifiIcon    = true; // Show animated Wi-Fi arcs above idle eyes
    bool     weatherEyes     = true; // Show subtle weather effects in idle eyes
    bool     batMoodEnabled  = true; // Adapt eye color & expression to charging/low battery
    bool     bootAnimEnabled = true; // Play boot wink & shutdown animations
    bool     flipDisplay     = false;// Rotate display + touch 180 degrees
    bool     otgAutoOff      = false;// Turn off 5V OTG automatically on FC disconnect
    bool     pauseWifiOnBle  = true; // Pause Wi-Fi during active BLE Betaflight session for max stability
    uint8_t  gpsTargetSats   = 12;   // 8, 10, 12, or 16 target satellites for GPS Warm-Up
    uint8_t  sleepTimeoutMin = 3;    // 0 (OFF), 3, 5, 10 minutes (Snooze power-saving mode)
    bool     sdDebugLog      = true;
    uint8_t  brightness      = 160;  // 80, 160, 230
    uint8_t  soundVolume     = 2;    // 0=OFF, 1=Low, 2=Medium, 3=High
    bool     soundSignals    = true; // Field alerts (GPS fix, ELRS bind, BBL, Diag, FC/BLE, Bat)
    bool     soundBuddy      = true; // Buddy voice (Boot/Shutdown, Wake, Charge, Emotions)
    bool     soundTouch      = false;// Subtle touchscreen click feedback (OFF by default)
};

// BLE advertised device name (Nordic UART Service for FPV configurators)
constexpr const char* BLE_DEVICE_NAME = "FieldBuddy";

// Nordic UART Service (NUS) UUIDs — MSP BLE standard
constexpr const char* UUID_NUS_SERVICE = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
constexpr const char* UUID_NUS_RX      = "6e400002-b5a3-f393-e0a9-e50e24dcca9e";
constexpr const char* UUID_NUS_TX      = "6e400003-b5a3-f393-e0a9-e50e24dcca9e";

// Wi-Fi SoftAP Hotspot & mDNS settings (for Web Interaction Menu, SD & OTA)
constexpr const char* WIFI_AP_SSID     = "FieldBuddy";
constexpr const char* WIFI_AP_PASSWORD = "fieldbuddy";
constexpr uint8_t     WIFI_AP_CHANNEL  = 6;
constexpr const char* WIFI_MDNS_HOST   = "fieldbuddy";

// Optional pre-seeded Wi-Fi network (leave empty for public/shared builds)
constexpr const char* DEFAULT_STA_SSID = "";
constexpr const char* DEFAULT_STA_PASS = "";
constexpr uint8_t     MAX_SAVED_WIFI   = 8;

// USB Host CDC-ACM / Serial settings
constexpr uint32_t USB_CDC_BAUDRATE     = 115200;
constexpr size_t   USB_RX_STREAM_SIZE   = 32768;
constexpr size_t   USB_TX_STREAM_SIZE   = 8192;

// M5Stack CoreS3 / CoreS3 SE shared SPI MicroSD pins
constexpr int      SD_SCK_PIN      = 36;
constexpr int      SD_MISO_PIN     = 35;
constexpr int      SD_MOSI_PIN     = 37;
constexpr uint8_t  SD_CS_PIN       = 4;
constexpr uint32_t SD_SPI_FREQ_HZ  = 16000000;

constexpr const char* SD_BLACKBOX_DIR = "/blackbox";
constexpr const char* SD_LOGS_DIR     = "/logs";
constexpr const char* SD_DEBUG_LOG    = "/logs/bridge.log";

// Flash offset (start of unused spiffs partition in default_16MB.csv) for Web-Flasher config seed (language + optional Wi-Fi/Hotspot)
constexpr uint32_t FLASH_LANG_SEED_OFFSET = 0xC90000;

// NVS storage namespace
constexpr const char* NVS_NAMESPACE = "m5bf_bridge";

} // namespace AppConfig
