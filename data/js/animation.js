// ======================================================
// PainelLED Studio
// animation.js
//
// Gerencia múltiplos frames (seja importados de um GIF, seja
// criados manualmente) e a reprodução/envio dessa animação
// para o ESP32.
// ======================================================

let animationFrames = [];   // [{ pixels: grid[y][x] = {r,g,b}, delay: ms }]
let currentFrameIndex = -1; // -1 = modo "frame único" (sem animação)

let playInterval = null;
let sendAbortToken = 0;

const frameListEl = document.getElementById("frameList");
const fpsInput = document.getElementById("fps");

// ------------------------------------------------------
// Utilidades
// ------------------------------------------------------

function clonePixels(grid) {

    return grid.map(row => row.map(p => ({ r: p.r, g: p.g, b: p.b })));

}

function currentPixelsSnapshot() {

    return clonePixels(pixels);

}

function pixelsToDataURL(grid) {

    const tmp = document.createElement("canvas");
    tmp.width = GRID;
    tmp.height = GRID;

    const tmpCtx = tmp.getContext("2d");
    const imageData = tmpCtx.createImageData(GRID, GRID);

    let i = 0;

    for (let y = 0; y < GRID; y++) {

        for (let x = 0; x < GRID; x++) {

            const p = grid[y][x];

            imageData.data[i++] = p.r;
            imageData.data[i++] = p.g;
            imageData.data[i++] = p.b;
            imageData.data[i++] = 255;

        }

    }

    tmpCtx.putImageData(imageData, 0, 0);

    return tmp.toDataURL();

}

// ------------------------------------------------------
// Carregar frames vindos de um GIF decodificado (gif.js)
// ------------------------------------------------------

function loadGifFramesIntoAnimation(gif) {

    stopAnimation();

    animationFrames = gif.frames.map(frame => ({
        pixels: rgbaToGridPixels(frame.imageData, gif.width, gif.height),
        delay: frame.delay || 100
    }));

    currentFrameIndex = 0;
    pixels = clonePixels(animationFrames[0].pixels);

    saveHistory();
    renderCanvas();
    renderFrameList();

    if (fpsInput && animationFrames.length > 0) {

        const avgDelay = animationFrames.reduce((sum, f) => sum + f.delay, 0) / animationFrames.length;

        fpsInput.value = Math.max(1, Math.round(1000 / avgDelay));

    }

}

// ------------------------------------------------------
// Edição de frames
// ------------------------------------------------------

function addFrame() {

    if (currentFrameIndex === -1) {

        // Sai do modo "frame único": o frame atual vira o frame 0
        animationFrames = [{ pixels: currentPixelsSnapshot(), delay: 100 }];
        currentFrameIndex = 0;

    } else {

        saveCurrentIntoFrame();

    }

    animationFrames.push({ pixels: currentPixelsSnapshot(), delay: 100 });

    selectFrame(animationFrames.length - 1);

}

function duplicateFrame() {

    if (currentFrameIndex === -1) {
        addFrame();
        return;
    }

    saveCurrentIntoFrame();

    const copy = {
        pixels: clonePixels(animationFrames[currentFrameIndex].pixels),
        delay: animationFrames[currentFrameIndex].delay
    };

    animationFrames.splice(currentFrameIndex + 1, 0, copy);

    selectFrame(currentFrameIndex + 1);

}

function deleteFrame() {

    if (currentFrameIndex === -1 || animationFrames.length === 0)
        return;

    animationFrames.splice(currentFrameIndex, 1);

    if (animationFrames.length === 0) {

        currentFrameIndex = -1;
        renderFrameList();
        return;

    }

    const next = Math.min(currentFrameIndex, animationFrames.length - 1);

    selectFrame(next);

}

function saveCurrentIntoFrame() {

    if (currentFrameIndex === -1)
        return;

    if (!animationFrames[currentFrameIndex])
        return;

    animationFrames[currentFrameIndex].pixels = currentPixelsSnapshot();

}

function selectFrame(index) {

    if (index < 0 || index >= animationFrames.length)
        return;

    saveCurrentIntoFrame();

    currentFrameIndex = index;

    pixels = clonePixels(animationFrames[index].pixels);

    renderCanvas();
    renderFrameList();

}

// ------------------------------------------------------
// Lista de miniaturas
// ------------------------------------------------------

function renderFrameList() {

    if (!frameListEl)
        return;

    frameListEl.innerHTML = "";

    animationFrames.forEach((frame, i) => {

        const thumb = document.createElement("button");

        thumb.className = "frame-thumb" + (i === currentFrameIndex ? " is-active" : "");
        thumb.style.backgroundImage = `url(${pixelsToDataURL(frame.pixels)})`;
        thumb.title = `Frame ${i + 1}`;

        const badge = document.createElement("span");
        badge.className = "frame-index";
        badge.textContent = i + 1;

        thumb.appendChild(badge);

        thumb.addEventListener("click", () => selectFrame(i));

        frameListEl.appendChild(thumb);

    });

}

// ------------------------------------------------------
// Reprodução local (preview no navegador)
// ------------------------------------------------------

function playAnimation() {

    stopAnimation();

    if (animationFrames.length < 2)
        return;

    const fps = Math.max(1, Number(fpsInput?.value) || 12);
    const interval = 1000 / fps;

    let i = currentFrameIndex >= 0 ? currentFrameIndex : 0;

    playInterval = setInterval(() => {

        i = (i + 1) % animationFrames.length;

        currentFrameIndex = i;
        pixels = clonePixels(animationFrames[i].pixels);

        renderCanvas();
        renderFrameList();

    }, interval);

}

function stopAnimation() {

    if (playInterval) {
        clearInterval(playInterval);
        playInterval = null;
    }

}

// ------------------------------------------------------
// Envio da animação inteira para o ESP32
// (transmite frame a frame pelo WebSocket, no ritmo do FPS)
// ------------------------------------------------------

async function sendAnimationToESP32() {

    if (animationFrames.length === 0) {
        sendFrame();
        return;
    }

    saveCurrentIntoFrame();

    const token = ++sendAbortToken;

    const fps = Math.max(1, Number(fpsInput?.value) || 12);
    const interval = 1000 / fps;

    for (const frame of animationFrames) {

        if (token !== sendAbortToken)
            return; // uma nova chamada substituiu esse envio

        sendFrame(frame.pixels);

        await new Promise(resolve => setTimeout(resolve, interval));

    }

}

// ------------------------------------------------------
// Ligações de UI
// ------------------------------------------------------

document.getElementById("addFrame").onclick = addFrame;
document.getElementById("duplicateFrame").onclick = duplicateFrame;
document.getElementById("deleteFrame").onclick = deleteFrame;
document.getElementById("playAnimation").onclick = playAnimation;
document.getElementById("stopAnimation").onclick = stopAnimation;
document.getElementById("sendAnimation").onclick = sendAnimationToESP32;
