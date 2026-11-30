# Módulo `boot_init` — bios0.ic23 (flujo de reset, 0x0000–0x02A1)

Cuatro unidades encadenadas por `jmp`/`bra` (sin `rts`): cada una se modela en
Ghidra como función `noreturn` que termina llamando a la siguiente. Ninguna
tiene prólogo ni convención de llamadas estándar — todo el estado vive en
registros fijados por el código anterior o en constantes del pool.

```
boot_reset (0x0000, P2)
  -> boot_bootrom_readsweep (0x005C)
       -> boot_bsc_sdram_init (0x0084)
            -> boot_regtable_init (0x0204)
                 -> [strap!=0] FUN_000002c0 (boot_memtest, 0x02C0, OTRO LOTE)
                 -> [strap==0] FUN_00000350 (boot_hw, OTRO LOTE)
```

## 0x00000000 → `boot_reset` (antes `bios_reset_entry`)

- Firma: `void boot_reset(void)`, **noreturn**.
- Secuencia (offsets del pool 0x38–0x5B, confirmados leyendo memoria):
  1. `*0xFF80000C = 0x618066D8` — **WCR2** (Wait Control Register 2, BSC), no CCR.
  2. `*0xFF00001C = 0x0000090D` — **CCR** (Cache Control Register).
     `0x090D` = `OCE|CB|OCI|ICE|ICI` (activa I-cache y D-cache en modo
     copy-back e invalida ambas). `0xFF00001C` es la dirección estándar de
     CCR en SH7750/Dreamcast/Naomi/AW.
  3. `*0xA05F74E4 = 0xA677` — Holly/system bus, registro sin identificar.
  4. Salta a `r0 = (0x5C & 0x00FFFFFF) | 0x00000000` → fuerza el target a P0
     (0x0000005C) sin importar si el reset corría desde el espejo P1/P2.
- **CORRECCIÓN al README** (`docs/decomp/bios/README.md`, tabla de hardware e
  intro del flujo de boot): tenía las direcciones de CCR y WCR2 **invertidas**
  (decía "CCR 0xFF80000C, BSC 0xFF00001C"). Es al revés: `0xFF80000C`=WCR2,
  `0xFF00001C`=CCR. Corregido en el plate comment de la función; falta
  actualizar el README (ver más abajo, sección "Correcciones pendientes").
- Confianza: **alta**.

## 0x0000005C → `boot_bootrom_readsweep`

- Firma: `void boot_bootrom_readsweep(void)`, **noreturn**.
- Lee (word a word, sin usar el valor) el rango `0xA0000080`–`0xA000A678`
  (confirmado por el pool 0x74/0x78/0x7C) y salta a `boot_bsc_sdram_init`.
- **Matiz sobre el nombre "precarga de caché" del README**: las direcciones
  son P2 (`0xA0xxxxxx`), que en SH-4 es la ventana **sin caché**. Este barrido
  no puede estar llenando la I-cache (eso ya se activó, o se activará, vía
  ejecución normal en P0/P1 con `CCR.ICE=1`). Hipótesis abiertas, sin decidir
  estáticamente:
  - sacar a la flash de arranque de un estado de comando latente (secuencias
    AMD `0x555`/`0x2AA`) con una lectura larga y secuencial;
  - simplemente insumir un tiempo fijo de bus antes de tocar el BSC.
- Confianza: **alta** en el rango exacto, **media/baja** en el motivo.

## 0x00000084 → `boot_bsc_sdram_init`

- Firma: `void boot_bsc_sdram_init(void)`, **noreturn**.
- Fija `SR = 0x700000F0` (bits 4-7 IMASK=0xF → enmascara todas las
  interrupciones) antes de tocar el BSC.
