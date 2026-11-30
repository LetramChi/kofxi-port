# Revancha en la entrada de 0x0308 (declaración del ganador), 12-nov-2026

**Pregunta:** ¿se puede hacer la revancha en el momento del KO/declaración del ganador,
aprovechando lo que ya está en RAM, en vez de esperar a `0x030A` como el parche v10?
El juego no procesa Start en esa pantalla, así que la duda era si el input llegaba siquiera.

**Respuesta corta:** **sí, es factible**. Un prototipo host-side en el recomp reinicia el
combate **en el sitio** (la escena no sale de `0x0303`), con el mismo equipo, orden,
líder, colores, vida y reloj, y el combate nuevo responde (actores, daño y reloj). El
punto bueno es la **entrada de `0x0308`** (`fn_8c0d1e14`, llamada con `pr=0x8C0D1E22`),
no `0x030A` ni el router posterior. Los words crudos de los mandos **sí** muestran
`A+Start` en esa entrada aunque el juego no use Start. El prototipo consume esos words
directamente, igual que podría hacerlo un parche ROM.

**Estado:** prototipo de diagnóstico, opt-in, validado solo en versus headless del
recomp. **Actualización 13-nov:** el menú se activa con el cheat `rematch` (fila
`A/B+START REMATCH` o `KOFXI_CHEATS=rematch`); `KOFXI_REMATCH_AT_KO` ya no es
necesario. `KOFXI_REMATCH_LEGACY_030A=1` conserva la vía v10 de `0x030A`. Los
comandos históricos con `KOFXI_REMATCH_AT_KO=1` se conservan como evidencia de las
corridas originales. No es parche ROM, no está probado en Flycast/hardware y no
es aceptación de gameplay ni cierre de la revancha D. Artefactos locales de la
corrida: `artifacts/rematch-ko-feasibility/run-final/` (no versionados).

## 1. Qué se midió y por qué fallaba la vía anterior

### 1.1 El input sí llega; el juego lo ignora

En la entrada de `0x0308` del KO, con `A+Start` mantenido por ambos lados, el wrapper
lee los words crudos `0x8C374208` (1P) y `0x8C375A08` (2P):

```text
kofxi rematch ko: handler-0308-ko escena=3 wipe=0 cb98=00000000 p1=FF73 p2=FFF3
```

`FF73`/`FFF3` tienen claros los bits `0x4` (A) y `0x8` (Start): **A+Start está en RAM**.
Lo que no hace el juego es usarlo para decidir la escena; el router de resultado decide
solo. Por eso la puerta de la revancha debe leer el pad **antes** de la lógica de escena,
no esperar a que el juego exponga un botón.

En el router de resultado (cuando ya se decidió la salida) también se midió lo mismo:
`p1=FFF3 p2=FFF3`, `wipe=0`. La puerta v10 exige `wipe_pending != 0`; en este versus
`wipe` es 0, así que el parche v10 no dispara ahí. El toggle host aceptaba además la
escena 3 como extensión, pero seguía disparando tarde.

### 1.2 El SAVE del parche v10 guarda un orden inválido

El gancho del parche v10 en `pc 0x8C069A22` (cuando `fn_8c0699bc` registra
`fn_8c0ca038` tras el order select) midió en versus:

```text
kofxi rematch: orden/posiciones guardados (pc 8C069A22 ...) t0=00FFFFFF t1=00FFFFFF
```

El orden real se escribe más tarde, en `0x8C06DB40`/`0x8C06DC00`/`0x8C06DCC0`
(frames 4662/4754/4846 en la corrida). `fn_8C0CA158` copia el primer byte del orden
en el punto activo (`0x8C0CA2CC` → `team+0x53`), así que restaurar `00FFFFFF` deja
`point=255` y **ningún jugador activo**. Eso explica el estado «actores presentes pero
estáticos / sin control» sin necesidad de postular nada más sobre el motor.

