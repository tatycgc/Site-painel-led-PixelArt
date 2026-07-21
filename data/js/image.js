// ======================================================
// PainelLED Studio
// image.js
// ======================================================

const imageInput = document.getElementById("imageFile");
const imageButton = document.getElementById("image");
const dropZone = document.getElementById("dropZone");

// ======================================================
// Botão Importar
// ======================================================

imageButton.addEventListener("click", () => {

    imageInput.click();

});

// ======================================================
// Selecionar arquivo
// ======================================================

imageInput.addEventListener("change", (event) => {

    const file = event.target.files[0];

    if (!file)
        return;

    openImage(file);

});

// ======================================================
// Abrir imagem
// ======================================================

function isGifFile(file)
{
    return file.type === "image/gif" || /\.gif$/i.test(file.name || "");
}

function openImage(file)
{
    // GIFs precisam do decodificador com suporte a múltiplos frames
    // (gif.js) — desenhar um GIF num <canvas> normal só captura o
    // primeiro frame.
    if (isGifFile(file))
    {
        importGifFile(file);
        return;
    }

    const reader = new FileReader();

    reader.onload = function(e)
    {
        const img = new Image();

        img.onload = function()
        {
            importImage(img);
        };

        img.src = e.target.result;
    };

    reader.readAsDataURL(file);
}

// ======================================================
// Importar imagem
// ======================================================

function importImage(img)
{
    const tempCanvas = document.createElement("canvas");

    tempCanvas.width = GRID;
    tempCanvas.height = GRID;

    const tempCtx = tempCanvas.getContext("2d");

    // Desligado de propósito: com smoothing ligado, ao encolher a imagem
    // pra 32x32 o navegador faz uma média entre vários pixels vizinhos,
    // o que "lava"/dessatura as cores (por isso ficava mais fraco que
    // desenhar à mão, onde a cor escolhida vai pura). Sem smoothing, cada
    // pixel do grid pega a cor de um único pixel de origem (nearest
    // neighbor) -- mais fiel às cores originais, e combina melhor com o
    // estilo pixel art do painel.
    tempCtx.imageSmoothingEnabled = false;

    tempCtx.clearRect(
        0,
        0,
        GRID,
        GRID
    );

    tempCtx.drawImage(
        img,
        0,
        0,
        GRID,
        GRID
    );

    const imageData =
        tempCtx.getImageData(
            0,
            0,
            GRID,
            GRID
        );

    let index = 0;

    for(let y=0;y<GRID;y++)
    {
        for(let x=0;x<GRID;x++)
        {
            pixels[y][x]={

                r:imageData.data[index],

                g:imageData.data[index+1],

                b:imageData.data[index+2]

            };

            index+=4;
        }
    }

    renderCanvas();
}

// ======================================================
// Arrastar imagem
// ======================================================

dropZone.addEventListener("dragover",(event)=>{

    event.preventDefault();

});

dropZone.addEventListener("drop",(event)=>{

    event.preventDefault();

    if(event.dataTransfer.files.length===0)
        return;

    openImage(
        event.dataTransfer.files[0]
    );

});

// ======================================================
// CTRL + V
// ======================================================

document.addEventListener("paste",(event)=>{

    const items = event.clipboardData.items;

    for(const item of items)
    {
        if(item.type.indexOf("image")!==-1)
        {
            openImage(
                item.getAsFile()
            );

            break;
        }
    }

});