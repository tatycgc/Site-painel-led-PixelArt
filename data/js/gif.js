// ======================================================
// PainelLED Studio
// gif.js
//
// Decodificador de GIF (89a/87a) escrito do zero em JS puro,
// sem dependências externas. Isso é necessário porque o site
// roda direto da memória do ESP32 (rede Wi-Fi própria, sem
// internet), então não dá pra carregar bibliotecas de um CDN.
//
// API pública:
//   decodeGIF(arrayBuffer) -> {
//       width, height,
//       frames: [{ imageData: Uint8ClampedArray (RGBA), delay: ms }]
//   }
// ======================================================

// ------------------------------------------------------
// Leitor de bytes sequencial
// ------------------------------------------------------

function createByteReader(bytes) {

    let pos = 0;

    return {

        u8() {
            return bytes[pos++];
        },

        u16() {
            const value = bytes[pos] | (bytes[pos + 1] << 8);
            pos += 2;
            return value;
        },

        bytes(count) {
            const slice = bytes.subarray(pos, pos + count);
            pos += count;
            return slice;
        },

        skip(count) {
            pos += count;
        },

        eof() {
            return pos >= bytes.length;
        },

        get position() {
            return pos;
        }

    };
}

// ------------------------------------------------------
// Leitura de "sub-blocks" (blocos de tamanho variável
// terminados por um bloco de tamanho 0)
// ------------------------------------------------------

function readSubBlocks(reader) {

    const chunks = [];
    let total = 0;

    while (true) {

        const size = reader.u8();

        if (size === 0)
            break;

        const chunk = reader.bytes(size);

        chunks.push(chunk);

        total += size;

    }

    const out = new Uint8Array(total);

    let offset = 0;

    for (const chunk of chunks) {
        out.set(chunk, offset);
        offset += chunk.length;
    }

    return out;

}

// ------------------------------------------------------
// Decodificador LZW (variante usada pelo formato GIF)
// ------------------------------------------------------

function lzwDecode(minCodeSize, data, expectedPixels) {

    const CLEAR = 1 << minCodeSize;
    const END = CLEAR + 1;

    let codeSize = minCodeSize + 1;
    let next = END + 1;

    let dict = [];

    function resetDict() {
        dict = [];
        for (let i = 0; i < CLEAR; i++)
            dict[i] = [i];
        dict[CLEAR] = [];
        dict[END] = null;
        codeSize = minCodeSize + 1;
        next = END + 1;
    }

    resetDict();

    const output = new Uint8Array(expectedPixels);
    let outPos = 0;

    let bitBuffer = 0;
    let bitCount = 0;
    let bytePos = 0;

    function readCode() {

        while (bitCount < codeSize) {

            if (bytePos >= data.length)
                return END;

            bitBuffer |= data[bytePos++] << bitCount;
            bitCount += 8;

        }

        const code = bitBuffer & ((1 << codeSize) - 1);

        bitBuffer >>= codeSize;
        bitCount -= codeSize;

        return code;

    }

    let previous = null;

    while (outPos < expectedPixels) {

        const code = readCode();

        if (code === CLEAR) {
            resetDict();
            previous = null;
            continue;
        }

        if (code === END)
            break;

        let entry;

        if (dict[code]) {
            entry = dict[code];
        } else if (code === next && previous) {
            entry = previous.concat([previous[0]]);
        } else {
            // Fluxo corrompido/inesperado — encerra a decodificação
            // deste frame de forma segura em vez de travar.
            break;
        }

        for (let i = 0; i < entry.length && outPos < expectedPixels; i++)
            output[outPos++] = entry[i];

        if (previous) {

            dict[next] = previous.concat([entry[0]]);
            next++;

            if (next === (1 << codeSize) && codeSize < 12)
                codeSize++;

        }

        previous = entry;

    }

    return output;

}

// ------------------------------------------------------
// Decodifica um ArrayBuffer de GIF completo
// ------------------------------------------------------

