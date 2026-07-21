// ======================================================
// PainelLED Studio
// sw.js — service worker simples (cache-first)
//
// O site inteiro roda dentro da rede própria do ESP32 (sem
// internet), então cachear os arquivos estáticos ajuda a
// carregar mais rápido e a continuar funcionando mesmo se a
// conexão Wi-Fi oscilar por um instante.
// ======================================================

const CACHE_NAME = "painelled-studio-v1";

const CORE_ASSETS = [
    "/",
    "/index.html",
    "/css/style.css",
    "/js/canvas.js",
    "/js/tools.js",
    "/js/palette.js",
    "/js/image.js",
    "/js/gif.js",
    "/js/animation.js",
    "/js/audio.js",
    "/js/websocket.js",
    "/js/ui.js",
    "/js/app.js",
    "/manifest.json"
];

self.addEventListener("install", (event) => {

    event.waitUntil(
        caches.open(CACHE_NAME).then((cache) => cache.addAll(CORE_ASSETS))
    );

    self.skipWaiting();

});

self.addEventListener("activate", (event) => {

    event.waitUntil(
        caches.keys().then((keys) =>
            Promise.all(
                keys
                    .filter((key) => key !== CACHE_NAME)
                    .map((key) => caches.delete(key))
            )
        )
    );

    self.clients.claim();

});

self.addEventListener("fetch", (event) => {

    // Nunca cacheia o WebSocket nem chamadas de upload — só os
    // arquivos estáticos do site.
    if (event.request.method !== "GET")
        return;

    event.respondWith(
        caches.match(event.request).then((cached) => {

            if (cached)
                return cached;

            return fetch(event.request).then((response) => {

                if (response.ok) {

                    const clone = response.clone();

                    caches.open(CACHE_NAME).then((cache) => cache.put(event.request, clone));

                }

                return response;

            }).catch(() => cached);

        })
    );

});
