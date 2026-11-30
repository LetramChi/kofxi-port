# Combate Arcade completo y salto de etapa (6-nov-2026)

## Qué se demuestra

El flujo Arcade del port llega a una pelea, la termina y **avanza a la
siguiente etapa** con una pelea nueva. Es la primera vez que se registra el
ciclo completo con evidencia de escena y capturas.

Secuencia medida en `artifacts/modes-perf/20261106-arcade-match/flow3.ndjson`
(traza de flujo, sólo lectura):

| Frame | Escena | Qué es |
|---:|---|---|
| 6574 | `0x03020303` | Combate de la etapa 1 |
| 17706 | `0x03030308` | Fin de ronda (p1 112, p2 0) |
| 18250 | `0x03080302` | Pantalla de siguiente etapa |
| 19398 | `0x03020303` | Combate de la etapa 2 |

Capturas:

- `after-round/screenshot-000.png`: **WINNER** con el equipo Ash/Oswald/Shen y
  el desglose de bonificaciones.
- `next-fight/screenshot-000.png`: **NEXT STAGE — Beach, 13:00**.

## Cómo se dirigió

1. Se generó un replay de inputs por frame
   (`artifacts/modes-perf/20261106-arcade-match/replay-inputs.csv`): moneda,
   start, tres pulsaciones para elegir equipo, start para entrar, y desde el
   frame 8800 P1 camina a la derecha y pulsa `b` en ciclos de 30 frames.
2. Se ejecutó con `KOFXI_ARCADE_REPLAY_INPUTS` (sin ventana para la traza) y
   `KOFXI_ARCADE_FLOW_TRACE`, que registra cambios de escena y estado de los
   puntos. También se repitió en ventana para las capturas.
3. Para que el combate terminase dentro del presupuesto de la prueba se usaron
   **intervenciones de diagnóstico**: `KOFXI_POINT_HEALTH` fija P1 a 112 y el
   punto activo de P2 a 0 desde el frame 9000.

## Límites (importante)

- **No es una partida natural.** P1 es invulnerable y P2 está a 0 por escritura
  del host; el «perfect bonus» de la captura es consecuencia directa de eso.
  Sirve para validar el flujo de ronda → ganador → siguiente etapa → combate,
  no para juzgar la IA ni el equilibrio.
- La ronda terminó al agotarse el reloj con P2 a 0, no por un KO provocado por
  un golpe normal; no se ha medido la ruta de KO natural.
- Una sola etapa y un solo salto. No se ha jugado la ruta completa hasta el
  jefe ni se ha probado continuar tras perder.
- La captura procede de una ejecución en ventana; las escenas se leen de RAM,
  no de la imagen.

## Bug corregido de paso

`KOFXI_POINT_HEALTH` en modo `cap` leía el miembro activo en `team + 3`, que no
es un campo del juego (el índice real está en `team + 0x53`; el comentario de
`kofxi::VersusPointHealth` ya lo advertía). Se corrigió en
`recomp/devices/register_devices.cpp`. El modo `pin` no estaba afectado porque
delega en `apply_versus_point_health`, que ya usaba `0x53`.

## Recetas

```sh
# Traza de flujo en un replay (sin ventana)
KOFXI_ARCADE_REPLAY_INPUTS=replay-inputs.csv \
KOFXI_ARCADE_REPLAY_OUT=<dir-salida> \
KOFXI_ARCADE_FLOW_TRACE=<dir>/flow.ndjson \
KOFXI_POINT_HEALTH="1:9000:112:pin;2:9000:0:pin" \
build/recomp-vk/games/kofxi/kofxi_boot --config recomp/games/kofxi/kofxi.toml \
  --no-audio --rtc-seed 1 --max-frames 22000 \
  --flash <flash> --settings <settings.txt>

# Captura de la pantalla ganadora (ventana, sin límite de presentación)
# añade: --window --unthrottled --present-mode immediate --screenshot-at 18000
```

`KOFXI_ARCADE_FLOW_TRACE` es diagnóstico: escribe una línea por cambio de escena
o resultado y una cada 60 frames, con reloj, tiempo agotado, resultado y salud
de los puntos activos. No escribe RAM.

## Evidencia

- `artifacts/modes-perf/20261106-arcade-match/replay-out/events.ndjson`
  (registro por frame del replay, 22 000 frames).
- `artifacts/modes-perf/20261106-arcade-match/flow3.ndjson` (cambios de escena).
- `after-round/` y `next-fight/` (capturas PPM/PNG).
- `report3.txt` (contadores del runtime).
