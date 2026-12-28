#include "ble_bridge.h"

#include <Arduino.h>
#include <stdio.h>
#include <string>

namespace {

BleBridge* g_bleInstance = nullptr;

const char* hciReasonName(int reason) {
    // NimBLE wraps HCI disconnect reasons as BLE_HS_ERR_HCI_BASE (0x200) + hci_code
    int hci = (reason >= 0x200 && reason < 0x300) ? (reason - 0x200) : reason;
    switch (hci) {
        case 0x08: return "CONN_TIMEOUT(Funk/Stall)";
        case 0x13: return "REMOTE_USER_TERM(App getrennt/MSP-TO)";
        case 0x14: return "REMOTE_LOW_RES";
        case 0x15: return "REMOTE_PWR_OFF";
        case 0x16: return "LOCAL_HOST_TERM";
        case 0x22: return "LMP_RESP_TIMEOUT";
        case 0x28: return "INSTANT_PASSED";
        case 0x3B: return "UNACCEPT_CONN_PARAM";
        case 0x3D: return "MIC_FAIL";
        case 0x3E: return "CONN_FAIL_ESTAB";
        default:   return "UNKNOWN";
    }
}

} // namespace

int BleBridge::customGapHandler(struct ble_gap_event* event, void* arg) {
    (void)arg;
    if (g_bleInstance && event) {
        g_bleInstance->handleGapEvent(event);
    }
    return 0;
}

void BleBridge::handleGapEvent(struct ble_gap_event* event) {
    if (!event) return;
    if (event->type == BLE_GAP_EVENT_DISCONNECT) {
        _lastDiscReason = event->disconnect.reason;
        _lastConnItvl = event->disconnect.conn.conn_itvl;
        _lastSuperTimeout = event->disconnect.conn.supervision_timeout;
    } else if (event->type == BLE_GAP_EVENT_CONN_UPDATE) {
        ble_gap_conn_desc desc = {};
        if (ble_gap_conn_find(event->conn_update.conn_handle, &desc) == 0) {
            _lastConnItvl = desc.conn_itvl;
            _lastSuperTimeout = desc.supervision_timeout;
            if (_sd) {
                _sd->logf("BLE", "ConnUpdate st=%d itvl=%.2fms lat=%u to=%ums",
                          event->conn_update.status,
                          static_cast<float>(desc.conn_itvl) * 1.25f,
                          static_cast<unsigned>(desc.conn_latency),
                          static_cast<unsigned>(desc.supervision_timeout) * 10u);
            }
        }
    }
}

int8_t BleBridge::getRssi() const {
    if (!_clientConnected || _connHandle == BLE_HS_CONN_HANDLE_NONE) {
        return 0;
    }
    int8_t rssi = 0;
    if (ble_gap_conn_rssi(_connHandle, &rssi) == 0) {
        return rssi;
    }
    return 0;
}

void BleBridge::traceMspStream(const uint8_t* data, size_t len, bool fromApp) {
    if (!data || len < 5) return;
    const uint32_t now = millis();
    for (size_t i = 0; i + 5 <= len; ++i) {
        if (data[i] != '$') continue;
        if (data[i + 1] == 'M' && (data[i + 2] == '<' || data[i + 2] == '>' || data[i + 2] == '!')) {
            uint16_t payloadLen = data[i + 3];
            uint16_t cmd = data[i + 4];
            portENTER_CRITICAL(&_traceMux);
            {
                MspTraceEntry& e = _mspTrace[_mspTraceHead];
                e.tsMs = now;
                e.cmd = cmd;
                e.len = payloadLen;
                e.fromApp = fromApp;
                e.isV2 = false;
            }
            _mspTraceHead = static_cast<uint8_t>((_mspTraceHead + 1) % MSP_TRACE_CAP);
            if (_mspTraceCount < MSP_TRACE_CAP) _mspTraceCount++;
            portEXIT_CRITICAL(&_traceMux);
            i += 4;
        } else if (data[i + 1] == 'X' && i + 8 <= len &&
                   (data[i + 2] == '<' || data[i + 2] == '>' || data[i + 2] == '!')) {
            uint16_t cmd = static_cast<uint16_t>(data[i + 4]) | (static_cast<uint16_t>(data[i + 5]) << 8);
            uint16_t payloadLen = static_cast<uint16_t>(data[i + 6]) | (static_cast<uint16_t>(data[i + 7]) << 8);
            portENTER_CRITICAL(&_traceMux);
            {
                MspTraceEntry& e = _mspTrace[_mspTraceHead];
                e.tsMs = now;
                e.cmd = cmd;
                e.len = payloadLen;
                e.fromApp = fromApp;
                e.isV2 = true;
            }
            _mspTraceHead = static_cast<uint8_t>((_mspTraceHead + 1) % MSP_TRACE_CAP);
            if (_mspTraceCount < MSP_TRACE_CAP) _mspTraceCount++;
            portEXIT_CRITICAL(&_traceMux);
            i += 7;
        }
    }
}

