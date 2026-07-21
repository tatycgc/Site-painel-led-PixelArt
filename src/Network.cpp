#include "Network.h"

#include <WiFi.h>

Network network;

void Network::begin()
{
    Serial.println();
    Serial.println("Iniciando WiFi...");

    WiFi.disconnect(true, true);
    delay(500);

    WiFi.mode(WIFI_AP);

    bool ok = WiFi.softAP(
        _ssid,
        _password,
        1,
        false,
        4
    );

    Serial.print("softAP: ");
    Serial.println(ok ? "OK" : "ERRO");

    delay(500);

    Serial.println("==========================");
    Serial.println("NETWORK");
    Serial.print("SSID: ");
    Serial.println(_ssid);
    Serial.print("Senha: ");
    Serial.println(_password);
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());
    Serial.print("MAC: ");
    Serial.println(WiFi.softAPmacAddress());
    Serial.print("Canal: ");
    Serial.println(WiFi.channel());
    Serial.print("Clientes: ");
    Serial.println(WiFi.softAPgetStationNum());
    Serial.println("==========================");
}

void Network::update()
{
    static uint32_t last = 0;

    if (millis() - last > 5000)
    {
        last = millis();

        Serial.print("Clientes conectados: ");
        Serial.println(WiFi.softAPgetStationNum());
    }
}

bool Network::connected()
{
    return WiFi.softAPgetStationNum() > 0;
}

IPAddress Network::ip()
{
    return WiFi.softAPIP();
}

const char* Network::ssid()
{
    return _ssid;
}