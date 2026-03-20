#include "mouse_mode.h"
#include "ble_hid.h"
#include <Arduino.h>

MouseMode mouseMode;

void MouseMode::init() {
    _touching = false;
}

float MouseMode::accelerate(float delta) {
    float a = abs(delta);
    float sign = (delta >= 0) ? 1.0f : -1.0f;
    if (a < 3)  return delta;          // slow: 1x
    if (a < 10) return delta * 1.5f;   // medium: 1.5x
    return delta * 2.5f;               // fast: 2.5x
}

void MouseMode::handleTouch(uint8_t touchCount, int16_t *tx, int16_t *ty) {
    if (touchCount == 0) return;

    _lastCount = touchCount;
    if (touchCount > _maxCount) _maxCount = touchCount;

    if (!_touching) {
        // Finger down
        _touching = true;
        _startX = tx[0];
        _startY = ty[0];
        _lastX  = tx[0];
        _lastY  = ty[0];
        _touchStart = millis();
        _totalDist = 0;
        _maxCount = touchCount;
        _inScrollZone = (tx[0] >= SCROLL_ZONE_X);
        _holdFired = false;
        return;
    }

    // Finger moving
    int16_t dx = tx[0] - _lastX;
    int16_t dy = ty[0] - _lastY;
    _lastX = tx[0];
    _lastY = ty[0];
    _totalDist += abs(dx) + abs(dy);

    // Long-press detection: hold in place → right click
    if (!_holdFired && !_inScrollZone && touchCount == 1
        && _totalDist < HOLD_DIST
        && (millis() - _touchStart) >= HOLD_TIME_MS) {
        _holdFired = true;
        bleHid.sendMouseClick(0x02);  // right click press
        delay(50);
        bleHid.sendMouseRelease();
    }

    if (_inScrollZone) {
        // Scroll mode: deltaY maps to scroll
        if (abs(dy) > 0) {
            int8_t scroll = constrain((int)(-dy / 2), -10, 10);
            if (scroll != 0) bleHid.sendMouseScroll(scroll);
        }
    } else {
        // Mouse movement with acceleration
        if (dx != 0 || dy != 0) {
            int8_t mx = constrain((int)accelerate(dx), -127, 127);
            int8_t my = constrain((int)accelerate(dy), -127, 127);
            bleHid.sendMouseMove(mx, my);
        }
    }
}

void MouseMode::handleRelease(uint8_t lastTouchCount) {
    if (!_touching) return;
    _touching = false;

    // If long-press right-click already fired, skip tap detection
    if (_holdFired) return;

    uint32_t elapsed = millis() - _touchStart;

    // Tap detection: short duration + small movement → left click
    if (elapsed < TAP_TIME_MS && _totalDist < TAP_DIST) {
        bleHid.sendMouseClick(0x01);
        delay(50);
        bleHid.sendMouseRelease();
    }
}

void MouseMode::draw(TFT_eSprite &spr, bool bleConnected, uint8_t batteryPercent) {
    // Status bar
    spr.setTextDatum(TL_DATUM);
    spr.setTextColor(TFT_WHITE, TFT_BLACK);
    spr.drawString(bleConnected ? "BLE: Connected" : "BLE: Disconnected", 4, 2, 2);
    spr.setTextDatum(TR_DATUM);
    // Battery icon
    {
        int16_t bx = 252, by = 4;
        spr.drawRect(bx, by, 14, 7, TFT_DARKGREY);
        spr.fillRect(bx + 14, by + 2, 2, 3, TFT_DARKGREY);
        int fillW = constrain((int)(10.0f * batteryPercent / 100.0f), 0, 10);
        uint16_t batColor = (batteryPercent <= 20) ? TFT_RED : (batteryPercent <= 50) ? TFT_YELLOW : TFT_GREEN;
        if (fillW > 0) spr.fillRect(bx + 2, by + 2, fillW, 3, batColor);
    }
    spr.drawString("MOUSE", 316, 2, 2);

    // Divider
    spr.drawFastHLine(0, 16, 320, TFT_DARKGREY);

    // Touchpad area
    spr.fillRect(0, 18, 279, 152, 0x2104); // dark grey

    // Scroll zone
    spr.fillRect(280, 18, 40, 152, 0x3186); // slightly lighter
    spr.drawFastVLine(280, 18, 152, TFT_DARKGREY);

    // Scroll zone label
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(TFT_DARKGREY);
    spr.drawString("SCROLL", 300, 94, 1);

    // Help text
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(TFT_DARKGREY);
    spr.drawString("Tap=Click | Hold=RClick", 140, 94, 2);

    // Touch indicator
    if (_touching) {
        spr.drawCircle(_lastX, _lastY, 3, TFT_CYAN);

        // Long-press progress ring (Windows-tablet style)
        if (!_holdFired && !_inScrollZone && _totalDist < HOLD_DIST) {
            uint32_t elapsed = millis() - _touchStart;
            if (elapsed > 80) {
                float progress = constrain((float)elapsed / HOLD_TIME_MS, 0.0f, 1.0f);
                int endAngle = (int)(360.0f * progress);
                int cx = _lastX, cy = _lastY;
                int r = 18;
                for (int a = 0; a < endAngle; a += 3) {
                    float rad = (a - 90) * DEG_TO_RAD;  // start from top
                    int px = cx + (int)(r * cosf(rad));
                    int py = cy + (int)(r * sinf(rad));
                    spr.fillCircle(px, py, 1, TFT_WHITE);
                }
            }
        }
    }
}
