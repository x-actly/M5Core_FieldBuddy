#pragma once

#include "config.h"

#include <FS.h>
#include <SD.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/stream_buffer.h>
#include <stdint.h>

class SdManager {
public:
    SdManager() = default;

    bool begin(bool debugLogEnabled);
    bool mount();
    void unmount();

    // Format inserted MicroSD card directly to FAT32 (handles unformatted / exFAT cards)
    bool formatFat32(char* errOut = nullptr, size_t errSize = 0);

    bool isMounted() const { return _mounted; }
    uint64_t getTotalBytes() const { return _totalBytes; }
    uint64_t getUsedBytes() const { return _usedBytes; }
    uint64_t getFreeBytes() const { return (_totalBytes > _usedBytes) ? (_totalBytes - _usedBytes) : 0; }
    uint16_t getBlackboxFileCount() const { return _bblCount; }
    uint32_t getLogFileSize() const { return _logSize; }
    const char* getCardTypeName() const { return _cardType; }
    const char* getLastError() const { return _lastError; }

    void refreshStats();

    // Next sequential filename e.g. /blackbox/BF_0001_2026-12-31_MyQuad.BBL
    // date and quadName are optional ("" = left out); unsafe characters are replaced
    bool makeNextBlackboxPath(char* outPath, size_t outSize, const char* date, const char* quadName);

    // True if the file is readable on the currently inserted card with at least minBytes
    bool hasFile(const char* path, uint32_t minBytes);

    // Thread-safe debug logging (can be called from any task; flushed to SD on main loop)
    // Also retains the most recent ~6 KB in RAM for live Web-UI viewing even without an SD card.
    void setDebugLogEnabled(bool enabled) { _debugEnabled = enabled; }
    bool isDebugLogEnabled() const { return _debugEnabled; }
    void logf(const char* tag, const char* fmt, ...);
    void flushLogs(bool deferForBle = false);
    void clearDebugLog();
    void clearRamLogs();
    size_t copyRecentLogs(char* outBuf, size_t outSize) const;
    uint32_t getDroppedLogLines() const { return _droppedLines; }

private:
    void ensureDirectories();
    void ensureSpiReady();

    StreamBufferHandle_t _logQueue = nullptr;
    SemaphoreHandle_t _logWriteMutex = nullptr; // Stream buffers only support a single writer
    bool _spiInited = false;
    bool _mounted = false;
    bool _debugEnabled = true;

    uint64_t _totalBytes = 0;
    uint64_t _usedBytes = 0;
    uint16_t _bblCount = 0;
    uint32_t _logSize = 0;
    uint32_t _lastFlushMs = 0;
    volatile uint32_t _droppedLines = 0;

    static constexpr size_t RAM_RING_SIZE = 6144;
    mutable portMUX_TYPE _ringMux = portMUX_INITIALIZER_UNLOCKED;
    char _ramRing[RAM_RING_SIZE] = {};
    size_t _ringHead = 0;
    size_t _ringUsed = 0;

    char _cardType[12] = "NONE";
    char _lastError[48] = "Keine SD-Karte";
};
