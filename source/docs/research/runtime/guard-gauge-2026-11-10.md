# Guard Gauge: bloqueo, recuperación y guard crush (10-nov-2026)

**Alcance:** validar la guard gauge oculta (112), su coste al bloquear, la
recuperación, el guard crush y el RNG del coste. Datos del recomp.

## Respuesta corta

- La gauge es el campo **`guard`** del slot: `team + 0x150 + slot*0x20 + 0x0A`;
  empieza en **112**.
- Al bloquear baja (Ash 95 contra Oswald: **112 → 102**, −10); no toca vida ni
  stun.
- Recupera **+1 cada ~36-37 frames** (~0.6 s) mientras no bloquea.
- A **0** ocurre el **guard crush**: el defensor entra en la acción **292**
  durante **45 frames** (35F abiertos + ~10F de hitstop), sin perder vida ni
  stun, y la gauge **resetea a 112**.
- **RNG del coste:** con semillas 1/2/3 el mismo bloqueo dio **10** las tres
  veces. En este build el coste es determinista; el ±0..−2 del dato original
  no se reproduce.

## Bloqueo normal

Receta: Ash camina, Oswald mantiene su espalda (`right`, que para P2 es atrás)
y Ash golpea con el HP cercano (`b`, acción 95).

| Frame | P2 acción | Guard | Vida | Stun |
|---:|---:|---:|---:|---:|
| 103 | 47 (guardia) | 112 | 112 | 112 |
| 112 | 48 (empuje) | 112 | 112 | 112 |
| 113 | 49 | **102** | 112 | 112 |

El coste visible es **10**. El acumulador interno es `trunc(campo 0x09 del
ataque × resistencia del receptor / 100)`; para Ash 95 (A=12) contra Oswald
(resistencia 99) da 11.88 → 11, y el medidor visible es acumulador + 1 → 10.
La **resistencia de guard crush** es el campo 0x04 del receptor; el FAQ da los
valores 90-100 por personaje (Oswald 99, Malin 97, etc.).

## Recuperación

Tras el bloqueo, sin volver a bloquear:

| Frame | Guard |
|---:|---:|
| 113 | 102 |
| 150 | 103 |
| 186 | 104 |
| 223 | 105 |
| 259 | 106 |
| 296 | 107 |

**+1 cada ~36-37 frames**. La gauge no recupera mientras bloquea.

## Guard crush

Con la gauge forzada a 1 (poke de host en el campo de guard de P2), el bloqueo
la lleva a 0:

- P2 acción **47/48** (guardia/empuje) y en el frame del bloqueo entra en
  **292** (guard crush).
- La acción 292 dura **45 frames** (f113–f157): los ~35F abiertos después del
  hitstop + el hitstop.
- Vida y stun siguen en **112**; no hay daño.
- La gauge **vuelve a 112** en el mismo frame del crush.

## RNG del coste

Tres corridas con `seed = 1/2/3`, mismo Ash 95 vs Oswald, mismo frame:

| Semilla | Guard antes | Guard después | Coste |
|---:|---:|---:|---:|
| 1 | 112 | 102 | **10** |
| 2 | 112 | 102 | **10** |
| 3 | 112 | 102 | **10** |

No se observa el **+0..−2** que menciona el dato original. O bien el recomp no
modela ese término, o el rango se refiere al valor listado de la página del
personaje (12 → 10 es −2) y no al acumulador determinista. Queda como
discrepancia a revisar en el original.

## HP-bar flash

El FAQ dice que la barra de vida parpadea en rojo cuando faltan **2-3 ataques
fuertes** para el crush, y más rápido cuanto más cerca. Con un coste de ~10 por
fuerte, eso sitúa el aviso alrededor de **guard 20-30**. No se ha hecho la
prueba visual (hace falta render); queda pendiente el umbral exacto y si hay
dos velocidades de parpadeo.

## Límites

- Un atacante (Ash), un defensor (Oswald) y un normal (acción 95); el coste
  depende de la resistencia del receptor (FAQ 90-100) y del campo 0x09 del
  ataque.
- El guard crush se forzó con un poke de host; el reset a 112 y la acción 292
  son del motor.
- La prueba es del recomp, no del original.

## Artefactos

- Escenarios: `recomp/scenarios/guard-block.toml` (bloqueo normal) y
  `recomp/scenarios/guard-crush.toml` (poke a 1 y crush).
- El poke usa frame absoluto de invitado (`KOFXI_RAM_POKE=8C27CEA6:1:16@5968`);
  el frame de pelea equivalente depende del `ready`.
