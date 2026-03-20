/**
 * BLE-Keyboard.ino
 * BLE HID Keyboard + Mouse for LilyGo T-Display-S3
 *
 * Turns the device into a BLE composite HID device:
 *   - Touchscreen QWERTY keyboard (EN / RU / Media layouts)
 *   - Touchscreen mouse trackpad mode
 *
 * Button 1 (GPIO 0):  Switch Keyboard <-> Mouse mode
 * Button 2 (GPIO 14): Cycle keyboard layouts: EN -> RU -> Media -> EN
 */

#include <Wire.h>
#include <SPI.h>
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <TouchDrvCSTXXX.hpp>

#include "pin_config.h"
#include "ble_hid.h"
#include <NimBLEDevice.h>
#include "keyboard_ui.h"
#include "mouse_mode.h"

// ---- State ----
enum AppMode { MODE_KEYBOARD, MODE_MOUSE };
static AppMode currentMode = MODE_KEYBOARD;

// ---- Hardware ----
static TFT_eSPI tft;
static TFT_eSprite spr(&tft);
static TouchDrvCSTXXX touch;

// Touch data (up to 5 points)
static int16_t tx[5], ty[5];

// Button debounce
static uint32_t btn1LastPress = 0;
static uint32_t btn2LastPress = 0;
#define BTN_DEBOUNCE_MS 250

// Keyboard touch state
static bool     kbdTouching = false;
static uint32_t kbdTouchTime = 0;

// Render timing
static uint32_t lastRender = 0;
#define RENDER_INTERVAL_MS 33  // ~30fps

// ---- BLE layout change callback ----
void onLayoutChange(const char* lang) {
    if (strcmp(lang, "en") == 0) {
        kbdUI.setLayout(LAYOUT_EN);
        Serial.println("Layout set to EN via BLE");
    } else if (strcmp(lang, "ru") == 0) {
        kbdUI.setLayout(LAYOUT_RU);
        Serial.println("Layout set to RU via BLE");
    } else {
        Serial.printf("Unknown layout from BLE: %s\n", lang);
    }
}

// ---- Setup ----
void setup() {
    Serial.begin(115200);

    // Power on
    pinMode(PIN_POWER_ON, OUTPUT);
    digitalWrite(PIN_POWER_ON, HIGH);

    // Buttons
    pinMode(PIN_BUTTON_1, INPUT_PULLUP);
    pinMode(PIN_BUTTON_2, INPUT_PULLUP);

    // Display
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Initializing BLE...", 160, 85, 4);

    // Touch
    touch.setPins(BOARD_TOUCH_RST, BOARD_TOUCH_IRQ);
    if (!touch.begin(Wire, CST328_SLAVE_ADDRESS, BOARD_I2C_SDA, BOARD_I2C_SCL)) {
        Serial.println("CST328 not found, trying CST816...");
        if (!touch.begin(Wire, CST816_SLAVE_ADDRESS, BOARD_I2C_SDA, BOARD_I2C_SCL)) {
            Serial.println("No touch device found!");
            tft.fillScreen(TFT_RED);
            tft.drawString("TOUCH ERROR", 160, 85, 4);
            while (1) delay(1000);
        }
    }
    touch.disableAutoSleep();
    touch.setSwapXY(true);
    touch.setMaxCoordinates(320, 170);
    touch.setMirrorXY(false, true);
    Serial.printf("Touch: %s, max %d points\n", touch.getModelName(), touch.getSupportTouchPoint());

    // Sprite for double-buffering (full screen)
    spr.setColorDepth(16);
    if (!spr.createSprite(320, 170)) {
        Serial.println("Sprite creation failed, trying 8-bit");
        spr.setColorDepth(8);
        spr.createSprite(320, 170);
    }

    // Clear BLE bonds if Button 2 (GPIO 14) is held during boot
    if (digitalRead(PIN_BUTTON_2) == LOW) {
        tft.fillScreen(TFT_BLACK);
        tft.drawString("Clearing BLE bonds...", 160, 85, 4);
        NimBLEDevice::init("ESP32 Keyboard");
        NimBLEDevice::deleteAllBonds();
        NimBLEDevice::deinit(true);
        tft.drawString("Done! Restarting...", 160, 120, 2);
        delay(1500);
        ESP.restart();
    }

    // BLE HID
    bleHid.begin();
    bleHid.setOnLayoutChange(onLayoutChange);

    // UI init
    kbdUI.init();
    mouseMode.init();

    Serial.println("Setup complete");
}

