# BIOS Atomiswave (`roms/bios0.ic23`) — mapa y plan

Fase 1 (mapa), 2026-09-19. Base en Ghidra: **0x00000000** (ver `decomp/CONVENTIONS.md`).
Confianza: **A** alta (literales/asm leídos), **M** media (inferido), **B** baja.

## Layout de la ROM (128 KB)

| Rango | Contenido | Conf. |
|---|---|---|
| 0x0000–0x09E0 | **Bootrom**: asm escrito a mano, sin prólogos ni convención de llamadas. Es lo único que corre en un boot normal. | A |
| 0x0A00–0x0A3F | Tabla que empieza con `"SYSTEM_X_APP    "` (16 bytes comparados con el header del cart) + lista de registros 0xA05Fxxxx | A |
| 0x0BE0–0x0C97 | Strings: copyright, `ERROR 00`/`MAIN MEMORY ERROR`, `ERROR 01`/`ROM CARTRIDGE INCLUDES FATAL ERROR`, `NOTICE`/`ALL BACKUP DATA WAS CLEARED` | A |
| 0x0C98– | Fuente 16×16 1bpp, glifo = `(c-0x20)*0x20` (usada por 0x099C) | A |
| 0x1498, 0x5818, 0x9A18 | Imágenes copiadas a VRAM en el boot (0x03FA–0x0421 vía 0x046C, ver `docs/decomp/bios/boot_video.md`): 60×72, 88×48, 16×16 (16bpp) — logo de arranque | A |
| 0x9E1C–0xA677 | **Bloque X**: fragmento incompleto de loader ISO9660/GD-ROM, compartido casi byte a byte con la BIOS Sega. No funciona en esta posición ni se ejecutó en el probe exhaustivo de entradas (`rom_regions.md`). | A |
| 0xA678–0xA6AB | Patrones de prueba de flash + `BOOTROM WRITE OK`; probable residuo de una utilidad de programación, solo en Sammy. | A/M |
| 0xA698–0xA6AB | `"BOOTROM WRITE OK"` + terminador/padding | A |
| 0xA6AC–0xFFFF | ~22 KB sin formato reconocible (no es imagen), solo en la BIOS de Sammy. Nadie lo referencia ni lo lee en runtime; misma hipótesis que el Bloque X (`rom_regions.md`). | A (no se usa) / M (qué es) |
| 0x10000–0x1FFFF | Flash escribible, particiones GAME 0x10000 (32 KB), RESERVED 0x18000 (8 KB: ID del último cart), **FACTORY 0x1A000 (8 KB, protegida: 12 bytes de registro de fábrica de cada placa)**, USER 0x1C000 (16 KB). KOF XI tiene su propio driver de flash y lee GAME y USER (`rom_regions.md`). | A |

## Flujo del boot (bootrom)

