# F4 — bisección de ciclos `KOFXI_C_FUNCS=all` (10-nov-2026)

**Alcance:** identificar qué override de `KOFXI_C_FUNCS=all` produce los dos
desplazamientos de ciclos del escenario
`recomp/scenarios/f4-contact-corner-ash-oswald.toml` (semilla 1, 840 frames de
pelea): **+24 ciclos en el frame 505** y **+9 en el 585**, con estado idéntico.
No se edita runtime, manifiesto ni plan.

## Identidad y receta

| Dato | Valor |
|---|---|
| Binario usado | `build/recomp-docker/games/kofxi/kofxi_boot`, SHA-256 `b29a6175da81d6220943110a040d8eb9c3fd0ee8718cc7064a6cb698bf7d6fc3` |
| ROM | `decrypted/ax3201p01.fmem1.dec` |
| Escenario | `recomp/scenarios/f4-contact-corner-ash-oswald.toml`, SHA-256 `d9350ef38c259ec523ec58d9f6bcf808e5751f7902eb0f83b4114d5126474be6` |
| Semilla / duración | `1` / 840 frames de pelea (`--max-frames 12842`) |
| Ejecución | `--headless`, `--no-audio`, sin ventana |

El binario actual (`b29a6175…`) **no** es el mismo fichero que registra el
informe previo (`3784c20d…`), pero `KOFXI_C_FUNCS=none` reproduce la base
guardada ciclo a ciclo en los 840 frames y `KOFXI_C_FUNCS=all` reproduce
exactamente +24/+9, así que la bisección se hizo entera con el binario actual.

```bash
cd /media/sda1/Games/kofxi_aw_modding
# base
KOFXI_C_FUNCS=none python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-contact-corner-ash-oswald.toml \
  --headless --binary build/recomp-docker/games/kofxi/kofxi_boot --out /tmp/f4bisect/base
# candidato (lista separada por comas)
KOFXI_C_FUNCS=<lista> python3 scripts/run_recomp_versus.py \
  --scenario recomp/scenarios/f4-contact-corner-ash-oswald.toml \
  --headless --binary build/recomp-docker/games/kofxi/kofxi_boot --out /tmp/f4bisect/<etiqueta>
```

Cada corrida se compara con la base leyendo los eventos `kind:"sample"` de
`events.ndjson`: `cycles` por `fight_frame` y el estado
(`clock`, `clock_real`, `timeover`, `scene`, `result`, por jugador
`char_id/point/leader/actionID/x/y/health/stun/guard/meter/held`, `counters`).

## Resultado

### Conjunto mínimo reproducible

```
KOFXI_C_FUNCS=uni_action_candidate_input_state_flags,uni_action_candidate_input_080cd0,uni_select_input_action
```

reproduce **exactamente** los dos deltas, con `state_mismatch=[]` en los 840
frames:

```
diff = [(505, +24), (585, +9)]
```

### Descomposición (no es un único culpable)

| Subconjunto | Delta observado |
|---|---|
| `uni_select_input_action` (0x8C0A4410) | **+10 en 505** |
| `uni_action_candidate_input_080cd0` (0x8C077BFC) | ninguno |
| ambos | **+24 en 505** (el segundo añade +14 solo cuando el selector está activo) |
| `uni_action_candidate_input_state_flags` (0x8C077B92) | **+9 en 585** |
| los tres | **+24 / +9** (los dos efectos son aditivos en esta celda) |

El +9 del frame 585 también lo reproduce en solitario
`uni_action_candidate_input_state_94` (0x8C077AF4), que comparte el mismo
prefijo de 9 ciclos cobrado antes de la llamada a `0x8C0A36EA`; se elige
`state_flags` como nombre mínimo porque basta por sí solo.

Los tres nombres son overrides corrientes, opt-in por nombre; ninguno de los
cuerpos R01 preguntados (`0x8C0C6338`, `0x8C0C3B34`, `0x8C0C6200`, `0x8C0A2060`,
`0x8C0C62D6`, `0x8C0939B0`, `0x8C0BF808`) está seleccionado por `all` (se
registran sólo por nombre; el stderr de la corrida `all` no los lista entre los
77 seleccionados). El culpable es ajeno a R01.

### Evidencia de frames

Ciclos acumulados del muestreo (`cycles`), base vs candidato:

| frame | base | candidato | Δ acumulado | coste base | coste candidato |
|---:|---:|---:|---:|---:|---:|
| 504 | 21801683207 | 21801683207 | 0 | 3336309 | 3336309 |
| 505 | 21805019641 | 21805019665 | **+24** | 3336434 | 3336458 |
| 506 | 21808355990 | 21808355990 | 0 | 3336349 | 3336325 |
| 584 | 22068593294 | 22068593294 | 0 | 3336405 | 3336405 |
| 585 | 22071929599 | 22071929608 | **+9** | 3336305 | 3336314 |
| 586 | 22075265991 | 22075265991 | 0 | 3336392 | 3336383 |