// ---- Button handling ----
void handleButtons() {
    uint32_t now = millis();

    // Button 1: switch mode
    if (digitalRead(PIN_BUTTON_1) == LOW && now - btn1LastPress > BTN_DEBOUNCE_MS) {
        btn1LastPress = now;
        currentMode = (currentMode == MODE_KEYBOARD) ? MODE_MOUSE : MODE_KEYBOARD;
        kbdTouching = false;
        kbdUI.pressedKeyIdx = -1;
        Serial.printf("Mode: %s\n", currentMode == MODE_KEYBOARD ? "Keyboard" : "Mouse");
    }

    // Button 2: cycle layout (only in keyboard mode)
    if (digitalRead(PIN_BUTTON_2) == LOW && now - btn2LastPress > BTN_DEBOUNCE_MS) {
        btn2LastPress = now;
        if (currentMode == MODE_KEYBOARD) {
            kbdUI.cycleLayout();
            // // Уведомить ПК о смене раскладки
            // KeyboardLayout lay = kbdUI.getLayout();
            // const char* layStr = (lay == LAYOUT_RU) ? "ru" : (lay == LAYOUT_EN) ? "en" : "media";
            // bleHid.notifyLayout(layStr);
            Serial.printf("Layout: %d\n", kbdUI.getLayout());
        }
    }
}

// ---- Keyboard touch handling ----
void handleKeyboardTouch(uint8_t touched) {
    static bool modifierSticky = false;

    if (touched > 0 && !kbdTouching) {
        // New touch
        kbdTouching = true;
        kbdTouchTime = millis();

        uint8_t modifier = 0;
        uint16_t consumerCode = 0;
        int keycode = kbdUI.handleTouch(tx[0], ty[0], modifier, consumerCode);

        if (keycode == -2) {
            // Consumer key
            bleHid.sendConsumerKey(consumerCode);
            modifierSticky = false;
        } else if (keycode == -4) {
            // Instant modifier combo (e.g. Alt+Shift for language switch)
            bleHid.sendKey(modifier, 0);
            bleHid.sendKeyRelease();
            modifierSticky = false;
        } else if (keycode == -3) {
            // Modifier-only (toggle on/off)
            bleHid.sendKey(modifier, 0);
            modifierSticky = (modifier != 0);
        } else if (keycode > 0) {
            // Regular key
            bleHid.sendKey(modifier, (uint8_t)keycode);
            modifierSticky = false;
        }
        // keycode == -1: layout switch, no HID send
        // keycode == 0: no key hit
    }

    if (touched == 0 && kbdTouching) {
        // Release
        kbdTouching = false;
        kbdUI.pressedKeyIdx = -1;

        if (!modifierSticky) {
            // Release any held keys
            bleHid.sendKeyRelease();
            bleHid.sendConsumerRelease();
        }
    }
}

// ---- Mouse touch handling ----
static uint8_t prevTouchCount = 0;

void handleMouseTouch(uint8_t touched) {
    if (touched > 0) {
        mouseMode.handleTouch(touched, tx, ty);
    } else if (prevTouchCount > 0) {
        mouseMode.handleRelease(prevTouchCount);
    }
    prevTouchCount = touched;
}

// ---- Main loop ----
void loop() {
    handleButtons();

    // Read touch
    uint8_t touched = touch.getPoint(tx, ty, touch.getSupportTouchPoint());

    // Process touch based on mode
    if (currentMode == MODE_KEYBOARD) {
        handleKeyboardTouch(touched);
    } else {
        handleMouseTouch(touched);
    }

    // Render at ~30fps
    uint32_t now = millis();
    if (now - lastRender >= RENDER_INTERVAL_MS) {
        lastRender = now;

        spr.fillSprite(TFT_BLACK);

        bool connected = bleHid.isConnected();
        if (currentMode == MODE_KEYBOARD) {
            kbdUI.draw(spr, connected);
        } else {
            mouseMode.draw(spr, connected);
        }

        spr.pushSprite(0, 0);
    }

    delay(5);
}

// ---- TFT Pin check ----
#if PIN_LCD_WR  != TFT_WR || \
    PIN_LCD_RD  != TFT_RD || \
    PIN_LCD_CS  != TFT_CS || \
    PIN_LCD_DC  != TFT_DC || \
    PIN_LCD_RES != TFT_RST || \
    PIN_LCD_D0  != TFT_D0 || \
    PIN_LCD_D1  != TFT_D1 || \
    PIN_LCD_D2  != TFT_D2 || \
    PIN_LCD_D3  != TFT_D3 || \
    PIN_LCD_D4  != TFT_D4 || \
    PIN_LCD_D5  != TFT_D5 || \
    PIN_LCD_D6  != TFT_D6 || \
    PIN_LCD_D7  != TFT_D7 || \
    PIN_LCD_BL  != TFT_BL || \
    TFT_BACKLIGHT_ON != HIGH || \
    170 != TFT_WIDTH || \
    320 != TFT_HEIGHT
#error "Error! Please make sure <User_Setups/Setup206_LilyGo_T_Display_S3.h> is selected in <TFT_eSPI/User_Setup_Select.h>"
#endif
