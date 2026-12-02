/*
 * hal_mmio.h — acceso crudo a registros de hardware por dirección.
 *
 * Nivel más bajo de la HAL. Lo usa el código que en el original escribe listas
 * de registros (tablas dirección/valor) o hace polling de un registro de estado:
 * la dirección ES el dato, así que no tiene sentido una función semántica por
 * registro. Cuando el significado es claro, preferir una función semántica de
 * hal_pvr.h / hal_sh4.h / etc. implementada encima de esto.
 *
 * Direcciones: siempre la dirección tal como la usa el código original
 * (P2 0xA05F8044, P4 0xFF80000C, ...). La implementación decide cómo
 * mapearla; la HAL stub (decomp/hal/stub/) solo registra cada acceso, y esa
 * traza se compara contra flycast-gdb en la fase de integración.
 *
 * Nombres de registros: ver hal_regs.h (fuente: ~/Coding/flycast core/hw/).
 */
#ifndef HAL_MMIO_H
#define HAL_MMIO_H

#include <stdint.h>

uint8_t  hal_mmio_read8(uint32_t addr);
uint16_t hal_mmio_read16(uint32_t addr);
uint32_t hal_mmio_read32(uint32_t addr);

void hal_mmio_write8(uint32_t addr, uint8_t value);
void hal_mmio_write16(uint32_t addr, uint16_t value);
void hal_mmio_write32(uint32_t addr, uint32_t value);

#endif /* HAL_MMIO_H */
