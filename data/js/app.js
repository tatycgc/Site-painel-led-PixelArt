window.onload = () => {

    createCanvas();

    saveHistory();

    connectESP32();

    // O cache offline (service worker) fica desligado enquanto o
    // projeto está em desenvolvimento ativo -- ele estava servindo
    // versoes antigas do site mesmo depois de regravar o ESP32, o
    // que confundia os testes. Isso aqui desregistra qualquer
    // service worker que tenha ficado ativo de uma versao anterior
    // e limpa o cache guardado. Reative (troque por
    // navigator.serviceWorker.register("js/sw.js")) quando o projeto
    // estiver pronto pra usar no dia a dia.
    if ("serviceWorker" in navigator) {

        navigator.serviceWorker.getRegistrations().then((regs) => {
            regs.forEach((reg) => reg.unregister());
        });

    }

    if ("caches" in window) {

        caches.keys().then((keys) => {
            keys.forEach((key) => caches.delete(key));
        });

    }

    console.log(
        "PainelLED Studio iniciado."
    );

};
