#include "GifPlayer.h"

#include <LittleFS.h>
#include <cstring>
#include <utility>

#include "Config.h"
#include "Canvas.h"
#include "Render.h"

GifPlayer gifPlayer;

// ==========================================================
// Decodificador de GIF (89a/87a) — implementação própria, sem
// bibliotecas externas (mesma lógica usada em data/js/gif.js,
// aqui adaptada para C++/Arduino/LittleFS).
//
// Cada frame decodificado é redimensionado (nearest-neighbor)
// para Config::PANEL_WIDTH x PANEL_HEIGHT, então um GIF de
// qualquer resolução pode ser enviado — não precisa ser
// exatamente do tamanho do painel.
// ==========================================================

namespace
{

struct GifColor
{
    uint8_t r, g, b;
};

struct GraphicControl
{
    bool present = false;
    uint8_t disposalMethod = 0;
    bool transparentFlag = false;
    uint8_t transparentIndex = 0;
    uint16_t delayMs = 0;
};

// Leitor sequencial sobre um Arquivo do LittleFS.
struct GifReader
{
    File file;
    bool ok = true;

    uint8_t u8()
    {
        uint8_t value = 0;

        if (file.read(&value, 1) != 1)
            ok = false;

        return value;
    }

    uint16_t u16()
    {
        uint8_t lo = u8();
        uint8_t hi = u8();

        return (uint16_t)lo | ((uint16_t)hi << 8);
    }

    void readInto(uint8_t* buffer, size_t length)
    {
        if (length == 0)
            return;

        if (file.read(buffer, length) != length)
            ok = false;
    }

