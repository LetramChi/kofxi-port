/*
 * timer.c — base de tiempo del juego. Ver timer.h y docs/decomp/kofxi/timer.md.
 */
#include "timer.h"

#include "hal_mmio.h"
#include "hal_regs.h"
#include "libc.h"

/* 0x8C021DFE | timer_get_ticks | lifted
 *
 * ABI estándar SH: sin parámetros, resultado en r0. Hoja.
 *
 * `return ~TCNT0`. El ASM son cinco instrucciones: carga el puntero al
 * registro desde el pool 0x8C021F10, lee, y hace `mov #-1,r0; sub r3,r0`,
 * que es -1 - x, o sea ~x.
 *
 * El complemento NO es decorativo: TCNT0 del TMU **descuenta**, así que
 * invertirlo da un contador que asciende. Por eso timer_elapsed_ticks puede
 * restar sin corrección de signo. Implementarlo sin el `~` haría que todos
 * los timeouts del original salieran negativos.
 */
uint32_t timer_get_ticks(void)
{
    return ~hal_mmio_read32(SH4_TMU_TCNT0);
}

/* 0x8C021E08 | timer_elapsed_ticks | lifted
 *
 * ABI estándar SH: r4 = tick inicial, r5 = tick final, resultado en r0.
 * Hoja, tres instrucciones, sin ningún acceso a memoria.
 *
 * El wrap del contador de 32 bits se resuelve solo con aritmética sin signo,
 * igual que en el original: el SH-4 hace `sub` y no mira el acarreo.
 */
uint32_t timer_elapsed_ticks(uint32_t start, uint32_t end)
{
    return end - start;
}

/* 0x8C021E0E | timer_scale_ticks | lifted
 *
 * ABI estándar SH: r4 = ticks, resultado en r0.
 *
 * Escala por 128/100, partiendo la cuenta en cociente y resto para no
 * desbordar los 32 bits al multiplicar por 128:
 *
 *     return (t / 100) * 128 + ((t % 100) * 128) / 100;
 *
 * Se llama a libc_udiv y libc_umod en vez de usar `/` y `%` del host porque
 * es lo que hace el original, y porque esas dos ya están `verified`:
 * conservar la llamada mantiene los accesos observables por la HAL
 * idénticos. Ojo con el orden de argumentos, que en esas rutinas es
 * (divisor, dividendo).
 *
 * Los dos punteros de pool, en el orden en que el ASM los usa:
 *
 *     0x8C021F14 -> 0x8C0FC43C = libc_umod   (el ASM llama a ESTE primero)
 *     0x8C021F18 -> 0x8C0FC2CC = libc_udiv
 *
 * Están apuntados porque es fácil emparejarlos al revés: el pool más bajo
 * es el del módulo, no el de la división.
 *
 * El divisor es siempre 100, así que nunca se toma la rama de división por
 * cero y g_libc_last_error no se toca.
 *
 * Divergencia consciente con el original, relevante para la fase de
 * matching: el ASM evalúa `umod, udiv, udiv` y este C evalúa
 * `udiv, umod, udiv`. Es equivalente porque las tres llamadas son puras —
 * su único efecto lateral es g_libc_last_error y vive dentro de la rama de
 * divisor cero, que con un divisor literal 100 no se toma nunca — así que
 * ningún acceso observable por la HAL cambia de orden. Si algún día se
 * persigue recompilación byte a byte, hay que reordenarlas.
 *
 * NO se llama "ticks_to_us" ni "_to_ms" a propósito: el factor 128/100 está
 * confirmado byte a byte, pero la unidad física de salida NO — depende del
 * prescaler de TCR0 del TMU, que no se ha leído todavía.
 */
uint32_t timer_scale_ticks(uint32_t ticks)
{
    uint32_t whole = libc_udiv(100u, ticks);
    uint32_t rest = libc_umod(100u, ticks);

    return whole * 128u + libc_udiv(100u, rest * 128u);
}
