#include "usb_cdc_host.h"
#include "config.h"
#include "sd_manager.h"

#include <Arduino.h>
#include <string.h>
#include <usb/usb_types_ch9.h>

namespace {

const char* usbStatusStr(usb_transfer_status_t st) {
    switch (st) {
        case USB_TRANSFER_STATUS_COMPLETED: return "OK";
        case USB_TRANSFER_STATUS_ERROR:     return "ERROR";
        case USB_TRANSFER_STATUS_TIMED_OUT: return "TIMED_OUT";
        case USB_TRANSFER_STATUS_CANCELED:  return "CANCELED";
        case USB_TRANSFER_STATUS_STALL:     return "STALL";
        case USB_TRANSFER_STATUS_NO_DEVICE: return "NO_DEVICE";
        case USB_TRANSFER_STATUS_OVERFLOW:  return "OVERFLOW";
        default:                            return "OTHER";
    }
}

const char* chipTypeStr(int ct) {
    switch (ct) {
        case 1: return "CP210X";
        case 2: return "CH34X";
        case 3: return "FTDI";
        default: return "CDC_ACM";
    }
}

constexpr uint8_t DESC_TYPE_INTERFACE = 0x04;
constexpr uint8_t DESC_TYPE_ENDPOINT  = 0x05;
constexpr uint8_t CLASS_CDC_COMM      = 0x02;
constexpr uint8_t CLASS_CDC_DATA      = 0x0A;

constexpr uint8_t CDC_REQ_SET_LINE_CODING        = 0x20;
constexpr uint8_t CDC_REQ_SET_CONTROL_LINE_STATE = 0x22;

struct __attribute__((packed)) CdcLineCoding {
    uint32_t dwDTERate;
    uint8_t  bCharFormat; // 0 = 1 stop bit
    uint8_t  bParityType; // 0 = None
    uint8_t  bDataBits;   // 8
};

} // namespace

UsbCdcHost::UsbCdcHost() = default;

bool UsbCdcHost::begin() {
    if (_hostInstalled) {
        return true;
    }

    _rxStream = xStreamBufferCreate(AppConfig::USB_RX_STREAM_SIZE, 1);
    _txStream = xStreamBufferCreate(AppConfig::USB_TX_STREAM_SIZE, 1);
    if (!_rxStream || !_txStream) {
        snprintf(_statusText, sizeof(_statusText), "Buf alloc err");
        return false;
    }

    usb_host_config_t hostCfg = {};
    hostCfg.skip_phy_setup = false;
    hostCfg.intr_flags = ESP_INTR_FLAG_LEVEL1;

    esp_err_t err = usb_host_install(&hostCfg);
    if (err != ESP_OK) {
        snprintf(_statusText, sizeof(_statusText), "USB err %d", static_cast<int>(err));
        return false;
    }

    _hostInstalled = true;
    snprintf(_statusText, sizeof(_statusText), "Plug in FC");

    // USB Host Library daemon task
    xTaskCreatePinnedToCore(
        usbLibTaskTrampoline,
        "usb_lib",
        4096,
        this,
        5,
        &_libTaskHdl,
        1
    );

    // USB CDC/Serial client + transfer task
    xTaskCreatePinnedToCore(
        usbClientTaskTrampoline,
        "usb_cdc",
        5120,
        this,
        4,
        &_clientTaskHdl,
        1
    );

    return true;
}

size_t UsbCdcHost::read(uint8_t* dst, size_t maxLen, TickType_t waitTicks) {
    if (!_rxStream || !dst || maxLen == 0) {
        return 0;
    }
    return xStreamBufferReceive(_rxStream, dst, maxLen, waitTicks);
}

size_t UsbCdcHost::write(const uint8_t* src, size_t len, TickType_t waitTicks) {
    if (!_txStream || !_connected || !src || len == 0) {
        return 0;
    }
    return xStreamBufferSend(_txStream, src, len, waitTicks);
}

void UsbCdcHost::clearBuffers() {
    if (_rxStream) {
        xStreamBufferReset(_rxStream);
    }
    if (_txStream) {
        xStreamBufferReset(_txStream);
    }
}

void UsbCdcHost::resetCounters() {
    _rxBytes = 0;
    _txBytes = 0;
    _rxDropBytes = 0;
    _inErrCount = 0;
    _outErrCount = 0;
    _submitErrCount = 0;
}

