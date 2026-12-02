# El registro de daño sale del **hitbox**, no de la acción (22-oct-2026)

> Cierra el frente abierto que dejaron
> [`action-record-map-2026-10-22.md`](action-record-map-2026-10-22.md) y
> [`damage-record-source-2026-10-22.md`](damage-record-source-2026-10-22.md):
> el visor enseñaba un `dmg · stun` aproximado, porque el mapa
> acción → registro se sacaba de la segunda tabla de la Sec17.
>
> **El registro de daño está en el byte 0 de la caja de ataque del Sec10.**
> La regla es **por hitbox**, no por acción.

```text
registro de daño = byte 0 de la caja de ataque (slot 0) del frame del Sec10
```

Verificado contra el runtime en **75/75** pares medidos (36 personajes) y
**97/97** golpes.

## 1. La cadena en runtime

El dispatcher de combate es el guest `0x8C0A55A4`. Desensamblado
(`scripts/sh4_disasm.py` sobre `decrypted/ax3201p01.fmem1.dec`):

```text
8C0A55DC: mov.l @(56,r15),r2      ; r2 = el actor (r4 de entrada)
8C0A55DE: mov.w 0x8c0a561e,r0     ; r0 = 0x518 (1304)
8C0A55E0: mov.l @(r0,r2),r3       ; r3 = *(actor + 0x518)  ; el descriptor
8C0A55E2: mov.l r3,@(48,r15)      ; marco + 0x30 = el descriptor
8C0A55E4: mov.l @(48,r15),r4
8C0A55E6: mov.w 0x8c0a5620,r0     ; r0 = 0xDC (220)
8C0A55E8: mov.l @(r0,r4),r4       ; r4 = *(descriptor + 220)
8C0A55EA: mov.l 0x8c0a5628,r3     ; 0x8C0A3806
8C0A55EC: jsr @r3
8C0A55F0: mov.l r0,@(44,r15)      ; marco + 0x2C = el resultado
```

Y `0x8C0A3806` es una cáscara sobre `0x8C0A377A` (el "contexto del luchador",
que en C es `uni_8c0a377a`): devuelve `*(contexto + 16)`, la base de los datos
del luchador.

**Aviso de método (importante)**: hasta hoy la sonda etiquetaba el marco
`+0x30` como `source_object`; **es el descriptor**, no el atacante. El
atacante es el dueño de la caja que conecta. La sonda publica ahora
además `actor` y `descriptor` con sus propios nombres.

## 2. Dónde está el registro, en el guest

El guest no copia el registro de una tabla: lo lleva **la caja que conecta**.
La callback de colisión (`0x8C0B476C`) recibe dos cajas de 10 bytes:

```text
box1 (el atacante) = 3c 00 | 50 00 | 21 00 | 0d 18 | 06 ff
                     x     y     id     ^     flags
                           33    0x0D = 13  <-- el registro
```

Para la acción 160 del mismo personaje: `... 1c 16 ...` → 0x1C = 28 ✓, que es
justo el registro que usó ese golpe.

**⇒ 97/97 golpes medidos: el byte +6 de la caja del atacante es el registro
que el guest aplicó** (correlación entre el evento `combat_accumulator_write`
—que publica el `parameter_index`— y el evento `collision_callback_args`):

```bash
python3 scripts/verify_hitbox_record.py --root /tmp/opencode/action_map2
```

## 3. De vuelta al Sec10 (estático)

El byte 0 de la caja del Sec10 (el que el parser llama `visual_param`) **es**
el registro cuando la caja es de ataque:

| personaje | acción | registro del juego | byte 0 de la caja de ataque |
|---|---:|---:|---:|
| Ash | 95 | 13 | **13** |
| Ash | 160 | 28 | **28** |
| Momoko | 94 | 8 | **8** |
| Momoko | 95 | 9 | **9** (en el frame que conecta) |

Las cajas que **no** son de ataque (vulnerable, grab) llevan ahí la constante
**63** (0x3F) en todos los personajes: no es un índice de registro.

**⇒ 75/75**: el derivado estático reproduce el registro medido en los 75
pares de 36 personajes (`scripts/derive_hitbox_records.py` contra
`action-record-map-2026-10-22.json`).

```bash
python3 scripts/derive_hitbox_records.py \
    --pairs docs/research/runtime/action-record-map-2026-10-22.json
```

## 4. Las cuatro divergencias quedan explicadas

La tabla de la Sec17 es **por acción**; la verdad es **por hitbox**. Los
cuatro casos que divergían (medidos en la nota anterior) son exactamente los
que la tabla no podía acertar:

| personaje | acción | Sec17 (antes) | hitbox (ahora) |
|---|---:|---:|---:|
| Momoko | 94 | 12 | **8** |
| Momoko | 95 | 13 | **9** |
| Elisabeth | 160 | 0 (sin entrada) | **28** |
| Kim | 160 | 0 (sin entrada) | **28** |

Y el caso de Momoko 95 explica el "desplazamiento" que se veía: su animación
tiene **dos** cajas de ataque con registros distintos (9 en el frame que
conecta, 73 en otro) — con lo que la regla por acción era estructuralmente
imposible.

## 5. Qué cambia en el visor

`webapp/kofxi_web/etl/extractors.py`:

- `hitbox_damage_records(uni)`: **acción → registro**, derivado de la caja de
  ataque del Sec10 (con el filtro de 63 y de los índices fuera de rango).
- `read_combat_tables`: `param_record`, `base_damage` y `hitstun` salen del
  registro **derivado**; la aproximación de la Sec17 se conserva en la
  columna nueva `sec17_record`.
- La tabla `hitboxes` gana la columna `damage_record`: el registro que lleva
  **esa** caja (sólo en la de ataque). Es la granularidad correcta.

En el visor, la acción con registro medido enseña `dmg · stun`; la que no lo
tiene (acciones sin caja de ataque: sistema, poses, especiales) lo enseña con
`~` delante, que significa "aproximación por acción de la Sec17".

Estado tras la reconstrucción: **3620** acciones con registro derivado,
**7572** cajas de ataque con su registro, **1679** divergencias frente a la
Sec17 (antes eran la norma, no la excepción).

## 6. Lo que queda abierto

- **[P] Los especiales**: la regla está verificada en los normales (las
  acciones que la medición alcanza: 89, 94, 95, 160...). Para los especiales
  hay acciones con caja de ataque sin registro único: o la caja cambia entre
  frames, o el registro lo fija el **A01C** del script del Sec4 (que escribe
  en `object + 0x442`). En 142 acciones con A01C su operando **coincide** con
  el byte 0 de la caja ✓ (el script vuelve a escribir lo mismo), pero el
  análisis del script necesita la tabla de operandos de cada opcode para no
  confundir un `A01C` con un operando.
- **[P] El bloque (hitstun)**: el registro es el mismo, así que el bloque
  debería salir de ahí; falta medirlo con la misma regla.
- **[P] La granularidad fina**: con la regla por hitbox, el dato del visor
  podría pasar a mostrarse **por frame** (la caja que activa en ese frame),
  no por acción. El modelo ya lo permite (`frames` → `hitboxes` →
  `damage_record`).

## Nota de método

Todo es del **recomp**. El "registro del juego" es el `parameter_index` que
publica la sonda en el evento del acumulador de combate; el byte 0 de la
caja es el que se ve en la estructura de caja que el guest pasa a la callback
de colisión. La comparación con el Sec10 es estática (el UNI del personaje).
