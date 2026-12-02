# Bloqueo: block damage y blockstun medidos en runtime (21-oct-2026)

> **CORREGIDO el 21-oct-2026** — ver
> `damage-formula-runtime-2026-10-21.md` y, sobre todo,
> `block-medido-2026-10-21.md`: **el bloqueo sí es alcanzable** (la receta
> de esta nota sujetaba `left`, que es *hacia* el atacante, y a distancia
> demasiado larga). Con la receta correcta, un golpe bloqueado hace
> **daño 0, no toca el stun y baja el medidor de guardia**. El escenario de esta nota **no
> bloquea**: el defensor está en el lado derecho de la pantalla y "sostiene
> atrás" con `left`, que en pantalla es hacia el atacante (camina de x=928 a
> x=717). Todas las capturas están en **modo 0** (golpe), el bit 7 de
> `actor+140` —la marca de bloqueo del guest— nunca se pone, el medidor de
> guardia no se mueve y la reacción es la de golpe. Lo que se midió como
> "block damage" es **daño normal**, y el "13 contra 14" del A/B comparaba
> **dos golpes distintos** (acción 94 contra acción 95, porque la distancia
> cambia el normal que elige el atacante). El factor del receptor no es
> `uni_combat_receiver_scale` (vale 1.0 en todos los casos medidos): es el
> byte 0 del registro 1 del receptor multiplicado por un término aleatorio
> del LCG. Los **números** de esta nota son correctos como *daño normal*; la
> *interpretación* de bloqueo no lo es.

> Cierra el frente que estaba abierto desde el principio: la rama de bloqueo
> (`0x8C0A55A4` modo 1) no tenía **ninguna** captura de bloqueo con contacto
> real. Ya hay tres.

## Cómo se consigue el bloqueo

El arnés (`scripts/run_recomp_versus.py`) admite acciones para los **dos**
jugadores. El truco es sencillo: el defensor **sostiene atrás** (`left`) desde
antes del golpe, y el atacante se acerca con toques a la derecha y golpea.

```toml
[[actions]]
player = 2
at = 40
frames = 120
buttons = ["left"]      # el defensor bloquea

[[actions]]              # el atacante se acerca
player = 1
at = 55
frames = 3
buttons = ["right"]
# ... y golpea
[[actions]]
player = 1
at = 76
frames = 4
buttons = ["hp"]
```

El bloqueo se ve en el muestreo del versus: el defensor entra en la acción
**305** (reacción de golpe) y **pierde vida**.

## Lo medido

Tres capturas con el close HP (acción 94) como golpe, y el resto de variables
controladas:

| atacante | hits del golpe | block damage por hit | block damage total | blockstun |
|---|---:|---:|---:|---:|
| Kula | **2** (seq 2 y 7) | **8** | 16 | 50 frames (dos reacciones) |
| Ralf | 1 (seq 4) | **13** | 13 | **30** frames |
| Shen Woo | 1 (seq 2) | **13** | 13 | **30** frames |
| Ralf → defensor **Terry** | 1 | **12** | 12 | **30** frames |

## 1. El block damage es el campo `0x02` del atacante

Medido contra el byte del registro de 18 bytes del atacante:

| atacante | campo `0x02` | medido | |
|---|---:|---:|---|
| Kula | 8 | 8 | ✓ |
| Ralf | 13 | 13 | ✓ |
| Shen Woo | 13 | 13 | ✓ |

**3/3 exactos.** Es el mismo byte que da el daño base del golpe (el campo 2
del registro es el "daño base" que ya se midió en
`uni-hitstun-static-2026-10-20.md`), leído por la rama de bloqueo **sin
escala**: el guest lo divide entre 4 (`shr` `shr` tras un `+3` de redondeo) en
`0x8C0A55A4` modo 1, pero ese camino es el del **efecto de stun**, no el del
daño de bloqueo.

## 2. El A/B bloqueado / sin bloquear

`scripts/compare_block_vs_hit.py` hace la comparación limpia: **el mismo
atacante, el mismo golpe y el mismo defensor**, sólo cambiando si el defensor
sostiene atrás.

```bash
python3 scripts/compare_block_vs_hit.py --attacker ralf --defender oswald --button b
```

| | block damage | reacción | duración |
|---|---:|---|---:|
| **bloqueado** | **13** | 305 | 30 frames |
| **sin bloquear** | **14** | 305 | 30 frames |

Los dos dan la misma reacción (305) y la misma duración. Lo que cambia es el
daño: **13 bloqueado frente a 14 sin bloquear**.

> **CORREGIDO**: el 13 y el 14 **no son el mismo golpe**. Con el defensor
> cerca (el del escenario "bloqueado", que camina hacia el atacante) el
> atacante elige la acción **94** (registro 12, campo `0x02` = 13); con el
> defensor lejos (el escenario "sin bloquear") elige la **95** (registro 13,
> campo `0x02` = 14). El bloqueo no quita ningún punto de daño: con el mismo
> golpe (botón `c`, acción 160) el daño es 15 en los dos casos.

