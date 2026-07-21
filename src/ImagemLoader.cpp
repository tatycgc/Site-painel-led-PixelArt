#include "ImagemLoader.h"

#include "GifPlayer.h"

ImagemLoader imagemLoader;

bool ImagemLoader::begin()
{
    return true;
}

bool ImagemLoader::loadBMP(const char* file)
{
    return false;
}

bool ImagemLoader::loadPNG(const char* file)
{
    return false;
}

bool ImagemLoader::loadGIF(const char* file)
{
    // GIFs animados têm um pipeline próprio (múltiplos frames, LZW,
    // disposal method), então a decodificação de verdade vive em
    // GifPlayer. Este método existe só para manter a interface
    // genérica de ImagemLoader.
    return gifPlayer.play(file);
}

bool ImagemLoader::loadJPG(const char* file)
{
    return false;
}

void ImagemLoader::unload()
{

}