```
0x0000 reset: WCR2(0xFF80000C)=0x618066D8, CCR(0xFF00001C)=0x090D, [0xA05F74E4]=0xA677, jmp 0x5C (P0)
0x005C precarga de caché (lee 0x80..0xA678)                    → 0x0084
0x0084 init BSC/SDRAM (tabla, BCR1/BCR2/WCR1-3/RTCSR/RTCOR/RTCNT/RFCR/MCR
       + trigger SDMR3 en 0xFF940190)                          → 0x0204
0x0204 init de registros por tabla (27 Holly(SB)/G1-timing/PVR2/SH4-DMAC + rama
       segun PDTRA bits9:8 [0xFF800030] = TIPO DE CABLE DE VIDEO (config::Cable
       en flycast) entre 3 tablas de 20 regs PVR2 (SPG/VO/FB) + copia stub
       sleep/rte a SDRAM 0xAC000000 + VO_BORDER_COL 0xA05F8040=0)  → 0x028E
0x028E ¿test de RAM? (bits 0-1 de 0xA0600280, lector de monedas JAMMA 1P/2P:
       ab==0 = monedas activas -> salta) sí → 0x02C0 (boot_memtest_run): llena
       0xAC000000-0xACFFFFFF (0x400000 words = 16 MiB, **corregido**: antes
       decía 0xAC000000–0xAC3FFFFF/4 MiB, el contador real son 0x400000
       *words* no bytes) con LFSR 0x0318 y verifica; si falla: [0x0CFFFFFC]=0xFF.
       Siempre termina saltando a 0x0350 (pase o falle el test)
0x0350 (boot_hw_init) init system bus / G1 (0xA05F74B8=SB_GDAPRO, 7490=SB_G1CRC,
       74A0=SB_G1GDRC, 7000/7004=sin identificar), GD-DMA estándar de Holly
       (SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST en 0xA05F7404/7408/740C/7414/7418)
       header cart 0x100 bytes (256, confirmado) → 0x0C010000, espera bit0 de GDST
0x0390 si [0xA0600280]&3 == 0 (monedas 1P+2P activas) → 0x0538 (salta logo)  | si no → 0x03D0
0x03D0 (boot_video_show_logo) video: regs FB 0xA05F8050/8048, **rellena VRAM
       con 0xFFFFFFFF** (blanco, **corregido**: no es un clear a negro/0), 3
       blits del logo (0x046C) confirmados: 60x72 en 0x1498→0xA503E458,
       88x48 en 0x5818→0xA5043548, 16x16 en 0x9A18→0xA5052668
0x0484 (boot_video_splash_wait) display on, espera vsync, espera 300 frames
       (0x097C), rellena VRAM con 0x528A528A;
       si [0x0CFFFFFC]==0xFF → "ERROR 00 / MAIN MEMORY ERROR" y halt (0x04EA)
0x0538 compara header cart (0xAC010000) con "SYSTEM_X_APP" (0x0A00, 4 words)
       distinto → 0x055C: "ERROR 01 / ROM CARTRIDGE INCLUDES FATAL ERROR",
                  barras en VRAM, bucle infinito de parpadeo (0x0654)
0x07A4 compara 16 words de flash 0xA0018000 con header+0x10
       distinto → "NOTICE / ALL BACKUP DATA WAS CLEARED", borra sector (0x0814,
                  comandos AMD) y graba los 16 words (0x0868), sigue
0x08C0 lee header+0x60..0x6C (params de carga), programa DMA G1
       (0xA05F7000/7404), espera, jmp 0xA0000000|entry → juego
```

## Módulos y unidades de lifting

Una unidad = una función C (asm sin `rts`: los saltos entre unidades se
modelan como llamadas `noreturn`). Orden de trabajo: hojas primero.

| # | Módulo (`decomp/bios/src/`) | Unidades (inicio–fin) | Estado Ghidra |
|---|---|---|---|
| 1 | `gfx.c` (hojas) | 0x0318 LFSR · 0x046C blit de imagen · 0x097C esperar N vsync · 0x099C dibujar string | funciones OK |
| 2 | `boot_init.c` | 0x0000 reset · 0x005C precarga · 0x0084 BSC/SDRAM · 0x0204 regs por tabla | funciones OK (ver `docs/decomp/bios/boot_init.md`) |
| 3 | `boot_memtest.c` | 0x02C0–0x030E test de RAM | verified (ver `boot_memtest.md`) |
| 4 | `boot_hw.c` | 0x0350–0x039D system bus + DMA header | verified (ver `boot_hw.md`) |
| 5 | `boot_video.c` | 0x03D0–0x0425 logo · 0x0484–0x04EA splash + ERROR 00 | verified (ver `boot_video.md`) |
| 6 | `boot_cart.c` | 0x0538–0x0673 check header + ERROR 01 | verified (ver `boot_cart.md`) |
| 7 | `boot_backup.c` | 0x07A4–0x08A3 ID en flash + NOTICE + borrar/grabar | verified (ver `boot_backup.md`) |
| 8 | `boot_launch.c` | 0x08C0–0x0969 DMA del juego + salto | verified (ver `boot_launch.md`) |
| X | bloque 0x9E1C–0xA677 | 24 entradas conocidas + syscalls | residuo de loader GD-ROM; fuera del port funcional (ver abajo) |

