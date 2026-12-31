#include "msp_telemetry.h"
#include "usb_cdc_host.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

namespace {

constexpr uint16_t MSP_FC_VARIANT           = 2;
constexpr uint16_t MSP_FC_VERSION           = 3;
constexpr uint16_t MSP_BOARD_INFO           = 4;
constexpr uint16_t MSP_NAME                 = 10;
constexpr uint16_t MSP_RX_CONFIG            = 44;
constexpr uint16_t MSP_CF_SERIAL_CONFIG     = 54;
constexpr uint16_t MSP_DATAFLASH_SUMMARY    = 70;
constexpr uint16_t MSP_VTX_CONFIG           = 88;
constexpr uint16_t MSP_ADVANCED_CONFIG      = 90;
constexpr uint16_t MSP_STATUS               = 101;
constexpr uint16_t MSP_RAW_IMU              = 102;
constexpr uint16_t MSP_RC                   = 105;
constexpr uint16_t MSP_RAW_GPS              = 106;
constexpr uint16_t MSP_ATTITUDE             = 108;
constexpr uint16_t MSP_ANALOG               = 110;
constexpr uint16_t MSP_BOXIDS               = 119;
constexpr uint16_t MSP_BATTERY_STATE        = 130;
constexpr uint16_t MSP_STATUS_EX            = 150;
constexpr uint16_t MSP_GPSSVINFO            = 164;
constexpr uint16_t MSP_GPSSTATISTICS        = 166;
constexpr uint16_t MSP_ACC_CALIBRATION      = 205;
constexpr uint32_t ACC_CAL_ACK_TIMEOUT_MS   = 1500;
constexpr uint16_t MSP_SELECT_SETTING       = 210;
constexpr uint16_t MSP_EEPROM_WRITE         = 250;
constexpr uint16_t MSP2_COMMON_SERIAL_CONFIG = 0x1009;
constexpr uint16_t MSP2_BETAFLIGHT_BIND     = 0x3000;
constexpr uint16_t MSP2_MCU_INFO            = 0x300C;

constexpr uint32_t TELEM_STALE_MS = 8000;
constexpr uint32_t VTX_STALE_MS   = 20000;
constexpr uint32_t FLASH_STALE_MS = 15000;
constexpr uint32_t GPS_STALE_MS   = 6000;
constexpr uint32_t IDLE_POLL_MS   = 400;

uint16_t readU16Le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint32_t readU32Le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

void copySafeAscii(char* dst, size_t dstSize, const uint8_t* src, size_t len) {
    if (!dst || dstSize == 0) return;
    size_t out = 0;
    for (size_t i = 0; i < len && out + 1 < dstSize; ++i) {
        uint8_t c = src[i];
        if (c >= 0x20 && c <= 0x7E) {
            dst[out++] = static_cast<char>(c);
        }
    }
    dst[out] = '\0';
}

} // namespace

void MspTelemetry::reset() {
    _state = ParseState::IDLE;
    _cmd = 0;
    _len = 0;
    _idx = 0;
    _crc = 0;
    _v2Error = false;
    _rxBindResult = RxBindResult::NONE;
    if (_accCalState == AccCalState::PENDING) {
        _accCalState = AccCalState::FAILED; // FC unplugged before it replied
    }

    snprintf(_fcVariant, sizeof(_fcVariant), "BF");
    _fcVersion[0] = '\0';
    _hasFcVersion = false;
    _fcTarget[0] = '\0';
    _hasFcTarget = false;
    _fcMcu[0] = '\0';
    _hasFcMcu = false;
    _craftName[0] = '\0';
    _hasCraftName = false;
    _infoRetries = 0;

    _tempC = 0;
    _hasTemp = false;
    _lastTempMs = 0;

    _cpuLoadPct = 0;
    _hasCpu = false;
    _lastCpuMs = 0;

    _armingDisableFlags = 0;
    _rxFailsafe = true;
    _hasRxState = false;
    _lastRxStateMs = 0;
    _cycleTimeUs = 0;
    _i2cErrors = 0;
    _activeSensors = 0;
    _flightModeFlags = 0;
    _pidProfile = 0;
    _rateProfile = 0;

    _vbatV = 0.0f;
    _cellCount = 0;
    _currentA = 0.0f;
    _mahDrawn = 0;
    _rssiRaw = 0;
    _hasVbat = false;
    _lastVbatMs = 0;

    _rcCount = 0;
    _hasRc = false;
    _lastRcMs = 0;
    _boxIdCount = 0;
    _hasBoxIds = false;

    _accRaw[0] = _accRaw[1] = _accRaw[2] = 0;
    _gyroRaw[0] = _gyroRaw[1] = _gyroRaw[2] = 0;
    _hasImu = false;
    _lastImuMs = 0;
    _attRoll10 = _attPitch10 = _attYaw = 0;
    _hasAtt = false;
    _lastAttMs = 0;

    _serialCount = 0;
    _hasSerialCfg = false;
    _gyroDenom = 1;
    _pidDenom = 1;
    _motorProtocol = 0;
    _hasAdvCfg = false;
    _serialRxProvider = 0;
    _hasRxCfg = false;
    _diagStaticRetries = 0;

    snprintf(_vtxLabel, sizeof(_vtxLabel), "--");
    _vtxPitMode = false;
    _hasVtx = false;
    _lastVtxMs = 0;

    _flashSupported = false;
    _flashReady = false;
    _flashTotalBytes = 0;
    _flashUsedBytes = 0;
    _hasFlash = false;
    _lastFlashMs = 0;

    _gpsFixType = 0;
    _gpsNumSat = 0;
    _gpsMaxSat = 0;
    _gpsLatE7 = 0;
    _gpsLonE7 = 0;
    _gpsAltM = 0;
    _gpsSpeedCmS = 0;
    _gpsCourseDeg10 = 0;
    _gpsHdopX100 = 0;
    _gpsLastMsgDtMs = 0;
    _gpsErrors = 0;
    _gpsTimeouts = 0;
    _gpsPackets = 0;
    _hasGps = false;
    _lastGpsMs = 0;
    _hasGpsStats = false;
    _lastGpsStatsMs = 0;

    _gpsSatCount = 0;
    _hasGpsSvInfo = false;
    _lastGpsSvMs = 0;

    _lastPollMs = 0;
    _pollStep = 0;
}

