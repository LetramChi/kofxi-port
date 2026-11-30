/*
 * startup.c — entry del cartucho y CRT de KOF XI (0x8C010000–0x8C01049B).
 *
 * Nota de análisis: docs/decomp/kofxi/startup.md. Todos los literales de este
 * archivo se leyeron byte a byte de la imagen; ninguno es una suposición.
 *
 * Doble indirección: el código carga de su pool la DIRECCIÓN de un puntero
 * del linker (0x8C108B68–0x8C108BF8) y dentro del bucle deshace ese puntero
 * para obtener el límite. Aquí se nombran las direcciones de los punteros del
 * linker, y cada comentario dice de qué slot del pool salen y a qué valor
 * resuelven en esta imagen.
 */

#include "startup.h"

#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "dispatch.h"
#include "hal_sh4.h"
#include "libc.h"

/* --- Literales del pool de kofxi_start (0x8C01000A–0x8C0100DE) --- */

/*
 * Primer acceso del cartucho: *0x8C01000C es la dirección y *0x8C01000A el
 * valor. La dirección es PT_ALPHA_REF del PVR (alpha de referencia para
 * polígonos punch-through), no un registro de reset: PVR base 0xA05F8000 +
 * 0x11C, confirmado contra core/hw/pvr/pvr_regs.h de flycast y coherente con
 * PVR_SOFTRESET (0x008) y PVR_SPG_STATUS (0x10C) que ya usa la BIOS.
 */
#define PT_ALPHA_REF_VALUE     0x000000FFu  /* *0x8C01000A (word 0x00FF) */

#define SR_IMASK_CLEAR_MASK    0xFFFFFF0Fu  /* word 0xFF0F con signo extendido */
#define SR_IMASK_SET           0x000000F0u  /* `or #0xF0,r0` */
#define SR_FINAL               0x700000F0u  /* *0x8C0100D8 */

#define FPSCR_INITIAL          0x00040000u  /* *0x8C0100D4 (PR = 1) */

#define EARLY_MEMSET_DST       0xAC00FC00u  /* *0x8C01008C */
#define EARLY_MEMSET_LEN       0x00000400u  /* *0x8C010080 (word 0x0400) */

/* --- Literales de los registros de caché --- */

#define CCR_KEEP_MASK          0x000089AFu  /* *0x8C01010C y *0x8C01022C */
#define CCR_INVALIDATE_ICACHE  0x00000800u  /* word *0x8C010104 y *0x8C010224 */

/* --- crt_entry (pool 0x8C01040C–0x8C010420) --- */

#define CRT_SEGA_WORD          0x41474553u  /* *0x8C010410, "SEGA" LE */
#define CRT_STACK_MARK_START   0x8C00C000u  /* *0x8C010414, valor inmediato */
#define PTR_STACK_LIMIT        0x8C1164B4u  /* *0x8C01040C; * = 0x8C00F000 */
#define PTR_BSS_GUARD_BEG      0x8C108B90u  /* *0x8C01041C; * = 0x8C38DC60 */
#define PTR_BSS_GUARD_END      0x8C108B94u  /* *0x8C010418; * = 0x8C38DC80 */

/* --- crt_init_sections (pool 0x8C010424–0x8C010448) --- */

/* 1. zero de dwords: 0x8C15EA80 .. 0x8C38DC60 */
#define PTR_ZERO_DWORD_BEG     0x8C108B80u  /* *0x8C010428 */
#define PTR_ZERO_DWORD_END     0x8C108B8Cu  /* *0x8C010424 */
/* 2. copy de bytes: 0x8C132820 .. 0x8C132820 (vacío) desde 0x8C126CA4 */
#define PTR_COPY1_DST          0x8C108B70u  /* *0x8C010430 */
#define PTR_COPY1_END          0x8C108B7Cu  /* *0x8C01042C */
#define PTR_COPY1_SRC          0x8C108B68u  /* *0x8C010434 */
/* 3. zero de bytes: 0x8C132900 .. 0x8C15EA80 */
#define PTR_ZERO_BYTE_BEG      0x8C108BECu  /* *0x8C01043C */
#define PTR_ZERO_BYTE_END      0x8C108BF8u  /* *0x8C010438 */
/* 4. copy de bytes: 0x8C132804 .. 0x8C132820 desde 0x8C1164B0 */
#define PTR_COPY2_DST          0x8C108BDCu  /* *0x8C010444 */
#define PTR_COPY2_END          0x8C108BE8u  /* *0x8C010440 */
#define PTR_COPY2_SRC          0x8C108BD4u  /* *0x8C010448 */

