# El bloqueo, por fin medido (21-oct-2026)

> Corrige la nota `block-damage-blockstun-2026-10-21.md`: el bloqueo **sí es
> alcanzable** en el arnés. Lo que no funcionaba era la **receta**: el
> defensor sujetaba `left`, que en pantalla es **hacia** el atacante, y además
> estaba demasiado lejos.
>
> Con la receta correcta se mide:
>
> | | bloqueo |
> |---|---|
> | daño | **0** |
> | stun | **0** (no se toca) |
> | medidor de guardia | **baja** (112 → 109 en el caso medido) |
> | reacción del defensor | acción **39** (guardia de pie) → **41** (empuje) → **40** |

## 1. La receta

Tres cosas a la vez:

1. **El defensor mantiene su espalda**: para el jugador 2 (que está a la
   derecha de la pantalla) es `right`. El `left` lo hace *caminar hacia el
   atacante*, y así no bloquea: es un golpe normal.
2. **El atacante se acerca** hasta la distancia de un normal cercano
   (~67 px).
3. **La ventana del input del defensor cubre el contacto**: si la suelta
   antes, el motor se queda sin guarda y el golpe entra.

```bash
python3 scripts/measure_block.py --attacker ash --defender oswald
```

El escenario que funciona (Ash contra Oswald, botón `a`):

```toml
[[actions]]              # el defensor mantiene la espalda
player = 2
at = 94
frames = 16
buttons = ["right"]

[[actions]]              # el atacante se acerca (21 pasos)
player = 1
at = 55
frames = 2
buttons = ["right"]
# ... repetido 21 veces ...

[[actions]]              # y golpea
player = 1
at = 100
frames = 4
buttons = ["lp"]
```

La ventana importa: con `at = 94, frames = 8` el golpe todavía entra; con
`frames = 16` o más, el defensor entra en guarda y **el golpe no aterriza**.

## 2. Lo que se ve

```text
--- secuencia del defensor ---
   f 5990 act=   0 x= 928 vida=112 stun=112 guardia=112
   f 6087 act=   2 x= 933 vida=112 stun=112 guardia=112   (caminando atrás)
   f 6093 act=  39 x= 961 vida=112 stun=112 guardia=112   <- guardia de pie
   f 6100 act=  41 x= 961 vida=112 stun=112 guardia=109   <- empuje, la guardia baja
   f 6119 act=  40 x=1020 vida=112 stun=112 guardia=109
   f 6120 act=   0 x=1020 vida=112 stun=112 guardia=109
   f 6137 act=   0 x=1020 vida=112 stun=112 guardia=110   (se recupera)
--- acumuladores que escribe el guest ---
   f 6099 guard   -4
```

Y la traza del cálculo de daño:

```text
kofxi damage components: base=0 parameter_byte=100 ... category=2
kofxi damage trace: ... record_index=0 category=2 ... effect=0
```

**El golpe bloqueado calcula el daño con `category = 2` y da 0**: el campo que
lee esa categoría (el 8) vale 0 en el registro, así que el efecto es 0 y **no
se toca ni la vida ni el stun**. Es exactamente lo que se vio en el original
(el rival entra en la acción 39 y la vida, el stun y la guardia se quedan en
112: en el original tampoco bajaba la guardia, aquí baja 3).

## 3. El coste de guardia

El guest escribe un valor **negativo** en el acumulador de guardia del actor
(`actor+0x4C4`) y el medidor visible baja una unidad menos. El valor sale de
`0x8C0A5464`, que es `trunc(A × B / 100)` con dos campos de dos registros
distintos. Identificados empíricamente:

```text
coste de guardia = trunc( campo 0x09 del ATAQUE × campo 0x04 del RECEPTOR / 100 )
```

El primer factor es el campo 0x09 (byte 8) del registro que usa la acción del
atacante, y el segundo el campo 0x04 (byte 5) del registro 1 del receptor
(99 en Oswald, Terry y Ryo; 100 en Gato, Kyo y Shen Woo).

