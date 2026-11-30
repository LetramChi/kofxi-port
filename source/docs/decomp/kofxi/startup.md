# Startup y CRT de KOF XI

> Tablero y punto de entrada: `../README.md`.

Rango estudiado: `0x8C010000–0x8C01049B`, más el helper `0x8C0FC4F4`.
Confianza **A** salvo donde se indique. Las direcciones son runtime; en el
archivo completo corresponden a `offset = dirección - 0x8C00FF00`.

Estado al 2026-09-19: las 11 funciones del módulo, más los dos helpers de
`libc` que usa, están creadas y nombradas en Ghidra con comentario de cabecera,
exportadas a `ghidra_symbols.json`, levantadas a C y revisadas contra el ASM.
Todos los pools de literales se leyeron byte a byte.

## Flujo de entrada

1. `kofxi_start` (`0x8C010000`) escribe `0x000000FF` en `0xA05F811C` y salta a
   `0x8C010010`. Ese registro es **`PT_ALPHA_REF` del PVR** (alpha de
   referencia para polígonos punch-through): base PVR `0xA05F8000` + `0x11C`,
   contra `core/hw/pvr/pvr_regs.h` de flycast y coherente con
   `PVR_SOFTRESET` (`0x008`) y `PVR_SPG_STATUS` (`0x10C`), que ya usa la BIOS.
   No es un registro de reset.
2. `0x8C010038` llama por el alias P2 a `startup_configure_cache`, ajusta
   `SR = (SR & 0xFFFFFF0F) | 0xF0` (IMASK = 0xF), fija un stack temporal en
   `0xAC00F400`, llama por P2 a `startup_disable_cache` y ejecuta
   `memset(0xAC00FC00, 0, 0x400)` mediante `0x8C0FC8A0`.
3. `0x8C010094` pone `SR = 0x700000F0`, limpia r0–r14, fija
   `SP = 0x8C00F400`, `VBR = 0x8C00F400`, carga `FPSCR = 0x00040000` (PR = 1,
   doble precisión) y llama a `startup_vector_entry`.
4. `startup_vector_entry` (`0x8C010200`) invalida la I-cache, carga la pila
   definitiva `SP = *0x8C1164B4 = 0x8C00F000` y **salta** (`jmp`, salto de
   cola) a `crt_entry`.
5. `crt_entry` (`0x8C010268`) escribe dos marcas de agua `"SEGA"`, instala los
   stubs de RAM baja, inicializa las secciones, llama a `0x8C05AA44` y queda en
   un loop si esa función retorna.

Las dos llamadas por P2 (`| 0xA0000000`) son deliberadas: esas funciones tocan
`CCR` y deben ejecutarse sin caché. Las instrucciones que escriben `SR`, `VBR`,
`FPSCR` y `CCR` necesitarán una HAL de CPU en el port host.

`kofxi_start` no retorna: termina en el bucle de `0x8C0100C8`. El bucle de
`0x8C0100E0` es código muerto.

## Unidades y límites

| Inicio | Fin | Nombre en Ghidra | Función |
|---|---|---|---|
| `0x8C010000` | `0x8C0100E3` | `kofxi_start` | reset/entrada y transferencia al CRT |
| `0x8C0100E4` | `0x8C0100EF` | `startup_disable_cache` | `CCR = 0` |
| `0x8C0100F0` | `0x8C010113` | `startup_configure_cache` | `CCR = (CCR & 0x89AF) \| 0x0800` |
| `0x8C010114` | `0x8C0101FF` | `startup_pad_to_vector` (data) | relleno a cero hasta el vector |
| `0x8C010200` | `0x8C010237` | `startup_vector_entry` | CCR, pila definitiva y salto al CRT |
| `0x8C010238` | `0x8C010267` | data (strings) | `"Lib Handle Start"` / `"Lib Handle End  "` |
| `0x8C010268` | `0x8C01029F` | `crt_entry` | marcas `SEGA`, init y llamada al coordinador |
| `0x8C0102A0` | `0x8C0102F9` | `crt_init_sections` | zero/copy de cuatro rangos del linker |
| `0x8C0102FA` | `0x8C010343` | `startup_install_vectors` | stubs SH-4 en RAM baja |
| `0x8C010344` | `0x8C010373` | `crt_run_init_array_0` | tabla de init 0 |
| `0x8C010374` | `0x8C0103A7` | `crt_run_init_arrays` | init 0 + init 1 |
| `0x8C0103A8` | `0x8C0103D7` | `crt_run_fini_array_0` | tabla de fini 0 |
| `0x8C0103D8` | `0x8C01040B` | `crt_run_fini_arrays` | fini 0 + fini 1 |
| `0x8C01040C` | `0x8C01049B` | data (pools) | literales del CRT |

## Valores de los pools (leídos byte a byte)

Pool de `kofxi_start`:

| Dirección | Valor | Uso |
|---|---|---|
| `0x8C01000A` | `0x00FF` (word) | valor escrito en `PT_ALPHA_REF` |
| `0x8C01000C` | `0xA05F811C` | `PVR_PT_ALPHA_REF` |
| `0x8C010050` | `0xFF0F` (word) | máscara de `SR` (extiende signo a `0xFFFFFF0F`) |
| `0x8C010054` / `0x8C010084` | `0xA0000000` | OR del alias P2 |
| `0x8C010058` | `0x8C0100F0` | `startup_configure_cache` |
| `0x8C010064` | `0xAC00F400` | pila temporal |
| `0x8C010080` | `0x0400` (word) | longitud del `memset` |
| `0x8C010088` | `0x8C0100E4` | `startup_disable_cache` |
| `0x8C01008C` | `0xAC00FC00` | destino del `memset` |
| `0x8C010090` | `0x8C0FC8A0` | `memset` |
| `0x8C0100CC` | `0x8C010200` | `startup_vector_entry` |
| `0x8C0100D0` / `0x8C0100DC` | `0x8C00F400` | `SP` y `VBR` |
| `0x8C0100D4` | `0x00040000` | `FPSCR` |
| `0x8C0100D8` | `0x700000F0` | `SR` |

Pool del CRT:

| Dirección | Valor | Uso |
|---|---|---|
| `0x8C01040C` | `0x8C1164B4` | puntero al `SP` inicial (`*` = `0x8C00F000`) |
| `0x8C010410` | `0x41474553` | `"SEGA"` little-endian |
| `0x8C010414` | `0x8C00C000` | inicio de la marca de pila |
| `0x8C010418` / `0x8C01041C` | `0x8C108B94` / `0x8C108B90` | límites del guard de BSS |
| `0x8C010420` | `0x8C05AA44` | **coordinador principal** |
| `0x8C010424` | `0x8C108B8C` | primer puntero del linker de `crt_init_sections` |

## Registros de caché

`startup_configure_cache` y el primer paso de `startup_vector_entry` son el
mismo código duplicado:

```
CCR = (CCR & 0x000089AF) | 0x0800     /* CCR = 0xFF00001C */
```

El bit `0x0800` es `ICI` (invalidar la I-cache); la máscara conserva
`OCE/WT/CB/OCI/ORA/OIX/ICE/IIX`. `startup_disable_cache` simplemente escribe
`CCR = 0`.

## Las dos marcas de agua `SEGA`

`crt_entry` rellena, **antes** de que `crt_init_sections` limpie BSS:

1. `0x8C00C000 .. 0x8C00F000` (`0x3000` bytes) — la región de pila que queda
   por debajo de `SP = 0x8C00F000`. Es una marca de agua para medir el uso
   máximo de pila.
2. `0x8C38DC60 .. 0x8C38DC80` (`0x20` bytes) — un guard justo después del fin
   de BSS. Sobrevive porque el paso 1 de `crt_init_sections` pone a cero hasta
   `0x8C38DC60` *exclusive*.

## Rangos de inicialización

`crt_init_sections` (`0x8C0102A0`) obtiene todos los límites mediante punteros
del linker en `0x8C108B68–0x8C108BF8` y conserva este orden:

1. zero de dwords `0x8C15EA80–0x8C38DC60`;
2. copy de bytes hacia `0x8C132820–0x8C132820` (rango vacío en esta imagen);
3. zero de bytes `0x8C132900–0x8C15EA80`;
4. copy de bytes desde `0x8C1164B0` hacia `0x8C132804–0x8C132820`.

Los cuatro bucles arrancan con un `bra` al test (`cmp/hs` + `bf`), así que el
test corre antes de la primera iteración: son un `while`, no un do/while, y un
rango vacío ejecuta cero iteraciones. El puntero de límite se relee en cada
iteración (`mov.l @r6,r3` está dentro del bucle); el de inicio se lee una sola
vez, en el delay slot del `bra`.

Las tablas de callbacks de init/fini resuelven actualmente a un rango vacío,
una entrada y dos rangos vacíos, pero el C debe conservar el recorrido genérico
y el filtro de punteros `0`/`0xFFFFFFFF` del original.

## `startup_install_vectors` y el helper `libc_movmem_words`

La firma que estaba abierta queda cerrada. `0x8C0FC4F4` es un helper de copia
de bloque generado por el compilador (familia `__movmem`/`__movstr` de SH), con
**ABI no estándar**:

```
r1 = dst, r2 = src, r0 = nbytes (múltiplo de 4)
```

Preserva `r3` en la pila y destruye `r0` y `r3`. `r0` indexa la tabla de saltos
de `0x8C0FC554` (10 entradas, `r0 = 0x00..0x24`), que selecciona el punto de
entrada de la escalera desenrollada `0x8C0FC510–0x8C0FC552`. Cada paso copia un
dword con offsets descendentes y la primera lectura va en el delay slot del
`jmp`. Confianza **A**: escalera y tabla leídas byte a byte.

`startup_install_vectors` (`0x8C0102FA`) hace entonces:

1. reserva `0x20` bytes en la pila;
2. `libc_movmem_words(buf, 0x8C108CBC, 0x20)` — 8 dwords de tabla al buffer;
3. copia el buffer dword a dword a `0x8C000000..0x8C000020`;
4. si `*0x8C004000 == 0x000B003B`, parchea tres words (ver abajo).

