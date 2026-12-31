#include "sd_manager.h"

#include <Arduino.h>
#include <M5Unified.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <ff.h>
#include <sd_diskio.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include <diskio.h>
}

namespace {

constexpr size_t   LOG_QUEUE_BYTES  = 8192;
constexpr uint32_t MAX_LOG_BYTES    = 2UL * 1024UL * 1024UL; // Rotate at 2 MB
constexpr uint32_t LOG_FLUSH_INT_MS = 1200;

constexpr uint32_t SD_TRY_FREQS[] = {
    AppConfig::SD_SPI_FREQ_HZ, // 16 MHz
    8000000,                   // 8 MHz fallback
    4000000                    // 4 MHz safe fallback for picky 32GB+ cards
};

const char* cardTypeToStr(sdcard_type_t ct) {
    switch (ct) {
        case CARD_MMC:  return "MMC";
        case CARD_SD:   return "SD";
        case CARD_SDHC: return "SDHC";
        default:        return "NONE";
    }
}

} // namespace

bool SdManager::begin(bool debugLogEnabled) {
    _debugEnabled = debugLogEnabled;
    if (!_logWriteMutex) {
        _logWriteMutex = xSemaphoreCreateMutex();
    }
    if (!_logQueue && _logWriteMutex) {
        _logQueue = xStreamBufferCreate(LOG_QUEUE_BYTES, 1);
    }

    ensureSpiReady();
    bool ok = mount();
    if (ok) {
        logf("SYS", "Boot v%s | SD %s (%llu MB)",
             AppConfig::FW_VERSION,
             _cardType,
             static_cast<unsigned long long>(_totalBytes / (1024ULL * 1024ULL)));
    }
    return ok;
}

void SdManager::ensureSpiReady() {
    // Wait for any in-flight LCD DMA transfer to finish on CoreS3 shared SPI2
    M5.Display.waitDisplay();

    // Ensure LCD CS (GPIO 3) and SD CS (GPIO 4) are both deselected (HIGH)
    pinMode(AppConfig::SD_CS_PIN, OUTPUT);
    digitalWrite(AppConfig::SD_CS_PIN, HIGH);

    // Enable weak pull-up on shared MISO (GPIO 35) without detaching SPI matrix
    gpio_set_pull_mode(static_cast<gpio_num_t>(AppConfig::SD_MISO_PIN), GPIO_PULLUP_ONLY);

    if (!_spiInited) {
        int sck  = M5.getPin(m5::pin_name_t::sd_spi_sclk);
        int miso = M5.getPin(m5::pin_name_t::sd_spi_miso);
        int mosi = M5.getPin(m5::pin_name_t::sd_spi_mosi);
        int cs   = M5.getPin(m5::pin_name_t::sd_spi_cs);
        if (sck < 0)  sck  = AppConfig::SD_SCK_PIN;
        if (miso < 0) miso = AppConfig::SD_MISO_PIN;
        if (mosi < 0) mosi = AppConfig::SD_MOSI_PIN;
        if (cs < 0)   cs   = AppConfig::SD_CS_PIN;

        SPI.begin(sck, miso, mosi, cs);
        _spiInited = true;
    }
}

void SdManager::unmount() {
    if (_mounted) {
        flushLogs();
    }
    M5.Display.waitDisplay();
    SD.end();
    _mounted = false;
    _totalBytes = 0;
    _usedBytes = 0;
    _bblCount = 0;
    _logSize = 0;
    snprintf(_cardType, sizeof(_cardType), "NONE");
    digitalWrite(AppConfig::SD_CS_PIN, HIGH);
}

