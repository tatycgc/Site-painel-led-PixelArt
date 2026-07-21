#include "Canvas.h"

Canvas canvas;

void Canvas::clear(CRGB color)
{
    for(uint16_t i=0;i<Config::LED_COUNT;i++)
        pixels[i]=color;
}

void Canvas::drawPixel(uint16_t x,uint16_t y,CRGB color)
{
    if(x>=Config::PANEL_WIDTH) return;
    if(y>=Config::PANEL_HEIGHT) return;

    uint16_t index=y*Config::PANEL_WIDTH+x;

    pixels[index]=color;
}

CRGB Canvas::getPixel(uint16_t x,uint16_t y)
{
    return pixels[y*Config::PANEL_WIDTH+x];
}

CRGB* Canvas::buffer()
{
    return pixels;
}