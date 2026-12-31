#include "blackbox_dl.h"
#include "device_clock.h"
#include "msp_telemetry.h"
#include "sd_manager.h"
#include "usb_cdc_host.h"

#include <Arduino.h>
#include <SD.h>
#include <stdio.h>
#include <string.h>

namespace {

constexpr uint16_t MSP_DATAFLASH_SUMMARY = 70;
constexpr uint16_t MSP_DATAFLASH_READ    = 71;
constexpr uint16_t MSP_DATAFLASH_ERASE   = 72;
constexpr uint16_t MSP_STATUS            = 101;
constexpr uint16_t MSP_STATUS_EX         = 150;

constexpr uint16_t CHUNK_SIZE         = 4096;
constexpr uint32_t CHUNK_TIMEOUT_MS   = 1500;
constexpr uint32_t TEMP_POLL_INT_MS   = 2000;
constexpr uint32_t TEMP_TIMEOUT_MS    = 300;
constexpr uint8_t  MAX_CHUNK_RETRIES  = 6;
constexpr uint32_t ERASE_POLL_MS      = 500;
constexpr uint32_t ERASE_TIMEOUT_MS   = 45000;

uint16_t readU16Le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint32_t readU32Le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

} // namespace

uint8_t BlackboxDownloader::crc8DvbS2(uint8_t crc, uint8_t a) {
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

void BlackboxDownloader::resetRxParser() {
    _rxState = RxState::IDLE;
    _rxCmd = 0;
    _rxLen = 0;
    _rxIdx = 0;
    _rxCrc = 0;
}

uint8_t BlackboxDownloader::getProgressPct() const {
    if (_totalBytes == 0) {
        return 0;
    }
    uint64_t pct = (static_cast<uint64_t>(_offset) * 100ULL) / _totalBytes;
    if (pct > 100) {
        pct = 100;
    }
    return static_cast<uint8_t>(pct);
}

void BlackboxDownloader::clearResult() {
    if (!isBusy()) {
        _state = BlackboxState::IDLE;
        snprintf(_statusMsg, sizeof(_statusMsg), "Bereit");
    }
}

void BlackboxDownloader::sendReadRequest(UsbCdcHost& usb, uint32_t addr, uint16_t length) {
    // MSP v2 request: $X< flag(0) cmd(71) len(7) [addr:u32, len:u16, allowComp:u8=0] crc8
    uint8_t frame[16];
    frame[0] = '$';
    frame[1] = 'X';
    frame[2] = '<';
    frame[3] = 0; // flag
    frame[4] = static_cast<uint8_t>(MSP_DATAFLASH_READ & 0xFF);
    frame[5] = static_cast<uint8_t>(MSP_DATAFLASH_READ >> 8);
    frame[6] = 7; // payload len lo
    frame[7] = 0; // payload len hi

    frame[8]  = static_cast<uint8_t>(addr & 0xFF);
    frame[9]  = static_cast<uint8_t>((addr >> 8) & 0xFF);
    frame[10] = static_cast<uint8_t>((addr >> 16) & 0xFF);
    frame[11] = static_cast<uint8_t>((addr >> 24) & 0xFF);
    frame[12] = static_cast<uint8_t>(length & 0xFF);
    frame[13] = static_cast<uint8_t>((length >> 8) & 0xFF);
    frame[14] = 0; // uncompressed raw .BBL bytes

    uint8_t crc = 0;
    for (int i = 3; i < 15; ++i) {
        crc = crc8DvbS2(crc, frame[i]);
    }
    frame[15] = crc;

    usb.write(frame, sizeof(frame), pdMS_TO_TICKS(20));
    _lastReqMs = millis();
}

void BlackboxDownloader::sendEraseRequest(UsbCdcHost& usb) {
    const uint8_t req[6] = {'$', 'M', '<', 0, static_cast<uint8_t>(MSP_DATAFLASH_ERASE),
                            static_cast<uint8_t>(MSP_DATAFLASH_ERASE)};
    usb.write(req, sizeof(req), pdMS_TO_TICKS(20));
    _lastReqMs = millis();
}

void BlackboxDownloader::sendSummaryRequest(UsbCdcHost& usb) {
    const uint8_t req[6] = {'$', 'M', '<', 0, static_cast<uint8_t>(MSP_DATAFLASH_SUMMARY),
                            static_cast<uint8_t>(MSP_DATAFLASH_SUMMARY)};
    usb.write(req, sizeof(req), pdMS_TO_TICKS(20));
    _lastReqMs = millis();
}

void BlackboxDownloader::sendStatusRequest(UsbCdcHost& usb) {
    const uint8_t req[6] = {'$', 'M', '<', 0, static_cast<uint8_t>(MSP_STATUS_EX),
                            static_cast<uint8_t>(MSP_STATUS_EX)};
    usb.write(req, sizeof(req), pdMS_TO_TICKS(20));
    _lastReqMs = millis();
    _lastTempReqMs = _lastReqMs;
    _awaitingTemp = true;
}

void BlackboxDownloader::requestNextChunk(UsbCdcHost& usb) {
    uint32_t rem = (_totalBytes > _offset) ? (_totalBytes - _offset) : 0;
    uint16_t nextLen = (rem < CHUNK_SIZE) ? static_cast<uint16_t>(rem) : CHUNK_SIZE;
    if (nextLen == 0) {
        nextLen = CHUNK_SIZE;
    }
    _awaitingTemp = false;
    sendReadRequest(usb, _offset, nextLen);
}

bool BlackboxDownloader::isBackedUp(SdManager& sd, uint32_t flashUsedBytes) const {
    return _backedUpBytes > 0 && flashUsedBytes == _backedUpBytes &&
           sd.hasFile(_filePath, _backedUpBytes);
}

bool BlackboxDownloader::takeEraseAfterDownload() {
    const bool wanted = _eraseAfter && _state == BlackboxState::DONE;
    _eraseAfter = false;
    return wanted;
}

bool BlackboxDownloader::startDownload(UsbCdcHost& usb, SdManager& sd, uint32_t totalBytes, const char* quadName,
                                       bool eraseAfter) {
    if (isBusy()) {
        return false;
    }
    _backedUpBytes = 0;
    _eraseAfter = false;
    if (!usb.isConnected()) {
        finishError(&sd, "Kein FC verbunden");
        return false;
    }
    if (!sd.isMounted()) {
        finishError(&sd, "Keine SD-Karte gemountet");
        return false;
    }
    if (totalBytes == 0) {
        finishError(&sd, "FC Flash ist leer (0 B)");
        return false;
    }
    if (sd.getFreeBytes() < static_cast<uint64_t>(totalBytes) + 65536ULL) {
        finishError(&sd, "Zu wenig Platz auf SD");
        return false;
    }

    char date[12];
    DeviceClock::formatDate(date, sizeof(date));
    if (!sd.makeNextBlackboxPath(_filePath, sizeof(_filePath), date, quadName)) {
        finishError(&sd, "Kein Dateiname frei");
        return false;
    }

    // Belt-and-suspenders guard: never overwrite an existing Blackbox file on SD
    if (SD.exists(_filePath)) {
        finishError(&sd, "Datei existiert bereits!");
        return false;
    }

    _file = SD.open(_filePath, FILE_WRITE);
    if (!_file) {
        finishError(&sd, "SD-Datei oeffnen fehlgeschl.");
        return false;
    }
    _fileCreatedByUs = true;

    usb.clearBuffers();
    resetRxParser();

    _state = BlackboxState::DOWNLOADING;
    _eraseAfter = eraseAfter;
    _offset = 0;
    _totalBytes = totalBytes;
    _lastFlushOffset = 0;
    _startMs = millis();
    _lastTempReqMs = _startMs;
    _awaitingTemp = false;
    _retries = 0;
    _lastReplyEmpty = false;
    _speedKbps = 0.0f;

    snprintf(_statusMsg, sizeof(_statusMsg), "Lade %.7s...", _filePath + 10); // "BF_0013": the full name does not fit on the display
    sd.logf("BBL", "Download gestartet: %s (%lu B)", _filePath, static_cast<unsigned long>(totalBytes));

    uint16_t firstLen = (totalBytes < CHUNK_SIZE) ? static_cast<uint16_t>(totalBytes) : CHUNK_SIZE;
    sendReadRequest(usb, 0, firstLen);
    return true;
}

bool BlackboxDownloader::startErase(UsbCdcHost& usb, SdManager& sd) {
    if (isBusy()) {
        return false;
    }
    if (!usb.isConnected()) {
        finishError(&sd, "Kein FC verbunden");
        return false;
    }

    usb.clearBuffers();
    resetRxParser();

    _state = BlackboxState::ERASING;
    _backedUpBytes = 0;
    _eraseAfter = false;
    _offset = 0;
    _totalBytes = 0;
    _startMs = millis();
    _lastTempReqMs = _startMs;
    _awaitingTemp = false;
    _retries = 0;
    snprintf(_statusMsg, sizeof(_statusMsg), "Loesche FC Dataflash...");
    sd.logf("BBL", "FC Dataflash Erase gestartet");

    sendEraseRequest(usb);
    return true;
}

void BlackboxDownloader::cancel(SdManager* sd) {
    if (!isBusy()) {
        return;
    }

    if (_file) {
        _file.close();
        if (_fileCreatedByUs && _filePath[0]) {
            SD.remove(_filePath);
        }
    }
    _fileCreatedByUs = false;

    _state = BlackboxState::CANCELED;
    _eraseAfter = false;
    snprintf(_statusMsg, sizeof(_statusMsg), "Abgebrochen");
    if (sd) {
        sd->refreshStats();
        sd->logf("BBL", "Vorgang vom Benutzer abgebrochen");
    }
}

void BlackboxDownloader::finishError(SdManager* sd, const char* msg) {
    if (_file) {
        _file.close();
        if (_fileCreatedByUs && _filePath[0]) {
            SD.remove(_filePath);
        }
    }
    _fileCreatedByUs = false;

    _state = BlackboxState::ERROR;
    _eraseAfter = false;
    snprintf(_statusMsg, sizeof(_statusMsg), "%s", msg ? msg : "Fehler");
    if (sd) {
        sd->refreshStats();
        sd->logf("BBL", "Fehler: %s", _statusMsg);
    }
}

void BlackboxDownloader::handleReadReply(const uint8_t* payload, uint16_t len, UsbCdcHost& usb, SdManager& sd) {
    if (_state != BlackboxState::DOWNLOADING || len < 4) {
        return;
    }

    const uint32_t respAddr = readU32Le(payload);
    if (respAddr != _offset) {
        return; // Stale or out-of-order block
    }

    const uint8_t* dataPtr = nullptr;
    uint16_t dataLen = 0;

    // Modern Betaflight (>=4.1) 7-byte header: u32 addr, u16 dataSize, u8 isCompressed
    if (len >= 7) {
        uint16_t hdrDataSize = readU16Le(payload + 4);
        uint8_t isCompressed = payload[6];
        if (isCompressed == 0 && static_cast<uint32_t>(hdrDataSize) + 7 == len) {
            dataPtr = payload + 7;
            dataLen = hdrDataSize;
        }
    }

    // Legacy 4-byte header fallback (u32 addr + raw data)
    if (!dataPtr) {
        dataPtr = payload + 4;
        dataLen = static_cast<uint16_t>(len - 4);
    }

    if (dataLen > 0) {
        size_t written = _file.write(dataPtr, dataLen);
        if (written != dataLen) {
            finishError(&sd, "SD-Schreibfehler!");
            return;
        }
        _offset += dataLen;
        _retries = 0;
        _lastReplyEmpty = false;

        uint32_t elapsedMs = millis() - _startMs;
        if (elapsedMs > 50) {
            _speedKbps = (static_cast<float>(_offset) / 1024.0f) / (static_cast<float>(elapsedMs) / 1000.0f);
        }

        if (_offset - _lastFlushOffset >= 65536) {
            _file.flush();
            _lastFlushOffset = _offset;
        }
    }

    // 0 bytes before the expected end is NOT a complete log (e.g. flash busy).
    // Let the chunk timeout in poll() pace the retries and eventually report an error.
    if (dataLen == 0 && _offset < _totalBytes) {
        _lastReplyEmpty = true;
        return;
    }

    if (_offset >= _totalBytes) {
        _file.flush();
        _file.close();
        _fileCreatedByUs = false;
        _state = BlackboxState::DONE;
        _backedUpBytes = _totalBytes;
        snprintf(_statusMsg, sizeof(_statusMsg), "Gespeichert: %.7s", _filePath + 10);
        sd.refreshStats();
        sd.logf("BBL", "Download fertig: %s (%lu B, %.1f KB/s)",
                _filePath, static_cast<unsigned long>(_offset), _speedKbps);
        return;
    }

    // Interleave a 6-byte MSP_STATUS_EX request every ~2s so live FC temperature stays updated!
    if (millis() - _lastTempReqMs >= TEMP_POLL_INT_MS) {
        sendStatusRequest(usb);
    } else {
        requestNextChunk(usb);
    }
}

void BlackboxDownloader::handleSummaryReply(const uint8_t* payload, uint16_t len, SdManager& sd, MspTelemetry& telem) {
    if (_state != BlackboxState::ERASING || len < 13) {
        return;
    }

    const uint8_t flags = payload[0];
    const bool ready = (flags & 0x01) != 0;
    const uint32_t used = readU32Le(payload + 9);

    if (ready && used == 0) {
        _state = BlackboxState::DONE;
        snprintf(_statusMsg, sizeof(_statusMsg), "FC Dataflash geleert!");
        sd.logf("BBL", "FC Dataflash erfolgreich geleert (%lu ms)",
                static_cast<unsigned long>(millis() - _startMs));
        // Also let telemetry know flash is now empty by feeding a synthetic v1 frame? Better: main/telem updates on next poll.
        (void)telem;
    }
}

bool BlackboxDownloader::processRxByte(uint8_t b, UsbCdcHost& usb, SdManager& sd, MspTelemetry& telem) {
    switch (_rxState) {
        case RxState::IDLE:
            if (b == '$') {
                _rxState = RxState::DOLLAR;
            }
            break;

        case RxState::DOLLAR:
            if (b == 'M') {
                _rxState = RxState::V1_DIR;
            } else if (b == 'X') {
                _rxState = RxState::V2_DIR;
            } else if (b != '$') {
                _rxState = RxState::IDLE;
            }
            break;

        // MSP v1: $M> len cmd payload xor
        case RxState::V1_DIR:
            if (b == '>') {
                _rxState = RxState::V1_LEN;
            } else {
                _rxState = (b == '$') ? RxState::DOLLAR : RxState::IDLE;
            }
            break;

        case RxState::V1_LEN:
            _rxLen = b;
            _rxCrc = b;
            _rxState = RxState::V1_CMD;
            break;

        case RxState::V1_CMD:
            _rxCmd = b;
            _rxCrc ^= b;
            _rxIdx = 0;
            if (_rxLen == 0) {
                _rxState = RxState::V1_CRC;
            } else if (_rxLen <= sizeof(_rxBuf)) {
                _rxState = RxState::V1_PAYLOAD;
            } else {
                _rxState = RxState::IDLE;
            }
            break;

        case RxState::V1_PAYLOAD:
            _rxBuf[_rxIdx++] = b;
            _rxCrc ^= b;
            if (_rxIdx >= _rxLen) {
                _rxState = RxState::V1_CRC;
            }
            break;

        case RxState::V1_CRC:
            if (b == _rxCrc) {
                if (_rxCmd == MSP_DATAFLASH_READ) {
                    handleReadReply(_rxBuf, _rxLen, usb, sd);
                    _rxState = RxState::IDLE;
                    return true;
                } else if (_rxCmd == MSP_DATAFLASH_SUMMARY) {
                    handleSummaryReply(_rxBuf, _rxLen, sd, telem);
                    _rxState = RxState::IDLE;
                    return true;
                } else if (_rxCmd == MSP_STATUS || _rxCmd == MSP_STATUS_EX) {
                    telem.updateFromStatusPayload(_rxBuf, _rxLen);
                    _rxState = RxState::IDLE;
                    if (_state == BlackboxState::DOWNLOADING && _awaitingTemp) {
                        requestNextChunk(usb);
                    }
                    return true;
                }
            }
            _rxState = RxState::IDLE;
            break;

        // MSP v2: $X> flag cmdLo cmdHi lenLo lenHi payload crc8
        case RxState::V2_DIR:
            if (b == '>') {
                _rxState = RxState::V2_FLAG;
            } else {
                _rxState = (b == '$') ? RxState::DOLLAR : RxState::IDLE;
            }
            break;

        case RxState::V2_FLAG:
            _rxCrc = crc8DvbS2(0, b);
            _rxState = RxState::V2_CMD_LO;
            break;

        case RxState::V2_CMD_LO:
            _rxCmd = b;
            _rxCrc = crc8DvbS2(_rxCrc, b);
            _rxState = RxState::V2_CMD_HI;
            break;

        case RxState::V2_CMD_HI:
            _rxCmd |= static_cast<uint16_t>(b) << 8;
            _rxCrc = crc8DvbS2(_rxCrc, b);
            _rxState = RxState::V2_LEN_LO;
            break;

        case RxState::V2_LEN_LO:
            _rxLen = b;
            _rxCrc = crc8DvbS2(_rxCrc, b);
            _rxState = RxState::V2_LEN_HI;
            break;

        case RxState::V2_LEN_HI:
            _rxLen |= static_cast<uint16_t>(b) << 8;
            _rxCrc = crc8DvbS2(_rxCrc, b);
            _rxIdx = 0;
            if (_rxLen == 0) {
                _rxState = RxState::V2_CRC;
            } else if (_rxLen <= sizeof(_rxBuf)) {
                _rxState = RxState::V2_PAYLOAD;
            } else {
                _rxState = RxState::IDLE;
            }
            break;

        case RxState::V2_PAYLOAD:
            _rxBuf[_rxIdx++] = b;
            _rxCrc = crc8DvbS2(_rxCrc, b);
            if (_rxIdx >= _rxLen) {
                _rxState = RxState::V2_CRC;
            }
            break;

        case RxState::V2_CRC:
            if (b == _rxCrc) {
                if (_rxCmd == MSP_DATAFLASH_READ) {
                    handleReadReply(_rxBuf, _rxLen, usb, sd);
                    _rxState = RxState::IDLE;
                    return true;
                } else if (_rxCmd == MSP_DATAFLASH_SUMMARY) {
                    handleSummaryReply(_rxBuf, _rxLen, sd, telem);
                    _rxState = RxState::IDLE;
                    return true;
                } else if (_rxCmd == MSP_STATUS || _rxCmd == MSP_STATUS_EX) {
                    telem.updateFromStatusPayload(_rxBuf, _rxLen);
                    _rxState = RxState::IDLE;
                    if (_state == BlackboxState::DOWNLOADING && _awaitingTemp) {
                        requestNextChunk(usb);
                    }
                    return true;
                }
            }
            _rxState = RxState::IDLE;
            break;
    }
    return false;
}

void BlackboxDownloader::poll(UsbCdcHost& usb, SdManager& sd, MspTelemetry& telem) {
    if (!isBusy()) {
        return;
    }

    if (!usb.isConnected()) {
        finishError(&sd, "FC Verbindung getrennt!");
        return;
    }

    // Drain up to 8 KB per loop iteration so UI stays responsive while keeping USB fast
    uint8_t tmp[512];
    for (int iter = 0; iter < 16 && isBusy(); ++iter) {
        size_t n = usb.read(tmp, sizeof(tmp), 0);
        if (n == 0) {
            break;
        }
        // Keep passive telemetry updated during erase summary replies
        if (_state == BlackboxState::ERASING) {
            telem.feedFromFc(tmp, n);
        }
        for (size_t i = 0; i < n && isBusy(); ++i) {
            processRxByte(tmp[i], usb, sd, telem);
        }
    }

    const uint32_t nowMs = millis();

    if (_state == BlackboxState::DOWNLOADING) {
        if (_awaitingTemp) {
            if (nowMs - _lastReqMs >= TEMP_TIMEOUT_MS) {
                // Don't stall Blackbox download if FC didn't answer status poll quickly
                resetRxParser();
                requestNextChunk(usb);
            }
        } else if (nowMs - _lastReqMs >= CHUNK_TIMEOUT_MS) {
            if (_retries >= MAX_CHUNK_RETRIES) {
                if (_lastReplyEmpty && _offset > 0) {
                    // Keep the partial file, but never report it as a finished download
                    _file.flush();
                    _file.close();
                    _fileCreatedByUs = false;
                    sd.logf("BBL", "Download unvollstaendig: %s (%lu von %lu B)", _filePath,
                            static_cast<unsigned long>(_offset), static_cast<unsigned long>(_totalBytes));
                    char msg[64];
                    snprintf(msg, sizeof(msg), "Unvollstaendig (%u%%) - FC nicht loeschen!",
                             static_cast<unsigned>(getProgressPct()));
                    finishError(&sd, msg);
                    return;
                }
                finishError(&sd, "MSP Timeout beim Lesen");
                return;
            }
            _retries++;
            sd.logf("BBL", "Chunk Timeout @ %lu (Retry %u/%u)",
                    static_cast<unsigned long>(_offset), _retries, MAX_CHUNK_RETRIES);
            resetRxParser();
            requestNextChunk(usb);
        }
    } else if (_state == BlackboxState::ERASING) {
        if (nowMs - _startMs >= ERASE_TIMEOUT_MS) {
            finishError(&sd, "Erase Timeout (>45s)");
            return;
        }
        if (nowMs - _lastReqMs >= ERASE_POLL_MS) {
            if (nowMs - _lastTempReqMs >= TEMP_POLL_INT_MS) {
                sendStatusRequest(usb);
                _awaitingTemp = false;
            } else {
                sendSummaryRequest(usb);
            }
        }
    }
}