El toggle actual conserva ese SAVE por compatibilidad, pero ahora `rematch_save_order`
rechaza órdenes con bytes `>= 3` y el snapshot bueno se toma en la entrada natural al
combate (ver §2).

### 1.3 La secuencia de entrada de 12 pasos no es opcional

`fn_8c0ca038` arranca el estado 0 de `0x8C0CA0C8`, que reinicia la secuencia
`0x8C0CCA80/0x8C0CCAA0` y tarda ~550 frames. Se probó a saltarla poniendo
`0x8C27CB98=2` para ir directo a `fn_8c0ca158`: **fault** con
`unimplemented instruction 0xffff at 0x00000400`, llamada desde `0x8C0A3654`.
La secuencia no es solo una intro visual: deja status/tablas que `fn_8C0CA158`
consume. La revancha debe dejarla correr.

### 1.4 Dónde está realmente la entrada de 0x0308 en el KO

La traza de escena y de callbacks muestra dos funciones que escriben `0x0308`:

| Ruta | Función | Evidencia |
|---|---|---|
| dispatcher/registro | `fn_8c0d1d60` (`0x8C0D1D60`) | registrada por `0x8C0CD9C4` |
| **la que corre en el KO medido** | **`fn_8c0d1e14` (`0x8C0D1E14`)** | setter con `pr=0x8C0D1E22`, frame 7021 del versus |

En la entrada de `fn_8c0d1e14`, la escena todavía es `0x0303` y el bloque de equipo
conserva el **orden inicial** (`[0,1,2]` en ambos lados, punto `0/0`). Es el punto más
temprano y limpio. El router posterior ya está en `0x0308` y la vía de `0x030A` llega
después; ahí el estado de orden/punto ya no sirve para una revancha idéntica.

## 2. Prototipo que funciona

### 2.1 Snapshot al entrar al combate

En `kofxi_rematch.cpp` se añadió un override de `0x8C0CA038` (`combat_start_snapshot`):
cuando el juego entra al combate **natural**, copia los dos bloques de equipo completos
(`0x8C27CB54` y `0x8C27CB54+0x1F8`, 0x1F8 bytes cada uno) a un array del host y llama a
`fn_8c0ca038`. La traza del snapshot mide el estado inicial:

```text
kofxi rematch: snapshot de equipos al entrar al combate punto=0/0 orden=00020100/00020100
```

Las llamadas de la propia revancha usan `dream::gen::fn_8c0ca038` directamente, así que
no pisan el snapshot.

### 2.2 Disparo en la entrada de 0x0308

Se añadió un override de `0x8C0D1E14` (`scene_308_ko_entry`). Con
`KOFXI_REMATCH_AT_KO=1`, `cheat_rematch=on`, escena baja `3` y `A+Start` en los words
crudos:

1. Restaura el snapshot de los dos equipos.
2. Ejecuta `rematch_reset_match_state` (vida/sombra/stun/guard 112, punto 0, medidor y
   Saving-Shift 0, reloj 99).
3. Siembra la escena baja a `0x0302` para que `fn_8c0ca038` produzca la cabecera natural
   `0x03020303` (sin esto sale `0x03030303`; ambas arrancan, pero la natural es la buena).
4. Llama a `fn_8c0ca038` y deja correr la secuencia de entrada. No se salta.
5. Devuelve sin ejecutar el handler original: la escena no pasa por `0x0308`/`0x030A`/
   `0x0302` ni por winquotes/new challenger.

La traza de la entrada confirma el punto y el input:

```text
kofxi rematch ko: handler-0308-ko escena=3 wipe=0 cb98=00000000 p1=FF73 p2=FFF3
kofxi rematch: A+Start en la entrada de 0x0308, revancha en el sitio
```

### 2.3 Qué se observa después

Corrida `recomp/scenarios/rematch-ko-entry.toml`, 4000 frames de pelea, P2 con los tres
miembros a 1 de vida para llegar al KO en ~990, A+Start sostenido desde el frame 960:

| Frame | Escena | Reloj | P1 (char/punto/vida/acción) | P2 (char/punto/vida/acción) |
|---:|---|---:|---|---|
| 7000 | `0x03020303` | 94 | 255 / 0 / 112 / — | 255 / 2 / 65535 / — |
| 7021 | `0x03020303` | 99 | 255 / 0 / 112 / — | 255 / 0 / 112 / — (reset + disparo) |
| 7600 | `0x03020303` | 99 | **0 / 0 / 112 / 256** | **1 / 0 / 112 / 257** |
| 8500 | `0x03020303` | 92 | 0 / 0 / 112 / 176 | 1 / 0 / 112 / 400 |
| 9000 | `0x03020303` | 87 | 0 / 0 / 112 / 94 | 1 / 0 / **66** / 0 |
| 9900 | `0x03020303` | 77 | 0 / 0 / 112 / 1 | 1 / 0 / **35** / 0 |

- La escena **nunca sale de `0x03020303`**: no hay `0x0308`, `0x030A`, `0x0302` ni carga
  de otro combate. Es una revancha en el sitio.
- Los actores existen y el combate responde: P1 golpea y P2 baja de 112 a 66 y a 35;
  el reloj arranca en 99 y decrece. En una corrida anterior sin snapshot (P2 empezaba
  con el orden ya consumido) P1 también recibió daño (112→61), así que P2 no es un
  muñeco: la revancha es jugable en ambos sentidos.
- Las capturas de `run-final` confirman el estado inicial restaurado:
  P1 y P2 con `point=0`, `order=[0,1,2]`, flags `[0x80,0x01,0x02]`, vida 112/112/112 y
  los mismos `char_id` (P1 `[0,1,2]`, P2 `[1,6,9]`).

### 2.4 Cuánto tarda

Desde el disparo hasta que los actores están en pantalla pasan ~550–600 frames
(~9–10 s a 60 Hz), el mismo orden de magnitud que la secuencia de entrada normal. Lo
que se evita es el resto del camino (winquote, new challenger, order select, recarga),
no la intro de combate. La vía `KOFXI_REMATCH_SKIP_ENTRY=1` no sirve: fault en `0x400`
(§1.3).

## 3. Por qué esto explica el fallo de A+Start del parche v10

El parche v10 dispara en `0x030A` (`fn_8c06625c`) y restaura el orden guardado en
`0x8C069A22`. En versus ese guardado es `00FFFFFF`, y a esa altura el combate ya pasó
por `0x0308`; el resultado es punto 255 y actores sin control, además de la secuencia
de entrada que el propio parche ya arrastraba. La revancha de este informe evita las
dos cosas: dispara **antes** del borrado/consumo del estado y repone el **snapshot
inicial**, no el orden final.

No se afirma que el único defecto del v10 sea el SAVE; la secuencia de entrada sigue
siendo necesaria y su duración no desaparece. Lo que queda demostrado es que el punto
de `0x0308` y el snapshot inicial producen un combate nuevo válido en el recomp.

## 4. Reproducción

```sh
cmake --build build/recomp-docker --target kofxi_boot --parallel 8   # o el preset equivalente
KOFXI_DECRYPTED_DIR=$PWD/decrypted \
KOFXI_CHEATS=rematch \
KOFXI_REMATCH_TRACE=1 \
KOFXI_REMATCH_KO_TRACE=1 \
KOFXI_REMATCH_AT_KO=1 \
KOFXI_VERSUS_SAMPLE_OBJECTS=1 \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/rematch-ko-entry.toml \
  --headless --out artifacts/rematch-ko-feasibility/run-final \
  --binary build/recomp-docker/games/kofxi/kofxi_boot
```