**10/10 exactos:**

| atacante | defensor | acción | A (0x09 del ataque) | B (0x04 del receptor) | `A×B/100` | medido |
|---|---|---:|---:|---:|---:|---:|
| Ash | Oswald | 88 | 5 | 99 | 4.95 | **4** |
| Ash | Terry | 89 | 7 | 99 | 6.93 | **6** |
| Ash | Gato | 88 | 5 | 100 | 5.00 | **5** |
| Ash | Oswald | 94 | 11 | 99 | 10.89 | **10** |
| Ralf | Oswald | 89 | 8 | 99 | 7.92 | **7** |
| Ralf | Oswald | 95 | 12 | 99 | 11.88 | **11** |
| Terry | Oswald | 88 | 6 | 99 | 5.94 | **5** |
| Terry | Oswald | 94 | 12 | 99 | 11.88 | **11** |
| Kyo | Oswald | 88 | 5 | 99 | 4.95 | **4** |
| Kyo | Oswald | 94 | 11 | 99 | 10.89 | **10** |

Con lo que queda establecido:

- **depende del defensor** (el mismo golpe de Ash da 4 contra Oswald y 5 contra
  Gato) y **del ataque** (con Oswald, Ash 88 da 4 y Ash 94 da 10);
- el **medidor visible** es el acumulador + 1;
- el **daño del golpe bloqueado es 0** y el **stun no se toca**.

## 4. Qué cambia respecto a la nota anterior

La nota `block-damage-blockstun-2026-10-21.md` afirmaba que el bloqueo quita
un punto de daño (13 bloqueado contra 14 libre) y que el blockstun era el
campo `0x06` del atacante. Con la receta correcta:

- el **daño de un bloqueo es 0**, no "un punto menos";
- el **stun no se toca** (no hay blockstun en el acumulador del actor);
- los números 13 y 14 de aquella nota eran dos **golpes normales** distintos
  (acciones 94 y 95), no un bloque y un golpe.

La rama de bloqueo del guest (`0x8C0A55A4` modo 1) queda así:

```text
0x8c0a57a4: campo 11 del registro del atacante
0x8c0a57c2: (v + 3) >> 2              ; divide por 4 con redondeo
0x8c0a57d6: lo acumula en el registro del golpe
0x8c0a58aa: bsr 0x8C0A5464            ; el valor de la guardia -> frame+38
0x8c0a59f2: actor+0x4C4 += frame+38    ; el acumulador de guardia
```

Es decir: el modo 1 **no** pasa por `uni_combat_compute_damage_effect` (el daño
del golpe bloqueado es 0 por otra vía) y escribe el coste de guardia aparte.

## 5. Lo que queda abierto

- La **identificación de los dos campos dentro del código**: la fórmula
  empírica está cerrada (§3), pero saber *qué* registro y *qué* selector le
  pasa la rama de bloqueo a `0x8C0A5464` sigue sin estar exacto (el primer
  factor es un campo 0x09 del atacante y el segundo un 0x04 del receptor, y
  el código lee un «campo 2» y un «campo 9»).
- El **valor que el modo 1 acumula en el registro del golpe** (el `÷4` del
  campo `0x0B`): no se ha observado en qué contador acaba.
- Si el **medidor de guardia** que baja (3) y el **acumulador** (−4) son la
  misma magnitud en unidades distintas o dos cosas distintas.

## Herramientas

```bash
python3 scripts/measure_block.py --attacker ash --defender oswald
python3 scripts/measure_block.py --attacker ralf --defender oswald --button b
```

## Nota de método

Todas las capturas son del **recomp**. La receta se encontró buscando el
comportamiento en un capture viejo (`uni-evidence/runs/close-88-block-uni-probe`),
donde el defensor entraba en la acción 39, y se reprodujo después en el
arnés actual.
