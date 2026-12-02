/*
 * dispatch.h — despacho de direcciones guest a funciones C.
 *
 * El original guarda direcciones de función como datos y llama a través de
 * ellas: tablas de constructores, tablas de callbacks, punteros globales a
 * handler. En C eso no se puede hacer con un cast, porque una dirección del
 * SH-4 no es un puntero del host.
 *
 * La solución es una tabla estática ordenada, generada, con búsqueda binaria:
 * C99 puro, sin generar código en runtime. Esto último no es una preferencia:
 * Switch y PS4 no lo permiten. Ver docs/plans/plan_port_multiplataforma.md.
 *
 * La tabla la genera scripts/kofxi/gen_dispatch.py a partir de las cabeceras
 * de convención de los headers del módulo y de
 * docs/decomp/kofxi/call_targets.json. Está commiteada porque el port debe
 * compilar sin Python ni Ghidra.
 *
 * Tipado por firma: las llamadas indirectas del SH-4 pasan argumentos en
 * r4..r7 sin que el sitio de llamada sepa la firma, así que cada firma tiene
 * su propia tabla. Hoy solo hace falta `void(void)`.
 */
#ifndef KOFXI_DISPATCH_H
#define KOFXI_DISPATCH_H

#include <stddef.h>
#include <stdint.h>

#include "kofxi_common.h"

typedef void (*KofxiFnVoid)(void);

typedef struct KofxiDispatchVoid {
    uint32_t addr;
    KofxiFnVoid fn;
} KofxiDispatchVoid;

/* Generadas en dispatch_table.c. */
extern const KofxiDispatchVoid g_kofxi_dispatch_void[];

/*
 * Segunda familia: void(uint32_t). La mayoría de las funciones del binario
 * reciben argumentos, así que sin esta familia no se pueden despachar por
 * dirección. La primera que la necesita es el handler que invoca
 * registry_dispatch_category.
 */
typedef void (*KofxiFnU32)(uint32_t arg);

typedef struct KofxiDispatchU32 {
    uint32_t addr;
    KofxiFnU32 fn;
} KofxiDispatchU32;

extern const KofxiDispatchU32 g_kofxi_dispatch_u32[];
extern const size_t g_kofxi_dispatch_u32_count;

/*
 * Tercera familia: int32_t(uint32_t, uint32_t). Los callbacks por fuente de
 * gfx_irq_handler reciben (&g_gfx_irq_last_source, arg) en r4/r5.
 */
typedef int32_t (*KofxiFnU32U32)(uint32_t a, uint32_t b);

typedef struct KofxiDispatchU32U32 {
    uint32_t addr;
    KofxiFnU32U32 fn;
} KofxiDispatchU32U32;

extern const KofxiDispatchU32U32 g_kofxi_dispatch_u32_u32[];
extern const size_t g_kofxi_dispatch_u32_u32_count;
extern const size_t g_kofxi_dispatch_void_count;
extern const uint32_t g_kofxi_known_unlifted[];
extern const size_t g_kofxi_known_unlifted_count;
extern const uint32_t g_kofxi_probable_unmapped[];
extern const size_t g_kofxi_probable_unmapped_count;

/*
 * Por qué no se pudo resolver una dirección. Se separan porque son problemas
 * distintos y el mensaje ahorra tiempo de depuración.
 */
typedef enum KofxiDispatchStatus {
    KOFXI_DISPATCH_OK = 0,
    /* Función del binario que Ghidra reconoce, todavía sin levantar a C. */
    KOFXI_DISPATCH_KNOWN_UNLIFTED,
    /* Entrada de función probable que Ghidra no reconoce: falta crearla. */
    KOFXI_DISPATCH_PROBABLE_UNMAPPED,
    /* Nada conocido: puntero corrupto, o una función que el análisis perdió. */
    KOFXI_DISPATCH_UNKNOWN
} KofxiDispatchStatus;

/* Clasifica una dirección sin llamarla. Útil en tests. */
KofxiDispatchStatus kofxi_dispatch_status(uint32_t addr);

/*
 * kofxi_resolve_void — busca la función levantada para `addr`.
 * Devuelve NULL si no está en la tabla; no distingue por qué.
 */
KofxiFnVoid kofxi_resolve_void(uint32_t addr);

/*
 * kofxi_call_void — resuelve y llama.
 *
 * Si no se puede resolver, **falla ruidosamente**, nunca es un no-op: un
 * despacho fallido silencioso en un juego de pelea se manifiesta como un bug
 * de gameplay imposible de rastrear. El mensaje distingue los tres casos
 * malos de KofxiDispatchStatus, porque son problemas distintos.
 */
void kofxi_call_void(uint32_t addr);

/* Como kofxi_resolve_void / kofxi_call_void, para la familia void(uint32_t). */
KofxiFnU32 kofxi_resolve_u32(uint32_t addr);
void kofxi_call_u32(uint32_t addr, uint32_t arg);

/* Ídem para la familia int32_t(uint32_t, uint32_t). */
KofxiFnU32U32 kofxi_resolve_u32_u32(uint32_t addr);
int32_t kofxi_call_u32_u32(uint32_t addr, uint32_t a, uint32_t b);

/*
 * Stubs SH-4 que startup_install_vectors escribe en RAM baja. No son funciones
 * del binario, pero el juego guarda sus direcciones como punteros por defecto:
 * `*0x8C1164C8 = 0x8C000000` es el valor inicial de un puntero global a
 * función, y FUN_8c010cee llama a través de él. Ver
 * docs/decomp/kofxi/startup.md.
 */

/* 0x8C000000: nop; nop; nop; sleep; bra .-6 — cuelga la máquina a propósito. */
void kofxi_stub_halt(void) NORETURN;

/* 0x8C000010: nop; nop; rte; nop — handler de excepción que no hace nada. */
void kofxi_stub_rte(void);

/* 0x8C000018: nop; nop; rts; nop — subrutina que no hace nada. */
void kofxi_stub_rts(void);

#endif /* KOFXI_DISPATCH_H */
