#pragma once

#include <stddef.h>
#include <stdint.h>

class UsbCdcHost;

enum class RxBindResult : uint8_t {
    NONE = 0,
    PENDING,
    OK,
    UNSUPPORTED,
};

struct GpsSatInfo {
    uint8_t chn;     // GNSS ID (0=GPS,1=SBAS,2=Galileo,3=BeiDou,4=IMES,5=QZSS,6=GLONASS) or channel
    uint8_t svid;    // Satellite ID (PRN)
    uint8_t quality; // Betaflight quality bitfield (bits0..2=ind, bit3=svUsed, bits4..5=health)
    uint8_t cno;     // Carrier-to-noise ratio (dBHz)
};

struct SerialPortEntry {
    uint8_t id;          // 20 = VCP, 30.. = SOFTSERIAL1.., 40 = LPUART1, UART1..: 0.. (BF <= 4.5) or 51.. (newer)
    uint32_t funcMask;   // Betaflight serialPortFunction_e bitmask
};

class MspTelemetry {
public:
    static constexpr uint8_t MAX_GPS_SATS = 32;
    static constexpr uint8_t MAX_RC_CHANNELS = 16;
    static constexpr uint8_t MAX_BOX_IDS = 64;
    static constexpr uint8_t MAX_SERIAL_PORTS = 12;

    MspTelemetry() = default;

    void reset();

    // Feed raw bytes coming from the Flight Controller (passive snoop + idle poll replies)
    void feedFromFc(const uint8_t* data, size_t len);

    // Gently poll telemetry ONLY when FC is connected and no Betaflight client / Blackbox DL is active
    void pollIdle(UsbCdcHost& usb, uint32_t nowMs, bool requestFlashAlso = false,
                  bool requestGpsAlso = false, bool gpsFocus = false, bool bindFocus = false,
                  bool requestSvInfo = false, bool diagFocus = false);

    // Send an immediate MSP_DATAFLASH_SUMMARY (70) request
    void requestFlashSummary(UsbCdcHost& usb);

    // Trigger Betaflight receiver bind mode via MSP2_BETAFLIGHT_BIND (0x3000)
    void sendRxBind(UsbCdcHost& usb);
    RxBindResult getRxBindResult() const { return _rxBindResult; }
    void clearRxBindResult() { _rxBindResult = RxBindResult::NONE; }

    // Quad-Diagnose control commands (safe with props on!)
    void sendAccCalibration(UsbCdcHost& usb);
    enum class AccCalState : uint8_t { NONE = 0, PENDING, ACKED, FAILED };
    AccCalState getAccCalState() const { return _accCalState; }
    // Applies the reply timeout; returns ACKED / FAILED exactly once per request, otherwise NONE
    AccCalState pollAccCalResult(uint32_t nowMs);
    bool sendSelectPidProfile(UsbCdcHost& usb, uint8_t profileIdx);   // 0..2 -> Profile 1..3
    bool sendSelectRateProfile(UsbCdcHost& usb, uint8_t rateIdx);     // 0..3 -> Rate Profile 1..4
    void requestDiagStaticInfo(UsbCdcHost& usb);

    // Direct entry point for already-parsed MSP_STATUS / MSP_STATUS_EX payloads (e.g. during Blackbox DL)
    void updateFromStatusPayload(const uint8_t* payload, uint16_t len);

    // FC identity (Betaflight version, board target, MCU chip)
    bool hasFcVersion() const { return _hasFcVersion; }
    const char* getFcVersion() const { return _fcVersion; }
    bool hasFcTarget() const { return _hasFcTarget; }
    const char* getFcTarget() const { return _fcTarget; }
    bool hasFcMcu() const { return _hasFcMcu; }
    const char* getFcMcu() const { return _fcMcu; }
    // Craft name from Betaflight, else the board target ("" if neither is known yet)
    const char* getQuadName() const { return _craftName[0] ? _craftName : _fcTarget; }

    // Core temperature (from MSP_STATUS / MSP_STATUS_EX)
    bool hasValidTemp(uint32_t nowMs) const;
    int16_t getTempC() const { return _tempC; }

    // CPU load % (from MSP_STATUS / MSP_STATUS_EX)
    bool hasValidCpu(uint32_t nowMs) const;
    uint16_t getCpuLoadPct() const { return _cpuLoadPct; }

