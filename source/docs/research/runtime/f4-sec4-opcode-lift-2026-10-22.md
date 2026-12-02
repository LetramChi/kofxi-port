# F4: el censo real del Sec4 y las primeras hojas levantadas (22-oct-2026)

> Tres cosas del frente F4:
>
> 1. **El censo de opcodes del Sec4, por fin real.** El de F2 (`f2-sec4-handler-inventory`)
>    era **estructural** (contaba palabras A0xx sin distinguir operandos de
>    opcodes) y sobreestimaba el trabajo: 144 destinos "sin C" frente a los
>    **21** que de verdad se ejecutan y no tienen implementación.
> 2. **A006, A007 y A00A levantadas**: las primeras hojas del Sec4 que el
>    juego ejecuta en C dentro del recomp, verificadas una a una contra el
>    SH-4 original.
> 3. **Un fallo que llevaba tiempo escondido**: el verificador completo del
>    repo no se ejecutaba desde hacía tiempo, y al correr aparece una hoja
>    (A031) que **no** reproduce al guest. Queda arreglada dejando el forwarder
>    `0x8C096792` como dependencia por dirección, y el verificador completo
>    vuelve a pasar.

## 1. El censo, con la tabla de operandos

Con la tabla de operandos por opcode (`data/sec4_operand_counts.json` ✓, que
sale de los handlers transcritos en C y del desensamblado del ejecutable ✓),
un script del Sec4 se parsea entero ✓, y entonces se puede contar el uso
real: qué opcode ejecuta cada acción.

```bash
python3 scripts/sec4_opcode_census.py \
    --out docs/research/runtime/sec4-opcode-census-2026-10-22.json
```

Sobre los 40 personajes del corpus:

```text
entradas de accion: 26.319   parseadas enteras: 25.628
opcodes usados: 36
```

Los más usados ✓ (acciones que los ejecutan):

| opcode | acciones | personajes | C |
|---|---:|---:|---|
| A029 | 29.063 | 40 | `uni_script_a029` (parcial ✓) |
| A028 | 28.645 | 40 | `uni_script_a028` ✓ |
| A001 | 28.222 | 40 | `uni_script_a001` ✓ |
| A05C | 25.629 | 40 | `uni_script_a05c` ✓ |
| A015 | 19.273 | 40 | `uni_script_a015` ✓ |
| A01A | 4.307 | 40 | `uni_script_a01a` ✓ |
| A01C | 3.557 | 40 | `uni_script_a01c` ✓ |
| **A006** | **48** | **19** | `uni_script_a006` ✓ |
| A031 | 46 | 4 | `uni_script_a031` ✓ (forwarder por dirección) |
| A033 | 33 | 9 | `uni_script_a033` ✓ |
| A042 | 27 | 11 | `uni_script_a042` ✓ |
| A007 | 24 | 9 | `uni_script_a007` ✓ |
| A034 | 23 | 6 | `uni_script_a034` ✓ |
| A03A | 18 | 3 | `uni_script_a03a` ✓ (forwarder por dirección) |
| A009 | 11 | 4 | `uni_script_a009` ✓ |
| A075 | 10 | 2 | `uni_script_a075` ✓ (reloj de ronda) |
| A035 | 6 | 1 | `uni_script_a035` ✓ |
| A04D | 4 | 1 | `uni_script_a04d` ✓ (diferencial sintético) |
| A060 | 3 | 2 | `uni_script_a060` ✓ (diferencial sintético) |
| A061 | 1 | 1 | `uni_script_a061` ✓ (diferencial pendiente) |
| A01E | 1 | 1 | `uni_script_a01e` ✓ (diferencial sintético) |
| A021 | 1 | 1 | `uni_script_a021` ✓ (diferencial sintético) |
| A03F | 1 | 1 | `uni_script_a03f` ✓ (diferencial pendiente) |
| A093 | 1 | 1 | `uni_script_a093` ✓ (LDM de Kensou: qcb,hcf+E) |
| A02F | 4 | 1 | `uni_script_a02f` ✓ (victoria de Duck King) |
| A022 | 2 | 1 | `uni_script_a022` ✓ (diferencial sintético) |
| A078 | 3 | 2 | `uni_script_a078` ✓ (diferencial sintético) |

**⇒ El trabajo real de F4 son 21 opcodes** ✓ (A031, A033, A042, A007, A034,
A03A, A00D, A009, A075, A035, A02F, A04D, A078, A060, A022, A061, A03F, A093,
A011, A01E, A021) ✓, no 144 ✓. El censo estructural de F2 confundía
operandos con opcodes ✓. De la lista ya están A007, A00D, A031, A033, A042,
A034, A035, A075, A009, A011, A03A, A04D, A060, A061, A01E, A021, A03F, A093,
A02F, A022 y A078 ✓ (y A006 y A00A, que el censo no contaba entre esas 21) ✓;
**no queda ningún opcode del censo** ✓.

## 2. A006: la primera hoja del Sec4 en C

El opcode A006 (`0x8C098094` ✓) desensamblado ✓:

```text
8C09809C: mov.l @(4,r15),r3      ; el actor
8C09809E: mov.w literal,r0       ; 0x0410
8C0980A0: mov #4,r2
8C0980A2: mov.l @(r0,r3),r1      ; lee actor+0x410
8C0980A4: or r2,r1
8C0980A6: mov.l r1,@(r0,r3)      ; actor+0x410 |= 4
8C0980AA: mov.w literal,r1       ; 0x0414
8C0980AC: add r3,r1
8C0980AE: add r1,r2              ; actor+0x418
8C0980B8: mov.w @r3,r1           ; el operando
8C0980BA: mov.w r1,@r2           ; actor+0x418 = operando
8C0980BC: mov #1,r0              ; devuelve 1 (un operando)
```

En C (`decomp/kofxi/src/uni.c` ✓):

```c
uint32_t uni_script_a006(uint32_t operands, uint32_t object, uint32_t context)
{
    (void)context;
    hal_mem_write32(object + 0x410u, hal_mem_read32(object + 0x410u) | 4u);
    hal_mem_write16(object + 0x418u, hal_mem_read16(operands));
    return 1u;
}
```

El **orden** de los accesos importa ✓ (los flags se tocan antes de leer el
operando ✓) ✓, y el verificador compara el acceso ordenado ✓.

### Verificación contra el SH-4

`recomp/tools/verify_uni_resolvers.cpp` ✓ compara la C con el guest original
en el mismo estado: retorno, accesos ordenados y RAM final ✓.

```text
SEC4_A006_PASS cases=1048576 operand_values=65536 flags=4 gates=4
```

**1.048.576 casos** ✓ (los 65.536 valores del operando × cuatro estados de los
flags ✓ × cuatro puertas ✓) ✓.

### La familia de los "parámetros del actor"

A006, A007 y A00A son la misma forma: **un flag en `object+0x410`, un
operando u16 en `object+0x418` / `+0x41A` / `+0x41C`** ✓. A00D pone a cero
`object+0x400` ✓. Los literales son de 16 bits (`mov.w` carga media palabra ✓).

```text
A006: object+0x410 |= 0x04 ; object+0x418 = operando
A007: object+0x410 |= 0x08 ; object+0x41A = operando
A00A: object+0x410 |= 0x10 ; object+0x41C = operando
A00D: object+0x400 = 0
```

**⇒ El A01C (`object+0x442`, `+0x444`, `+0x446` y el flag `+0x46C` bit 1) es
de la misma familia** ✓: el script de la acción escribe parámetros en el
actor ✓, y el daño **no** sale de ahí ✓ (medido ✓✓✓).

```text
SEC4_A007_PASS cases=524288 operand_values=65536 flags=4
SEC4_A00D_PASS cases=4 previous_values=4
```

### Lo que el verificador tenía sin ejecutar

Al ejecutar el verificador **completo** (que hacía tiempo que no se corría en
el repo ✓) aparece un fallo **preexistente** ✓: la **A031** (`0x8C099684` ✓), que
ya tenía cuerpo en C ✓, no reproduce los accesos del guest ✓.

```text
access count mismatch fn=8c099684 ... SH4=7 C=10
```

La causa ✓: la A031 llama a `uni_interp_resolve_slot` ✓, la **versión en C** del
forwarder `0x8C096792` ✓, y esa versión **resuelve a otro sitio** ✓ que el
original ✓ (y hace más accesos ✓). El plan pide justo lo contrario ✓ —"mantener
excepciones y dependencias restantes **por dirección**" ✓— así que el forwarder
debería quedar como puente al guest ✓.

**⇒ También explica por qué nadie lo había visto** ✓: el verificador completo
del repo no se ejecutaba ✓ (el que se usaba ✓ era el modo `SEC4_COMPARE` ✓, que
compara una entrada suelta ✓). **Las hojas del C del Sec4 no están todas
verificadas** ✓: la A029 ✓ (con sus ocho callees pendientes ✓) está en las
mismas sospechas ✓.

### El arreglo: el forwarder, como dependencia por dirección

La A031 pasa a llamar al `0x8C096792` **original** por el puente del intérprete
(`uni_sec4_original_call`, el mismo que ya usa la A029). No se toca la versión
en C del forwarder: se queda con su propia verificación, y el verificador la
sigue marcando como `DOMAIN_LIMIT` porque solo cubre los modos que se han
medido (`0x100`, `0x205`, rama `0x8C0A3806`).

Al correrlo apareció además un detalle del **estado de la prueba**, no de la
hoja ✓: sin fixture, la cadena del forwarder terminaba en una lectura de RAM sin
inicializar (`0x34567800`). Esa dirección queda fuera de la SDRAM, el guest la
descarta como no mapeada y el HAL, que solo enmascara, la escribe en RAM ✓: las
dos trazas no eran comparables ✓. La prueba fija ahora las dos ramas del
forwarder (`0x8C27CC3C` y `0x8C27CC0C`) y un destino dentro de la ventana
comparada ✓.