El efecto neto de 2+3 es copiar 8 dwords de `0x8C108CBC` a `0x8C000000`. La
doble copia es lo que emitió el compilador para una asignación de struct.

Esos 8 dwords son **código SH-4**; ya instalados en `0x8C000000` son:

| Dirección | Instrucciones | Qué es |
|---|---|---|
| `0x8C000000` | `nop; nop; nop; sleep; bra .-6; nop` | stub de halt (`sleep` en bucle) |
| `0x8C00000C` | `0x0000 0x0000` | relleno |
| `0x8C000010` | `nop; nop; rte; nop` | handler de excepción no-op |
| `0x8C000018` | `nop; nop; rts; nop` | subrutina no-op |

### Los stubs no son código muerto: son vectores por defecto

`*0x8C1164C8 = 0x8C000000` en la imagen: el valor inicial de un puntero global
a función **apunta al stub de halt** que esta función instala en RAM baja.
`FUN_8c010cee` llama a través de ese puntero (`mov.l @r3,r2` en `0x8C010D06`,
`jsr @r2` en `0x8C010D08`, con `*0x8C010E20 = 0x8C1164C8`). Es el patrón
clásico de "vector por defecto = colgarse": si nadie instaló un handler real,
la llamada cae en el `sleep` en bucle.

Ghidra lo ve como `COMPUTED_CALL` a `0x8C000000` desde `0x8C010D08`.

Consecuencia para el port, y la razón de que el despachador de direcciones
guest se diseñe antes de levantar más módulos: **tiene que resolver también
direcciones que no son funciones levantadas**. Las tres de este módulo son
`0x8C000000` (halt), `0x8C000010` (`rte`) y `0x8C000018` (`rts`). Un
despachador que solo mapee funciones lifted se rompe aquí. Ver
`docs/plans/plan_port_multiplataforma.md`.

### La rama del monitor de depuración

El paso 4 compara `*0x8C004000` contra `0x000B003B`, que como halfwords es
`brk; rts`. Si coincide escribe:

| Destino | Valor | Instrucciones |
|---|---|---|
| `0x8C001000` | `0x002B003B` | `brk; rte` |
| `0x8C000018` | `0x402B9401` | `mov.w @(2,pc),r4 ; jmp @r4` → `0x00000100` |
| `0x8C00001C` | `0x0100E501` | `mov #1,r5` ; literal `0x0100` |

`brk` es el breakpoint de software del SH-4, así que esto engancha los stubs a
un **monitor de depuración de Sega residente en RAM**. Confianza **A** en los
bytes y el flujo, **M** en la interpretación.

**En Atomiswave retail esa rama está muerta.** Evidencia:

- la imagen del cartucho se carga en `0x8C010000–0x8C13281F` y no cubre
  `0x8C004000`, así que el valor lo tendría que dejar la BIOS;
- la BIOS está decompilada y verificada por completo para el boot normal
  (`decomp/bios`, 15 funciones, traza MMIO 1072/1072 contra flycast) y
  `boot_launch_game` sólo hace el DMA del cartucho a `destination` y salta al
  entry: nunca escribe `0x8C004000`;
- el único módulo de la BIOS que escribe en SDRAM es `boot_memtest_run`, que
  rellena los 16 MiB con valores de un LFSR; si corre, `0x8C004000` queda con
  un valor del LFSR, no con `0x000B003B`.

Esto encaja con el hallazgo del Bloque X de la BIOS (fragmento de loader
GD-ROM compartido con Sega): es código heredado de la base Naomi/dev-kit.

## El `jsr` de las tablas de callbacks: corregido

`0x8C010394` y `0x8C0103F8` contienen `0B 42 09 00` = `jsr @r2 ; nop`, el
`jsr` que llama cada callback de init/fini. Ghidra los tenía tipados como
puntero, así que faltaban del listado y del cuerpo de su función.

**Corregido** (2026-09-20) con *Clear Code Bytes* + *Disassemble* en la GUI.
Verificado: el `jsr @r2` aparece ahora dentro del cuerpo de
`crt_run_init_arrays` y de `crt_run_fini_arrays`.

Limitación que conviene recordar para la próxima: **el MCP de Ghidra no puede
hacer este arreglo**. No expone ninguna acción que borre datos definidos —
`clear_flow_and_repair` fuerza `clear_data=false`, y
`apply_data_type` + `disassemble_bytes` no bastan porque el dato definido
sigue bloqueando el desensamblado. Hay que pasar por la GUI.

Nota sobre cómo verificarlo: `get_xrefs_from` sobre esas direcciones devuelve
vacío **incluso ya corregido**, porque un `jsr @r2` indirecto no genera
referencia saliente (el destino es desconocido). La comprobación buena es
`disassemble_bytes` con `dry_run`, o mirar el cuerpo de la función con
`disassemble_function`.

El C nunca estuvo afectado: el decompilador sí emitía la llamada indirecta y
los bytes estaban verificados a mano.

## Trabajo pendiente

- Pasar las trece funciones de `lifted` a `verified` con la revisión de
  equivalencia contra el ASM.
- Resolver el `TODO(indirect)` y levantar el constructor `0x8C05D0D0`.
