# De dónde sale el registro de daño (22-oct-2026) — y por qué el visor aún aproxima

> Resumen de la investigación del mapa **acción → registro de daño** (el que usa
> el guest al calcular el golpe). Resultado: **no está en el script del Sec4 ni
> en la segunda tabla de la Sec17**, sino en los datos del **hitbox** del
> Sec10 del personaje, combinados con una tabla constante del juego. Y las
> dos tablas constantes del juego ya están extraídas a `data/`.

## 1. Lo que queda descartado, con pruebas

### El script del Sec4 no lleva el registro

Los scripts de las acciones normales de Ash y de momoko son **idénticos**
(entrada 67, los mismos diez u16):

```text
0xA001 0x005D 0xA010 0xA015 0xA029 0xA01A 0x0000 0x0001 0xA028 0xA05C
```

(y el opcode **A01C no aparece**). Es el guion de un normal: A001 pide la
animación 0x5D = 93.

### La segunda tabla de la Sec17 tampoco

| personaje | acción | registro del juego | segunda tabla de la Sec17 |
|---|---:|---:|---:|
| Ash | 95 | 13 | 13 |
| Ralf | 95 | 13 | 13 |
| Ralf | 160 | 28 | 28 |
| Elisabeth | 95 | 13 | 13 |
| **Elisabeth** | **160** | **28** | **0** (sin entrada) |
| **Kim** | **160** | **28** | **0** (sin entrada) |
| **Momoko** | **94** | **8** | **12** |
| **Momoko** | **95** | **9** | **13** |
| Momoko | 88 | 0 | 0 |

Ash y momoko comparten script **y** valor de la Sec17 para la acción 95, y sin
embargo el juego usa 13 para Ash y 9 para momoko. Por tanto el registro
**depende del personaje** y no de ninguna de las dos fuentes que se habían
supuesto.

⇒ **El registro sale de los datos del hitbox del Sec10 de cada personaje** (las
animaciones 93 de Ash y de momoko son completamente distintas: fids 239-244
contra 210-214),(indexados por la tabla primaria del juego).

## 2. Las dos tablas constantes del juego (ya extraídas)

El Sec4 y el descriptor necesitan dos tablas que el juego construye en RAM y
que **no** están en el UNI:

| tabla | dirección | para qué |
|---|---|---|
| `sec4_handlers` | `0x8C12B0B0` | opcode → handler; el handler dice cuántos operandos consume |
| `sec4_primary` | `0x8C12A850` | los "extras" del descriptor de cada hitbox, indexados por `(word3 >> 12) & 0xF` |

Se vuelcan a `data/` con:

```bash
python3 scripts/extract_runtime_tables.py --character ash
```

(`data/sec4_handlers.bin` y `data/sec4_primary.bin`, 16 KiB cada una, más
`data/runtime_tables.json` con su dirección y cuántas entradas tienen valor.)

La tabla de handlers confirma el opcode de A01C: el índice real es
`opcode & 0xFFF` y `0x001C` → handler `0x8C098AAE` ✓ (el A01C del C).

## 3. El formato del Sec4, ya cerrado

```text
u16 count                 entradas del directorio
u16 offset[count]         offset de cada script
scripts...                (18 bytes para los normales: 9 opcodes + 8 operandos)
```

Cada instrucción es un **u16 opcode** con el nibble alto `0xA` (el intérprete
rechaza lo que no lo tenga) y detrás sus operandos en u16. El opcode real es
`opcode & 0xFFF` y su handler está en la tabla de handlers.

La acción → entrada del Sec4 **ya la tenía el visor**: `parse_sec5_dispatch`
(Sec5) da la entrada y `parse_sec4_animids` los animIDs de esa entrada.

## 4. Lo que falta para el derivado exacto

> **Actualización (22-oct-2026, tarde)**: cerrado. El registro sale del
> **byte 0 de la caja de ataque del Sec10** (por hitbox, no por acción).
> Ver [`hitbox-damage-record-2026-10-22.md`](hitbox-damage-record-2026-10-22.md).
> Lo que sigue es el resumen del momento en que se escribió esta nota.

1. **El campo del hitbox que da el registro.** Candidates en el registro del
   Sec10: el `descriptor_index` (los bits 12-15 de `word3` del descriptor de
   6 bytes), los `extra1`/`extra2` de la caja, o el `flags3`. Con la tabla
   primaria ya extraída, se puede probar cada uno contra los **75 pares
   medidos** en runtime (`scripts/measure_action_record_map.py`): el que los
   reproduce 75/75 es el bueno.
2. **La regla por hitbox**: el registro puede depender de *qué* hitbox conectó
   (una acción con varias cajas puede tener registros distintos), así que el
   dato del visor debería pasar a ser **por hitbox**, no por acción. Eso es
   además lo correcto: el daño lo decide la caja que conecta.

## 5. Herramientas

| script | para qué |
|---|---|
| `scripts/measure_action_record_map.py` | el mapa **medido** en runtime (75 pares, 4 divergencias) |
| `scripts/extract_runtime_tables.py` | vuelca las dos tablas del juego a `data/` |
| `scripts/derive_action_records.py` | el intento de derivado desde el Sec4 (resultado: el A01C no está en los normales) |

## Nota de método

El "registro del juego" de la tabla es el `record_index` que imprime la traza
de daño (`KOFXI_C_DAMAGE_TRACE=1`) y que la sonda publica en el evento del
acumulador de combate.
