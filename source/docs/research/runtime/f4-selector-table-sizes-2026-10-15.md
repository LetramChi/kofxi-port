# Los tres tamaños de tabla del selector de acción: cuáles se ejercitan de verdad

Fecha: 2026-10-15. Base de código: `9b1e451` (más el commit del lote de equipos, `1d5cac4`).

El plan pide generalizar el selector de acción a las ramas no recorridas por F3, «incluidos los otros
tamaños de tabla» (`docs/plans/plan-maestro-decomp-port.md:237-240`), y el registro de §8.8 de
`f4-input-command-classes-2026-10-11.md` afirmaba que **sólo el tamaño 21 estaba ejercitado**. Este
documento mide cuáles se ejercitan de verdad, con qué gate, y corrige esa afirmación.

## 1. Resumen

| tamaño | tabla | gate | ¿se ejercita en una corrida real? | evidencia |
|---|---|---|---|---|
| **21** | `0x8C12B3DC` | ninguna de las otras dos | **sí, siempre** | 10 786 selecciones en los 300 frames del barrido de input |
| **6** | `0x8C12B450` | `actor+0x494` bit 0 | **sí** | 226 selecciones, **los seis índices 0..5**, en el escenario de la celda `f4-input-sweep-ash-oswald` (aceptada en el corpus sin intérprete **y** en el de clang) |
| **8** | `0x8C12B430` | `actor+0x48C` bit `0x20000` | **no observado** | 0 selecciones en 12 escenarios; el bit `0x20000` no aparece en la unión de estados de ninguno |

La elección, leída en el sondeo y **confirmada en ejecución**: `(action_flags & 1) ? 6 : ((state_flags &
selector_mask) ? 8 : 21)`, con `action_flags` en `actor+0x494`, `state_flags` en `actor+0x48C` y la
máscara en `0x8C0A449C`. Los dos valores de ROM salen de la propia corrida, no de leer el código: en los
11 012 eventos del barrido, `selector_mask_449c` vale **`0x20000`** y `state_offset_449a` vale **`0x48C`**.

## 2. El zoo de estados: dónde se buscó el gate de la tabla de 8

Doce escenarios, todos con `KOFXI_C_FUNCS=none` y la traza del selector por frame y por actor:

| escenario | qué recorre | selecciones tamaño 6 | bits de estado (unión) | eventos con el gate |
|---|---|---|---|---|
| `f4-input-sweep-ash-oswald` | diez botones y diez combinaciones por jugador | 226 | `0x2418001c` | 0 |
| `f4-movement-ash-oswald` | caminar, agacharse, saltar, rodar | 0 | `0x600010be` | 0 |
| `zoo/throw-p1` | P1 camina y agarra a P2 | 651 | `0x20000002` | 0 |
| `zoo/throw-p2` | P2 camina y agarra a P1 | 675 | `0x20000002` | 0 |
| `zoo/many-hits` | 30 golpes de HP seguidos | 1130 | `0x20000002` | 0 |
| `zoo/super` | círculo doble + HP con el stock plantado | 0 | `0xc` | 0 |
| `f4-teams-tag-ko` | cambio tras KO | 282 | `0x20000002` | 0 |
| `f4-teams-tag-after-hit` | cambio tras golpe | 113 | `0x20004002` | 0 |
| `f4-ai-match-ko` | KO de una partida de CPU | 282 | `0x20000002` | 0 |
| `ash-close-block` | guardia cercana | 0 | `0x60000002` | 0 |
| `f4-input-charge-retention` | retención de carga | 1130 | `0x1c` | 0 |
| `f3-ash-b-far-whiff-oswald` | golpe al aire | 0 | `0x0` | 0 |

Lectura: la tabla de 6 aparece en cuanto un actor pulsa un botón (`+0x494` bit 0), incluidas las
corridas de agarre, KO y la lluvia de golpes. El bit **`0x20000`** de `+0x48C` —el gate de la tabla de
8— **no apareció en ninguno**: la unión de los bits de estado de los doce escenarios es `0x641850be`,
que toca `0x2`, `0x4`, `0x8`, `0x10`, `0x20`, `0x80`, `0x1000`, `0x4000`, `0x80000`, `0x100000`,
`0x4000000`, `0x20000000` y `0x40000000`, pero no el `0x20000`. Es la misma
conclusión que el registro de F3 ya tenía para otro barrido (`f3-progress-history-2026-10-10.md:184`:
las 40 escrituras observadas sobre `+0x48C` no activan ese gate), ahora sobre doce escenarios y con el
gate medido en RAM.

**Lo que esto no dice**: que la tabla de 8 sea inalcanzable. Dice que no se alcanzó en los estados
probados (movimiento, saltos, agarres en los dos sentidos, KO, guardia, golpe aéreo, proyectil, whiff,
carga, cambios, super y 30 golpes). El estado que pone el bit `0x20000` sigue sin identificar, y la
única cobertura de esa rama hoy es la **forzada** del verificador (§4).

## 3. Cobertura de las entradas de cada tabla

Cruce de las tablas volcadas de la ROM (`f4-input-command-tables-dump-2026-10-12.md`) con las hojas que
el verificador diferencial prueba de forma forzada (lista estática `input_leaves` de
`recomp/tools/verify_uni_action_selector.cpp`). **Es un cruce estático, no una corrida**:

| tabla | entradas | con hoja del verificador | sin hoja |
|---|---|---|---|
| 21 (`0x8C12B3DC`) | 21 | 11 (índices 2, 3, 6, 7, 8, 9, 10, 11, 12, 14 y 19 vía `0x8C07794C`) | 0, 1, 4, 5, 13, 15, 16, 17, 18, 20 |
| 8 (`0x8C12B430`) | 8 | 4 (1, 2, 4, 5) | 0, 3, 6, 7 |
| 6 (`0x8C12B450`) | 6 | 2 (2, 3) | 0, 1, 4, 5 |

Dos de las entradas «sin hoja» **sí** están ejercitadas de forma natural por otras corridas ya
registradas: el índice 4 de la tabla de 21 (`0x8C07CC98`, el despachador de comandos especiales) lo
decide el cargado de Ash y el cuarto de círculo de Iori
(`f4-input-command-classes-2026-10-11.md:§8.6`), y `0x8C07794C` (índice 19 de la 21 y 6 de la 8) es el
consumidor de `+0xF2` verificado en C y en SH-4 (`f4-teams-action66-candidate-2026-10-11.md:73`). La
tabla de 6 se ejercita además de forma natural en el escenario de la celda aceptada (§1).

## 4. El verificador del selector: estado real hoy, y una trampa reproducida

`recomp/tools/verify_uni_action_selector.cpp` (objetivo `kofxi_verify_uni_action_selector`) es el
instrumento diferencial del selector. **Recompilado** y corrido sobre el par **documentado** —la
instantánea `artifacts/arcade-runs/20261010T020041.480546Z/keyframe-0000032400.ram` con el actor
`0x8C196F5C` (`f4-timing-tag-route-2026-10-11.md:433-438`)— devuelve `rc=0` y:

```
uni_select_input_action: PASS (1 snapshots, 48 comparisons; SH-4 return and external RAM equal)
candidate leafs: PASS (20 SH-4/C edge cases across 2 leaves)
input-action candidate paths: PASS (52 SH-4/C gate cases across 17 configurations)
```

más **105 líneas de hueco de ciclos**, una por hoja/gate/configuración, del tipo
`cycle-gap uni_action_candidate_input_state_flags gate=1 extra_gate=0 offset=b92: range=21..21
distinct=1 cases=1 values=21:1` y `... state_94: range=78..78`. Es decir: el retorno, la RAM externa y
las rutas con gate coinciden entre el camino traducido y el C en ese par; **lo que queda abierto es la
contabilidad de ciclos**, que este mismo instrumento cuantifica cuerpo a cuerpo.

**Trampa reproducida, y anotada para que no vuelva a costar una sesión**: con el actor de las celdas de
versus (`0x8C19711c`) sobre la misma instantánea, el verificador **falla** con

```
verify_uni_action_selector: uni_action_candidate_input_state_flags register r2 differs SH4=00000003 C=00000016
```

Ese `r2 differs` es **exactamente el falso hallazgo** que `f4-timing-tag-route-2026-10-11.md:433-438`
ya retiró: el par instantánea/actor está mal emparejado y el frame 32400 de la grabación registra para
P1 `object=0x8C196F5C`. Antes de mover el modelo de registros o declarar una divergencia, hay que
reproducir el par documentado y recompilar el objetivo. La hoja `state_flags` pasa con el par correcto.

## 5. Límites

* Sólo se mide **qué rama de tamaño se elige** y con qué banderas; no se declara equivalencia de ciclos,
  de RAM global ni de IRQ (la contabilidad de ciclos de este selector queda como está: abierta y
  cuantificada por el verificador).
* La traza del selector **no ve el lado C**: con `KOFXI_C_FUNCS=all` el store de invitado del selector no
  ocurre y la traza queda en 0 eventos (medido: 0 frente a 11 012 de la mitad base). Las decisiones del
  camino C sólo se observan por su **resultado** (la acción) en las celdas diferenciales.
* El zoo no es un barrido exhaustivo del espacio de estados: son doce escenarios elegidos por lo que
  recorren. Que el bit `0x20000` no aparezca ahí no prueba inalcanzabilidad.
* Cuatro de las trazas del zoo terminan con **una línea final truncada** (corrida interrumpida); el
  generador las cuenta y las descarta. Los recuentos de esas corridas pueden perder esa última línea.
* La cobertura de hojas del §3 es estática (cruce de una lista del código con un volcado), no una
  corrida: no dice que esas hojas se hayan ejercitado en este lote.

## 6. Reproducción

```sh
# qué tamaño se elige, por frame y por actor (mitad original: con el override C no hay store de invitado)
KOFXI_C_FUNCS=none KOFXI_UNI_ACTION_SELECTOR_TRACE=1 \
  python3 scripts/run_recomp_versus.py --scenario recomp/scenarios/f4-input-sweep-ash-oswald.toml \
  --frames 300 --headless --out <scratch>
# el zoo (agarres, muchos golpes, super) está en /tmp/zoo.sh; la segunda ola, en /tmp/zoo2.sh
# el verificador diferencial del selector, con el par documentado
cmake --build build/recomp --target kofxi_verify_uni_action_selector --parallel 8
build/recomp/kofxi_verify_uni_action_selector \
  artifacts/arcade-runs/20261010T020041.480546Z/keyframe-0000032400.ram 0x8C196F5C
```

Evidencia en JSON: `f4-selector-table-sizes-2026-10-15.json` (histogramas por escenario, constantes
leídas en ejecución, zoo de estados, cruce de cobertura y las dos corridas del verificador).