/* --- startup_install_vectors (pool 0x8C01044C–0x8C010478) --- */

#define VEC_TABLE_SRC          0x8C108CBCu  /* *0x8C01044C */
#define VEC_TABLE_LEN          0x00000020u  /* r0 = 0x20 */
#define VEC_TABLE_WORDS        (VEC_TABLE_LEN / 4u)
#define VEC_LOW_RAM_DST        0x8C000000u  /* *0x8C010454 */
#define VEC_LOW_RAM_END        0x8C000020u  /* *0x8C010458 */

#define DBG_MONITOR_PROBE_ADDR 0x8C004000u  /* *0x8C010460 */
#define DBG_MONITOR_SIGNATURE  0x000B003Bu  /* *0x8C01045C: `brk; rts` */
#define DBG_HOOK_A_ADDR        0x8C001000u  /* *0x8C010468 */
#define DBG_HOOK_A_VALUE       0x002B003Bu  /* *0x8C010464: `brk; rte` */
#define DBG_HOOK_B_ADDR        0x8C000018u  /* *0x8C010470 */
#define DBG_HOOK_B_VALUE       0x402B9401u  /* *0x8C01046C: mov.w/jmp @r4 */
#define DBG_HOOK_C_ADDR        0x8C00001Cu  /* *0x8C010478 */
#define DBG_HOOK_C_VALUE       0x0100E501u  /* *0x8C010474: mov #1,r5 + 0x0100 */

/* --- Tablas de init/fini (pool 0x8C01047C–0x8C010498) --- */

/* En esta imagen: init 0 vacío, init 1 con UNA entrada (0x8C05D0D0),
   fini 0 vacío y fini 1 vacío. */
#define PTR_INIT0_BEG          0x8C108B9Cu  /* *0x8C010480; * = 0x8C126CA4 */
#define PTR_INIT0_END          0x8C108BA0u  /* *0x8C01047C; * = 0x8C126CA4 */
#define PTR_INIT1_BEG          0x8C108BACu  /* *0x8C010488; * = 0x8C132800 */
#define PTR_INIT1_END          0x8C108BB0u  /* *0x8C010484; * = 0x8C132804 */
#define PTR_FINI0_BEG          0x8C108BA4u  /* *0x8C010490; * = 0x8C126CA4 */
#define PTR_FINI0_END          0x8C108BA8u  /* *0x8C01048C; * = 0x8C126CA4 */
#define PTR_FINI1_BEG          0x8C108BB4u  /* *0x8C010498; * = 0x8C132804 */
#define PTR_FINI1_END          0x8C108BB8u  /* *0x8C010494; * = 0x8C132804 */

#define CRT_CALLBACK_SKIP_NULL 0x00000000u
#define CRT_CALLBACK_SKIP_NEG1 0xFFFFFFFFu

/*
 * crt_run_callback_table — cuerpo común de las cuatro funciones de init/fini.
 *
 * No es una función del original: las cuatro son el mismo bucle con distintos
 * punteros del linker, y extraerlo evita cuatro copias divergentes. Cada
 * función original sigue existiendo como función C propia, según
 * decomp/CONVENTIONS.md; esto es solo su cuerpo.
 *
 * Conserva del original: relectura del puntero de límite en cada iteración
 * (`mov.l @r13,r3` está en el cuerpo del bucle), tres lecturas separadas del
 * mismo puntero de callback (`mov.l @r14,r1` / `@r14,r0` / `@r14,r2`, una por
 * comprobación y otra para la llamada) y el filtro 0 / 0xFFFFFFFF.
 *
 * El `jsr @r2` del original se resuelve con kofxi_call_void: una dirección del
 * guest no es un puntero del host, así que pasa por la tabla estática de
 * dispatch.h. Si la dirección no está levantada todavía, falla con un mensaje
 * que lo dice; nunca es un no-op silencioso.
 */
