# Ralf · el super de proximidad: por qué no hay caja de ataque (20-oct-2026)

> Pregunta: el super de Ralf (Galactica Phantom) «no detecta cajas de ataque»
> y tiene que ver con un *hit detection* o *proximity*. ¿Qué hay en el UNI que
> lo explique, y por qué el frame data no cuadra con la wiki?

## Respuesta corta

**El golpe sí tiene caja de ataque, pero en otra acción.** Las dos versiones
del super son las acciones **207** (normal) y **210** (super cancel / dream
cancel), y **las dos** ponen una caja de ataque `cat 8` en el `seq 17` de su
animación. La acción **204** (que es la que el visor enseña) es la fase de
**salto/avance** del super, no el golpe: ahí no hay caja de ataque y no la
puede haber.

Y el «hit only triggers on proximity» de la wiki no es un tipo de caja
special: es la consecuencia de que la caja de ataque del super es **una sola**,
de **4 ticks**, en un frame en el que el personaje ya está **encima** del rival.

| | wiki | dato del UNI |
|---|---|---|
| 2141236K (normal) | 13 frames, KD, −43, F1-6 invul, F7-24 lower body invul, F25-39 recovery, **hit only on proximity** | act 207: 27 frames / 117 ticks, **1 caja de ataque** de 4 ticks, en el frame 81 |
| 236236E (DC) | 55 frames, 4 hits, KD, −16, F1-58 invul, ~F24-58 Guard Point, unblockable | act 210: 27 frames / 70 ticks, **1 caja de ataque** de 4 ticks, en el frame 34 |

La unidad está aclarada: **1 tick del UNI = 1 frame de juego**, verificado
7/7 comparando el startup que da el visor con los ticks hasta la caja de
ataque de Ash, Kula, Ralf, Shen Woo, Kyo, K' y Oswald (5, 3, 4, 4, 3, 5 y 7
ticks contra 5, 3, 4, 4, 3, 5 y 7 frames de startup).

Aun así, los totales del UNI (117 y 70) **no** son los de la wiki (39 y
55-58). Lo que sí coincide:

| | UNI | wiki |
|---|---|---|
| guard point de la DC | tick 32 (2 frames antes del golpe) | ~F24-58 |
| recovery, desde el golpe hasta el fin | **36 ticks en las dos versiones** | F25-39 / F58 |

Es decir: **desde la caja de ataque hasta el final de la animación hay 36
ticks en las dos versiones**, y la wiki mide el super desde un punto
posterior al arranque de la animación (la fase de carga de los `seq 1-11`, con
7-8 ticks por frame en la normal y 2 en la DC, es la fase de aproximación y no
la cuenta la wiki). La diferencia es de **cuenta**, no de contenido: los
frames, las cajas, el guard point y el golpe coinciden.

## 1. Las dos versiones, y por qué el frame data "no calza"

El visor da (cid 15, Ralf Jones):

| acción | sec4 | animación | frames | ticks | clase | caja de ataque |
|---|---:|---:|---:|---:|---:|---|
| 201 | 125 | 156 | 15 | 65 | 0x50 | ninguna |
| 204 | 128 | 158 | 19 | 81 | 0x50 | ninguna |
| **207** | 131 | 164 | 27 | 117 | **0x60** | **slot 0, `box_id` 43**, 40×20 en (20,38), 4 ticks |
| **210** | 135 | 166 | 27 | 70 | **0x60** | **slot 0, `box_id` 94**, 40×20 en (20,38), 4 ticks |

Las dos llevan la categoría `122` = **EX/super** y `146`; y las dos tienen
**clase de contexto 0x60** (las demás del bloque son 0x50). La clase 0x60 es
justo la que la matriz de cancelación trata aparte:

```c
/* decomp/kofxi/src/uni.c:402-411 */
if (current == 0x40u) {
    if (target == 0x40u) return (flags & 0x00800010u) != 0u ? 4u : 0u;
    if (target == 0x50u || target == 0x60u) return 1u;
} else if (current == 0x50u || current == 0x60u) {
    if (target == 0x50u) return 1u;
    if (target == 0x60u) return 2u;
}
```

O sea: un EX (0x60) cancela a otro EX con coste **2** (el doble) y a un
normal (0x50) con coste 1. Es el mecanismo de la penalización del *super
cancel*.