void UsbCdcHost::usbLibTaskTrampoline(void* arg) {
    static_cast<UsbCdcHost*>(arg)->runLibTask();
}

void UsbCdcHost::usbClientTaskTrampoline(void* arg) {
    static_cast<UsbCdcHost*>(arg)->runClientTask();
}

void UsbCdcHost::runLibTask() {
    while (true) {
        uint32_t eventFlags = 0;
        esp_err_t err = usb_host_lib_handle_events(portMAX_DELAY, &eventFlags);
        if (err == ESP_OK) {
            if (eventFlags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
                usb_host_device_free_all();
            }
        }
    }
}

void UsbCdcHost::pollExistingDevices() {
    const uint32_t now = millis();
    if (now - _lastScanMs < 400) {
        return;
    }
    _lastScanMs = now;

    usb_host_lib_info_t info = {};
    if (usb_host_lib_info(&info) == ESP_OK) {
        _usbDevCount = info.num_devices;
    }

    if (_devHdl == nullptr && !_closing && _usbDevCount > 0) {
        uint8_t addrs[4] = {};
        int numFound = 0;
        if (usb_host_device_addr_list_fill(4, addrs, &numFound) == ESP_OK && numFound > 0) {
            handleNewDevice(addrs[0]);
        }
    }
}

void UsbCdcHost::runClientTask() {
    usb_host_client_config_t clientCfg = {};
    clientCfg.is_synchronous = false;
    clientCfg.max_num_event_msg = 8;
    clientCfg.async.client_event_callback = clientEventCb;
    clientCfg.async.callback_arg = this;

    if (usb_host_client_register(&clientCfg, &_clientHdl) != ESP_OK) {
        snprintf(_statusText, sizeof(_statusText), "Client reg err");
        vTaskDelete(nullptr);
        return;
    }

    while (true) {
        usb_host_client_handle_events(_clientHdl, pdMS_TO_TICKS(5));

        if (_connected && !_closing) {
            pumpTxQueue();
        } else if (_closing && !_inPending && !_outPending && !_ctrlPending) {
            cleanupDevice();
        } else if (!_connected && !_closing) {
            pollExistingDevices();
        }
    }
}

void UsbCdcHost::clientEventCb(const usb_host_client_event_msg_t* eventMsg, void* arg) {
    auto* self = static_cast<UsbCdcHost*>(arg);
    if (!self || !eventMsg) {
        return;
    }

    switch (eventMsg->event) {
        case USB_HOST_CLIENT_EVENT_NEW_DEV:
            self->handleNewDevice(eventMsg->new_dev.address);
            break;
        case USB_HOST_CLIENT_EVENT_DEV_GONE:
            self->handleDeviceGone(eventMsg->dev_gone.dev_hdl);
            break;
        default:
            break;
    }
}

void UsbCdcHost::detectChipType() {
    if (_vid == 0x10C4) {
        _chipType = ChipType::CP210X;
    } else if (_vid == 0x1A86 && (_pid == 0x7523 || _pid == 0x5523 || _pid == 0x7522)) {
        _chipType = ChipType::CH34X;
    } else if (_vid == 0x0403) {
        _chipType = ChipType::FTDI;
    } else {
        _chipType = ChipType::CDC_ACM;
    }
}