static void crt_run_callback_table(uint32_t begin_ptr, uint32_t end_ptr)
{
    uint32_t entry = hal_mem_read32(begin_ptr);

    while (entry < hal_mem_read32(end_ptr)) {
        if (hal_mem_read32(entry) != CRT_CALLBACK_SKIP_NULL &&
            hal_mem_read32(entry) != CRT_CALLBACK_SKIP_NEG1) {
            kofxi_call_void(hal_mem_read32(entry));
        }
        entry += 4u;
    }
}

/* 0x8C0100E4 | startup_disable_cache | lifted
 *
 * Apaga la caché por completo. kofxi_start la llama por el alias P2 porque
 * toca CCR. La escritura va en el delay slot del `rts`, lo que no es
 * observable desde C.
 */
void startup_disable_cache(void)
{
    hal_mmio_write32(SH4_CCR, 0u);
}

/* 0x8C0100F0 | startup_configure_cache | lifted
 *
 * Invalida la I-cache conservando el resto de la configuración de caché
 * (bit 0x0800 = ICI; la máscara conserva OCE/WT/CB/OCI/ORA/OIX/ICE/IIX).
 * Es el mismo código que el primer paso de startup_vector_entry: el original
 * lo tiene duplicado y se mantienen las dos copias, una función C por
 * función original.
 */
void startup_configure_cache(void)
{
    uint32_t ccr = hal_mmio_read32(SH4_CCR);

    ccr = (ccr & CCR_KEEP_MASK) | CCR_INVALIDATE_ICACHE;
    hal_mmio_write32(SH4_CCR, ccr);
}

/* 0x8C010000 | kofxi_start | lifted
 *
 * Entry del cartucho (entry de la cabecera SYSTEM_X_APP). NORETURN: el
 * original termina en el bucle infinito de 0x8C0100C8.
 *
 * Los `bra` intermedios (0x8C010006, 0x8C010012, 0x8C01002C, 0x8C01004C,
 * 0x8C010060, 0x8C01007C) sólo saltan por encima de los pools de literales,
 * así que el C es lineal. El bucle de 0x8C0100E0 es código muerto y no se
 * replica.
 */
void kofxi_start(void)
{
    uint32_t sr;

    /* 0x8C010000–0x8C010004: PT_ALPHA_REF = 0xFF. */
    hal_mmio_write32(PVR_PT_ALPHA_REF, PT_ALPHA_REF_VALUE);

    /*
     * 0x8C010038–0x8C010040: llamada por el alias P2 (sin caché,
     * 0x8C0100F0 | 0xA0000000). En el port es la misma función; el alias sólo
     * importa en el hardware real.
     */
    startup_configure_cache();

    /* 0x8C010042–0x8C01004A: enmascara las interrupciones (IMASK = 0xF). */
    sr = hal_sh4_read_sr();
    sr = (sr & SR_IMASK_CLEAR_MASK) | SR_IMASK_SET;
    hal_sh4_write_sr(sr);

    /* 0x8C01005C–0x8C01005E: pila temporal sin caché. */
    hal_sh4_set_stack_pointer(KOFXI_STACK_TEMP_P2);

    /* 0x8C010068–0x8C010070: también por el alias P2. */
    startup_disable_cache();

    /* 0x8C010072–0x8C01007A */
    (void)libc_memset(EARLY_MEMSET_DST, 0, EARLY_MEMSET_LEN);

    /*
     * 0x8C010094–0x8C0100C0. El original limpia r0–r14 entre el `ldc r0,SR` y
     * el resto; son registros muertos y no tiene efecto observable en C.
     */
    hal_sh4_write_sr(SR_FINAL);
    hal_sh4_set_stack_pointer(KOFXI_STACK_EARLY);
    hal_sh4_write_vbr(KOFXI_STACK_EARLY);
    hal_sh4_write_fpscr(FPSCR_INITIAL);

    /* 0x8C0100C2–0x8C0100C6: jsr. No vuelve. */
    startup_vector_entry();
}

/* 0x8C010200 | startup_vector_entry | lifted
 *
 * Invalida la I-cache, instala la pila definitiva y salta al CRT. NORETURN.
 *
 * El original arranca con seis `nop` de alineación (0x8C010200–0x8C01020B) y
 * termina en `jmp @r0` (0x8C010220): un SALTO DE COLA, no un `jsr`. El
 * decompilador de Ghidra lo muestra como call + return; aquí se modela como
 * tail call, según decomp/CONVENTIONS.md.
 */
