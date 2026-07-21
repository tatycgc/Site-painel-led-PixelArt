#include "WebServer.h"

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <map>
#include <vector>
#include <cstring>

#include "Canvas.h"
#include "Render.h"
#include "Config.h"
#include "GifPlayer.h"
#include "Audio.h"

// Arquivos "atuais" salvos no LittleFS. O site só permite um GIF e um
// áudio ativos por vez (mantém o firmware simples e não exige um
// gerenciador de arquivos na interface). Caminhos centralizados em
// Config.h porque Engine.cpp também precisa deles (retomada automática
// do GIF ao ligar o ESP32).
static const char* GIF_PATH = Config::GIF_FILE_PATH;
static const char* AUDIO_PATH = Config::AUDIO_FILE_PATH;

// Handlers de upload (multipart/form-data) usados pelo
// ESPAsyncWebServer: são chamados repetidamente conforme os pedaços
// do arquivo chegam, com final=true no último pedaço.
static void handleGifUpload(AsyncWebServerRequest *request, String filename,
                             size_t index, uint8_t *data, size_t len, bool final)
{
    static File uploadFile;

    if (index == 0)
    {
        Serial.printf("Upload GIF iniciado: %s\n", filename.c_str());
        uploadFile = LittleFS.open(GIF_PATH, "w");
    }

    if (uploadFile)
        uploadFile.write(data, len);

    if (final)
    {
        if (uploadFile)
            uploadFile.close();

        Serial.printf("Upload GIF concluido (%u bytes totais)\n", (unsigned)(index + len));

        // requestPlay() só agenda -- a decodificação de verdade
        // acontece no loop principal (engine.update() -> gifPlayer.update()),
        // não aqui dentro da task do servidor web.
        gifPlayer.requestPlay(GIF_PATH);
    }
}

static void handleAudioUpload(AsyncWebServerRequest *request, String filename,
                               size_t index, uint8_t *data, size_t len, bool final)
{
    static File uploadFile;

    if (index == 0)
    {
        Serial.printf("Upload de audio iniciado: %s\n", filename.c_str());
        uploadFile = LittleFS.open(AUDIO_PATH, "w");
    }

    if (uploadFile)
        uploadFile.write(data, len);

    if (final)
    {
        if (uploadFile)
            uploadFile.close();

        Serial.printf("Upload de audio concluido (%u bytes totais)\n", (unsigned)(index + len));

        // requestPlay() só agenda -- a leitura/validação do WAV de
        // verdade acontece no loop principal, não aqui.
        audio.requestPlay(AUDIO_PATH);
    }
}

// Buffer de remontagem de mensagens fragmentadas, agora indexado por
// client->id(). Corrige o bug do buffer "static" único compartilhado
// entre todos os clientes conectados.
static std::map<uint32_t, String> wsTextBuffers;

// Buffer de remontagem do frame binário de pixels. IMPORTANTE: mesmo
// quando o navegador manda a mensagem inteira de uma vez só (sem
// fragmentação no nível do protocolo WebSocket), o AsyncTCP costuma
// entregar os bytes em pedaços menores pro callback -- cada pedaço
// chega com info->index = deslocamento dentro da mensagem, e
// info->len = tamanho TOTAL da mensagem (constante em todos os
// pedaços). Isso só não aparecia com 16x16 (768 bytes, cabe num
// pedaço só); em 32x32 (3072 bytes) sempre vem em vários pedaços.
static std::map<uint32_t, std::vector<uint8_t>> wsBinaryBuffers;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

WebServer webServer;

void WebServer::begin()
{
    WiFi.mode(WIFI_AP);

    WiFi.softAP(
        "PainelLED",
        "12345678"
    );

    Serial.println();
    Serial.println("=================================");
    Serial.println("PainelLED Studio");
    Serial.print("SSID: ");
    Serial.println("PainelLED");
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());
    Serial.println("=================================");

    setupRoutes();

    server.addHandler(&ws);

    server.begin();

    Serial.println("Servidor Web iniciado");
}

void WebServer::update()
{
    ws.cleanupClients();
}

