# Por qué el versus de K' no arranca (y cómo se desbloquea) — 20-oct-2026

> Diagnóstico del bloqueo que impedía medir el dash de K' en headless. La
> causa **no** es un bug de la entrada de K': es que **el reloj de ronda se
> agota durante la fase de selección**, antes de que exista pelea.

## El mecanismo

El motor tiene tres piezas:

| pieza | dirección | qué hace |
|---|---|---|
| arranque de ronda | `fn_8c0ca158` (`0x8C0CA158`) | pone el reloj de ronda a **99** (`0x8C27CB78 = 99`) |
| actualización del reloj | `fn_8c0a7964` (`0x8C0A7964`) | lo decrementa 1 cada ~93 frames; al desbordar, `0x8C0A7C7C` pone el bit `0x00040000` de `0x8C35BF24` |
| tarea TimeOver | `0x8C0CB596` | consume ese bit y **cierra la ronda** |

Con eso, el reloj dura `99 s × 93 frames = 9207 frames`. Si la pelea no ha
empezado cuando el reloj llega a cero, la ronda se cierra en el mismo instante
en que empieza.

## La medición

Con la sonda del reloj (`KOFXI_UNI_CLOCK_TRACE=1`, nueva) se ve el reloj y su
flag frame a frame desde el arranque:

| | reloj a 99 | pelea empieza | frames desde el arranque de ronda |
|---|---:|---:|---:|
| Kula (funciona) | frame 5475 | frame 6034 | **559** |
| K' (no funcionaba) | frame 5474 | frame 15328 | **9854** |

**9854 > 9207**: con K' el reloj se agota **647 frames antes** de que empiece la
pelea. El bit de fin por tiempo ya está puesto cuando la ronda arranca, y la
tarea TimeOver cierra la pelea en el frame 123 (los dos jugadores entran en la
acción 266 y desaparecen).

La causa del retraso está en la escena 771 (la de la ronda): con K' dura **9294
frames más** que con Kula. Con la traza de disponibilidad
(`KOFXI_VERSUS_READINESS_TRACE=1`) se ve que el P1 de K' entra en la **acción
216** en el frame 5700 y **se queda ahí hasta el 15180**, mientras que con Kula
el P1 pasa por la 256 y sale en 300 frames.

## El desbloqueo

El arnés ya tenía un control de reloj (`[[clock]]`), pero sólo se aplicaba
**durante la pelea**, que es justo cuando ya no sirve. Se ha ampliado:

- `[[clock]]` acepta `boot_at`: un frame **absoluto de invitado** desde el que
  el control empieza a aplicarse, también en la fase de selección. Sólo se
  escribe cuando el reloj ya vale el valor pedido (antes del arranque de ronda
  vale 0, y escribirlo impediría que la ronda lo pusiera a 99).
- `[[flags]]` (nuevo) limpia bits de la palabra de banderas `0x8C35BF24`; con
  `clear = 0x40000` quita el bit de fin por tiempo.

```toml
[[clock]]
at = 0
value = 99
hold = 1
boot_at = 5400

[[flags]]
at = 0
clear = 0x40000
```

Con esto la pelea **arranca**: los dos jugadores entran en la acción 266 (la
entrada) en el frame 40 de pelea y la ronda dura 142 frames en vez de cerrarse
al instante. El reloj se sostiene a 99 (`clock_real=99`, `timeover=0`) y el
bit de fin por tiempo se limpia en el frame 15239.

## Lo que queda

La pelea sigue terminando en el frame 142 de pelea: **los dos objetos de
luchador desaparecen a la vez** (el muestreo pasa de `char_id 27 / 1` a
`255 / 65535`) y la escena salta a la transición de fin de ronda (50529030) en
el frame 168. Con Kula la pelea llega al frame 200 sin que eso ocurra.

O sea: el reloj era el primer obstáculo (y el que shutkeaba el versus entero),
pero hay un **segundo** motivo por el que la ronda con K' no llega a ser una
pelea. Pistas:

- con K' ambos luchadores entran en la acción 266 (la entrada) en el frame 40
  de pelea, y Kula **nunca** entra en ella;
- con K' el P1 ya se había quedado atascado en la acción 216 durante 9480 frames
  en la fase de selección: la misma acción, el mismo comportamiento;
- la acción 216 usa `sec4 141` / `anim 226` (31 frames, 404 ticks) y la 266 usa
  `sec4 190` / `anim 344`; en ambos casos el **número de frames de la animación
  es el del UNI de cada personaje**, así que una animación de K' con un frame
  que no avanza explicaría que la acción no termine.

Siguiente paso: instrumentar el cursor de animación (`object+0x2A4`) y el
puntero de animación (`object+0x200`) del luchador de K' durante la acción 216
para ver si el frame avanza. La sonda UNI ya publica `anim` y `frame_word` en
sus eventos; falta poder leer el luchador durante la fase de selección (hoy
`active_bases()` no lo encuentra porque filtra por `facing`).

## Herramientas

```bash
# el reloj de ronda y su flag, frame a frame desde el arranque
KOFXI_UNI_CLOCK_TRACE=1 python3 scripts/run_recomp_versus.py \
    --headless --scenario s.toml --uni-probe fs_extracted/0058_001B.UNI \
    --uni-first 0 --uni-last 199 --out artifacts/versus/x

# por qué la pelea no está lista
KOFXI_VERSUS_READINESS_TRACE=1 python3 scripts/run_recomp_versus.py \
    --headless --scenario s.toml --out artifacts/versus/y
```