bool MspTelemetry::isTrackedCmd(uint16_t cmd) {
    return cmd == MSP_FC_VARIANT ||
           cmd == MSP_FC_VERSION ||
           cmd == MSP_BOARD_INFO ||
           cmd == MSP_NAME ||
           cmd == MSP_RX_CONFIG ||
           cmd == MSP_CF_SERIAL_CONFIG ||
           cmd == MSP2_COMMON_SERIAL_CONFIG ||
           cmd == MSP2_BETAFLIGHT_BIND ||
           cmd == MSP2_MCU_INFO ||
           cmd == MSP_STATUS ||
           cmd == MSP_STATUS_EX ||
           cmd == MSP_RAW_IMU ||
           cmd == MSP_RC ||
           cmd == MSP_ATTITUDE ||
           cmd == MSP_BOXIDS ||
           cmd == MSP_ADVANCED_CONFIG ||
           cmd == MSP_BATTERY_STATE ||
           cmd == MSP_ANALOG ||
           cmd == MSP_VTX_CONFIG ||
           cmd == MSP_DATAFLASH_SUMMARY ||
           cmd == MSP_RAW_GPS ||
           cmd == MSP_GPSSVINFO ||
           cmd == MSP_GPSSTATISTICS;
}

const char* MspTelemetry::mcuIdToName(uint8_t id) {
    switch (id) {
        // Order of mcuTypeId_e in Betaflight (build_config.h, 4.5 to 2025.12)
        case 1:  return "STM32F405";
        case 2:  return "STM32F411";
        case 3:  return "STM32F446";
        case 4:  return "STM32F722";
        case 5:  return "STM32F745";
        case 6:  return "STM32F746";
        case 7:  return "STM32F765";
        case 8:  return "STM32H750";
        case 9:  return "STM32H743";
        case 10: return "STM32H743";
        case 11: return "STM32H743";
        case 12: return "STM32H743";
        case 13: return "STM32H7A3";
        case 14: return "STM32H723";
        case 15: return "STM32G474";
        case 16: return "STM32H730";
        case 17: return "AT32F435";
        case 18: return "APM32F405";
        case 19: return "APM32F407";
        case 20: return "AT32F435";
        case 21: return "RP2350A";
        case 22: return "RP2350B";
        case 23: return "STM32H735";
        default: return "";
    }
}

uint8_t MspTelemetry::crc8DvbS2(uint8_t crc, uint8_t a) {
    crc ^= a;
    for (int i = 0; i < 8; ++i) {
        if (crc & 0x80) {
            crc = static_cast<uint8_t>((crc << 1) ^ 0xD5);
        } else {
            crc = static_cast<uint8_t>(crc << 1);
        }
    }
    return crc;
}

void MspTelemetry::sendMspV1(UsbCdcHost& usb, uint8_t cmd) {
    const uint8_t req[6] = {'$', 'M', '<', 0, cmd, cmd};
    usb.write(req, sizeof(req), 0);
}

void MspTelemetry::sendMspV1Payload(UsbCdcHost& usb, uint8_t cmd, const uint8_t* payload, uint8_t len) {
    uint8_t frame[32];
    if (static_cast<size_t>(len) + 6 > sizeof(frame)) {
        return;
    }
    frame[0] = '$';
    frame[1] = 'M';
    frame[2] = '<';
    frame[3] = len;
    frame[4] = cmd;
    uint8_t crc = static_cast<uint8_t>(len ^ cmd);
    for (uint8_t i = 0; i < len; ++i) {
        frame[5 + i] = payload[i];
        crc ^= payload[i];
    }
    frame[5 + len] = crc;
    usb.write(frame, static_cast<size_t>(len) + 6, pdMS_TO_TICKS(10));
}

void MspTelemetry::sendMspV2(UsbCdcHost& usb, uint16_t cmd) {
    uint8_t frame[9];
    frame[0] = '$';
    frame[1] = 'X';
    frame[2] = '<';
    frame[3] = 0; // flag
    frame[4] = static_cast<uint8_t>(cmd & 0xFF);
    frame[5] = static_cast<uint8_t>(cmd >> 8);
    frame[6] = 0; // len lo
    frame[7] = 0; // len hi
    uint8_t crc = 0;
    for (int i = 3; i < 8; ++i) {
        crc = crc8DvbS2(crc, frame[i]);
    }
    frame[8] = crc;
    usb.write(frame, sizeof(frame), 0);
}

bool MspTelemetry::hasValidTemp(uint32_t nowMs) const {
    return _hasTemp && (nowMs - _lastTempMs <= TELEM_STALE_MS);
}

bool MspTelemetry::hasValidCpu(uint32_t nowMs) const {
    return _hasCpu && (nowMs - _lastCpuMs <= TELEM_STALE_MS);
}

bool MspTelemetry::hasValidRxState(uint32_t nowMs) const {
    return _hasRxState && (nowMs - _lastRxStateMs <= TELEM_STALE_MS);
}

bool MspTelemetry::hasValidVbat(uint32_t nowMs) const {
    return _hasVbat && (nowMs - _lastVbatMs <= TELEM_STALE_MS);
}

