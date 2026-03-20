#include "ble_hid.h"

BleHid bleHid;

// ---- HID Report Descriptor: Keyboard (ID1) + Mouse (ID2) + Consumer (ID3) ----
static const uint8_t hidReportDescriptor[] = {
    // ===== Keyboard =====
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    // Modifier keys (8 bits)
    0x05, 0x07,        //   Usage Page (Key Codes)
    0x19, 0xE0,        //   Usage Minimum (224) Left Control
    0x29, 0xE7,        //   Usage Maximum (231) Right GUI
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data, Variable, Absolute)
    // Reserved byte
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x01,        //   Input (Constant)
    // LED output (5 bits + 3 padding)
    0x95, 0x05,        //   Report Count (5)
    0x75, 0x01,        //   Report Size (1)
    0x05, 0x08,        //   Usage Page (LEDs)
    0x19, 0x01,        //   Usage Minimum (Num Lock)
    0x29, 0x05,        //   Usage Maximum (Kana)
    0x91, 0x02,        //   Output (Data, Variable, Absolute)
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x03,        //   Report Size (3)
    0x91, 0x01,        //   Output (Constant)
    // Key array (6 bytes)
    0x95, 0x06,        //   Report Count (6)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x65,        //   Logical Maximum (101)
    0x05, 0x07,        //   Usage Page (Key Codes)
    0x19, 0x00,        //   Usage Minimum (0)
    0x29, 0x65,        //   Usage Maximum (101)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection

    // ===== Mouse =====
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x02,        //   Report ID (2)
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    // Buttons (3 bits + 5 padding)
    0x05, 0x09,        //     Usage Page (Buttons)
    0x19, 0x01,        //     Usage Minimum (1)
    0x29, 0x03,        //     Usage Maximum (3)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x03,        //     Report Count (3)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data, Variable, Absolute)
    0x95, 0x01,        //     Report Count (1)
    0x75, 0x05,        //     Report Size (5)
    0x81, 0x01,        //     Input (Constant)
    // X, Y (relative, int8)
    0x05, 0x01,        //     Usage Page (Generic Desktop)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x02,        //     Report Count (2)
    0x81, 0x06,        //     Input (Data, Variable, Relative)
    // Scroll wheel (relative, int8)
    0x09, 0x38,        //     Usage (Wheel)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x06,        //     Input (Data, Variable, Relative)
    0xC0,              //   End Collection (Physical)
    0xC0,              // End Collection

    // ===== Consumer Control =====
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x03,        //   Report ID (3)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x03,  //   Logical Maximum (1023)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x03,  //   Usage Maximum (1023)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection
};

// ---- Server Callbacks ----
class ServerCB : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* srv) override {
        bleHid._connected = true;
        Serial.println("BLE connected");
    }
    void onDisconnect(NimBLEServer* srv) override {
        bleHid._connected = false;
        Serial.println("BLE disconnected, restarting advertising");
        NimBLEDevice::startAdvertising();
    }
};

static ServerCB serverCB;

// ---- Layout Characteristic Callback ----
static const char* LAYOUT_SERVICE_UUID = "e97a0001-0000-4c6b-b2a8-e4c5b1e0f8a2";
static const char* LAYOUT_CHAR_UUID    = "e97a0002-0000-4c6b-b2a8-e4c5b1e0f8a2";

class LayoutCharCB : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pCharacteristic) override {
        std::string val = pCharacteristic->getValue();
        if (val.empty()) return;
        bleHid._currentLayout = String(val.c_str(), val.length());
        Serial.printf("BLE layout received: %s\n", bleHid._currentLayout.c_str());
        if (bleHid._onLayoutChange) {
            bleHid._onLayoutChange(bleHid._currentLayout.c_str());
        }
    }
};

static LayoutCharCB layoutCharCB;

// ---- Public API ----

