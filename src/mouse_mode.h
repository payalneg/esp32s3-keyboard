#pragma once
#include <TFT_eSPI.h>

class MouseMode {
public:
    void init();
    void draw(TFT_eSprite &spr, bool bleConnected);
    void handleTouch(uint8_t touchCount, int16_t *tx, int16_t *ty);
    void handleRelease(uint8_t lastTouchCount);

private:
    static constexpr int16_t SCROLL_ZONE_X = 280;
    static constexpr int     TAP_TIME_MS   = 200;
    static constexpr int     TAP_DIST      = 10;

    bool    _touching = false;
    int16_t _startX = 0, _startY = 0;
    int16_t _lastX  = 0, _lastY  = 0;
    uint32_t _touchStart = 0;
    int16_t _totalDist = 0;
    uint8_t _lastCount = 0;
    uint8_t _maxCount  = 0;
    bool    _inScrollZone = false;

    float accelerate(float delta);
};

extern MouseMode mouseMode;