- Escribe, desde `g_boot_bsc_values` (struct `BscRegValues`, ROM 0x150) hacia
  las direcciones de `g_boot_bsc_addr_table` (struct `BscRegAddrTable`, ROM
  0x124), los registros **BSC estándar de SH7750** (direcciones muy conocidas
  en homebrew de Dreamcast/Naomi/AW):

  | Campo | Dirección | Valor escrito | Registro SH-4 | Ancho |
  |---|---|---|---|---|
  | bcr1 | 0xFF800000 | 0xA3020008 | BCR1 | 32 |
  | bcr2 | 0xFF800004 | 0x0001 | BCR2 | 16 |
  | wcr1 | 0xFF800008 | 0x01110111 | WCR1 | 32 |
  | wcr2 | 0xFF80000C | 0x618066D8 | WCR2 | 32 (igual al de `boot_reset`) |
  | wcr3 | 0xFF800010 | 0x07777777 | WCR3 | 32 |
  | rtcsr | 0xFF80001C | 0xA594 | RTCSR | 16 (upper byte 0xA5 = firma de escritura protegida) |
  | rtcor | 0xFF800024 | 0xA55E | RTCOR | 16 (firma 0xA5) |
  | rtcnt | 0xFF800020 | 0xA521 | RTCNT | 16 (firma 0xA5) |
  | rfcr | 0xFF800028 | 0x3EC | RFCR | 16 (**sin** firma 0xA4 — ver duda) |
  | mcr | 0xFF800014 | 0xC00A0E24 (con máscara 0xFFFFFFFB en la 1ª escritura) | MCR | 32 |
  | sdmr3_trigger_addr | — | 0xFF940190 (byte 0xFF) | **SDMR3** (SDRAM Mode Register, área 3) | 8, trigger |

  `sdmr3_trigger_addr` cae en `0xFF940000–0xFF97FFFC` = rango de **SDMR3**;
  el store de 1 byte no escribe un dato real — el modo SDRAM se codifica en
  los bits de la propia dirección (truco estándar SH7750 de "mode register
  set"). Confirmado en el decompilado: `**(undefined1 **)(uVar1+0x28) = 0xff;`.

- El bloque BCR1/BCR2/WCR1-3/RTCSR/RTCOR/RTCNT/RFCR/MCR-enmascarado/
  SDMR3-trigger/MCR-sin-máscara/espera-RFCR>8 se ejecuta, pero la 2ª pasada
  **no es una repetición idéntica** — confirmado leyendo el ASM instrucción a
  instrucción (0x84-0x118) y con capstone, no solo el decompilado de Ghidra:
    - 1ª pasada (0x88-0xDE): BCR1, BCR2, WCR1, WCR2, WCR3, RTCSR, RTCOR,
      RTCNT, RFCR, **luego** MCR&0xFFFFFFFB, trigger SDMR3 (byte 0xFF a
      0xFF940190), MCR sin máscara, poll RFCR>8.
    - 2ª pasada (0xE0-0x118): MCR&0xFFFFFFFB, trigger SDMR3 **otra vez**,
      pero esta vez **antes** de RTCSR/RTCOR/RTCNT/RFCR; luego MCR sin
      máscara, poll RFCR>8.
  Es decir: MCR-enmascarado y el trigger SDMR3 sí se repiten en la 2ª pasada
  (una versión anterior de esta nota decía lo contrario), solo que cambian
  de posición relativa a los RTC. Hipótesis sin confirmar: doble ciclo de
  refresco defensivo antes de habilitar acceso pleno a la SDRAM.
- Duda abierta: `rfcr=0x3EC` no lleva la firma `0xA4xx` que sí llevan
  RTCSR/RTCOR/RTCNT. Puede que RFCR en este silicio no la requiera, o que el
  campo se reinterprete distinto.
- Confianza: **alta** en direcciones y mecánica; **media** en el motivo del
  doble ciclo y en el valor exacto codificado por el trigger SDMR3.

## 0x00000204 → `boot_regtable_init`

- Firma: `void boot_regtable_init(void)`, **noreturn**. Termina saltando a
  `FUN_000002c0` (boot_memtest) o `FUN_00000350` (boot_hw) — ambos fuera de
  este lote; se creó un límite de función vacío en 0x2C0 (ver "Límites
  arreglados") solo para que Ghidra no le anexara el body de boot_memtest.

Seis bloques:

1. **0x204–0x218** — copia genérica tabla→registros: `g_reg_tbl1_count_and_ptrs`
   (dword `count=27` + 27 punteros destino, ROM 0xA10) recibe los 27 valores
   de `g_reg_tbl1_values` (ROM 0xA80), uno a uno. Direcciones destino
   (identificadas leyendo cada puntero):

   Tabla **corregida** tras cruzar con `~/Coding/flycast` (`core/hw/holly/sb.h`,
   `core/hw/pvr/pvr_regs.h`, `core/hw/naomi/atomiswave.cpp`):

   | # | Dirección | Registro | Conf. |
   |---|---|---|---|
   | 0 | 0xA05F8008 | SOFTRESET (PVR2 CORE&TA software reset) | A |
   | 1 | 0xA05F68A0 | SB_RBSPLT (SH4 Root Bus split enable) | A |
   | 2 | 0xA05F6C80 | SB_MSYS (Maple system control) | A |
   | 3 | 0xA05F7480 | SB_G1RRC (System ROM read access timing) | A |
   | 4 | 0xA05F7484 | SB_G1RWC (System ROM write access timing) | A |
   | 5 | 0xA05F7488 | SB_G1FRC (Flash ROM read access timing) | A |
   | 6 | 0xA05F748C | SB_G1FWC (Flash ROM write access timing) | A |
   | 7 | 0xA05F7490 | SB_G1CRC (GD PIO read access timing) | A |
   | 8 | 0xA05F7494 | SB_G1CWC (GD PIO write access timing) | A |
   | 9 | 0xA05F74A0 | SB_G1GDRC (GD-DMA read access timing) | A |
   | 10 | 0xA05F74A4 | SB_G1GDWC (GD-DMA write access timing) | A |
   | 11 | 0xA05F780C | SB_ADDIR (AICA:G2-DMA direction) | A |
   | 12 | 0xA05F7810 | SB_ADTSEL (AICA:G2-DMA trigger select) | A |
   | 13 | 0xA05F782C | SB_E1DIR (Ext1:G2-DMA direction) | A |
   | 14 | 0xA05F7830 | SB_E1TSEL (Ext1:G2-DMA trigger select) | A |
   | 15 | 0xA05F784C | SB_E2DIR (Ext2:G2-DMA direction) | A |
   | 16 | 0xA05F7850 | SB_E2TSEL (Ext2:G2-DMA trigger select) | A |
   | 17 | 0xA05F786C | SB_DDDIR (Dev:G2-DMA direction) | A |
   | 18 | 0xA05F7870 | SB_DDTSEL (Dev:G2-DMA trigger select) | A |
   | 19 | 0xA05F7890 | SB_G2DSTO (G2/DS timeout) | A |
   | 20 | 0xA05F7894 | SB_G2TRTO (G2/TR timeout) | A |
   | 21 | 0xA05F78BC | SB_G2APRO (G2-DMA address range) | A |
   | 22 | 0xA05F80A8 | SDRAM_CFG (PVR2, texture memory control) | A |
   | 23 | 0xA05F80A0 | SDRAM_REFRESH (PVR2, texture memory refresh counter) | A |
   | 24 | 0xA05F8008 | SOFTRESET (repetida, ver #0) | A |
   | 25 | 0xA05F8030 | SPAN_SORT_CFG (PVR2, span sorter control) | A |
   | 26 | 0xFFA00040 | SH-4 DMAC, DMAOR | A |

   **CORRECCIÓN a una versión anterior de este documento**: los índices 3–10
   se habían identificado como bloque GD-DMA (`SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST`)
   — eso era incorrecto. Son **timings del bus G1** (`SB_G1RRC/RWC/FRC/FWC/CRC/CWC/GDRC/GDWC`);
   el GD-DMA real vive en otras direcciones (`0x5F7404`+) que este bootrom no
   toca aquí. También se habían dejado sin identificar los índices 1, 2, 11–21,
   22–23, 25 y 26 (`SB_RBSPLT`, `SB_MSYS`, el bloque G2-DMA, `SDRAM_CFG`,
   `SDRAM_REFRESH`, `SPAN_SORT_CFG`, `DMAOR`) — ya identificados arriba.

   Los 27 *valores* (`g_reg_tbl1_values`) no se decodificaron campo a campo
   (falta de tiempo) — quedan como TODO.

2. **0x21A–0x226** — lee `*0xFF800030` (**PDTRA**, SH-4 Port Data Register A)
   con `mov.w` y aísla bits 9:8 (`shlr8` + `and 3`). **RESUELTO** (antes
   hipótesis de "strap de placa/modelo"): en
   `~/Coding/flycast/core/hw/sh4/modules/bsc.cpp` (`read_BSC_PDTRA` — usado
   para Atomiswave porque `platform.isNaomi()` es **falso** para AW, AW tiene
   su propio enum `DC_PLATFORM_ATOMISWAVE`; solo Naomi/Naomi2/SystemSP usan
   el handler alternativo `read_BSC_PDTRA_arcade`, que lee un ID serie de
   EEPROM y no tiene bits 9:8 útiles) el valor devuelto es
   `tfinal |= config::Cable << 8;` — **bits 9:8 de PDTRA = tipo de cable de
   video**, exactamente el mismo mecanismo que el Dreamcast real (mismo
   comentario "as seen on chankast" en el código de flycast).
   `config::Cable` (`core/cfg/option.h`): `0`/`1` = VGA, `2` = RGB,
   `3` = TV Composite.
   - valor 0 (VGA) → tabla `g_hw_mode_table0` (ROM 0xB40), tag=1
   - valor 2 (RGB) → tabla `g_hw_mode_table2` (ROM 0xB90), tag=`g_hw_mode_tag2`=0x201
   - valor 1 (VGA) o 3 (Composite) → tabla `g_hw_mode_table13` (ROM 0xB90,
     **la misma que la de valor 2**), tag=`g_hw_mode_tag13`=0x301

   Es decir: la BIOS elige una de 3 tablas de 20 registros PVR2 (bloque 3,
   SPG/VO/FB) según el cableado de video del cabinet — tiene pleno sentido,
   esos registros son justo los de sincronismo/salida de video. El tag se
   escribe en `*0xA0702C00` (`g_hw_mode_tag_dst`). Se buscó `0xA0702C00` en
   `~/Coding/flycast` (grep amplio en `core/`, excluyendo `deps/`) y **no
   aparece** — flycast no modela este registro bajo ese nombre/dirección.
   Sigue sin identificar; hipótesis: registro propio de la placa AW que el
   emulador no necesita simular. Confianza **alta** en "es tipo de cable",
   **baja** en el significado de `0xA0702C00`.
3. **0x26A–0x27C** — misma mecánica de copia genérica: `g_reg_tbl2_count_and_ptrs`
   (`count=20` + 20 punteros, ROM 0xAEC, **todos** en el rango PVR2
   `0xA05F80xx/81xx`) recibe los 20 valores de la tabla elegida en el paso 2.
   Es el init completo de **SPG** (sync pulse generator) + **VO** (video
   output) + **FB** (framebuffer) del PVR2, confirmado nombre por nombre en
   `~/Coding/flycast/core/hw/pvr/pvr_regs.h`:

   | # | Dirección | Registro |
   |---|---|---|
   | 0 | 0xA05F8044 | FB_R_CTRL |
   | 1 | 0xA05F805C | FB_R_SIZE |
   | 2 | 0xA05F80CC | SPG_VBLANK_INT |
   | 3 | 0xA05F80D0 | SPG_CONTROL |
   | 4 | 0xA05F80D4 | SPG_HBLANK |
   | 5 | 0xA05F80D8 | SPG_LOAD |
   | 6 | 0xA05F80DC | SPG_VBLANK |
   | 7 | 0xA05F80E0 | SPG_WIDTH |
   | 8 | 0xA05F80EC | VO_STARTX |
   | 9 | 0xA05F80F0 | VO_STARTY |
   | 10 | 0xA05F80E8 | VO_CONTROL |
   | 11 | 0xA05F80C8 | SPG_HBLANK_INT |
   | 12 | 0xA05F8068 | FB_X_CLIP |
   | 13 | 0xA05F806C | FB_Y_CLIP |
   | 14 | 0xA05F805C | FB_R_SIZE (repetida, ver #1) |
   | 15 | 0xA05F804C | FB_W_LINESTRIDE |
   | 16 | 0xA05F8118 | Y_COEFF |
   | 17 | 0xA05F80F4 | SCALER_CTL |
   | 18 | 0xA05F8048 | FB_W_CTRL |
   | 19 | 0xA05F8044 | FB_R_CTRL (repetida, ver #0) |

   `FB_R_CTRL`/`VO_CONTROL` coinciden con los que el README ya documentaba
   desde 0x0484/`FUN_00000350` (otro lote) — se tocan dos veces durante el
   boot. Los valores de `g_pvr_cfg_table_case0`/`g_pvr_cfg_table_case123`
   (20 dwords cada una) no se decodificaron campo a campo (TODO).
4. **0x27E–0x28C** — copia 12 halfwords (24 bytes) desde `g_ram_stub_src`
   (ROM 0x17C) hacia `g_ram_stub_dst` = **0xAC000000** (base física de la
   SDRAM; mismo físico que 0x0C000000/0x8C000000). Los 24 bytes fuente **no
   son relleno**: interpretados como instrucciones SH-4 forman
   `nop*3; sleep; bra $-2; nop; [2 words en 0]; nop*2; rte; nop` — un stub
   mínimo de "sleep infinito" + "rte vacío". Hipótesis sin confirmar: red de
   seguridad instalada en la base de RAM antes de que el cart cargue su
   propio código, por si algo salta a una dirección inválida cerca de ahí.
5. **0x28E–0x292** — `*0xA05F8040 = 0` (`g_vo_border_col_addr` /
   `g_vo_border_col_val`). **CORRECCIÓN a una versión anterior de este
   documento**: `0xA05F8040` es **VO_BORDER_COL** (Border area color), **no**
   PARAM_BASE — confirmado en `~/Coding/flycast/core/hw/pvr/pvr_regs.h`
   (`VO_BORDER_COL_addr = 0x40`, relativo a la base PVR2 `0xA05F8000`).
6. **0x294–0x2A0** — lee `*0xA0600280` (`g_aw_coin_input_addr`) y prueba bits
   0-1: si `!=0` → salta a boot_memtest (0x2C0); si `==0` → salta a
   `FUN_00000350` (boot_hw), **saltándose el test de RAM**.
   **CORRECCIÓN a una versión anterior de este documento**: `0xA0600280` NO
   es un "registro de modo/detección de placa" genérico. Semántica confirmada
   en `~/Coding/flycast/core/hw/naomi/atomiswave.cpp` (comentario original de
   flycast, `case 0x280`):
   ```
   0x00600280 r  0000dcba
     a/b - 1P/2P coin inputs (JAMMA), active low
     c/d - 3P/4P coin inputs (EX. IO board), active low
     (ab == 0) -> BIOS skip RAM test
   ```
   Es el **lector de monedas JAMMA/EX-IO** de Atomiswave. Con las entradas de
   moneda 1P+2P activas (bits `ab`=00, "insertada"/simulada) al encender, la
   BIOS se salta el test de RAM aquí **y** el logo (README, 0x0390 en
   `FUN_00000350`, otro lote). flycast fuerza el skip devolviendo 0 en la
   primera lectura tras el boot (variable `aw_ram_test_skipped`).

Confianza global: **alta** en la mecánica y en casi todas las
direcciones/registros/semánticas (confirmados contra `~/Coding/flycast`,
incluyendo ahora el strap PDTRA = tipo de cable de video); **baja**
únicamente en el significado de `g_hw_mode_tag_dst`/0xA0702C00 (no aparece en
flycast).

## Límites arreglados en Ghidra

- `boot_bootrom_readsweep` creada en 0x5C: cuerpo 0x5C–0x71 (antes, al no
  existir 0x84 como función, se había tragado 360 bytes hasta ~0x1A4).
- `boot_bsc_sdram_init` creada en 0x84: cuerpo 0x84–0x11B (correcto, termina
  justo antes del literal pool 0x11C).
- `boot_regtable_init` creada en 0x204: cuerpo 0x204–0x2A1 (correcto,
  termina en el `bra FUN_00000350` + delay slot, justo antes del pool
  0x2A2–0x2BF). **Requirió** crear un límite de función vacío en **0x2C0**
  (`FUN_000002c0`, sin renombrar — pertenece a `boot_memtest`, otro lote)
  porque sin él Ghidra le anexaba a `boot_regtable_init` todo el cuerpo de
  boot_memtest (0x2C0–0x30E) al seguir el `bra`/`bt` hacia ahí. Aviso al
  orquestador: **se creó `FUN_000002c0` como split point**, no se tocó
  0x350/0x484/0x538 ni se les cambió nombre/firma.
- Literal pools verificados como datos (no código) tras los cambios:
  0x38–0x5B (ya era datos, sin tocar), 0x74–0x83 (ya era datos), 0x11C–0x203
  (struct/array aplicados; **se limpiaron instrucciones falsas** que una
  llamada exploratoria a `disassemble_bytes` había creado por error en
  0x180–0x193 y 0x200 — ver nota abajo), 0x238–0x263 y 0x2A2–0x2BF (ya eran
  datos, no se tocaron como bloque porque tienen código real intercalado:
  0x250–0x263 y 0x264–0x29E son parte del cuerpo de `boot_regtable_init`).

**Nota sobre `disassemble_bytes`**: esta herramienta del MCP puede mutar el
programa (no es de solo lectura pese al nombre) cuando no se le pasa
`dry_run`. Una llamada de sondeo sobre 0x11C–0x203 generó instrucciones
falsas en 0x180–0x193 y 0x200 (bytes que decodifican por coincidencia/diseño
como `nop/sleep/bra/rte` — ver bloque 4 de `boot_regtable_init` arriba, es
precisamente el stub que se copia a RAM). Se corrigió aplicando
`undefined1[132]` sobre 0x17C–0x1FF (`clear_existing=true`), quedando como
dato. Aviso para otros agentes: usar `dry_run=true` al sondear rangos que no
se sabe con certeza que son código.

## Structs creados

- **`BscRegAddrTable`** (44 bytes, en `0x00000124`): 11 campos `uint`
  (`bcr1_addr`…`mcr_addr`, con `mcr_mask` en offset 0x24). Ver tabla arriba.
- **`BscRegValues`** (44 bytes, en `0x00000150`): 11 campos `uint`
  (`bcr1`…`mcr`, `sdmr3_trigger_addr` en offset 0x28). Ver tabla arriba.

## Arrays tipados

- `g_reg_tbl1_count_and_ptrs` (ROM 0xA10): `uint[28]` (count + 27 punteros).
- `g_reg_tbl1_values` (ROM 0xA80): `uint[27]`.
- `g_reg_tbl2_count_and_ptrs` (ROM 0xAEC): `uint[21]` (count + 20 punteros).
- `g_pvr_cfg_table_case0` (ROM 0xB40): `uint[20]`.
- `g_pvr_cfg_table_case123` (ROM 0xB90): `uint[20]` (termina exactamente donde
  empieza la anterior — 0xB40+80=0xB90 —, confirma el conteo de 20).

## Correcciones aplicadas al README

`docs/decomp/bios/README.md` (aplicadas directamente, ver historial de edits):

1. **Tabla de hardware / flujo de boot**: `0xFF80000C` es **WCR2**, no CCR;
   `0xFF00001C` es **CCR**, no "BSC BCR1 (¿?)". Estaban invertidas — corregido.
2. **Duda #2** ("bits 8-9 de un registro elegido desde tabla en 0x21E"): es
   una lectura de **PDTRA** (`0xFF800030`) — corregido, con el detalle de los
   3 casos (0 / 2 / 1-3) de este documento.
3. Inventario de hardware ampliado y **re-corregido** una segunda vez tras
   cruzar con `~/Coding/flycast` (checkout disponible en esta máquina, no en
   la pasada anterior): el bloque 0xA05F7480-74A4 son timings **G1**
   (`SB_G1RRC/RWC/FRC/FWC/CRC/CWC/GDRC/GDWC`), no GD-DMA como se había escrito
   antes. `0xA05F8040` es **VO_BORDER_COL**, no PARAM_BASE.
4. `0xA0600280` — **corregido**: no es un "registro de modo" genérico, es el
   lector de monedas JAMMA/EX-IO (`core/hw/naomi/atomiswave.cpp`). Ver bloque
   6 de `boot_regtable_init` arriba.
5. `0xA0702C00` buscado en `~/Coding/flycast` (grep en `core/`, sin `deps/`):
   no aparece. Sigue sin identificar.

## Nota de sesión (pasada de correcciones)

Esta segunda pasada corrige una primera versión de este documento que se
escribió **sin** checkout de flycast disponible localmente (se asumió que no
lo había). El coordinador confirmó que sí existe en `~/Coding/flycast` y dio
los archivos a revisar (`core/hw/holly/sb.h`, `core/hw/pvr/pvr_regs.h`,
`core/hw/naomi/atomiswave.cpp`, `core/hw/naomi/awcartridge.cpp`). Todas las
direcciones marcadas antes como "sin identificar" o con nombre tentativo en
las tablas 1 y 2 de `boot_regtable_init`, más `0xA05F8040` y `0xA0600280`, se
corrigieron o confirmaron contra esa fuente. Lo único que sigue sin
identificar tras el cruce es `0xA0702C00` (no aparece en flycast) y el
significado exacto del strap PDTRA bits9:8.

## HAL (propuesta, no implementada)

- `boot_bsc_sdram_init` → `hal_sh4.h`: `hal_sh4_bsc_init(const BscConfig *cfg)`
  que encapsule BCR1/BCR2/WCR1-3/RTCSR/RTCOR/RTCNT/RFCR/MCR + el trigger
  SDMR3 (probablemente como una función separada `hal_sh4_sdram_mode_set(uint32_t encoded_mode)`
  dado que la dirección codifica el modo).
- `boot_regtable_init` bloque 1 y 3 (tablas genéricas de registros) →
  `hal_holly.h`/`hal_pvr.h`: una función genérica
  `hal_apply_reg_table(const uint32_t *dst_ptrs, const uint32_t *values, uint32_t count)`
  cubre ambos bloques sin necesidad de HAL específica por registro; los
  registros individuales (`SB_G1RRC`, `SB_RBSPLT`, `SB_MSYS`, el bloque
  G2-DMA, `SOFTRESET`/`SDRAM_CFG`/`SDRAM_REFRESH`/`SPAN_SORT_CFG` de PVR2,
  `FB_R_CTRL`/`FB_R_SIZE`/`SPG_*`/`VO_*`/`FB_W_*`/`Y_COEFF`/`SCALER_CTL`, todos
  ya identificados y confirmados contra flycast) quedan como constantes con
  nombre en `hal_holly.h`/`hal_pvr.h`.
- Lectura de PDTRA (bits 9:8) → `hal_sh4.h`: `hal_sh4_read_board_strap(void)`.
- Escritura de `0xA0702C00` → `hal_holly.h` (o header nuevo `hal_aw.h` para
  registros propios de la placa Atomiswave): `hal_aw_set_hw_mode_tag(uint32_t tag)`,
  sin decidir semántica hasta confirmar en runtime (no aparece en flycast).
- Copia del stub a `0xAC000000` → no es HAL de hardware (es RAM), pero si se
  decide preservar el comportamiento, candidato a
  `hal_sh4_install_ram_safety_stub(void)` o simplemente datos estáticos en el
  puerto.
- Lectura de `0xA0600280` → `hal_aw.h`: `hal_aw_read_coin_input(void)` (lector
  JAMMA/EX-IO, no un "registro de modo").

## Hipótesis a confirmar en runtime (flycast)

*(No ejecutado en este lote — sin autorización de runtime. `0xA0600280` y
`0xFF800030` ya tienen semántica confirmada por código fuente de flycast, no
hace falta runtime para esas dos — quedan igual como confirmación cruzada.)*

1. Watchpoint de escritura en `0xA0702C00` para confirmar que es un registro
   real (si flycast lo trata como RAM sin mapear, el valor solo importa para
   lógica interna del propio bootrom más adelante — grep de lecturas
   posteriores a esa dirección en el resto de la ROM ayudaría primero,
   estáticamente; ya se comprobó que no aparece en flycast, así que el
   watchpoint solo tiene sentido si además se corre en hardware real o en un
   emulador más completo).
2. Comprobar si el emulador realmente ejecuta el stub `sleep/rte` copiado a
   `0xAC000000` en algún momento (breakpoint ahí) — confirmaría o descartaría
   la hipótesis de "red de seguridad".
3. Confirmar si el bloque BCR1/BCR2/WCR1-3/RTCSR/RTCOR/RTCNT/RFCR/MCR/SDMR3
   de `boot_bsc_sdram_init` tiene efecto observable distinto en la 2ª pasada,
   y por qué la 2ª pasada mueve MCR-enmascarado+trigger-SDMR3 a **antes** de
   los RTC en vez de después como en la 1ª (p. ej. leer MCR/RFCR entre
   pasada 1 y 2).

*(El punto "qué strap devuelve flycast para PDTRA bits9:8" ya no requiere
runtime: resuelto estáticamente vía `core/hw/sh4/modules/bsc.cpp` —
`config::Cable` de flycast decide directamente el caso. Con el cable por
defecto de flycast (VGA=0/1) el boot debería tomar `g_hw_mode_table0` o
`g_hw_mode_table13` según el valor exacto por defecto de `config::Cable`.)*
