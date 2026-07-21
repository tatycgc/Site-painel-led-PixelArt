// Precisa bater com Config::PANEL_WIDTH/HEIGHT no firmware.
const GRID = 32;

const canvas = document.getElementById("canvas");
const ctx = canvas.getContext("2d");

const pixelSize = canvas.width / GRID;

let pixels = [];

function createCanvas() {

    pixels = [];

    for (let y = 0; y < GRID; y++) {

        pixels[y] = [];

        for (let x = 0; x < GRID; x++) {

            pixels[y][x] = {
                r: 0,
                g: 0,
                b: 0
            };

        }

    }

    renderCanvas();

}

function renderCanvas() {

    ctx.fillStyle = "#111";
    ctx.fillRect(0, 0, canvas.width, canvas.height);

    for (let y = 0; y < GRID; y++) {

        for (let x = 0; x < GRID; x++) {

            const pixel = pixels[y][x];

            ctx.fillStyle = `rgb(${pixel.r},${pixel.g},${pixel.b})`;

            ctx.fillRect(
                x * pixelSize,
                y * pixelSize,
                pixelSize,
                pixelSize
            );

            ctx.strokeStyle = "#2a2a2a";

            ctx.strokeRect(
                x * pixelSize,
                y * pixelSize,
                pixelSize,
                pixelSize
            );

        }

    }

}

function clearCanvas() {

    for (let y = 0; y < GRID; y++) {

        for (let x = 0; x < GRID; x++) {

            pixels[y][x] = {
                r: 0,
                g: 0,
                b: 0
            };

        }

    }

    renderCanvas();

}

function setPixel(x, y, r, g, b) {

    if (x < 0 || x >= GRID) return;
    if (y < 0 || y >= GRID) return;

    pixels[y][x] = {
        r,
        g,
        b
    };

}

function getPixel(x, y) {

    if (x < 0 || x >= GRID) return null;
    if (y < 0 || y >= GRID) return null;

    return pixels[y][x];

}