void BleBridge::dumpMspTrace(const char* why) {
    if (!_sd) return;
    MspTraceEntry snap[MSP_TRACE_CAP];
    uint8_t cnt = 0;
    portENTER_CRITICAL(&_traceMux);
    cnt = _mspTraceCount;
    uint8_t start = static_cast<uint8_t>((_mspTraceHead + MSP_TRACE_CAP - cnt) % MSP_TRACE_CAP);
    for (uint8_t i = 0; i < cnt; ++i) {
        snap[i] = _mspTrace[(start + i) % MSP_TRACE_CAP];
    }
    portEXIT_CRITICAL(&_traceMux);

    if (cnt == 0) return;

    char buf[180];
    size_t pos = static_cast<size_t>(snprintf(buf, sizeof(buf), "LastMSP(%s):", why ? why : ""));
    const uint32_t now = millis();
    for (uint8_t i = 0; i < cnt && pos + 20 < sizeof(buf); ++i) {
        uint32_t ago = (now >= snap[i].tsMs) ? (now - snap[i].tsMs) : 0;
        pos += static_cast<size_t>(snprintf(
            buf + pos, sizeof(buf) - pos, " %s%s%u(%u,-%lums)",
            snap[i].fromApp ? "A>" : "F>",
            snap[i].isV2 ? "v2:" : "#",
            static_cast<unsigned>(snap[i].cmd),
            static_cast<unsigned>(snap[i].len),
            static_cast<unsigned long>(ago)));
    }
    _sd->logf("MSP", "%s", buf);
}

bool BleBridge::begin(UsbCdcHost* usbHost, MspTelemetry* telemetry, SdManager* sdMgr) {
    g_bleInstance = this;
    _usb = usbHost;
    _telemetry = telemetry;
    _sd = sdMgr;
    _clientConnected = false;
    _subscribed = false;
    _mtu = 23;
    _connHandle = BLE_HS_CONN_HANDLE_NONE;
    _activeTxChar = nullptr;

    const char* devName = AppConfig::BLE_DEVICE_NAME;

    NimBLEDevice::init(devName);
    NimBLEDevice::setCustomGapHandler(&BleBridge::customGapHandler);
    NimBLEDevice::setMTU(517);
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setSecurityAuth(false, false, false);

    _server = NimBLEDevice::createServer();
    _server->setCallbacks(this);

    // Match official betaflight/bridge behavior: expose READ | WRITE | WRITE_NR | NOTIFY
    // on BOTH Nordic UART characteristics so Betaflight Web Bluetooth & mobile clients
    // work reliably regardless of RX/TX characteristic direction.
    constexpr uint32_t BI_DIR_PROPS =
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE |
        NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::NOTIFY;

    NimBLEService* service = _server->createService(AppConfig::UUID_NUS_SERVICE);
    if (!service) {
        return false;
    }

    _rxChar = service->createCharacteristic(AppConfig::UUID_NUS_RX, BI_DIR_PROPS);
    _txChar = service->createCharacteristic(AppConfig::UUID_NUS_TX, BI_DIR_PROPS);
    if (!_rxChar || !_txChar) {
        return false;
    }

    _rxChar->setCallbacks(this);
    _txChar->setCallbacks(this);
    _activeTxChar = _txChar;

    service->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->reset();
    adv->addServiceUUID(AppConfig::UUID_NUS_SERVICE);
    adv->setName(devName);
    adv->setScanResponse(true);
    adv->setMinInterval(80);
    adv->setMaxInterval(160);
    adv->setMinPreferred(0x06);
    adv->setMaxPreferred(0x12);
    _lowPower = false;
    NimBLEDevice::startAdvertising();

    if (_sd) {
        _sd->logf("BLE", "BLE Advertising gestartet (%s)", devName);
    }

    return true;
}

