#include "Sprite.h"

#include "Canvas.h"

Sprite sprite;

Sprite::Sprite()
{
    clear();
}

void Sprite::clear()
{
    for(uint16_t i=0;i<Config::LED_COUNT;i++)
        image[i]=CRGB::Black;
}

void Sprite::setPosition(int16_t x,int16_t y)
{
    posX=x;
    posY=y;
}

void Sprite::setPixel(uint16_t x,uint16_t y,CRGB color)
{
    if(x>=spriteWidth) return;
    if(y>=spriteHeight) return;

    image[y*spriteWidth+x]=color;
}

CRGB Sprite::getPixel(uint16_t x,uint16_t y)
{
    return image[y*spriteWidth+x];
}

void Sprite::draw()
{
    for(uint16_t y=0;y<spriteHeight;y++)
    {
        for(uint16_t x=0;x<spriteWidth;x++)
        {
            canvas.drawPixel(
                posX+x,
                posY+y,
                image[y*spriteWidth+x]
            );
        }
    }
}

uint16_t Sprite::width() const
{
    return spriteWidth;
}

uint16_t Sprite::height() const
{
    return spriteHeight;
}