    bool eof()
    {
        return !ok || file.available() == 0;
    }
};

std::vector<uint8_t> readSubBlocks(GifReader& reader)
{
    std::vector<uint8_t> out;

    while (true)
    {
        uint8_t size = reader.u8();

        if (!reader.ok || size == 0)
            break;

        size_t offset = out.size();
        out.resize(offset + size);
        reader.readInto(out.data() + offset, size);
    }

    return out;
}

std::vector<GifColor> readColorTable(GifReader& reader, int size)
{
    std::vector<GifColor> table(size);

    for (int i = 0; i < size; i++)
    {
        table[i].r = reader.u8();
        table[i].g = reader.u8();
        table[i].b = reader.u8();
    }

    return table;
}

// Decodificador LZW (variante GIF: código inicial = minCodeSize+1,
// cresce até 12 bits, código de CLEAR reinicia o dicionário).
//
// IMPORTANTE (histórico): a primeira versão guardava, para cada
// código do dicionário, uma cópia da sequência de bytes inteira
// (std::vector<std::vector<uint8_t>>). Isso parece inofensivo mas
// cresce O(n²) em memória/CPU (cada entrada nova copiava a anterior
// inteira) — num GIF real, com centenas de códigos por frame, isso
// gerava heap suficiente pra travar/reiniciar o ESP32 no meio do
// upload. A versão abaixo guarda só (código-prefixo, byte-sufixo)
// por entrada — igual todo decodificador de GIF "de verdade" faz — e
// reconstrói a sequência andando pela cadeia de prefixos, sem nunca
// copiar um vetor inteiro.
std::vector<uint8_t> lzwDecode(uint8_t minCodeSize, const std::vector<uint8_t>& data, size_t expectedPixels)
{
    const int CLEAR = 1 << minCodeSize;
    const int END = CLEAR + 1;
    const int NONE = -1;

    // Tabelas do dicionário (heap, não pilha — 4096 entradas cabem
    // tranquilo no heap do ESP32, mas estourariam a stack da task).
    std::vector<int16_t> prefixOf(4096);
    std::vector<uint8_t> suffixOf(4096);
    std::vector<uint8_t> firstOf(4096);

    int dictSize = 0;
    int codeSize = minCodeSize + 1;

    auto resetDict = [&]()
    {
        for (int i = 0; i < CLEAR; i++)
        {
            prefixOf[i] = NONE;
            suffixOf[i] = (uint8_t)i;
            firstOf[i] = (uint8_t)i;
        }

        dictSize = END + 1;
        codeSize = minCodeSize + 1;
    };

    resetDict();

    uint32_t bitBuffer = 0;
    int bitCount = 0;
    size_t bytePos = 0;

    auto readCode = [&]() -> int
    {
        while (bitCount < codeSize)
        {
            if (bytePos >= data.size())
                return END;

            bitBuffer |= (uint32_t)data[bytePos++] << bitCount;
            bitCount += 8;
        }

        int code = bitBuffer & ((1 << codeSize) - 1);

        bitBuffer >>= codeSize;
        bitCount -= codeSize;

        return code;
    };

    // Adiciona uma entrada nova ao dicionário e devolve o índice dela
    // (ou -1 se o dicionário já estiver cheio — nesse caso o código
    // simplesmente para de crescer, como o formato GIF permite).
    auto addEntry = [&](int prefixCode, uint8_t suffixByte) -> int
    {
        if (dictSize >= 4096)
            return NONE;

        int idx = dictSize;

        prefixOf[idx] = (int16_t)prefixCode;
        suffixOf[idx] = suffixByte;
        firstOf[idx] = (prefixCode == NONE) ? suffixByte : firstOf[prefixCode];

        dictSize++;

        if (dictSize == (1 << codeSize) && codeSize < 12)
            codeSize++;

        return idx;
    };

    std::vector<uint8_t> output;
    output.reserve(expectedPixels);

    // Buffer reaproveitado pra reconstruir uma entrada (a cadeia de
    // prefixos vem "de trás pra frente", por isso inverte no final).
    std::vector<uint8_t> scratch;
    scratch.reserve(256);

    auto emit = [&](int code)
    {
        scratch.clear();

        int steps = 0;

        while (code != NONE && steps < 4096)
        {
            scratch.push_back(suffixOf[code]);
            code = prefixOf[code];
            steps++;
        }

        for (auto it = scratch.rbegin(); it != scratch.rend() && output.size() < expectedPixels; ++it)
            output.push_back(*it);
    };

    int previousCode = NONE;

    while (output.size() < expectedPixels)
    {
        int code = readCode();

        if (code == CLEAR)
        {
            resetDict();
            previousCode = NONE;
            continue;
        }

        if (code == END)
            break;

        if (code < dictSize)
        {
            emit(code);

            if (previousCode != NONE)
                addEntry(previousCode, firstOf[code]);
        }
        else if (code == dictSize && previousCode != NONE)
        {
            // Caso especial "KwKwK": o código ainda não existe no
            // dicionário porque é justamente a entrada que está
            // sendo criada agora.
            uint8_t firstByte = firstOf[previousCode];
            int newIdx = addEntry(previousCode, firstByte);

            emit(newIdx != NONE ? newIdx : previousCode);
        }
        else
        {
            // Fluxo inesperado/corrompido: encerra este frame com
            // segurança em vez de travar o firmware.
            break;
        }

        previousCode = code;
    }

    // Preenche o restante (stream truncado) com transparência/preto.
    output.resize(expectedPixels, 0);

    return output;
}

std::vector<uint8_t> deinterlace(const std::vector<uint8_t>& indices, uint16_t width, uint16_t height)
{
    std::vector<uint8_t> output(indices.size());

    struct Pass { int start; int step; };
    Pass passes[4] = { {0, 8}, {4, 8}, {2, 4}, {1, 2} };

    int srcRow = 0;

    for (auto& pass : passes)
    {
        for (int y = pass.start; y < height; y += pass.step)
        {
            size_t srcOffset = (size_t)srcRow * width;
            size_t dstOffset = (size_t)y * width;

            for (int x = 0; x < width; x++)
                output[dstOffset + x] = indices[srcOffset + x];

            srcRow++;
        }
    }

    return output;
}

// Compõe um frame (índices já resolvidos) sobre o buffer RGBA
// acumulado (formato: 4 bytes por pixel, alpha=0 quando transparente).
void drawFrameIntoCanvasBuffer(std::vector<uint8_t>& canvasBuffer, uint16_t canvasWidth, uint16_t canvasHeight,
                                const std::vector<uint8_t>& indices, const std::vector<GifColor>& colorTable,
                                uint16_t left, uint16_t top, uint16_t width, uint16_t height,
                                const GraphicControl& gce)
{
    int transparentIndex = (gce.present && gce.transparentFlag) ? gce.transparentIndex : -1;

    for (int y = 0; y < height; y++)
    {
        int py = top + y;

        if (py >= canvasHeight)
            continue;

        for (int x = 0; x < width; x++)
        {
            int px = left + x;

            if (px >= canvasWidth)
                continue;

            uint8_t index = indices[(size_t)y * width + x];

            if ((int)index == transparentIndex)
                continue;

            if (index >= colorTable.size())
                continue;

            size_t offset = ((size_t)py * canvasWidth + px) * 4;

            canvasBuffer[offset]     = colorTable[index].r;
            canvasBuffer[offset + 1] = colorTable[index].g;
            canvasBuffer[offset + 2] = colorTable[index].b;
            canvasBuffer[offset + 3] = 255;
        }
    }
}

void clearRegion(std::vector<uint8_t>& canvasBuffer, uint16_t canvasWidth, uint16_t canvasHeight,
                  uint16_t left, uint16_t top, uint16_t width, uint16_t height)
{
    for (int y = 0; y < height; y++)
    {
        int py = top + y;

        if (py >= canvasHeight)
            continue;

        for (int x = 0; x < width; x++)
        {
            int px = left + x;

            if (px >= canvasWidth)
                continue;

            size_t offset = ((size_t)py * canvasWidth + px) * 4;

            canvasBuffer[offset] = 0;
            canvasBuffer[offset + 1] = 0;
            canvasBuffer[offset + 2] = 0;
            canvasBuffer[offset + 3] = 0;
        }
    }
}

} // namespace