bool MspTelemetry::hasValidVtx(uint32_t nowMs) const {
    return _hasVtx && (nowMs - _lastVtxMs <= VTX_STALE_MS);
}

bool MspTelemetry::hasValidFlash(uint32_t nowMs) const {
    return _hasFlash && (nowMs - _lastFlashMs <= FLASH_STALE_MS);
}

bool MspTelemetry::hasValidGps(uint32_t nowMs) const {
    return _hasGps && (nowMs - _lastGpsMs <= GPS_STALE_MS);
}

bool MspTelemetry::hasGpsStats(uint32_t nowMs) const {
    return _hasGpsStats && (nowMs - _lastGpsStatsMs <= GPS_STALE_MS);
}

bool MspTelemetry::hasValidGpsSvInfo(uint32_t nowMs) const {
    return _hasGpsSvInfo && (nowMs - _lastGpsSvMs <= GPS_STALE_MS);
}

bool MspTelemetry::hasValidRc(uint32_t nowMs) const {
    return _hasRc && (nowMs - _lastRcMs <= 3000UL);
}

bool MspTelemetry::hasValidImu(uint32_t nowMs) const {
    return _hasImu && (nowMs - _lastImuMs <= 3000UL);
}

bool MspTelemetry::hasValidAttitude(uint32_t nowMs) const {
    return _hasAtt && (nowMs - _lastAttMs <= 3000UL);
}

void MspTelemetry::sendAccCalibration(UsbCdcHost& usb) {
    if (!usb.isConnected()) return;
    _accCalState = AccCalState::PENDING;
    _accCalReported = false;
    _accCalSentMs = millis();
    sendMspV1(usb, static_cast<uint8_t>(MSP_ACC_CALIBRATION));
}

MspTelemetry::AccCalState MspTelemetry::pollAccCalResult(uint32_t nowMs) {
    // Signed compare: nowMs may have been sampled slightly before the request was sent
    if (_accCalState == AccCalState::PENDING &&
        static_cast<int32_t>(nowMs - _accCalSentMs) >= static_cast<int32_t>(ACC_CAL_ACK_TIMEOUT_MS)) {
        _accCalState = AccCalState::FAILED;
    }
    if (_accCalReported || _accCalState == AccCalState::PENDING) {
        return AccCalState::NONE;
    }
    _accCalReported = true;
    return _accCalState;
}

bool MspTelemetry::sendSelectPidProfile(UsbCdcHost& usb, uint8_t profileIdx) {
    if (!usb.isConnected() || profileIdx > 2) return false;
    sendMspV1Payload(usb, static_cast<uint8_t>(MSP_SELECT_SETTING), &profileIdx, 1);
    sendMspV1(usb, static_cast<uint8_t>(MSP_EEPROM_WRITE));
    sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
    return true;
}

bool MspTelemetry::sendSelectRateProfile(UsbCdcHost& usb, uint8_t rateIdx) {
    if (!usb.isConnected() || rateIdx > 3) return false;
    const uint8_t val = static_cast<uint8_t>(0x80u | rateIdx);
    sendMspV1Payload(usb, static_cast<uint8_t>(MSP_SELECT_SETTING), &val, 1);
    sendMspV1(usb, static_cast<uint8_t>(MSP_EEPROM_WRITE));
    sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
    return true;
}

void MspTelemetry::requestDiagStaticInfo(UsbCdcHost& usb) {
    if (!usb.isConnected()) return;
    _diagStaticRetries = 0;
    sendMspV1(usb, static_cast<uint8_t>(MSP_BOXIDS));
    sendMspV2(usb, MSP2_COMMON_SERIAL_CONFIG);
    sendMspV1(usb, static_cast<uint8_t>(MSP_ADVANCED_CONFIG));
    sendMspV1(usb, static_cast<uint8_t>(MSP_RX_CONFIG));
}

void MspTelemetry::requestFlashSummary(UsbCdcHost& usb) {
    if (!usb.isConnected()) {
        return;
    }
    sendMspV1(usb, static_cast<uint8_t>(MSP_DATAFLASH_SUMMARY));
}

void MspTelemetry::sendRxBind(UsbCdcHost& usb) {
    if (!usb.isConnected()) {
        _rxBindResult = RxBindResult::NONE;
        return;
    }
    _rxBindResult = RxBindResult::PENDING;
    sendMspV2(usb, MSP2_BETAFLIGHT_BIND);
}

void MspTelemetry::updateFromStatusPayload(const uint8_t* payload, uint16_t len) {
    if (payload && len > 0) {
        parseStatus(payload, len);
    }
}

