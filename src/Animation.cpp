#include "Animation.h"

Animation animation;

void Animation::begin()
{
    playing = true;
}

void Animation::stop()
{
    playing = false;
}

bool Animation::running() const
{
    return playing;
}

void Animation::setFPS(uint16_t fps)
{
    frameRate = fps;
}

void Animation::update()
{
    if(!playing)
        return;

    const uint32_t frameTime = 1000 / frameRate;

    if(millis() - previousFrame < frameTime)
        return;

    previousFrame = millis();

    // Próximas versões:
    // trocar frame
    // chamar Renderer
    // tocar GIF
}