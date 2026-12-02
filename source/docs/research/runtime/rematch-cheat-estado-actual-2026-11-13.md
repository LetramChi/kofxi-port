# Cheat de rematch: estado actual del prototipo (13-nov-2026)

**Estado:** snapshot del comportamiento **tal como funciona hoy** en el recomp,
en el commit `e2bc9ec` (M1.3). No es la especificación final ni una aceptación
de gameplay. El usuario indicó que la lógica todavía no está 100 % cerrada y que
hará una especificación desde cero; este documento sirve de base para esa
especificación y para no perder lo que ya se midió.

- Código: `recomp/devices/kofxi_rematch.cpp`, `recomp/devices/kofxi_rematch.h`,
  `recomp/devices/kofxi_cheats.cpp`.
- Overlay de ventana: `recomp/scripts/apply_rematch_overlay.py` (el `.patch` 0074
  queda como referencia).
- Informe de las correcciones M1.2/M1.3:
  [`rematch-menu-observaciones-2026-11-13.md`](rematch-menu-observaciones-2026-11-13.md).
- Plan vivo: [`plan-menu-revancha-3-opciones.md`](../../plans/plan-menu-revancha-3-opciones.md).

## 1. Resumen de comportamiento

| Situación | Qué pasa hoy |
|---|---|
| Arcade 1P (P2 CPU) | El menú **no se abre**. El juego sigue su recorrido normal; el ganador continúa el run. Si el jugador pierde, ve la rama nativa `CONTINUE?`/`GAME OVER`. |
| 2P (versus o arcade con dos humanos) | El menú se abre en la declaración del ganador (`0x0308`). Ambos pueden votar A/B/C. |
| Sin votos en 2P | A los 360 frames se aplica C por defecto: se llama al router original. No se fuerza `CONTINUE?` ni `GAME OVER`. |
| A (rematch) | Restaura el snapshot inicial del combate y reinicia la pelea con el mismo equipo/orden/líder/colores. Consume una ficha si no es free play. |
| B (order select) | Restaura el snapshot y entra al order select (`0x0302`) con el mismo equipo. Consume una ficha si no es free play. |
| C (continuar) | No consume ficha. Llama al router/handler original: es el recorrido del juego. |
| Draw/derrota 2P sin pasar por `0x0308` | El fallback de `0x0304`/`0x0306` muestra el prompt si el menú no se ofreció antes; A/B reinician en el sitio. |

## 2. Activación

El menú se abre solo si:

1. el cheat `rematch` está activo (`KOFXI_CHEATS=rematch` o la fila
   `A/B+START REMATCH` del menú F1), y
2. **ningún lado es CPU**: `team+0x5A != 2` en P1 y P2. En arcade 1P el lado 2
   vale 2 (CPU) y el menú se omite; en versus el escenario medido da P1=1/P2=0 y
   el menú se abre.

La compuerta se aplica en las dos entradas de `0x0308`
(`fn_8c0d1e14` y `fn_8c0d1d60`), en el fallback `0x0304`/`0x0306` y en la vía
legacy de `KOFXI_REMATCH_AT_KO`. Traza cuando se omite:

```text
kofxi rematch: handler-0308 sin menu (1P/CPU) human=1/2 flags=01
```

## 3. Puntos de gancho

| Dirección | Función | Uso actual |
|---|---|---|
| `0x8C0CA038` | entrada natural al combate | snapshot de los dos bloques de equipo; limpia `menu_seen` |
| `0x8C0D1E14` | entrada real de `0x0308` del KO | abre el menú si 2P; llama al handler original |
| `0x8C0D1D60` | variante de `0x0308` | abre el menú si 2P; llama al handler original |
| `0x8C0CDB98` | router de resultado | retiene la transición mientras el menú esté activo y sin resolver |
| `0x8C0D1F20` | tarea de `0x0308` | ejecuta la elección cuando el menú está resuelto |
| `0x8C0D3754` / `0x8C0D73F8` | `0x0304` / `0x0306` | fallback 2P para draw/derrota que no pasa por `0x0308` |
| `0x8C0950CC` | escritor de escena | retira el overlay al salir de `0x0308` |
| `0x8C07A118` | registro de `next` | guarda orden/posiciones al entrar al combate |
| `0x8C06625C` | new challenger `0x030A` | solo con `KOFXI_REMATCH_LEGACY_030A=1` |