    // RX link state & status diagnostics (from MSP_STATUS_EX)
    bool hasValidRxState(uint32_t nowMs) const;
    bool isRxSignalActive() const { return _hasRxState && !_rxFailsafe; }
    uint32_t getLastRxStateMs() const { return _lastRxStateMs; }
    uint32_t getArmingDisableFlags() const { return _armingDisableFlags; }
    uint16_t getCycleTimeUs() const { return _cycleTimeUs; }
    uint16_t getI2cErrors() const { return _i2cErrors; }
    uint16_t getActiveSensorsMask() const { return _activeSensors; }
    uint64_t getFlightModeFlags() const { return _flightModeFlags; }
    uint8_t getPidProfile() const { return _pidProfile; }
    uint8_t getRateProfile() const { return _rateProfile; }

    // Battery voltage, cell count & current (from MSP_BATTERY_STATE / MSP_ANALOG)
    bool hasValidVbat(uint32_t nowMs) const;
    float getVbatV() const { return _vbatV; }
    uint8_t getCellCount() const { return _cellCount; }
    float getCurrentA() const { return _currentA; }
    uint16_t getMahDrawn() const { return _mahDrawn; }
    uint16_t getRssiRaw() const { return _rssiRaw; }

    // Live RC channels & Betaflight Box IDs (MSP_RC + MSP_BOXIDS)
    bool hasValidRc(uint32_t nowMs) const;
    uint8_t getRcChannelCount() const { return _rcCount; }
    const uint16_t* getRcChannels() const { return _rcChannels; }
    bool hasBoxIds() const { return _hasBoxIds; }
    uint8_t getBoxIdCount() const { return _boxIdCount; }
    const uint8_t* getBoxIds() const { return _boxIds; }

    // Live IMU & Attitude for Crash/Alignment Check (MSP_RAW_IMU + MSP_ATTITUDE)
    bool hasValidImu(uint32_t nowMs) const;
    const int16_t* getAccRaw() const { return _accRaw; }
    const int16_t* getGyroRaw() const { return _gyroRaw; }
    bool hasValidAttitude(uint32_t nowMs) const;
    float getRollDeg() const { return static_cast<float>(_attRoll10) * 0.1f; }
    float getPitchDeg() const { return static_cast<float>(_attPitch10) * 0.1f; }
    int16_t getYawDeg() const { return _attYaw; }

    // UART & Setup overview (MSP2_COMMON_SERIAL_CONFIG / MSP_CF_SERIAL_CONFIG / MSP_ADVANCED_CONFIG / MSP_RX_CONFIG)
    bool hasSerialConfig() const { return _hasSerialCfg; }
    uint8_t getSerialPortCount() const { return _serialCount; }
    const SerialPortEntry* getSerialPorts() const { return _serialPorts; }
    bool hasAdvConfig() const { return _hasAdvCfg; }
    uint8_t getMotorProtocol() const { return _motorProtocol; }
    uint8_t getPidDenom() const { return _pidDenom; }
    uint8_t getGyroDenom() const { return _gyroDenom; }
    bool hasRxConfig() const { return _hasRxCfg; }
    uint8_t getSerialRxProvider() const { return _serialRxProvider; }

    // VTX config (from MSP_VTX_CONFIG)
    bool hasValidVtx(uint32_t nowMs) const;
    const char* getVtxLabel() const { return _vtxLabel; }
    bool isVtxPitMode() const { return _vtxPitMode; }

    // Blackbox Dataflash summary (from MSP_DATAFLASH_SUMMARY)
    bool hasValidFlash(uint32_t nowMs) const;
    bool isFlashSupported() const { return _flashSupported; }
    bool isFlashReady() const { return _flashReady; }
    uint32_t getFlashTotalBytes() const { return _flashTotalBytes; }
    uint32_t getFlashUsedBytes() const { return _flashUsedBytes; }