void startup_vector_entry(void)
{
    uint32_t ccr;

    /* 0x8C01020C–0x8C010218: idéntico a startup_configure_cache. */
    ccr = hal_mmio_read32(SH4_CCR);
    ccr = (ccr & CCR_KEEP_MASK) | CCR_INVALIDATE_ICACHE;
    hal_mmio_write32(SH4_CCR, ccr);

    /* 0x8C01021A–0x8C01021C: SP = *0x8C1164B4 (= 0x8C00F000). */
    hal_sh4_set_stack_pointer(hal_mem_read32(PTR_STACK_LIMIT));

    /* 0x8C01021E–0x8C010220 */
    crt_entry();
}

/* 0x8C0102FA | startup_install_vectors | lifted
 *
 * Copia 8 dwords de código stub a la RAM baja y, si detecta la firma de un
 * monitor de depuración de Sega, los engancha a él. Los stubs son: halt con
 * `sleep` en bucle (0x8C000000), handler de excepción no-op `rte`
 * (0x8C000010) y subrutina no-op `rts` (0x8C000018).
 *
 * El original copia primero la tabla a un buffer de 0x20 bytes en la pila
 * (con libc_movmem_words, ABI no estándar) y después el buffer a
 * 0x8C000000. Se conservan las dos copias porque el efecto sobre la memoria
 * del guest es observable, y el orden de cada una.
 */
void startup_install_vectors(void)
{
    /*
     * El buffer del original vive en la pila del guest. Aquí va en la pila
     * del host: es memoria privada de la función, nadie más la observa, y el
     * port no puede asumir la dirección de la pila del guest. Por eso esta
     * primera copia no puede pasar por libc_movmem_words (que trabaja con
     * direcciones guest); se replica su orden descendente a mano.
     */
    uint32_t buffer[VEC_TABLE_WORDS];
    uint32_t index = VEC_TABLE_WORDS;
    uint32_t dst;

    /* 0x8C0102FE–0x8C010308: r1 = buf, r2 = tabla, r0 = 0x20. */
    while (index > 0u) {
        index--;
        buffer[index] = hal_mem_read32(VEC_TABLE_SRC + index * 4u);
    }

    /* 0x8C010310–0x8C01031E: `mov.l @(r0,r6),r3` con r0 = índice << 2. */
    index = 0u;
    for (dst = VEC_LOW_RAM_DST; dst < VEC_LOW_RAM_END; dst += 4u) {
        hal_mem_write32(dst, buffer[index]);
        index++;
    }

    /*
     * 0x8C010320–0x8C01033A. En Atomiswave retail esta rama está muerta: la
     * imagen del cartucho se carga en 0x8C010000–0x8C13281F y no cubre
     * 0x8C004000, y la BIOS decompilada y verificada nunca escribe ahí (ver
     * docs/decomp/kofxi/startup.md). Se replica igual.
     */
    if (hal_mem_read32(DBG_MONITOR_PROBE_ADDR) == DBG_MONITOR_SIGNATURE) {
        hal_mem_write32(DBG_HOOK_A_ADDR, DBG_HOOK_A_VALUE);
        hal_mem_write32(DBG_HOOK_B_ADDR, DBG_HOOK_B_VALUE);
        hal_mem_write32(DBG_HOOK_C_ADDR, DBG_HOOK_C_VALUE);
    }
}

/* 0x8C0102A0 | crt_init_sections | lifted
 *
 * Zero/copy de los cuatro rangos del linker, en el orden del original.
 *
 * Los cuatro bucles del original son do/while con el test al final (`bra`
 * inicial al `cmp/hs` + `bf`), así que un rango vacío ejecuta cero
 * iteraciones: equivalen a estos `while`. El puntero de límite se relee en
 * cada iteración porque el original lo hace (`mov.l @r6,r3` está dentro del
 * bucle) y es un acceso a memoria observable.
 */
