#include <Arduino.h>
#include "Engine.h"
#include "Config.h"

// Correção de regressão: chamar engine.update() (e portanto
// FastLED.show()) sem NENHUM delay, o mais rápido que a CPU
// conseguisse, disputava tempo de CPU com o Wi-Fi/AsyncTCP e
// impedia o painel de acender direito (o teste isolado com FastLED
// puro funcionava porque não tinha Wi-Fi nenhum rodando junto).
// Um yield() sozinho não é suficiente — ele não libera tempo real
// pro agendador do FreeRTOS como um delay() de verdade libera.
//
// A solução é limitar o loop a uma taxa de quadros razoável
// (Config::FPS) usando delay(), que devolve tempo de CPU pro
// Wi-Fi/AsyncTCP entre uma atualização e outra.
static const uint32_t FRAME_INTERVAL_MS = 1000 / Config::FPS;

void setup()
{
    Serial.begin(115200);

    Serial.println("PainelLED Studio iniciando...");

    engine.begin();

    Serial.println("PainelLED Studio pronto.");
}

void loop()
{
    static uint32_t lastFrame = 0;

    engine.update();

    uint32_t elapsed = millis() - lastFrame;

    if (elapsed < FRAME_INTERVAL_MS)
        delay(FRAME_INTERVAL_MS - elapsed);

    lastFrame = millis();
}
