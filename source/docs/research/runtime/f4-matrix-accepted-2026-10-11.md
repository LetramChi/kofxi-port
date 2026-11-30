# Matriz F4 aceptada en sus seis celdas (11 octubre 2026)

`scripts/run_f4_matrix.py --spec docs/research/runtime/f4-mechanic-matrix-spec.toml` produce
**15 filas, 15 aceptadas (diferencial + arranque)**. La aceptacion exige `status=pass` **y**
`boot_activated`, asi que cada fila dice a la vez que el candidato coincide con la linea base
traducida y que su modulo esta en el arranque por defecto.

| celda | mecanica | frames | estado |
|---|---|---|---|
| `f3-ash-b-hit-oswald` | contacto | 180 | pass, aceptada |
| `f3-ash-b-block-oswald` | contacto | 180 | pass, aceptada |
| `f3-ash-b-far-whiff-oswald` | contacto | 180 | pass, aceptada |
| `ash-vs-kim-input` | input de combate | 600 | pass, aceptada |
| `request-tramo-default-boot` | solicitudes | 180 | pass, aceptada |
| `f4-movement-ash-oswald` | movimiento | 240 | pass, aceptada |
| `f4-input-sweep-ash-oswald` | input de combate | 240 | pass, aceptada |
| `f4-combos-shen-supercancel` | combos y recursos | 2500 | pass, aceptada |
| `f4-contact-shen-grab` | contacto (agarre) | 360 | pass, aceptada |
| `f4-contact-air-ash-iori` | contacto (aereo) | 180 | pass, aceptada |
| `f4-contact-projectile-clash-far-whiff` | contacto (excepcion de proyectil) | 180 | pass, aceptada |
| `f4-input-priority-ash-oswald` | input de combate (simultaneas) | 860 | pass, aceptada |
| `f4-input-window-ash-oswald` | input de combate (ventana de entrada) | 700 | pass, aceptada |

## Que hay en el arranque por defecto

- Tramo de solicitudes: cuatro overrides (consumer, transfer, send, confirm).
- Lote de movimiento transcrito: once cuerpos con evidencia de juego (los dos sin ejecucion siguen
  opt-in).
- Modulo de contacto: `uni_normal_attack_is_far` (`0x8C07FF10`), con sus propios ciclos declarados
  en el adaptador.

Ademas, el grupo transcrito de input (23 cuerpos validados de 26) y el pipeline de combate (5) estan
en el arranque: en total entran hasta **39 cuerpos C** en una corrida por defecto, medido en siete
rutas (movimiento, contacto, input, movimiento grabado y el barrido de botones).

## Evidencia propia, ademas del comparador

Arranque por defecto (sin `KOFXI_C_FUNCS`) contra `KOFXI_C_FUNCS=none`, mismo binario: muestras por
frame **identicas por SHA-256** y flujos de eventos sin diferencia.

| ruta | muestras | eventos |
|---|---|---|
| `f3-ash-b-hit-oswald` | 360/360 | 384/384 |
| `f3-ash-b-block-oswald` | 360/360 | 384/384 |
| `f3-ash-b-far-whiff-oswald` | 360/360 | 384/384 |
| `ash-vs-kim` | 1200/1200 | 805/805 |
| `f4-movement-ash-oswald` | 480/480 | 447/447 |
| `projectile-control-ash` | 480/480 | 456/456 |

## Limites (lo que la matriz no dice)

Las celdas aceptadas miden **esas** situaciones, no los lotes enteros: el plan sigue pidiendo, para
input, buffers/prioridades/ventanas/rechazos; para contacto, agarres/impactos aereos/excepciones de
proyectil; y los lotes de combos y recursos, equipos, personaje (43 UNI) e IA/partida no tienen
celda todavia. Nueve cuerpos del lote de input siguen sin ruta de captura.

## Lo que la aceptacion NO dice: el tiempo

La aceptacion de una fila exige `status == pass` (el diferencial de conducta) **y** que el modulo
este activado; **no** exige equivalencia temporal, y las filas lo llevan aparte. Medido en la matriz
actual (`frame_cycle_difference_count` = frames con diferencia de ciclos entre candidato y linea
base):

| celda | status | frames con diferencia de ciclos |
|---|---|---|
| `f4-teams-tag-order-acb` | pass | 86 |
| `f4-teams-tag-order-abc` | pass | 55 |
| `f4-input-priority-ash-oswald` | pass | 200 |
| `f4-input-window-ash-oswald` | pass | 203 |
| `f4-contact-projectile-clash-far-whiff` | pass | 69 |
| `f4-contact-air-ash-iori` | pass | 68 |
| `f4-contact-shen-grab` | pass | 122 |
| `f3-ash-b-hit-oswald` | pass | 55 |
| `f3-ash-b-block-oswald` | pass | 56 |
| `f3-ash-b-far-whiff-oswald` | pass | 47 |
| `ash-vs-kim-input` | pass | 369 |
| `request-tramo-default-boot` | pass | 0 |
| `f4-movement-ash-oswald` | pass | 0 |
| `f4-combos-shen-supercancel` | pass | 488 |
| `f4-input-sweep-ash-oswald` | pass | 103 |

Solo el **tramo de solicitudes** y el **lote de movimiento** (sus once cuerpos transcritos, con la
acumulacion de cargas explicitas) dan **cero**. Las demas filas usan el conjunto `all`, que incluye
los adaptadores con coste declarado a mano y el grupo transcrito de input, y ahi **la conducta
coincide pero el tiempo no** (de 47 a 488 frames con diferencia, ver
`f4-timing-tag-route-2026-10-11.md` para el caso del tag, con el primero ya en el frame 1).

Por tanto: "15/15 aceptadas" significa **15/15 con diferencial de conducta verde**, y la equivalencia
temporal queda como trabajo declarado, no como logro. Es la misma distincion que el plan hace entre
"mismas parejas y efectos" y "misma evolucion temporal".
