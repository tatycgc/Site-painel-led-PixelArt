#include "Render.h"
#include "Canvas.h"
#include "Display.h"
#include "Config.h"

Render render;

void Render::begin()
{

}

void Render::update()
{
    for(uint16_t y=0;y<Config::PANEL_HEIGHT;y++)
    {
        for(uint16_t x=0;x<Config::PANEL_WIDTH;x++)
        {
            display.drawPixel(
                x,
                y,
                canvas.getPixel(x,y)
            );
        }
    }

    display.show();
}