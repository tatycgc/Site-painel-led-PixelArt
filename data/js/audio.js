// ======================================================
// PainelLED Studio
// audio.js
//
// Importa um arquivo de áudio, permite pré-ouvir no navegador
// e envia para o ESP32 (endpoint HTTP /upload/audio), onde é
// salvo no LittleFS e tocado no alto-falante conectado à placa
// (ver Audio.cpp/Audio.h no firmware).
// ======================================================

const audioInput = document.getElementById("audioFile");
const audioImportButton = document.getElementById("audioImport");
const audioInfoEl = document.getElementById("audioInfo");
const audioPreviewEl = document.getElementById("audioPreview");
const sendAudioButton = document.getElementById("sendAudio");

let selectedAudioFile = null;

audioImportButton.addEventListener("click", () => {
    audioInput.click();
});

audioInput.addEventListener("change", (event) => {

    const file = event.target.files[0];

    if (!file)
        return;

    selectedAudioFile = file;

    const sizeKb = (file.size / 1024).toFixed(1);

    audioInfoEl.textContent = `${file.name} (${sizeKb} KB)`;

    audioPreviewEl.src = URL.createObjectURL(file);
    audioPreviewEl.hidden = false;

    sendAudioButton.disabled = false;

});

sendAudioButton.addEventListener("click", async () => {

    if (!selectedAudioFile)
        return;

    sendAudioButton.disabled = true;

    const originalLabel = sendAudioButton.textContent;
    sendAudioButton.textContent = "Enviando...";

    try {

        const formData = new FormData();
        formData.append("audio", selectedAudioFile, selectedAudioFile.name);

        const response = await fetch(`http://${ESP32_IP}/upload/audio`, {
            method: "POST",
            body: formData
        });

        if (!response.ok)
            throw new Error(`ESP32 respondeu ${response.status}`);

        audioInfoEl.textContent = `${selectedAudioFile.name} — enviado com sucesso`;

    } catch (err) {

        console.error("Falha ao enviar áudio para o ESP32:", err);
        alert("Não foi possível enviar o áudio para o ESP32. Verifique a conexão.");

    } finally {

        sendAudioButton.textContent = originalLabel;
        sendAudioButton.disabled = false;

    }

});