En 506 el coste es 24 ciclos menor y en 586 9 menor: **no cambia el total de
ciclos**, sólo el reparto de una carga entre dos frames consecutivos (el
acumulado vuelve a igualarse al frame siguiente). En el frame 505 ambos
jugadores están en `actionID` 94 / 47, igual que en la base; en el 585, 94 / 47.

## Tabla de bisección (todas las corridas)

`n` = número de nombres en `KOFXI_C_FUNCS`. Δ = deltas de ciclos por frame
frente a `none`; el estado coincidió siempre.

| Etiqueta | Contenido | n | Δ 505 | Δ 585 |
|---|---|---:|---:|---:|
| `none` (base) | — | 0 | 0 | 0 |
| `all` | todos los seleccionados | 77 | +24 | +9 |
| `tr` | transcripciones `uni_8c*` | 34 | 0 | 0 |
| `rest` | action_candidate + script + resto | 43 | +24 | +9 |
| `sc` | `uni_script_*` | 18 | 0 | 0 |
| `ac` | `uni_action_candidate_*` | 13 | 0 | +9 |
| `ot` | combate + requests + select + team | 12 | +10 | 0 |
| `ac1` | consume_f2/f4, 078768, 07ffd8, 08000100, 080034 | 6 | 0 | 0 |
| `ac2` | 080842, 080a6c, 080cd0, 080d10, 080dd0, state_94, state_flags | 7 | 0 | +9 |
| `ac2a` | 080842, 080a6c, 080cd0, 080d10 | 4 | 0 | 0 |
| `ac2b` | 080dd0, state_94, state_flags | 3 | 0 | +9 |
| `s94` | state_94 | 1 | 0 | +9 |
| `sflags` | state_flags | 1 | 0 | +9 |
| `ot1` | combate + normal_attack + record_contact | 6 | 0 | 0 |
| `ot2` | requests + select_input_action + team_resource_raw | 6 | +10 | 0 |
| `sel_only` | select_input_action | 1 | +10 | 0 |
| `cd0_only` | 080cd0 | 1 | 0 | 0 |
| `ac1+ot2` | — | 12 | +10 | 0 |
| `ac2+ot2` | — | 13 | +24 | +9 |
| `sflags+ot2` | — | 7 | +10 | +9 |
| `sflags+selteam` | state_flags, select, team | 3 | +10 | +9 |
| `sflags+ac2a+ot2` | — | 11 | +24 | +9 |
| `sflags+dd0+ot2` | — | 8 | +10 | +9 |
| `sflags+ac2a+selteam` | — | 7 | +24 | +9 |
| `sflags+842+a6c+ot2` | — | 9 | +10 | +9 |
| `sflags+cd0+selteam` | — | 4 | +24 | +9 |
| `sflags+d10+selteam` | — | 4 | +10 | +9 |
| `sflags+cd0+select` (**mínimo**) | — | 3 | +24 | +9 |
| `sflags+cd0+team` | — | 3 | 0 | +9 |
| `cd0+select` | — | 2 | +24 | 0 |
| `sflags+cd0` | — | 2 | 0 | +9 |

### Subconjuntos que NO reproducen +24/+9

Ninguno de estos reproduce la pareja; se lista el efecto parcial observado:

- `none`, `tr` (34), `sc` (18), `ac1` (6), `ac2a` (4), `ot1` (6): **sin delta**.
- `ac` (13), `ac2` (7), `ac2b` (3), `state_94`, `state_flags`: sólo **+9 en 585**.
- `ot` (12), `ot2` (6), `select_input_action`: sólo **+10 en 505**.
- `080cd0`, `ac1+ot2`: sin delta / sólo +10; nunca +24.
- `sflags+ot2`, `sflags+selteam`, `sflags+dd0+ot2`, `sflags+842+a6c+ot2`,
  `sflags+d10+selteam`: **+10/+9**, no +24/+9.
- `sflags+cd0+team`, `sflags+cd0`: sólo **+9 en 585**.
- `cd0+select`: sólo **+24 en 505**.

## Límites

- Es **una** celda dirigida (Ash vs Oswald, esquina derecha, semilla 1). No
  demuestra equivalencia global de ciclos ni cubre otros escenarios,
  orientaciones, semillas ni el resto del roster.
- El delta es un **cambio de atribución de ciclos** a través del muestreo por
  frame (carga cobrada antes/después del límite de vsync), no un cambio del
  total: el acumulado se reiguala al frame siguiente.
- La equivalencia comprobada es de estado observable del muestreo
  (`actionID`, `x`, `y`, vida, stun, guard, meter, held, reloj, escena,
  resultado y contadores), no de memoria completa ni de hashes de estado.
- La composición no es lineal en general: `ac1+ot2` da +10/0 aunque `ac2+ot2`
  da +24/+9, y el +14 de `080cd0` sólo aparece con `select_input_action`
  activo. Por eso el mínimo se declara para esta celda y esta combinación.
- `uni_action_candidate_input_080cd0` es el nombre del override de
  `0x8C077BFC` (el sufijo del nombre no es su dirección).