void BleHid::begin() {
    NimBLEDevice::init("ESP32 Keyboard");
    NimBLEDevice::setSecurityAuth(true, false, false); // bonding, no MITM, no SC
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

    NimBLEServer* server = NimBLEDevice::createServer();
    server->setCallbacks(&serverCB);

    _hid = new NimBLEHIDDevice(server);
    _hid->manufacturer("LilyGo");
    _hid->pnp(0x02, 0xE502, 0xA111, 0x0210);
    _hid->hidInfo(0x00, 0x02); // Not localized, normally connectable
    _hid->reportMap((uint8_t*)hidReportDescriptor, sizeof(hidReportDescriptor));

    _inputKbd      = _hid->inputReport(1);
    _inputMouse    = _hid->inputReport(2);
    _inputConsumer = _hid->inputReport(3);

    // Output report for keyboard LEDs (not used, but required by some hosts)
    _hid->outputReport(1);

    _hid->setBatteryLevel(100);
    _hid->startServices();

    // Layout service (PC writes current layout here)
    _layoutService = server->createService(LAYOUT_SERVICE_UUID);
    _layoutChar = _layoutService->createCharacteristic(
        LAYOUT_CHAR_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::NOTIFY
    );
    _layoutChar->setCallbacks(&layoutCharCB);
    _layoutService->start();

    // Advertising
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->setAppearance(0x03C1); // HID Keyboard
    adv->addServiceUUID(_hid->hidService()->getUUID());
    adv->setScanResponse(true);
    adv->start();

    Serial.println("BLE HID started, advertising...");
}

bool BleHid::isConnected() {
    return _connected;
}

void BleHid::sendKey(uint8_t modifier, uint8_t keycode) {
    if (!_connected) return;
    uint8_t report[8] = {0};
    report[0] = modifier;
    // report[1] = 0; // reserved
    report[2] = keycode;
    _inputKbd->setValue(report, sizeof(report));
    _inputKbd->notify();
}

void BleHid::sendKeyRelease() {
    if (!_connected) return;
    uint8_t report[8] = {0};
    _inputKbd->setValue(report, sizeof(report));
    _inputKbd->notify();
}

void BleHid::sendMouseMove(int8_t x, int8_t y) {
    if (!_connected) return;
    uint8_t report[4] = {0};
    report[1] = (uint8_t)x;
    report[2] = (uint8_t)y;
    _inputMouse->setValue(report, sizeof(report));
    _inputMouse->notify();
}

void BleHid::sendMouseClick(uint8_t buttons) {
    if (!_connected) return;
    uint8_t report[4] = {0};
    report[0] = buttons;
    _inputMouse->setValue(report, sizeof(report));
    _inputMouse->notify();
}

void BleHid::sendMouseRelease() {
    if (!_connected) return;
    uint8_t report[4] = {0};
    _inputMouse->setValue(report, sizeof(report));
    _inputMouse->notify();
}

void BleHid::sendMouseScroll(int8_t scroll) {
    if (!_connected) return;
    uint8_t report[4] = {0};
    report[3] = (uint8_t)scroll;
    _inputMouse->setValue(report, sizeof(report));
    _inputMouse->notify();
}

void BleHid::sendConsumerKey(uint16_t usage) {
    if (!_connected) return;
    uint8_t report[2];
    report[0] = usage & 0xFF;
    report[1] = (usage >> 8) & 0xFF;
    _inputConsumer->setValue(report, sizeof(report));
    _inputConsumer->notify();
}

void BleHid::sendConsumerRelease() {
    if (!_connected) return;
    uint8_t report[2] = {0, 0};
    _inputConsumer->setValue(report, sizeof(report));
    _inputConsumer->notify();
}

void BleHid::setBatteryLevel(uint8_t level) {
    if (_hid) _hid->setBatteryLevel(level);
}

void BleHid::setOnLayoutChange(void (*cb)(const char*)) {
    _onLayoutChange = cb;
}

const String& BleHid::getCurrentLayout() {
    return _currentLayout;
}

void BleHid::notifyLayout(const char* layout) {
    _currentLayout = layout;
    if (_connected && _layoutChar) {
        _layoutChar->setValue((const uint8_t*)layout, strlen(layout));
        _layoutChar->notify();
        Serial.printf("BLE layout notify: %s\n", layout);
    }
}
