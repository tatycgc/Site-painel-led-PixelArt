#pragma once

#include <Arduino.h>
#include <FastLED.h>

#include "Config.h"

class Sprite
{
public:

    Sprite();

    void clear();

    void draw();

    void setPosition(int16_t x,int16_t y);

    void setPixel(uint16_t x,uint16_t y,CRGB color);

    CRGB getPixel(uint16_t x,uint16_t y);

    uint16_t width() const;

    uint16_t height() const;

private:

    CRGB image[Config::LED_COUNT];

    uint16_t spriteWidth=Config::PANEL_WIDTH;

    uint16_t spriteHeight=Config::PANEL_HEIGHT;

    int16_t posX=0;

    int16_t posY=0;
};

extern Sprite sprite;