# Módulo `boot_hw` — bios0.ic23 (0x00000350–0x0000039D)

Una unidad, sin `rts` (dos posibles `bra`/`bf` de salida). Encadenada desde
`boot_regtable_init` (0x0204, salto directo si el strap salta el test de RAM)
y desde `boot_memtest_run` (0x02C0, siempre al terminar).

## Límite arreglado en Ghidra

`FUN_00000350` incluía antes también el código de `boot_video_show_logo`
(0x03D0–0x0425): el cuerpo real de `boot_hw_init` termina en 0x039D (delay
slot del `bra 0x0538`), justo antes del pool de literales 0x03A0–0x03CF. Se
creó una función nueva en 0x03D0 (`disassemble_first=true`), lo que hizo que
Ghidra recalculara el cuerpo de 0x0350 a `0x0350–0x039D` automáticamente.
Verificado con `get_function_by_address` tras el split.

## 0x00000350 → `boot_hw_init` (antes `FUN_00000350`)

- Firma real: `void boot_hw_init(void)`, **noreturn**. Sin parámetros.
- **Bloque 1 (0x0350–0x038D)**: escribe registros de Holly/system bus y de la
  placa de cartucho Atomiswave, todos desde el pool 0x03A0–0x03CF, confirmados
  nombre por nombre contra `~/Coding/flycast/core/hw/holly/sb.h` y
  `~/Coding/flycast/core/hw/naomi/awcartridge.cpp` + `awave_regs.h`:

  | Dirección | Registro | Valor escrito | Conf. |
  |---|---|---|---|
  | 0xA05F74B8 | SB_GDAPRO (GD-DMA address range) | 0x8843007F | A |
  | 0xA05F7490 | SB_G1CRC (GD PIO read access timing) | 0x00000A32 | A |
  | 0xA05F74A0 | SB_G1GDRC (GD-DMA read access timing) | 0x0000600A | A |
  | 0xA05F7000 | **AW_EPR_OFFSETL** (offset word-lo dentro del EPR-ROM del cart) | 0x00000000 | A |
  | 0xA05F7004 | **AW_EPR_OFFSETH** (offset word-hi, idem) | 0x00000000 | A |
  | 0xA05F7404 | SB_GDSTAR (GD-DMA start address) | 0x0C010000 | A |
  | 0xA05F7408 | SB_GDLEN (GD-DMA length) | 0x00000100 (256 bytes) | A |
  | 0xA05F740C | SB_GDDIR (GD-DMA direction) | 0x00000001 | A |
  | 0xA05F7414 | SB_GDEN (GD-DMA enable) | 0x00000001 | A |
  | 0xA05F7418 | SB_GDST (GD-DMA start) | 0x00000001, luego poll bit0 hasta 0 | A |

  **Mecanismo AW identificado** (grep en `~/Coding/flycast/core/hw/naomi/`,
  `awcartridge.cpp` cita la doc original de Cah4e3/mame): `AW_EPR_OFFSETL`/
  `AW_EPR_OFFSETH` (0x5F7000/0x5F7004) fijan, en la placa de cartucho, el
  offset de 32 bits (partido en dos words de 16) desde el que se lee dentro
  del área **EPR-ROM** (donde vive el header y el código de programa; el
  header —primeros 256 bytes— no lleva el checksum que sí protege el resto
  del código). Con offset **0x00000000** se apunta al inicio del EPR-ROM,
  es decir, exactamente al header. Sobre ese offset ya fijado, el bootrom
  dispara un **GD-DMA estándar de Holly** (SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST)
  que copia 256 bytes hacia `0x0C010000` (SDRAM) — la placa AW decodifica la
  transferencia G1-DMA usando el offset EPR que se le acaba de programar.
  Existe además `AW_PIO_DATA` (0x5F7080) para acceso directo palabra a
  palabra sin DMA (usado en `boot_backup_check`/`boot_launch_game`, otro
  lote, para reprogramar la flash de la **BIOS**, no del cart — con
  comandos AMD 0x555/0x2AA), pero esta copia del header usa el camino
  GD-DMA + offset EPR, no PIO puro.