    // GPS Warm-Up telemetry (from MSP_RAW_GPS, MSP_GPSSVINFO & MSP_GPSSTATISTICS)
    bool hasValidGps(uint32_t nowMs) const;
    uint8_t getGpsFixType() const { return _gpsFixType; }   // 0=no fix, 1+=valid fix
    uint8_t getGpsNumSat() const { return _gpsNumSat; }
    uint8_t getGpsMaxSat() const { return _gpsMaxSat; }
    void resetGpsMaxSat() { _gpsMaxSat = _gpsNumSat; }
    int32_t getGpsLatE7() const { return _gpsLatE7; }
    int32_t getGpsLonE7() const { return _gpsLonE7; }
    int16_t getGpsAltM() const { return _gpsAltM; }
    uint16_t getGpsSpeedCmS() const { return _gpsSpeedCmS; }
    uint16_t getGpsCourseDeg10() const { return _gpsCourseDeg10; }
    uint16_t getGpsHdopX100() const { return _gpsHdopX100; } // e.g. 125 = 1.25
    uint16_t getGpsLastMsgDtMs() const { return _gpsLastMsgDtMs; }
    uint32_t getGpsErrors() const { return _gpsErrors; }
    uint32_t getGpsTimeouts() const { return _gpsTimeouts; }
    uint32_t getGpsPacketCount() const { return _gpsPackets; }
    bool hasGpsStats(uint32_t nowMs) const;

    bool hasValidGpsSvInfo(uint32_t nowMs) const;
    uint8_t getGpsSatCount() const { return _gpsSatCount; }
    const GpsSatInfo* getGpsSats() const { return _gpsSats; }

private:
    enum class ParseState : uint8_t {
        IDLE,
        GOT_DOLLAR,
        V1_DIR,
        V1_LEN,
        V1_CMD,
        V1_PAYLOAD,
        V1_CRC,
        V2_DIR,
        V2_FLAG,
        V2_CMD_LO,
        V2_CMD_HI,
        V2_LEN_LO,
        V2_LEN_HI,
        V2_PAYLOAD,
        V2_CRC,
    };

    static bool isTrackedCmd(uint16_t cmd);
    static uint8_t crc8DvbS2(uint8_t crc, uint8_t a);
    static void sendMspV1(UsbCdcHost& usb, uint8_t cmd);
    static void sendMspV1Payload(UsbCdcHost& usb, uint8_t cmd, const uint8_t* payload, uint8_t len);
    static void sendMspV2(UsbCdcHost& usb, uint16_t cmd);
    static const char* mcuIdToName(uint8_t id);

    void processByte(uint8_t b);
    void handleFrame(uint16_t cmd, const uint8_t* payload, uint16_t len);
    void parseFcVariant(const uint8_t* payload, uint16_t len);
    void parseFcVersion(const uint8_t* payload, uint16_t len);
    void parseBoardInfo(const uint8_t* payload, uint16_t len);
    void parseMcuInfo(const uint8_t* payload, uint16_t len);
    void parseStatus(const uint8_t* payload, uint16_t len);
    void parseBatteryState(const uint8_t* payload, uint16_t len);
    void parseAnalog(const uint8_t* payload, uint16_t len);
    void parseVtxConfig(const uint8_t* payload, uint16_t len);
    void parseDataflashSummary(const uint8_t* payload, uint16_t len);
    void parseRawGps(const uint8_t* payload, uint16_t len);
    void parseGpsSvInfo(const uint8_t* payload, uint16_t len);
    void parseGpsStats(const uint8_t* payload, uint16_t len);
    void parseRc(const uint8_t* payload, uint16_t len);
    void parseBoxIds(const uint8_t* payload, uint16_t len);
    void parseRawImu(const uint8_t* payload, uint16_t len);
    void parseAttitude(const uint8_t* payload, uint16_t len);
    void parseSerialConfigV1(const uint8_t* payload, uint16_t len);
    void parseSerialConfigV2(const uint8_t* payload, uint16_t len);
    void parseAdvancedConfig(const uint8_t* payload, uint16_t len);
    void parseRxConfig(const uint8_t* payload, uint16_t len);

    ParseState _state = ParseState::IDLE;
    uint16_t _cmd = 0;
    uint16_t _len = 0;
    uint16_t _idx = 0;
    uint8_t _crc = 0;
    bool _v2Error = false;
    uint8_t _payload[256] = {};
    RxBindResult _rxBindResult = RxBindResult::NONE;

