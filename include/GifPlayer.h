#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include <vector>

// Reproduz um GIF animado (89a/87a) salvo no LittleFS diretamente no
// painel, sem depender do navegador. O GIF inteiro é decodificado uma
// vez em play() (todos os frames ficam em RAM, redimensionados para
// Config::PANEL_WIDTH x PANEL_HEIGHT) e update() apenas avança entre
// os frames já prontos, respeitando o "delay" de cada um.
//
// Observação de memória: cada frame ocupa
// (PANEL_WIDTH * PANEL_HEIGHT * 3) bytes. Em 32x32 isso é 3072 bytes
// por frame — um GIF com bastante frames pode consumir boa parte da
// RAM do ESP32, por isso existe um limite (MAX_FRAMES) de segurança.
class GifPlayer
{
public:

    void begin();

    void update();

    bool play(const char* file);

    // Agenda a reprodução para acontecer dentro de update() (ou seja,
    // no loop principal do Arduino), em vez de decodificar o GIF na
    // hora, dentro do próprio callback de upload do servidor web.
    // Decodificar ali é arriscado: é uma tarefa pesada (LZW + redimensionar
    // cada frame) rodando dentro da task do AsyncTCP, e se demorar demais
    // trava a resposta HTTP (o botão "enviando..." nunca termina) ou,
    // pior, pode derrubar o ESP32.
    bool requestPlay(const char* file);

    void stop();

    bool isPlaying() const;

private:

    struct Frame
    {
        std::vector<CRGB> pixels; // tamanho = PANEL_WIDTH * PANEL_HEIGHT
        uint16_t delayMs;
    };

    static const size_t MAX_FRAMES = 60;

    std::vector<Frame> frames;

    size_t frameIndex = 0;
    unsigned long lastFrameTime = 0;

    bool playing = false;

    String pendingPath;
    bool pendingRequest = false;
};

extern GifPlayer gifPlayer;