void MspTelemetry::pollIdle(UsbCdcHost& usb, uint32_t nowMs, bool requestFlashAlso,
                            bool requestGpsAlso, bool gpsFocus, bool bindFocus,
                            bool requestSvInfo, bool diagFocus) {
    if (!usb.isConnected()) {
        return;
    }

    // Fast initial identity discovery right after FC plug-in (~150 ms per query)
    if ((!_hasFcVersion || !_hasFcTarget || !_hasCraftName || !_hasFcMcu) && _infoRetries < 16) {
        if (nowMs - _lastPollMs < 160) {
            return;
        }
        _lastPollMs = nowMs;
        _infoRetries++;
        if (!_hasFcVersion) {
            sendMspV1(usb, static_cast<uint8_t>(MSP_FC_VERSION));
        } else if (!_hasFcTarget) {
            sendMspV1(usb, static_cast<uint8_t>(MSP_BOARD_INFO));
        } else if (!_hasCraftName && _infoRetries < 10) { // leave retries for the MCU query
            sendMspV1(usb, static_cast<uint8_t>(MSP_NAME));
        } else if (!_hasFcMcu) {
            sendMspV2(usb, MSP2_MCU_INFO);
        }
        return;
    }

    const uint32_t pollInterval = diagFocus ? 120UL : (bindFocus ? 250UL : (requestSvInfo ? 340UL : IDLE_POLL_MS));
    if (nowMs - _lastPollMs < pollInterval) {
        return;
    }
    _lastPollMs = nowMs;

    if (diagFocus) {
        // Fetch static setup metadata once (BoxIDs, UARTs, ESC/PID config, RX provider)
        if ((!_hasBoxIds || !_hasSerialCfg || !_hasAdvCfg || !_hasRxCfg) && _diagStaticRetries < 12) {
            _diagStaticRetries++;
            if (!_hasBoxIds) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_BOXIDS));
            } else if (!_hasSerialCfg) {
                if (_diagStaticRetries <= 6) {
                    sendMspV2(usb, MSP2_COMMON_SERIAL_CONFIG);
                } else {
                    sendMspV1(usb, static_cast<uint8_t>(MSP_CF_SERIAL_CONFIG));
                }
            } else if (!_hasAdvCfg) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_ADVANCED_CONFIG));
            } else if (!_hasRxCfg) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_RX_CONFIG));
            }
            return;
        }

        // Fast live diagnostic polling (~8 Hz): RC sticks, Attitude, Raw IMU, Status/Arming/Modes, Battery, VTX/Flash
        switch (_pollStep % 8) {
            case 0:
            case 4:
                sendMspV1(usb, static_cast<uint8_t>(MSP_RC));
                break;
            case 1:
            case 5:
                sendMspV1(usb, static_cast<uint8_t>(MSP_ATTITUDE));
                break;
            case 2:
                sendMspV1(usb, static_cast<uint8_t>(MSP_RAW_IMU));
                break;
            case 3:
                sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
                break;
            case 6:
                sendMspV1(usb, static_cast<uint8_t>(MSP_BATTERY_STATE));
                break;
            case 7:
                if ((_pollStep / 8) % 3 == 0) sendMspV1(usb, static_cast<uint8_t>(MSP_VTX_CONFIG));
                else if ((_pollStep / 8) % 3 == 1) sendMspV1(usb, static_cast<uint8_t>(MSP_DATAFLASH_SUMMARY));
                else sendMspV1(usb, static_cast<uint8_t>(MSP_ANALOG));
                break;
        }
        _pollStep++;
        return;
    }

    if (bindFocus) {
        // Fast status polling while monitoring ELRS bind completion (RXLOSS -> active link)
        if ((_pollStep % 4) == 3 && requestGpsAlso) {
            sendMspV1(usb, static_cast<uint8_t>(MSP_RAW_GPS));
        } else {
            sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
        }
        _pollStep++;
        return;
    }

    if (gpsFocus) {
        // Dedicated fast polling when viewing GPS Warm-Up screen or Web-UI GPS satellite table
        switch (_pollStep % 5) {
            case 0:
            case 3:
                sendMspV1(usb, static_cast<uint8_t>(MSP_RAW_GPS));
                break;
            case 1:
                sendMspV1(usb, static_cast<uint8_t>(requestSvInfo ? MSP_GPSSVINFO : MSP_GPSSTATISTICS));
                break;
            case 2:
                sendMspV1(usb, static_cast<uint8_t>(MSP_GPSSTATISTICS));
                break;
            case 4:
                sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
                break;
        }
        _pollStep++;
        return;
    }

    // Gentle round-robin polling (~2.5 Hz total), interleaving GPS when warm-up runs in background
    switch (_pollStep % 6) {
        case 0:
            sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
            break;
        case 1:
            sendMspV1(usb, static_cast<uint8_t>(MSP_BATTERY_STATE));
            break;
        case 2:
            if (requestGpsAlso) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_RAW_GPS));
            } else {
                sendMspV1(usb, static_cast<uint8_t>(MSP_VTX_CONFIG));
            }
            break;
        case 3:
            sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
            break;
        case 4:
            if (requestGpsAlso) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_GPSSTATISTICS));
            } else {
                sendMspV1(usb, static_cast<uint8_t>(MSP_BATTERY_STATE));
            }
            break;
        case 5:
            if (requestFlashAlso || !_hasFlash) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_DATAFLASH_SUMMARY));
            } else if (requestGpsAlso) {
                sendMspV1(usb, static_cast<uint8_t>(MSP_RAW_GPS));
            } else {
                sendMspV1(usb, static_cast<uint8_t>(MSP_STATUS_EX));
            }
            break;
    }
    _pollStep++;
}

void MspTelemetry::feedFromFc(const uint8_t* data, size_t len) {
    if (!data || len == 0) {
        return;
    }
    for (size_t i = 0; i < len; ++i) {
        processByte(data[i]);
    }
}