    // FC identity
    char _fcVariant[8] = "BF";
    char _fcVersion[20] = "";
    bool _hasFcVersion = false;
    char _fcTarget[28] = "";
    bool _hasFcTarget = false;
    char _fcMcu[20] = "";
    bool _hasFcMcu = false;
    char _craftName[20] = "";
    bool _hasCraftName = false;
    uint8_t _infoRetries = 0;

    // Telemetry values
    int16_t _tempC = 0;
    bool _hasTemp = false;
    uint32_t _lastTempMs = 0;

    uint16_t _cpuLoadPct = 0;
    bool _hasCpu = false;
    uint32_t _lastCpuMs = 0;

    uint32_t _armingDisableFlags = 0;
    bool _rxFailsafe = true;
    bool _hasRxState = false;
    uint32_t _lastRxStateMs = 0;
    uint16_t _cycleTimeUs = 0;
    uint16_t _i2cErrors = 0;
    uint16_t _activeSensors = 0;
    uint64_t _flightModeFlags = 0;
    uint8_t _pidProfile = 0;
    uint8_t _rateProfile = 0;

    float _vbatV = 0.0f;
    uint8_t _cellCount = 0;
    float _currentA = 0.0f;
    uint16_t _mahDrawn = 0;
    uint16_t _rssiRaw = 0;
    bool _hasVbat = false;
    uint32_t _lastVbatMs = 0;

    // Live RC & Modes
    uint16_t _rcChannels[MAX_RC_CHANNELS] = {};
    uint8_t _rcCount = 0;
    bool _hasRc = false;
    uint32_t _lastRcMs = 0;
    uint8_t _boxIds[MAX_BOX_IDS] = {};
    uint8_t _boxIdCount = 0;
    bool _hasBoxIds = false;

    // Live IMU & Attitude
    int16_t _accRaw[3] = {};
    int16_t _gyroRaw[3] = {};
    bool _hasImu = false;
    uint32_t _lastImuMs = 0;
    int16_t _attRoll10 = 0;
    int16_t _attPitch10 = 0;
    int16_t _attYaw = 0;
    bool _hasAtt = false;
    uint32_t _lastAttMs = 0;

    // UART & Setup overview
    SerialPortEntry _serialPorts[MAX_SERIAL_PORTS] = {};
    uint8_t _serialCount = 0;
    bool _hasSerialCfg = false;
    uint8_t _gyroDenom = 1;
    uint8_t _pidDenom = 1;
    uint8_t _motorProtocol = 0;
    bool _hasAdvCfg = false;
    uint8_t _serialRxProvider = 0;
    bool _hasRxCfg = false;
    uint8_t _diagStaticRetries = 0;

    char _vtxLabel[16] = "--";
    bool _vtxPitMode = false;
    bool _hasVtx = false;
    uint32_t _lastVtxMs = 0;

    AccCalState _accCalState = AccCalState::NONE;
    bool _accCalReported = true;
    uint32_t _accCalSentMs = 0;

    bool _flashSupported = false;
    bool _flashReady = false;
    uint32_t _flashTotalBytes = 0;
    uint32_t _flashUsedBytes = 0;
    bool _hasFlash = false;
    uint32_t _lastFlashMs = 0;

    // GPS values
    uint8_t _gpsFixType = 0;
    uint8_t _gpsNumSat = 0;
    uint8_t _gpsMaxSat = 0;
    int32_t _gpsLatE7 = 0;
    int32_t _gpsLonE7 = 0;
    int16_t _gpsAltM = 0;
    uint16_t _gpsSpeedCmS = 0;
    uint16_t _gpsCourseDeg10 = 0;
    uint16_t _gpsHdopX100 = 0;
    uint16_t _gpsLastMsgDtMs = 0;
    uint32_t _gpsErrors = 0;
    uint32_t _gpsTimeouts = 0;
    uint32_t _gpsPackets = 0;
    bool _hasGps = false;
    uint32_t _lastGpsMs = 0;
    bool _hasGpsStats = false;
    uint32_t _lastGpsStatsMs = 0;

    GpsSatInfo _gpsSats[MAX_GPS_SATS] = {};
    uint8_t _gpsSatCount = 0;
    bool _hasGpsSvInfo = false;
    uint32_t _lastGpsSvMs = 0;

    uint32_t _lastPollMs = 0;
    uint8_t _pollStep = 0;
};
