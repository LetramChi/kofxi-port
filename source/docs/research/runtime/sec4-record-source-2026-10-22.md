# El script de acción (Sec4) es la fuente del mapa acción → registro (22-oct-2026)

> **CORREGIDO el mismo día por la tarde**: la conclusión de esta nota es
> **incorrecta**. El opcode A01C escribe en `object + 0x442`, pero ese campo
> **no** es el registro de daño que el guest aplica al golpe: en las 444
> acciones donde A01C y caja de ataque discrepan, la segunda tabla de la Sec17
> coincide con el **byte 0 de la caja** 444/444 y con el A01C 0/444.
>
> El registro sale del **byte 0 de la caja de ataque del Sec10** (ver
> [`hitbox-damage-record-2026-10-22.md`](hitbox-damage-record-2026-10-22.md)).
> Lo que sí queda cerrado de esta nota es el **parseo estático del Sec4** (ver
> [`sec4-parse-and-a01c-2026-10-22.md`](sec4-parse-and-a01c-2026-10-22.md)):
> el formato del Sec4, la tabla de operandos por opcode y el A01C como
> parámetro de acción (no como registro de daño).

> Cierra el porqué del mapa real: el guest no busca el registro de daño en la
> Sec17, lo trae del **script de la acción**, que es un script de la **Sec4**.
> Esto lo convierte en un problema de **interpretación de Sec4** (el frente
> F2/F4 del plan), no en un dato que se pueda leer de una tabla.

## 1. El opcode que lo escribe

En `decomp/kofxi/src/uni.c` está el handler del opcode **A01C**:

```c
uint32_t uni_script_a01c(uint32_t operands, uint32_t object, uint32_t context)
{
    uint16_t first = hal_mem_read16(operands);
    hal_mem_write16(object + 0x442u, first);      /* <-- el registro de daño */
    ...
}
```

A01C **no tiene condiciones**: siempre escribe su primer operando en
`object + 0x442`. Ese valor es el registro que el dispatcher de combate
(`0x8C0A55A4`) acabará usando:

```text
0x8c0a55dc: r2 = actor
0x8c0a55e0: r3 = *(actor + 1304)      ; el descriptor del ataque
0x8c0a55e8: r4 = r3 + 220
0x8c0a5644: r4 = word(r4 + 234)       ; = word(*(actor+1304) + 454)
```

O sea: **el registro de daño de una acción está en el primer operando de su
A01C**, y el guest lo copia al descriptor cuando se arma el ataque.

## 2. Cómo es la Sec4

La Sec4 es un **directorio de scripts**:

```text
u16 count            (213 en Ash)
u16 offset[count]    (los offsets de cada script)
scripts...           (aquí empiezan, en 2 + count*2)
```

El *script* de la entrada `e` está en `2 + count*2 + offset[e]`, y los scripts
son de **18 bytes**, con opcodes de 2 bytes y sus operandos. Ejemplo (Ash,
entrada 60):

```text
01 a0 50 00 | 10 a0 | 15 a0 | 29 a0 | 1a a0 | 00 00 | 01 00 | 28 a0 | 5c a0
```

El `01 a0 50 00` es el **A001 con el operando 0x0050 = 80** (la animación),
que es el caso documentado en
[`plan-uni-decomp-semantic.md`](../../plans/plan-uni-decomp-semantic.md)
("Ash 88 → Sec4[60] → A001(anim80)").

⚠️ Ojo: **la entrada del directorio no es el número de acción**. La acción 88
mapea a la entrada 60, y la acción 95 a otra. El mapa acción → entrada está
en otra parte (los datos de acción, no el Sec4).

## 3. El Sec4, descifrado

Del intérprete (`decomp/kofxi/src/uni.c`, el bucle de `uni_sec4_invoke`):

```c
for (;;) {
    uint16_t opcode = hal_mem_read16(cursor);
    cursor += 2u;
    if (opcode == 0xFFFFu) goto count_exit;
    if ((opcode & 0xF000u) != 0xA000u) { ...error... }
    result = uni_sec4_dispatch(hal_mem_read32(0x8C12B0B0u +
        (uint32_t)(opcode & 0x0FFFu) * 4u), cursor, actor, context, calls);
    cursor += (result & 0x0Fu) * 2u;      /* el handler dice cuantos operandos */
}
```

| pieza | valor |
|---|---|
| el opcode | un **u16** con el nibble alto `0xA` (A001, A01C, …) |
| el handler | `read32(0x8C12B0B0 + (opcode & 0xFFF) × 4)` — **la tabla de opcodes vive en RAM** |
| los operandos | van detrás del opcode, en u16; cuántos consume lo dice el handler (`result & 0xF`) |
| fin del script | `0xFFFF` |

**⇒ El opcode de A01C es `0xA01C`** y sus tres operandos son: el registro,
otro valor y una escala. El primero es el registro de daño ✓ (y encaja: A01C
consume 3 operandos, o sea 6 bytes).

El **script de la acción** se resuelve así:

```c
const uint32_t table = uni_select_table_entry(modo, charID, actor + 0xF7);
const uint16_t count = hal_mem_read16(table);
if (accion < count) {
    const uint32_t entry = table + 4u + count * 4u + 2u;
    write16(actor + 0x482u, read16(entry));      /* el índice del script */
}
script = Sec4[2 + count_sec4*2 + offset[indice]];
```

La tabla de la que sale el índice del script está en **RAM** (la construye el
juego al arrancar); `uni_select_table_entry` la localiza por el clasificador
del charID (`0x8C35B058 + charID`) y el puntero guardado en
`0x8C35B20C + fila×0x98`.

## 4. Lo que falta para el derivado estático

1. **La tabla de acciones → índice de script**: está en RAM, construida al
   arrancar. Su contenido (cabecera + entradas de 4 bytes + el array u16
   acción → script) **no aparece tal cual en el UNI**: en la tabla medida
   (Ash, sub-tabla 0, 16 entradas) las entradas de 4 bytes son punteros
   compuestos en runtime. Falta encontrar de qué tabla del UNI se copian.
2. **La tabla de opcodes** (`0x8C12B0B0`) es un dato **constante del juego**:
   se puede leer una vez de una captura de RAM y guardar (o se puede evitar
   del todo, porque el opcode de A01C ya se conoce: `0xA01C`).

Con (1), el derivado es: *acción → índice de script → script → buscar el
opcode `0xA01C` → su primer operando = registro*.

Alternativa: **medirlo en runtime** (que es lo que hace
`scripts/measure_action_record_map.py`, con la pista que da el evento de la
sonda) y corregir la tabla con lo medido. Requiere una pasada por acción, que
es caro, pero no necesita interpretar nada.

## 4. Por qué importa

El visor enseña el `dmg · stun` de la tabla de la Sec17, que es una
aproximación: medida en los 40 personajes, difiere en 4 de 75 pares
([`action-record-map-2026-10-22.md`](action-record-map-2026-10-22.md)). Con el
Sec4 interpretado, el visor puede enseñar **el** daño y **el** hitstun, sin
aproximar.

Y es, de paso, un trozo de la meta: interpretar el Sec4 es lógica del juego
recuperada en C legible, que es exactamente lo que pide el hito de código
mantenible.

## Nota de método

Todo es del **recomp**. El opcode A01C y su escritura están en el C ya
levantado; la estructura del Sec4 se ha deducido del fichero UNI; el mapa real
está medido en runtime.
