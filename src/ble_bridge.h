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

    // Tell BLE whether Wi-Fi will stay concurrently active (selects coexistence-friendly conn params)
    void setWifiConcurrentHint(bool concurrent) { _wifiConcurrentHint = concurrent; }

    bool isClientConnected() const { return _clientConnected; }
    bool isSubscribed() const { return _subscribed; }
    uint16_t getMtu() const { return _mtu; }
    int8_t getRssi() const;
    uint32_t getNotifyDrops() const { return _notifyDropCount; }
    uint32_t getWriteDrops() const { return _writeDropBytes; }
    const char* getDeviceName() const { return AppConfig::BLE_DEVICE_NAME; }

    // NimBLEServerCallbacks
    void onConnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override;
    void onDisconnect(NimBLEServer* pServer, ble_gap_conn_desc* desc) override;
    void onMTUChange(uint16_t MTU, ble_gap_conn_desc* desc) override;

    // NimBLECharacteristicCallbacks
    void onWrite(NimBLECharacteristic* pCharacteristic) override;
    void onSubscribe(NimBLECharacteristic* pCharacteristic, ble_gap_conn_desc* desc, uint16_t subValue) override;

private:
    struct MspTraceEntry {
        uint32_t tsMs = 0;
        uint16_t cmd = 0;
        uint16_t len = 0;
        bool fromApp = true; // true: APP->FC, false: FC->APP
        bool isV2 = false;
    };

    static int customGapHandler(struct ble_gap_event* event, void* arg);
    void handleGapEvent(struct ble_gap_event* event);
    void traceMspStream(const uint8_t* data, size_t len, bool fromApp);
    void dumpMspTrace(const char* why);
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
    bool _wifiConcurrentHint = false;

    uint32_t _connStartMs = 0;
    volatile int _lastDiscReason = 0;
    volatile uint16_t _lastConnItvl = 0;
    volatile uint16_t _lastSuperTimeout = 0;
    volatile uint32_t _notifyDropCount = 0;
    volatile uint32_t _notifyRetryWarnCount = 0;
    volatile uint32_t _writeDropBytes = 0;
    volatile uint32_t _bleRxTotal = 0;
    volatile uint32_t _bleTxTotal = 0;
    uint32_t _lastWarnLogMs = 0;

    static constexpr uint8_t MSP_TRACE_CAP = 8;
    MspTraceEntry _mspTrace[MSP_TRACE_CAP];
    uint8_t _mspTraceHead = 0;
    uint8_t _mspTraceCount = 0;
    portMUX_TYPE _traceMux = portMUX_INITIALIZER_UNLOCKED;
};
