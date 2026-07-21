#include "Display.h"
#include "MatrixMap.h"

Display display;

void Display::begin()
{
    FastLED.addLeds<WS2812B, Config::LED_PIN, Config::COLOR_ORDER>(
        leds,
        Config::LED_COUNT);

    FastLED.setBrightness(brightness);

    // Correção de cor: WS2812B "puro" (sem correção) costuma renderizar
    // branco (255,255,255) com um tom amarelado, porque o LED azul dessas
    // fitas é fisicamente menos eficiente que o vermelho/verde no mesmo
    // nível de PWM. Aqui reduzimos um pouco R e G (deixando B no talo)
    // para equilibrar -- o branco fica mais neutro/frio em vez de
    // amarelado. Se ainda ficar amarelado, abaixe mais os valores de R/G
    // (ex: 210,210,255); se ficar azulado demais, suba (ex: 245,245,255).
    FastLED.setCorrection(CRGB(230, 230, 255));

    // Limitador de energia: o FastLED estima o consumo de cada frame
    // (soma das cores de cada LED) e reduz o brilho geral daquele
    // frame na hora, automaticamente, se ultrapassar o que a fonte
    // aguenta. Isso evita que um frame muito claro/branco (como um
    // GIF de foto colorida) derrube a fonte e reinicie o ESP32 --
    // problema real que aconteceu aqui com a fonte de 5V/2A.
    FastLED.setMaxPowerInVoltsAndMilliamps(5, Config::PSU_MILLIAMPS);

    clear();

    show();
}

void Display::clear()
{
    fill(CRGB::Black);
}

void Display::show()
{
    FastLED.show();
}

void Display::setBrightness(uint8_t value)
{
    brightness = value;

    FastLED.setBrightness(brightness);
}

void Display::drawPixel(uint16_t x, uint16_t y, CRGB color)
{
    if (x >= Config::PANEL_WIDTH) return;
    if (y >= Config::PANEL_HEIGHT) return;

    leds[matrixMap.XY(x, y)] = color;
}

CRGB Display::getPixel(uint16_t x, uint16_t y)
{
    return leds[matrixMap.XY(x, y)];
}

void Display::fill(CRGB color)
{
    for (uint16_t i = 0; i < Config::LED_COUNT; i++)
    {
        leds[i] = color;
    }
}

// Não é mais utilizada.
// Mantida apenas para compatibilidade.
uint16_t Display::XY(uint16_t x, uint16_t y)
{
    return matrixMap.XY(x, y);
}