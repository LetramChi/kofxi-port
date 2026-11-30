# Cuántos frames tiene la caja de ataque activa (y por qué la cancelabilidad
# depende de eso) — 20-oct-2026

> Aclaración de lo que se ve en el visor (crouch D) y del estudio de ventanas
> de cancelación. La pregunta era si los "3 sets de activos" del crouch HK
> explican la cancelabilidad.

## Lo que son los slots activos

El `hitbox_active` de un frame es una máscara de 8 bits, uno por slot:

| slot | tipo | ejemplo (crouch HK de K', frame 6/12) |
|---:|---|---|
| 0 | **attack** | activo, pero **heredado** de los frames 4 y 5 |
| 1 | grab | inactivo |
| 2 | vulnerable | activo (caja del cuerpo) |
| 3 | vulnerable | activo (caja del cuerpo) |

O sea: los "3 sets de activos" del crouch HK de K' son **una caja de ataque y
dos cajas de cuerpo**. Las dos de cuerpo (vulnerable) no tienen nada que ver
con la cancelación.

Lo que sí cuenta es el **slot 0** y **cuántos frames lo tienen activo**.

## Los frames con caja de ataque activa, por personaje

Estático, sobre la acción 99 (crouch HK) de los 40 personajes:

| frames con slot 0 activo | personajes |
|---:|---|
| 1 | 22 (ash, shen-woo, terry, kim, ryo, yuri, b-jenet, gato, ralf, clark, whip, kula, maxima, kyo, iori, shingo, gai, hayate, adelheid, silber, elisabeth, duo-lon) |
| 2 | 5 (benimaru, duck-king, king, jyazu, magaki) |
| 3 | 2 (**k-prime**, shion) |
| 4 | 1 (oswald) |
| 0 | 1 (tizoc: su actionID 99 no es el crouch HK) |

Detalle de los que se apartan de 1:

| personaje | frames con slot 0 activo | frames que lo definen | índices |
|---|---:|---:|---|
| benimaru | 2 | 1 | 4, 5 |
| duck-king | 2 | 2 | 3, 7 |
| king | 2 | 1 | 3, 4 |
| jyazu | 2 | 1 | 3, 4 |
| magaki | 2 | 1 | 5, 6 |
| **k-prime** | **3** | 2 | 3, 4, 5 |
| shion | 3 | 3 | 2, 7, 11 |
| oswald | 4 | 2 | 3, 4, 8, 9 |

K' es exactamente el caso que se vio en el visor: define la caja de ataque en
los frames 4 y 5 (1-based) y en el 6 sigue **heredada**, de modo que el slot 0
sigue activo tres frames.

## Corrección (21-oct-2026): la categoría de caja es la del motor, no la de PS2

La tabla de arriba cuenta "el slot 0 activo", pero el ETL decidía qué caja es
ofensiva con la tabla de **PS2** (`BOXTYPES`, de `lua/game/pcsx2/kof_xi/`), que
**no es la del motor de Dreamcast**.

La tabla del motor vive en RAM, en `0x8C12C114` (256 bytes, índice =
`box_id`), y se puede leer de una captura real. Sus diferencias con la de PS2:

| `box_id` | tabla de PS2 (la que usaba el visor) | tabla del motor (DC) | efecto |
|---|---|---|---|
| 0x01-0x06 | `vulnerable` / `counterVuln` (tres tipos) | **categoría 1** (cuerpo) | el motor las agrupa: el handler del atacante devuelve −1 y **nunca** inician contacto |
| 0x6E | `attack` | **categoría 7** | el handler también devuelve −1: **no puede golpear** |
| 0x20-0x60 | `attack` | categoría 8 | sí puede golpear |

Es decir: la etiqueta de PS2 marcaba **7.080 cajas** como `attack` que el motor
no puede usar, y separaba las cajas de cuerpo en tres tipos que el motor
trata como uno solo.

**Medido:** con la etiqueta de PS2, 12.691 frames de 173.471 salían marcados
como ataque sin serlo; con la categoría del motor son **7.038**.

La tabla del motor está ahora en `src/pal_uni_parser.py`
(`MOTOR_BOX_CATEGORY`, `motor_box_can_hit`) y el ETL la usa para
`attack_active`. La etiqueta *textual* que se ve en el visor se conserva (es
útil para leer), pero ya no decide nada.

### La ventana de ataque, en ticks y en frames

Con la categoría correcta, los frames con caja de ataque activa por normal
(los 40 personajes) quedan así:

| personaje | 88 | 89 | 90 | 91 | 92 | 93 | 94 | 95 | 96 | 97 | 98 | 99 |
|---|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| Ash | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 2 | 1 | 1 | 1 |
| Oswald | 1 | 1 | 1 | 1 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 4 |
| Shen Woo | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 2 | 1 | 3 | 1 |
| Ralf | 2 | 2 | 1 | 2 | 2 | 2 | 1 | 1 | 1 | 1 | 2 | 1 |
| **K'** | 1 | 1 | 1 | 1 | 1 | 1 | **3** | **3** | 2 | 1 | **3** | **3** |
| Kula | 2 | 2 | 1 | 1 | 3 | 2 | 2 | 3 | 1 | 2 | 3 | 1 |

**K' tiene 3 frames de caja de ataque en sus cuatro golpes pesados** (94 close
HP, 95 HP lejos, 98 HK lejos, 99 crouch HK) y 1 en los ligeros. El resto del
roster va de 1 a 2, y sólo Oswald llega a 4 en el sweep.