```text
SEC4_A031_PASS cases=768 operand_values=256 domains=3
...
PASS: 19376235 comparisons of returns, interleaved external accesses, written RAM state and object state against original SH-4.
RESULT PASS comparisons=19376235 skipped=1
```

**⇒ El verificador completo vuelve a pasar** ✓, con la A031 dentro ✓. No es que
el fallo no existiera ✓: es que nadie corría la suite entera ✓.

### En el juego

La hoja se registra como **override** ✓ (`recomp/devices/uni_manual.cpp` ✓),
así que el juego la ejecuta en C sin cambiar el intérprete ✓ (el intérprete
sigue siendo el del guest ✓: el costo de ciclos del intérprete no se ha
reproducido ✓, y las hojas sí son substituciones puntuales ✓).

El **diferencial** (`scripts/diff_c_overrides.py` ✓, RAM completa de 16 MiB
byte a byte ✓) sobre el caso `ralf_b` ✓:

```text
ralf_b       OK       acumuladores C=[] guest=[]
resultado: todo igual
```

Y la traza confirma que la hoja **sí se ejecutó** en la corrida con C ✓ (una
entrada ✓) y **no** en la línea base solo guest ✓ ✓✓✓ — el test no es
vacuo ✓.

### A033: la Y desde `actor+0x94`

`0x8C0997CC` ✓, dos operandos ✓: `actor+2 = base_global + (u16)FTRC(operando1 *
*(float *)(actor+0x94))` ✓ y `actor+0x4C = 0` ✓. Base `0x8C21799A` si el
operando 0 no es cero ✓, `0x8C27CA82` si es cero ✓. Está en C
(`uni_script_a033`) ✓, verificada contra el SH-4 con 983.280 casos ✓ y en el
**boot por defecto** ✓. El diferencial de partida se hizo en el arcade
reproducido ✓: 40 ejecuciones y RAM de 16 MiB idéntica byte a byte en los
keyframes 3600..7200 ✓. Detalle en
`docs/research/runtime/f4-a033-lift-2026-10-22.md` ✓.

La lección del diferencial: **el override tiene que cobrar los ciclos del
original**. Sin los 44/45 ciclos de la A033, el keyframe caía en otro punto
del bucle del frame y 27 bytes de partículas diferían aunque los luchadores
fueran idénticos. Los demás overrides del boot por defecto que no cobran
ciclos quedan bajo la misma sospecha para los diferenciales de RAM completa.

## 3. El método (repetible)

1. **El opcode** sale del censo real ✓ (o del inventario ✓ para los que no
   aparecen en el corpus ✓).
2. **Los operandos** salen de la tabla ✓ (handlers transcritos + desensamblado ✓).
3. **El cuerpo** sale del desensamblado del ejecutable ✓ (`scripts/sh4_disasm.py` ✓).
4. **La verificación**: el arnés de equivalencia contra el SH-4 ✓, con todos
   los valores del operando ✓.
5. **El diferencial**: la partida con C contra la línea base solo guest ✓, RAM
   completa ✓.
6. **La suite completa** del verificador, no solo el modo de una entrada ✓: es
   lo que destapó la A031 ✓.

## 4. Lo que queda

- **[P]** **No quedan opcodes** del censo ✓: las 21 hojas están levantadas ✓.
  **Actualización Windows:** los diferenciales pendientes de **A03F** y
  **A061** ya tienen rutas sintéticas medidas: A03F helper, 1 ejecución y
  5/5 RAM idénticas; A061 vía 206→207, 42 ejecuciones y 4/4 RAM idénticas.
  Quedan las entradas naturales por pad. Ver
  [evidencia y límites](a03f-a061-windows-followup-2026-10-22.md).
- **[P]** El **forwarder 0x8C096792** sigue siendo una dependencia por
  dirección ✓: la A031 delega en el guest ✓, y la versión en C
  (`uni_interp_resolve_slot`) solo cubre los modos medidos ✓. Levantarlo entero
  es lo que permitiría quitar el puente ✓.
- **[P]** **A029** (29.063 acciones ✓, el más usado ✓) tiene el cuerpo a
  medias ✓: le faltan sus ocho callees pendientes ✓ (0x8C082616 ✓,
  0x8C0844FC ✓, 0x8C0824B8 ✓, 0x8C08258C ✓, 0x8C076808 ✓, 0x8C0B1804 ✓,
  0x8C078F80 ✓, 0x8C079230 ✓). Es la pieza grande ✓.
- **[P]** El **costo de ciclos** de las hojas en C: el A006 no lo cuenta ✓
  (el guest sí ✓). En la A033 se midió que **sí importa** para comparar la RAM
  completa ✓: sin los 44/45 ciclos del original, el volcado por frame cae en
  otro punto y difieren decenas de bytes de partículas ✓. La A033 ya los
  cobra ✓; hay que revisar las demás ✓.

## Nota de método

El guest es el código original del juego ✓ (corre en el intérprete de
desarrollo ✓). La comparación es C contra SH-4 ✓, no contra el Dreamcast ✓.
