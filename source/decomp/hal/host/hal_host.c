/*
 * hal_host.c — implementación del backend de host. Ver hal_host.h.
 *
 * Implementa hal_mmio_* y hal_sh4_* con estado real. Sin dependencias fuera
 * de C99, a propósito: la capa SDL2 va encima.
 */
#include "hal_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

/* --- Estado --- */

#define UNKNOWN_MAX 128u

typedef struct {
    uint32_t addr;
    size_t count;
} UnknownSlot;

static struct {
    int ready;

    /* SH-4 */
    uint32_t sr;
    uint32_t vbr;
    uint32_t fpscr;
    uint32_t sp;

    /* TMU. TCNT0 descuenta; timer_get_ticks devuelve su complemento. */
    uint32_t tcnt0;
    uint32_t tmu_hz;
    uint64_t micros_carry;

    /* System Bus de Holly: estado y máscaras de interrupción. */
    uint32_t istnrm;
    uint32_t isterr;
    uint32_t istext;   /* sólo lectura para el juego */
    uint32_t iml4nrm;
    uint32_t iml4ext;
    uint32_t iml6nrm;
    uint32_t iml6err;

    HalHostIrqSink sink;

    UnknownSlot unknown[UNKNOWN_MAX];
    size_t unknown_used;
    size_t unknown_total;
} g;

/* IMASK vive en los bits 7:4 del SR. El juego lo sube a 0xF para hacer
 * secciones críticas (cart_io_set_irq_mask, registry_register_handler). */
#define SR_IMASK(sr) (((sr) >> 4) & 0xFu)

void hal_host_init(uint8_t *sdram, uint32_t tmu_hz)
{
    memset(&g, 0, sizeof(g));
    g.ready = 1;
    g.tmu_hz = (tmu_hz != 0u) ? tmu_hz : 1u;
    /* TCNT0 arranca a todo unos, como deja el reset el TMU del SH-4. */
    g.tcnt0 = 0xFFFFFFFFu;
    /* IMASK = 0xF: todo enmascarado hasta que el juego lo baje, que es como
     * arranca el original antes de instalar sus handlers. */
    g.sr = 0x000000F0u;
    if (sdram != NULL) {
        hal_mem_set_ram(sdram);
    }
}

void hal_host_shutdown(void)
{
    g.ready = 0;
}

void hal_host_set_irq_sink(HalHostIrqSink sink)
{
    g.sink = sink;
}

void hal_host_advance_time(uint64_t micros)
{
    uint64_t ticks;

    /* ticks = micros * hz / 1e6, acumulando el resto para no perder
     * fracciones en deltas pequeños (a 60 fps el resto es sistemático y sin
     * el acarreo el reloj se atrasaría de forma visible). */
    g.micros_carry += micros * (uint64_t)g.tmu_hz;
    ticks = g.micros_carry / 1000000u;
    g.micros_carry -= ticks * 1000000u;

    /* TCNT0 descuenta y da la vuelta; el original no depende del wrap porque
     * solo mira diferencias (timer_elapsed_ticks). */
    g.tcnt0 = (uint32_t)(g.tcnt0 - (uint32_t)ticks);
}

void hal_host_raise_irq(uint32_t bits, int is_error)
{
    if (is_error) {
        g.isterr |= bits;
    } else {
        g.istnrm |= bits;
    }
}

void hal_host_set_ext_irq(uint32_t bits)
{
    g.istext = bits;
}

/* Entrada a la excepción y `rte`: el SR que haya dejado el handler no
 * sobrevive a la vuelta. */
static void deliver(int32_t intevt)
{
    uint32_t ssr = g.sr;

    g.sink(intevt);
    g.sr = ssr;
}

int hal_host_pump_irqs(void)
{
    int fired = 0;
    uint32_t imask;

    if (g.sink == NULL) {
        return 0;
    }
    imask = SR_IMASK(g.sr);

    /*
     * Nivel 6 (INTEVT 0x320) antes que nivel 4: el SH-4 entrega primero la
     * prioridad más alta, y solo si el IMASK actual la deja pasar (una
     * interrupción se entrega cuando su nivel es MAYOR que IMASK).
     */
    if (imask < 6u && (((g.istnrm & g.iml6nrm) != 0u) ||
                       ((g.isterr & g.iml6err) != 0u))) {
        deliver(HAL_HOST_INTEVT_LVL6);
        fired++;
    }
    if (imask < 4u && (((g.istnrm & g.iml4nrm) != 0u) ||
                       ((g.istext & g.iml4ext) != 0u))) {
        deliver(HAL_HOST_INTEVT_LVL4);
        fired++;
    }
    return fired;
}

/* --- Tabla dispersa para lo que no modelamos --- */

static UnknownSlot *unknown_slot(uint32_t addr)
{
    size_t i;

    for (i = 0; i < g.unknown_used; i++) {
        if (g.unknown[i].addr == addr) {
            return &g.unknown[i];
        }
    }
    if (g.unknown_used < UNKNOWN_MAX) {
        g.unknown[g.unknown_used].addr = addr;
        g.unknown[g.unknown_used].count = 0;
        return &g.unknown[g.unknown_used++];
    }
    return NULL;
}

static void unknown_hit(uint32_t addr)
{
    UnknownSlot *s = unknown_slot(addr);

    g.unknown_total++;
    if (s != NULL) {
        s->count++;
    }
}

size_t hal_host_unknown_access_count(void)
{
    return g.unknown_total;
}

