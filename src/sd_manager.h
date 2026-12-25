#pragma once

#include "config.h"

#include <FS.h>
#include <SD.h>
#include <freertos/FreeRTOS.h>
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

    // Next sequential filename e.g. /blackbox/BF_0001.BBL
    bool makeNextBlackboxPath(char* outPath, size_t outSize);

    // Thread-safe debug logging (can be called from any task; flushed to SD on main loop)
    void setDebugLogEnabled(bool enabled) { _debugEnabled = enabled; }
    bool isDebugLogEnabled() const { return _debugEnabled; }
    void logf(const char* tag, const char* fmt, ...);
    void flushLogs();
    void clearDebugLog();

private:
    void ensureDirectories();
    void ensureSpiReady();

    StreamBufferHandle_t _logQueue = nullptr;
    bool _spiInited = false;
    bool _mounted = false;
    bool _debugEnabled = true;

    uint64_t _totalBytes = 0;
    uint64_t _usedBytes = 0;
    uint16_t _bblCount = 0;
    uint32_t _logSize = 0;
    uint32_t _lastFlushMs = 0;

    char _cardType[12] = "NONE";
    char _lastError[48] = "Keine SD-Karte";
};
