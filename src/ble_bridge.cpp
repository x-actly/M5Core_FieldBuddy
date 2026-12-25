#include "ble_bridge.h"

#include <Arduino.h>
#include <string>

bool BleBridge::begin(UsbCdcHost* usbHost, MspTelemetry* telemetry, SdManager* sdMgr) {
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
    if (_lowPower) {
        _lowPower = false;
        NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    }
    if (desc) {
        _connHandle = desc->conn_handle;
        pServer->updateConnParams(desc->conn_handle, 6, 12, 0, 400);
        uint16_t peerMtu = pServer->getPeerMTU(desc->conn_handle);
        if (peerMtu >= 23) {
            _mtu = peerMtu;
        }
    }
    if (_sd) {
        _sd->logf("BLE", "Client verbunden (handle=%u, MTU=%u)", _connHandle, _mtu);
    }
}

void BleBridge::onDisconnect(NimBLEServer* pServer) {
    (void)pServer;
    _clientConnected = false;
    _subscribed = false;
    _mtu = 23;
    _connHandle = BLE_HS_CONN_HANDLE_NONE;
    NimBLEDevice::startAdvertising();
    if (_sd) {
        _sd->logf("BLE", "Client getrennt, Advertising aktiv");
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

    while (remaining > 0 && _usb->isConnected()) {
        size_t written = _usb->write(ptr, remaining, pdMS_TO_TICKS(10));
        if (written == 0) {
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
                _sd->logf("BLE", "Notify aktiviert (handle=0x%04X)", pCharacteristic->getHandle());
            }
        } else if (pCharacteristic == _activeTxChar) {
            _subscribed = false;
        }
    }
}

bool BleBridge::sendPacketWithBackpressure(uint16_t attrHandle, const uint8_t* data, size_t len) {
    if (_connHandle == BLE_HS_CONN_HANDLE_NONE || len == 0) {
        return false;
    }

    for (int attempt = 0; attempt < 150 && _clientConnected && _subscribed; ++attempt) {
        os_mbuf* om = ble_hs_mbuf_from_flat(data, static_cast<uint16_t>(len));
        if (!om) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }

        int rc = ble_gattc_notify_custom(_connHandle, attrHandle, om);
        if (rc == 0) {
            return true;
        }

        vTaskDelay(pdMS_TO_TICKS(3));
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
        if (_telemetry) {
            _telemetry->feedFromFc(buf, n);
        }
        if (!sendChunked(buf, n)) {
            break;
        }
    }

    return active;
}
