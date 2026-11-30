# Quick wins del webapp — implementación local, 2026-11-02

## Alcance

Incremento inicial autorizado tras aprobar la dirección del atlas OpenSpec.
Se limita a mejorar playback visual, enlaces del visor y controles existentes.
No implementa un atlas unificado, una simulación de combate ni la fase P1
completa; no cambia R01–R05. No se generó un release ni se desplegó.

## Cambios realizados

- `webapp/static/playback.js`: reloj de reproducción visual que consume la
  duración propia de cada registro al cruzar más de uno en un callback; reduce
  ciclos completos para no acumular una cola tras pausas largas. El playground
  lo usa y etiqueta el botón como «Registro», no como tick/frame data.
- `webapp/static/selection-url.js` y `anims.html`: fragmento versionado para
  personaje, modo, acción/animación, frame ordinal visual y paleta; botón de
  copiar enlace; restauración de la selección al cargar y aviso para IDs no
  disponibles. El campo `f` es posición visual 1-based, no tick lógico.
- `playground.html`: Pointer Events para arrastre de ratón/touch, espacio para
  play/pausa y flechas para avanzar/retroceder registro; descripción accesible
  advierte que la escena es geometría exploratoria y el HUD no resuelve combate.
  En viewport bajo se limita la posición del suelo al canvas.
- Si fallan los sprites, ambas páginas siguen mostrando cajas/datos y avisan en
  vez de abortar la carga del movimiento.
- `export_static.py`: copia los módulos nuevos al sitio estático; README y
  changelog describen comportamiento y límites.

## Receta y resultados

1. TDD del reloj: `node --test tests/js/quick-wins.test.mjs` — **4 pasaron**.
   Se cubren duraciones heterogéneas, batching de callbacks, pausa de 80.008
   ticks y round-trip/entrada inválida del helper de URL.
2. Export: primero falló `uv run --extra dev pytest tests/test_export_static.py -q`
   porque el bundle no copiaba `playback.js`; tras añadir ambos assets,
   **superó**.
3. La regresión completa detectó expectativas viejas en
   `test_recovered_low_handlers_keep_confirmed_state_semantics`: pedía
   frases de snapshots anteriores para nibbles 3/4/6, mientras fuente y
   evidencia vigente describen sus salidas como s16 x256, segundo s16 x16 y
   llamada de transformación del actor. Se actualizaron solo las aserciones
   para reflejar los descriptores actuales; no se cambió handler ni runtime.
   La suite final quedó **50/50 verde**.
4. Smoke Chromium headless con export generado desde una DB temporal de
   `rom_samples` (Ash/Oswald/Shen, 0 sprites): enlace de action/frame 14,
   copiar y leer clipboard, restaurar en pestaña nueva, ID inexistente, flechas,
   espacio, drag de ratón, touch drag y viewport 390×844. Resultado: **PASS**,
   sin errores JS de página. El caso sin sprites descubrió un rechazo no
   capturado en ambos visores; ahora se informa y se conserva la escena geométrica.
5. Se generó fuera del repo un export de prueba de **21 archivos/8,2 MiB** y se
   sirvió en `127.0.0.1:8765`; no contiene sprites ni equivale al roster de
   producción. No se probaron dispositivos físicos ni todos los viewports.
6. Los scripts inline de `anims.html` y `playground.html` pasaron `node --check`;
   `openspec validate --all --strict --no-interactive --json` pasó para ambos
   cambios y `git diff --check` no reportó whitespace incorrecto.
7. No se midió gameplay, no se comparó con runtime y
   no se desplegó. Este cambio no convierte contacto AABB en golpe confirmado.

El repositorio no contiene `data/kofxi.db` (el directorio `data/` está vacío),
así que no se generó un bundle completo con los datos/sprites de producción.
La base de muestra y su export fueron temporales, fuera del repo.

## Para considerar un deploy

- Correr smoke manual o automatizado en API y bundle estático: abrir URL
  compartida en sesión nueva, probar IDs inválidos, copiar enlace, cambiar
  personaje/acción/frame y volver a cargar.
- Probar arrastre con ratón y touch, flechas/espacio, pausa de pestaña y
  viewport estrecho; revisar foco y alternativa textual.
- Resolver o aceptar explícitamente el fallo de la prueba Python indicada.
- Confirmar versión/dataset destino y generar un export nuevo; luego solicitar
  aceptación antes de publicar.
