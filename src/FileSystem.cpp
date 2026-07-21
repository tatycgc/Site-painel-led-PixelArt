#include "FileSystem.h"

#include <LittleFS.h>

FileSystem fileSystem;

bool FileSystem::begin()
{
    mounted = LittleFS.begin(true);

    if(mounted)
    {
        Serial.println("LittleFS OK");
    }
    else
    {
        Serial.println("Erro ao montar LittleFS");
    }

    return mounted;
}

void FileSystem::update()
{

}

bool FileSystem::ready()
{
    return mounted;
}