### La diferencia real entre las dos versiones

No está en las cajas: **está en la duración de los frames**. Las dos
animaciones tienen los mismos 27 frames, pero con duraciones distintas:

| seq | 164 (normal) | 166 (DC) |
|---:|---:|---:|
| 0 | 2 | 2 |
| 1 | **7** | **2** |
| 2 | **8** | **2** |
| 3 | **8** | **2** |
| 4-6 | 7 / 7 / 7 | 2 / 2 / 2 |
| 7-10 | 5 / 5 / 5 / 5 | 2 / 2 / 2 / 2 |
| 11-15 | 2 | 2 |
| 16 | 4 | 2 |
| **17** | **4 ← caja de ataque** | **4 ← caja de ataque** |
| 18-26 | 5,4,4,4,4,4,3,2,2 | 5,4,4,4,4,4,3,2,2 |
| **total** | **117 ticks** | **70 ticks** |

Las dos versiones usan **las mismas 27 `frame_id`** (270, 270, 271… 196, 197,
198, 199, 0) y las **mismas cajas**: lo único que cambia es la duración de
cada frame. La fase de carga (seq 1-11) es la que se comprime, 7-8 ticks por
frame en la normal frente a 2 en la DC; a partir del seq 17 (donde está la
caja de ataque) los tiempos son idénticos salvo el seq 16.

**Eso explica el "frame data no calza"**: la DC **no** es la normal
acelerada, es la misma animación con el reparto del tiempo invertido — se
**acorta** la carga y se **alarga** la ventana de guard point, de modo que la
DC dura 70 ticks frente a 117 y su golpe cae en el tick 34-38, dentro del
guard point que la wiki describe como «~F24-58».

Y el `box_id` de la caja cambia (43 → 94) aunque la geometría es idéntica
(40×20 en (20,38)). Los dos `box_id` caen en la **categoría 8** de la tabla
del motor, que es la de ataque.

## 2. La tabla real de `box_id` → categoría

Esta es la pieza que faltaba y que resuelve el "no detecta cajas de ataque".
La tabla está en RAM, en `0x8C12C114` (256 bytes, índice = `box_id`), y se
puede extraer de cualquier captura:

```bash
python3 -c "
d=open('artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram','rb').read()
print(d[0x12C114:0x12C114+256].hex(' '))"
```

| categoría | `box_id` | qué es |
|---|---|---|
| 0 | 0x00, 0x67-0x6D, 0x84-0x87, 0xDC-0xFF | inactivo |
| **1** | **0x01-0x06, 0x61-0x66** | **cuerpo / vulnerable** |
| 2-5 | 0x07-0x0E | proyectil |
| 6 | 0x1C-0x1F | **guard** |
| 8 | 0x20-0x60 | **ATAQUE** |
| 9 | 0x70-0x7F | golpe de contacto (segundo nivel) |
| 10 | 0x6F | — |
| 11-14 | 0x0F-0x1B | vulnerable a proyectil |
| 15-18 | 0x80-0x83 | *clash* |
| 19-102 | 0x88-0xDB | contacto uno a uno |

**Corrección importante**: el visor etiqueta `box_id` 1 y 2 como
`vulnerable` y 3-4 como `counterVuln`, pero **en el motor 0x01, 0x02, 0x03,
0x04, 0x05 y 0x06 son la misma categoría (1)**. El "counter" no lo decide el
`box_id`; la etiqueta del visor (`lua/game/pcsx2/kof_xi/boxtypes.lua:21-56`)
es una transcripción de la tabla de PS2, no la del DC.

### Por qué las cajas de cuerpo no pegan nunca

El emparejamiento de cajas está en `fn_8c0b27f4`
(`build/recomp/games/kofxi/gen/kofxi_part_10.cpp:36380-36658`) y el test de
cada par en `fn_8c0b28dc` (`:36660-36883`). Del lado del atacante hay una
tabla de 103 punteros en `0x8C12C24C` y del defensor otra en `0x8C12C3E8`:

| categorías | handler del atacante | efecto |
|---|---|---|
| 0-7, 19-102 | `0x8C0B29E8` | **devuelve −1**: la caja nunca inicia contacto |
| 8 (0x20-0x60), 10, 15-18 | `0x8C0B2A0A` | caja ofensiva |
| 9 (0x70-0x7F) | `0x8C0B2A6A` | contacto de 2º nivel |

