#pragma once

#include <Arduino.h>

// Mapeia coordenadas lógicas (x,y) de um canvas 32x32 para o índice
// físico do LED na fita. O painel real é montado com 4 matrizes de
// 16x16 (WS2812B) em mosaico 2x2, cada uma com sua própria fiação em
// serpentina e ponto de entrada -- essa lógica foi testada e validada
// direto no hardware (sketch de teste com FastLED desenhando um
// coração, cobrindo o painel inteiro sem falhas).
//
// Cada quadrante ocupa um bloco de 256 LEDs na fita (a fiação entre
// os 4 painéis é em série):
//   painel0 = índices   0..255  (inferior direito)
//   painel1 = índices 256..511  (inferior esquerdo)
//   painel2 = índices 512..767  (superior esquerdo)
//   painel3 = índices 768..1023 (superior direito)
class MatrixMap
{
public:

    uint16_t XY(uint8_t x, uint8_t y);

private:

    uint16_t panel0(uint8_t x, uint8_t y);
    uint16_t panel1(uint8_t x, uint8_t y);
    uint16_t panel2(uint8_t x, uint8_t y);
    uint16_t panel3(uint8_t x, uint8_t y);
};

extern MatrixMap matrixMap;