void BleBridge::setLowPowerMode(bool lowPower) {
    if (_lowPower == lowPower) {
        return;
    }
    _lowPower = lowPower;
    NimBLEDevice::setPower(lowPower ? ESP_PWR_LVL_N0 : ESP_PWR_LVL_P9);

    if (!_clientConnected) {
        NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
        if (adv) {
            NimBLEDevice::stopAdvertising();
            // Units of 0.625 ms: normal = 50..100 ms, low-power = 500..700 ms
            adv->setMinInterval(lowPower ? 800 : 80);
            adv->setMaxInterval(lowPower ? 1120 : 160);
            NimBLEDevice::startAdvertising();
        }
    }
}

void BleBridge::onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) {
    _clientConnected = true;
    _connStartMs = millis();
    _lastDiscReason = 0;
    _notifyDropCount = 0;
    _notifyRetryWarnCount = 0;
    _writeDropBytes = 0;
    _bleRxTotal = 0;
    _bleTxTotal = 0;
    portENTER_CRITICAL(&_traceMux);
    _mspTraceHead = 0;
    _mspTraceCount = 0;
    portEXIT_CRITICAL(&_traceMux);

    if (_lowPower) {
        _lowPower = false;
        NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    }
    if (desc) {
        _connHandle = desc->conn_handle;
        _lastConnItvl = desc->conn_itvl;
        _lastSuperTimeout = desc->supervision_timeout;
        // Coexistence-friendly conn params when Wi-Fi stays active concurrently;
        // faster 7.5-15 ms interval when Wi-Fi is off/paused.
        if (_wifiConcurrentHint) {
            pServer->updateConnParams(desc->conn_handle, 12, 24, 0, 600);
        } else {
            pServer->updateConnParams(desc->conn_handle, 6, 12, 0, 500);
        }
        uint16_t peerMtu = pServer->getPeerMTU(desc->conn_handle);
        if (peerMtu >= 23) {
            _mtu = peerMtu;
        }
    }
    if (_sd) {
        _sd->logf("BLE", "Client verbunden h=%u MTU=%u itvl=%.2fms to=%ums rssi=%d wifiCoex=%d",
                  _connHandle, _mtu,
                  static_cast<float>(_lastConnItvl) * 1.25f,
                  static_cast<unsigned>(_lastSuperTimeout) * 10u,
                  static_cast<int>(getRssi()),
                  _wifiConcurrentHint ? 1 : 0);
    }
}

