# KO observado en dream-recomp — 2026-09-29

## Evidencia de la captura

El usuario guardó `capture-000.{ppm,ta,vram,vram.regs,txt}` con F11 durante una
sesión de dream-recomp. El reporte corresponde al frame guest **6296** (frame
presentado 6293), render 6042; 640×480 RGB565 desde `0x0ca000`. La imagen muestra
`WINNER P1`, a Ralf en el suelo y a Ash de pie; el timer visible marca 59. Esto
es evidencia visual de la escena de resultado posterior a un KO y de que la
partida siguió renderizando.

La captura no contiene RAM del SH-4, PC, call stack ni un trace de eventos. Por
eso **no identifica por sí sola qué función produjo el KO o el cartel**. El
`.ta` conserva la lista de parámetros gráficos de ese frame y `.vram`/`.regs`
permiten reproducir su imagen; no son una traza de lógica de juego.

## Funciones relacionadas ya investigadas

Las notas de runtime existentes aportan puntos de seguimiento, pero describen
experimentos separados y no deben confundirse con una medición de este frame:

| Dirección | Hallazgo previo | Relación con esta captura |
|---|---|---|
| `0x8C07FC16` | Llamada observada en una prueba de KO preparado; argumento `r4=0`, `r5=4`, `r6=0x61`, `r7=0`, dentro de la ruta categoría `0 → Sec3[7]`. | Candidato de ruta de combate/KO; no hay PC de la captura F11 para vincularla al cartel WINNER. |
| `0x8C0BD39E` | Getter vigilado durante el experimento anterior, sin lectura posterior demostrada. | Consumidor/función por resolver; no afirmamos que procese el resultado. |
| `0x8C0BD284` → `0x8C0CAD92` | Lector Sec3[11] con xref en inicialización de objetos de roster (`uni_initialize_roster_objects`). | Contexto de roster, no evidencia de callback post-KO. |
| `0x8C0CB596`, `0x8C0CB978`, `0x8C0CA038` | Transición/contador común, update-preloader y bootstrap de `GAME_PLAY`/roster en el análisis del scheduler. | Infraestructura de escena ya nombrada; aún falta hallar el callback de resultado y su transición al siguiente round/stage. |

La ruta que falta instrumentar es: actualización del combate y vida → decisión
de KO/ganador → pose/animación de derrota → pantalla de resultado (`WINNER P1`)
→ confirmación/timeout → siguiente round o stage. La imagen solo fija el estado
visible en el punto medio de esa ruta.

## Próximo experimento para asociar funciones

1. Repetir el KO y guardar un save state justo antes del golpe final.
2. Ejecutar con traza de PC/callsites o breakpoints en `0x8C07FC16`, los
   consumidores Sec3 pendientes y los callbacks de escena del scheduler.
3. Capturar RAM/regs del player table (`0x8C217FD0`, layout descrito en
   `docs/architecture/runtime/runtime-globals.md`) antes del golpe, al entrar
   en `WINNER`, y al aceptar/expirar el resultado.
4. Comparar `actionID` (`player+0xEC`), categoría (`+0x204`), frame de animación
   (`+0x2A4`), health/flags de round, punteros de callback y solicitudes de
   recurso. Anotar cada PC con estado visual y frame.

La nota previa
[`ash-sec3-pending-consumers-slot2-2026-09-23.md`](ash-sec3-pending-consumers-slot2-2026-09-23.md)
registra el alcance y los límites del callsite `0x8C07FC16`; el resumen del
scheduler está en
[`main-loop-findings-summary-2026-09-23.md`](main-loop-findings-summary-2026-09-23.md).

## Botón arcade C

La entrada AW ya traduce el bit Dreamcast C a `BTN2` (bit 0 activo bajo); A y B
van a `BTN0`/`BTN1`, X a `BTN3`, e Y/Z a `BTN4`. Faltaba incluir C en el input
configurable de dream-recomp y en `read_controls()`. El parche local
`0008-input-maple-c-button.patch` añade el control `C`: teclado `C` por defecto,
botón `rightshoulder` de gamepad por defecto y opción editable en F1. Q/W
siguen siendo gatillos analógicos.