void WebServer::setupRoutes()
{
    ws.onEvent(
        [](AsyncWebSocket *server,
           AsyncWebSocketClient *client,
           AwsEventType type,
           void *arg,
           uint8_t *data,
           size_t len)
        {
            switch(type)
            {
                case WS_EVT_CONNECT:

                    Serial.printf(
                        "Cliente %u conectado\n",
                        client->id()
                    );

                    break;

                case WS_EVT_DISCONNECT:

                    Serial.printf(
                        "Cliente %u desconectado\n",
                        client->id()
                    );

                    // Evita lixo de memoria e evita que um buffer velho
                    // "vaze" para uma futura conexao com o mesmo id.
                    wsTextBuffers.erase(client->id());
                    wsBinaryBuffers.erase(client->id());

                    break;

                case WS_EVT_DATA:
                {
                    AwsFrameInfo *info = (AwsFrameInfo*)arg;

                    Serial.printf(
                        "Fragmento: cliente=%u index=%u len=%u total=%u final=%d opcode=%d\n",
                        client->id(),
                        (unsigned)info->index,
                        (unsigned)len,
                        (unsigned)info->len,
                        (int)info->final,
                        (int)info->opcode
                    );

                    // ---------------------------------------------------
                    // Caminho binario (RAPIDO): frame de pixels puro.
                    // Formato: [R,G,B, R,G,B, ...] em ordem raster,
                    // exatamente LED_COUNT*3 bytes. Sem JSON envolvido,
                    // entao essa classe inteira de erro de parsing deixa
                    // de existir para o dado que mais trafega (pixels).
                    //
                    // info->final indica se esse é o último FRAME do
                    // protocolo WebSocket (o navegador manda tudo num
                    // frame só) -- não indica se já recebemos todos os
                    // BYTES desse frame. O AsyncTCP entrega o payload em
                    // pedaços (info->index = deslocamento, len = tamanho
                    // do pedaço atual, info->len = tamanho total da
                    // mensagem), então é preciso remontar por cliente.
                    // ---------------------------------------------------
                    if(info->opcode == WS_BINARY)
                    {
                        const size_t expected = (size_t)Config::LED_COUNT * 3;

                        if(info->len != expected)
                        {
                            Serial.printf(
                                "Frame binario com tamanho errado: recebido=%u esperado=%u\n",
                                (unsigned)info->len,
                                (unsigned)expected
                            );
                            wsBinaryBuffers.erase(client->id());
                            return;
                        }

                        std::vector<uint8_t> &buffer = wsBinaryBuffers[client->id()];

                        if(info->index == 0)
                        {
                            buffer.clear();
                            buffer.resize(expected);
                        }

                        if(buffer.size() != expected || info->index + len > expected)
                        {
                            Serial.println("Frame binario com deslocamento invalido, descartando.");
                            wsBinaryBuffers.erase(client->id());
                            return;
                        }

                        memcpy(buffer.data() + info->index, data, len);

                        // Ainda faltam pedacos desse frame.
                        if(info->index + len < expected)
                            return;

                        // Um frame manual (editor/animação do navegador)
                        // sempre assume o controle do painel -- sem isso,
                        // se um GIF estivesse tocando sozinho, ele
                        // sobrescreveria esse frame de volta no próximo
                        // ciclo de update().
                        gifPlayer.stop();

                        size_t i = 0;

                        for(uint16_t y = 0; y < Config::PANEL_HEIGHT; y++)
                        {
                            for(uint16_t x = 0; x < Config::PANEL_WIDTH; x++)
                            {
                                canvas.drawPixel(
                                    x,
                                    y,
                                    CRGB(buffer[i], buffer[i + 1], buffer[i + 2])
                                );
                                i += 3;
                            }
                        }

                        render.update();

                        wsBinaryBuffers.erase(client->id());

                        Serial.println("Frame binario recebido com sucesso.");

                        return;
                    }

                    // ---------------------------------------------------
                    // Caminho texto (JSON): reservado para mensagens de
                    // controle (brilho, efeito, comandos, etc). Usa um
                    // buffer POR CLIENTE (nao mais 'static' global) para
                    // nao misturar fragmentos de conexoes diferentes.
                    // ---------------------------------------------------
                    if(info->opcode != WS_TEXT)
                    {
                        return;
                    }

                    String &jsonBuffer = wsTextBuffers[client->id()];

                    if(info->index == 0)
                    {
                        jsonBuffer = "";
                    }

                    // Trava de seguranca: se o cliente mandar lixo continuo
                    // sem nunca fechar a mensagem (final=1), nao deixa o
                    // heap crescer sem limite.
                    if(jsonBuffer.length() + len > 16384)
                    {
                        Serial.println("Mensagem de texto excedeu o limite, descartando.");
                        jsonBuffer = "";
                        return;
                    }

                    jsonBuffer.concat((const char*)data, len);

                    if(!info->final)
                    {
                        return;
                    }

                    Serial.print("Recebidos (texto): ");
                    Serial.println(jsonBuffer.length());

                    JsonDocument doc; // ArduinoJson v7: cresce dinamicamente

                    DeserializationError error =
                        deserializeJson(doc, jsonBuffer);

                    if(error)
                    {
                        Serial.print("Erro JSON: ");
                        Serial.println(error.c_str());
                        // Log do conteudo bruto ANTES de limpar -- e o
                        // que faltava para diagnosticar de fato o que
                        // chegou malformado.
                        Serial.println("Conteudo recebido (bruto):");
                        Serial.println(jsonBuffer);

                        jsonBuffer = "";
                        return;
                    }

                    // TODO: tratar aqui comandos de controle, ex:
                    // { "cmd": "brightness", "value": 128 }
                    Serial.println("JSON de controle recebido com sucesso.");

                    jsonBuffer = "";

                    break;
                }

                default:
                    break;
            }
        });

    // ---------------------------------------------------
    // Upload de GIF: o navegador manda multipart/form-data
    // com um campo "gif". Ao terminar, o GIF já é salvo em
    // /anim.gif e a reprodução começa automaticamente.
    // ---------------------------------------------------
    server.on(
        "/upload/gif",
        HTTP_POST,
        [](AsyncWebServerRequest *request)
        {
            request->send(200, "application/json", "{\"ok\":true}");
        },
        handleGifUpload
    );

    // ---------------------------------------------------
    // Upload de audio: campo "audio", formato WAV (PCM).
    // Ao terminar, comeca a tocar no alto-falante.
    // ---------------------------------------------------
    server.on(
        "/upload/audio",
        HTTP_POST,
        [](AsyncWebServerRequest *request)
        {
            request->send(200, "application/json", "{\"ok\":true}");
        },
        handleAudioUpload
    );

    // ---------------------------------------------------
    // Para o GIF autônomo (se estiver tocando) e limpa o painel.
    // Usado pelo botão "Parar Painel" no site.
    // ---------------------------------------------------
    server.on(
        "/gif/stop",
        HTTP_POST,
        [](AsyncWebServerRequest *request)
        {
            gifPlayer.stop();

            canvas.clear();
            render.update();

            request->send(200, "application/json", "{\"ok\":true}");
        }
    );

    server.serveStatic("/", LittleFS, "/")
          .setDefaultFile("index.html");
}