Tablas de datos a tipar como arrays: ~~0x011C–0x0200~~ ~~0x0238–0x0260~~ ~~0x02A8–0x02BC~~
tipadas (structs `BscRegAddrTable`/`BscRegValues` + arrays `g_reg_tbl1_*`/`g_reg_tbl2_*`/
`g_pvr_cfg_table_*`, ver `docs/decomp/bios/boot_init.md`), 0x0A00 (parcial: tabla de 27
punteros/valores en 0x0A10/0x0A80 y de 20 en 0x0AEC/0x0B40/0x0B90 tipadas; el resto del
bloque 0x0A00–0x0A3F sin tipar todavía). Pendientes: 0x03A0–0x03CC, 0x04F0–0x0534,
0x054C–0x0550, 0x0674–0x0714, 0x0794–0x07A0 (otros lotes).

## Bloque X (0x9E1C–0xA677): residuo no funcional

- El bootrom nunca lo referencia. Llama rutinas en RAM (0x8C000462…0x8C0010F0,
  0x8CE00000) que no están en la ROM.
- `bsr` a 0x9CDC/0x9CE2/0x9D52/0x9DB8 caen sobre relleno de la fuente, y no hay
  desplazamiento constante que los lleve a las rutinas en RAM (probado): o es
  código muerto o está enlazado para otro layout.
- El parser de directorio ISO9660 en 0xA1F4 usa los campos 0x06/0x0E/0x19/
  0x20/0x21 y sectores 0x800. El núcleo 0x9E34–0xA4A0 es idéntico a la BIOS
  Sega: es un fragmento heredado de loader GD-ROM, incompleto en ambas (A).
- El probe reproducible de `docs/decomp/bios/block_x_runtime.md` armó
  breakpoints lógicos `Z1` en las 24 entradas conocidas (0x9E34–0xA640)
  antes de continuar desde el reset. La comparación por dirección física cubre
  P0/P1/P2 sin escribir la flash. Un control positivo se detuvo en 0x5C;
  después se confirmó que KOF XI ejecutaba en RAM (`PC=0x8C022F2C`) y se
  observaron 60 segundos adicionales sin hits. Resultado: exit `0`, con
  cleanup completo.
- Se excluye del port funcional del boot normal. La evidencia no descarta que un
  modo de servicio, diagnóstico u otro cart pueda llamar al bloque.

## Inventario de hardware (base de la HAL)

