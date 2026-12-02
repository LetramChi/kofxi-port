/* dispatch.c — resolución de direcciones guest y los stubs de RAM baja. */

#include "dispatch.h"

#include <stdio.h>
#include <stdlib.h>

#include "hal_sh4.h"

static int addr_in_sorted(const uint32_t *table, size_t count, uint32_t addr)
{
    size_t lo = 0u;
    size_t hi = count;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;

        if (table[mid] == addr) {
            return 1;
        }
        if (table[mid] < addr) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return 0;
}

KofxiFnU32 kofxi_resolve_u32(uint32_t addr)
{
    size_t lo = 0u;
    size_t hi = g_kofxi_dispatch_u32_count;

    /* Misma tabla ordenada, misma búsqueda binaria que la familia void(void).
     * Puede estar vacía mientras no haya ninguna función void(uint32_t)
     * levantada: el bucle no se ejecuta y devuelve NULL, que es correcto. */
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t probe = g_kofxi_dispatch_u32[mid].addr;

        if (probe == addr) {
            return g_kofxi_dispatch_u32[mid].fn;
        }
        if (probe < addr) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return NULL;
}

void kofxi_call_u32(uint32_t addr, uint32_t arg)
{
    KofxiFnU32 fn = kofxi_resolve_u32(addr);

    /* Mismo criterio que kofxi_call_void: fallar ruidosamente, nunca ser un
     * no-op silencioso. Un despacho perdido se manifiesta después como un bug
     * de gameplay imposible de rastrear. */
    if (fn == NULL) {
        fprintf(stderr,
                "kofxi_call_u32: 0x%08lX no esta levantada como void(uint32_t).\n",
                (unsigned long)addr);
        abort();
    }
    fn(arg);
}

KofxiFnU32U32 kofxi_resolve_u32_u32(uint32_t addr)
{
    size_t lo = 0u;
    size_t hi = g_kofxi_dispatch_u32_u32_count;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t probe = g_kofxi_dispatch_u32_u32[mid].addr;

        if (probe == addr) {
            return g_kofxi_dispatch_u32_u32[mid].fn;
        }
        if (probe < addr) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return NULL;
}

int32_t kofxi_call_u32_u32(uint32_t addr, uint32_t a, uint32_t b)
{
    KofxiFnU32U32 fn = kofxi_resolve_u32_u32(addr);

    if (fn == NULL) {
        fprintf(stderr,
                "kofxi_call_u32_u32: 0x%08lX no esta levantada como "
                "int32_t(uint32_t, uint32_t).\n",
                (unsigned long)addr);
        abort();
    }
    return fn(a, b);
}

KofxiFnVoid kofxi_resolve_void(uint32_t addr)
{
    size_t lo = 0u;
    size_t hi = g_kofxi_dispatch_void_count;

    /* La tabla la emite el generador ordenada por dirección. */
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t probe = g_kofxi_dispatch_void[mid].addr;

        if (probe == addr) {
            return g_kofxi_dispatch_void[mid].fn;
        }
        if (probe < addr) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return NULL;
}

KofxiDispatchStatus kofxi_dispatch_status(uint32_t addr)
{
    if (kofxi_resolve_void(addr) != NULL) {
        return KOFXI_DISPATCH_OK;
    }
    if (addr_in_sorted(g_kofxi_known_unlifted, g_kofxi_known_unlifted_count,
                       addr)) {
        return KOFXI_DISPATCH_KNOWN_UNLIFTED;
    }
    if (addr_in_sorted(g_kofxi_probable_unmapped,
                       g_kofxi_probable_unmapped_count, addr)) {
        return KOFXI_DISPATCH_PROBABLE_UNMAPPED;
    }
    return KOFXI_DISPATCH_UNKNOWN;
}

void kofxi_call_void(uint32_t addr)
{
    KofxiFnVoid fn = kofxi_resolve_void(addr);

    if (fn != NULL) {
        fn();
        return;
    }

    switch (kofxi_dispatch_status(addr)) {
    case KOFXI_DISPATCH_KNOWN_UNLIFTED:
        fprintf(stderr,
                "kofxi_call_void: 0x%08lX es una función que Ghidra reconoce\n"
                "  pero que todavía no está levantada a C. Falta trabajo de\n"
                "  port, no es un bug: ver docs/decomp/kofxi/progress.md.\n",
                (unsigned long)addr);
        break;
    case KOFXI_DISPATCH_PROBABLE_UNMAPPED:
        fprintf(stderr,
                "kofxi_call_void: 0x%08lX es una entrada de función probable\n"
                "  que Ghidra NO reconoce (está guardada como puntero en la\n"
                "  imagen y viene precedida por rts/rte). Hay que crear la\n"
                "  función en Ghidra y levantarla; ver\n"
                "  probable_new_entries en docs/decomp/kofxi/call_targets.json.\n",
                (unsigned long)addr);
        break;
    default:
        fprintf(stderr,
                "kofxi_call_void: 0x%08lX no corresponde a nada conocido.\n"
                "  O el puntero está corrupto, o el análisis perdió esa\n"
                "  función: regenerar con scripts/kofxi/scan_call_targets.py.\n",
                (unsigned long)addr);
        break;
    }
    abort();
}

/* --- Stubs de RAM baja (ver dispatch.h) --- */

void kofxi_stub_halt(void)
{
    /*
     * El original es `nop; nop; nop; sleep; bra .-6`: un `sleep` en bucle que
     * solo sale por interrupción. Es el vector por defecto, así que llegar
     * aquí significa que nadie instaló un handler real.
     */
    hal_sh4_halt();
}

void kofxi_stub_rte(void)
{
    /* `nop; nop; rte; nop`: vuelve de la excepción sin hacer nada. */
}

void kofxi_stub_rts(void)
{
    /* `nop; nop; rts; nop`: subrutina vacía. */
}
