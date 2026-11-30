# Diferencial C vs guest: el recom reproduce el juego bit a bit (21-oct-2026)

> El recom sustituye código del guest por su versión en C. Cada sustitución
> es un punto donde el recomp puede divergir del juego original, y como la C
> se ejecuta *en lugar de* la del guest, un error de transcripción **no se ve
> en el resultado**: sólo en la verdad.
>
> Con `KOFXI_C_FUNCS=none` el recom arranca en **baseline sólo guest**: no
> sustituye nada y corre el SH-4 del propio juego. Comparando las dos
> pasadas del mismo escenario se obtiene el diferencial.
>
> Resultado: **24 escenarios, RAM completa idéntica (0 bytes distintos de
> 16 MiB)**, con 37 sustituciones en C activas.

## 1. La herramienta

`scripts/diff_c_overrides.py` lanza el mismo escenario en los dos modos y
compara:

- los **acumuladores de combate** que escribe el guest (`health`, `stun`,
  `guard`): donde se ve el daño y el hitstun;
- el **estado observable por frame** de los dos luchadores (acción, x, vida,
  stun, guardia);
- y, con `--ram`, la **captura completa de 16 MiB** de la RAM del juego al
  final del combate.

```bash
python3 scripts/diff_c_overrides.py --case ralf_b --ram
python3 scripts/diff_c_overrides.py --all --ram
```

La comparación de la RAM entera es la fuerte: cualquier byte distinto es una
divergencia real de comportamiento, y la dirección dice dónde.

## 2. La matriz

Los casos varían personaje atacante, defensor, botón, distancia, salto,
agacharse y si el defensor lo lleva la IA (que es lo que enciende la cadena
de *requests* del guest).

| caso | atacante | defensor | botón | extra |
|---|---|---|---|---|
| `ralf_b` | Ralf | Oswald | `b` (close HP) | — |
| `ralf_c` | Ralf | Oswald | `c` | — |
| `ralf_a` | Ralf | Oswald | `a` | — |
| `ralf_x` | Ralf | Oswald | `x` | — |
| `ralf_y` | Ralf | Oswald | `y` | — |
| `terry_b` | Terry | Shingo | `b` | — |
| `ash_b` | Ash | Shen Woo | `b` | — |
| `ash_x` | Ash | Shen Woo | `x` | — |
| `kyo_b` | Kyo | Iori | `b` | — |
| `kyo_c` | Kyo | Iori | `c` | — |
| `iori_b` | Iori | Duo Lon | `b` | — |
| `king_b` | King | Kim | `b` | — |
| `duo_lon_b` | Duo Lon | Duck King | `b` | — |
| `shingo_a` | Shingo | B. Jenet | `a` | — |
| `con_ia` | Ralf | Oswald | `b` | defensor con IA |
| `saltar` | Ralf | Oswald | `b` | atacante salta antes |
| `agacharse` | Ralf | Oswald | `a` | atacante se agacha |
| `lejos` | Ralf | Oswald | `b` | 12 pasos de aproximación |
| `agarre` | Ralf | Oswald | `a` | LP+LK a la vez (agarre) |
| `super` | Ralf | Oswald | `b` | motion 623 + botón (super, 2 golpes) |
| `dash` | Ralf | Oswald | `b` | motion 236 (dash) |
| `salto_golpe` | Ralf | Oswald | `b` | salto + botón |
| `abajo_golpe` | Ralf | Oswald | `b` | agachado + botón |
| `tras_salto` | Ralf | Oswald | `b` | salto y caída + botón |

## 3. El resultado

**24/24 con la RAM completa idéntica: 0 bytes distintos de 16 MiB.**

Los acumuladores también coinciden en todos los casos (daño y hitstun
idénticos, includedo el caso de dos golpes y las escrituras de guardia), y las
400 muestras por frame de los dos luchadores coinciden en cada uno.

Ejemplos:

```text
ralf_b   OK  acumuladores C=[('health',-13),('stun',-15),…]  guest=[('health',-13),('stun',-15),…]
super    OK  acumuladores C=[('health',-28),('stun',-7),…]   guest=[('health',-28),('stun',-7),…]
```

El caso del **super** es el que más rutas nuevas toca: dos golpes (−28 y las
escrituras de guardia), el motion 623 y el propio estado de la película.

## 4. Qué queda probado y qué no

**Probado**: las 37 sustituciones en C que están activas en el arranque por
defecto reproducen el comportamiento del guest en la ruta de combate, sin una
sola diferencia en la RAM. En particular, el **daño y el hitstun del recomp
son los del juego**: el "5 de Gato" del original
([`damage-fidelity-vs-original-2026-10-21.md`](damage-fidelity-vs-original-2026-10-21.md))
no es un artefacto de la C.

**No probado**:

- El baseline sólo guest usa el **mismo binario**: no contrasta el guest
  recompilado contra el *original* (el DC en Flycast). Eso sigue necesitando
  la máquina con display.
- La matriz no cubre todo lo que se puede hacer en una pelea: cancelaciones,
  proyectiles, el reloj de ronda, los round-ends. Cada caso nuevo es un caso
  más del script.
- La comparación es de la RAM en un frame (el 150 de la pelea). Un divergencia
  que se cancelara sola antes de ese frame se escaparía; con el estado por
  frame de los dos luchadores como segunda red, el riesgo es bajo pero no
  nulo.

## 5. El siguiente paso obvious

El diferencial es barato y la lista de sustituciones es larga (37). Lo
natural es **ampliar la matriz hasta que algo salte**: cada caso nuevo que
se ejecute con `--ram` es una comprobación gratis de fidelidad de la C.

Y al revés: si alguna vez aparece una diferencia, la dirección da el
candidato y el resto de sustituciones se pueden activar a una por una
(`KOFXI_C_FUNCS` acepta nombres sueltos) para localizar la culpable.

## Nota de método

Todas las measurements son del **recomp**. El "guest" de la columna es el
SH-4 recompilado, no el DC original: el contraste es de **implementación**
(C contra el código recompilado), no de **equivalencia de máquina**.
