#pragma once

#include <FS.h>
#include <stddef.h>
#include <stdint.h>

class UsbCdcHost;
class SdManager;
class MspTelemetry;

enum class BlackboxState : uint8_t {
    IDLE = 0,
    DOWNLOADING,
    ERASING,
    DONE,
    ERROR,
    CANCELED,
};

class BlackboxDownloader {
public:
    BlackboxDownloader() = default;

    bool startDownload(UsbCdcHost& usb, SdManager& sd, uint32_t totalBytes, const char* quadName,
                       bool eraseAfter = false);
    bool startErase(UsbCdcHost& usb, SdManager& sd);
    void cancel(SdManager* sd = nullptr);
    void clearResult();

    // Backup tracking: was exactly this FC flash content saved completely (and is the file still on SD)?
    bool isBackedUp(SdManager& sd, uint32_t flashUsedBytes) const;
    void forgetBackup() { _backedUpBytes = 0; } // e.g. FC unplugged: next one may be a different quad
    // One-shot: finished download was started with eraseAfter
    bool takeEraseAfterDownload();

    // Must be called from the main loop() task ONLY (writes directly to shared-SPI SD)
    void poll(UsbCdcHost& usb, SdManager& sd, MspTelemetry& telem);

    bool isBusy() const {
        return _state == BlackboxState::DOWNLOADING || _state == BlackboxState::ERASING;
    }
    BlackboxState getState() const { return _state; }
    uint32_t getBytesDone() const { return _offset; }
    uint32_t getTotalBytes() const { return _totalBytes; }
    uint8_t getProgressPct() const;
    float getSpeedKbps() const { return _speedKbps; }
    const char* getFilePath() const { return _filePath; }
    const char* getStatusMsg() const { return _statusMsg; }

private:
    enum class RxState : uint8_t {
        IDLE,
        DOLLAR,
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

    static uint8_t crc8DvbS2(uint8_t crc, uint8_t a);
    void resetRxParser();
    void sendReadRequest(UsbCdcHost& usb, uint32_t addr, uint16_t length);
    void sendEraseRequest(UsbCdcHost& usb);
    void sendSummaryRequest(UsbCdcHost& usb);
    void sendStatusRequest(UsbCdcHost& usb);
    void requestNextChunk(UsbCdcHost& usb);
    bool processRxByte(uint8_t b, UsbCdcHost& usb, SdManager& sd, MspTelemetry& telem);
    void handleReadReply(const uint8_t* payload, uint16_t len, UsbCdcHost& usb, SdManager& sd);
    void handleSummaryReply(const uint8_t* payload, uint16_t len, SdManager& sd, MspTelemetry& telem);
    void finishError(SdManager* sd, const char* msg);

    BlackboxState _state = BlackboxState::IDLE;
    File _file;
    bool _fileCreatedByUs = false;
    char _filePath[64] = "";
    char _statusMsg[64] = "Bereit";

    uint32_t _backedUpBytes = 0;
    bool _eraseAfter = false;

    uint32_t _offset = 0;
    uint32_t _totalBytes = 0;
    uint32_t _lastFlushOffset = 0;
    uint32_t _startMs = 0;
    uint32_t _lastReqMs = 0;
    uint32_t _lastTempReqMs = 0;
    bool _awaitingTemp = false;
    uint8_t _retries = 0;
    bool _lastReplyEmpty = false; // FC answered the current chunk with 0 bytes
    float _speedKbps = 0.0f;

    RxState _rxState = RxState::IDLE;
    uint16_t _rxCmd = 0;
    uint16_t _rxLen = 0;
    uint16_t _rxIdx = 0;
    uint8_t _rxCrc = 0;
    uint8_t _rxBuf[4300] = {};
};
