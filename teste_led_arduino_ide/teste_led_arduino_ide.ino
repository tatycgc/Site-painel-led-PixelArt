// ======================================================
// Teste isolado do painel de LED — sem Wi-Fi, sem site,
// sem nada do projeto PainelLED Studio. Só liga o painel
// e faz cores/animações simples, pra confirmar que a
// fiação (dados + energia + GND comum) está ok.
//
// Como usar:
//   1. Abra este arquivo no Arduino IDE (não no PlatformIO).
//   2. Instale a biblioteca "FastLED" pelo Gerenciador de
//      Bibliotecas (Sketch > Incluir Biblioteca > Gerenciar
//      Bibliotecas... > procurar "FastLED" > Instalar).
//   3. Selecione a placa certa (ESP32 Dev Module) e a porta.
//   4. Grave (upload) e abra o Monitor Serial (115200 baud).
// ======================================================

#include <FastLED.h>

#define LED_PIN     5      // mesmo pino do projeto (Config::LED_PIN)
#define NUM_LEDS    256    // 16x16 = 256 LEDs (ajuste se testar outro tamanho)
#define BRIGHTNESS  40     // baixo de propósito, por causa da fonte de 2A
#define COLOR_ORDER GRB
#define CHIPSET     WS2812B

CRGB leds[NUM_LEDS];

void setup()
{
    Serial.begin(115200);
    delay(500);

    Serial.println();
    Serial.println("=== Teste isolado do painel de LED ===");

    FastLED.addLeds<CHIPSET, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.clear();
    FastLED.show();

    Serial.println("Setup concluido. Iniciando sequencia de testes...");
}

void loop()
{
    Serial.println("1) Tudo vermelho");
    fill_solid(leds, NUM_LEDS, CRGB::Red);
    FastLED.show();
    delay(2000);

    Serial.println("2) Tudo verde");
    fill_solid(leds, NUM_LEDS, CRGB::Green);
    FastLED.show();
    delay(2000);

    Serial.println("3) Tudo azul");
    fill_solid(leds, NUM_LEDS, CRGB::Blue);
    FastLED.show();
    delay(2000);

    Serial.println("4) So o primeiro LED (branco) - testa LED[0] isolado");
    FastLED.clear();
    leds[0] = CRGB::White;
    FastLED.show();
    delay(2000);

    Serial.println("5) Corrida (chase) por todos os 256 LEDs, um de cada vez");
    for (int i = 0; i < NUM_LEDS; i++)
    {
        FastLED.clear();
        leds[i] = CRGB::White;
        FastLED.show();
        delay(15);
    }

    Serial.println("--- ciclo completo, repetindo ---");
}
