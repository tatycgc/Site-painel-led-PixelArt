#pragma once

#include <Arduino.h>
#include <FastLED.h>

#include "Config.h"

class Display
{
public:

    void begin();

    void clear();

    void show();

    void setBrightness(uint8_t brightness);

    void drawPixel(uint16_t x, uint16_t y, CRGB color);

    CRGB getPixel(uint16_t x, uint16_t y);

    void fill(CRGB color);

    uint16_t XY(uint16_t x, uint16_t y);

private:

    CRGB leds[Config::LED_COUNT];

    uint8_t brightness = Config::LED_BRIGHTNESS;
};

extern Display display;