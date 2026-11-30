/*
 * hal_mem.c — el poco estado que hal_mem.h necesita fuera del header.
 *
 * Los accesores son `static inline` en el header (ver el comentario de ahí);
 * aquí solo vive el puntero base y el fallo de rango del build chequeado.
 */

#include "hal_mem.h"

#include <stdio.h>
#include <stdlib.h>

uint8_t *g_hal_mem_ram;

void hal_mem_set_ram(uint8_t *ram)
{
    g_hal_mem_ram = ram;
}

#if defined(HAL_MEM_CHECKED)
void hal_mem_fail(uint32_t addr, const char *what)
{
    fprintf(stderr,
            "hal_mem: %s fuera de la SDRAM del guest: 0x%08lX\n"
            "  (la SDRAM cubre 0x0C000000-0x0CFFFFFF y sus alias P1/P2/P3)\n",
            what, (unsigned long)addr);
    abort();
}
#endif
