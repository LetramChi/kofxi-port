# El Sec4 ya se parsea, y el A01C **no** es el registro de daño (22-oct-2026)

> Corrección de [`sec4-record-source-2026-10-22.md`](sec4-record-source-2026-10-22.md)
> y de [`action-record-map-2026-10-22.md`](action-record-map-2026-10-22.md),
> que apuntaban al script de la acción (y en concreto al opcode **A01C**) como
> la fuente del registro de daño. **No lo es.**
>
> El registro de daño es el **byte 0 de la caja de ataque del Sec10** (ver
> [`hitbox-damage-record-2026-10-22.md`](hitbox-damage-record-2026-10-22.md)).
> El A01C escribe en `object + 0x442`, pero ese campo **no** es el registro
> que el guest aplica al golpe.

## 1. El Sec4 ya se parsea de forma estática

El intérprete del Sec4 avanza el cursor así:

```c
result = handler(cursor, actor, context);
cursor += (result & 0x0Fu) * 2u;      // decomp/kofxi/src/uni.c
```

El nibble bajo del retorno es el número de palabras de operando que come el
handler, y el nibble alto lleva los flags de control (`0x10` = salir,
`0x20` = ramificar). Esa tabla se puede sacar de dos sitios:

- los handlers **transcritos en C** (`uni_script_*`): su `return N` es el
  mismo valor que devuelve el guest ✓ (fuente autoritativa);
- los que no están transcritos: **desensamblando** el ejecutable, el
  `mov #N,r0` que precede al `rts` ✓.

```bash
python3 scripts/extract_sec4_operand_counts.py     # -> data/sec4_operand_counts.json
```

Con la tabla, un script se parsea entero: la **comprobación fuerte** es que
el parseo consume **exactamente** la entrada (si no, algún opcode tiene un
conteo que no se conoce). Para Ash: **195 de 213** entradas parseadas
enteras, 45 con un A01C ✓.

```bash
python3 scripts/parse_sec4_records.py --character ash
```

## 2. El A01C no es el registro de daño

El opcode A01C (handler `0x8C098AAE`, transcrito en `uni_script_a01c`) escribe
tres cosas:

```c
hal_mem_write16(object + 0x442u, first);    // el primer operando
hal_mem_write16(object + 0x444u, second);
hal_mem_write16(object + 0x446u, (uint16_t)uni_ftrc(product));
```

Escribirlas **no** significa que `object + 0x442` sea el registro de daño. La
prueba es directa, y es statistics:

- 444 acciones tienen a la vez un A01C y una caja de ataque cuyo byte 0 es un
  registro válido, y **las dos fuentes discrepan**.
- En esas 444, la segunda tabla de la Sec17 coincide con el **byte 0 de la
  caja** **444/444**, y con el operando del A01C **0/444**.

Y el A01C es *siempre* el mismo grupo de operandos (23, 24 y 25, en ciclo)
para todas las acciones que lo llevan, en todos los personajes: el patrón de
un parámetro de acción, no el de un registro de daño (que varía por golpe).

**⇒ El byte 0 de la caja de ataque manda; el A01C escribe otra cosa.**

Esto no invalida la regla: la refuerza por tercera vía. El registro de daño
queda confirmado por:

1. **75/75** pares medidos en runtime (36 personajes) ✓;
2. **97/97** golpes: el byte +6 de la caja que el guest pasa a la callback de
   colisión es el registro que aplicó ✓;
3. **444/444** coincidencias con la Sec17 en las acciones donde A01C y
   hitbox discrepan ✓.

## 3. La prueba en runtime: el A01C escribe 23 y el juego usa 2

El ataque aereo de Ash (acciones 100 y 91) tiene A01C en su script ✓ y su
propia caja de ataque ✓. Con el escenario
`recomp/scenarios/ash-air-attack.toml` (caminar, saltar, golpear en el aire)
se ven las dos cosas a la vez:

| lo que se ve | valor |
|---|---|
| el **A01C** escribiendo en `object + 0x442` (PC `0x8C098AC4`, dentro del handler `0x8C098AAE`) | **23** |
| el **registro que el guest aplica** (evento `external_parameter_result`) | **2** (acción 100) y **6** (acción 91) |
| el byte 0 de la caja de ataque de esas acciones | **2** y **6** ✓ |

Y el daño medido encaja con el registro **2/6** (base 7) y no con el 23
(base 13):

```text
accion 100 -> registro 2  -> daño medido 6
accion  91 -> registro 6  -> daño medido 7
el A01C escribió 23 (base 13) -> no se usó
```

Correlación golpe a golpe (registro aplicado contra byte 6 de la caja):

```text
 frame  registro  caja byte+6  coincide
   6201         2            2  si
   6202         2            2  si
   6204         2            2  si
   6205         2            2  si
   6206         2            2  si
   6231         7            7  si

coincidencias: 6  discrepancias: 0
```

**⇒ El A01C escribe un parámetro y el registro de daño es el byte 0 de la
caja ✓✓✓.** Queda confirmado en runtime para cuatro acciones distintas
(95 → 13, 100 → 2, 91 → 6/7), y por triple vía contra la Sec17 (444/444).

## 4. Lo que sí aporta el A01C

El A01C es la primera **lectura semántica** de un opcode del Sec4 que no sea
"pide una animación": escribe tres palabras en el actor (`+0x442`, `+0x444`,
`+0x446`, la tercera escalada y truncada) y enciende un flag en
`object + 0x46C` bit 1.

Lo que **no** es: el registro de daño ✓ (medido ✓). Lo que **sí** es queda
abierto:

- **[P]** `object + 0x442` es un parámetro de la acción, con el **mismo
  valor (23, 24, 25 en ciclo) para todos los personajes**: el patrón de un
  parámetro genérico, no el de un dato por personaje.
- **[P]** El caso especial es el que falta: si una acción **tiene** A01C, su
  daño podría venir del A01C y no de la caja. La regla de arriba (el byte 0 de
  la caja) está verificada en los **normales** y en los **ataques aéreos**
  (que sí tienen A01C ✓✓✓ y siguen la regla de la caja ✓✓✓), así que la
  excepción, si existe, sería para otro tipo de acción (los especiales ✗).

## 5. Herramientas

| script | para qué |
|---|---|
| `scripts/extract_sec4_operand_counts.py` | la tabla de operandos por opcode |
| `scripts/parse_sec4_records.py` | parsea un script del Sec4 y lista sus A01C |
| `scripts/derive_action_records.py` | compara A01C y hitbox para todas las acciones |
| `scripts/derive_hitbox_records.py` | el derivado bueno (el byte 0 de la caja) |
| `scripts/verify_hitbox_record.py` | el contraste con el runtime |

Escenario de la prueba en runtime: `recomp/scenarios/ash-air-attack.toml` ✓.

```bash
python3 scripts/run_recomp_versus.py --headless \
    --scenario recomp/scenarios/ash-air-attack.toml \
    --uni-probe fs_extracted/0004_0000.UNI --uni-first 0 --uni-last 499 \
    --out /tmp/opencode/air
# en /tmp/opencode/air/uni-probe/events.ndjson:
#   "damage_record_write"        -> el A01C escribiendo en object+0x442
#   "external_parameter_result"  -> el registro que el guest aplica
```

## Nota de método

Todo es del **recomp**; la Sec17 y el Sec10 son del UNI de cada personaje.
La comparación "A01C vs hitbox" es estática; el "registro del juego" es el
`parameter_index` que publica la sonda en el evento del acumulador.