void BleBridge::onDisconnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) {
    (void)pServer;
    const uint32_t durSec = (_connStartMs > 0) ? ((millis() - _connStartMs) / 1000UL) : 0;
    const int reason = _lastDiscReason;
    const uint16_t itvl = desc ? desc->conn_itvl : _lastConnItvl;
    const uint16_t to   = desc ? desc->supervision_timeout : _lastSuperTimeout;

    _clientConnected = false;
    _subscribed = false;
    _mtu = 23;
    _connHandle = BLE_HS_CONN_HANDLE_NONE;
    NimBLEDevice::startAdvertising();
    if (_sd) {
        _sd->logf("BLE", "Client getrennt reason=0x%X(%s) dur=%lus itvl=%.2fms to=%ums rx=%luB tx=%luB dropN=%lu dropW=%luB",
                  static_cast<unsigned>(reason), hciReasonName(reason),
                  static_cast<unsigned long>(durSec),
                  static_cast<float>(itvl) * 1.25f,
                  static_cast<unsigned>(to) * 10u,
                  static_cast<unsigned long>(_bleRxTotal),
                  static_cast<unsigned long>(_bleTxTotal),
                  static_cast<unsigned long>(_notifyDropCount),
                  static_cast<unsigned long>(_writeDropBytes));
        dumpMspTrace("DISC");
    }
}

void BleBridge::onMTUChange(uint16_t MTU, ble_gap_conn_desc* desc) {
    (void)desc;
    if (MTU >= 23) {
        _mtu = MTU;
        if (_sd) {
            _sd->logf("BLE", "MTU ausgehandelt: %u", _mtu);
        }
    }
}

void BleBridge::onWrite(NimBLECharacteristic* pCharacteristic) {
    if (!_usb || !pCharacteristic) {
        return;
    }

    std::string value = pCharacteristic->getValue();
    if (value.empty()) {
        return;
    }

    const uint8_t* ptr = reinterpret_cast<const uint8_t*>(value.data());
    size_t remaining = value.size();
    _bleRxTotal += static_cast<uint32_t>(remaining);
    traceMspStream(ptr, remaining, true);

    if (!_usb->isConnected()) {
        _writeDropBytes += static_cast<uint32_t>(remaining);
        uint32_t now = millis();
        if (_sd && (now - _lastWarnLogMs >= 1000UL)) {
            _lastWarnLogMs = now;
            _sd->logf("BLE", "onWrite drop (%uB): USB FC nicht verbunden", static_cast<unsigned>(remaining));
        }
        return;
    }

    while (remaining > 0 && _usb->isConnected()) {
        size_t written = _usb->write(ptr, remaining, pdMS_TO_TICKS(15));
        if (written == 0) {
            _writeDropBytes += static_cast<uint32_t>(remaining);
            uint32_t now = millis();
            if (_sd && (now - _lastWarnLogMs >= 1000UL)) {
                _lastWarnLogMs = now;
                _sd->logf("BLE", "onWrite USB-TX voll! drop=%uB totalDrop=%luB",
                          static_cast<unsigned>(remaining), static_cast<unsigned long>(_writeDropBytes));
            }
            break;
        }
        ptr += written;
        remaining -= written;
    }
}

void BleBridge::onSubscribe(NimBLECharacteristic* pCharacteristic, ble_gap_conn_desc* desc, uint16_t subValue) {
    (void)desc;
    if (pCharacteristic == _txChar || pCharacteristic == _rxChar) {
        bool nowSub = (subValue != 0);
        if (nowSub) {
            _activeTxChar = pCharacteristic;
            if (!_subscribed && _usb) {
                _usb->clearBuffers();
            }
            _subscribed = true;
            if (_sd) {
                _sd->logf("BLE", "Notify aktiviert (handle=0x%04X val=%u)",
                          pCharacteristic->getHandle(), static_cast<unsigned>(subValue));
            }
        } else if (pCharacteristic == _activeTxChar) {
            _subscribed = false;
            if (_sd) {
                _sd->logf("BLE", "Notify deaktiviert (handle=0x%04X)", pCharacteristic->getHandle());
            }
        }
    }
}

