#pragma once

#include "config.h"
#include "msp_telemetry.h"
#include "sd_manager.h"
#include "usb_cdc_host.h"

#include <NimBLEDevice.h>
#include <stddef.h>
#include <stdint.h>

class BleBridge : public NimBLEServerCallbacks, public NimBLECharacteristicCallbacks {
public:
    BleBridge() = default;

    bool begin(UsbCdcHost* usbHost, MspTelemetry* telemetry = nullptr, SdManager* sdMgr = nullptr);

    // Pump FC -> BLE notifications (returns true if any bytes were forwarded)
    bool poll(bool pauseUsbRead = false);

    // Switch BLE radio between full-speed active mode (+9 dBm) and low-power sleep advertising (0 dBm, ~600 ms)
    void setLowPowerMode(bool lowPower);
    bool isLowPowerMode() const { return _lowPower; }

    bool isClientConnected() const { return _clientConnected; }
    bool isSubscribed() const { return _subscribed; }
    uint16_t getMtu() const { return _mtu; }
    const char* getDeviceName() const { return AppConfig::BLE_DEVICE_NAME; }

    // NimBLEServerCallbacks
    void onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override;
    void onDisconnect(NimBLEServer* pServer) override;
    void onMTUChange(uint16_t MTU, ble_gap_conn_desc* desc) override;

    // NimBLECharacteristicCallbacks
    void onWrite(NimBLECharacteristic* pCharacteristic) override;
    void onSubscribe(NimBLECharacteristic* pCharacteristic, ble_gap_conn_desc* desc, uint16_t subValue) override;

private:
    bool sendPacketWithBackpressure(uint16_t attrHandle, const uint8_t* data, size_t len);
    bool sendChunked(const uint8_t* data, size_t len);

    UsbCdcHost* _usb = nullptr;
    MspTelemetry* _telemetry = nullptr;
    SdManager* _sd = nullptr;

    NimBLEServer* _server = nullptr;
    NimBLECharacteristic* _rxChar = nullptr;
    NimBLECharacteristic* _txChar = nullptr;
    NimBLECharacteristic* _activeTxChar = nullptr;

    volatile bool _clientConnected = false;
    volatile bool _subscribed = false;
    volatile uint16_t _mtu = 23;
    uint16_t _connHandle = BLE_HS_CONN_HANDLE_NONE;
    bool _lowPower = false;
};