En ticks, la diferencia es aún mayor porque **las duraciones también** son
distintas: el close HP de K' dura 4+4+4 = 12 ticks con la caja activa (dos
frames que la definen y uno heredada), mientras que el de Ash dura 2.

Ésa es la respuesta a por qué K' cancela tan tarde: su ventana de ataque es
tres veces más larga en frames y seis veces más larga en ticks que la de
Ash, y el motor sólo permite cancelar mientras el frame actual tiene caja de
ataque activa.

## Por qué esto es la cancelabilidad

El motor marca en `state+0x18` el bit `0x80` mientras el frame actual tiene
caja de ataque activa (es lo que encontró el estudio de ventanas de
cancelación: "el bit `0x80` de `state+0x18` marca los frames con caja de
ataque del crouch D en casi todo el roster"). La regla de cancelación es:

1. **el frame actual todavía tiene caja de ataque** (bit `0x80` de
   `state+0x18`), y
2. la **clase de contexto** de la acción origen y destino es compatible
   (`uni_action_cancel_classification`, `0x8C07EE94`).

La condición 1 es lo que acabamos de tabular: la ventana de cancelación dura
tanto como los frames con caja de ataque activa, y por eso el estudio decía
"casi todo el roster" (22 personajes tienen un único frame, y los demás tienen
2-4).

La condición 2 ya se puede comprobar **estáticamente** para los 40
personajes: la clase por acción sale del propio UNI (ver
[`uni-combat-tables-static-2026-10-20.md`](uni-combat-tables-static-2026-10-20.md))
y ya está publicada en el webapp como `context_class` de cada acción.

Consecuencia práctica: **K' tiene la ventana de cancelación del crouch HK más
larga que la mayoría del roster** (3 frames con caja de ataque frente a 1), lo
que encaja con que su dash sea un tema de estudio: es un personaje con
ventanas de cancelación más amplias de lo habitual.

## El nibble 2 de los extras de Sec10

De paso, el "extra" del último frame del crouch HK de Kula (`xflags 0x0021`,
bytes `06 00`) es el **nibble 2**, que estaba pendiente en el censo de
extras. Caracterizado en todo el corpus:

- 3824 frames en 40 personajes;
- el valor es un `s16` y **el 95 % de los valores son pares** (8, 2, −2, 16,
  −8, −16, 4, 0, 6…), lo que encaja con una unidad de mundo de 2 píxeles;
- el handler es `0x8C0839E8`, que escribe en el mismo grupo de campos que los
  nibbles 1 y 3.

El ETL lo expone como `velocity` (el bit `0x20` de `xflags` lo selecciona), pero
la nota de extras advertía justo de no llamarlo "velocidad" sin evidencia: lo
correcto es **un parámetro de desplazamiento en unidades de 2** (el mismo
factor ×2 con el que el visor convierte las cajas a world units). Queda
pendiente el **nibble 5** (2749 frames; el 94 % con valor 0 y el resto
múltiplos de 4, lo que apunta a un índice más que a un desplazamiento).
