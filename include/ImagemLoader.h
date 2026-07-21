#pragma once

#include <Arduino.h>

class ImagemLoader
{
public:

    bool begin();

    bool loadBMP(const char* file);

    bool loadPNG(const char* file);

    bool loadGIF(const char* file);

    bool loadJPG(const char* file);

    void unload();
};

extern ImagemLoader imagemLoader;