void MspTelemetry::processByte(uint8_t b) {
    switch (_state) {
        case ParseState::IDLE:
            if (b == '$') {
                _state = ParseState::GOT_DOLLAR;
            }
            break;

        case ParseState::GOT_DOLLAR:
            if (b == 'M') {
                _state = ParseState::V1_DIR;
            } else if (b == 'X') {
                _state = ParseState::V2_DIR;
            } else if (b != '$') {
                _state = ParseState::IDLE;
            }
            break;

        // ---------------- MSP v1 response: $M> len cmd payload xor ----------------
        case ParseState::V1_DIR:
            if (b == '>') {
                _state = ParseState::V1_LEN;
            } else {
                _state = (b == '$') ? ParseState::GOT_DOLLAR : ParseState::IDLE;
            }
            break;

        case ParseState::V1_LEN:
            _len = b;
            _crc = b;
            _state = ParseState::V1_CMD;
            break;

        case ParseState::V1_CMD:
            _cmd = b;
            _crc ^= b;
            _idx = 0;
            if (_len == 0) {
                _state = ParseState::V1_CRC;
            } else if (_len <= sizeof(_payload) && isTrackedCmd(_cmd)) {
                _state = ParseState::V1_PAYLOAD;
            } else {
                _state = ParseState::IDLE;
            }
            break;

        case ParseState::V1_PAYLOAD:
            _payload[_idx++] = b;
            _crc ^= b;
            if (_idx >= _len) {
                _state = ParseState::V1_CRC;
            }
            break;

        case ParseState::V1_CRC:
            if (b == _crc) {
                handleFrame(_cmd, _payload, _len);
            }
            _state = ParseState::IDLE;
            break;

        // -------- MSP v2 response: $X> (ACK) or $X! (ERR) flag cmdLo cmdHi lenLo lenHi payload crc8 --------
        case ParseState::V2_DIR:
            if (b == '>' || b == '!') {
                _v2Error = (b == '!');
                _state = ParseState::V2_FLAG;
            } else {
                _state = (b == '$') ? ParseState::GOT_DOLLAR : ParseState::IDLE;
            }
            break;

        case ParseState::V2_FLAG:
            _crc = crc8DvbS2(0, b);
            _state = ParseState::V2_CMD_LO;
            break;

        case ParseState::V2_CMD_LO:
            _cmd = b;
            _crc = crc8DvbS2(_crc, b);
            _state = ParseState::V2_CMD_HI;
            break;

        case ParseState::V2_CMD_HI:
            _cmd |= static_cast<uint16_t>(b) << 8;
            _crc = crc8DvbS2(_crc, b);
            _state = ParseState::V2_LEN_LO;
            break;

        case ParseState::V2_LEN_LO:
            _len = b;
            _crc = crc8DvbS2(_crc, b);
            _state = ParseState::V2_LEN_HI;
            break;

        case ParseState::V2_LEN_HI:
            _len |= static_cast<uint16_t>(b) << 8;
            _crc = crc8DvbS2(_crc, b);
            _idx = 0;
            if (_len == 0) {
                _state = ParseState::V2_CRC;
            } else if (_len <= sizeof(_payload) && isTrackedCmd(_cmd)) {
                _state = ParseState::V2_PAYLOAD;
            } else {
                _state = ParseState::IDLE;
            }
            break;

        case ParseState::V2_PAYLOAD:
            _payload[_idx++] = b;
            _crc = crc8DvbS2(_crc, b);
            if (_idx >= _len) {
                _state = ParseState::V2_CRC;
            }
            break;

        case ParseState::V2_CRC:
            if (b == _crc) {
                if (_v2Error) {
                    if (_cmd == MSP2_BETAFLIGHT_BIND) {
                        _rxBindResult = RxBindResult::UNSUPPORTED;
                    }
                } else {
                    handleFrame(_cmd, _payload, _len);
                }
            }
            _v2Error = false;
            _state = ParseState::IDLE;
            break;
    }
}

void MspTelemetry::handleFrame(uint16_t cmd, const uint8_t* payload, uint16_t len) {
    switch (cmd) {
        case MSP_FC_VARIANT:
            parseFcVariant(payload, len);
            break;
        case MSP_FC_VERSION:
            parseFcVersion(payload, len);
            break;
        case MSP_BOARD_INFO:
            parseBoardInfo(payload, len);
            break;
        case MSP_NAME: // empty reply = no craft name set in Betaflight
            copySafeAscii(_craftName, sizeof(_craftName), payload, len);
            _hasCraftName = true;
            break;
        case MSP_ACC_CALIBRATION:
            if (_accCalState == AccCalState::PENDING) {
                _accCalState = AccCalState::ACKED;
            }
            break;
        case MSP2_BETAFLIGHT_BIND:
            _rxBindResult = RxBindResult::OK;
            break;
        case MSP2_MCU_INFO:
            parseMcuInfo(payload, len);
            break;
        case MSP_STATUS:
        case MSP_STATUS_EX:
            parseStatus(payload, len);
            break;
        case MSP_BATTERY_STATE:
            parseBatteryState(payload, len);
            break;
        case MSP_ANALOG:
            parseAnalog(payload, len);
            break;
        case MSP_VTX_CONFIG:
            parseVtxConfig(payload, len);
            break;
        case MSP_DATAFLASH_SUMMARY:
            parseDataflashSummary(payload, len);
            break;
        case MSP_RAW_GPS:
            parseRawGps(payload, len);
            break;
        case MSP_GPSSVINFO:
            parseGpsSvInfo(payload, len);
            break;
        case MSP_GPSSTATISTICS:
            parseGpsStats(payload, len);
            break;
        case MSP_RC:
            parseRc(payload, len);
            break;
        case MSP_BOXIDS:
            parseBoxIds(payload, len);
            break;
        case MSP_RAW_IMU:
            parseRawImu(payload, len);
            break;
        case MSP_ATTITUDE:
            parseAttitude(payload, len);
            break;
        case MSP_CF_SERIAL_CONFIG:
            parseSerialConfigV1(payload, len);
            break;
        case MSP2_COMMON_SERIAL_CONFIG:
            parseSerialConfigV2(payload, len);
            break;
        case MSP_ADVANCED_CONFIG:
            parseAdvancedConfig(payload, len);
            break;
        case MSP_RX_CONFIG:
            parseRxConfig(payload, len);
            break;
        default:
            break;
    }
}

void MspTelemetry::parseFcVariant(const uint8_t* payload, uint16_t len) {
    if (len >= 4) {
        copySafeAscii(_fcVariant, sizeof(_fcVariant), payload, 4);
    }
}