Diagnóstico adicional: `KOFXI_REMATCH_AT_KO_RESTORE=1` fuerza la restauración del orden
guardado (para reproducir el punto 255) y `KOFXI_REMATCH_SKIP_ENTRY=1` reproduce el
fault de la secuencia saltada. La puerta de la vía anterior sigue disponible con
`KOFXI_REMATCH_SCENE` y el token `rematch`.

## 5. Límites

1. **Host, no ROM.** El prototipo vive en `recomp/devices/kofxi_rematch.cpp`; no se
   generó un parche del `fmem1` ni se probó en Flycast/hardware.
2. **Segunda revancha no medida.** `scene_308_ko_entry` ya no tiene un flag one-shot:
   solo un enfriamiento de `1e9` ciclos para no disparar dos veces en el mismo KO. La
   corrida de dos KOs (`run-twice2`, 8500 frames) **no llegó al segundo KO**: P2 se
   quedó en 89 de vida con el segundo miembro y P1 dejó de conectar sus golpes en la
   ventana. Por tanto la primera revancha está validada; la segunda vuelta sigue
   pendiente de un escenario que agote el equipo otra vez.
3. **Versus de producto, no dos humanos.** La corrida es el versus del recomp (escalera
   del arcade); no se midió un versus de dos humanos. El mecanismo de input/escena no
   depende de quién controle a P2.
4. **Snapshot de 1008 bytes.** Se copia el bloque de equipo completo; funciona en esta
   corrida, pero no se auditó campo por campo qué parte es imprescindible. Para ROM hay
   que decidir dónde viven esos 1008 bytes (RAM libre/BSS) y si conviene copiar solo
   los campos de selección.
5. **La entrada sigue costando ~550–600 frames.** No es un rematch instantáneo; es un
   rematch sin recarga y sin las pantallas intermedias.
6. **P2 quedó pasivo en la corrida final** (P1 no recibió daño en la ventana medida).
   En la corrida sin snapshot P2 sí hizo daño; hace falta una prueba con P2 humano/CPU
   activo para cerrar la jugabilidad completa.
7. **No hay aceptación visual ni de audio.** Headless, sin ventana, sin vsync.

## 6. Recomendación

- **Host (recomp):** es el camino barato. El menú de revancha puede dibujarse como
  overlay en la entrada de `0x0308` y leer los words crudos para las opciones
  (A = mismo equipo/orden, B = order select, etc.). No hace falta tocar el ROM.
- **ROM Atomiswave:** el diseño mínimo es un gancho en `0x8C0D1E14` (o en el call site
  del setter `0x8C0D1E1A/22`) que, con `A+Start` y escena baja 3, salte a un stub:
  copia el snapshot de 1008 bytes desde RAM reservada, resetea vida/reloj/medidor,
  siembra la escena `0x0302`, llama a `0x8C0CA038` y vuelve. El snapshot se toma en la
  entrada natural a `0x8C0CA038`. El espacio de código necesario es pequeño; el riesgo
  sigue siendo la validación en hardware y el espacio libre real.
- **No usar `0x030A` para A+Start** mientras no se arregle el SAVE del orden: el estado
  que llega ahí ya no es el inicial. Si se mantiene el parche v10, como mínimo hay que
  validar el orden antes de guardarlo y no restaurar `00FFFFFF`.

## 7. Draw y base del menú de 3 opciones (13-nov-2026)

El draw no siempre pasa por `0x0308`. En versus, `KOFXI_CHEATS=rematch,draw,time10`
recorrió:

```text
0x0303 (combate) -> 0x0306 (GAME OVER) -> 0x0005 -> 0x0201 (título)
```

El router se vio con `escena=6` y `escena=5`, no con `escena=8`. Enganchar la
**entrada de `0x0306`** (`0x8C0D73F8`) antes de que programe su tarea sí permite
reiniciar: con A+Start sostenido, la escena se quedó en `0x03020303`, el reloj
volvió a 10 (el tope de `time10`) y los actores reaparecieron. La entrada de
`0x0304` (`0x8C0D3754`) queda como la otra variante del mismo fallback.