## 3. El blockstun, leído de los acumuladores del guest

La sonda UNI registra las escrituras que el guest hace en los acumuladores de
combate del actor (`health`, `stun`, `guard`), con el PC y el contexto de la
fórmula. Con eso el A/B es limpio:

```bash
python3 scripts/probe_block_accumulators.py --attacker ralf --defender oswald --button b
```

| atacante | | health | stun |
|---|---|---:|---:|
| Ralf | **bloqueado** | **−13** | **−14** |
| Ralf | sin bloquear | −14 | −15 |
| Kula | bloqueado | −8 | −6 |
| Kula | sin bloquear | −11 | −15 |

(los valores son u16 con signo: 65523 = −13)

### El block damage

**Ralf bloqueado: −13**, que es exactamente el campo `0x02` de su close HP
(13). **Sin bloquear: −14**.

> **CORREGIDO**: el −14 no es "el mismo golpe con la escala del receptor": es
> **otra acción** (la 95, registro 13, campo `0x02` = 14). Y el −13 tampoco
> es exactamente el campo `0x02`: es `trunc(13 × (P + R) / 100)` con `P` el
> byte 0 del registro 1 del receptor (100 para Oswald) y `R` el término
> aleatorio del LCG (+4 en esa captura). Ver
> `damage-formula-runtime-2026-10-21.md`.

### Las dos fórmulas, verificadas 3/3

Con el golpe **bloqueado** (golpes de un solo hit, defensor Oswald):

| atacante | acción | `0x02` | damage medido | `0x06` | stun medido |
|---|---:|---:|---:|---:|---:|
| Ralf | 94 | 13 | **13** | 14 | **14** |
| Kula | 96 | 11 | **11** | 15 | **15** |
| Terry | 94 | 13 | **13** | 14 | **14** |

**9/9 exactos en las dos columnas**, con el close HP (acción 94, un solo
hit) de nueve personajes:

| atacante | `0x02` | damage medido | `0x06` | stun medido |
|---|---:|---:|---:|---:|
| Ralf | 13 | **13** | 14 | **14** |
| Terry | 13 | **13** | 14 | **14** |
| Iori | 12 | **12** | 14 | **14** |
| Kyo | 12 | **12** | 14 | **14** |
| Shen Woo | 13 | **13** | 17 | **17** |
| Gato | 12 | **12** | 14 | **14** |
| King | 12 | **12** | 14 | **14** |
| Shingo | 8 | **8** | 12 | **12** |
| B. Jenet | 8 | **8** | 6 | **6** |

(Kula con su close HP **no** es comparable, porque esa acción tiene **dos**
frames de ataque —seq 2 y seq 7— y el primer bloqueo ya consume el stun: da
−8/−6 bloqueado frente a −11/−15 libre. El barrido usa golpes de un solo
hit.)

O sea:

```text
block damage = campo 0x02 del atacante        (el daño base del golpe)
blockstun    = campo 0x06 del atacante        (el hitstun crudo, sin el -1)
```

El blockstun es por tanto **el hitstun del golpe tal cual**, con el
`0x06` crudo (el hitstun "de juego" es `0x06 - 1`, como se midió en
`uni-hitstun-static-2026-10-20.md`). El bloqueo **no** cambia el stun: lo que
cambia es **qué** se acumula.

### Por qué el "libre" no se puede comparar

El stun acumulado **sin** bloquear es 15 para Ralf y 12 para Kula, con los
mismos campos `0x06` (14 y 15). La diferencia es la **escala del receptor**,
que depende de la distancia y del alcance del golpe: en el caso libre el
atacante está más lejos y la caja del defensor se resuelve con otra escala.

> **CORREGIDO**: en el caso de Ralf la diferencia de stun (14 frente a 15) es
> otra vez la **acción distinta** (94 → registro 12, campo `0x06` = 14; 95 →
> registro 13, campo `0x06` = 15), no una escala del receptor. Y el stun
> medido coincide **exacto** con el campo `0x06` del registro de la acción,
> sin escalar. Ver `damage-formula-runtime-2026-10-21.md`.

Por eso el caso **bloqueado** es el bueno: el defensor está a distancia de
guardia, la escala es 1 y los números salen crudos.

**Atención**: el caso de Kula con su close HP **no** es comparable, porque
esa acción tiene **dos** frames de ataque (seq 2 y seq 7) y el primer bloqueo
ya consume el stun: da −8/−6 bloqueado frente a −11/−15 libre. Por eso las
conclusiones usan golpes de un solo hit. El barrido
(`scripts/sweep_block_stun.py`) permite elegir acción y botón.

### Lo que el 30 frames sí es

La reacción del defensor dura 30 frames en **ambos** casos (bloqueado y sin
bloquear), con la misma acción 305. Con Terry como defensor son 32. Así que
**los 30 frames son la duración de la acción de reacción**, no el blockstun.

## 4. Los 30 frames son la acción de reacción, no el blockstun

