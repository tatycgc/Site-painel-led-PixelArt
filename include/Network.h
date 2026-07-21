#pragma once

#include <Arduino.h>
#include <WiFi.h>

class Network
{
public:

    void begin();

    void update();

    bool connected();

    IPAddress ip();

    const char* ssid();

private:

    const char* _ssid = "PainelLED";

    const char* _password = "12345678";
};

extern Network network;