| Dir | Ancho | R/W | Sitio | Qué es | Conf. |
|---|---|---|---|---|---|
| 0xFF80000C | 32 | W | 0x0000, 0x0084 | SH-4 WCR2 (Wait Control Register 2, BSC) — **corregido**: antes se listaba como CCR | A |
| 0xFF00001C | 32 | W | 0x0000 | SH-4 CCR (Cache Control Register) — **corregido**: antes se listaba como BCR1 | A |
| 0xFF800000/04/08/10 | 32/16 | W | 0x0084 | BCR1/BCR2/WCR1/WCR3 (BSC), ver `docs/decomp/bios/boot_init.md` | A |
| 0xFF80001C/20/24 | 16 | W | 0x0084 | RTCSR/RTCNT/RTCOR (refresco SDRAM, firma 0xA5 en upper byte) | A |
| 0xFF800028 | 16 | RW | 0x0084 | RFCR (refresh count; sondeado hasta >8) | A |
| 0xFF800014 | 32 | W | 0x0084 | MCR (Memory Control Register) | A |
| 0xFF940000–0xFF97FFFC | 8 (trigger) | W | 0x0084 | SDMR3 (SDRAM Mode Register, area 3): el valor de la dirección codifica el modo, el dato escrito no importa. Confirmado literalmente en flycast (`core/hw/sh4/modules/bsc.cpp`, comentario `BSC SDMR3 H'FF94 xxxx`) | A |
| 0xFF800030 | 16 | R | 0x0204 | SH-4 PDTRA (Port Data Register A); bits 9:8 = **tipo de cable de video** (`config::Cable` en flycast: 0/1=VGA, 2=RGB, 3=Composite; `core/hw/sh4/modules/bsc.cpp:read_BSC_PDTRA`, usado para AW porque `platform.isNaomi()` es falso para Atomiswave) | A |
| 0xA05F74E4 | 32 | W | 0x0000 | Holly/system bus: `sb_write_gdrom_unlock` en flycast (`core/hw/holly/sb.cpp`) — "GDROM unlock register (bios checksumming, etc)" | M |
| 0xA05F7480/84/88/8C/90/94/A0/A4 | 32 | W | 0x0204 | SB_G1RRC/G1RWC/G1FRC/G1FWC/G1CRC/G1CWC/G1GDRC/G1GDWC (timings del bus G1 — **corregido**: NO son GD-DMA start/len/dir/en/st, eso vive en otras direcciones que este bootrom no toca aquí) | A |
| 0xA05F74B8 | 32 | W | 0x0350 | SB_GDAPRO (GD-DMA address range) — valor escrito 0x8843007F | A |
| 0xA05F7000/7004 | 32 | W | 0x0350 | AW_EPR_OFFSETL/AW_EPR_OFFSETH (Atomiswave, `core/hw/naomi/awcartridge.cpp`+`awave_regs.h`): offset de lectura dentro del EPR-ROM del cart; bootrom los pone a 0 (= inicio del EPR-ROM = header) antes del GD-DMA | A |
| 0xA05F7404/7408/740C/7414/7418 | 32 | W/R | 0x0350, 0x08C0 | SB_GDSTAR/GDLEN/GDDIR/GDEN/GDST — GD-DMA estándar de Holly, usa el offset EPR ya fijado; en 0x0350 copia 0x100 bytes (256) del cart a 0x0C010000, poll de GDST bit0 hasta completar | A |
| 0xA05F7080 | 16 | RW | (no usado en este lote) | AW_PIO_DATA: acceso PIO directo sin DMA a la placa de cart (usado más adelante en boot_backup_check/boot_launch_game para flash de la BIOS, otro lote) | M |
| 0xA05F8040 | 32 | W | 0x0204 | PVR2 VO_BORDER_COL (Border area color, =0 al boot) — **corregido**: antes se listaba como PARAM_BASE | A |
| 0xA0702C00 | 32 | W | 0x0204 | registro propio de AW sin identificar (tag según strap PDTRA/cable); buscado en `~/Coding/flycast` (grep en `core/`, sin `deps/`) y no aparece | B |
| 0xA0600280 | 32 | R | 0x0204, 0x0390 | Atomiswave: **lector de monedas JAMMA/EX-IO** — **corregido**: no es un "registro de modo" genérico. Bits `0000dcba`: a/b=monedas 1P/2P (JAMMA), c/d=monedas 3P/4P (board EX-IO), activas en bajo; `(ab==0)` → la BIOS salta el test de RAM (y el logo). Confirmado en `core/hw/naomi/atomiswave.cpp` (comentario original de flycast); flycast fuerza `ab=00` en la primera lectura tras boot | A |
| 0xA05F8044 | 32 | RW | 0x0204, 0x0484 | FB_R_CTRL (display on/read control) | A |
| 0xA05F8048/8050/8054 | 32 | W | 0x0204, 0x03D0, 0x0654 | FB_W_CTRL / FB_R_SOF1/2 | A |
| 0xA05F80E8 | 32 | RW | 0x0204, 0x0496 | VO_CONTROL (blank bit 3) | A |
| 0xA05F810C | 32 | R | 0x097C, 0x0490 | SPG_STATUS (bit 0x2000 vsync) | A |
| 0xA05F68A0, 0xA05F6C80 | 32 | W | 0x0204 | SB_RBSPLT (Root Bus split enable), SB_MSYS (Maple system control) | A |
| 0xA05F780C–0xA05F78BC | 32 | W | 0x0204 | Bloque G2-DMA: SB_ADDIR/ADTSEL, SB_E1DIR/E1TSEL, SB_E2DIR/E2TSEL, SB_DDDIR/DDTSEL, SB_G2DSTO, SB_G2TRTO, SB_G2APRO | A |
| 0xA05F80A8/80A0/8030/8008 | 32 | W | 0x0204 | PVR2 SDRAM_CFG / SDRAM_REFRESH / SPAN_SORT_CFG / SOFTRESET | A |
| 0xFFA00040 | 32 | W | 0x0204 | SH-4 DMAC, registro DMAOR | A |
| 0xA05F80CC/D0/D4/D8/DC/E0/EC/F0/C8/68/6C/4C/118/F4/48 | 32 | W | 0x0204 | PVR2: SPG_VBLANK_INT/CONTROL/HBLANK/LOAD/VBLANK/WIDTH/HBLANK_INT, VO_STARTX/STARTY, FB_X_CLIP/Y_CLIP/W_LINESTRIDE/W_CTRL, Y_COEFF, SCALER_CTL (init completo SPG+VO+FB, ver `docs/decomp/bios/boot_init.md`) | A |
| 0xA5000000+ | 32/16 | W | varios | VRAM (framebuffer) | A |
| 0xAC000000–0xACFFFFFF | 32 | RW | 0x02C0 | SDRAM (test, 16 MiB) — **corregido**: antes decía 0xAC000000–0xAC3FFFFF (4 MiB); el contador real (0x400000, en *words*) cubre 16 MiB | A |
| 0x0CFFFFFC | 32 | RW | 0x0306, 0x04CA | `g_ram_test_error_marker`, marcador de error de RAM (=0xFF) | A |
| 0xAC010000+ | 32 | R | 0x0538, 0x07A4, 0x08C0 | header del cart copiado por DMA | A |
| 0xA0000555 / 0xA00002AA | 8 | W | 0x0814, 0x0868 | comandos AMD a la flash de la BIOS | A |
| 0xA0018000 | 32/8 | RW | 0x07A4, 0x0868 | sector de flash con el ID del último cart | A |