bool BleBridge::sendPacketWithBackpressure(uint16_t attrHandle, const uint8_t* data, size_t len) {
    if (_connHandle == BLE_HS_CONN_HANDLE_NONE || len == 0) {
        return false;
    }

    const uint32_t t0 = millis();
    int lastRc = 0;
    int mbufFails = 0;

    // Cap retries to ~180 ms (60 x 3 ms) so loop() never freezes for half a second
    for (int attempt = 0; attempt < 60 && _clientConnected && _subscribed; ++attempt) {
        os_mbuf* om = ble_hs_mbuf_from_flat(data, static_cast<uint16_t>(len));
        if (!om) {
            mbufFails++;
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }

        int rc = ble_gattc_notify_custom(_connHandle, attrHandle, om);
        if (rc == 0) {
            _bleTxTotal += static_cast<uint32_t>(len);
            if (attempt >= 8) {
                _notifyRetryWarnCount++;
                uint32_t now = millis();
                if (_sd && (now - _lastWarnLogMs >= 1500UL)) {
                    _lastWarnLogMs = now;
                    _sd->logf("BLE", "Notify Backpressure: %d retries (%lums, lastRc=%d, mbufFail=%d, len=%u)",
                              attempt, static_cast<unsigned long>(now - t0),
                              lastRc, mbufFails, static_cast<unsigned>(len));
                }
            }
            return true;
        }

        lastRc = rc;
        vTaskDelay(pdMS_TO_TICKS(3));
    }

    _notifyDropCount++;
    if (_sd) {
        _sd->logf("BLE", "Notify DROP! len=%u rc=%d mbufFail=%d dur=%lums conn=%d sub=%d drops=%lu",
                  static_cast<unsigned>(len), lastRc, mbufFails,
                  static_cast<unsigned long>(millis() - t0),
                  _clientConnected ? 1 : 0, _subscribed ? 1 : 0,
                  static_cast<unsigned long>(_notifyDropCount));
        dumpMspTrace("DROP");
    }
    return false;
}

bool BleBridge::sendChunked(const uint8_t* data, size_t len) {
    NimBLECharacteristic* outChar = _activeTxChar ? _activeTxChar : _txChar;
    if (!outChar || !_clientConnected || !_subscribed || len == 0) {
        return false;
    }

    uint16_t activeMtu = _mtu;
    if (_server && _connHandle != BLE_HS_CONN_HANDLE_NONE) {
        uint16_t peerMtu = _server->getPeerMTU(_connHandle);
        if (peerMtu >= 23) {
            activeMtu = peerMtu;
            _mtu = peerMtu;
        }
    }

    size_t maxPayload = (activeMtu > 23) ? static_cast<size_t>(activeMtu - 3) : 20;
    if (maxPayload > 509) {
        maxPayload = 509;
    }

    const uint16_t attrHandle = outChar->getHandle();
    size_t offset = 0;
    while (offset < len && _clientConnected && _subscribed) {
        size_t chunk = len - offset;
        if (chunk > maxPayload) {
            chunk = maxPayload;
        }

        if (!sendPacketWithBackpressure(attrHandle, data + offset, chunk)) {
            return false;
        }

        offset += chunk;
    }

    return true;
}

bool BleBridge::poll(bool pauseUsbRead) {
    if (!_usb || pauseUsbRead) {
        return false;
    }

    uint8_t buf[512];

    if (!_clientConnected || !_subscribed) {
        // Drain bytes from FC when idle & feed passive MSP telemetry monitor
        if (_usb->isConnected()) {
            size_t n = _usb->read(buf, sizeof(buf), 0);
            if (n > 0 && _telemetry) {
                _telemetry->feedFromFc(buf, n);
            }
        }
        return false;
    }

    bool active = false;
    uint16_t activeMtu = _mtu;
    size_t maxRead = (activeMtu > 23) ? static_cast<size_t>(activeMtu - 3) : 20;
    if (maxRead > sizeof(buf)) {
        maxRead = sizeof(buf);
    }

    for (int i = 0; i < 8; ++i) {
        size_t n = _usb->read(buf, maxRead, 0);
        if (n == 0) {
            break;
        }
        active = true;
        traceMspStream(buf, n, false);
        if (_telemetry) {
            _telemetry->feedFromFc(buf, n);
        }
        if (!sendChunked(buf, n)) {
            break;
        }
    }

    return active;
}
