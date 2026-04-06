#pragma once
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

class BleHid {
public:
    void begin();
    bool isConnected();
    void startFastAdvertising();
    void savePeerAddress();
    void clearSavedPeer();
    void sendKey(uint8_t modifier, uint8_t keycode);
    void sendKeyRelease();
    void sendMouseMove(int8_t x, int8_t y);
    void sendMouseClick(uint8_t buttons);
    void sendMouseRelease();
    void sendMouseScroll(int8_t scroll);
    void sendConsumerKey(uint16_t usage);
    void sendConsumerRelease();
    void setBatteryLevel(uint8_t level);

    void setOnLayoutChange(void (*cb)(const char*));
    const String& getCurrentLayout();
    void notifyLayout(const char* layout);

private:
    NimBLEHIDDevice*      _hid = nullptr;
    NimBLECharacteristic* _inputKbd = nullptr;
    NimBLECharacteristic* _inputMouse = nullptr;
    NimBLECharacteristic* _inputConsumer = nullptr;
    NimBLEService*        _layoutService = nullptr;
    NimBLECharacteristic* _layoutChar = nullptr;
    bool _connected = false;
    String _currentLayout = "en";
    void (*_onLayoutChange)(const char*) = nullptr;

    static void onConnect(NimBLEServer* srv);
    static void onDisconnect(NimBLEServer* srv);

    friend class ServerCB;
    friend class LayoutCharCB;
};

extern BleHid bleHid;