bool SdManager::mount() {
    ensureSpiReady();
    SD.end();
    _mounted = false;

    // Try mounting at 16 MHz -> 8 MHz -> 4 MHz
    bool ok = false;
    for (uint32_t freq : SD_TRY_FREQS) {
        M5.Display.waitDisplay();
        if (SD.begin(AppConfig::SD_CS_PIN, SPI, freq, "/sd", 5, false)) {
            if (SD.cardType() != CARD_NONE) {
                ok = true;
                break;
            }
            SD.end();
        }
        delay(20);
    }

    if (ok) {
        snprintf(_cardType, sizeof(_cardType), "%s", cardTypeToStr(SD.cardType()));
        _mounted = true;
        snprintf(_lastError, sizeof(_lastError), "Bereit (FAT32)");
        ensureDirectories();
        refreshStats();
        return true;
    }

    // Mount failed: run low-level SPI probe to distinguish "no card" vs "wrong filesystem (e.g. exFAT)"
    M5.Display.waitDisplay();
    uint8_t pdrv = sdcard_init(AppConfig::SD_CS_PIN, &SPI, 4000000);
    if (pdrv == 0xFF) {
        snprintf(_cardType, sizeof(_cardType), "NONE");
        snprintf(_lastError, sizeof(_lastError), "SPI Treiber Fehler");
        digitalWrite(AppConfig::SD_CS_PIN, HIGH);
        return false;
    }

    DSTATUS st = disk_initialize(pdrv);
    sdcard_type_t ct = sdcard_type(pdrv);

    if ((st & STA_NOINIT) || ct == CARD_NONE || ct == CARD_UNKNOWN) {
        sdcard_uninit(pdrv);
        snprintf(_cardType, sizeof(_cardType), "NONE");
        snprintf(_lastError, sizeof(_lastError), "Keine SD am SPI (Pin 4)");
        digitalWrite(AppConfig::SD_CS_PIN, HIGH);
        return false;
    }

    // Card IS physically detected via SPI! Check exact FatFs mount reason
    uint64_t bytes = static_cast<uint64_t>(sdcard_num_sectors(pdrv)) * 512ULL;
    double gb = static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0);
    snprintf(_cardType, sizeof(_cardType), "%s", cardTypeToStr(ct));

    FATFS* fs = static_cast<FATFS*>(calloc(1, sizeof(FATFS)));
    char drv[3] = {static_cast<char>('0' + pdrv), ':', '\0'};
    FRESULT fres = FR_INT_ERR;
    if (fs) {
        fres = f_mount(fs, drv, 1);
        f_mount(nullptr, drv, 0);
        free(fs);
    }
    sdcard_uninit(pdrv);
    digitalWrite(AppConfig::SD_CS_PIN, HIGH);

    if (fres == FR_NO_FILESYSTEM) {
        snprintf(_lastError, sizeof(_lastError), "%s %.1fGB: kein FAT32!", _cardType, gb);
    } else {
        snprintf(_lastError, sizeof(_lastError), "%s %.1fGB: FR=%d", _cardType, gb, static_cast<int>(fres));
    }
    return false;
}

void SdManager::ensureDirectories() {
    if (!_mounted) {
        return;
    }
    if (!SD.exists(AppConfig::SD_BLACKBOX_DIR)) {
        SD.mkdir(AppConfig::SD_BLACKBOX_DIR);
    }
    if (!SD.exists(AppConfig::SD_LOGS_DIR)) {
        SD.mkdir(AppConfig::SD_LOGS_DIR);
    }
}