bool UsbCdcHost::parseDescriptors(const usb_config_desc_t* cfgDesc) {
    _commIfNum = -1;
    _commAlt = 0;
    _dataIfNum = -1;
    _dataAlt = 0;
    _epInAddr = 0;
    _epInMps = 64;
    _epOutAddr = 0;
    _epOutMps = 64;

    const uint8_t* base = reinterpret_cast<const uint8_t*>(cfgDesc);
    const size_t totalLen = cfgDesc->wTotalLength;

    int currentIf = -1;
    uint8_t currentAlt = 0;
    uint8_t currentClass = 0;

    int fallbackIf = -1;
    uint8_t fallbackAlt = 0;
    uint8_t fallbackIn = 0;
    uint16_t fallbackInMps = 64;
    uint8_t fallbackOut = 0;
    uint16_t fallbackOutMps = 64;

    size_t offset = 0;
    while (offset + 2 <= totalLen) {
        uint8_t bLength = base[offset];
        uint8_t bDescType = base[offset + 1];
        if (bLength < 2 || offset + bLength > totalLen) {
            break;
        }

        if (bDescType == DESC_TYPE_INTERFACE && bLength >= sizeof(usb_intf_desc_t)) {
            const auto* intf = reinterpret_cast<const usb_intf_desc_t*>(base + offset);
            currentIf = intf->bInterfaceNumber;
            currentAlt = intf->bAlternateSetting;
            currentClass = intf->bInterfaceClass;

            if (currentClass == CLASS_CDC_COMM && _commIfNum < 0) {
                _commIfNum = currentIf;
                _commAlt = currentAlt;
            } else if (currentClass == CLASS_CDC_DATA && _dataIfNum < 0) {
                _dataIfNum = currentIf;
                _dataAlt = currentAlt;
            }
        } else if (bDescType == DESC_TYPE_ENDPOINT && bLength >= sizeof(usb_ep_desc_t)) {
            const auto* ep = reinterpret_cast<const usb_ep_desc_t*>(base + offset);
            const uint8_t xferType = ep->bmAttributes & USB_BM_ATTRIBUTES_XFERTYPE_MASK;
            if (xferType == USB_BM_ATTRIBUTES_XFER_BULK) {
                const bool isIn = (ep->bEndpointAddress & 0x80) != 0;
                const uint16_t mps = ep->wMaxPacketSize > 0 ? ep->wMaxPacketSize : 64;

                if (currentIf == _dataIfNum && currentAlt == _dataAlt) {
                    if (isIn && _epInAddr == 0) {
                        _epInAddr = ep->bEndpointAddress;
                        _epInMps = mps;
                    } else if (!isIn && _epOutAddr == 0) {
                        _epOutAddr = ep->bEndpointAddress;
                        _epOutMps = mps;
                    }
                } else if (currentIf >= 0 && currentAlt == 0) {
                    if (fallbackIf < 0 || fallbackIf == currentIf) {
                        fallbackIf = currentIf;
                        fallbackAlt = currentAlt;
                        if (isIn && fallbackIn == 0) {
                            fallbackIn = ep->bEndpointAddress;
                            fallbackInMps = mps;
                        } else if (!isIn && fallbackOut == 0) {
                            fallbackOut = ep->bEndpointAddress;
                            fallbackOutMps = mps;
                        }
                    }
                }
            }
        }

        offset += bLength;
    }

    if (_dataIfNum >= 0 && _epInAddr != 0 && _epOutAddr != 0) {
        return true;
    }

    // Vendor-specific USB-to-UART chips (CP210x, CH340, FTDI) use a single Bulk IN/OUT interface
    if (fallbackIf >= 0 && fallbackIn != 0 && fallbackOut != 0) {
        _dataIfNum = fallbackIf;
        _dataAlt = fallbackAlt;
        _epInAddr = fallbackIn;
        _epInMps = fallbackInMps;
        _epOutAddr = fallbackOut;
        _epOutMps = fallbackOutMps;
        return true;
    }

    return false;
}

void UsbCdcHost::extractProductString(const usb_device_info_t& info) {
    if (info.str_desc_product && info.str_desc_product->bLength > 2) {
        size_t chars = (info.str_desc_product->bLength - 2) / 2;
        if (chars >= sizeof(_deviceName)) {
            chars = sizeof(_deviceName) - 1;
        }
        size_t outIdx = 0;
        for (size_t i = 0; i < chars; ++i) {
            uint16_t ch = info.str_desc_product->wData[i];
            if (ch >= 0x20 && ch <= 0x7E) {
                _deviceName[outIdx++] = static_cast<char>(ch);
            }
        }
        _deviceName[outIdx] = '\0';
        if (outIdx > 0) {
            return;
        }
    }

    if (_vid == 0x0483 && _pid == 0x5740) {
        snprintf(_deviceName, sizeof(_deviceName), "STM32 Betaflight");
    } else if (_vid == 0x2E3C) {
        snprintf(_deviceName, sizeof(_deviceName), "AT32 Betaflight");
    } else if (_chipType == ChipType::CP210X) {
        snprintf(_deviceName, sizeof(_deviceName), "CP210x UART");
    } else if (_chipType == ChipType::CH34X) {
        snprintf(_deviceName, sizeof(_deviceName), "CH34x UART");
    } else if (_chipType == ChipType::FTDI) {
        snprintf(_deviceName, sizeof(_deviceName), "FTDI UART");
    } else {
        snprintf(_deviceName, sizeof(_deviceName), "FC %04X:%04X", _vid, _pid);
    }
}