También se probó la puerta **loser-only**:

| Caso | Entrada | Resultado |
|---|---|---|
| Solo P2 (perdedor) A+Start | `entrada 0x0308 loser=1 raw=FFF3 accion=1` | revancha en el sitio |
| Solo P1 (ganador) A+Start | `entrada 0x0308 loser=1 raw=FFFF accion=0` | no dispara; el juego sigue |
| Solo P2 B+Start | `accion=2` | order select (`0x0302`) y vuelta a `0x0303` |
| Draw, solo P1 A+Start | `entrada 0x0306 loser=-1 accion=1` | revancha en el sitio, menú ofrecido a ambos |

**Fichas (medición 13-nov):** en versus, los u16 de `0x8C369660` y `0x8C369662`
subieron de **1 a 2** con una ficha y de **1 a 3** con dos. Son candidatos a
créditos 1P/2P. Falta confirmar que **decrementen** al usar continue/rematch y
cuál es el flag real de free play. El gate `0x8C369E19` vale `0x7F` por defecto,
así que su bit `CONT.SERVICE` no sirve como señal directa; el prototipo usa
`KOFXI_REMATCH_FREE_PLAY=1` y el flag de debug `QUICK FREE` como candidatos. El
menú no ofrece A/B si el perdedor no tiene ficha.

**Propuesta con moneda durante el menú:** si el perdedor está a 0, el menú solo
permite C (`NO CREDIT - INSERT COIN`). Si entra una moneda y el contador pasa de
0 a >0, se reinicia la ventana de 6 s y se habilitan A/B; solo la primera
transición 0→positivo reinicia. En free play (`COIN SETTINGS → GAME MODE FREE
PLAY`) A/B están siempre disponibles sin moneda. Reiniciar después de los ~532
frames del router exige **M1.1** (hold del router + callback por frame); sin eso,
la extensión solo funciona si la moneda entra antes del router. Puntos a
verificar: semántica de los contadores (¿restantes o acumulados?), flag de free
play, aceptación de monedas en la pantalla de ganador y crédito por chute en un
draw. Detalle y pruebas T1–T6 en
[`plan-menu-revancha-3-opciones.md`](../../plans/plan-menu-revancha-3-opciones.md) §2.5.1.

**M1 (lógica) implementado y probado (13-nov):** el menú de `0x0308` ya usa
**A revancha / B order / C continuar**, votos P1/P2 por flanco, timeout de 360
frames y prioridad `order > rematch > continue`. El tick corre en el vblank de
`boot_main` (`kofxi::rematch_menu_vblank`); la ejecución se hace en la tarea
`0x8C0D1F20` o en el router.

| Caso | Traza | Resultado |
|---|---|---|
| P2 A + P1 C | `menu task-0308 p1=CON p2=REM final=REM` | revancha en el sitio |
| P2 B + P1 C | `menu task-0308 p1=CON p2=ORD final=ORD` | `0x0302` (order select) |
| P1 C + P2 C | `menu task-0308 p1=CON p2=CON final=CON` | curso normal |
| Sin votos | `menu router-0308 p1=--- p2=--- final=---` | curso normal |
| Fichas 0 (override) | `menu router-0308 p1=CON p2=--- final=CON creditos=0/0` | A/B ignorados |

**Timing:** con ambos votos la elección se ejecuta en el acto (~20 frames tras
abrir). Si solo vota uno o nadie vota, el timeout de 360 marca la decisión pero la
ejecución cae en el router natural (~532 frames, ≈8,9 s), porque el router es el
primer callback guest seguro y la tarea de winpose deja de llamarse antes.

**M1.1 (hold del router y moneda) implementado:** el router `0x8C0CDB98` se
vuelve a llamar cada frame; si el menú está activo y no resuelto, se retiene
(`router hold`). Eso permite que una moneda después del timeout reinicie la
ventana:

