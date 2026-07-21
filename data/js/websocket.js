// ======================================================
// websocket.js
// ======================================================

let socket = null;

const ESP32_IP = "192.168.4.1"; // alterar depois

const connectionStatusEl = document.getElementById("connectionStatus");

function setConnectionStatus(online)
{
    if(!connectionStatusEl)
        return;

    connectionStatusEl.classList.toggle("status--online", online);
    connectionStatusEl.classList.toggle("status--offline", !online);

    const label = connectionStatusEl.childNodes[connectionStatusEl.childNodes.length - 1];

    if(label)
        label.textContent = online ? " Conectado" : " Desconectado";
}

function connectESP32()
{
    if(socket)
        socket.close();

    socket = new WebSocket(
        "ws://" + ESP32_IP + "/ws"
    );

    socket.onopen = () =>
    {
        console.log("ESP32 conectado");
        setConnectionStatus(true);
    };

    socket.onclose = () =>
    {
        console.log("ESP32 desconectado");
        setConnectionStatus(false);
    };

    socket.onerror = (error) =>
    {
        console.error(error);
        setConnectionStatus(false);
    };

    socket.onmessage = (event) =>
    {
        console.log(event.data);
    };
}

function sendFrame(customPixels)
{
    if(!socket)
        return;

    if(socket.readyState !== WebSocket.OPEN)
        return;

    const source = customPixels || pixels;

    // Envia como binario puro (Uint8Array) em vez de JSON.stringify().
    // Para 32x32 isso e 3072 bytes binarios, contra ~12-15 KB de texto
    // JSON -- mais rapido, mais leve pro ESP32 e sem risco de "Erro
    // JSON: InvalidInput" nesse caminho.
    const frame = new Uint8Array(GRID * GRID * 3);

    let i = 0;

    for(let y = 0; y < GRID; y++)
    {
        for(let x = 0; x < GRID; x++)
        {
            frame[i++] = source[y][x].r;
            frame[i++] = source[y][x].g;
            frame[i++] = source[y][x].b;
        }
    }

    socket.send(frame.buffer);

    console.log("Frame enviado:", frame.length, "bytes");
}