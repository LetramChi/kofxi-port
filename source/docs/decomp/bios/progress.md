# Progreso decompilación: bios

| addr | nombre | módulo | estado | archivo C | notas |
|------|--------|--------|--------|-----------|-------|
| 0x00000000 | boot_reset | boot_init | verified | decomp/bios/src/boot_init.c | noreturn; corrige CCR/WCR2 invertidos en README |
| 0x0000005C | boot_bootrom_readsweep | boot_init | verified | decomp/bios/src/boot_init.c | noreturn; función creada en este lote |
| 0x00000084 | boot_bsc_sdram_init | boot_init | verified | decomp/bios/src/boot_init.c | PASS en vuelta 2 (2ª pasada: MCR&mask + SDMR3 antes de los RTC) |
| 0x00000204 | boot_regtable_init | boot_init | verified | decomp/bios/src/boot_init.c | noreturn; función creada; requirió split en 0x2C0; tablas 1/2 y strap PDTRA (=cable de video) y 0xA0600280 (=monedas JAMMA) confirmados contra ~/Coding/flycast en pasada de correcciones |
| 0x000002C0 | boot_memtest_run | boot_memtest | verified | decomp/bios/src/boot_memtest.c | noreturn; siempre salta a boot_hw_init (pase o falle); test host confirma 4M words por pasada |
| 0x00000318 | gfx_lfsr_next | gfx | verified | decomp/bios/src/gfx.c | LFSR 32-bit, formula confirmada |
| 0x00000350 | boot_hw_init | boot_hw | verified | decomp/bios/src/boot_hw.c | noreturn; GD-DMA header cart 256B a 0x0C010000; AW_EPR_OFFSETL/H identificados contra flycast |
| 0x000003D0 | boot_video_show_logo | boot_video | verified | decomp/bios/src/boot_video.c | noreturn; 3 blits de logo confirmados (60x72/88x48/16x16) |
| 0x00000484 | boot_video_splash_wait | boot_video | verified | decomp/bios/src/boot_video.c | noreturn; display on, 300 vsyncs, fill 0x528A528A, ERROR 00 si g_ram_test_error_marker==0xFF |
| 0x0000046C | gfx_blit_rom_to_vram | gfx | verified | decomp/bios/src/gfx.c | 3 callers (0x406/0x412/0x41E), 2 xrefs agregadas a mano |
| 0x00000538 | boot_cart_check | boot_cart | verified | decomp/bios/src/boot_cart.c | header SYSTEM_X_APP; ERROR 01 y render/parpadeo preservados; test host cubre rutas válida/inválida |
| 0x000007A4 | boot_backup_check | boot_backup | verified | decomp/bios/src/boot_backup.c | compara ID; NOTICE; borra 3 sectores AMD y programa 64 bytes; test host cubre match/mismatch |
| 0x000008C0 | boot_launch_game | boot_launch | verified | decomp/bios/src/boot_launch.c | DMA desde parámetros del header, CCR/SR y salto a entry; secuencia verificada en test host |
| 0x0000097C | gfx_wait_vsync_n | gfx | verified | decomp/bios/src/gfx.c | espera N vsyncs, SPG_STATUS |
| 0x0000099C | gfx_draw_string | gfx | verified | decomp/bios/src/gfx.c | fuente 16x16 1bpp en 0x0C98 |

## Fase 3 — integración (estado al 2026-09-19)

Build y tests en host (`decomp/bios/CMakeLists.txt`, C99, `-Werror`):

```
cmake -S decomp/bios -B build/bios \
  -DATOMISWAVE_BIOS_ROM=$PWD/roms/bios0.ic23 \
  -DATOMISWAVE_CART_IMAGE=$PWD/decrypted/ax3201p01.fmem1.dec
cmake --build build/bios && (cd build/bios && ctest --timeout 120)
```

| Test | Qué comprueba |
|---|---|
| `bios_midboot`, `bios_finalboot` | tests por módulo con HAL propia (memtest/hw/video y cart/backup/launch, rutas válidas y de error) |
| `bios_smoke_boot` | boot completo contra la HAL stub (`decomp/hal/stub/`) hasta el salto al entry |
| `bios_trace_generate` + `bios_trace_vs_flycast` | boot completo contra la stub, traza MMIO filtrada igual que flycast y comparada con `tests/fixtures/kofxi_boot_mmio_rle.jsonl`: **1072/1072 transiciones idénticas** (op, ancho, dirección, valor, orden) |