La reacción del defensor (acción 305, "Hitstun (reacción de golpe)") dura 30
frames con Oswald como defensor y 32 con Terry. Ese número:

- aparece igual **bloqueado y sin bloquear** (el A/B de arriba);
- **no** está en ningún campo del UNI (ni del atacante —sus campos
  0x02/0x03/0x09/0x0B dan 13/17/13/14 para Ralf— ni del receptor, cuyo
  registro 1 da 100/1/102 en los campos 0x00/0x08/0x0A);
- y no es el blockstun, que los acumuladores del guest miden como el campo
  `0x06` del atacante (14 para Ralf, 15 para Kula, 14 para Terry).

Es decir: la reacción dura 30 frames porque la **animación** de reacción dura
eso; el blockstun es el número de frames de aturdimiento, que va aparte.

De dónde sale la cadena de la rama modo 1:

```
0x8C0A55A4 (modo 1)
  -> 0x8C0A5378   : lee el campo 0x02 con 0x8C0A500C (el lector por categoría)
  -> 0x8C0A5464   : el efecto de stun; multiplica por 100.0f (constante en
                     0x8C0A54DC) el valor del selector 2 y lo suma al stun
```

El multiplicador es `100.0f` y el valor del selector 2 sale de la **tabla 1**
(la del receptor) con el byte 0x08, que en Oswald es **1**. El stun que se
suma es el del golpe leído con `0x8C0A5148` (el campo `0x09`).

## 5. Lo que queda abierto

- **Cerrado**: el block damage es el campo `0x02` del atacante y el blockstun
  es el campo `0x06` del atacante, los dos verificados **9/9** con capturas
  bloqueadas de un solo hit (Ralf, Terry, Iori, Kyo, Shen Woo, Gato, King,
  Shingo y B. Jenet).
  > **CORREGIDO**: el factor del receptor (con Kyo el mismo golpe hace 12 en
  > vez de 13) **no** es `uni_combat_receiver_scale`, que vale 1.0 en todos los
  > casos medidos. Es el byte 0 del registro 1 del receptor (Kyo 100, Terry 97)
  > multiplicado por un término aleatorio del LCG en [−4, +4]: con Oswald
  > `13 × (100+4)/100 = 13.52 → 13` y con Terry `13 × (97−2)/100 = 12.35 → 12`.
  > Ver `damage-formula-runtime-2026-10-21.md`.
- La **duración de la acción de reacción** (30 frames con Oswald, 32 con
  Terry) es un dato reproducible, pero es una propiedad de la animación, no del
  blockstun.
- La **duración de la acción de reacción** (30 frames con Oswald, 32 con
  Terry) es un dato reproducible y útil, pero es una propiedad de la
  animación de reacción, no del blockstun.
- Con K' el bloqueo **no** se produce: el mismo escenario deja al defensor con
  112 de vida y sin reacción. Su entrada al combate es más lenta y el golpe no
  llega a tiempo; el caso de K' necesita otro ángulo.

El **block damage** sí queda cerrado: es el campo `0x02` del atacante con la
escala del receptor, verificado 3/3 y con el A/B bloqueado/sin bloquear.

> **CORREGIDO**: la "escala del receptor" de la que se habla aquí es la de
> `damage-formula-runtime-2026-10-21.md` (el byte 0 del registro 1 del
> receptor por el término aleatorio del LCG), no `uni_combat_receiver_scale`.

## 6. El block damage **sí** depende del defensor

El mismo golpe (Ralf close HP) hace:

| defensor | block damage |
|---|---:|
| Oswald | 13 |
| Terry | 12 |

> **CORREGIDO**: no es `uni_combat_receiver_scale` (que vale 1.0 en todos los
> casos medidos, porque `parameter_class` = 0 y sale por el early-return). Es
> el byte 0 del registro 1 del receptor (Oswald 100, Terry 97) por el término
> aleatorio del LCG: Oswald `13 × (100+4)/100 = 13.52 → 13`, Terry
> `13 × (97−2)/100 = 12.35 → 12`. El término aleatorio depende del historial
> de la pelea, así que el mismo defensor puede dar 12 o 13 según el combate.

## Herramientas

```bash
# un bloque: el defensor sostiene atras y el atacante golpea
python3 scripts/measure_block_stun.py --attacker ralf --defender oswald --button b

# el A/B: el mismo golpe bloqueado y sin bloquear
python3 scripts/compare_block_vs_hit.py --attacker ralf --defender oswald --button b

# el A/B con los acumuladores del guest (health / stun / guard)
python3 scripts/probe_block_accumulators.py --attacker ralf --defender oswald --button b

# los campos de bloqueo de todos los personajes (estatico)
python3 scripts/measure_block_parameters.py /tmp/block.tsv
```

## Nota de método

Las tres capturas son del **recomp**, no del original. Lo que se afirma aquí es
que el valor del UNI y el valor medido coinciden; no dice nada sobre el
original, que sigue sin máquina con display.
