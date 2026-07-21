let currentColor = "#ff0000";

let currentTool = "pencil";

let mouseDown = false;

let history = [];

let historyIndex = -1;

// ==========================
// Conversão de Cor
// ==========================

function hexToRgb(hex) {

    const value = parseInt(hex.substring(1), 16);

    return {

        r: (value >> 16) & 255,

        g: (value >> 8) & 255,

        b: value & 255

    };

}

function sameColor(a, b) {

    return (

        a.r === b.r &&

        a.g === b.g &&

        a.b === b.b

    );

}

// ==========================
// Seleção de Cor
// ==========================

document.getElementById("color").oninput = e => {

    currentColor = e.target.value;

};

// ==========================
// Ferramentas
// ==========================

const toolButtons = document.querySelectorAll(".tool-btn");

function setActiveToolButton(tool) {

    toolButtons.forEach(btn => {
        btn.classList.toggle("is-active", btn.dataset.tool === tool);
    });

}

document.getElementById("pencil").onclick = () => {

    currentTool = "pencil";
    setActiveToolButton("pencil");

};

document.getElementById("eraser").onclick = () => {

    currentTool = "eraser";
    setActiveToolButton("eraser");

};

document.getElementById("bucket").onclick = () => {

    currentTool = "bucket";
    setActiveToolButton("bucket");

};

// ==========================
// Histórico
// ==========================

function saveHistory() {

    history = history.slice(0, historyIndex + 1);

    history.push(JSON.stringify(pixels));

    historyIndex++;

    if (history.length > 50) {

        history.shift();

        historyIndex--;

    }

}

function undo() {

    if (historyIndex <= 0)
        return;

    historyIndex--;

    pixels = JSON.parse(history[historyIndex]);

    renderCanvas();

}

function redo() {

    if (historyIndex >= history.length - 1)
        return;

    historyIndex++;

    pixels = JSON.parse(history[historyIndex]);

    renderCanvas();

}

document.getElementById("undo").onclick = undo;

document.getElementById("redo").onclick = redo;

// ==========================
// Mouse
// ==========================

canvas.onmousedown = e => {

    mouseDown = true;

    saveHistory();

    paint(e);

};

canvas.onmouseup = () => {

    mouseDown = false;

};

canvas.onmouseleave = () => {

    mouseDown = false;

};

canvas.onmousemove = e => {

    if (mouseDown)
        paint(e);

};

// ==========================
// Balde de tinta
// ==========================

function floodFill(x, y, targetColor, newColor) {

    if (sameColor(targetColor, newColor))
        return;

    if (x < 0 || x >= GRID)
        return;

    if (y < 0 || y >= GRID)
        return;

    if (!sameColor(pixels[y][x], targetColor))
        return;

    pixels[y][x] = {

        r: newColor.r,

        g: newColor.g,

        b: newColor.b

    };

    floodFill(x + 1, y, targetColor, newColor);
    floodFill(x - 1, y, targetColor, newColor);
    floodFill(x, y + 1, targetColor, newColor);
    floodFill(x, y - 1, targetColor, newColor);

}

// ==========================
// Pintura
// ==========================

function paint(e) {

    const rect = canvas.getBoundingClientRect();

    const x = Math.floor((e.clientX - rect.left) / pixelSize);

    const y = Math.floor((e.clientY - rect.top) / pixelSize);

    if (x < 0 || x >= GRID)
        return;

    if (y < 0 || y >= GRID)
        return;

    switch (currentTool) {

        case "pencil":

            pixels[y][x] = hexToRgb(currentColor);

            break;

        case "eraser":

            pixels[y][x] = {

                r: 0,

                g: 0,

                b: 0

            };

            break;

        case "bucket":

            floodFill(

                x,

                y,

                pixels[y][x],

                hexToRgb(currentColor)

            );

            break;

    }

    renderCanvas();

}