void MspTelemetry::parseFcVersion(const uint8_t* payload, uint16_t len) {
    if (len < 3) {
        return;
    }
    const uint8_t maj = payload[0];
    const uint8_t min = payload[1];
    const uint8_t pat = payload[2];

    if (maj >= 24 && maj <= 99) {
        snprintf(_fcVersion, sizeof(_fcVersion), "BF 20%u.%u.%u", maj, min, pat);
    } else {
        snprintf(_fcVersion, sizeof(_fcVersion), "BF %u.%u.%u", maj, min, pat);
    }
    _hasFcVersion = true;
}

void MspTelemetry::parseBoardInfo(const uint8_t* payload, uint16_t len) {
    if (len < 4) {
        return;
    }

    // Fallback: 4-char board identifier (e.g. "BEFH")
    char boardId[8] = {};
    copySafeAscii(boardId, sizeof(boardId), payload, 4);

    if (len >= 9) {
        size_t pos = 8;
        const uint8_t targetLen = payload[pos++];
        if (targetLen > 0 && pos + targetLen <= len) {
            copySafeAscii(_fcTarget, sizeof(_fcTarget), payload + pos, targetLen);
            _hasFcTarget = (_fcTarget[0] != '\0');
        }
        pos += targetLen;

        // Board name (length-prefixed)
        if (pos < len) {
            uint8_t boardNameLen = payload[pos++];
            if (!_hasFcTarget && boardNameLen > 0 && pos + boardNameLen <= len) {
                copySafeAscii(_fcTarget, sizeof(_fcTarget), payload + pos, boardNameLen);
                _hasFcTarget = (_fcTarget[0] != '\0');
            }
            pos += boardNameLen;
        }

        // Manufacturer ID (length-prefixed)
        if (pos < len) {
            uint8_t mfrLen = payload[pos++];
            pos += mfrLen;
        }

        // 32-byte signature followed by mcuTypeId
        if (pos + 32 < len) {
            pos += 32;
            uint8_t mcuId = payload[pos];
            if (!_hasFcMcu && mcuId != 254 && mcuId != 255) {
                const char* mcuName = mcuIdToName(mcuId);
                if (mcuName[0] != '\0') {
                    snprintf(_fcMcu, sizeof(_fcMcu), "%s", mcuName);
                    _hasFcMcu = true;
                }
            }
        }
    }

    if (!_hasFcTarget && boardId[0] != '\0') {
        snprintf(_fcTarget, sizeof(_fcTarget), "%s", boardId);
        _hasFcTarget = true;
    }
}

void MspTelemetry::parseMcuInfo(const uint8_t* payload, uint16_t len) {
    // MSP2_MCU_INFO: [u8 mcuId, u8 nameLen, char name[nameLen]]
    if (len < 2) {
        return;
    }
    const uint8_t mcuId = payload[0];
    const uint8_t strLen = payload[1];
    if (strLen > 0 && static_cast<uint16_t>(2 + strLen) <= len) {
        copySafeAscii(_fcMcu, sizeof(_fcMcu), payload + 2, strLen);
        if (_fcMcu[0] != '\0') {
            _hasFcMcu = true;
            return;
        }
    }
    const char* fallback = mcuIdToName(mcuId);
    if (fallback[0] != '\0') {
        snprintf(_fcMcu, sizeof(_fcMcu), "%s", fallback);
        _hasFcMcu = true;
    }
}

void MspTelemetry::parseStatus(const uint8_t* payload, uint16_t len) {
    const uint32_t nowMs = millis();

    if (len >= 11) {
        _cycleTimeUs   = readU16Le(payload + 0);
        _i2cErrors     = readU16Le(payload + 2);
        _activeSensors = readU16Le(payload + 4);
        _flightModeFlags = static_cast<uint64_t>(readU32Le(payload + 6));
        _pidProfile    = payload[10];
    }

    if (len >= 13) {
        uint16_t cpu = readU16Le(payload + 11);
        if (cpu <= 100) {
            _cpuLoadPct = cpu;
            _hasCpu = true;
            _lastCpuMs = nowMs;
        }
    }

    if (len >= 15) {
        _rateProfile = payload[14];
    }

    if (len < 21) {
        return;
    }

    const uint16_t extraBytes = payload[15];
    for (uint16_t i = 0; i < extraBytes && i < 4 && (16u + i) < len; ++i) {
        _flightModeFlags |= (static_cast<uint64_t>(payload[16u + i]) << (32u + i * 8u));
    }

    const uint16_t flagsOffset = static_cast<uint16_t>(17 + extraBytes);
    if (static_cast<uint32_t>(flagsOffset) + 4 <= len) {
        _armingDisableFlags = readU32Le(payload + flagsOffset);
        // Betaflight runtime_config.h: ARMING_DISABLED_RX_FAILSAFE = (1 << 2) ("RXLOSS")
        _rxFailsafe = (_armingDisableFlags & (1UL << 2)) != 0;
        _hasRxState = true;
        _lastRxStateMs = nowMs;
    }

    const uint16_t tempOffset = static_cast<uint16_t>(22 + extraBytes);
    if (static_cast<uint32_t>(tempOffset) + 2 > len) {
        return;
    }

    const int16_t tempC = static_cast<int16_t>(readU16Le(payload + tempOffset));
    if (tempC > -40 && tempC != 0 && tempC < 150) {
        _tempC = tempC;
        _hasTemp = true;
        _lastTempMs = nowMs;
    }
}

void MspTelemetry::parseBatteryState(const uint8_t* payload, uint16_t len) {
    if (len < 4) {
        return;
    }

    _cellCount = payload[0];
    float volts = static_cast<float>(payload[3]) * 0.1f;
    if (len >= 8) {
        _mahDrawn = readU16Le(payload + 4);
        _currentA = static_cast<float>(static_cast<int16_t>(readU16Le(payload + 6))) * 0.01f;
    }
    if (len >= 11) {
        uint16_t vbatCv = readU16Le(payload + 9);
        if (vbatCv > 0) {
            volts = static_cast<float>(vbatCv) * 0.01f;
        }
    }

    _vbatV = volts;
    _hasVbat = true;
    _lastVbatMs = millis();
}

