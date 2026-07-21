# PainelLED Studio

Editor de pixel art para um painel de LED endereçável (WS2812B) controlado por
um ESP32. O ESP32 sobe um ponto de acesso Wi-Fi próprio e serve uma página web
(sem precisar de internet) onde você desenha pixel a pixel, importa imagens e
GIFs, e envia tudo para o painel em tempo real via WebSocket. Também é possível
enviar um áudio para tocar no alto-falante conectado à placa, sincronizado com
a animação.

## Recursos

- Editor de pixel art numa grade 32×32, com lápis, borracha, balde de tinta,
  desfazer/refazer e paleta de cores salvas.
- Importar imagem (PNG/JPG/BMP) ou arrastar e soltar direto no canvas.
- Importar GIF animado: os frames são extraídos no próprio navegador e podem
  ser editados, reproduzidos localmente ou enviados ao painel frame a frame.
- Envio de um GIF para reprodução **autônoma** no ESP32 (fica tocando sozinho,
  sem depender do navegador aberto).
- Envio de áudio (WAV) para tocar no alto-falante do projeto.
- Comunicação em binário puro pelo WebSocket (sem overhead de JSON) para os
  frames de pixel — importante para caber 32×32 = 1024 LEDs com folga.

## Estrutura do projeto

```
├── data/                 # Site servido pelo ESP32 (LittleFS)
│   ├── index.html
│   ├── css/style.css
│   └── js/
│       ├── canvas.js     # grade de pixels + desenho no <canvas>
│       ├── tools.js      # ferramentas, histórico (undo/redo)
│       ├── palette.js    # paleta de cores salvas (localStorage)
│       ├── image.js      # importar imagem estática
│       ├── gif.js        # decodificador de GIF (89a/87a) em JS puro
│       ├── animation.js  # gerencia frames/animação e envio ao ESP32
│       ├── audio.js      # importar/pré-ouvir/enviar áudio
│       ├── websocket.js  # conexão com o ESP32 e envio de frames
│       ├── ui.js
│       └── app.js
├── include/              # Headers do firmware (ESP32 / Arduino / PlatformIO)
├── src/                  # Implementação do firmware
│   ├── Main.cpp          # setup()/loop()
│   ├── Engine.cpp        # laço principal (orquestra os módulos abaixo)
│   ├── Config.h           # pinos, tamanho do painel, etc.
│   ├── Display / Canvas / Render   # buffer de pixels -> LEDs (FastLED)
│   ├── MatrixMap.cpp      # mapeamento serpentina (x,y) -> índice físico do LED
│   ├── GifPlayer.cpp       # decodifica e reproduz GIF salvo no ESP32
│   ├── Audio.cpp           # toca WAV (PCM 8-bit mono) via DAC
│   ├── WebServer.cpp       # servidor HTTP/WebSocket (ESPAsyncWebServer)
│   └── Network.cpp         # Wi-Fi em modo Access Point
└── platformio.ini
```

## Hardware

- ESP32 (Dev Module).
- Painel de LED WS2812B, 32×32 (1024 LEDs), fiação em serpentina, ligado no
  GPIO5.
- Alto-falante 8Ω / 3W ligado através de um **amplificador classe D** (ex:
  módulo PAM8403) na saída do DAC do ESP32 (GPIO25). O DAC sozinho não tem
  corrente suficiente para mover o alto-falante diretamente — é obrigatório
  usar um amplificador entre o GPIO e o alto-falante.

### Ajustando o tamanho do painel

O projeto já está configurado para 32×32 em `include/Config.h`
(`PANEL_WIDTH`/`PANEL_HEIGHT`). Se seu painel físico for outro tamanho, ou for
um mosaico de várias matrizes menores (ex: 4 matrizes 16×16 em grade 2×2),
ajuste essas constantes e, se necessário, o mapeamento em
`src/MatrixMap.cpp`.

## Build e upload (PlatformIO)

```bash
# Firmware
pio run --target upload

# Site (pasta data/) para o LittleFS do ESP32
pio run --target uploadfs
```

Depois de ligado, o ESP32 cria a rede Wi-Fi `PainelLED` (senha `12345678`).
Conecte-se a ela e acesse `http://192.168.4.1` no navegador.

## Enviando áudio

O firmware só reproduz **WAV, PCM 8-bit, mono**. Para converter qualquer
áudio para esse formato (usando [ffmpeg](https://ffmpeg.org/)):

```bash
ffmpeg -i entrada.mp3 -ar 8000 -ac 1 -sample_fmt u8 saida.wav
```

Depois é só importar `saida.wav` na aba "Áudio" do site e enviar.

## Fonte pixelada no site

O site usa a fonte "Pixelify Sans", **self-hosted** (não depende de nenhum
CDN), porque o ESP32 serve tudo a partir do próprio Access Point, sem
internet. É a versão variável (um único arquivo cobre todos os pesos), e
fica em:

```
data/fonts/PixelifySans-VariableFont_wght.ttf
```

Baixe em https://fonts.google.com/specimen/Pixelify+Sans (ou use o arquivo
que já baixou) e copie para `data/fonts/`. O `@font-face` já está declarado
em `data/css/style.css`. Se o arquivo não estiver presente, o CSS cai
automaticamente para uma
pilha de fontes monoespaçadas (mantém o visual "pixelado", só que sem o
bitmap exato da fonte) — nada quebra.

## Licença

Projeto pessoal — ajuste esta seção conforme desejar antes de publicar.
