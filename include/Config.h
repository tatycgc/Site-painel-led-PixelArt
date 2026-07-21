#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "Version.h"
#include "Color.h"

namespace Config
{

constexpr uint8_t LED_PIN = 5;

// Brilho base. Deixei em 150 (de 255) em vez do máximo -- a fonte
// nova ainda está em teste (rótulo diz 20A, mas isso nem sempre bate
// com a entrega real), então prefiro uma margem de segurança em vez
// de já ir no talo. Se a fonte se mostrar confiável, pode subir pra
// perto de 255.
constexpr uint8_t LED_BRIGHTNESS = 150;

// Capacidade REAL da fonte de alimentação conectada ao painel.
// O FastLED usa esse valor pra estimar o consumo de cada frame
// (com base nas cores de cada LED) e abaixa o brilho geral daquele
// frame automaticamente se ele for ultrapassar esse limite --
// mais confiável do que travar tudo num brilho fixo baixo.
// Também deixei uma margem aqui (18A em vez dos 20A do rótulo) por
// segurança, já que a fonte ainda não foi validada por completo.
constexpr uint16_t PSU_MILLIAMPS = 18000; // fonte nova: 5V / ~20A (em teste)

// Painel real: 4 matrizes de 16x16 (WS2812B) em mosaico 2x2,
// formando uma grade lógica de 32x32. O mapeamento de cada uma das
// 4 fiações está em MatrixMap.cpp (portado do sketch de teste que
// você validou no hardware).
constexpr uint16_t PANEL_WIDTH = 32;
constexpr uint16_t PANEL_HEIGHT = 32;

// Tamanho de cada matriz individual
constexpr uint16_t MATRIX_WIDTH = 16;
constexpr uint16_t MATRIX_HEIGHT = 16;

// Quantidade de matrizes ligadas (2x2 = 4)
constexpr uint8_t MATRIX_COUNT = 4;

// Total de LEDs
constexpr uint16_t LED_COUNT =
    PANEL_WIDTH * PANEL_HEIGHT;

constexpr uint16_t FPS = 60;

constexpr EOrder COLOR_ORDER = GRB;

// Saída de áudio: usa o DAC interno do ESP32 (GPIO25 = DAC1).
// IMPORTANTE: essa saída entrega poucos mA em 0–3.3V — não é
// suficiente para acionar um alto-falante de 8Ω/3W diretamente.
// É necessário um módulo amplificador classe D (ex: PAM8403) entre
// o GPIO25 e o alto-falante. Ver Audio.h para detalhes.
// Caminhos no LittleFS do último GIF/áudio enviados. Ficam aqui (em vez
// de duplicados como string literal em cada arquivo) porque tanto
// WebServer.cpp (upload) quanto Engine.cpp (retomada automática após
// ligar o ESP32) precisam bater exatamente no mesmo caminho.
constexpr const char* GIF_FILE_PATH = "/anim.gif";
constexpr const char* AUDIO_FILE_PATH = "/audio.wav";

constexpr uint8_t AUDIO_DAC_PIN = 25;

// Tamanho máximo (bytes) de áudio mantido em RAM por Audio::play().
// Evita que um arquivo grande esgote a memória do ESP32.
constexpr size_t AUDIO_MAX_BYTES = 200 * 1024; // ~200 KB

}