void UsbCdcHost::handleNewDevice(uint8_t devAddr) {
    if (_devHdl != nullptr) {
        return;
    }

    if (usb_host_device_open(_clientHdl, devAddr, &_devHdl) != ESP_OK) {
        snprintf(_statusText, sizeof(_statusText), "USB open fail");
        return;
    }

    _usbDevCount = 1;

    const usb_device_desc_t* devDesc = nullptr;
    if (usb_host_get_device_descriptor(_devHdl, &devDesc) == ESP_OK && devDesc) {
        _vid = devDesc->idVendor;
        _pid = devDesc->idProduct;
    }

    detectChipType();

    usb_device_info_t devInfo = {};
    if (usb_host_device_info(_devHdl, &devInfo) == ESP_OK) {
        extractProductString(devInfo);
    } else {
        snprintf(_deviceName, sizeof(_deviceName), "FC %04X:%04X", _vid, _pid);
    }

    const usb_config_desc_t* cfgDesc = nullptr;
    if (usb_host_get_active_config_descriptor(_devHdl, &cfgDesc) != ESP_OK || !cfgDesc) {
        snprintf(_statusText, sizeof(_statusText), "No USB cfg");
        cleanupDevice();
        return;
    }

    if (!parseDescriptors(cfgDesc)) {
        snprintf(_statusText, sizeof(_statusText), "No Serial EP");
        cleanupDevice();
        return;
    }

    if (_commIfNum >= 0 && _commIfNum != _dataIfNum) {
        if (usb_host_interface_claim(_clientHdl, _devHdl, _commIfNum, _commAlt) == ESP_OK) {
            _commClaimed = true;
        }
    }

    if (usb_host_interface_claim(_clientHdl, _devHdl, _dataIfNum, _dataAlt) != ESP_OK) {
        snprintf(_statusText, sizeof(_statusText), "Claim fail");
        cleanupDevice();
        return;
    }
    _dataClaimed = true;

    const size_t inBufSize = _epInMps > 0 ? _epInMps : 64;
    const size_t outBufSize = _epOutMps > 0 ? _epOutMps : 64;

    if (usb_host_transfer_alloc(64, 0, &_ctrlXfer) != ESP_OK ||
        usb_host_transfer_alloc(inBufSize, 0, &_inXfer) != ESP_OK ||
        usb_host_transfer_alloc(outBufSize, 0, &_outXfer) != ESP_OK) {
        snprintf(_statusText, sizeof(_statusText), "Xfer alloc err");
        cleanupDevice();
        return;
    }

    clearBuffers();
    _closing = false;
    _connected = false;
    _initStep = 0;
    snprintf(_statusText, sizeof(_statusText), "Init USB...");

    submitNextInitStep();
}

