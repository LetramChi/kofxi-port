/*
 * hal_rom.h — lectura de la ROM de la BIOS (bios0.ic23, 128 KB).
 *
 * Los datos de la ROM (fuente 16x16, imágenes del logo, strings, tablas grandes)
 * NO se copian al código C: se leen de la imagen de la ROM en runtime. El C
 * recibe offsets de ROM (0x00000000..0x0001FFFF, forma P0) igual que el original.
 *
 * Endianness: la ROM es little-endian (SH-4 LE). Usar siempre estos helpers,
 * nunca casts de puntero sobre el buffer.
 */
#ifndef HAL_ROM_H
#define HAL_ROM_H

#include <stdint.h>

#define BIOS_ROM_SIZE 0x20000u

/* Buffer de la imagen de ROM (lo provee la plataforma). */
const uint8_t *hal_rom_data(void);

static inline uint8_t rom_rd_u8(uint32_t off)
{
    return hal_rom_data()[off];
}

static inline uint16_t rom_rd_u16le(uint32_t off)
{
    const uint8_t *p = hal_rom_data() + off;
    return (uint16_t)(p[0] | (p[1] << 8));
}

static inline uint32_t rom_rd_u32le(uint32_t off)
{
    const uint8_t *p = hal_rom_data() + off;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

#endif /* HAL_ROM_H */
