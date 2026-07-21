#pragma once

#include <Arduino.h>
#include <vector>

// Toca arquivos WAV (PCM 8-bit, mono) salvos no LittleFS através do
// DAC interno do ESP32 (GPIO25), pensado para acionar o alto-falante
// de 8Ω/3W do projeto.
//
// ATENÇÃO — HARDWARE NECESSÁRIO:
// O DAC do ESP32 entrega um sinal de 0–3.3V com corrente muito baixa.
// Isso NÃO é suficiente para mover um alto-falante de 3W. É necessário
// um módulo amplificador classe D (o mais comum e barato é o PAM8403)
// ligado entre o GPIO25 e o alto-falante:
//
//   GPIO25 (DAC) -> entrada do amplificador -> alto-falante 8Ω/3W
//
// Ligar o alto-falante direto no GPIO não vai produzir volume audível
// (e não é uma forma segura de acionar uma carga de baixa impedância
// a partir de um pino de microcontrolador).
//
// Formato suportado: WAV PCM não comprimido, 8 bits, mono. Se o
// arquivo enviado estiver em outro formato (estéreo, 16 bits, MP3...),
// play() falha e loga o motivo no Serial. Para converter um áudio
// qualquer para esse formato com ffmpeg:
//
//   ffmpeg -i entrada.mp3 -ar 8000 -ac 1 -sample_fmt u8 saida.wav
class Audio
{
public:

    void begin();

    void update();

    bool play(const char* file);

    // Agenda a reprodução para acontecer dentro de update() (loop
    // principal), em vez de ler/validar o WAV dentro do próprio
    // callback de upload do servidor web — mesmo motivo do
    // GifPlayer::requestPlay: não travar a resposta HTTP nem a task
    // do AsyncTCP com trabalho pesado.
    bool requestPlay(const char* file);

    void stop();

    bool isPlaying() const;

private:

    std::vector<uint8_t> samples; // PCM 8-bit unsigned
    uint32_t sampleRate = 8000;

    uint32_t playbackStartMicros = 0;
    size_t currentSampleIndex = 0;

    bool playing = false;

    String pendingPath;
    bool pendingRequest = false;
};

extern Audio audio;
