#include "Engine.h"

#include <LittleFS.h>

#include "Display.h"
#include "Canvas.h"
#include "Render.h"
#include "GifPlayer.h"
#include "Animation.h"
#include "Sprite.h"
#include "ImagemLoader.h"
#include "Network.h"
#include "FileSystem.h"
#include "WebServer.h"
#include "Audio.h"
#include "Config.h"

Engine engine;

void Engine::begin()
{
    // Inicializa o painel LED
    display.begin();

    // Limpa o Canvas
    canvas.clear();

    // Inicializa o Render
    render.begin();

    // Inicializa o player de GIF
    gifPlayer.begin();

    // Inicializa o sistema de animações
    animation.begin();

    // Inicializa o carregador de imagens
    imagemLoader.begin();

    // Inicializa a rede
    network.begin();

    // Inicializa o sistema de arquivos
    fileSystem.begin();

    // Inicializa o servidor Web
    webServer.begin();

    // Inicializa o áudio (alto-falante via DAC)
    audio.begin();

    // Retoma automaticamente o último GIF salvo (se existir). O arquivo
    // em si sobrevive a uma queda de energia normalmente -- é flash
    // (LittleFS), não RAM -- mas antes disso nada mandava o GifPlayer
    // carregá-lo de novo depois de ligar, então o painel ficava apagado
    // até alguém abrir o site e apertar "Tocar Sozinho" outra vez.
    if (fileSystem.ready() && LittleFS.exists(Config::GIF_FILE_PATH))
    {
        Serial.println("GIF salvo encontrado em /anim.gif, retomando reproducao automatica...");
        gifPlayer.requestPlay(Config::GIF_FILE_PATH);
    }
}

void Engine::update()
{
    // Atualiza a rede
    network.update();

    // Atualiza o sistema de arquivos
    fileSystem.update();

    // Atualiza animações
    animation.update();

    // Atualiza GIF
    gifPlayer.update();

    // Atualiza o servidor Web
    webServer.update();

    // Atualiza reprodução de áudio
    audio.update();

    // Atualiza renderização
    render.update();
}