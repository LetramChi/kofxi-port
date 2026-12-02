/*
 * gfx.c — módulo `gfx` de la BIOS (bios0.ic23, 0x0000-0x09E0).
 * Ver decomp/bios/include/gfx.h y docs/decomp/bios/gfx.md.
 */

#include "gfx.h"

#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_rom.h"

/* 0x00000318 | gfx_lfsr_next | lifted */
uint32_t gfx_lfsr_next(uint32_t seed)
{
    /* LFSR de Galois de 32 bits, polinomio x^32+x^22+x^2+x+1. Taps
       confirmados leyendo el pool de constantes 0x340-0x34C: shld con
       -1,-21,-31,+1. `shld Rm,Rn` en SH-4 desplaza Rn por el valor con
       signo de Rm; con Rm negativo el desplazamiento es a la DERECHA y es
       LÓGICO (sin extensión de signo), por eso t1/t2/t3 son shifts sin
       signo aquí. */
    uint32_t t1 = seed >> 1;
    uint32_t t2 = seed >> 21;
    uint32_t t3 = seed >> 31;
    uint32_t low_bit = (seed ^ t1 ^ t2 ^ t3 ^ 1u) & 1u;

    return low_bit | (seed << 1);
}

/* 0x0000046C | gfx_blit_rom_to_vram | lifted */
void gfx_blit_rom_to_vram(uint32_t dst_offset, uint32_t src_rom_off,
                           uint32_t dst_base, uint32_t width_dwords,
                           uint32_t height)
{
    /* ORIGINAL: el bucle externo (`dt r6` / `bf 0x46c`) salta al INICIO de
       la función, así que `dst_base = dst_base + dst_offset` (la primera
       instrucción, `add r2,r4`) se re-ejecuta en CADA fila, no una sola vez
       al entrar. dst_offset funciona como stride por fila (sumado antes de
       escribir cada fila, incluida la primera). src_rom_off, en cambio,
       NO se reinicia por fila: la fuente se lee de forma lineal y continua,
       width_dwords*height dwords en total (r3 solo se auto-incrementa con
       @r3+, nunca se recarga). */
    do {
        dst_base = dst_base + dst_offset;

        uint32_t dst_row = dst_base;
        uint32_t col = width_dwords;
        do {
            uint32_t val = rom_rd_u32le(src_rom_off);
            src_rom_off += 4;

            hal_mmio_write32(dst_row, val);
            dst_row += 4;

            col--;
        } while (col != 0);

        height--;
    } while (height != 0);
}

/* 0x0000097C | gfx_wait_vsync_n | lifted */
void gfx_wait_vsync_n(uint32_t count)
{
    /* Espera `count` vsyncs completos: por cada uno, primero a que el bit
       de vblank de SPG_STATUS baje y luego a que vuelva a subir
       (flanco inactivo->activo). mov.l = acceso de 32 bits, igual que el
       original. */
    do {
        while ((hal_mmio_read32(PVR_SPG_STATUS) & PVR_SPG_STATUS_VSYNC) != 0) {
            /* espera a que el bit de vblank baje */
        }
        while ((hal_mmio_read32(PVR_SPG_STATUS) & PVR_SPG_STATUS_VSYNC) == 0) {
            /* espera a que el bit de vblank suba */
        }
        count--;
    } while (count != 0);
}

/* 0x0000099C | gfx_draw_string | lifted */
void gfx_draw_string(uint32_t str_rom_off, uint32_t vram_dst, uint32_t len)
{
    /* Constantes leídas del pool de literales de la ROM en 0x9E4-0x9FC
       (bios0.ic23, confirmadas leyendo la imagen de la ROM):
         0x9e4 = 0xFF    máscara de byte de carácter
         0x9e8 = 0xC98   base de la fuente 16x16 1bpp en ROM.
                         ORIGINAL: la nota gfx.md decía 0x0CA8; el valor real
                         del pool es 0xC98 (verificado: el glifo de ' ' ahí
                         son 32 bytes en cero y el de '0' tiene forma de
                         dígito).
         0x9ec = 0x8000  bit inicial de cada fila del glifo (columna
                         izquierda primero)
         0x9f0 = 0x528A  color de fondo (bit de glifo = 0)
         0x9f4 = 0xFFFF  color de trazo (bit de glifo = 1)
         0x9f8 = 0x500   stride de VRAM por fila de píxeles (bytes)
         0x9fc = 0x20    avance horizontal por carácter (bytes) */
    const uint32_t char_mask    = 0xFFu;
    const uint32_t font_base    = 0xC98u;
    const uint32_t bit_mask0    = 0x8000u;
    const uint16_t color_bg     = 0x528Au;
    const uint16_t color_fg     = 0xFFFFu;
    const uint32_t row_stride   = 0x500u;
    const uint32_t char_advance = 0x20u;

    do {
        /* mov.b @r1+ extiende signo al leer el byte; el `and` con 0xFF que
           sigue cancela esa extensión, así que el resultado es simplemente
           el valor del byte sin signo. En el original r1 apunta a la BIOS
           ROM mapeada; aquí se representa como offset en hal_rom_data(). */
        uint32_t c = (uint32_t)rom_rd_u8(str_rom_off);
        str_rom_off += 1u;

        /* glifo = base + (c - 0x20) * 32 (32 bytes = 16 filas x 2 bytes).
           ORIGINAL: si c < 0x20 esta resta hace wraparound de 32 bits
           (sin chequeo de rango), igual que en el ASM. */
        uint32_t glyph_off = font_base + ((c & char_mask) - 0x20u) * 0x20u;

        uint32_t row_dst = vram_dst;
        uint32_t row_count = 16;
        do {
            uint16_t bits = rom_rd_u16le(glyph_off);
            glyph_off += 2;

            uint32_t col_dst = row_dst;
            uint32_t bit_mask = bit_mask0;
            uint32_t col_count = 16;
            do {
                uint16_t pixel = ((uint32_t)bits & bit_mask) != 0 ? color_fg : color_bg;
                hal_mmio_write16(col_dst, pixel);
                col_dst += 2;

                bit_mask >>= 1;
                col_count--;
            } while (col_count != 0);

            row_dst += row_stride;
            row_count--;
        } while (row_count != 0);

        vram_dst += char_advance;
        len--;
    } while (len != 0);
}
