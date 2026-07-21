#pragma once

#include <Arduino.h>

class Animation
{
public:

    void begin();

    void update();

    void stop();

    void setFPS(uint16_t fps);

    bool running() const;

private:

    bool playing = false;

    uint16_t frameRate = 60;

    uint32_t previousFrame = 0;
};

extern Animation animation;