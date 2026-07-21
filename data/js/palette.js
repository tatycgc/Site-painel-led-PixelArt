// ======================================================
// PainelLED Studio
// palette.js
//
// Paleta de cores salvas pelo usuário (persistida em
// localStorage do navegador, não no ESP32).
// ======================================================

const paletteEl = document.getElementById("palette");
const addSwatchButton = document.getElementById("addSwatch");
const colorInput = document.getElementById("color");

const PALETTE_STORAGE_KEY = "painelled-studio-palette";

let savedColors = loadPalette();

function loadPalette() {

    try {

        const raw = localStorage.getItem(PALETTE_STORAGE_KEY);

        return raw ? JSON.parse(raw) : defaultPalette();

    } catch (err) {

        return defaultPalette();

    }

}

function defaultPalette() {

    return [
        "#ff0000", "#00ff00", "#0000ff",
        "#ffff00", "#ff00ff", "#00ffff",
        "#ffffff", "#000000"
    ];

}

function persistPalette() {

    try {
        localStorage.setItem(PALETTE_STORAGE_KEY, JSON.stringify(savedColors));
    } catch (err) {
        // localStorage indisponível — segue sem persistir
    }

}

function renderPalette() {

    if (!paletteEl)
        return;

    paletteEl.innerHTML = "";

    savedColors.forEach((color, index) => {

        const swatch = document.createElement("button");

        swatch.className = "swatch";
        swatch.style.background = color;
        swatch.title = color;

        swatch.addEventListener("click", () => {
            currentColor = color;
            colorInput.value = color;
        });

        const remove = document.createElement("span");
        remove.className = "swatch-remove";
        remove.textContent = "×";

        remove.addEventListener("click", (event) => {
            event.stopPropagation();
            savedColors.splice(index, 1);
            persistPalette();
            renderPalette();
        });

        swatch.appendChild(remove);

        paletteEl.appendChild(swatch);

    });

}

if (addSwatchButton) {

    addSwatchButton.addEventListener("click", () => {

        const color = colorInput.value;

        if (!savedColors.includes(color)) {
            savedColors.push(color);
            persistPalette();
            renderPalette();
        }

    });

}

renderPalette();