La traza de referencia sale de flycast instrumentado (`KOFXI_BIOS_MMIO_TRACE`,
`~/Coding/flycast/core/hw/sh4/sh4_mem.cpp`) y se normaliza con
`scripts/normalize_bios_mmio_trace.py`; la comparación es
`scripts/compare_bios_mmio_trace.py`. Se verificó que detecta errores (mutación
en `boot_hw.c` → divergencia en la transición 79).

Condiciones que la stub replica de esa captura: header real del cart, flash de
backup borrada (camino NOTICE, con modelo mínimo de comandos AMD), monedas 0
y luego 0xF (salta el test de RAM y muestra el logo), PDTRA = 0, RFCR leído
como 0x11 (`hal_stub_force_read`), vsync que empieza a mitad de frame.

Límites de la cobertura en runtime: la traza solo incluye MMIO (P4 y
0x005F0000–0x0070FFFF), no VRAM, SDRAM ni la flash; y cubre un solo camino
(sin test de RAM, sin ERROR 00/01, sin cable ≠ 0). Esos caminos solo están
cubiertos por los tests por módulo.

## Plan de cierre de la BIOS (después de la Fase 3)

Objetivo: BIOS completa y verificada, no solo el boot normal.

| # | Paso | Estado |
|---|---|---|
| — | ROM reconstruible desde `decomp/bios/asm/bootrom.s` (byte a byte, relocalizable) | hecho |
| 1 | Identificar 0xA6AC–0xFFFF y los 12 bytes de 0x1A000 | hecho (`rom_regions.md`): flash/0x1A000 identificados; la zona de datos no se usa, contenido sin identificar |
| 2 | Validar contra flycast los caminos que solo tienen validación estática: test de RAM, ERROR 00, ERROR 01, cables 1–3, ruta "ID coincide" | hecho: los 7 coinciden con flycast (`scripts/bios/validate_paths.sh`, tests `bios_path_*`) |
| 3 | Bloque X: decidir si es código funcional de la BIOS o residuo | hecho: fragmento incompleto de loader GD-ROM compartido con Sega; cola de programación desde 0xA678 (`rom_regions.md`) |
| 4 | Opcional: fuente y logo como assets editables en el build | pendiente |

## Cómo retomar (estado al 2026-09-19)

- Fase 0 y 1: hechas (ver `README.md`). Fase 2: `gfx`, `boot_init`,
  `boot_memtest`, `boot_hw` y `boot_video` verificados. Los tres últimos están
  cubiertos por `decomp/bios/tests/test_midboot.c`.
- Se corrigió la interfaz portátil de `gfx_draw_string`: sus callers pasan offsets
  de la BIOS ROM y la función lee con `rom_rd_u8`, en vez de desreferenciar
  direcciones SH-4 como punteros del host.
- `boot_cart` (0x538), `boot_backup` (0x7A4) y `boot_launch` (0x8C0) están
  verificados y cubiertos por `decomp/bios/tests/test_finalboot.c`.
- Fase 2 está completa para todo el boot normal 0x0000–0x0969: las 15 funciones
  están en estado `verified` y tienen pruebas host por módulos.
- El probe runtime de `docs/decomp/bios/block_x_runtime.md` validó el mecanismo
  lógico `Z1` con un hit de control en BIOS 0x5C, confirmó ejecución de KOF XI
  en RAM y mantuvo breakpoints lógicos con comparación física para las 24
  entradas conocidas del Bloque X durante todo el boot y 60 segundos
  adicionales, sin hits. El Bloque X queda fuera del port funcional; modos de
  servicio/diagnóstico y otros cartuchos no están cubiertos.
- Fase 3: hecha (ver arriba). Plan cerrado: `INFORME_FINAL.md`. Los ~22 KB de 0xA6AC–0xFFFF siguen sin
  identificar y no forman parte del camino normal demostrado.
- Herramientas: `decomp/CONVENTIONS.md` § Herramientas de Ghidra. Antes de
  lanzar agentes, regenerar `decomp/_ghidra_export/bios/` con
  `scripts/ghidra/export_decomp.py bios` (no está en git).
