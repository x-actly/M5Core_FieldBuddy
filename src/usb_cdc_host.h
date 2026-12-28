#pragma once

#include <stddef.h>
#include <stdint.h>
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>
#include <freertos/task.h>
#include <usb/usb_host.h>

class SdManager;

class UsbCdcHost {
public:
    UsbCdcHost();

    bool begin();
    void setLogger(SdManager* sdMgr) { _sd = sdMgr; }

    bool isConnected() const { return _connected; }
    bool isHostReady() const { return _hostInstalled; }

    // Non-blocking read of bytes received from FC (returns number of bytes read)
    size_t read(uint8_t* dst, size_t maxLen, TickType_t waitTicks = 0);

    // Queue bytes to send to FC (returns number of bytes queued)
    size_t write(const uint8_t* src, size_t len, TickType_t waitTicks = pdMS_TO_TICKS(10));

    // Flush buffers (e.g. when a new wireless client connects)
    void clearBuffers();

    // Diagnostics & metadata
    uint16_t getVid() const { return _vid; }
    uint16_t getPid() const { return _pid; }
    int getUsbDeviceCount() const { return _usbDevCount; }
    const char* getDeviceName() const { return _deviceName; }
    const char* getStatusText() const { return _statusText; }

    uint32_t getRxBytes() const { return _rxBytes; }
    uint32_t getTxBytes() const { return _txBytes; }
    uint32_t getLastRxMs() const { return _lastRxMs; }
    uint32_t getLastTxMs() const { return _lastTxMs; }
    uint32_t getRxDropBytes() const { return _rxDropBytes; }
    uint32_t getUsbErrorCount() const { return _inErrCount + _outErrCount + _submitErrCount; }
    void resetCounters();

private:
    enum class ChipType : uint8_t {
        CDC_ACM = 0,
        CP210X,
        CH34X,
        FTDI,
    };

    static void usbLibTaskTrampoline(void* arg);
    static void usbClientTaskTrampoline(void* arg);
    static void clientEventCb(const usb_host_client_event_msg_t* eventMsg, void* arg);
    static void ctrlTransferCb(usb_transfer_t* xfer);
    static void inTransferCb(usb_transfer_t* xfer);
    static void outTransferCb(usb_transfer_t* xfer);

    void runLibTask();
    void runClientTask();
    void handleNewDevice(uint8_t devAddr);
    void handleDeviceGone(usb_device_handle_t devHdl);
    void cleanupDevice();
    void submitNextInitStep();
    void submitInTransfer();
    void pumpTxQueue();
    void pollExistingDevices();

    bool parseDescriptors(const usb_config_desc_t* cfgDesc);
    void detectChipType();
    void extractProductString(const usb_device_info_t& info);

    StreamBufferHandle_t _rxStream = nullptr;
    StreamBufferHandle_t _txStream = nullptr;
    TaskHandle_t _libTaskHdl = nullptr;
    TaskHandle_t _clientTaskHdl = nullptr;

    usb_host_client_handle_t _clientHdl = nullptr;
    usb_device_handle_t _devHdl = nullptr;

    usb_transfer_t* _ctrlXfer = nullptr;
    usb_transfer_t* _inXfer = nullptr;
    usb_transfer_t* _outXfer = nullptr;

    bool _hostInstalled = false;
    volatile bool _connected = false;
    bool _closing = false;
    uint8_t _initStep = 0;
    ChipType _chipType = ChipType::CDC_ACM;

    bool _inPending = false;
    bool _outPending = false;
    bool _ctrlPending = false;

    int _commIfNum = -1;
    uint8_t _commAlt = 0;
    int _dataIfNum = -1;
    uint8_t _dataAlt = 0;
    bool _commClaimed = false;
    bool _dataClaimed = false;

    uint8_t _epInAddr = 0;
    uint16_t _epInMps = 64;
    uint8_t _epOutAddr = 0;
    uint16_t _epOutMps = 64;

    uint16_t _vid = 0;
    uint16_t _pid = 0;
    volatile int _usbDevCount = 0;
    uint32_t _lastScanMs = 0;
    char _deviceName[32] = "No FC";
    char _statusText[32] = "Wait USB FC";

    volatile uint32_t _rxBytes = 0;
    volatile uint32_t _txBytes = 0;
    volatile uint32_t _lastRxMs = 0;
    volatile uint32_t _lastTxMs = 0;
    volatile uint32_t _rxDropBytes = 0;
    volatile uint32_t _inErrCount = 0;
    volatile uint32_t _outErrCount = 0;
    volatile uint32_t _submitErrCount = 0;
    uint32_t _lastErrLogMs = 0;
    SdManager* _sd = nullptr;
};