size_t hal_host_unknown_top(uint32_t *addrs, size_t *counts, size_t max)
{
    size_t out = 0;
    size_t i;
    size_t j;

    /* Selección directa: la tabla es de 128 como mucho. */
    for (out = 0; out < max && out < g.unknown_used; out++) {
        size_t best = (size_t)-1;
        size_t best_count = 0;

        for (i = 0; i < g.unknown_used; i++) {
            int already = 0;

            for (j = 0; j < out; j++) {
                if (addrs[j] == g.unknown[i].addr) {
                    already = 1;
                    break;
                }
            }
            if (!already && g.unknown[i].count >= best_count) {
                best_count = g.unknown[i].count;
                best = i;
            }
        }
        if (best == (size_t)-1) {
            break;
        }
        addrs[out] = g.unknown[best].addr;
        counts[out] = g.unknown[best].count;
    }
    return out;
}

/* --- Despacho de registros --- */

/* Devuelve 1 si la dirección es un registro modelado y escribe el valor. */
static int reg_read(uint32_t addr, uint32_t *out)
{
    switch (addr) {
    case SH4_TMU_TCNT0: *out = g.tcnt0;   return 1;
    case SB_ISTNRM:     *out = g.istnrm;  return 1;
    case SB_ISTERR:     *out = g.isterr;  return 1;
    case SB_ISTEXT:     *out = g.istext;  return 1;
    case SB_IML4NRM:    *out = g.iml4nrm; return 1;
    case SB_IML4EXT:    *out = g.iml4ext; return 1;
    case SB_IML6NRM:    *out = g.iml6nrm; return 1;
    case SB_IML6ERR:    *out = g.iml6err; return 1;
    default:            return 0;
    }
}

static int reg_write(uint32_t addr, uint32_t value)
{
    switch (addr) {
    case SH4_TMU_TCNT0:
        g.tcnt0 = value;
        return 1;

    /*
     * ACK: escribir un bit en el registro de estado lo LIMPIA. No es una
     * suposición sobre Holly: es lo que hace gfx_irq_handler (0x8C042AA0)
     * para reconocer cada una de sus 14 fuentes.
     */
    case SB_ISTNRM: g.istnrm &= ~value; return 1;
    case SB_ISTERR: g.isterr &= ~value; return 1;

    case SB_IML4NRM: g.iml4nrm = value; return 1;
    case SB_IML4EXT: g.iml4ext = value; return 1;
    case SB_IML6NRM: g.iml6nrm = value; return 1;
    case SB_IML6ERR: g.iml6err = value; return 1;

    default: return 0;
    }
}

uint32_t hal_host_peek(uint32_t addr)
{
    uint32_t v = 0;

    if (reg_read(addr, &v)) {
        return v;
    }
    return 0u;
}

/* --- hal_mmio --- */

uint32_t hal_mmio_read32(uint32_t addr)
{
    uint32_t v = 0;

    if (reg_read(addr, &v)) {
        return v;
    }
    unknown_hit(addr);
    return 0u;
}

uint16_t hal_mmio_read16(uint32_t addr)
{
    return (uint16_t)hal_mmio_read32(addr);
}

uint8_t hal_mmio_read8(uint32_t addr)
{
    return (uint8_t)hal_mmio_read32(addr);
}

void hal_mmio_write32(uint32_t addr, uint32_t value)
{
    if (reg_write(addr, value)) {
        return;
    }
    unknown_hit(addr);
}

void hal_mmio_write16(uint32_t addr, uint16_t value)
{
    hal_mmio_write32(addr, value);
}

void hal_mmio_write8(uint32_t addr, uint8_t value)
{
    hal_mmio_write32(addr, value);
}

/* --- hal_sh4 --- */

void hal_sh4_write_sr(uint32_t value) { g.sr = value; }
uint32_t hal_sh4_read_sr(void)        { return g.sr; }
void hal_sh4_write_vbr(uint32_t v)    { g.vbr = v; }
uint32_t hal_sh4_read_vbr(void)       { return g.vbr; }
void hal_sh4_write_fpscr(uint32_t v)  { g.fpscr = v; }
void hal_sh4_set_stack_pointer(uint32_t v) { g.sp = v; }

void hal_sh4_dcache_invalidate_range(uint32_t addr, uint32_t length)
{
    /* El host es coherente: no hay caché separada que invalidar. Se deja
     * explícito en vez de omitir la función, porque el original SÍ la
     * necesita y quien lea esto debe saber que la omisión es deliberada. */
    (void)addr;
    (void)length;
}

void hal_sh4_sleep(void)
{
    /*
     * El original para el core hasta la siguiente interrupción. Aquí no hay
     * core que parar: el bucle de la plataforma sigue avanzando el tiempo y
     * entregando interrupciones, así que esto es un no-op.
     */
}

void hal_sh4_jump_to(uint32_t addr)
{
    /*
     * `jmp @rN` con destino calculado. Para soportarlo de verdad hace falta
     * la tabla de despacho estática del plan de portabilidad; hasta que el
     * juego llegue a un punto donde esto ocurra, abortar es mejor que
     * seguir en silencio con un estado incoherente.
     */
    fprintf(stderr, "hal_host: hal_sh4_jump_to(0x%08X) sin tabla de despacho\n",
            (unsigned)addr);
    abort();
}

void hal_sh4_halt(void)
{
    fprintf(stderr, "hal_host: hal_sh4_halt()\n");
    abort();
}