La ejecución de A/B no se hace desde el vblank: el vblank solo actualiza votos,
fichas y overlay. La elección se ejecuta en la tarea/router del guest.

## 4. Estado del menú y votación

```text
struct RematchMenuState {
  active, resolved, freeplay
  votes[2]          // none(0) / continue(1) / rematch(2) / order(3)
  prev_raw[2]       // flancos de los pads
  credits[2], prev_credits[2]
  loser             // -1 = draw
  start_frame
}
```

- Un voto cuenta en el **flanco de bajada** del botón después de abrir el menú.
  Mantener el botón desde antes no vota.
- Si un jugador pulsa varias opciones, vale la última.
- Prioridad: `order (3) > rematch (2) > continue (1) > none (0)`; se aplica el
  máximo de los dos votos.
- Se resuelve en cuanto **ambos** votaron, o al vencer 360 frames.
- Al vencer, un voto único se aplica; sin votos, `none` → router original.
- Los votos se congelan al vencer, salvo que una moneda 0→positivo reinicie la
  ventana.
- `none` es abstención, no voto a favor de C.

## 5. Fichas

- Copias que muestra el juego: `0x8C369660` (1P), `0x8C369662` (2P),
  `0x8C369664` (slot 3, `0x0300 | créditos`).
- Fuente que el gestor `fn_8c0f6f24` copia cada frame:
  `0x8C38C542` / `0x8C38C544` / `0x8C38C546`.
- Pendientes por jugador: `0x8C369657..0x8C36965A`.
- El continue nativo decrementa las copias, la fuente y los pendientes. El menú
  hace lo mismo al aceptar A/B mediante `consume_credit()`.
- Sin free play, A/B solo se habilitan si el crédito del perdedor (o del lado que
  vota, en draw) es > 0. C siempre está disponible.
- Free play: `KOFXI_REMATCH_FREE_PLAY=1` o el flag de debug `QUICK FREE`
  (`0x8C35AB3C` bit `0x04000000`). El flag real de
  `COIN SETTINGS → GAME MODE FREE PLAY` sigue sin localizar.
- Moneda con el menú abierto: la transición 0→positivo reinicia la ventana a
  360 frames y habilita A/B; no acumula tiempo.

## 6. Acciones

### A: rematch

`begin_same_order()`:

1. `prepare_initial_match()`: restaura el snapshot de los dos equipos, conserva
   `team+0x64` (victorias) y `team+0x9C` (puntuación), y aplica el reset de
   vida/reloj/medidor del parche v6.
2. Limpia el flag de líder elegido.
3. Escribe la escena `0x0302` y llama a `fn_8c0ca038` para arrancar el combate.
4. Si no es free play, consume una ficha.

### B: order select

`begin_reselect()`:

1. Mismo `prepare_initial_match()` y consumo de ficha.
2. Limpia `wipe` y llama a `fn_8c0699bc` (order select `0x0302`).
3. No cambia personajes; solo orden/líder.

### C: continuar

`resolve_menu()` devuelve `false`; el llamador ejecuta el router/handler original.
No consume ficha y no fuerza la pantalla de continue. En 2P versus medido:
`0x0308 → 0x0302`. En 1P arcade el menú ni siquiera se abre.

## 7. Qué está verificado

- 1P arcade sin menú: `handler-0308 sin menu (1P/CPU) human=1/2` y
  `0x0308 (5704) → 0x0302 (5986)`.
- 2P con A de P2 + C de P1: `menu task-0308 p1=CON p2=REM final=REM`; revancha
  en el sitio (`0x03020303`, reloj 99).
- 2P sin votos: `menu router-0308 p1=--- p2=--- final=---`; `0x0308 → 0x0302`;
  sin consumo de ficha.
- Ficha: 1/1→0/0 persistente en versus y arcade; con dos monedas, el continue
  nativo 2→1.
- Wins: `team+0x64` sube 0→1 en `0x0308` y se mantiene en 1 tras la revancha.
- Puntuación arcade: `team+0x9C` 157 400→309 000 y se conserva tras el order
  select.
- Draw 2P sin `0x0308`: `entrada 0x0306 menu_seen=0`, A reinicia en el sitio.

## 8. Lo que no está cerrado (para la especificación nueva)