void MspTelemetry::parseAnalog(const uint8_t* payload, uint16_t len) {
    if (len < 1) {
        return;
    }

    float volts = static_cast<float>(payload[0]) * 0.1f;
    if (len >= 7) {
        _mahDrawn = readU16Le(payload + 1);
        _rssiRaw  = readU16Le(payload + 3);
        _currentA = static_cast<float>(static_cast<int16_t>(readU16Le(payload + 5))) * 0.01f;
    }
    if (len >= 9) {
        uint16_t vbatCv = readU16Le(payload + 7);
        if (vbatCv > 0) {
            volts = static_cast<float>(vbatCv) * 0.01f;
        }
    }

    _vbatV = volts;
    _hasVbat = true;
    _lastVbatMs = millis();
}

void MspTelemetry::parseVtxConfig(const uint8_t* payload, uint16_t len) {
    if (len < 7) {
        return;
    }

    const uint8_t vtxType = payload[0];
    const uint8_t band    = payload[1];
    const uint8_t channel = payload[2];
    const uint8_t power   = payload[3];
    const uint8_t pitMode = payload[4];
    const uint16_t freq   = readU16Le(payload + 5);

    _vtxPitMode = (pitMode != 0);

    static constexpr char BAND_CHARS[] = {'?', 'A', 'B', 'E', 'F', 'R', 'L'};
    if (vtxType == 0 || vtxType == 0xFF) {
        snprintf(_vtxLabel, sizeof(_vtxLabel), "N/A");
    } else if (band >= 1 && band <= 6 && channel >= 1 && channel <= 8) {
        if (_vtxPitMode) {
            snprintf(_vtxLabel, sizeof(_vtxLabel), "%c%u PIT", BAND_CHARS[band], channel);
        } else {
            snprintf(_vtxLabel, sizeof(_vtxLabel), "%c%u P%u", BAND_CHARS[band], channel, power);
        }
    } else if (freq >= 5000 && freq <= 6100) {
        if (_vtxPitMode) {
            snprintf(_vtxLabel, sizeof(_vtxLabel), "%u PIT", freq);
        } else {
            snprintf(_vtxLabel, sizeof(_vtxLabel), "%u P%u", freq, power);
        }
    } else {
        snprintf(_vtxLabel, sizeof(_vtxLabel), "VTX P%u", power);
    }

    _hasVtx = true;
    _lastVtxMs = millis();
}

void MspTelemetry::parseDataflashSummary(const uint8_t* payload, uint16_t len) {
    if (len < 13) {
        return;
    }

    const uint8_t flags = payload[0];
    _flashReady      = (flags & 0x01) != 0;
    _flashSupported  = (flags & 0x02) != 0;
    _flashTotalBytes = readU32Le(payload + 5);
    _flashUsedBytes  = readU32Le(payload + 9);

    _hasFlash = true;
    _lastFlashMs = millis();
}

void MspTelemetry::parseRawGps(const uint8_t* payload, uint16_t len) {
    // MSP_RAW_GPS (106):
    // [0] fixType, [1] numSat, [2..5] lat(i32*1e7), [6..9] lon(i32*1e7),
    // [10..11] alt(i16 m), [12..13] speed(u16 cm/s), [14..15] groundCourse(u16 0.1 deg),
    // optional [16..17] pdop, [18..19] hdop, [20..21] vdop
    if (len < 16) {
        return;
    }
    _gpsFixType = payload[0]; // Betaflight STATE(GPS_FIX): 0 = no fix, 1+ = valid fix
    _gpsNumSat  = payload[1];
    if (_gpsNumSat > _gpsMaxSat) {
        _gpsMaxSat = _gpsNumSat;
    }

    if (_gpsFixType >= 1 && _gpsNumSat >= 4) {
        _gpsLatE7       = static_cast<int32_t>(readU32Le(payload + 2));
        _gpsLonE7       = static_cast<int32_t>(readU32Le(payload + 6));
        _gpsAltM        = static_cast<int16_t>(readU16Le(payload + 10));
        _gpsSpeedCmS    = readU16Le(payload + 12);
        _gpsCourseDeg10 = readU16Le(payload + 14);
    } else {
        _gpsLatE7       = 0;
        _gpsLonE7       = 0;
        _gpsAltM        = 0;
        _gpsSpeedCmS    = 0;
        _gpsCourseDeg10 = 0;
    }

    // Betaflight 4.5+/2026 appends pdop(16..17), hdop(18..19), vdop(20..21)
    if (_gpsFixType >= 1 || _gpsNumSat > 0) {
        if (len >= 20) {
            uint16_t hdop = readU16Le(payload + 18);
            if (hdop > 0 && hdop < 9999) _gpsHdopX100 = hdop;
        } else if (len >= 18) {
            uint16_t pdop = readU16Le(payload + 16);
            if (pdop > 0 && pdop < 9999) _gpsHdopX100 = pdop;
        }
    } else {
        _gpsHdopX100 = 0;
    }

    _hasGps = true;
    _lastGpsMs = millis();
}