void GifPlayer::begin()
{
    playing = false;
}

void GifPlayer::stop()
{
    playing = false;
    frames.clear();
    frames.shrink_to_fit();
}

bool GifPlayer::isPlaying() const
{
    return playing;
}

bool GifPlayer::requestPlay(const char* filePath)
{
    pendingPath = filePath;
    pendingRequest = true;

    return true;
}

bool GifPlayer::play(const char* filePath)
{
    stop();

    File file = LittleFS.open(filePath, "r");

    if (!file)
    {
        Serial.printf("GifPlayer: nao foi possivel abrir %s\n", filePath);
        return false;
    }

    GifReader reader;
    reader.file = file;

    char signature[7] = { 0 };
    reader.readInto((uint8_t*)signature, 6);

    if (!reader.ok || (strcmp(signature, "GIF87a") != 0 && strcmp(signature, "GIF89a") != 0))
    {
        Serial.println("GifPlayer: arquivo nao e um GIF valido");
        file.close();
        return false;
    }

    uint16_t screenWidth = reader.u16();
    uint16_t screenHeight = reader.u16();

    // Trava de segurança: o ESP32 tem só ~320KB de RAM no total. O
    // decodificador precisa de um buffer do tamanho da imagem ORIGINAL
    // do GIF (largura x altura x 4 bytes) antes de reduzir pro tamanho
    // do painel -- um GIF de resolução "normal" (foto/tela de jogo,
    // tipo 500x500) já estoura isso sozinho e derruba o ESP32. Em vez
    // de travar, recusa com uma mensagem clara.
    constexpr uint16_t MAX_GIF_DIMENSION = 128;

    if (screenWidth == 0 || screenHeight == 0 ||
        screenWidth > MAX_GIF_DIMENSION || screenHeight > MAX_GIF_DIMENSION)
    {
        Serial.printf(
            "GifPlayer: GIF de %ux%u e grande demais para o ESP32 "
            "(limite %ux%u). Redimensione o GIF antes de enviar.\n",
            screenWidth, screenHeight, MAX_GIF_DIMENSION, MAX_GIF_DIMENSION
        );

        file.close();
        return false;
    }

    uint8_t packed = reader.u8();
    reader.u8(); // background color index
    reader.u8(); // pixel aspect ratio

    bool globalColorTableFlag = (packed & 0x80) != 0;
    int globalColorTableSize = 2 << (packed & 0x07);

    std::vector<GifColor> globalColorTable;

    if (globalColorTableFlag)
        globalColorTable = readColorTable(reader, globalColorTableSize);

    std::vector<uint8_t> canvasBuffer((size_t)screenWidth * screenHeight * 4, 0);

    GraphicControl gce;

    while (!reader.eof() && frames.size() < MAX_FRAMES)
    {
        uint8_t blockType = reader.u8();

        if (!reader.ok || blockType == 0x3B)
            break;

        if (blockType == 0x21)
        {
            uint8_t label = reader.u8();

            if (label == 0xF9)
            {
                reader.u8(); // block size (4)

                uint8_t gcePacked = reader.u8();
                uint16_t delay = reader.u16();
                uint8_t transparentIndex = reader.u8();
                reader.u8(); // terminator

                gce.present = true;
                gce.disposalMethod = (gcePacked >> 2) & 0x07;
                gce.transparentFlag = (gcePacked & 0x01) != 0;
                gce.transparentIndex = transparentIndex;
                gce.delayMs = delay * 10;
            }
            else
            {
                readSubBlocks(reader);
            }

            continue;
        }

        if (blockType == 0x2C)
        {
            uint16_t left = reader.u16();
            uint16_t top = reader.u16();
            uint16_t width = reader.u16();
            uint16_t height = reader.u16();

            uint8_t imgPacked = reader.u8();

            bool localColorTableFlag = (imgPacked & 0x80) != 0;
            bool interlaced = (imgPacked & 0x40) != 0;
            int localColorTableSize = 2 << (imgPacked & 0x07);

            std::vector<GifColor> colorTable = globalColorTable;

            if (localColorTableFlag)
                colorTable = readColorTable(reader, localColorTableSize);

            uint8_t minCodeSize = reader.u8();
            std::vector<uint8_t> compressed = readSubBlocks(reader);

            std::vector<uint8_t> indices = lzwDecode(minCodeSize, compressed, (size_t)width * height);

            if (interlaced)
                indices = deinterlace(indices, width, height);

            std::vector<uint8_t> previousSnapshot;

            if (gce.present && gce.disposalMethod == 3)
                previousSnapshot = canvasBuffer;

            drawFrameIntoCanvasBuffer(canvasBuffer, screenWidth, screenHeight, indices, colorTable,
                                       left, top, width, height, gce);

            // Redimensiona (nearest-neighbor) para o tamanho do painel.
            Frame frame;
            frame.pixels.resize((size_t)Config::PANEL_WIDTH * Config::PANEL_HEIGHT);

            for (int py = 0; py < Config::PANEL_HEIGHT; py++)
            {
                int srcY = (int)((long)py * screenHeight / Config::PANEL_HEIGHT);

                for (int px = 0; px < Config::PANEL_WIDTH; px++)
                {
                    int srcX = (int)((long)px * screenWidth / Config::PANEL_WIDTH);

                    size_t offset = ((size_t)srcY * screenWidth + srcX) * 4;

                    frame.pixels[(size_t)py * Config::PANEL_WIDTH + px] =
                        CRGB(canvasBuffer[offset], canvasBuffer[offset + 1], canvasBuffer[offset + 2]);
                }
            }

            frame.delayMs = (gce.present && gce.delayMs > 0) ? gce.delayMs : 100;

            frames.push_back(std::move(frame));

            if (gce.present)
            {
                if (gce.disposalMethod == 2)
                    clearRegion(canvasBuffer, screenWidth, screenHeight, left, top, width, height);
                else if (gce.disposalMethod == 3 && !previousSnapshot.empty())
                    canvasBuffer = previousSnapshot;
            }

            gce = GraphicControl();

            continue;
        }

        // Bloco desconhecido — encerra a leitura com segurança.
        break;
    }

    file.close();

    if (frames.empty())
    {
        Serial.println("GifPlayer: nenhum frame decodificado");
        return false;
    }

    Serial.printf("GifPlayer: %u frame(s) carregados de %s\n", (unsigned)frames.size(), filePath);

    frameIndex = 0;
    lastFrameTime = millis();
    playing = true;

    // Desenha o primeiro frame imediatamente.
    for (int y = 0; y < Config::PANEL_HEIGHT; y++)
        for (int x = 0; x < Config::PANEL_WIDTH; x++)
            canvas.drawPixel(x, y, frames[0].pixels[(size_t)y * Config::PANEL_WIDTH + x]);

    render.update();

    return true;
}

void GifPlayer::update()
{
    if (pendingRequest)
    {
        pendingRequest = false;

        // Roda aqui (task/loop principal do Arduino), não dentro do
        // callback de upload do AsyncWebServer.
        play(pendingPath.c_str());

        return;
    }

    if (!playing || frames.empty())
        return;

    const Frame& current = frames[frameIndex];

    if (millis() - lastFrameTime < current.delayMs)
        return;

    lastFrameTime = millis();
    frameIndex = (frameIndex + 1) % frames.size();

    const Frame& next = frames[frameIndex];

    for (int y = 0; y < Config::PANEL_HEIGHT; y++)
        for (int x = 0; x < Config::PANEL_WIDTH; x++)
            canvas.drawPixel(x, y, next.pixels[(size_t)y * Config::PANEL_WIDTH + x]);

    render.update();
}
