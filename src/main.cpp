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
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"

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

// Sleep mode
static uint32_t lastActivityTime = 0;
#define SLEEP_TIMEOUT_MS 60000  // 1 minute of inactivity

// Battery
static uint8_t batteryPercent = 100;
static uint32_t lastBatteryRead = 0;
#define BATTERY_READ_INTERVAL_MS 10000  // read every 10s

// ---- Activity tracking & power ----
void resetActivity() {
    lastActivityTime = millis();
}

uint8_t readBatteryPercent() {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += analogReadMilliVolts(PIN_BAT_VOLT);
    }
    uint32_t batMv = (sum / 16) * 2;  // voltage divider 1:2
    if (batMv > 4200) batMv = 4200;
    if (batMv < 3200) batMv = 3200;
    return (uint8_t)((batMv - 3200) * 100 / 1000);
}

void enterSleep() {
    Serial.println("Entering deep sleep...");

    // Put touch controller into sleep mode
    touch.sleep();

    // Turn off backlight
    digitalWrite(PIN_LCD_BL, LOW);

    // Put LCD controller into sleep mode (command 0x10 = SLPIN)
    tft.writecommand(0x10);
    delay(120);

    // Save last connected peer address for fast reconnect on wake
    bleHid.savePeerAddress();

    // Stop BLE radio (false = keep bonds)
    NimBLEDevice::deinit(false);

    // Close I2C bus (frees pull-up current on SDA/SCL)
    Wire.end();

    // Float all TFT and touch pins to prevent current leakage into unpowered LCD
    const uint8_t floatPins[] = {
        PIN_LCD_RES, PIN_LCD_CS, PIN_LCD_DC, PIN_LCD_WR, PIN_LCD_RD,
        PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
        PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7,
        BOARD_TOUCH_RST, BOARD_TOUCH_IRQ, BOARD_I2C_SCL, BOARD_I2C_SDA
    };
    for (uint8_t pin : floatPins) {
        pinMode(pin, INPUT);
    }

    // Release ADC pin to prevent ADC driver from keeping power domain active
    pinMode(PIN_BAT_VOLT, INPUT);

    // Turn off peripheral power supply (biggest current saver)
    digitalWrite(PIN_POWER_ON, LOW);

    // Properly configure RTC GPIO for wakeup buttons (rtc_gpio_init required before pullup)
    rtc_gpio_init(GPIO_NUM_0);
    rtc_gpio_set_direction(GPIO_NUM_0, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(GPIO_NUM_0);
    rtc_gpio_pullup_en(GPIO_NUM_0);

    rtc_gpio_init(GPIO_NUM_14);
    rtc_gpio_set_direction(GPIO_NUM_14, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(GPIO_NUM_14);
    rtc_gpio_pullup_en(GPIO_NUM_14);

    // Wake on any button press (active LOW)
    esp_sleep_enable_ext1_wakeup(
        (1ULL << GPIO_NUM_0) | (1ULL << GPIO_NUM_14),
        ESP_EXT1_WAKEUP_ANY_LOW
    );

    // Power down unused RTC domains and crystal oscillator
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_SLOW_MEM, ESP_PD_OPTION_ON);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_FAST_MEM, ESP_PD_OPTION_OFF);
    esp_sleep_pd_config(ESP_PD_DOMAIN_XTAL,         ESP_PD_OPTION_OFF);

    // Enter deep sleep — device will restart from setup() on wake
    esp_deep_sleep_start();
}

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
        bleHid.clearSavedPeer();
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

    // Battery ADC
    analogSetPinAttenuation(PIN_BAT_VOLT, ADC_11db);
    batteryPercent = readBatteryPercent();
    lastActivityTime = millis();

    Serial.println("Setup complete");
}

