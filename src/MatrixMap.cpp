#include "MatrixMap.h"
#include "Config.h"

MatrixMap matrixMap;

// ==========================================================
// Portado 1:1 do sketch de teste (Arduino IDE + FastLED, desenho de
// um coração) que foi validado fisicamente nas 4 matrizes 16x16
// montadas em mosaico 2x2. A lógica de cada quadrante não foi
// "simplificada" de propósito -- são fiações diferentes em cada
// painel, então mexer nisso sem testar de novo no hardware arrisca
// quebrar o que já funciona.
// ==========================================================

uint16_t MatrixMap::panel0(uint8_t x, uint8_t y)
{
    uint8_t lx = 15 - x;
    uint8_t ly = 15 - y;

    return (lx & 1) ? (lx * 16 + (15 - ly)) : (lx * 16 + ly);
}

uint16_t MatrixMap::panel1(uint8_t x, uint8_t y)
{
    uint8_t lx = 15 - x;
    uint8_t ly = 15 - y;

    return (lx & 1) ? (lx * 16 + (15 - ly)) : (lx * 16 + ly);
}

uint16_t MatrixMap::panel2(uint8_t x, uint8_t y)
{
    y = 15 - y;

    if (y & 1)
        return y * 16 + (15 - x);

    return y * 16 + x;
}

uint16_t MatrixMap::panel3(uint8_t x, uint8_t y)
{
    if (x & 1)
        return x * 16 + (15 - y);

    return x * 16 + y;
}

uint16_t MatrixMap::XY(uint8_t x, uint8_t y)
{
    if (x >= Config::PANEL_WIDTH || y >= Config::PANEL_HEIGHT)
        return 0;

    // Metade de baixo (y >= 16)
    if (y >= 16)
    {
        // Direita -> painel0 (offset 0)
        if (x >= 16)
            return panel0(x - 16, y - 16);

        // Esquerda -> painel1 (offset 256)
        return 256 + panel1(x, y - 16);
    }

    // Metade de cima (y < 16)

    // Esquerda -> painel2 (offset 512)
    if (x < 16)
        return 512 + panel2(x, y);

    // Direita -> painel3 (offset 768)
    return 768 + panel3(x - 16, y);
}
