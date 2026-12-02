/*
 * gfx.h — módulo `gfx` de la BIOS (bios0.ic23, 0x0000-0x09E0).
 *
 * Funciones hoja del bootrom, escritas a mano en SH-4: sin prólogo, sin
 * convención de llamadas estándar. Los parámetros de estas firmas C
 * corresponden a los registros reales documentados en
 * docs/decomp/bios/gfx.md (no al storage r4/r5/r6/r7 que muestra Ghidra).
 */
#ifndef BIOS_GFX_H
#define BIOS_GFX_H

#include <stdint.h>

/* 0x00000318 — PRNG LFSR de Galois de 32 bits (patrón de test de RAM).
   Registros reales: seed en r0, retorno en r0. */
uint32_t gfx_lfsr_next(uint32_t seed);

/* 0x0000046C — copia un bloque rectangular ROM -> VRAM (32 bits por acceso).
   Registros reales: dst_offset=r2, src_rom_off=r3, dst_base=r4,
   width_dwords=r5, height=r6.
   dst_offset se suma a dst_base ANTES de escribir CADA fila (no solo una
   vez); src_rom_off avanza de forma continua a lo largo de todo el bloque
   (no se reinicia por fila). Ver comentario en gfx.c. */
void gfx_blit_rom_to_vram(uint32_t dst_offset, uint32_t src_rom_off,
                           uint32_t dst_base, uint32_t width_dwords,
                           uint32_t height);

/* 0x0000097C — espera `count` vsyncs completos sondeando SPG_STATUS.
   Registro real: count en r0. */
void gfx_wait_vsync_n(uint32_t count);

/* 0x0000099C — dibuja `len` caracteres con la fuente 16x16 1bpp de la ROM.
   Registros reales: str_rom_off=r1, vram_dst=r2, len=r3. El SH-4 original
   trata r1 como una dirección en la BIOS ROM mapeada; el port conserva su
   valor como offset de ROM para leerlo mediante rom_rd_u8. */
void gfx_draw_string(uint32_t str_rom_off, uint32_t vram_dst, uint32_t len);

#endif /* BIOS_GFX_H */