function decodeGIF(arrayBuffer) {

    const bytes = new Uint8Array(arrayBuffer);
    const reader = createByteReader(bytes);

    const signature = String.fromCharCode(
        reader.u8(), reader.u8(), reader.u8(),
        reader.u8(), reader.u8(), reader.u8()
    );

    if (signature !== "GIF87a" && signature !== "GIF89a")
        throw new Error("Arquivo não é um GIF válido");

    const screenWidth = reader.u16();
    const screenHeight = reader.u16();

    const packed = reader.u8();

    const globalColorTableFlag = (packed & 0x80) !== 0;
    const globalColorTableSize = 2 << (packed & 0x07);

    reader.u8(); // background color index
    reader.u8(); // pixel aspect ratio

    let globalColorTable = null;

    if (globalColorTableFlag)
        globalColorTable = readColorTable(reader, globalColorTableSize);

    const frames = [];

    // Canvas lógico acumulado (necessário por causa da composição
    // incremental / transparência / disposal method entre frames).
    const canvasBuffer = new Uint8ClampedArray(screenWidth * screenHeight * 4);

    let graphicControl = null;

    while (!reader.eof()) {

        const blockType = reader.u8();

        if (blockType === 0x3B) {
            // Trailer — fim do arquivo
            break;
        }

        if (blockType === 0x21) {

            const label = reader.u8();

            if (label === 0xF9) {

                // Graphic Control Extension
                reader.u8(); // block size (sempre 4)

                const gcePacked = reader.u8();
                const delay = reader.u16();
                const transparentIndex = reader.u8();

                reader.u8(); // terminator

                graphicControl = {
                    disposalMethod: (gcePacked >> 2) & 0x07,
                    transparentColorFlag: (gcePacked & 0x01) !== 0,
                    transparentIndex,
                    delay: delay * 10 // centésimos de segundo -> ms
                };

            } else {

                // Comment / Plain Text / Application extension — descarta
                readSubBlocks(reader);

            }

            continue;

        }

        if (blockType === 0x2C) {

            const left = reader.u16();
            const top = reader.u16();
            const width = reader.u16();
            const height = reader.u16();

            const imgPacked = reader.u8();

            const localColorTableFlag = (imgPacked & 0x80) !== 0;
            const interlaced = (imgPacked & 0x40) !== 0;
            const localColorTableSize = 2 << (imgPacked & 0x07);

            let colorTable = globalColorTable;

            if (localColorTableFlag)
                colorTable = readColorTable(reader, localColorTableSize);

            const minCodeSize = reader.u8();
            const compressed = readSubBlocks(reader);

            const indices = lzwDecode(minCodeSize, compressed, width * height);

            const deinterlaced = interlaced
                ? deinterlace(indices, width, height)
                : indices;

            // Snapshot do canvas ANTES de desenhar (para disposal "restore
            // previous").
            const previousSnapshot = (graphicControl && graphicControl.disposalMethod === 3)
                ? canvasBuffer.slice()
                : null;

            drawFrameIntoCanvas(
                canvasBuffer,
                screenWidth,
                deinterlaced,
                colorTable || [],
                left,
                top,
                width,
                height,
                graphicControl
            );

            frames.push({
                imageData: canvasBuffer.slice(),
                delay: (graphicControl && graphicControl.delay > 0) ? graphicControl.delay : 100
            });

            // Aplica o disposal method para o PRÓXIMO frame
            if (graphicControl) {

                if (graphicControl.disposalMethod === 2) {
                    // Restaura para o fundo (transparente) na área do frame
                    clearRegion(canvasBuffer, screenWidth, left, top, width, height);
                } else if (graphicControl.disposalMethod === 3 && previousSnapshot) {
                    canvasBuffer.set(previousSnapshot);
                }

            }

            graphicControl = null;

            continue;

        }

        // Bloco desconhecido — para evitar loop infinito, encerra.
        break;

    }

    return {
        width: screenWidth,
        height: screenHeight,
        frames
    };

}

function readColorTable(reader, size) {

    const table = [];

    for (let i = 0; i < size; i++) {

        table.push([
            reader.u8(),
            reader.u8(),
            reader.u8()
        ]);

    }

    return table;

}

function deinterlace(indices, width, height) {

    const output = new Uint8Array(indices.length);

    // Ordem de passes do GIF interlaced (linhas 0,4,8... depois 4,4,8... etc)
    const passes = [
        { start: 0, step: 8 },
        { start: 4, step: 8 },
        { start: 2, step: 4 },
        { start: 1, step: 2 }
    ];

    let srcRow = 0;

    for (const pass of passes) {

        for (let y = pass.start; y < height; y += pass.step) {

            const srcOffset = srcRow * width;
            const dstOffset = y * width;

            output.set(
                indices.subarray(srcOffset, srcOffset + width),
                dstOffset
            );

            srcRow++;

        }

    }

    return output;

}

function drawFrameIntoCanvas(canvasBuffer, canvasWidth, indices, colorTable, left, top, width, height, gce) {

    const transparentIndex = (gce && gce.transparentColorFlag) ? gce.transparentIndex : -1;

    for (let y = 0; y < height; y++) {

        for (let x = 0; x < width; x++) {

            const index = indices[y * width + x];

            if (index === transparentIndex)
                continue;

            const color = colorTable[index];

            if (!color)
                continue;

            const px = left + x;
            const py = top + y;

            if (px >= canvasWidth) continue;

            const offset = (py * canvasWidth + px) * 4;

            if (offset < 0 || offset >= canvasBuffer.length) continue;

            canvasBuffer[offset] = color[0];
            canvasBuffer[offset + 1] = color[1];
            canvasBuffer[offset + 2] = color[2];
            canvasBuffer[offset + 3] = 255;

        }

    }

}

