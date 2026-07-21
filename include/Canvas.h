#pragma once

#include <Arduino.h>
#include <FastLED.h>

#include "Config.h"

class Canvas
{
public:

    void clear(CRGB color = CRGB::Black);

    void drawPixel(uint16_t x,uint16_t y,CRGB color);

    CRGB getPixel(uint16_t x,uint16_t y);

    CRGB* buffer();

private:

    CRGB pixels[Config::LED_COUNT];
};

extern Canvas canvas;