void crt_init_sections(void)
{
    uint32_t p;
    uint32_t src;

    /* 1. zero de dwords 0x8C15EA80–0x8C38DC60 */
    p = hal_mem_read32(PTR_ZERO_DWORD_BEG);
    while (p < hal_mem_read32(PTR_ZERO_DWORD_END)) {
        hal_mem_write32(p, 0u);
        p += 4u;
    }

    /* 2. copy de bytes hacia 0x8C132820–0x8C132820 (vacío en esta imagen) */
    src = hal_mem_read32(PTR_COPY1_SRC);
    p = hal_mem_read32(PTR_COPY1_DST);
    while (p < hal_mem_read32(PTR_COPY1_END)) {
        hal_mem_write8(p, hal_mem_read8(src));
        src++;
        p++;
    }

    /* 3. zero de bytes 0x8C132900–0x8C15EA80 */
    p = hal_mem_read32(PTR_ZERO_BYTE_BEG);
    while (p < hal_mem_read32(PTR_ZERO_BYTE_END)) {
        hal_mem_write8(p, 0u);
        p++;
    }

    /* 4. copy de bytes desde 0x8C1164B0 hacia 0x8C132804–0x8C132820 */
    src = hal_mem_read32(PTR_COPY2_SRC);
    p = hal_mem_read32(PTR_COPY2_DST);
    while (p < hal_mem_read32(PTR_COPY2_END)) {
        hal_mem_write8(p, hal_mem_read8(src));
        src++;
        p++;
    }
}

/* 0x8C010268 | crt_entry | lifted
 *
 * Cuerpo del CRT. NORETURN: el original queda en bucle si el coordinador
 * principal retorna.
 */
void crt_entry(void)
{
    uint32_t p;

    /*
     * 1. Marca de agua de la pila: 0x8C00C000 .. *0x8C1164B4 (= 0x8C00F000),
     *    0x3000 bytes por debajo de SP. Sirve para medir el uso máximo.
     */
    p = CRT_STACK_MARK_START;
    while (p < hal_mem_read32(PTR_STACK_LIMIT)) {
        hal_mem_write32(p, CRT_SEGA_WORD);
        p += 4u;
    }

    /*
     * 2. Guard de 0x20 bytes justo tras el fin de BSS:
     *    0x8C38DC60 .. 0x8C38DC80. Sobrevive porque el paso 1 de
     *    crt_init_sections limpia hasta 0x8C38DC60 exclusive, y los dos
     *    rellenos van ANTES de esa limpieza.
     */
    p = hal_mem_read32(PTR_BSS_GUARD_BEG);
    while (p < hal_mem_read32(PTR_BSS_GUARD_END)) {
        hal_mem_write32(p, CRT_SEGA_WORD);
        p += 4u;
    }

    startup_install_vectors();
    crt_init_sections();

    /* 0x8C010296–0x8C01029A: llama *0x8C010420 = 0x8C05AA44. */
    kofxi_main_coordinator();

    /* 0x8C01029C: bucle infinito si el coordinador retorna. */
    hal_sh4_halt();
}

/* 0x8C010344 | crt_run_init_array_0 | lifted
 *
 * Primera tabla de constructores. Vacía en esta imagen
 * (0x8C126CA4 .. 0x8C126CA4), pero se conserva el recorrido genérico.
 */
void crt_run_init_array_0(void)
{
    crt_run_callback_table(PTR_INIT0_BEG, PTR_INIT0_END);
}

/* 0x8C010374 | crt_run_init_arrays | lifted
 *
 * Corre la tabla de init 0 y después la de init 1
 * (0x8C132800 .. 0x8C132804: una entrada, 0x8C05D0D0,
 * dbgmenu_init_labels, resuelta por el despachador).
 * Caller: FUN_8c05aa20, junto al coordinador principal.
 */
void crt_run_init_arrays(void)
{
    crt_run_init_array_0();
    crt_run_callback_table(PTR_INIT1_BEG, PTR_INIT1_END);
}

/* 0x8C0103A8 | crt_run_fini_array_0 | lifted
 *
 * Primera tabla de destructores. Vacía en esta imagen.
 */
void crt_run_fini_array_0(void)
{
    crt_run_callback_table(PTR_FINI0_BEG, PTR_FINI0_END);
}

/* 0x8C0103D8 | crt_run_fini_arrays | lifted
 *
 * Corre la tabla de fini 0 y después la de fini 1 (vacía en esta imagen).
 * Caller: FUN_8c05aa2e. El CRT no llega aquí por crt_entry, que no retorna.
 */
void crt_run_fini_arrays(void)
{
    crt_run_fini_array_0();
    crt_run_callback_table(PTR_FINI1_BEG, PTR_FINI1_END);
}