function clearRegion(canvasBuffer, canvasWidth, left, top, width, height) {

    for (let y = 0; y < height; y++) {

        for (let x = 0; x < width; x++) {

            const px = left + x;
            const py = top + y;

            const offset = (py * canvasWidth + px) * 4;

            if (offset < 0 || offset >= canvasBuffer.length) continue;

            canvasBuffer[offset] = 0;
            canvasBuffer[offset + 1] = 0;
            canvasBuffer[offset + 2] = 0;
            canvasBuffer[offset + 3] = 0;

        }

    }

}

// ======================================================
// Integração com o editor: importar um arquivo .gif
// ======================================================

const gifInput = document.getElementById("gifFile");
const gifImportButton = document.getElementById("gifImport");

gifImportButton.addEventListener("click", () => {
    gifInput.click();
});

gifInput.addEventListener("change", (event) => {

    const file = event.target.files[0];

    if (!file)
        return;

    importGifFile(file);

});

let lastImportedGifFile = null;

const sendGifToPanelButton = document.getElementById("sendGifToPanel");

function importGifFile(file) {

    lastImportedGifFile = file;

    if (sendGifToPanelButton)
        sendGifToPanelButton.disabled = false;

    const reader = new FileReader();

    reader.onload = (e) => {

        try {

            const gif = decodeGIF(e.target.result);

            loadGifFramesIntoAnimation(gif);

        } catch (err) {

            console.error("Falha ao decodificar GIF:", err);

            alert("Não foi possível ler esse GIF.");

        }

    };

    reader.readAsArrayBuffer(file);

}

// ======================================================
// Enviar o GIF original pro ESP32 tocar sozinho, em loop,
// sem depender do navegador ficar aberto (diferente do botão
// "Enviar Animação", que só manda os frames uma vez pelo
// WebSocket e depende da aba ficar aberta pra repetir).
// ======================================================

if (sendGifToPanelButton) {

    sendGifToPanelButton.addEventListener("click", async () => {

        if (!lastImportedGifFile) {
            alert("Importe um GIF primeiro.");
            return;
        }

        sendGifToPanelButton.disabled = true;

        const originalLabel = sendGifToPanelButton.textContent;
        sendGifToPanelButton.textContent = "Enviando...";

        try {

            const formData = new FormData();
            formData.append("gif", lastImportedGifFile, lastImportedGifFile.name);

            const response = await fetch(`http://${ESP32_IP}/upload/gif`, {
                method: "POST",
                body: formData
            });

            if (!response.ok)
                throw new Error(`ESP32 respondeu ${response.status}`);

        } catch (err) {

            console.error("Falha ao enviar GIF para o ESP32:", err);
            alert("Não foi possível enviar o GIF para o ESP32. Verifique a conexão.");

        } finally {

            sendGifToPanelButton.textContent = originalLabel;
            sendGifToPanelButton.disabled = false;

        }

    });

}

// ======================================================
// Parar o GIF autônomo tocando no painel (e apagar os LEDs).
// ======================================================

const stopPanelButton = document.getElementById("stopPanel");

if (stopPanelButton) {

    stopPanelButton.addEventListener("click", async () => {

        try {

            const response = await fetch(`http://${ESP32_IP}/gif/stop`, {
                method: "POST"
            });

            if (!response.ok)
                throw new Error(`ESP32 respondeu ${response.status}`);

        } catch (err) {

            console.error("Falha ao parar o painel:", err);
            alert("Não foi possível parar o painel. Verifique a conexão.");

        }

    });

}

// Converte um frame RGBA (no tamanho nativo do GIF) para a grade
// GRID x GRID usada pelo editor, reaproveitando um canvas temporário
// igual ao usado em image.js.
function rgbaToGridPixels(rgba, width, height) {

    const srcCanvas = document.createElement("canvas");
    srcCanvas.width = width;
    srcCanvas.height = height;

    const srcCtx = srcCanvas.getContext("2d");
    srcCtx.putImageData(new ImageData(rgba, width, height), 0, 0);

    const dstCanvas = document.createElement("canvas");
    dstCanvas.width = GRID;
    dstCanvas.height = GRID;

    const dstCtx = dstCanvas.getContext("2d");
    // Mesmo motivo do image.js: sem smoothing, cada pixel do grid pega a
    // cor de um pixel de origem só, em vez de uma média borrada/pálida
    // de vários vizinhos.
    dstCtx.imageSmoothingEnabled = false;
    dstCtx.drawImage(srcCanvas, 0, 0, GRID, GRID);

    const imageData = dstCtx.getImageData(0, 0, GRID, GRID);

    const grid = [];
    let index = 0;

    for (let y = 0; y < GRID; y++) {

        grid[y] = [];

        for (let x = 0; x < GRID; x++) {

            grid[y][x] = {
                r: imageData.data[index],
                g: imageData.data[index + 1],
                b: imageData.data[index + 2]
            };

            index += 4;

        }

    }

    return grid;

}