// ---- Button handling ----
void handleButtons() {
    uint32_t now = millis();

    // Reset activity on any button press
    if (digitalRead(PIN_BUTTON_1) == LOW || digitalRead(PIN_BUTTON_2) == LOW) {
        resetActivity();
    }

    // Button 1: switch mode
    if (digitalRead(PIN_BUTTON_1) == LOW && now - btn1LastPress > BTN_DEBOUNCE_MS) {
        btn1LastPress = now;
        currentMode = (currentMode == MODE_KEYBOARD) ? MODE_MOUSE : MODE_KEYBOARD;
        kbdTouching = false;
        kbdUI.pressedKeyIdx = -1;
        Serial.printf("Mode: %s\n", currentMode == MODE_KEYBOARD ? "Keyboard" : "Mouse");
    }

    // Button 2: cycle layout (switch to keyboard mode if in mouse mode)
    if (digitalRead(PIN_BUTTON_2) == LOW && now - btn2LastPress > BTN_DEBOUNCE_MS) {
        btn2LastPress = now;
        if (currentMode == MODE_MOUSE) {
            currentMode = MODE_KEYBOARD;
            Serial.println("Mode: Keyboard (via layout button)");
        } else {
            kbdUI.cycleLayout();
            // // Уведомить ПК о смене раскладки
            // KeyboardLayout lay = kbdUI.getLayout();
            // const char* layStr = (lay == LAYOUT_RU) ? "ru" : (lay == LAYOUT_EN) ? "en" : "media";
            // bleHid.notifyLayout(layStr);
            Serial.printf("Layout: %d\n", kbdUI.getLayout());
        }
    }
}

// ---- Keyboard touch handling (iPhone-style: action on release) ----
static int16_t lastTouchX = 0, lastTouchY = 0;

void handleKeyboardTouch(uint8_t touched) {
    static bool modifierSticky = false;

    if (touched > 0) {
        if (!kbdTouching) {
            kbdTouching = true;
            kbdTouchTime = millis();
        }
        // Track finger movement — update visual highlight + popup
        lastTouchX = tx[0];
        lastTouchY = ty[0];
        kbdUI.trackTouch(tx[0], ty[0]);
    }

    if (touched == 0 && kbdTouching) {
        // Finger lifted — NOW execute the key action
        kbdTouching = false;

        uint8_t modifier = 0;
        uint16_t consumerCode = 0;
        int keycode = kbdUI.handleTouch(lastTouchX, lastTouchY, modifier, consumerCode);

        if (keycode == -2) {
            bleHid.sendConsumerKey(consumerCode);
            bleHid.sendConsumerRelease();
            modifierSticky = false;
        } else if (keycode == -4) {
            bleHid.sendKey(modifier, 0);
            bleHid.sendKeyRelease();
            modifierSticky = false;
        } else if (keycode == -3) {
            bleHid.sendKey(modifier, 0);
            modifierSticky = (modifier != 0);
        } else if (keycode > 0) {
            bleHid.sendKey(modifier, (uint8_t)keycode);
            bleHid.sendKeyRelease();
            modifierSticky = false;
        }

        if (!modifierSticky) {
            bleHid.sendKeyRelease();
            bleHid.sendConsumerRelease();
        }

        kbdUI.clearPopup();
        kbdUI.pressedKeyIdx = -1;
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
    if (touched > 0) resetActivity();

    // Process touch based on mode
    if (currentMode == MODE_KEYBOARD) {
        handleKeyboardTouch(touched);
    } else {
        handleMouseTouch(touched);
    }

    // Check sleep timeout
    if (millis() - lastActivityTime >= SLEEP_TIMEOUT_MS) {
        enterSleep();
    }

    // Render at ~30fps
    uint32_t now = millis();
    if (now - lastRender >= RENDER_INTERVAL_MS) {
        lastRender = now;

        // Update battery periodically
        if (now - lastBatteryRead >= BATTERY_READ_INTERVAL_MS) {
            lastBatteryRead = now;
            batteryPercent = readBatteryPercent();
            bleHid.setBatteryLevel(batteryPercent);
        }

        spr.fillSprite(TFT_BLACK);

        bool connected = bleHid.isConnected();
        if (currentMode == MODE_KEYBOARD) {
            kbdUI.draw(spr, connected, batteryPercent);
        } else {
            mouseMode.draw(spr, connected, batteryPercent);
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