void MspTelemetry::parseGpsSvInfo(const uint8_t* payload, uint16_t len) {
    // MSP_GPSSVINFO (164): [u8 numCh, numCh * (u8 chn, u8 svid, u8 quality, u8 cno)]
    if (len < 1) {
        return;
    }
    const uint8_t reported = payload[0];
    const uint16_t maxByLen = static_cast<uint16_t>((len - 1) / 4);
    uint8_t count = (reported < maxByLen) ? reported : static_cast<uint8_t>(maxByLen);
    if (count > MAX_GPS_SATS) {
        count = MAX_GPS_SATS;
    }

    uint8_t outIdx = 0;
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t* rec = payload + 1 + (i * 4);
        const uint8_t chn     = rec[0];
        const uint8_t svid    = rec[1];
        const uint8_t quality = rec[2];
        const uint8_t cno     = rec[3];
        if (svid == 0 && cno == 0 && quality == 0) {
            continue;
        }
        _gpsSats[outIdx].chn     = chn;
        _gpsSats[outIdx].svid    = svid;
        _gpsSats[outIdx].quality = quality;
        _gpsSats[outIdx].cno     = cno;
        outIdx++;
    }
    _gpsSatCount = outIdx;
    _hasGpsSvInfo = true;
    _lastGpsSvMs = millis();
}

void MspTelemetry::parseGpsStats(const uint8_t* payload, uint16_t len) {
    // MSP_GPSSTATISTICS (166): lastMsgDt(u16), errors(u32), timeouts(u32), packetCount(u32), hdop(u16)
    if (len < 16) {
        return;
    }
    _gpsLastMsgDtMs = readU16Le(payload + 0);
    _gpsErrors      = readU32Le(payload + 2);
    _gpsTimeouts    = readU32Le(payload + 6);
    _gpsPackets     = readU32Le(payload + 10);
    uint16_t hdop   = readU16Le(payload + 14);
    if (hdop > 0 && hdop < 9999) {
        _gpsHdopX100 = hdop;
    }
    _hasGpsStats = true;
    _lastGpsStatsMs = millis();
}

void MspTelemetry::parseRc(const uint8_t* payload, uint16_t len) {
    uint8_t count = static_cast<uint8_t>(len / 2);
    if (count > MAX_RC_CHANNELS) {
        count = MAX_RC_CHANNELS;
    }
    for (uint8_t i = 0; i < count; ++i) {
        _rcChannels[i] = readU16Le(payload + (i * 2));
    }
    _rcCount = count;
    _hasRc = (count > 0);
    _lastRcMs = millis();
}

void MspTelemetry::parseBoxIds(const uint8_t* payload, uint16_t len) {
    uint8_t count = (len > MAX_BOX_IDS) ? MAX_BOX_IDS : static_cast<uint8_t>(len);
    for (uint8_t i = 0; i < count; ++i) {
        _boxIds[i] = payload[i];
    }
    _boxIdCount = count;
    _hasBoxIds = (count > 0);
}

void MspTelemetry::parseRawImu(const uint8_t* payload, uint16_t len) {
    if (len < 12) {
        return;
    }
    _accRaw[0]  = static_cast<int16_t>(readU16Le(payload + 0));
    _accRaw[1]  = static_cast<int16_t>(readU16Le(payload + 2));
    _accRaw[2]  = static_cast<int16_t>(readU16Le(payload + 4));
    _gyroRaw[0] = static_cast<int16_t>(readU16Le(payload + 6));
    _gyroRaw[1] = static_cast<int16_t>(readU16Le(payload + 8));
    _gyroRaw[2] = static_cast<int16_t>(readU16Le(payload + 10));
    _hasImu = true;
    _lastImuMs = millis();
}

void MspTelemetry::parseAttitude(const uint8_t* payload, uint16_t len) {
    if (len < 6) {
        return;
    }
    _attRoll10  = static_cast<int16_t>(readU16Le(payload + 0));
    _attPitch10 = static_cast<int16_t>(readU16Le(payload + 2));
    _attYaw     = static_cast<int16_t>(readU16Le(payload + 4));
    _hasAtt = true;
    _lastAttMs = millis();
}

void MspTelemetry::parseSerialConfigV1(const uint8_t* payload, uint16_t len) {
    // Legacy MSP_CF_SERIAL_CONFIG (54): 7 bytes per port [id(u8), funcMask(u16), 4x baud(u8)]
    uint8_t count = static_cast<uint8_t>(len / 7);
    if (count > MAX_SERIAL_PORTS) {
        count = MAX_SERIAL_PORTS;
    }
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t* rec = payload + (i * 7);
        _serialPorts[i].id = rec[0];
        _serialPorts[i].funcMask = readU16Le(rec + 1);
    }
    _serialCount = count;
    _hasSerialCfg = (count > 0);
}

void MspTelemetry::parseSerialConfigV2(const uint8_t* payload, uint16_t len) {
    // MSP2_COMMON_SERIAL_CONFIG (0x1009): count(u8), then per port [id(u8), funcMask(u32), 4x baud(u8)]
    if (len < 1 || payload[0] == 0) {
        return;
    }
    uint8_t count = payload[0];
    const uint16_t recSize = static_cast<uint16_t>((len - 1) / count); // tolerate future record extensions
    if (recSize < 5) {
        return;
    }
    if (count > MAX_SERIAL_PORTS) {
        count = MAX_SERIAL_PORTS;
    }
    for (uint8_t i = 0; i < count; ++i) {
        const uint8_t* rec = payload + 1 + (i * recSize);
        _serialPorts[i].id = rec[0];
        _serialPorts[i].funcMask = readU32Le(rec + 1);
    }
    _serialCount = count;
    _hasSerialCfg = (count > 0);
}

void MspTelemetry::parseAdvancedConfig(const uint8_t* payload, uint16_t len) {
    if (len < 4) {
        return;
    }
    _gyroDenom     = payload[0];
    _pidDenom      = payload[1];
    _motorProtocol = payload[3];
    _hasAdvCfg     = true;
}

void MspTelemetry::parseRxConfig(const uint8_t* payload, uint16_t len) {
    if (len < 1) {
        return;
    }
    _serialRxProvider = payload[0];
    _hasRxCfg = true;
}