Esto es lo que **no** hay que dar por bueno sin revisar:

1. **La lógica del menú no es la final.** El usuario la considera incompleta;
   este documento describe la implementación actual, no la correcta.
2. **Timing del default.** La decisión se marca a los 360 frames, pero la
   transición de escena puede caer más tarde porque la ejecuta el router/tarea
   del juego. No hay un callback de frame que garantice el cambio exacto a los 6 s.
3. **2P arcade real.** Se validó versus 2P; no se midió una partida de arcade con
   dos humanos y reparto de fichas/run del ganador. La compuerta solo distingue
   CPU por `team+0x5A == 2`.
4. **Flag real de free play.** Sigue sin localizarse; se usan el env y el flag de
   debug `QUICK FREE`.
5. **Random select.** A/B restauran los personajes ya resueltos y no re-tiran el
   random. No se localizó la marca de random de `0x0301`.
6. **Draw/derrota.** El fallback `0x0304`/`0x0306` es legacy; no se re-midieron
   todos los caminos de draw/derrota 2P que no pasan por `0x0308`.
7. **Segunda revancha consecutiva.** No se midió un segundo KO/revancha en la
   misma corrida.
8. **Contadores de progreso.** Solo se conservan `team+0x64` y `team+0x9C`; no se
   auditó si hay otros campos de progreso que el snapshot deba preservar.
9. **Overlay.** Es una línea de diagnóstico arriba a la izquierda, no un menú
   gráfico centrado (M-GUI).
10. **ROM/hardware.** No hay parche Atomiswave, ni prueba en Flycast/hardware,
    ni equivalencia C-vs-SH-4.

## 9. Variables de entorno útiles

| Variable | Uso |
|---|---|
| `KOFXI_CHEATS=rematch` | activa el cheat |
| `KOFXI_REMATCH_TRACE=1` | traza menú, votos, fichas y `menu_seen` |
| `KOFXI_REMATCH_KO_TRACE=1` | traza escena/`wipe`/estado en los hooks |
| `KOFXI_REMATCH_FREE_PLAY=1` | free play |
| `KOFXI_REMATCH_CREDIT_OVERRIDE=0` | fuerza 0 fichas (diagnóstico) |
| `KOFXI_REMATCH_CREDIT_BASE=1` | resta la moneda que inserta el driver |
| `KOFXI_REMATCH_LEGACY_030A=1` | conserva la vía v10 de `0x030A` |
| `KOFXI_REMATCH_AT_KO=1` | vía legacy en el router (solo 2P) |
| `KOFXI_REMATCH_SKIP_ENTRY=1` | salta la secuencia de entrada (diagnóstico) |
| `KOFXI_REMATCH_308_TIMER=N` | escribe el timer de `0x0308` (diagnóstico) |
| `KOFXI_RAM_WATCH=addr[:1|2|4]` | escrituras con PC exacto |
| `KOFXI_RAM_WATCH_FROM=N` | ignora escrituras de arranque hasta el frame N |

## 10. Reproducción

Versus 2P, revancha con ficha:

```sh
KOFXI_DECRYPTED_DIR=$PWD/decrypted KOFXI_CHEATS=rematch KOFXI_REMATCH_TRACE=1 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/rematch-menu-votes.toml --headless \
  --out artifacts/rematch-ko-feasibility/win-fixed3 \
  --binary build/recomp-docker/games/kofxi/kofxi_boot
```

Arcade 1P, verificar que **no** se abre el menú:

```sh
KOFXI_ARCADE_REPLAY_INPUTS=artifacts/arcade-runs/r01-manual-20261109-02/inputs.csv \
KOFXI_ARCADE_CAPTURE_DIR=/tmp/arcade-1p-gate \
KOFXI_CHEATS=rematch KOFXI_REMATCH_TRACE=1 KOFXI_REMATCH_KO_TRACE=1 \
build/recomp-docker/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --max-frames 6200 --flash /tmp/console-flash.bin
```

Salida esperada: `handler-0308 sin menu (1P/CPU) human=1/2` y
`0x0308 → 0x0302`, sin `menu open`.

## 11. Límites del documento

Este documento describe el prototipo host, no una especificación. Las cifras y
trazas salen de corridas headless del recomp, no de la máquina original ni del
hardware. No sustituye la especificación nueva del usuario.