## Dudas abiertas

Sí hay checkout de flycast disponible en esta máquina: `~/Coding/flycast`
(`core/hw/holly/sb.h`, `core/hw/pvr/pvr_regs.h`, `core/hw/naomi/atomiswave.cpp`,
`core/hw/naomi/awcartridge.cpp`, `core/hw/sh4/modules/bsc.cpp`). Casi todo el
inventario de hardware de `boot_init` se confirmó/corrigió cruzando con esas
fuentes (ver tabla arriba y `docs/decomp/bios/boot_init.md`).

1. ~~Nombres exactos de 0xA05F74E4/74B8/7490 y de 0xA0600280~~ **Resuelto**:
   0xA05F74E4 = `sb_write_gdrom_unlock` (Holly); 0xA05F74B8 = SB_GDAPRO;
   0xA05F7490 = SB_G1CRC; 0xA0600280 = lector de monedas JAMMA/EX-IO
   (Atomiswave). Ver tabla de inventario.
2. ~~Significado de la rama en 0x021E~~ **Resuelto**: es una lectura de PDTRA
   (0xFF800030, SH-4 Port Data Register A) bits 9:8 = **tipo de cable de
   video** (`config::Cable` de flycast: VGA/RGB/Composite), mismo mecanismo
   que Dreamcast usa para straps de hardware por GPIO. Confirmado en
   `core/hw/sh4/modules/bsc.cpp` (`read_BSC_PDTRA`).
3. ~~Bloque X en el boot normal~~ **Resuelto**: el probe runtime validó sus
   breakpoints lógicos con un hit de control en 0x5C y no observó ninguna de
   las 24 entradas conocidas durante un boot frío de KOF XI y 60 segundos
   posteriores al inicio del juego. El núcleo es un fragmento residual de
   loader GD-ROM; ver `rom_regions.md`.
4. `0xA0702C00` (tag escrito en 0x0204 según el cable de video, fuera de los
   rangos SH-4/Holly estándar): buscado en `~/Coding/flycast` (grep amplio en
   `core/`, sin `deps/`) y **no aparece** — sigue sin identificar. Requiere
   hardware real o una fuente distinta (no un gap de checkout esta vez).