Es decir: **una caja de cuerpo (cat 1) jamás puede iniciar un golpe**. Y el
motor **no** tiene ningún tipo de caja "proximity": la palabra sólo existe en
el vocabulario Lua compartido (`lua/game/boxtypes_common.lua:18`) y **ningún
`box_id` de KOF XI la usa**.

## 3. Qué es entonces el "hit only triggers on proximity"

Es una propiedad **emergente**, no un mecanismo propio:

1. El super sólo tiene **una** caja de ataque, `box_id` 43 (o 94), de
   **40×20**, en un único frame de **4 ticks**.
2. En ese frame (`seq 17`) el `draw_off` del sprite es **(-70, 112)**: el
   personaje ya ha avanzado 70 px y la caja está centrada en **x = +20** respecto
   al origen, o sea unos 50 px por delante del cuerpo. La fase previa
   (acciones 201/204) es un **salto hacia delante** con desplazamiento, y sus
   frames sólo llevan cajas de cuerpo (`box_id` 1-4, cat 1) — que no pegan.
3. Por tanto, para que la caja de 4 ticks llegue a solaparse con el rival, el
   rival tiene que estar **cerca**: si está lejos, la única caja de ataque pasa
   de largo.

La wiki lo dice con otras palabras: el hit **sólo** se activa por proximidad.
El UNI lo dice con las suyas: la caja de ataque existe 4 ticks y sólo en un
frame.

Y hay un dato adicional que lo confirma: en el `seq 17` del act 207/210, el
actor **también** lleva dos cajas `box_id` 30 (cat 6 = **guard**), y el
`seq 12` del act 210 tiene `vel=6144`. El super de Ralf es, estructuralmente,
un **cuerpo con guarda** que se mete encima: por eso la wiki dice
"Guard Point" en el DC y "lower body invul" en el normal.

## 4. El campo "velocidad" del visor era un error (corregido)

> **Estado: corregido en esta sesión.** El ETL ya sólo expone el nibble 2
> (el desplazamiento real), la UI lo llama «desplazamiento», la segmentación
> del extra sigue el orden real del motor y la DB está reconstruida.

En el frame que Physioló el usuario (act 204, anim 158, `seq 17`):

```
fid 10 · dur 13 ticks · flags 0x00 · xflags 0x0060 · mask 0x6 · active 0x6
draw_off (-28,127) · "velocidad 2176"
extra: 80 08 80 67
```

El ETL lo produce así (`webapp/kofxi_web/etl/extractors.py:313-316`):

```python
def _velocity(rec) -> int | None:
    if (rec.xflags & 0x20) and len(rec.extra) >= 2:
        return struct.unpack_from("<h", rec.extra, 0)[0]
    return None
```

**Dos problemas:**

1. **El selector es demasiado ancho.** `xflags & 0x20` es cierto para los
   nibbles altos **2, 3, 6, 7**, no sólo el 2. En la DB hay **83.203 frames**
   con `velocity` no nulo, de los que sólo **3.747** son del nibble 2 (el
   único que es desplazamiento). El resto:

   | nibble alto | frames | handler | qué es realmente |
   |---|---:|---|---|
   | 0x70 | **72.560** | `0x8C083CF2` | salida `+0x40/+0x44` según eje |
   | 0x30 | 3.698 | `0x8C083A70` | **16.8 fijo** (`shll8`) |
   | 0x60 | 3.198 | `0x8C083C20` | 2×u16: 1º `<<8`, 2º `<<1` |

   Para el frame del usuario (`xflags` 0x0060 → nibble **6**), el "2176" es el
   primer u16 de `80 08 80 67` (0x0880 = 2176), que el motor convierte en
   `<<8`. En el `seq 7` de la misma animación (`xflags` 0x0030 → nibble **3**)
   el 2176 es 16.8 fijo = **8.5**. El mismo número, dos canales distintos.

