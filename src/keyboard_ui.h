#pragma once
#include <TFT_eSPI.h>

enum KeyboardLayout { LAYOUT_EN, LAYOUT_RU, LAYOUT_NUM, LAYOUT_MEDIA, LAYOUT_FN };

struct KeyDef {
    int16_t x, y, w, h;
    uint8_t hidKeycode;   // HID keycode (0 for special)
    char    enLabel;      // ASCII label for EN
    uint8_t ruIdx;        // index into Cyrillic label table (255 = use enLabel)
    uint8_t flags;        // 1=shift, 2=backspace, 4=enter, 8=numrow, 16=space
};

struct MediaKeyDef {
    int16_t  x, y, w, h;
    uint16_t consumerCode;
    const char* label;
};

// HID modifier bits
#define MOD_LCTRL  0x01
#define MOD_LSHIFT 0x02
#define MOD_LALT   0x04
#define MOD_LGUI   0x08

class KeyboardUI {
public:
    void init();
    void draw(TFT_eSprite &spr, bool bleConnected, uint8_t batteryPercent = 100);
    // Returns HID keycode of pressed key, 0 if none. Sets modifier/consumerCode as needed.
    int  handleTouch(int16_t tx, int16_t ty, uint8_t &modifier, uint16_t &consumerCode);
    // Track finger position for visual feedback only (no HID action)
    void trackTouch(int16_t tx, int16_t ty);
    // Clear popup state after release
    void clearPopup();
    void setLayout(KeyboardLayout layout);
    KeyboardLayout getLayout() const { return _layout; }
    void cycleLayout();
    bool isShiftActive() const { return _shift; }

    // Track pressed key for visual feedback
    int  pressedKeyIdx = -1;

private:
    KeyboardLayout _layout = LAYOUT_EN;
    KeyboardLayout _prevAlphaLayout = LAYOUT_EN; // remembered EN/RU for ABC return
    bool _shift = false;
    bool _ctrl = false;
    bool _alt = false;
    bool _win = false;

    // Popup state for iPhone-style key preview
    struct {
        bool active = false;
        int16_t x, y, w, h;    // original key bounds
        char label[8] = {0};   // ASCII label
        uint8_t cyrIdx = 255;  // Cyrillic bitmap index (255 = use label)
    } _popup;

    void drawKey(TFT_eSprite &spr, int16_t x, int16_t y, int16_t w, int16_t h,
                 const char* label, bool pressed, uint16_t bg, uint16_t fg);
    void drawCyrLabel(TFT_eSprite &spr, int16_t cx, int16_t cy, uint8_t idx, uint16_t color);
    void drawPopup(TFT_eSprite &spr);
    void drawStatusBar(TFT_eSprite &spr, bool bleConnected, uint8_t batteryPercent);
    bool isModActive(uint8_t modBit) const;
};

extern KeyboardUI kbdUI;