- **Bloque 2 (0x0390–0x039D)**: lee `AW_COIN_INPUT` (0xA0600280, ya
  documentado en `boot_init.md` — lector JAMMA/EX-IO), aísla bits 1:0.
  Si son 0 (monedas 1P/2P activas/simuladas) → cae en `bra boot_cart_check`
  (0x0538), **saltándose el logo**. Si no → cae en `boot_video_show_logo`
  (0x03D0). Mismo mecanismo de "skip" que ya usa `boot_regtable_init` para
  saltarse el test de RAM (README, sección "Flujo del boot").

- Callers: `boot_regtable_init` (0x0204, vía `bra` directo cuando el strap
  indica saltar el test) y `boot_memtest_run` (0x02C0, siempre, pase o
  falle el test — ver `boot_memtest.md`).
- Confianza: **alta** en la mecánica de DMA y en todos los registros,
  incluido `AW_EPR_OFFSETL`/`AW_EPR_OFFSETH` (identificados en
  `awcartridge.cpp`/`awave_regs.h`).

## Cambios aplicados en Ghidra

- `create_function` en `0x000003D0` (`disassemble_first=true`) — separó
  `boot_video_show_logo` de este cuerpo; efecto colateral: recortó el cuerpo
  de `FUN_00000350` a `0x0350–0x039D` (correcto).
- Rename: `FUN_00000350` → `boot_hw_init`.
- `set_function_prototype`: `void boot_hw_init(void)`.
- `set_function_no_return(true)`.
- Plate comment con la tabla de registros y el bloque de decisión de monedas.

## Structs/arrays

Ninguno nuevo: los 12 words del pool 0x03A0–0x03CF se dejaron como literales
sueltos (ya eran datos, no se tocaron como array porque son pares
dirección/valor heterogéneos, igual que en `boot_hw`/`boot_video`, no una
tabla homogénea como las de `boot_regtable_init`).

## HAL (propuesta, no implementada)

- `hal_holly.h`: `hal_holly_gd_dma_start(uint32_t dst, uint32_t len, uint32_t dir)`
  encapsulando GDSTAR/GDLEN/GDDIR/GDEN/GDST + el poll de bit0 — reusable
  también por `boot_launch_game` (mismo mecanismo, otro lote).
- `hal_aw.h`: ya existe `hal_aw_read_coin_input()` propuesta en
  `boot_init.md`, reusada aquí para el segundo bloque. Se agrega
  `hal_aw_set_epr_offset(uint32_t offset)` (encapsula el par
  `AW_EPR_OFFSETL`/`AW_EPR_OFFSETH`, offset de 32 bits partido en 2 words de
  16) para que `hal_holly_gd_dma_start` (propuesta arriba) y este mecanismo
  se combinen igual que en el original.

## Correcciones al README

- **Tabla "Flujo del boot", línea 0x0350**: decía genéricamente "DMA del
  header del cart a 0x0C010000 (0xA05F7404…)". Se confirma exactamente:
  destino `0x0C010000`, longitud `0x100` (256 bytes), y se identifica el
  mecanismo completo: `AW_EPR_OFFSETL`/`AW_EPR_OFFSETH` (0xA05F7000/7004) en
  0 (inicio del EPR-ROM = header) + GD-DMA estándar de Holly
  (`SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST`). El README decía "0xA05F7404…" sin más
  detalle; ampliado con el nombre real de cada registro.
- **Inventario de hardware**: la fila `0xA05F7000/7404/…` ("G1 DMA (dest
  0x0C010000, len, start, poll)") quedaba ambigua/incompleta. Reemplazada
  por dos filas: una para `AW_EPR_OFFSETL/H` (identificados, ya no "sin
  identificar") y otra para el bloque GD-DMA completo con los 5 registros.

## Hipótesis a confirmar en runtime

*(No ejecutado — sin autorización de runtime en este lote. El mecanismo
`AW_EPR_OFFSET` ya no requiere runtime: identificado estáticamente en
`awcartridge.cpp`/`awave_regs.h`.)*

1. Confirmar con un dump de `0x0C010000` tras el boot que ahí quedó el
   header del cartucho (256 bytes), comparándolo con los primeros 256 bytes
   de la imagen de cart usada por flycast para Atomiswave (KOF XI:
   `ax3201p01.fmem1.dec` u otro archivo del set).
2. Watchpoint en `SB_GDST` (0xA05F7418) para confirmar el timing exacto del
   poll de finalización del DMA (cuántos ciclos tarda en limpiarse el bit0)
   — solo relevante si se busca precisión de timing, no de lógica.