void UsbCdcHost::submitNextInitStep() {
    if (_closing || !_devHdl || !_ctrlXfer) {
        return;
    }

    const uint16_t targetIf = (_commIfNum >= 0) ? static_cast<uint16_t>(_commIfNum)
                                                : static_cast<uint16_t>(_dataIfNum);

    auto* setup = reinterpret_cast<usb_setup_packet_t*>(_ctrlXfer->data_buffer);
    size_t payloadLen = 0;
    bool done = false;

    switch (_chipType) {
        case ChipType::CDC_ACM:
            if (_initStep == 0) {
                setup->bmRequestType = 0x21;
                setup->bRequest      = CDC_REQ_SET_LINE_CODING;
                setup->wValue        = 0;
                setup->wIndex        = targetIf;
                setup->wLength       = sizeof(CdcLineCoding);

                auto* lc = reinterpret_cast<CdcLineCoding*>(_ctrlXfer->data_buffer + sizeof(usb_setup_packet_t));
                lc->dwDTERate   = AppConfig::USB_CDC_BAUDRATE;
                lc->bCharFormat = 0;
                lc->bParityType = 0;
                lc->bDataBits   = 8;
                payloadLen = sizeof(CdcLineCoding);
            } else if (_initStep == 1) {
                // DTR=1, RTS=1 (required by Betaflight STM32/AT32 VCP!)
                setup->bmRequestType = 0x21;
                setup->bRequest      = CDC_REQ_SET_CONTROL_LINE_STATE;
                setup->wValue        = 0x0003;
                setup->wIndex        = targetIf;
                setup->wLength       = 0;
            } else {
                done = true;
            }
            break;

        case ChipType::CP210X:
            if (_initStep == 0) {
                // CP210X_IFC_ENABLE = 1
                setup->bmRequestType = 0x41;
                setup->bRequest      = 0x00;
                setup->wValue        = 0x0001;
                setup->wIndex        = static_cast<uint16_t>(_dataIfNum);
                setup->wLength       = 0;
            } else if (_initStep == 1) {
                // CP210X_SET_BAUDRATE (115200 LE)
                setup->bmRequestType = 0x41;
                setup->bRequest      = 0x1E;
                setup->wValue        = 0;
                setup->wIndex        = static_cast<uint16_t>(_dataIfNum);
                setup->wLength       = 4;
                uint32_t baud = AppConfig::USB_CDC_BAUDRATE;
                memcpy(_ctrlXfer->data_buffer + sizeof(usb_setup_packet_t), &baud, 4);
                payloadLen = 4;
            } else if (_initStep == 2) {
                // CP210X_SET_LINE_CTL: 8N1 (0x0800)
                setup->bmRequestType = 0x41;
                setup->bRequest      = 0x03;
                setup->wValue        = 0x0800;
                setup->wIndex        = static_cast<uint16_t>(_dataIfNum);
                setup->wLength       = 0;
            } else if (_initStep == 3) {
                // CP210X_SET_MHS: DTR=1, RTS=1 (0x0303)
                setup->bmRequestType = 0x41;
                setup->bRequest      = 0x07;
                setup->wValue        = 0x0303;
                setup->wIndex        = static_cast<uint16_t>(_dataIfNum);
                setup->wLength       = 0;
            } else {
                done = true;
            }
            break;

        case ChipType::CH34X:
            if (_initStep == 0) {
                // CH34X serial init
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0xA1;
                setup->wValue        = 0;
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else if (_initStep == 1) {
                // CH34X 115200 baud: reg 0x1312 -> factor=0xCC, prescaler=0x03 -> 0xCC03
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x9A;
                setup->wValue        = 0x1312;
                setup->wIndex        = 0xCC03;
                setup->wLength       = 0;
            } else if (_initStep == 2) {
                // CH34X 8N1: reg 0x2518 -> 0x00C3
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x9A;
                setup->wValue        = 0x2518;
                setup->wIndex        = 0x00C3;
                setup->wLength       = 0;
            } else if (_initStep == 3) {
                // CH34X modem control: DTR+RTS active (active low: ~0x60)
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0xA4;
                setup->wValue        = static_cast<uint16_t>(~(0x20 | 0x40));
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else {
                done = true;
            }
            break;

        case ChipType::FTDI:
            if (_initStep == 0) {
                // FTDI reset
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x00;
                setup->wValue        = 0x0000;
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else if (_initStep == 1) {
                // FTDI 115200 baud (divisor 26 = 0x001A)
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x03;
                setup->wValue        = 0x001A;
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else if (_initStep == 2) {
                // FTDI 8N1
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x04;
                setup->wValue        = 0x0008;
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else if (_initStep == 3) {
                // FTDI DTR=1, RTS=1
                setup->bmRequestType = 0x40;
                setup->bRequest      = 0x01;
                setup->wValue        = 0x0303;
                setup->wIndex        = 0;
                setup->wLength       = 0;
            } else {
                done = true;
            }
            break;
    }

    if (done) {
        _connected = true;
        snprintf(_statusText, sizeof(_statusText), "Connected");
        if (_sd) {
            _sd->logf("USB", "Init OK: %s (%04X:%04X %s) EP_IN=0x%02X(%u) EP_OUT=0x%02X(%u)",
                      _deviceName, _vid, _pid, chipTypeStr(static_cast<int>(_chipType)),
                      _epInAddr, static_cast<unsigned>(_epInMps),
                      _epOutAddr, static_cast<unsigned>(_epOutMps));
        }
        submitInTransfer();
        return;
    }

    _ctrlXfer->device_handle = _devHdl;
    _ctrlXfer->bEndpointAddress = 0;
    _ctrlXfer->callback = ctrlTransferCb;
    _ctrlXfer->context = this;
    _ctrlXfer->num_bytes = sizeof(usb_setup_packet_t) + payloadLen;

    _ctrlPending = true;
    if (usb_host_transfer_submit_control(_clientHdl, _ctrlXfer) != ESP_OK) {
        _ctrlPending = false;
        _initStep++;
        submitNextInitStep();
    }
}

void UsbCdcHost::ctrlTransferCb(usb_transfer_t* xfer) {
    auto* self = static_cast<UsbCdcHost*>(xfer->context);
    if (!self) {
        return;
    }

    self->_ctrlPending = false;
    if (self->_closing) {
        return;
    }

    self->_initStep++;
    self->submitNextInitStep();
}

void UsbCdcHost::submitInTransfer() {
    if (_closing || !_connected || !_devHdl || !_inXfer || _inPending) {
        return;
    }

    _inXfer->device_handle = _devHdl;
    _inXfer->bEndpointAddress = _epInAddr;
    _inXfer->callback = inTransferCb;
    _inXfer->context = this;
    _inXfer->num_bytes = _epInMps;

    _inPending = true;
    esp_err_t err = usb_host_transfer_submit(_inXfer);
    if (err != ESP_OK) {
        _inPending = false;
        _submitErrCount++;
        uint32_t now = millis();
        if (_sd && (now - _lastErrLogMs >= 1000UL)) {
            _lastErrLogMs = now;
            _sd->logf("USB", "IN submit fail err=%d (cnt=%lu)",
                      static_cast<int>(err), static_cast<unsigned long>(_submitErrCount));
        }
    }
}

void UsbCdcHost::inTransferCb(usb_transfer_t* xfer) {
    auto* self = static_cast<UsbCdcHost*>(xfer->context);
    if (!self) {
        return;
    }

    self->_inPending = false;

    if (xfer->status == USB_TRANSFER_STATUS_COMPLETED && xfer->actual_num_bytes > 0) {
        const uint8_t* data = xfer->data_buffer;
        size_t len = static_cast<size_t>(xfer->actual_num_bytes);

        // FTDI prepends 2 modem-status bytes to every IN packet
        if (self->_chipType == ChipType::FTDI) {
            if (len <= 2) {
                len = 0;
            } else {
                data += 2;
                len -= 2;
            }
        }

        if (len > 0 && self->_rxStream) {
            size_t queued = xStreamBufferSend(self->_rxStream, data, len, 0);
            if (queued < len) {
                self->_rxDropBytes += static_cast<uint32_t>(len - queued);
                uint32_t now = millis();
                if (self->_sd && (now - self->_lastErrLogMs >= 1000UL)) {
                    self->_lastErrLogMs = now;
                    self->_sd->logf("USB", "RX stream overflow! drop=%luB totalDrop=%luB",
                                    static_cast<unsigned long>(len - queued),
                                    static_cast<unsigned long>(self->_rxDropBytes));
                }
            }
            self->_rxBytes += static_cast<uint32_t>(len);
            self->_lastRxMs = millis();
        }
    } else if (xfer->status != USB_TRANSFER_STATUS_COMPLETED &&
               xfer->status != USB_TRANSFER_STATUS_CANCELED) {
        self->_inErrCount++;
        uint32_t now = millis();
        if (self->_sd && (now - self->_lastErrLogMs >= 1000UL)) {
            self->_lastErrLogMs = now;
            self->_sd->logf("USB", "IN xfer status=%s(%d) inErr=%lu",
                            usbStatusStr(xfer->status), static_cast<int>(xfer->status),
                            static_cast<unsigned long>(self->_inErrCount));
        }
    }

    if (!self->_closing && self->_connected &&
        xfer->status != USB_TRANSFER_STATUS_NO_DEVICE &&
        xfer->status != USB_TRANSFER_STATUS_CANCELED) {
        self->submitInTransfer();
    }
}

void UsbCdcHost::pumpTxQueue() {
    if (_outPending || !_outXfer || !_devHdl || !_txStream) {
        return;
    }

    const size_t maxChunk = _epOutMps > 0 ? _epOutMps : 64;
    const size_t got = xStreamBufferReceive(_txStream, _outXfer->data_buffer, maxChunk, 0);
    if (got == 0) {
        return;
    }

    _outXfer->device_handle = _devHdl;
    _outXfer->bEndpointAddress = _epOutAddr;
    _outXfer->callback = outTransferCb;
    _outXfer->context = this;
    _outXfer->num_bytes = got;

    _outPending = true;
    esp_err_t err = usb_host_transfer_submit(_outXfer);
    if (err != ESP_OK) {
        _outPending = false;
        _submitErrCount++;
        uint32_t now = millis();
        if (_sd && (now - _lastErrLogMs >= 1000UL)) {
            _lastErrLogMs = now;
            _sd->logf("USB", "OUT submit fail err=%d len=%u",
                      static_cast<int>(err), static_cast<unsigned>(got));
        }
    }
}

void UsbCdcHost::outTransferCb(usb_transfer_t* xfer) {
    auto* self = static_cast<UsbCdcHost*>(xfer->context);
    if (!self) {
        return;
    }

    self->_outPending = false;

    if (xfer->status == USB_TRANSFER_STATUS_COMPLETED && xfer->actual_num_bytes > 0) {
        self->_txBytes += static_cast<uint32_t>(xfer->actual_num_bytes);
        self->_lastTxMs = millis();
    } else if (xfer->status != USB_TRANSFER_STATUS_COMPLETED &&
               xfer->status != USB_TRANSFER_STATUS_CANCELED) {
        self->_outErrCount++;
        uint32_t now = millis();
        if (self->_sd && (now - self->_lastErrLogMs >= 1000UL)) {
            self->_lastErrLogMs = now;
            self->_sd->logf("USB", "OUT xfer status=%s(%d) outErr=%lu",
                            usbStatusStr(xfer->status), static_cast<int>(xfer->status),
                            static_cast<unsigned long>(self->_outErrCount));
        }
    }

    if (!self->_closing && self->_connected) {
        self->pumpTxQueue();
    }
}

void UsbCdcHost::handleDeviceGone(usb_device_handle_t devHdl) {
    if (devHdl != _devHdl) {
        return;
    }

    if (_sd) {
        _sd->logf("USB", "DEV_GONE (%s %04X:%04X) rx=%luB tx=%luB drop=%luB err=%lu/%lu/%lu",
                  _deviceName, _vid, _pid,
                  static_cast<unsigned long>(_rxBytes), static_cast<unsigned long>(_txBytes),
                  static_cast<unsigned long>(_rxDropBytes),
                  static_cast<unsigned long>(_inErrCount), static_cast<unsigned long>(_outErrCount),
                  static_cast<unsigned long>(_submitErrCount));
    }

    _connected = false;
    _closing = true;
    _initStep = 0;
    _usbDevCount = 0;
    snprintf(_statusText, sizeof(_statusText), "Plug in FC");
    snprintf(_deviceName, sizeof(_deviceName), "No FC");

    if (_epInAddr != 0) {
        usb_host_endpoint_halt(_devHdl, _epInAddr);
        usb_host_endpoint_flush(_devHdl, _epInAddr);
        usb_host_endpoint_clear(_devHdl, _epInAddr);
    }
    if (_epOutAddr != 0) {
        usb_host_endpoint_halt(_devHdl, _epOutAddr);
        usb_host_endpoint_flush(_devHdl, _epOutAddr);
        usb_host_endpoint_clear(_devHdl, _epOutAddr);
    }

    if (!_inPending && !_outPending && !_ctrlPending) {
        cleanupDevice();
    }
}

void UsbCdcHost::cleanupDevice() {
    if (_ctrlXfer) {
        usb_host_transfer_free(_ctrlXfer);
        _ctrlXfer = nullptr;
    }
    if (_inXfer) {
        usb_host_transfer_free(_inXfer);
        _inXfer = nullptr;
    }
    if (_outXfer) {
        usb_host_transfer_free(_outXfer);
        _outXfer = nullptr;
    }

    if (_devHdl) {
        if (_commClaimed && _commIfNum >= 0) {
            usb_host_interface_release(_clientHdl, _devHdl, _commIfNum);
            _commClaimed = false;
        }
        if (_dataClaimed && _dataIfNum >= 0) {
            usb_host_interface_release(_clientHdl, _devHdl, _dataIfNum);
            _dataClaimed = false;
        }
        usb_host_device_close(_clientHdl, _devHdl);
        _devHdl = nullptr;
    }

    _closing = false;
    _connected = false;
    _initStep = 0;
    _commIfNum = -1;
    _dataIfNum = -1;
    _epInAddr = 0;
    _epOutAddr = 0;
    _vid = 0;
    _pid = 0;
    clearBuffers();
}