| Caso | Traza | Resultado |
|---|---|---|
| Moneda 0→1 después del timeout (frame 1400) | `moneda 0->positivo, ventana reiniciada (1/1)` | P2 A + P1 C → rematch |
| Sin votos + moneda a los 1400 | `router hold 1..120` y luego `menu router-0308 final=---` | espera el timeout extendido y sigue |
| Free play (`KOFXI_REMATCH_FREE_PLAY=1` o `QUICK FREE`) | `menu open ... freeplay=1` | A/B sin ficha → rematch |
| Fichas 0 (`KOFXI_REMATCH_CREDIT_BASE=1`) | `creditos=0/0`, A/B ignorados | solo C → curso normal |

**Límites:** el default sin votos sigue saliendo en el router (~532), no a los
360; los votos se congelan a los 360 si no hay extensión. El flag real de
`COIN SETTINGS → GAME MODE FREE PLAY` sigue sin confirmar.

**M1.2 (13-nov, prueba en ventana):** se corrigieron el consumo de ficha (copias
`0x8C369660/662/664` más fuente `0x8C38C542/544/546`, medido 1→0 y 2→1), la
pérdida de victorias/puntuación al restaurar el snapshot (`team+0x64` y
`team+0x9C` ahora se conservan) y el prompt duplicado en `0x0304`/`0x0306`. El
menú ahora es **solo para dos jugadores**: en arcade 1P el lado 2 es CPU y no se
abre, así que el ganador sigue su recorrido normal; con dos jugadores, C por
defecto llama al router original y no fuerza `CONTINUE?`/`GAME OVER`. Los random
de A/B no se re-tiran; queda como limitación declarada. Detalle y comandos:
[`rematch-menu-observaciones-2026-11-13.md`](rematch-menu-observaciones-2026-11-13.md).

El **menú gráfico** centrado de 3 líneas queda aparte (M-GUI); durante M1 solo hay
un prompt de diagnóstico de una línea. El curso normal medido tras `0x0308` va a
`0x0302` (order select), no a character select; `0x0301` y random select siguen
sin confirmarse dentro de ese flujo.

## 8. Evidencia y referencias

- Prototipo: `recomp/devices/kofxi_rematch.cpp` (`combat_start_snapshot`,
  `scene_308_ko_entry`, `result_router`), `recomp/devices/kofxi_cheats.cpp`
  (`rematch_save_order` con validación), `scripts/run_recomp_versus.py` (allowlist de
  las variables nuevas).
- Escenario: `recomp/scenarios/rematch-ko-entry.toml`; menú M1:
  `recomp/scenarios/rematch-menu-votes.toml` (P2 A + P1 C → rematch) y
  `recomp/scenarios/rematch-menu-coin-extend.toml` (moneda después del timeout;
  usar `KOFXI_REMATCH_CREDIT_BASE=1` porque el driver inserta una moneda al
  arrancar).
- Pruebas de dispositivos: **76 casos / 918 215 aserciones PASS**, incluida la
  nueva de `rematch_save_order` que comprueba que el `00FFFFFF` temprano no pisa
  una copia válida.
- Corrida local: `artifacts/rematch-ko-feasibility/run-final/` (events, stderr, capturas;
  no versionado).
- Antecedente y fallo de la vía anterior:
  [`rematch-toggle-2026-11-12.md`](rematch-toggle-2026-11-12.md).
- Flujo de escenas y resultado: [`f4-ai-match-remaining-2026-10-11.md`](../f4-ai-match-remaining-2026-10-11.md)
  §2.3-2.6; pantallas finales: [`f5-final-screens-2026-10-11.md`](f5-final-screens-2026-10-11.md).
- Secuencia de entrada: `fn_8c0ca038`, `fn_8c0ca0c8`, `fn_8c0cca80`, `fn_8c0ccaa0` en
  el generado del recomp; `fn_8c0ca158` es la inicialización de ronda (reloj 99, vida
  112) y se registra como tarea.
