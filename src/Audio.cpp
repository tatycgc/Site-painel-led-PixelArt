#include "Audio.h"

#include <LittleFS.h>
#include <cstring>

#include "Config.h"

Audio audio;

namespace
{

struct WavReader
{
    File file;
    bool ok = true;

    uint32_t u32()
    {
        uint8_t b[4] = { 0, 0, 0, 0 };

        if (file.read(b, 4) != 4)
            ok = false;

        return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    }

    uint16_t u16()
    {
        uint8_t b[2] = { 0, 0 };

        if (file.read(b, 2) != 2)
            ok = false;

        return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
    }

    bool tag(const char* expected)
    {
        char buffer[4];

        if (file.read((uint8_t*)buffer, 4) != 4)
            return false;

        return memcmp(buffer, expected, 4) == 0;
    }
};

} // namespace

void Audio::begin()
{
    // Nível de repouso do DAC (meio da escala = silêncio em PCM
    // unsigned 8-bit).
    dacWrite(Config::AUDIO_DAC_PIN, 128);

    playing = false;
}

void Audio::stop()
{
    playing = false;
    samples.clear();
    samples.shrink_to_fit();

    dacWrite(Config::AUDIO_DAC_PIN, 128);
}

bool Audio::isPlaying() const
{
    return playing;
}

bool Audio::requestPlay(const char* filePath)
{
    pendingPath = filePath;
    pendingRequest = true;

    return true;
}

bool Audio::play(const char* filePath)
{
    stop();

    File file = LittleFS.open(filePath, "r");

    if (!file)
    {
        Serial.printf("Audio: nao foi possivel abrir %s\n", filePath);
        return false;
    }

    WavReader reader;
    reader.file = file;

    if (!reader.tag("RIFF"))
    {
        Serial.println("Audio: arquivo nao comeca com RIFF (nao e WAV)");
        file.close();
        return false;
    }

    reader.u32(); // tamanho total do RIFF, nao usado

    if (!reader.tag("WAVE"))
    {
        Serial.println("Audio: RIFF sem tipo WAVE");
        file.close();
        return false;
    }

    bool haveFmt = false;
    uint16_t audioFormat = 0;
    uint16_t numChannels = 0;
    uint32_t fileSampleRate = 0;
    uint16_t bitsPerSample = 0;

    uint32_t dataSize = 0;
    bool haveData = false;

    // Percorre os sub-chunks do WAV (fmt , data, e quaisquer outros
    // que alguns encoders adicionam, como LIST/fact) até achar os que
    // precisamos. Chunks de tamanho impar tem 1 byte de padding.
    while (reader.ok && !haveData)
    {
        char chunkId[5] = { 0 };

        if (file.read((uint8_t*)chunkId, 4) != 4)
            break;

        uint32_t chunkSize = reader.u32();

        if (!reader.ok)
            break;

        if (memcmp(chunkId, "fmt ", 4) == 0)
        {
            audioFormat = reader.u16();
            numChannels = reader.u16();
            fileSampleRate = reader.u32();
            reader.u32(); // byte rate
            reader.u16(); // block align
            bitsPerSample = reader.u16();

            haveFmt = true;

            // Pula qualquer byte extra do chunk fmt (ex: WAVE_FORMAT_EXTENSIBLE)
            int consumed = 16;
            int remaining = (int)chunkSize - consumed;

            if (remaining > 0)
                file.seek(file.position() + remaining);
        }
        else if (memcmp(chunkId, "data", 4) == 0)
        {
            dataSize = chunkSize;
            haveData = true;
            break; // posição do arquivo já está no início dos dados
        }
        else
        {
            // Chunk desconhecido — pula
            file.seek(file.position() + chunkSize);
        }

        if (chunkSize % 2 != 0)
            file.seek(file.position() + 1); // padding
    }

    if (!haveFmt || !haveData)
    {
        Serial.println("Audio: WAV sem chunk fmt/data reconhecivel");
        file.close();
        return false;
    }

    if (audioFormat != 1 || numChannels != 1 || bitsPerSample != 8)
    {
        Serial.printf(
            "Audio: formato nao suportado (format=%u canais=%u bits=%u). "
            "Converta para PCM 8-bit mono, ex: "
            "ffmpeg -i entrada.mp3 -ar 8000 -ac 1 -sample_fmt u8 saida.wav\n",
            audioFormat, numChannels, bitsPerSample
        );

        file.close();
        return false;
    }

    size_t bytesToRead = dataSize;

    if (bytesToRead > Config::AUDIO_MAX_BYTES)
    {
        Serial.printf(
            "Audio: arquivo maior que o limite (%u KB), truncando para %u KB\n",
            (unsigned)(dataSize / 1024),
            (unsigned)(Config::AUDIO_MAX_BYTES / 1024)
        );

        bytesToRead = Config::AUDIO_MAX_BYTES;
    }

    samples.resize(bytesToRead);

    size_t got = file.read(samples.data(), bytesToRead);

    file.close();

    if (got != bytesToRead)
        samples.resize(got);

    if (samples.empty())
    {
        Serial.println("Audio: nenhum dado de audio lido");
        return false;
    }

    sampleRate = fileSampleRate > 0 ? fileSampleRate : 8000;

    Serial.printf(
        "Audio: tocando %u bytes a %u Hz\n",
        (unsigned)samples.size(),
        (unsigned)sampleRate
    );

    currentSampleIndex = 0;
    playbackStartMicros = micros();
    playing = true;

    return true;
}

void Audio::update()
{
    if (pendingRequest)
    {
        pendingRequest = false;

        // Roda aqui (task/loop principal do Arduino), não dentro do
        // callback de upload do AsyncWebServer.
        play(pendingPath.c_str());

        return;
    }

    if (!playing)
        return;

    uint32_t elapsedMicros = micros() - playbackStartMicros;

    // Índice "ao vivo" que deveríamos estar reproduzindo agora,
    // dado o tempo decorrido e a taxa de amostragem do arquivo.
    size_t targetIndex = (size_t)(((uint64_t)elapsedMicros * sampleRate) / 1000000ULL);

    if (targetIndex >= samples.size())
    {
        stop();
        return;
    }

    if (targetIndex != currentSampleIndex)
    {
        currentSampleIndex = targetIndex;
        dacWrite(Config::AUDIO_DAC_PIN, samples[currentSampleIndex]);
    }
}
