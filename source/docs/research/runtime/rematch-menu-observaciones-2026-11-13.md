# Menú de revancha: observaciones de la prueba en ventana (13-nov-2026)

**Estado:** correcciones M1.2 verificadas en versus y arcade headless del recomp.
No es parche ROM, no se probó en Flycast/hardware y no acredita equivalencia de
gameplay. Complementa
[`rematch-ko-entry-2026-11-12.md`](rematch-ko-entry-2026-11-12.md) y el
[plan del menú de 3 opciones](../../plans/plan-menu-revancha-3-opciones.md).
El comportamiento completo del prototipo en su estado actual está en
[`rematch-cheat-estado-actual-2026-11-13.md`](rematch-cheat-estado-actual-2026-11-13.md).

El usuario probó la build de macOS y reportó cuatro cosas:

1. las fichas no se gastaban;
2. los wins no se contaban;
3. si ambos elegían C se iba a `GAME OVER`;
4. con personajes random la revancha no los recalculaba.

Las tres primeras eran defectos del prototipo; la cuarta es una limitación de
diseño que queda declarada. La corrección de la tercera incluye una aclaración de
alcance: el menú solo debe existir con **dos jugadores**; en arcade 1P no se
abre y el ganador sigue su recorrido normal.

## 1. Fichas: de dónde salen y cómo se consumen

### 1.1 Medición

En un replay de arcade (`r01-manual-20261109-02`), con una moneda insertada en el
frame 18120 y START en el 18140:

| frame | `0x8C369660` | `0x8C369662` | `0x8C369664` | lectura |
|---|---:|---:|---:|---|
| 18119 | 0 | 0 | 0x0300 | sin ficha |
| 18140 | 1 | 1 | 0x0301 | moneda acreditada |
| 18143 | 0 | 0 | 0x0300 | continue consumido |

Con dos monedas (18120 y 18132) y START en 18150: los contadores pasan a **2** y
el continue los deja en **1**, no en 0. Es decir, cada continue consume **una**
ficha de los tres contadores a la vez.

### 1.2 La fuente que repone el valor

Los u16 `0x8C369660`/`0x8C369662`/`0x8C369664` son **copias**. El gestor
`fn_8c0d4784` llama a `fn_8c0f6f24`, que copia el bloque `0x8C38C538` a
`0x8C369656`; los créditos viven en:

| copia | fuente |
|---|---|
| `0x8C369660` (1P) | `0x8C38C542` |
| `0x8C369662` (2P) | `0x8C38C544` |
| `0x8C369664` (slot 3) | `0x8C38C546` |

Si solo se decrementa la copia, el gestor la repone desde la fuente en el frame
siguiente. Se midió exactamente eso con el primer intento: `1→0` en el frame 5725
y `0→1` en el 5726, con `pc=8C0FC678/680` (la copia de `libc_movmem_bytes`
invocada por el gestor).

### 1.3 Implementación

`consume_credit()` en `recomp/devices/kofxi_rematch.cpp` decrementa, si hay
ficha:

- `0x8C369657..0x8C36965A` (créditos pendientes por jugador);
- `0x8C369660`/`0x8C369662` (copias u16);
- `0x8C369664` (slot 3, byte bajo);
- `0x8C38C542`/`0x8C38C544`/`0x8C38C546` (fuente).

Se llama al aceptar A (rematch) o B (order select), nunca con C ni en free play.
Verificado en arcade: la traza imprime `ficha consumida (1/1 -> 0/0)` y el valor
sigue en 0 en los frames siguientes. En versus, el escenario de votos también
muestra `1/1 -> 0/0` y el rematch arranca con el reloj en 99.

## 2. Wins y puntuación: el snapshot los borraba

### 2.1 Versus: contador de victorias

En el escenario `rematch-menu-votes.toml`, el cierre de combate entra a `0x0308`
en el frame 7021 y el juego incrementa `team+0x64` de 0 a 1 en el 7022. El menú
resolvía en el 7042 y `restore_team_snapshot` devolvía el bloque previo al
combate, dejando el contador en 0. Con el arreglo, el contador sigue en 1 tras la
revancha:

```text
wins changes [(0, 0), (7022, 1)]      # antes: (0,0),(7022,1),(7042,0)
```

### 2.2 Arcade: puntuación acumulada

En el replay de arcade, el primer combate se cierra en el frame 5704. La
puntuación `team+0x9C` pasa de 157 400 (frame 5678) a 309 000 (frame 5705) y el
order select del menú la conserva; antes el snapshot la devolvía al valor previo.

### 2.3 Implementación

`restore_team_snapshot` copia del bloque vivo, antes de restaurar, los campos de
progreso `team+0x64` (u16) y `team+0x9C` (u32), y los repone después del
snapshot. No se conservan los campos de resultado de la ronda (orden, salud,
animación): esos sí deben volver al estado inicial.

## 3. C, 2P y `GAME OVER`

La aclaración del usuario cambió el alcance: **el menú es solo para dos
jugadores**. En arcade de un jugador el lado 2 es CPU y no debe haber diálogo:
el ganador sigue su recorrido normal. El menú solo se abre cuando ningún lado es
CPU (`team+0x5A != 2` en ambos).

### 3.1 1P arcade: sin menú

En el replay de arcade (P1 humano, P2 CPU) el cierre de combate pasa por
`0x0308`, pero el menú no se abre:

```text
kofxi rematch: handler-0308 sin menu (1P/CPU) human=1/2
0x0303 (combate) → 0x0308 (5704) → 0x0302 (5986) → siguiente combate
```

Es el recorrido original del juego. No hay C que elegir ni `CONTINUE?` añadido
por el hack. Si el jugador pierde, el juego sigue su rama nativa
(`0x0308 → 0x030C → 0x0304 → 0x0306` si no hay START); si gana, avanza al
siguiente combate. El ganador conserva su ficha/run.

### 3.2 2P: C por defecto

Con dos jugadores, el menú sí se abre. Si el perdedor no vota, a los 6 s se aplica
**C por defecto**. C no fuerza `CONTINUE?` ni `GAME OVER`: llama al router
original, que es el recorrido normal del juego. En versus se midió con el
escenario sin votos (`menu router-0308 p1=--- p2=--- final=---`):

```text
0x0303 (combate) → 0x0308 (ganador) → 0x0302 (order select) → siguiente combate
```

No se consume ficha con C y el contador de victorias queda en 1. En una partida
de arcade de dos jugadores, C deja que el ganador siga su run como si el hack no
hubiera intervenido.

### 3.3 El prompt duplicado

Antes, `scene_end_entry` volvía a mostrar el prompt de revancha en
`0x0304`/`0x0306` aunque el menú ya se hubiera ofrecido en `0x0308`. Eso hacía
creer que C continuaba la partida cuando en realidad solo dejaba vencer el
continue del juego. Ahora, si el menú ya se ofreció en `0x0308`,
`g_menu_seen_this_match` es verdadero, no se muestra prompt y se llama al handler
original:

```text
kofxi rematch: entrada 0x0304 menu_seen=1
```

La bandera se limpia al empezar un combate natural (`combat_start_snapshot`) y al
lanzar una revancha/order select, para que el combate nuevo tenga su propio menú.

### 3.4 Medición del `CONTINUE?` nativo (1P)

Aunque el menú ya no aparece en 1P, se midió el flujo nativo para separar lo que
hace el juego de lo que hacía el hack. Con moneda en el 18120 y START en el
18140:

```text
0x0304 (18112) → 0x0305 (18144) → 0x0301 (18330) → 0x0302 (18847)
```

y la ficha pasa de 1 a 0. Sin START, el juego llega a `0x0306`. Eso es
comportamiento del juego, no del menú.

## 4. Random select

A y B restauran el equipo ya resuelto en el snapshot; **no vuelven a tirar el
random**. Es coherente con el diseño actual («A: mismos personajes, mismo orden»;
«B: mismo equipo, cambiar orden/líder»), pero se documenta como limitación:

- el snapshot se toma al entrar al combate, cuando el random ya se resolvió;
- no se ha localizado la marca de «slot random» de `0x0301` ni su tirada;
- C solo se aplica en 2P y sigue el router original; en versus va a `0x0302`.
  En arcade 1P el menú no aparece, así que C no interviene.

Si se quiere re-tirar en la revancha, hace falta medir `0x0301` y guardar la
marca antes de resolverla. Queda para M2.

## 5. Reproducción

Versus (revancha con ficha y victoria):

```sh
KOFXI_DECRYPTED_DIR=$PWD/decrypted KOFXI_CHEATS=rematch KOFXI_REMATCH_TRACE=1 \
KOFXI_RAM_TRACE=8C27CBB8:8C27CBF4:/tmp/wins.bin \
python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/rematch-menu-votes.toml --headless \
  --out artifacts/rematch-ko-feasibility/win-fixed2 \
  --binary build/recomp-docker/games/kofxi/kofxi_boot
```

Arcade 1P (el menú no debe abrirse):

```sh
KOFXI_ARCADE_REPLAY_INPUTS=artifacts/arcade-runs/r01-manual-20261109-02/inputs.csv \
KOFXI_ARCADE_CAPTURE_DIR=/tmp/arcade-1p-gate \
KOFXI_CHEATS=rematch KOFXI_REMATCH_TRACE=1 KOFXI_REMATCH_KO_TRACE=1 \
build/recomp-docker/games/kofxi/kofxi_boot \
  --config recomp/games/kofxi/kofxi.toml --no-audio --rtc-seed 1 \
  --max-frames 6200 --flash /tmp/console-flash.bin
```

Salida esperada: `handler-0308 sin menu (1P/CPU) human=1/2` y
`0x0308 (5704) → 0x0302 (5986)`, sin `menu open`.

Para medir el `CONTINUE?` nativo (sin menú), el input del replay se modifica con
una moneda (`0x800`) en 5000-5007, START (`0x8`) en 18140-18147 y A de P2
(`0x4`) en 5710-5717; con `--max-frames 19200` se observa
`0x0304 → 0x0305 → 0x0301 → 0x0302` y la ficha 1→0. El replay base está en
`artifacts/arcade-runs/r01-manual-20261109-02/`.

## 6. Límites

- Todo es headless; la ventana de macOS del usuario no se midió aquí.
- El replay de arcade es una grabación del recomp, no del original.
- No se acreditó equivalencia C-vs-SH-4 ni se probó hardware.
- El flag real de `COIN SETTINGS → GAME MODE FREE PLAY` sigue sin localizar.
- La re-tirada de random no está implementada.
- La segunda revancha consecutiva y el draw/derrota por `0x0304`/`0x0306` sin
  pasar por `0x0308` no se re-midieron en esta sesión.