void SdManager::refreshStats() {
    if (!_mounted) {
        _totalBytes = 0;
        _usedBytes = 0;
        _bblCount = 0;
        _logSize = 0;
        return;
    }

    M5.Display.waitDisplay();
    _totalBytes = SD.totalBytes();
    _usedBytes = SD.usedBytes();

    uint16_t count = 0;
    File dir = SD.open(AppConfig::SD_BLACKBOX_DIR);
    if (dir && dir.isDirectory()) {
        File entry = dir.openNextFile();
        while (entry) {
            if (!entry.isDirectory()) {
                String name = entry.name();
                name.toLowerCase();
                if (name.endsWith(".bbl")) {
                    count++;
                }
            }
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    }
    _bblCount = count;

    _logSize = 0;
    if (SD.exists(AppConfig::SD_DEBUG_LOG)) {
        File lf = SD.open(AppConfig::SD_DEBUG_LOG, FILE_READ);
        if (lf) {
            _logSize = static_cast<uint32_t>(lf.size());
            lf.close();
        }
    }
}

bool SdManager::formatFat32(char* errOut, size_t errSize) {
    ensureSpiReady();
    unmount();
    delay(40);
    M5.Display.waitDisplay();

    // Format at conservative 4 MHz SPI clock for maximum reliability
    uint8_t pdrv = sdcard_init(AppConfig::SD_CS_PIN, &SPI, 4000000);
    if (pdrv == 0xFF) {
        snprintf(_lastError, sizeof(_lastError), "SD Init fehlgeschlagen");
        if (errOut && errSize > 0) snprintf(errOut, errSize, "%s", _lastError);
        return false;
    }

    // Must initialize the physical disk BEFORE checking sdcard_type()!
    DSTATUS st = disk_initialize(pdrv);
    sdcard_type_t ct = sdcard_type(pdrv);
    if ((st & STA_NOINIT) || ct == CARD_NONE || ct == CARD_UNKNOWN) {
        sdcard_uninit(pdrv);
        snprintf(_lastError, sizeof(_lastError), "Keine SD am SPI (Pin 4)");
        if (errOut && errSize > 0) snprintf(errOut, errSize, "%s", _lastError);
        return false;
    }

    char drv[3] = {static_cast<char>('0' + pdrv), ':', '\0'};
    constexpr size_t WORK_LEN = 4096;
    BYTE* work = static_cast<BYTE*>(malloc(WORK_LEN));
    if (!work) {
        sdcard_uninit(pdrv);
        snprintf(_lastError, sizeof(_lastError), "Kein RAM fuer Format");
        if (errOut && errSize > 0) snprintf(errOut, errSize, "%s", _lastError);
        return false;
    }

    // Create MBR + FAT32 volume (32KB allocation unit for fast Blackbox writes)
    FRESULT res = f_mkfs(drv, FM_FAT32, 32768, work, WORK_LEN);
    if (res != FR_OK) {
        // Fallback: auto cluster size / FAT16/FAT32
        res = f_mkfs(drv, FM_ANY, 0, work, WORK_LEN);
    }

    free(work);
    sdcard_uninit(pdrv);
    delay(60);

    if (res != FR_OK) {
        snprintf(_lastError, sizeof(_lastError), "Format Fehler (FR=%d)", static_cast<int>(res));
        if (errOut && errSize > 0) snprintf(errOut, errSize, "%s", _lastError);
        return false;
    }

    if (!mount()) {
        snprintf(_lastError, sizeof(_lastError), "Mount nach Format fail");
        if (errOut && errSize > 0) snprintf(errOut, errSize, "%s", _lastError);
        return false;
    }

    logf("SD", "MicroSD erfolgreich als FAT32 formatiert (%llu MB)",
         static_cast<unsigned long long>(_totalBytes / (1024ULL * 1024ULL)));
    flushLogs();
    return true;
}

bool SdManager::makeNextBlackboxPath(char* outPath, size_t outSize, const char* date, const char* quadName) {
    if (!_mounted || !outPath || outSize < 56) {
        return false;
    }

    char suffix[32] = "";
    size_t n = 0;
    if (date && date[0]) {
        n = static_cast<size_t>(snprintf(suffix, sizeof(suffix), "_%.10s", date));
    }
    // Quad name: only characters that are safe in FAT file names, URLs and HTTP headers
    size_t added = 0;
    bool gap = false;
    for (const char* p = quadName ? quadName : ""; *p && added < 16; ++p) {
        const char c = *p;
        const bool ok = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (!ok) {
            gap = added > 0;
            continue;
        }
        if (added == 0) suffix[n++] = '_';
        if (gap) {
            suffix[n++] = '-';
            added++;
            gap = false;
        }
        suffix[n++] = c;
        added++;
    }
    suffix[n] = '\0';

    ensureDirectories();

    // Scan /blackbox to find the highest existing BF_XXXX*.BBL index so we NEVER
    // overwrite or collide with existing logs (even if earlier files were deleted).
    uint16_t maxIdx = 0;
    File dir = SD.open(AppConfig::SD_BLACKBOX_DIR);
    if (dir && dir.isDirectory()) {
        File entry = dir.openNextFile();
        while (entry) {
            if (!entry.isDirectory()) {
                const char* rawName = entry.name();
                const char* base = strrchr(rawName, '/');
                base = base ? (base + 1) : rawName;

                unsigned int num = 0;
                if (sscanf(base, "BF_%u", &num) == 1 || sscanf(base, "bf_%u", &num) == 1) {
                    if (num > maxIdx && num < 9999) {
                        maxIdx = static_cast<uint16_t>(num);
                    }
                }
            }
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    }

    for (uint16_t idx = static_cast<uint16_t>(maxIdx + 1); idx <= 9999; ++idx) {
        snprintf(outPath, outSize, "%s/BF_%04u%s.BBL", AppConfig::SD_BLACKBOX_DIR, idx, suffix);
        if (!SD.exists(outPath)) {
            return true;
        }
    }

    // Fallback scan from 1 only if 9999 was reached
    for (uint16_t idx = 1; idx <= maxIdx; ++idx) {
        snprintf(outPath, outSize, "%s/BF_%04u%s.BBL", AppConfig::SD_BLACKBOX_DIR, idx, suffix);
        if (!SD.exists(outPath)) {
            return true;
        }
    }
    return false;
}

void SdManager::logf(const char* tag, const char* fmt, ...) {
    if (!tag || !fmt) {
        return;
    }

    char line[224];
    const uint32_t ms = millis();
    int prefixLen = snprintf(line, sizeof(line), "[%07lu.%03lu][%s] ",
                             static_cast<unsigned long>(ms / 1000UL),
                             static_cast<unsigned long>(ms % 1000UL),
                             tag);
    if (prefixLen < 0 || prefixLen >= static_cast<int>(sizeof(line) - 2)) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    int bodyLen = vsnprintf(line + prefixLen, sizeof(line) - static_cast<size_t>(prefixLen) - 2, fmt, args);
    va_end(args);

    size_t total = static_cast<size_t>(prefixLen) + (bodyLen > 0 ? static_cast<size_t>(bodyLen) : 0);
    if (total > sizeof(line) - 2) {
        total = sizeof(line) - 2;
    }
    line[total++] = '\n';
    line[total] = '\0';

    // Always append to fast RAM ring buffer so live Web-UI diagnostics work even without an SD card
    portENTER_CRITICAL(&_ringMux);
    for (size_t i = 0; i < total; ++i) {
        _ramRing[_ringHead] = line[i];
        _ringHead = (_ringHead + 1) % RAM_RING_SIZE;
        if (_ringUsed < RAM_RING_SIZE) {
            _ringUsed++;
        }
    }
    portEXIT_CRITICAL(&_ringMux);

    if (_debugEnabled && _logQueue) {
        bool queued = false;
        if (xSemaphoreTake(_logWriteMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
            // Queue whole lines only, so a full buffer never leaves truncated lines in the log
            if (xStreamBufferSpacesAvailable(_logQueue) >= total) {
                queued = (xStreamBufferSend(_logQueue, line, total, 0) == total);
            }
            xSemaphoreGive(_logWriteMutex);
        }
        if (!queued) {
            _droppedLines++;
        }
    }
}

void SdManager::flushLogs(bool deferForBle) {
    if (!_mounted || !_logQueue || !_debugEnabled) {
        return;
    }

    const size_t avail = xStreamBufferBytesAvailable(_logQueue);
    if (avail == 0) {
        return;
    }

    // Avoid shared SPI-bus stalls during active BLE sessions unless RAM queue is > 75% full
    if (deferForBle && avail < (LOG_QUEUE_BYTES * 3 / 4)) {
        return;
    }

    const uint32_t now = millis();
    if (!deferForBle && avail < 256 && (now - _lastFlushMs) < LOG_FLUSH_INT_MS) {
        return;
    }
    _lastFlushMs = now;

    M5.Display.waitDisplay();

    if (_logSize >= MAX_LOG_BYTES) {
        SD.remove("/logs/bridge.old");
        SD.rename(AppConfig::SD_DEBUG_LOG, "/logs/bridge.old");
        _logSize = 0;
    }

    File f = SD.open(AppConfig::SD_DEBUG_LOG, FILE_APPEND);
    if (!f) {
        return;
    }

    uint8_t buf[512];
    while (true) {
        size_t n = xStreamBufferReceive(_logQueue, buf, sizeof(buf), 0);
        if (n == 0) {
            break;
        }
        size_t w = f.write(buf, n);
        _logSize += static_cast<uint32_t>(w);
    }
    f.close();
}

void SdManager::clearRamLogs() {
    portENTER_CRITICAL(&_ringMux);
    _ringHead = 0;
    _ringUsed = 0;
    portEXIT_CRITICAL(&_ringMux);
}

size_t SdManager::copyRecentLogs(char* outBuf, size_t outSize) const {
    if (!outBuf || outSize == 0) {
        return 0;
    }
    portENTER_CRITICAL(&_ringMux);
    const size_t avail = _ringUsed;
    const size_t toCopy = (avail < (outSize - 1)) ? avail : (outSize - 1);
    size_t start = (_ringHead + RAM_RING_SIZE - toCopy) % RAM_RING_SIZE;
    const size_t firstPart = (start + toCopy <= RAM_RING_SIZE) ? toCopy : (RAM_RING_SIZE - start);
    if (firstPart > 0) {
        memcpy(outBuf, _ramRing + start, firstPart);
    }
    const size_t secondPart = toCopy - firstPart;
    if (secondPart > 0) {
        memcpy(outBuf + firstPart, _ramRing, secondPart);
    }
    outBuf[toCopy] = '\0';
    portEXIT_CRITICAL(&_ringMux);

    // If wrapped mid-line, advance to first full line for cleaner readability
    if (avail >= RAM_RING_SIZE && toCopy > 0) {
        char* nl = strchr(outBuf, '\n');
        if (nl && nl[1] != '\0') {
            const size_t rem = toCopy - static_cast<size_t>((nl + 1) - outBuf);
            memmove(outBuf, nl + 1, rem + 1);
            return rem;
        }
    }
    return toCopy;
}

bool SdManager::hasFile(const char* path, uint32_t minBytes) {
    if (!_mounted || !path || !path[0]) {
        return false;
    }
    M5.Display.waitDisplay();
    File f = SD.open(path, FILE_READ);
    if (!f) {
        return false;
    }
    const bool ok = !f.isDirectory() && f.size() >= minBytes;
    f.close();
    return ok;
}

void SdManager::clearDebugLog() {
    clearRamLogs();
    if (!_mounted) {
        return;
    }
    M5.Display.waitDisplay();
    if (_logQueue) {
        xSemaphoreTake(_logWriteMutex, portMAX_DELAY);
        xStreamBufferReset(_logQueue);
        xSemaphoreGive(_logWriteMutex);
    }
    SD.remove(AppConfig::SD_DEBUG_LOG);
    SD.remove("/logs/bridge.old");
    _logSize = 0;
    logf("SD", "Debug-Log geleert");
    flushLogs(false);
}