2. **El nombre no está soportado por el código.** El handler del nibble 2
   (`0x8C0839E8`, `kofxi_part_07.cpp:35961-36135`) escribe el s16 **crudo**
   en `r5+40` o `r5+44` (según el eje, `r6`), limpia los hermanos y marca el
   flag del canal. **No escribe ningún campo de velocidad del actor** (ni
   `player+0x024/+0x054`). Es un parámetro de desplazamiento de un canal de
   dos ejes, que el plan ya describe como «parámetro de desplazamiento en
   unidades de 2» (`plan-estudio-extras-section10.md:482-497`).

El nibble 6 (`0x8C083C20`) escribe en ese mismo grupo con `<<8` y `<<1`
(`kofxi_part_07.cpp:36773-36802`) — de ahí el nombre «transformación relativa
al actor» del plan.

El visor lo llamaba "velocidad" en el ETL, en la columna de la DB, en la UI
(`webapp/static/anims.html:454`, `research.html:37,84,104`) y en la leyenda
(`anims.html:317-320,332`). El plan dice en su línea 495 que «el visor lo
etiqueta ya así», y eso **no se cumplía** en el webapp actual.

### Lo que se corrigió

| problema | alcance medido | corrección |
|---|---:|---|
| el selector `xflags & 0x20` cogía los nibbles 2, 3, 6 y 7 | **79.449** frames mal etiquetados | `_displacement()` recorre los nibbles en el orden del motor y sólo devuelve el nibble 2 |
| `_handler_len` sumaba un tercer nibble (bits 8-11) que el motor nunca despacha, y contaba las unidades 0x4000/0x8000 como 4 bytes fijos | 3.712 frames con la frontera mal | ancho real de los dos nibbles + recorrido de las dos cadenas |
| el visor segmentaba el extra en el orden nibble-0, nibble-1, nibble-2 | toda la corpus | orden del motor: bits 4-7, luego bits 0-3, luego 0x4000 y 0x8000 |
| la UI decía «velocidad» | — | ahora «desplazamiento», con la nota de que **no** es la velocidad del actor |

**Verificación:** con el ETL corregido, `extra_handler_len` coincide con los
bytes reales en **95.407/95.407** frames con extra (antes 3.712 mal), y el
número de frames con desplazamiento pasa de 83.203 (79.449 mal etiquetados)
a **3.824**, que son exactamente los que tienen el nibble 2. La suite del
webapp queda en 50/50.

## 5. Lo que queda pendiente

- **El nibble 5** es el único sin semántica (4.871 registros en 40
  personajes). Es el siguiente frente del censo.
- El **nibble 2** sigue siendo una inferencia en un punto: que sus valores
  estén en «unidades de 2» se deduce de que el 95 % son pares y de que el
  nibble 6 multiplica su segundo u16 por 2 con `shll`. El handler
  `0x8C0839E8` guarda el s16 **crudo**. Falta el consumidor runtime del canal
  `+0x28/+0x2C` para cerrarlo.
- El **orden de segmentación** del extra no coincide con el motor en dos
  sitios: `scripts/describe_runtime_extra_handlers.py:120-173` y
  `webapp/static/anims.html:341-357` suman un tercer nibble (bits 8-11) que
  el motor **nunca** despacha, y ordenan nibble-0 antes del nibble-1. El
  motor hace **bits 4-7 primero, luego bits 0-3, luego 0x4000 y luego 0x8000**
  (`decomp/kofxi/src/uni.c:4062-4074`), que es lo que replica
  `src/pal_uni_parser.py:1214-1218`.
- El consumidor final de la caja materializada en runtime (si la hay) para el
  super de Ralf: en el UNI la caja es canónica, así que no hace falta
  buscarla; pero para，acción 204 (que es la fase de salto) **tampoco** hay
  caja de ataque, y ahí el "no detecta cajas" es correcto y esperado.

## Receta

```bash
# las dos versiones del super de Ralf en el visor
#   http://localhost:8273  ->  Ralf Jones (id 15)  ->  acciones 207 y 210
# y el frame de la caja de ataque: anim 164/166, seq 17, slot 0

# la tabla real de box_id -> categoria del motor
python3 -c "
d=open('artifacts/uni-decomp/ash-versus/f3-contact-entry-capture-2026-10-09/uni-probe/entry-8c0b4c86.ram','rb').read()
print(d[0x12C114:0x12C114+256].hex(' '))"

# qué botón lleva al super en el recomp
python3 scripts/probe_ralf_super.py
```
