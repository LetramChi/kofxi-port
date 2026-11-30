/*
 * test_gfx.c — el despachador por fase de frame y los dos callbacks de IRQ
 * triviales. Ver decomp/kofxi/include/gfx.h y docs/decomp/kofxi/gfx.md.
 *
 * Lo que estas pruebas fijan, y que el estado final de la memoria por sí solo
 * no distinguiría:
 *
 *  - qué SLOT de la tabla toca cada handler (2 y 4, no cualquiera);
 *  - que el callback recibe el `arg` de SU entrada, no el de otra;
 *  - que los handlers devuelven 1 y no el 0 de `gfx_frame_phase_dispatch`;
 *  - que la tabla se lee dos veces y no se relee.
 *
 * El callback que se planta en la tabla es `libc_srand` (0x8C0FC970): es la
 * única función del juego ya levantada con firma `void(uint32_t)`, que es lo
 * que la tabla de despacho necesita, y deja su argumento en un global donde se
 * puede leer. No es el callback real de ninguna fase — los reales
 * (0x8C010C74, 0x8C0429E0, 0x8C010CA0, 0x8C010C8A) no están levantados — pero
 * lo que se prueba aquí es el MECANISMO de despacho, no quién está al otro
 * lado.
 */
#include <stdio.h>
#include <stdint.h>

#include "gfx.h"
#include "hal_mem.h"
#include "hal_regs.h"
#include "hal_sh4.h"
#include "kofxi_stub.h"
#include "libc.h"

static int failures;
#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; \
} } while (0)

/* Dirección guest de libc_srand y del global donde deja la semilla. La
 * segunda es privada de src/libc.c (LIBC_RNG_STATE_ADDR); se repite aquí
 * porque es justo lo que hace observable la llamada. */
#define LIBC_SRAND_ADDR     0x8C0FC970u
#define LIBC_RNG_STATE_ADDR 0x8C1327ECu

/* Deja la tabla de fases con `libc_srand` en todos los slots que usa el
 * juego (0,1,2,4) y un `arg` distinto por slot, para que el valor que acabe
 * en el global diga sin ambigüedad QUÉ slot se leyó. */
static void plant_phase_table(void)
{
    int phase;

    kofxi_stub_reset();
    hal_mem_write32(LIBC_RNG_STATE_ADDR, 0u);
    for (phase = 0; phase < 6; ++phase) {
        uint32_t entry = GFX_FRAME_PHASE_TABLE_ADDR +
                         (uint32_t)phase * GFX_FRAME_PHASE_ENTRY_SIZE;
        hal_mem_write32(entry + GFX_FRAME_PHASE_OFF_PFN, LIBC_SRAND_ADDR);
        hal_mem_write32(entry + GFX_FRAME_PHASE_OFF_ARG, 0xF0F00000u + (uint32_t)phase);
    }
}

/* El slot es `phase_id * 8` desde la base, y el callback recibe el `arg` de
 * esa misma entrada. Si el lifting hubiera usado *4 (un solo `shll`) o
 * hubiera pasado el `arg` de otra entrada, esto lo ve. */
static void test_el_slot_sale_del_id_de_fase(void)
{
    int phase;

    for (phase = 0; phase < 6; ++phase) {
        plant_phase_table();
        CHECK(gfx_frame_phase_dispatch(phase) == 0);
        CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) ==
              0xF0F00000u + (uint32_t)phase);
    }
}

/*
 * La función lee la tabla exactamente dos veces y no vuelve a tocarla.
 *
 * No comprueba el ORDEN (`pfn` antes que `arg`, que es lo que hace el ASM:
 * `mov.l @r2,r1` y luego el delay slot del `jsr`): la stub cuenta lecturas
 * pero no guarda sus direcciones, así que con esta instrumentación el orden
 * de dos lecturas no es observable. Lo que sí fija es el volumen: que no se
 * relea nada y que no haya una consulta extra de "cuántas entradas tiene la
 * tabla", porque en el original no hay comprobación de rango.
 */
static void test_lee_la_tabla_dos_veces_y_nada_mas(void)
{
    KofxiStubState *s;
    uint64_t reads;

    plant_phase_table();
    s = kofxi_stub_state();
    reads = s->mem_read32_count;

    CHECK(gfx_frame_phase_dispatch(GFX_PHASE_HBLANK_IN) == 0);

    /* libc_srand sólo escribe, así que las dos lecturas son de la tabla. */
    CHECK(s->mem_read32_count == reads + 2u);
}

/*
 * Cada handler usa SU id de fase y devuelve 1.
 *
 * El 1 no es un detalle: se calcula en el delay slot del `rts`, después de la
 * llamada, así que pisa el 0 que devuelve `gfx_frame_phase_dispatch`. Un
 * lifting que hiciera `return gfx_frame_phase_dispatch(2);` — como decía una
 * versión previa de gfx.md — devolvería 0.
 */
static void test_los_handlers_eligen_su_fase_y_devuelven_1(void)
{
    plant_phase_table();
    CHECK(gfx_hblank_in_handler(0x8C148F00u, 0u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00002u);

    plant_phase_table();
    CHECK(gfx_hazard_strip_handler(0x8C148F00u, 0u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00004u);
}

/*
 * Los dos parámetros se ignoran de verdad. `gfx_irq_handler` les pasa la
 * dirección de `g_gfx_irq_last_source` y el argumento de la entrada; estos
 * dos callbacks no leen ninguno, y el resultado no puede depender de ellos.
 */
static void test_los_parametros_se_ignoran(void)
{
    plant_phase_table();
    CHECK(gfx_hblank_in_handler(0u, 0xFFFFFFFFu) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00002u);

    plant_phase_table();
    CHECK(gfx_hazard_strip_handler(0xDEADBEEFu, 0x12345678u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00004u);
}

/* --- gfx_irq_handler --- */

#define HBLANK_HANDLER_ADDR   0x8C026FE0u
#define TA_OVERFLOW_ADDR      0x8C052F88u
#define SAVED_CURRENT         0x77u

static uint32_t cb_entry(uint32_t source_id)
{
    return GFX_IRQ_STATE_ADDR + GFX_IRQ_OFF_CALLBACKS +
           source_id * GFX_IRQ_CALLBACK_SIZE;
}

/* Tabla de fases + una entrada de ACK y de callback para `source_id`. La
 * tabla de ACK real está en la imagen; aquí se planta sólo la entrada que
 * hace falta, con los valores de la imagen. */
static void plant_irq(uint32_t source_id, uint32_t reg, uint32_t bits,
                      uint32_t pfn, uint32_t arg)
{
    uint32_t ack = GFX_IRQ_ACK_TABLE_ADDR + (source_id - 16u) * 8u;

    plant_phase_table();
    hal_mem_write32(GFX_IRQ_STATE_ADDR + GFX_IRQ_OFF_CURRENT, SAVED_CURRENT);
    hal_mem_write32(ack, reg);
    hal_mem_write32(ack + 4u, bits);
    hal_mem_write32(cb_entry(source_id) + GFX_IRQ_CB_OFF_PFN, pfn);
    hal_mem_write32(cb_entry(source_id) + GFX_IRQ_CB_OFF_ARG, arg);
}

/* H Blank-in: ACK de su bit, callback por fuente, fase 2, y el marcador de
 * fuente en curso restaurado. */
static void test_irq_hblank_de_punta_a_punta(void)
{
    KofxiStubState *st;
    uint64_t w32;

    plant_irq(0x1Eu, SB_ISTNRM, 0x20u, HBLANK_HANDLER_ADDR, 0u);
    st = kofxi_stub_state();
    st->mmio_count = 0u;
    w32 = st->mem_write32_count;

    gfx_irq_handler(0x1Eu);

    /* 15, source_id, last_source y la restauración; nada más. (El callback
     * de fase, libc_srand, añade su propia escritura.) */
    CHECK(st->mem_write32_count - w32 == 5u);

    CHECK(st->mmio_count == 1u);
    CHECK(st->mmio[0].is_write == 1u && st->mmio[0].addr == SB_ISTNRM &&
          st->mmio[0].value == 0x20u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00002u);
    CHECK(hal_mem_read32(GFX_IRQ_LAST_SOURCE_ADDR) == 0x1Eu);
    CHECK(hal_mem_read32(GFX_IRQ_STATE_ADDR + GFX_IRQ_OFF_CURRENT) ==
          SAVED_CURRENT);
}

/* ch2-DMA: apaga DE/TE de CHCR2 (read-modify-write) ANTES del ACK. */
static void test_irq_ch2_dma_apaga_chcr2(void)
{
    KofxiStubState *st;

    plant_irq(0x12u, SB_ISTNRM, 0x80000u, TA_OVERFLOW_ADDR, 0u);
    kofxi_stub_seed_mmio(SH4_DMAC_CHCR2, 0x00001243u);
    st = kofxi_stub_state();
    st->mmio_count = 0u;

    gfx_irq_handler(0x12u);

    CHECK(st->mmio_count == 3u);
    CHECK(st->mmio[0].is_write == 0u && st->mmio[0].addr == SH4_DMAC_CHCR2);
    CHECK(st->mmio[1].is_write == 1u && st->mmio[1].addr == SH4_DMAC_CHCR2 &&
          st->mmio[1].value == 0x00001240u);
    CHECK(st->mmio[2].is_write == 1u && st->mmio[2].addr == SB_ISTNRM &&
          st->mmio[2].value == 0x80000u);
}

/* Ninguna otra fuente toca CHCR2. */
static void test_irq_otras_fuentes_no_tocan_chcr2(void)
{
    KofxiStubState *st;

    plant_irq(0x13u, SB_ISTNRM, 0x40u, TA_OVERFLOW_ADDR, 0u);
    st = kofxi_stub_state();
    st->mmio_count = 0u;
    gfx_irq_handler(0x13u);
    CHECK(st->mmio_count == 1u && st->mmio[0].addr == SB_ISTNRM);
}

/* source_id <= 15: no hace nada salvo poner 15 y restaurar. */
static void test_irq_fuente_baja_no_despacha(void)
{
    KofxiStubState *st;
    uint64_t w32;

    plant_irq(0x10u, SB_ISTNRM, 0u, 0u, 0u);
    st = kofxi_stub_state();
    st->mmio_count = 0u;
    w32 = st->mem_write32_count;

    gfx_irq_handler(15u);

    CHECK(st->mmio_count == 0u);
    CHECK(st->mem_write32_count - w32 == 2u);
    CHECK(hal_mem_read32(GFX_IRQ_STATE_ADDR + GFX_IRQ_OFF_CURRENT) ==
          SAVED_CURRENT);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0u);
}

/* Error del TA vía gfx_irq_handler: el callback recibe la DIRECCIÓN de
 * g_gfx_irq_last_source y de ahí lee la fuente. */
static void test_irq_overflow_del_ta(void)
{
    plant_irq(0x1Bu, SB_ISTERR, 0x8u, TA_OVERFLOW_ADDR, 0u);
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_OBJ_OVF, LIBC_SRAND_ADDR);
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR, 0xD35C0001u);

    gfx_irq_handler(0x1Bu);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xD35C0001u);
}

/* --- gfx_ta_overflow_handler --- */

static void test_ta_overflow_elige_callback_por_fuente(void)
{
    KofxiStubState *st;
    uint64_t r32;

    /* 0x1B -> +0x10, 0x1C -> +0x14, ambos con el descriptor. */
    kofxi_stub_reset();
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_OBJ_OVF, LIBC_SRAND_ADDR);
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR, 0xAAAA0001u);
    hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, 0x1Bu);
    CHECK(gfx_ta_overflow_handler(GFX_IRQ_LAST_SOURCE_ADDR, 0xDEADu) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xAAAA0001u);

    /* 0x1B con su callback a NULL: no llama (kofxi_call_u32(0) abortaría). */
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_OBJ_OVF, 0u);
    hal_mem_write32(LIBC_RNG_STATE_ADDR, 0u);
    CHECK(gfx_ta_overflow_handler(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0u);

    /* 0x1C con su callback a NULL: no llama al de 0x1B. */
    hal_mem_write32(LIBC_RNG_STATE_ADDR, 0u);
    hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, 0x1Cu);
    CHECK(gfx_ta_overflow_handler(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0u);

    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_PARAM_OVF, LIBC_SRAND_ADDR);
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR, 0xBBBB0002u);
    CHECK(gfx_ta_overflow_handler(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xBBBB0002u);

    /* Otra fuente: no llama a nadie, pero el descriptor se lee igual. */
    hal_mem_write32(LIBC_RNG_STATE_ADDR, 0u);
    hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, 0x1Au);
    st = kofxi_stub_state();
    r32 = st->mem_read32_count;
    CHECK(gfx_ta_overflow_handler(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(st->mem_read32_count - r32 == 2u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0u);
}

/* --- gfx_list_transfer_complete y compañía --- */

#define DESC       0x8C200000u
#define CAPTURE    0x8C201000u
#define TA         GFX_TA_STATE_ADDR

/* El planificador real no deja marca propia. Se planta un descriptor listo en
 * el anillo 2 (modo 99: sólo anota TCNT0 y el estado 3) y se mira si lo
 * tomó. `flags` debe ser los del descriptor que el test cierra: así el
 * puntero de GfxTaState que ese cierre limpia es el que el marcador necesita
 * libre (el anillo 2 relee los punteros). */
#define MARK_DESC (GFX_TA_STATE_ADDR + GFX_TA_RING_BASE_OFF + 2u * GFX_TA_RING_BYTES)

static void sched_arm(uint32_t flags)
{
    hal_mem_write16(GFX_TA_STATE_ADDR + GFX_TA_OFF_PENDING_0 + 12u, 1u);
    hal_mem_write32(MARK_DESC + GFX_XFER_OFF_STATE, 99u);
    hal_mem_write32(MARK_DESC + GFX_XFER_OFF_FLAGS, flags);
}

static int sched_ran(void)
{
    return hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_ACTIVE_0 + 8u) == MARK_DESC;
}

static void xfer_setup(uint32_t source, uint32_t desc_slot)
{
    kofxi_stub_reset();
    hal_mem_write32(TA + desc_slot, DESC);
    hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, source);
}

static int mmio_is(size_t i, int is_write, uint32_t addr, uint32_t value)
{
    KofxiStubState *st = kofxi_stub_state();

    return i < st->mmio_count && st->mmio[i].is_write == (uint8_t)is_write &&
           st->mmio[i].addr == addr &&
           (!is_write || st->mmio[i].value == value);
}

static void test_pvr_read_reg(void)
{
    kofxi_stub_reset();
    kofxi_stub_seed_mmio(0xA05F8138u, 0x12345678u);
    CHECK(gfx_pvr_read_reg(0x138u) == 0x12345678u);
    CHECK(mmio_is(0u, 0, 0xA05F8138u, 0u));
}

/* Sin descriptor: sale sin escribir nada. */
static void test_xfer_sin_descriptor(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, 0x19u);
    st = kofxi_stub_state();
    st->mem_write32_count = st->mem_write16_count = 0u;
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(st->mem_write32_count == 0u && st->mem_write16_count == 0u);
    CHECK(st->mmio_count == 0u);
}

/* Bit por fuente, descriptor por fuente, y la captura sólo en las listas.
 * La barrera no se cumple (espera 0x8000 que nadie marca salvo 0x12). */
static void test_xfer_bit_por_fuente(void)
{
    static const uint32_t src[8] = { 0x11u, 0x13u, 0x15u, 0x16u, 0x17u, 0x18u, 0x19u, 0x14u };
    static const uint16_t bit[8] = { 0x4000u, 0x0100u, 0x10u, 0x08u, 0x04u, 0x02u, 0x01u, 0u };
    int i;

    for (i = 0; i < 8; i++) {
        int is_list = src[i] >= 0x15u && src[i] <= 0x19u;

        xfer_setup(src[i], src[i] == 0x11u ? GFX_TA_OFF_PVR_DESCRIPTOR
                                           : GFX_TA_OFF_TA_DESCRIPTOR);
        hal_mem_write16(DESC + GFX_XFER_OFF_DONE, 0x2000u);   /* se conserva */
        hal_mem_write16(DESC + GFX_XFER_OFF_EXPECTED, 0x8000u);
        hal_mem_write32(DESC + GFX_XFER_OFF_COUNT, CAPTURE);
        sched_arm(0u);
        kofxi_stub_seed_mmio(0xA05F8138u, 0xAAAA0138u);
        kofxi_stub_seed_mmio(0xA05F8134u, 0xAAAA0134u);

        CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
        CHECK(hal_mem_read16(DESC + GFX_XFER_OFF_DONE) == (0x2000u | bit[i]));
        if (is_list) {
            CHECK(hal_mem_read32(CAPTURE + GFX_XFER_OFF_TA_ITP) == 0xAAAA0138u);
            CHECK(hal_mem_read32(CAPTURE + GFX_XFER_OFF_TA_NEXT_OPB) == 0xAAAA0134u);
            CHECK(mmio_is(0u, 0, 0xA05F8138u, 0u) && mmio_is(1u, 0, 0xA05F8134u, 0u));
        }
        CHECK(kofxi_stub_state()->mmio_count == (is_list ? 2u : 0u));
        CHECK(!sched_ran());
    }
}

/* La barrera compara (esperado & hecho) con esperado. */
static void test_xfer_barrera(void)
{
    xfer_setup(0x12u, GFX_TA_OFF_TA_DESCRIPTOR);
    sched_arm(0u);
    hal_mem_write16(DESC + GFX_XFER_OFF_EXPECTED, 0x8001u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(!sched_ran());

    hal_mem_write16(DESC + GFX_XFER_OFF_DONE, 0x0001u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(sched_ran());
}

static void plant_queued(uint32_t flags)
{
    xfer_setup(0x12u, GFX_TA_OFF_TA_DESCRIPTOR);
    hal_mem_write16(DESC + GFX_XFER_OFF_EXPECTED, 0x8000u);
    hal_mem_write32(DESC + GFX_XFER_OFF_FLAGS, flags);
    hal_mem_write32(DESC + GFX_XFER_OFF_STATE, 4u);
    hal_mem_write32(DESC + GFX_XFER_OFF_COUNT, 3u);
    hal_mem_write32(DESC + GFX_XFER_OFF_LENGTH, 0x400u);
    hal_mem_write32(DESC + GFX_XFER_OFF_SRC, 0x0C100000u);
    hal_mem_write32(DESC + GFX_XFER_OFF_SRC_STEP, 0x400u);
    hal_mem_write32(DESC + GFX_XFER_OFF_DST, 0x10000000u);
    hal_mem_write32(DESC + GFX_XFER_OFF_DST_STEP, 0x800u);
    hal_mem_write32(DESC + GFX_XFER_OFF_PVR_DIR, 1u);
    sched_arm(flags);
}

static void check_advanced(void)
{
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_COUNT) == 2u);
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_SRC) == 0x0C100400u);
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_DST) == 0x10000800u);
    CHECK(hal_mem_read16(DESC + GFX_XFER_OFF_DONE) == 0u);
    CHECK(!sched_ran());
}

/* Siguiente transferencia por el canal 2 del DMAC: secuencia exacta. */
static void test_xfer_arranca_ch2(void)
{
    plant_queued(8u);
    kofxi_stub_seed_mmio(SH4_DMAC_CHCR2, 0xFFFFu);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    check_advanced();
    CHECK(kofxi_stub_state()->mmio_count == 9u);
    CHECK(mmio_is(0u, 0, SH4_DMAC_CHCR2, 0u));
    CHECK(mmio_is(1u, 1, SH4_DMAC_CHCR2, 0u));
    CHECK(mmio_is(2u, 1, SH4_DMAC_SAR2, 0x0C100400u));
    CHECK(mmio_is(3u, 1, SH4_DMAC_DMATCR2, 0x20u));
    CHECK(mmio_is(4u, 1, SH4_DMAC_CHCR2, 0x12C1u));
    CHECK(mmio_is(5u, 1, SH4_DMAOR, 0x8201u));
    CHECK(mmio_is(6u, 1, SB_C2DSTAT, 0x10000800u));
    CHECK(mmio_is(7u, 1, SB_C2DLEN, 0x400u));
    CHECK(mmio_is(8u, 1, SB_C2DST, 1u));
}

/* Siguiente transferencia por PVR-DMA; PDTSEL se escribe con 0. */
static void test_xfer_arranca_pvr_dma(void)
{
    plant_queued(0u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    check_advanced();
    CHECK(kofxi_stub_state()->mmio_count == 8u);
    CHECK(mmio_is(0u, 1, SB_PDAPRO, 0x6702007Fu));
    CHECK(mmio_is(1u, 1, SB_PDSTAP, 0x10000800u));
    CHECK(mmio_is(2u, 1, SB_PDSTAR, 0x0C100400u));
    CHECK(mmio_is(3u, 1, SB_PDLEN, 0x400u));
    CHECK(mmio_is(4u, 1, SB_PDDIR, 1u));
    CHECK(mmio_is(5u, 1, SB_PDTSEL, 0u));
    CHECK(mmio_is(6u, 1, SB_PDEN, 1u));
    CHECK(mmio_is(7u, 1, SB_PDST, 1u));

    /* La última transferencia (COUNT == 1) también arranca. */
    plant_queued(0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_COUNT, 1u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_COUNT) == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 8u);
    CHECK(!sched_ran());
}

/* Cierre: anillo, puntero de descriptor, tiempo, callback y planificador. */
static void test_xfer_cierre(void)
{
    /* Estado 4 pero sin transferencias: también cierra. */
    plant_queued(8u);
    hal_mem_write32(DESC + GFX_XFER_OFF_COUNT, 0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_RING, 1u);
    hal_mem_write16(TA + 0x36u, 3u);          /* pendientes del anillo 1 */
    hal_mem_write16(TA + 0x34u, 31u);         /* cabeza del anillo 1 */
    hal_mem_write32(TA + 0x24u, 0xABCDu);     /* activo del anillo 1 */
    hal_mem_write16(TA + GFX_TA_OFF_PENDING_0, 7u);
    hal_mem_write32(TA + GFX_TA_OFF_PVR_DESCRIPTOR, 0x5555u);
    hal_mem_write32(DESC + GFX_XFER_OFF_TIME, 1000u);
    hal_mem_write32(DESC + GFX_XFER_OFF_UNK_28, 0x99u);
    hal_mem_write32(DESC + GFX_XFER_OFF_CALLBACK, LIBC_SRAND_ADDR);
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 900u);

    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read16(TA + 0x36u) == 2u);
    CHECK(hal_mem_read16(TA + 0x34u) == 0u);
    CHECK(hal_mem_read32(TA + 0x24u) == 0u);
    CHECK(hal_mem_read16(TA + GFX_TA_OFF_PENDING_0) == 7u);
    /* Bit 3 de las flags: se limpia el descriptor de TA, no el de PVR. El
     * planificador, que corre después, ocupa el canal libre con el marcador
     * (si no se hubiera limpiado, no lo habría podido tomar). */
    CHECK(hal_mem_read32(TA + GFX_TA_OFF_TA_DESCRIPTOR) == MARK_DESC);
    CHECK(hal_mem_read32(TA + GFX_TA_OFF_PVR_DESCRIPTOR) == 0x5555u);
    /* (1000 - 900) * 128 / 100 */
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_TIME) == 128u);
    CHECK(hal_mem_read32(DESC + GFX_XFER_OFF_UNK_28) == 0u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == DESC);
    CHECK(sched_ran());

    /* Anillos 0 y 2, sin bit 3, sin callback. */
    plant_queued(0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_STATE, 0u);
    hal_mem_write16(TA + GFX_TA_OFF_PENDING_0, 1u);
    hal_mem_write16(TA + GFX_TA_OFF_HEAD_0, 4u);
    hal_mem_write32(TA + GFX_TA_OFF_ACTIVE_0, 0x77u);
    hal_mem_write32(TA + GFX_TA_OFF_PVR_DESCRIPTOR, 0x5555u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read16(TA + GFX_TA_OFF_PENDING_0) == 0u);
    CHECK(hal_mem_read16(TA + GFX_TA_OFF_HEAD_0) == 5u);
    CHECK(hal_mem_read32(TA + GFX_TA_OFF_ACTIVE_0) == 0u);
    CHECK(hal_mem_read32(TA + GFX_TA_OFF_PVR_DESCRIPTOR) == MARK_DESC);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0u);
    CHECK(sched_ran());

    plant_queued(0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_STATE, 0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_RING, 2u);
    hal_mem_write16(TA + 0x3Cu, 9u);
    hal_mem_write16(TA + 0x3Au, 10u);
    hal_mem_write32(TA + 0x28u, 0x66u);
    /* La cabeza que queda (11) es un descriptor de TA y ese canal sigue
     * ocupado (el cierre limpió el de PVR): el planificador no lo toma y el
     * activo del anillo sigue a 0. */
    hal_mem_write32(TA + 0x1040u + 11u * 0x40u + GFX_XFER_OFF_FLAGS, 8u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read16(TA + 0x3Cu) == 8u);
    CHECK(hal_mem_read16(TA + 0x3Au) == 11u);
    CHECK(hal_mem_read32(TA + 0x28u) == 0u);

    /* Anillo fuera de rango: no toca ninguno. */
    plant_queued(0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_STATE, 0u);
    hal_mem_write32(DESC + GFX_XFER_OFF_RING, 3u);
    hal_mem_write16(TA + GFX_TA_OFF_PENDING_0, 5u);
    CHECK(gfx_list_transfer_complete(GFX_IRQ_LAST_SOURCE_ADDR, 0u) == 1);
    CHECK(hal_mem_read16(TA + GFX_TA_OFF_PENDING_0) == 5u);
}

/* --- gfx_vblank_in_handler y gfx_end_of_render_handler --- */

#define ENTRY 0x8C202000u

/*
 * Dos nodos que sirven de marca de fase en el log del planificador:
 *  - el primero, en estado 5 (impar: no se despacha), deja una entrada
 *    0x8C0281AE en CADA pasada, porque la stub marca cada lectura de su
 *    `next` y el recorrido lo lee una vez por pasada;
 *  - el segundo, en estado 4 con +0x38 puesto, sólo se despacha en la fase
 *    1 (y sin fin de render pendiente). Con +0x08 = 1 y el bit 0 de la
 *    máscara de uso de vblank puesto, gfx_frame_node_start_render sale
 *    enseguida sin tocar nada y deja [026B18, 0452E0] en el log.
 * Así una pasada de fase 0 deja [0281AE] y una de fase 1 [0281AE, 026B18, ...].
 */
#define MARK_NODE_A (GFX_NODE_TABLE_ADDR)
#define MARK_NODE_B (GFX_NODE_TABLE_ADDR + GFX_NODE_SIZE)
static void plant_idle_node(void)
{
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR,
                    hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) | 1u);
    hal_mem_write32(MARK_NODE_A + GFX_NODE_OFF_ACTIVE, 1u);
    hal_mem_write32(MARK_NODE_A + GFX_NODE_OFF_STATE, 5u);
    hal_mem_write32(MARK_NODE_A + GFX_NODE_OFF_FINAL_STATE, 9u);
    hal_mem_write32(MARK_NODE_A + GFX_NODE_OFF_NEXT, MARK_NODE_B);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_ACTIVE, 1u);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_STATE, 4u);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_FINAL_STATE, 9u);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_PREV, MARK_NODE_A);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_WAIT_EOR, 1u);
    hal_mem_write32(MARK_NODE_B + GFX_NODE_OFF_MODE, 1u);
    kofxi_stub_mark_reads32(MARK_NODE_A + GFX_NODE_OFF_NEXT, 0x8C0281AEu);
    /* El nodo B deja su marca cuando start_render lee su bandera de niebla, lo
     * primero que hace tras el volcado de paleta y niebla. */
    kofxi_stub_mark2_reads32(MARK_NODE_B + GFX_NODE_OFF_FOG_FLAG, 0x8C026B18u);
}

static size_t calls_of(uint32_t fn)
{
    KofxiStubState *st = kofxi_stub_state();
    size_t i;
    size_t n = 0u;

    for (i = 0u; i < st->unlifted_call_count; i++) {
        if (st->unlifted_calls[i].fn == fn) {
            n++;
        }
    }
    return n;
}

static uint32_t log_fn(size_t i)
{
    KofxiStubState *st = kofxi_stub_state();

    return i < st->unlifted_call_count ? st->unlifted_calls[i].fn : 0u;
}

static void vblank_setup(uint32_t pending, uint32_t defer)
{
    plant_phase_table();
    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, pending);
    hal_mem_write32(GFX_VBLANK_DEFER_COUNTER_ADDR, defer);
    hal_mem_write32(GFX_VBLANK_CURRENT_ENTRY_ADDR, ENTRY);
    hal_mem_write32(GFX_VBLANK_COUNTER_ADDR, 41u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 8u);
    /* La máscara de set pendiente arranca a 0: la compuerta del nodo marca
     * B (gfx_vblank_slot_busy) aplicaría y vaciaría cualquier otra. */
    hal_mem_write32(GFX_VBLANK_MASK_SET_ADDR, 0u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0xFFu);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_VBLANK_BIT, 3u);
    plant_idle_node();
}

/* Sin pendiente: sólo el tramo final, en su orden. */
static void test_vblank_sin_pendiente(void)
{
    KofxiStubState *st;
    uint32_t w0;

    vblank_setup(0u, 5u);
    st = kofxi_stub_state();
    w0 = st->mem_write_seq;
    CHECK(gfx_vblank_in_handler(0xDEADu, 0xBEEFu) == 0);

    /* El watchdog (levantado) no hace nada sin fin de render pendiente. */
    CHECK(st->unlifted_call_count == 2u);
    CHECK(log_fn(0u) == 0x8C0281AEu && log_fn(1u) == 0x8C026B18u);  /* fase 1 */
    /* Nada escrito antes del planificador; después, la fase (libc_srand) y
     * el contador. */
    CHECK(st->unlifted_calls[0].mem_writes_before == w0);
    /* + la del volcado de paleta (banderas a 0) que hace start_render del nodo B. */
    CHECK(st->mem_write_seq - w0 == 3u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00001u);
    CHECK(hal_mem_read32(GFX_VBLANK_COUNTER_ADDR) == 42u);
    CHECK(hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) == 5u);
}

/* Con pendiente, el contador baja y sólo actúa al quedar negativo. */
static void test_vblank_diferido(void)
{
    vblank_setup(1u, 1u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 1u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EVENT_TYPE) == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_COUNTER_ADDR) == 42u);

    /* 0 -> -1: ahora sí. Tipo 8, bit 3 a la máscara de set, reset. */
    hal_mem_write32(GFX_VBLANK_MASK_SET_FLAG_ADDR, 1u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EVENT_TYPE) == 8u);
    /* El bit 3 va a la máscara de set (flag puesto)... y el planificador,
     * que corre después, la aplica: sale de la de uso y la de set queda a 0. */
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0xF7u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_VBLANK_BIT) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_COUNTER_ADDR) == 43u);
}

static void test_vblank_mascaras(void)
{
    /* Flag a 0: la máscara de clear pierde el bit. */
    vblank_setup(1u, 0u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0xF7u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == 0u);

    /* Bit igual al umbral: ninguna máscara, pero sí el reset. */
    vblank_setup(1u, 0u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0x1FFu);  /* el bit 8 existe */
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_VBLANK_BIT, 8u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0x1FFu);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_VBLANK_BIT) == 0xFFFFFFFFu);

    /* Bit "negativo" bajo un umbral enorme: `shad` desplaza a la derecha y
     * la máscara es 0, no 1 << (bit & 31). */
    vblank_setup(1u, 0u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 0xFFFFFFFFu);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_VBLANK_BIT, 0x80000005u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0xFFu);
}

#define EOR_CTX    (GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST)
#define EOR_SHADOW 0x8C20B000u

static void eor_setup(void)
{
    plant_phase_table();
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 1u);
    hal_mem_write32(GFX_EOR_CURRENT_ENTRY_ADDR, ENTRY);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX, 7u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 7u * 4u, 1000u);
    /* Un contexto válido para el callback opcional (gfx_ctx_set_low3). */
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(EOR_CTX + GFX_CTX_OFF_SHADOW, EOR_SHADOW);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_ARG, 5u);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_ARG, EOR_CTX);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_BIT, 2u);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_EOR_MASK_SET_FLAG_ADDR, 1u);
    hal_mem_write32(GFX_EOR_MASK_SET_ADDR, 0x10u);
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 300u);
    plant_idle_node();
}

static void test_eor_sin_pendiente(void)
{
    KofxiStubState *st;
    uint32_t w0;

    eor_setup();
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 0u);
    st = kofxi_stub_state();
    w0 = st->mem_write_seq;
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(st->mem_write_seq == w0);
    CHECK(st->unlifted_call_count == 0u);
    CHECK(st->mmio_count == 0u);
}

static void test_eor_completo(void)
{
    KofxiStubState *st;
    uint32_t w0;

    eor_setup();
    st = kofxi_stub_state();
    kofxi_stub_watch_write32(EOR_SHADOW + GFX_SHADOW_OFF_FLAGS);
    w0 = st->mem_write_seq;
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);

    /* Anillo: se usa el índice viejo (7), el nuevo es 8 & 7 = 0. */
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 28u) == 700u);
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX) == 0u);
    CHECK(hal_mem_read32(GFX_EOR_PENDING_ADDR) == 0u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EVENT_TYPE) == 6u);
    /* Callback con +0x08 == 0, argumentos (entry+0x3C, sched+0x18), después
     * de las cinco escrituras del anillo, el pendiente y el tipo. */
    CHECK(st->unlifted_call_count == 1u);
    CHECK(log_fn(0u) == 0x8C0281AEu);   /* planificador en fase 0: sin 029360 */
    CHECK(hal_mem_read32(EOR_SHADOW + GFX_SHADOW_OFF_FLAGS) == 6u);   /* modo 5 -> 6 */
    CHECK(st->watch_count == 1u && st->watch_seq[0] - w0 == 6u);     /* la 6ª escritura */
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0x14u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(GFX_EOR_LAST_ENTRY_ADDR) == ENTRY);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00000u);

    /* Índice intermedio: slot 3, índice 4. */
    eor_setup();
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX, 3u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 12u, 500u);
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 12u) == 200u);
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX) == 4u);
}

static void test_eor_compuertas(void)
{
    /* +0x08 distinto de cero: no hay callback. */
    eor_setup();
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_CALLBACK_GATE, 1u);
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 1u);
    CHECK(log_fn(0u) == 0x8C0281AEu);

    /* Global 0x8C14BDC0 puesto: ni máscaras ni reset del bit; lo demás sí. */
    eor_setup();
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 2u);   /* cualquier no-cero */
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0x10u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 2u);
    CHECK(hal_mem_read32(GFX_EOR_LAST_ENTRY_ADDR) == ENTRY);

    /* Flag a 0 y bit fuera de umbral. */
    eor_setup();
    hal_mem_write32(GFX_EOR_MASK_SET_FLAG_ADDR, 0u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFFu);
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0xFBu);
    eor_setup();
    hal_mem_write32(GFX_EOR_MASK_SET_ADDR, 0u);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_BIT, 4u);
    CHECK(gfx_end_of_render_handler(0u, 0u) == 0);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 0xFFFFFFFFu);
}

/* --- gfx_render_watchdog y escritura de registros PVR --- */

static void test_pvr_write_y_reset(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    CHECK(gfx_pvr_write_reg(0x44u, 0xCAFEu) == 1);
    CHECK(mmio_is(0u, 1, 0xA05F8044u, 0xCAFEu));

    kofxi_stub_reset();
    CHECK(gfx_pvr_reset_core() == 1);
    st = kofxi_stub_state();
    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 2u) && mmio_is(1u, 1, 0xA05F8008u, 0u));
}

static void watchdog_setup(uint32_t counter)
{
    eor_setup();                       /* fin de render pendiente */
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_CALLBACK_GATE, 1u);  /* sin FUN_8c045860 */
    hal_mem_write32(GFX_WATCHDOG_COUNTER_ADDR, counter);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_PERIOD, 30u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_FIRED, 4u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS, 0x1111u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + 4u, 0x2222u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + 8u, 0x3333u);
}

static void test_watchdog_cuenta_y_no_salta(void)
{
    KofxiStubState *st;
    uint32_t w0;

    /* Sin fin de render pendiente: ni toca el contador. */
    watchdog_setup(5u);
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 0u);
    st = kofxi_stub_state();
    w0 = st->mem_write_seq;
    gfx_render_watchdog();
    CHECK(st->mem_write_seq == w0);

    /* Pendiente y contador 5 -> 4: nada más. */
    watchdog_setup(5u);
    gfx_render_watchdog();
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 4u);
    CHECK(hal_mem_read32(GFX_EOR_PENDING_ADDR) == 1u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 0u);

    /* 2 -> 1: todavía no; salta sólo al llegar exactamente a 0. */
    watchdog_setup(2u);
    gfx_render_watchdog();
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 1u);
    CHECK(kofxi_stub_state()->mmio_count == 0u);
}

/* Contador 1 -> 0: salta. Cuenta, fin de render forzado, reset del núcleo,
 * FUN_8c041460 con las DOS entradas, y recarga. */
static void test_watchdog_salta(void)
{
    KofxiStubState *st;

    watchdog_setup(1u);
    gfx_render_watchdog();
    st = kofxi_stub_state();

    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_FIRED) == 5u);
    /* El fin de render corrió: pendiente bajado, planificador(0), fase 0. */
    CHECK(hal_mem_read32(GFX_EOR_PENDING_ADDR) == 0u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00000u);
    CHECK(st->unlifted_call_count == 3u);
    CHECK(log_fn(0u) == 0x8C0281AEu);   /* planificador del fin de render (fase 0) */
    CHECK(log_fn(1u) == 0x8C041460u && st->unlifted_calls[1].a == 0x1111u);
    CHECK(log_fn(2u) == 0x8C041460u && st->unlifted_calls[2].a == 0x2222u);
    /* TCNT0 del fin de render, luego las dos escrituras de SOFTRESET. */
    CHECK(st->mmio_count == 3u);
    CHECK(mmio_is(1u, 1, 0xA05F8008u, 2u) && mmio_is(2u, 1, 0xA05F8008u, 0u));
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 30u);

    /* Período 1: sin FUN_8c041460, pero sí la recarga. */
    watchdog_setup(1u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_PERIOD, 1u);
    gfx_render_watchdog();
    CHECK(kofxi_stub_state()->unlifted_call_count == 1u);
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 1u);
}

/* Vblank con el watchdog a punto de saltar: el fin de render forzado
 * (planificador 0) corre ANTES del planificador de vblank (1). */
static void test_vblank_llama_al_watchdog_primero(void)
{
    watchdog_setup(1u);
    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 0u);
    CHECK(gfx_vblank_in_handler(0u, 0u) == 0);
    /* Fase 0 (fin de render forzado), 041460 ×2, y después la fase 1. */
    CHECK(kofxi_stub_state()->unlifted_call_count == 5u);
    CHECK(log_fn(0u) == 0x8C0281AEu && log_fn(3u) == 0x8C0281AEu);
    CHECK(log_fn(4u) == 0x8C026B18u);
    CHECK(hal_mem_read32(LIBC_RNG_STATE_ADDR) == 0xF0F00001u);
}

/* --- gfx_frame_scheduler_run y los nodos del pipeline --- */

static uint32_t node_at(uint32_t k)
{
    return GFX_NODE_TABLE_ADDR + k * GFX_NODE_SIZE;
}

static void plant_node(uint32_t k, uint32_t state, uint32_t final_state,
                       uint32_t prev, uint32_t next)
{
    uint32_t n = node_at(k);

    hal_mem_write32(n + GFX_NODE_OFF_ACTIVE, 1u);
    hal_mem_write32(n + GFX_NODE_OFF_STATE, state);
    hal_mem_write32(n + GFX_NODE_OFF_FINAL_STATE, final_state);
    hal_mem_write32(n + GFX_NODE_OFF_PREV, prev);
    hal_mem_write32(n + GFX_NODE_OFF_NEXT, next);
    hal_mem_write32(n + GFX_NODE_OFF_LIST_BIT, 0xFFFFFFFFu);
    hal_mem_write32(n + GFX_ENTRY_OFF_EOR_BIT, 0xFFFFFFFFu);
    hal_mem_write32(n + GFX_ENTRY_OFF_VBLANK_BIT, 0xFFFFFFFFu);
}

static void test_node_find_head(void)
{
    kofxi_stub_reset();
    CHECK(gfx_frame_node_find_head() == 0u);

    plant_node(2u, 3u, 9u, node_at(1u), 0u);   /* activo pero con anterior */
    plant_node(4u, 3u, 9u, 0u, 0u);
    hal_mem_write32(node_at(4u) + GFX_NODE_OFF_ACTIVE, 2u);  /* no es 1 */
    plant_node(7u, 3u, 9u, 0u, 0u);
    CHECK(gfx_frame_node_find_head() == node_at(7u));
    plant_node(5u, 3u, 9u, 0u, 0u);
    CHECK(gfx_frame_node_find_head() == node_at(5u));
}

static void test_node_retire(void)
{
    KofxiStubState *st;
    uint32_t w0;

    /* Vivo: devuelve 1 y no escribe nada. */
    kofxi_stub_reset();
    plant_node(0u, 4u, 9u, 0u, 0u);
    st = kofxi_stub_state();
    w0 = st->mem_write_seq;
    CHECK(gfx_frame_node_retire_if_done(node_at(0u)) == 1);
    CHECK(st->mem_write_seq == w0);

    /* Terminado en medio de la lista: bits a sus máscaras, inactivo,
     * desenlazado, y su `next` intacto. */
    kofxi_stub_reset();
    plant_node(0u, 3u, 9u, 0u, node_at(1u));
    plant_node(1u, 9u, 9u, node_at(0u), node_at(2u));
    plant_node(2u, 3u, 9u, node_at(1u), 0u);
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_LIST_BIT, 1u);
    hal_mem_write32(GFX_LIST_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_LIST_MASK_SET_FLAG_ADDR, 1u);
    hal_mem_write32(node_at(1u) + GFX_ENTRY_OFF_VBLANK_BIT, 2u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0xFFu);
    hal_mem_write32(node_at(1u) + GFX_ENTRY_OFF_EOR_BIT, 5u);  /* >= umbral 0 */
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFFu);
    CHECK(gfx_frame_node_retire_if_done(node_at(1u)) == 0);
    CHECK(hal_mem_read32(GFX_LIST_MASK_SET_ADDR) == 0x2u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0xFBu);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0xFFu);
    CHECK(hal_mem_read32(node_at(1u) + GFX_NODE_OFF_ACTIVE) == 0u);
    CHECK(hal_mem_read32(node_at(0u) + GFX_NODE_OFF_NEXT) == node_at(2u));
    CHECK(hal_mem_read32(node_at(2u) + GFX_NODE_OFF_PREV) == node_at(0u));
    CHECK(hal_mem_read32(node_at(1u) + GFX_NODE_OFF_NEXT) == node_at(2u));

    /* Bit 0 sí cuenta (sólo -1 se salta); bit igual al umbral no; y un -1
     * se lee UNA vez (sin segunda lectura ni umbral). */
    kofxi_stub_reset();
    plant_node(1u, 9u, 9u, 0u, 0u);
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_LIST_BIT, 0u);
    hal_mem_write32(GFX_LIST_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_LIST_MASK_SET_FLAG_ADDR, 1u);
    hal_mem_write32(node_at(1u) + GFX_ENTRY_OFF_VBLANK_BIT, 4u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0x1Fu);
    CHECK(gfx_frame_node_retire_if_done(node_at(1u)) == 0);
    CHECK(hal_mem_read32(GFX_LIST_MASK_SET_ADDR) == 0x1u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0x1Fu);

    kofxi_stub_reset();
    plant_node(1u, 9u, 9u, 0u, 0u);    /* los tres bits a -1 */
    st = kofxi_stub_state();
    w0 = (uint32_t)st->mem_read32_count;
    CHECK(gfx_frame_node_retire_if_done(node_at(1u)) == 0);
    /* estado, final, tres -1, anterior, siguiente */
    CHECK((uint32_t)st->mem_read32_count - w0 == 7u);

    /* Cola: el anterior queda sin siguiente. */
    kofxi_stub_reset();
    plant_node(0u, 3u, 9u, 0u, node_at(1u));
    plant_node(1u, 9u, 9u, node_at(0u), 0u);
    CHECK(gfx_frame_node_retire_if_done(node_at(1u)) == 0);
    CHECK(hal_mem_read32(node_at(0u) + GFX_NODE_OFF_NEXT) == 0u);

    /* Cabeza: el siguiente queda sin anterior. */
    kofxi_stub_reset();
    plant_node(0u, 9u, 9u, 0u, node_at(1u));
    plant_node(1u, 3u, 9u, node_at(0u), 0u);
    CHECK(gfx_frame_node_retire_if_done(node_at(0u)) == 0);
    CHECK(hal_mem_read32(node_at(1u) + GFX_NODE_OFF_PREV) == 0u);
}

#define FBA 0x8C20C000u   /* framebuffer de las pruebas */

static void test_node_arm_vblank(void)
{
    KofxiStubState *st;
    uint32_t n = node_at(3u);

    kofxi_stub_reset();
    plant_node(3u, 6u, 9u, 0u, 0u);
    hal_mem_write32(n + GFX_NODE_OFF_VBLANK_DEFER, 2u);
    hal_mem_write32(n + GFX_NODE_OFF_VBLANK_ARG, 0x77u);
    /* El argumento de presentación es un framebuffer (VRAM en +0x1C). */
    hal_mem_write32(FBA + GFX_FB_OFF_ADDR, 0x1000u);
    hal_mem_write32(GFX_FB_SOF1_OFFSET_ADDR, 0x10u);
    hal_mem_write32(GFX_FB_SOF2_OFFSET_ADDR, 0x20u);
    hal_mem_write32(n + GFX_NODE_OFF_PRESENT_ARG, FBA);
    CHECK(gfx_frame_node_arm_vblank(n) == 0);
    st = kofxi_stub_state();
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 1u);
    CHECK(hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) == 2u);
    CHECK(hal_mem_read32(GFX_VBLANK_CURRENT_ENTRY_ADDR) == n);
    CHECK(hal_mem_read32(GFX_VBLANK_ARG_ADDR) == 0x77u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_STATE) == 7u);
    /* Modo A y B a 0: gfx_fb_set_sof(+0x40, 0). Sin refresco. Modo de
     * framebuffer 0: un solo framebuffer más los desfases. */
    CHECK(st->unlifted_call_count == 0u);
    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 1, 0xA05F8050u, 0x1010u));
    CHECK(mmio_is(1u, 1, 0xA05F8054u, 0x1020u));

    /* Modo A: (+0x40, +0x40) con el modo de framebuffer 1: los dos SOF de
     * lectura y de escritura. Refresco puesto: se baja y gfx_display_update(0). */
    kofxi_stub_reset();
    hal_mem_write32(GFX_FB_R_CTRL_SHADOW_ADDR, 0x101u);
    hal_mem_write32(GFX_VO_CONTROL_SHADOW_ADDR, 0x22u);
    hal_mem_write32(GFX_FB_MODE_ADDR, 1u);
    hal_mem_write32(FBA + GFX_FB_OFF_ADDR, 0x1000u);
    plant_node(3u, 6u, 9u, 0u, 0u);
    hal_mem_write32(n + GFX_NODE_OFF_PRESENT_ARG, FBA);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_MODE_A, 1u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_REFRESH, 1u);
    CHECK(gfx_frame_node_arm_vblank(n) == 0);
    st = kofxi_stub_state();
    CHECK(st->unlifted_call_count == 0u);
    CHECK(st->mmio_count == 7u);
    CHECK(mmio_is(0u, 1, 0xA05F8060u, 0x1000u) && mmio_is(1u, 1, 0xA05F8064u, 0x1000u));
    CHECK(mmio_is(2u, 1, 0xA05F8050u, 0x1000u) && mmio_is(3u, 1, 0xA05F8054u, 0x1000u));
    CHECK(mmio_is(4u, 1, 0xA05F8044u, 0x100u));
    CHECK(mmio_is(5u, 1, 0xA05F80E8u, 0x22u));
    CHECK(mmio_is(6u, 1, 0xA05F8044u, 0x101u));
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_REFRESH) == 0u);

    /* Sólo modo B: ninguna llamada. */
    kofxi_stub_reset();
    plant_node(3u, 6u, 9u, 0u, 0u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_MODE_B, 1u);
    CHECK(gfx_frame_node_arm_vblank(n) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
}

static void sched_setup(void)
{
    kofxi_stub_reset();
    hal_sh4_write_sr(0x40000030u);
    kofxi_stub_state()->sr_write_count = 0u;
    /* El nodo 0 (estado 2, sin slot: no hace nada) deja una marca por lectura de su `next`. */
    kofxi_stub_mark_reads32(node_at(0u) + GFX_NODE_OFF_NEXT, 0x8C0281AEu);
    kofxi_stub_mark2_reads32(node_at(1u) + GFX_NODE_OFF_FOG_FLAG, 0x8C026B18u);   /* entra en start_render */
    /* 0 (estado 2) -> 1 (estado 4) -> 2 (estado 6) */
    plant_node(0u, 2u, 9u, 0u, node_at(1u));
    plant_node(1u, 4u, 9u, node_at(0u), node_at(2u));
    plant_node(2u, 6u, 9u, node_at(1u), 0u);
    /* El estado 4 arranca por el camino B, que desreferencia +0x40. */
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_RENDER_TABLE, 0x8C204000u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_MODE_B, 1u);
    /* Con el modo 0x8C14BDC0, el cierre hace visible `despachado`: si es 1,
     * el bit +0x20 de la última entrada de fin de render pasa a -1. */
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 1u);
    hal_mem_write32(GFX_EOR_LAST_ENTRY_ADDR, ENTRY);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_BIT, 7u);
}

static int sched_dispatched(void)
{
    return hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 0xFFFFFFFFu;
}

static void test_scheduler_sin_nodos(void)
{
    kofxi_stub_reset();
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    CHECK(kofxi_stub_state()->sr_read_count == 0u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
}

static void test_scheduler_despacha_por_estado(void)
{
    KofxiStubState *st;

    sched_setup();
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    st = kofxi_stub_state();
    CHECK(log_fn(0u) == 0x8C0281AEu && st->unlifted_calls[0].a == node_at(0u) + GFX_NODE_OFF_NEXT);
    CHECK(log_fn(1u) == 0x8C026B18u && st->unlifted_calls[1].a == node_at(1u) + GFX_NODE_OFF_FOG_FLAG);
    CHECK(hal_mem_read32(node_at(1u) + GFX_NODE_OFF_STATE) == 5u);  /* arrancado */
    CHECK(sched_dispatched());
    CHECK(hal_mem_read32(node_at(2u) + GFX_NODE_OFF_STATE) == 7u);  /* armado */
    /* Sección crítica: IMASK 0xF y restaurado. */
    CHECK(st->sr_read_count == 3u && st->sr_write_count == 2u);
    CHECK(st->sr_writes[0] == 0x400000F0u && st->sr_writes[1] == 0x40000030u);

    /* El estado 4 no arranca (0xEEEE): no cuenta como despachado. */
    sched_setup();
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_MODE, 1u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR,
                    1u << (hal_mem_read32(node_at(1u) + GFX_NODE_OFF_VBLANK_ARG) & 31u));
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    CHECK(!sched_dispatched());
}

static void test_scheduler_condiciones(void)
{
    /* Fase 0: el estado 6 no se arma. */
    sched_setup();
    CHECK(gfx_frame_scheduler_run(0u) == 0);
    CHECK(hal_mem_read32(node_at(2u) + GFX_NODE_OFF_STATE) == 6u);
    CHECK(!sched_dispatched());   /* en fase 0 el cierre no actúa */

    /* Estado 4 con +0x38: sólo en fase 1. */
    sched_setup();
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_WAIT_EOR, 1u);
    CHECK(gfx_frame_scheduler_run(0u) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 1u);   /* sólo 0281AE */
    sched_setup();
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_WAIT_EOR, 1u);
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    CHECK(log_fn(1u) == 0x8C026B18u);

    /* Fin de render pendiente: el estado 4 espera. Vblank pendiente: el 6. */
    sched_setup();
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 1u);
    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 1u);
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 1u);
    CHECK(hal_mem_read32(node_at(2u) + GFX_NODE_OFF_STATE) == 6u);

    /* Estado impar: no se despacha. Nodo terminado: se retira y el recorrido
     * sigue por su `next`. */
    sched_setup();
    hal_mem_write32(node_at(0u) + GFX_NODE_OFF_STATE, 9u);   /* = final */
    hal_mem_write32(node_at(1u) + GFX_NODE_OFF_STATE, 5u);
    CHECK(gfx_frame_scheduler_run(1u) == 0);
    CHECK(hal_mem_read32(node_at(0u) + GFX_NODE_OFF_ACTIVE) == 0u);
    CHECK(hal_mem_read32(node_at(1u) + GFX_NODE_OFF_PREV) == 0u);
    CHECK(calls_of(0x8C026B18u) == 0u);
    CHECK(hal_mem_read32(node_at(2u) + GFX_NODE_OFF_STATE) == 7u);
}

/* --- gfx_frame_node_submit_lists (estado 2) --- */

static int log_is(size_t i, uint32_t fn, uint32_t a, uint32_t b)
{
    KofxiStubState *st = kofxi_stub_state();

    return i < st->unlifted_call_count && st->unlifted_calls[i].fn == fn &&
           st->unlifted_calls[i].a == a && st->unlifted_calls[i].b == b;
}

#define SUBMIT_CTX (GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST)

/* Descriptor n del anillo 0: lo que devuelve gfx_ta_desc_alloc(0). */
#define H(n) (GFX_TA_STATE_ADDR + GFX_TA_RING_BASE_OFF + GFX_TA_DESC_SIZE * (n))

/* Lo que gfx_ta_list_desc_init deja en h. `src` ya es la dirección traducida
 * por gfx_dma_src_translate. */
static int enqueue_is(uint32_t h, uint32_t src, uint32_t len, uint32_t mark,
                      uint32_t bit)
{
    return hal_mem_read32(h + GFX_XFER_OFF_COUNT) == SUBMIT_CTX &&
           hal_mem_read32(h + GFX_XFER_OFF_SRC) == src &&
           hal_mem_read32(h + GFX_XFER_OFF_DST) == GFX_TA_FIFO_ADDR &&
           hal_mem_read32(h + GFX_XFER_OFF_LENGTH) == len &&
           hal_mem_read32(h + GFX_XFER_OFF_STATE) == mark &&
           hal_mem_read32(h + GFX_XFER_OFF_FLAGS) == 9u &&
           hal_mem_read16(h + GFX_XFER_OFF_EXPECTED) == (bit | 0x8000u) &&
           hal_mem_read16(h + GFX_XFER_OFF_DONE) == 0u;
}

#define SR_INICIAL 0x400000A0u   /* IMASK = 0xA: bit 0 a 0 y bit 3 a 1 */
#define IMASK_INICIAL 0xAu

static void submit_setup(uint32_t count)
{
    uint32_t n = node_at(0u);
    uint32_t l;
    uint32_t t;

    kofxi_stub_reset();
    hal_sh4_write_sr(SR_INICIAL);
    plant_node(0u, 2u, 9u, 0u, 0u);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 8u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x7u);   /* primer slot libre: el 3 */
    /* El valor del slot es un contexto válido: la rutina de preparación del
     * modo 1 (gfx_ta_ctx_list_init) lo programa. */
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(GFX_SLOT_TABLE_ADDR + 3u * 4u, SUBMIT_CTX);
    hal_mem_write32(GFX_LIST_COUNT_ADDR, count);
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_NEXT_ID, 1u);
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 0x777u);
    for (l = 0u; l < 2u; l++) {
        for (t = 0u; t < 5u; t++) {
            hal_mem_write32(n + GFX_NODE_OFF_LIST_ARG_A + l * 20u + t * 4u,
                            0xA000u + l * 16u + t);
            hal_mem_write32(n + GFX_NODE_OFF_LIST_ARG_B + l * 20u + t * 4u,
                            0xB000u + l * 16u + t);
        }
    }
    hal_mem_write32(n + GFX_NODE_OFF_LIST_TYPES, 0x05u);        /* tipos 0 y 2 */
    hal_mem_write32(n + GFX_NODE_OFF_LIST_TYPES + 4u, 0x10u);   /* tipo 4 */
}

static void test_submit_sin_slot(void)
{
    uint32_t w0;

    submit_setup(2u);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 0u);   /* sin slots */
    w0 = kofxi_stub_state()->mem_write_seq;
    CHECK(gfx_frame_node_submit_lists(node_at(0u)) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(kofxi_stub_state()->mem_write_seq == w0);
    CHECK(kofxi_stub_state()->mmio_count == 0u);
}

/* Comprueba el descriptor `h`: estado (+0x28: 2 listo, 3 en curso), anillo 0,
 * id, callback y lista. */
static int desc_is(uint32_t h, uint32_t id, uint32_t callback, uint32_t list,
                   uint32_t state)
{
    return hal_mem_read32(h + GFX_XFER_OFF_ID) == id &&
           hal_mem_read32(h + GFX_XFER_OFF_UNK_28) == state &&
           hal_mem_read32(h + GFX_XFER_OFF_ALLOC_RING) == 0u &&
           hal_mem_read32(h + GFX_XFER_OFF_CALLBACK) == callback &&
           hal_mem_read32(h + GFX_XFER_OFF_LIST) == list;
}

static void test_submit_dos_listas(void)
{
    uint32_t n = node_at(0u);
    KofxiStubState *st;

    submit_setup(2u);
    st = kofxi_stub_state();
    CHECK(gfx_frame_node_submit_lists(n) == 0);

    CHECK(hal_mem_read32(n + GFX_NODE_OFF_STATE) == 3u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_SLOT) == 3u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_SLOT_VALUE) == SUBMIT_CTX);
    CHECK(hal_mem_read32(GFX_SUBMIT_TIME_ADDR) == 0x777u);
    /* gfx_slot_arm_mask con el slot 3. */
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0xFu);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_FLAG_ADDR) == 0u);

    /* Nada sin levantar en el encolado. El primer envío arranca la
     * transferencia de H(0): primero la preparación del modo 1 con el
     * contexto del slot (TCNT0 del encolado, 10 escrituras del TA y la
     * relectura de TA_LIST_INIT) y luego el canal 2; los otros dos envíos
     * encuentran el anillo ocupado. */
    CHECK(st->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST + GFX_CTX_OFF_LIST_COUNT) == 0u);
    CHECK(hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_ACTIVE_0) == H(0));
    CHECK(hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR) == H(0));
    CHECK(hal_mem_read32(H(0) + GFX_XFER_OFF_TIME) == 0x777u);
    CHECK(mmio_is(0u, 0, SH4_TMU_TCNT0, 0u));
    CHECK(mmio_is(1u, 1, 0xA05F8008u, 1u) && mmio_is(2u, 1, 0xA05F8008u, 0u));
    CHECK(mmio_is(10u, 1, 0xA05F8144u, 0x80000000u));
    CHECK(mmio_is(11u, 0, 0xA05F8144u, 0u));
    CHECK(mmio_is(12u, 0, SH4_DMAC_CHCR2, 0u));
    CHECK(mmio_is(14u, 1, SH4_DMAC_SAR2, 0x8C00A000u));
    CHECK(mmio_is(15u, 1, SH4_DMAC_DMATCR2, 0xB000u >> 5));
    CHECK(mmio_is(18u, 1, SB_C2DSTAT, GFX_TA_FIFO_ADDR));
    CHECK(mmio_is(19u, 1, SB_C2DLEN, 0xB000u));
    CHECK(mmio_is(20u, 1, SB_C2DST, 1u));
    CHECK(st->mmio_count == 22u);

    /* Lista 0, tipo 0: primero de la lista 0 -> marca 1; no es el último. */
    CHECK(enqueue_is(H(0), 0x8C00A000u, 0xB000u, 1u, 0x01u));
    CHECK(desc_is(H(0), 1u, 0u, 0u, GFX_XFER_IN_FLIGHT));
    /* Lista 0, tipo 2: marca 0; último de la lista, pero no la última. */
    CHECK(enqueue_is(H(1), 0x8C00A002u, 0xB002u, 0u, 0x04u));
    CHECK(desc_is(H(1), 2u, GFX_LIST_END_CB_OTHER, 0u, 2u));
    /* Lista 1, tipo 4: primero de otra lista -> marca 2; último de la última. */
    CHECK(enqueue_is(H(2), 0x8C00A014u, 0xB014u, 2u, 0x10u));
    CHECK(desc_is(H(2), 3u, GFX_LIST_END_CB_LAST, 1u, 2u));

    /* Tres descriptores del anillo 0, y la sección crítica cerrada. */
    CHECK(hal_mem_read16(GFX_TA_STATE_ADDR + GFX_TA_OFF_PENDING_0) == 3u);
    CHECK(hal_mem_read16(GFX_TA_STATE_ADDR + GFX_TA_OFF_ALLOC_0) == 3u);
    CHECK(hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_BUILD_DEPTH) == 0u);
    CHECK(hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_NEXT_ID) == 4u);
    CHECK(st->sr == SR_INICIAL);
}

/* Una sola lista: su último tipo lleva el callback de "última". Sin
 * listas, sólo el slot, el estado y la marca de tiempo. */
static void test_submit_una_y_ninguna(void)
{
    submit_setup(1u);
    CHECK(gfx_frame_node_submit_lists(node_at(0u)) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(desc_is(H(1), 2u, GFX_LIST_END_CB_LAST, 0u, 2u));

    submit_setup(0u);
    CHECK(gfx_frame_node_submit_lists(node_at(0u)) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(GFX_SUBMIT_TIME_ADDR) == 0x777u);
    CHECK(hal_mem_read32(node_at(0u) + GFX_NODE_OFF_STATE) == 3u);
}

/* --- funciones auxiliares del encolado --- */

#define G GFX_TA_STATE_ADDR

static void alloc_setup(void)
{
    kofxi_stub_reset();
    hal_sh4_write_sr(SR_INICIAL);
    hal_mem_write32(G + GFX_TA_OFF_NEXT_ID, 5u);
}

/* El primer descriptor: abre la sección crítica y sale limpio. */
static void test_desc_alloc_primero(void)
{
    KofxiStubState *st;
    uint32_t d = H(0);
    uint32_t off;
    uint64_t r16;
    uint64_t w16;
    uint64_t w32;
    size_t sr_reads;

    alloc_setup();
    st = kofxi_stub_state();
    for (off = 0u; off < GFX_TA_DESC_SIZE; off += 4u) {
        hal_mem_write32(d + off, 0xFFFFFFFFu);
    }
    r16 = st->mem_read16_count;
    w16 = st->mem_write16_count;
    w32 = st->mem_write32_count;   /* tras la pre-escritura de 0xFF */
    sr_reads = st->sr_read_count;

    CHECK(gfx_ta_desc_alloc(0u) == d);
    for (off = 4u; off < GFX_TA_DESC_SIZE; off += 4u) {
        uint32_t expected = 0u;

        if (off == GFX_XFER_OFF_UNK_28) {
            expected = 1u;
        }
        CHECK(hal_mem_read32(d + off) == expected);
    }
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_ID) == 5u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_NEXT_ID) == 6u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 1u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_SAVED_IMASK) == IMASK_INICIAL);
    CHECK(st->sr == 0x400000F0u);
    CHECK(st->sr_write_count == 2u && st->sr_writes[1] == 0x400000F0u);
    CHECK(st->sr_read_count - sr_reads == 2u);
    CHECK(hal_mem_read16(G + GFX_TA_OFF_PENDING_0) == 1u);
    CHECK(hal_mem_read16(G + GFX_TA_OFF_ALLOC_0) == 1u);

    /* Volumen: dos lecturas y tres escrituras de 16 bits; 22 de 32
     * (imask, profundidad, 16 del borrado, +0x28, +0x20, siguiente id, id). */
    CHECK(st->mem_read16_count - r16 == 4u + 2u);   /* +2 de los dos CHECK de 16 */
    CHECK(st->mem_write16_count - w16 == 3u);
    CHECK(st->mem_write32_count - w32 == 22u);
}

/* El segundo, con la sección ya abierta, no toca SR ni el IMASK guardado. */
static void test_desc_alloc_anidado(void)
{
    KofxiStubState *st;

    alloc_setup();
    CHECK(gfx_ta_desc_alloc(0u) == H(0));
    st = kofxi_stub_state();
    hal_sh4_write_sr(0x400000F0u);
    {
        size_t writes = st->sr_write_count;
        size_t reads = st->sr_read_count;

        CHECK(gfx_ta_desc_alloc(0u) == H(1));
        CHECK(st->sr_write_count == writes && st->sr_read_count == reads);
    }
    CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 2u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_SAVED_IMASK) == IMASK_INICIAL);
    CHECK(hal_mem_read32(H(1) + GFX_XFER_OFF_ID) == 6u);
}

/* Los tres anillos: base, índice, pendientes y el `+0x20` del descriptor. */
static void test_desc_alloc_anillos(void)
{
    uint32_t ring;

    for (ring = 0u; ring < 3u; ring++) {
        uint32_t base = G + GFX_TA_RING_BASE_OFF + ring * GFX_TA_RING_BYTES;
        uint32_t pending = G + GFX_TA_OFF_PENDING_0 + ring * 6u;
        uint32_t alloc = G + GFX_TA_OFF_ALLOC_0 + ring * 6u;
        uint32_t other;

        alloc_setup();
        CHECK(gfx_ta_desc_alloc(ring) == base);
        CHECK(gfx_ta_desc_alloc(ring) == base + GFX_TA_DESC_SIZE);
        CHECK(hal_mem_read32(base + GFX_XFER_OFF_ALLOC_RING) == ring);
        CHECK(hal_mem_read16(pending) == 2u && hal_mem_read16(alloc) == 2u);
        for (other = 0u; other < 3u; other++) {
            if (other != ring) {
                CHECK(hal_mem_read16(G + GFX_TA_OFF_PENDING_0 + other * 6u) == 0u);
                CHECK(hal_mem_read16(G + GFX_TA_OFF_ALLOC_0 + other * 6u) == 0u);
            }
        }
    }
}

/* Anillo lleno (32 pendientes, con signo), anillo inexistente y la
 * contabilidad que se deshace. */
static void test_desc_alloc_fallos(void)
{
    KofxiStubState *st;
    uint32_t pending = G + GFX_TA_OFF_PENDING_0;
    uint32_t alloc = G + GFX_TA_OFF_ALLOC_0;

    alloc_setup();
    st = kofxi_stub_state();
    hal_mem_write16(pending, 32u);
    hal_mem_write16(alloc, 7u);
    CHECK(gfx_ta_desc_alloc(0u) == 0u);
    CHECK(hal_mem_read16(pending) == 32u && hal_mem_read16(alloc) == 7u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 0u);
    CHECK(st->sr == SR_INICIAL && st->sr_write_count == 3u);   /* setup, 0xF0, restauración */
    CHECK(hal_mem_read32(G + GFX_TA_OFF_NEXT_ID) == 5u);

    /* 31 pendientes todavía cabe; 0x8000 es negativo y también. */
    alloc_setup();
    hal_mem_write16(pending, 31u);
    CHECK(gfx_ta_desc_alloc(0u) != 0u && hal_mem_read16(pending) == 32u);
    alloc_setup();
    hal_mem_write16(pending, 0x8000u);
    CHECK(gfx_ta_desc_alloc(0u) != 0u && hal_mem_read16(pending) == 0x8001u);

    /* Los otros anillos usan SU contador de pendientes. */
    alloc_setup();
    hal_mem_write16(G + GFX_TA_OFF_PENDING_0 + 6u, 32u);
    CHECK(gfx_ta_desc_alloc(1u) == 0u);
    CHECK(gfx_ta_desc_alloc(0u) != 0u);
    hal_mem_write16(G + GFX_TA_OFF_PENDING_0 + 12u, 32u);
    CHECK(gfx_ta_desc_alloc(2u) == 0u);

    /* Anillo inexistente. */
    alloc_setup();
    CHECK(gfx_ta_desc_alloc(3u) == 0u);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 0u);
    CHECK(gfx_ta_desc_alloc(0xFFFFFFFFu) == 0u);

    /* Con la sección abierta por otro, el fallo no la cierra. */
    alloc_setup();
    CHECK(gfx_ta_desc_alloc(0u) != 0u);
    st = kofxi_stub_state();
    {
        size_t writes = st->sr_write_count;

        CHECK(gfx_ta_desc_alloc(3u) == 0u);
        CHECK(st->sr_write_count == writes);
        CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 1u);
    }
}

/* El índice se enmascara con 0x1F DESPUÉS de usarlo, y el id da la vuelta. */
static void test_desc_alloc_indice_e_id(void)
{
    uint32_t alloc = G + GFX_TA_OFF_ALLOC_0;

    alloc_setup();
    hal_mem_write16(alloc, 31u);
    CHECK(gfx_ta_desc_alloc(0u) == H(31));
    CHECK(hal_mem_read16(alloc) == 0u);

    alloc_setup();
    hal_mem_write16(alloc, 15u);
    CHECK(gfx_ta_desc_alloc(0u) == H(15));
    CHECK(hal_mem_read16(alloc) == 16u);

    /* Un índice fuera de rango se usa tal cual y sólo se enmascara al
     * guardar. */
    alloc_setup();
    hal_mem_write16(alloc, 0x21u);
    CHECK(gfx_ta_desc_alloc(0u) == H(0x21));
    CHECK(hal_mem_read16(alloc) == 2u);

    /* El índice es un s16 con extensión de signo (`exts.w`). */
    alloc_setup();
    hal_mem_write16(alloc, 0xFFE0u);
    CHECK(gfx_ta_desc_alloc(0u) == G + GFX_TA_RING_BASE_OFF - 0x800u);
    CHECK(hal_mem_read16(alloc) == 1u);

    alloc_setup();
    hal_mem_write32(G + GFX_TA_OFF_NEXT_ID, 0x7FFFFFFEu);
    CHECK(gfx_ta_desc_alloc(0u) == H(0));
    CHECK(hal_mem_read32(H(0) + GFX_XFER_OFF_ID) == 0x7FFFFFFEu);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_NEXT_ID) == 0x7FFFFFFFu);
    CHECK(gfx_ta_desc_alloc(0u) == H(1));
    CHECK(hal_mem_read32(H(1) + GFX_XFER_OFF_ID) == 0x7FFFFFFFu);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_NEXT_ID) == 1u);
}

/* gfx_ta_desc_submit: estado 2, planificador con la profundidad ya baja, y la
 * sección crítica sólo se cierra al llegar a 0. */
static void test_desc_submit(void)
{
    KofxiStubState *st;

    alloc_setup();
    st = kofxi_stub_state();
    CHECK(gfx_ta_desc_alloc(0u) == H(0));
    CHECK(gfx_ta_desc_alloc(0u) == H(1));

    /* Anidado: el planificador ve la sección abierta y no hace nada. */
    {
        size_t writes = st->sr_write_count;
        size_t reads = st->sr_read_count;

        CHECK(gfx_ta_desc_submit(H(1)) == 6u);
        CHECK(hal_mem_read32(H(1) + GFX_XFER_OFF_UNK_28) == 2u);
        CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 1u);
        CHECK(st->sr_write_count == writes && st->sr_read_count == reads);
    }
    CHECK(hal_mem_read32(G + GFX_TA_OFF_ACTIVE_0) == 0u);
    CHECK(st->mmio_count == 0u);

    /* El último: el planificador ya ve la profundidad a 0 (si corriera antes
     * de bajarla, encontraría la sección abierta) y arranca la cabeza del
     * anillo 0. Como `+0x28 = 2` se escribe ANTES, el arranque lo deja en 3. */
    {
        size_t reads = st->sr_read_count;

        CHECK(gfx_ta_desc_submit(H(0)) == 5u);
        CHECK(st->sr_read_count - reads == 1u);
    }
    CHECK(hal_mem_read32(G + GFX_TA_OFF_ACTIVE_0) == H(0));
    CHECK(hal_mem_read32(H(0) + GFX_XFER_OFF_UNK_28) == GFX_XFER_IN_FLIGHT);
    CHECK(hal_mem_read32(G + GFX_TA_OFF_BUILD_DEPTH) == 0u);
    CHECK(st->sr == SR_INICIAL);

    /* Sólo cuentan los 4 bits bajos del IMASK guardado, y la restauración
     * parte del SR de ese momento (no de una máscara fija). */
    alloc_setup();
    CHECK(gfx_ta_desc_alloc(0u) == H(0));
    hal_mem_write32(G + GFX_TA_OFF_SAVED_IMASK, 0x1A5u);
    hal_sh4_write_sr(0x600000F0u);
    CHECK(gfx_ta_desc_submit(H(0)) == 5u);
    CHECK(kofxi_stub_state()->sr == 0x60000050u);
}

static void test_desc_setters(void)
{
    KofxiStubState *st;
    uint32_t d = 0x8C207000u;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    gfx_ta_desc_set_callback(d, 0x8C123456u);
    gfx_ta_desc_set_list(d, 3u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_CALLBACK) == 0x8C123456u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_LIST) == 3u);
    CHECK(st->mem_write32_count == 2u);
    CHECK(hal_mem_read32(d) == 0u && hal_mem_read32(d + 4u) == 0u);
}

static void test_dma_src_translate(void)
{
    CHECK(gfx_dma_src_translate(0u) == 0x8C000000u);
    CHECK(gfx_dma_src_translate(0x0C123456u) == 0x8C123456u);
    CHECK(gfx_dma_src_translate(0x8C001234u) == 0x8C001234u);
    CHECK(gfx_dma_src_translate(0xE0FFFFFFu) == 0x8CFFFFFFu);
    CHECK(gfx_dma_src_translate(0xE1000000u) == 0x10000000u);
    CHECK(gfx_dma_src_translate(0xE1ABCDEFu) == 0x10ABCDEFu);
    CHECK(gfx_dma_src_translate(0xFFFFFFFFu) == 0x10FFFFFFu);
    /* Sin signo: 0x10000000 es menor que el umbral. */
    CHECK(gfx_dma_src_translate(0x10000000u) == 0x8C000000u);
}

static void test_slot_arm_mask(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x101u);
    kofxi_stub_watch_write32(GFX_EOR_MASK_SET_FLAG_ADDR);
    gfx_slot_arm_mask(3u);
    /* El flag vale 1 mientras se escribe la máscara y vuelve a 0. */
    CHECK(st->watch_count == 2u && st->watch_values[0] == 1u &&
          st->watch_values[1] == 0u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0x109u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_FLAG_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_SLOT_TOGGLE_ADDR) == 0u);
    /* flag, máscara, flag: tres regiones en ese orden. */
    CHECK(st->region_count == 4u);   /* 1 del setup */
    CHECK(st->region_starts[1] == GFX_EOR_MASK_SET_FLAG_ADDR);
    CHECK(st->region_starts[2] == GFX_EOR_MASK_CLEAR_ADDR);
    CHECK(st->region_starts[3] == GFX_EOR_MASK_SET_FLAG_ADDR);
    CHECK(st->mem_write32_count == 4u);

    /* Slot negativo: bit 0. Slot 32: sólo cuentan 5 bits. */
    gfx_slot_arm_mask(0xFFFFFFFFu);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0x109u);
    gfx_slot_arm_mask(32u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0x109u);
    gfx_slot_arm_mask(31u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0x80000109u);

    /* Con el modo puesto alterna 0x8C14BDBC. */
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 1u);
    gfx_slot_arm_mask(0u);
    CHECK(hal_mem_read32(GFX_SLOT_TOGGLE_ADDR) == 1u);
    gfx_slot_arm_mask(0u);
    CHECK(hal_mem_read32(GFX_SLOT_TOGGLE_ADDR) == 0u);
    hal_mem_write32(GFX_SLOT_TOGGLE_ADDR, 0xFFFFFFFEu);
    gfx_slot_arm_mask(0u);
    CHECK(hal_mem_read32(GFX_SLOT_TOGGLE_ADDR) == 1u);
}

static void test_pvr_read_field(void)
{
    kofxi_stub_reset();
    kofxi_stub_seed_mmio(0xA05F810Cu, 0x400u);
    CHECK(gfx_pvr_read_field() == 1u);
    CHECK(kofxi_stub_state()->mmio_count == 1u && mmio_is(0u, 0, 0xA05F810Cu, 0u));
    kofxi_stub_seed_mmio(0xA05F810Cu, 0xFFFFFBFFu);
    CHECK(gfx_pvr_read_field() == 0u);
    kofxi_stub_seed_mmio(0xA05F810Cu, 0xFFFFFFFFu);
    CHECK(gfx_pvr_read_field() == 1u);
    kofxi_stub_seed_mmio(0xA05F810Cu, 0u);
    CHECK(gfx_pvr_read_field() == 0u);
}

/* gfx_mem_zero: el ancho depende de la alineación de dst | len, y no toca
 * nada fuera de [dst, dst + len). */
static void mem_zero_case(uint32_t dst, uint32_t len, uint64_t w8, uint64_t w16,
                          uint64_t w32)
{
    KofxiStubState *st;
    uint32_t i;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    for (i = 0u; i < 0x40u; i++) {
        kofxi_stub_sdram()[0x00300000u + i] = 0xFFu;
    }
    st->mem_write8_count = st->mem_write16_count = st->mem_write32_count = 0u;
    gfx_mem_zero(dst, len);
    for (i = 0u; i < 0x40u; i++) {
        uint32_t addr = 0x8C300000u + i;
        uint8_t v = kofxi_stub_sdram()[0x00300000u + i];
        int inside = addr >= dst && addr < dst + len;

        CHECK(v == (inside ? 0x00u : 0xFFu));
    }
    CHECK(st->mem_write8_count == w8);
    CHECK(st->mem_write16_count == w16);
    CHECK(st->mem_write32_count == w32);
}

static void test_mem_zero(void)
{
    mem_zero_case(0x8C300000u, 0x20u, 0u, 0u, 8u);    /* 8 bytes: dos de 32 */
    mem_zero_case(0x8C300008u, 0x10u, 0u, 0u, 4u);
    mem_zero_case(0x8C300004u, 0x10u, 0u, 0u, 4u);    /* dst no alineado a 8 */
    mem_zero_case(0x8C300000u, 0x0Cu, 0u, 0u, 3u);    /* len no múltiplo de 8 */
    mem_zero_case(0x8C300002u, 0x08u, 0u, 4u, 0u);
    mem_zero_case(0x8C300000u, 0x06u, 0u, 3u, 0u);
    mem_zero_case(0x8C300001u, 0x08u, 8u, 0u, 0u);
    mem_zero_case(0x8C300000u, 0x05u, 5u, 0u, 0u);
    mem_zero_case(0x8C300003u, 0x01u, 1u, 0u, 0u);
}

/* --- gfx_frame_scheduler_finish --- */

#define ENTRY2 0x8C203000u

static void finish_setup(void)
{
    kofxi_stub_reset();
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 1u);
    /* El salto de cola arranca ENTRY2 por el camino B: +0x40 válido. */
    hal_mem_write32(ENTRY2 + GFX_NODE_OFF_RENDER_TABLE, 0x8C204000u);
    kofxi_stub_mark2_reads32(ENTRY2 + GFX_NODE_OFF_FOG_FLAG, 0x8C026B18u);
    hal_mem_write32(GFX_EOR_LAST_ENTRY_ADDR, ENTRY);
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_BIT, 2u);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_EOR_MASK_SET_FLAG_ADDR, 1u);
    hal_mem_write32(GFX_EOR_CURRENT_ENTRY_ADDR, ENTRY2);
    hal_mem_write32(ENTRY2 + GFX_ENTRY_OFF_VBLANK_BIT, 1u);
    hal_mem_write32(ENTRY2 + GFX_ENTRY_OFF_ALT_BIT, 2u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_VBLANK_MASK_SET_FLAG_ADDR, 1u);
    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 1u);
    hal_mem_write32(GFX_VBLANK_ARG_ADDR, 0x55u);
}

/* Sin el modo, o en fase 0: nada. */
static void test_finish_compuertas(void)
{
    uint32_t w0;

    finish_setup();
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 0u);
    w0 = kofxi_stub_state()->mem_write_seq;
    gfx_frame_scheduler_finish(1u, 1u);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(kofxi_stub_state()->mem_write_seq == w0);

    finish_setup();
    w0 = kofxi_stub_state()->mem_write_seq;
    gfx_frame_scheduler_finish(0u, 1u);
    gfx_frame_scheduler_finish(0u, 0u);
    CHECK(kofxi_stub_state()->mem_write_seq == w0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
}

/* Despachado: el bit +0x20 de la última entrada de fin de render. */
static void test_finish_despachado(void)
{
    finish_setup();
    gfx_frame_scheduler_finish(1u, 1u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0x4u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 1u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);

    /* Bit fuera de umbral: sin máscara, con reset. Sin última entrada: nada. */
    finish_setup();
    hal_mem_write32(ENTRY + GFX_ENTRY_OFF_EOR_BIT, 4u);
    gfx_frame_scheduler_finish(1u, 1u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 0xFFFFFFFFu);
    finish_setup();
    hal_mem_write32(GFX_EOR_LAST_ENTRY_ADDR, 0u);
    gfx_frame_scheduler_finish(1u, 1u);
    CHECK(hal_mem_read32(ENTRY + GFX_ENTRY_OFF_EOR_BIT) == 2u);
}

/* No despachado: bit +0x24 y bit alterno a vblank, y salto a FUN_8c029360. */
static void test_finish_no_despachado(void)
{
    KofxiStubState *st;
    uint32_t w0;

    finish_setup();
    st = kofxi_stub_state();
    w0 = st->mem_write_seq;
    gfx_frame_scheduler_finish(1u, 0u);
    /* bit 1 (+0x24) y bit ((2 + 1) & 1) + 2 = 3 */
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == ((1u << 1) | (1u << 3)));
    CHECK(hal_mem_read32(ENTRY2 + GFX_ENTRY_OFF_VBLANK_BIT) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(ENTRY2 + GFX_ENTRY_OFF_ALT_BIT) == 3u);
    CHECK(hal_mem_read32(GFX_VBLANK_ARG_ADDR) == 0xFFFFFFFFu);
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 0u);
    /* Salto de cola a gfx_frame_node_start_render(ENTRY2), después de las
     * seis escrituras del cierre; ENTRY2 queda esperando su fin de render. */
    CHECK(log_fn(0u) == 0x8C026B18u && st->unlifted_calls[0].a == ENTRY2 + GFX_NODE_OFF_FOG_FLAG);
    /* 6 escrituras del cierre + la del volcado de paleta (banderas a 0). */
    CHECK(st->unlifted_calls[0].mem_writes_before - w0 == 7u);
    CHECK(hal_mem_read32(ENTRY2 + GFX_NODE_OFF_STATE) == 5u);

    /* +0x28 impar -> bit 2; +0x24 a -1 se salta; bit alterno >= umbral. */
    finish_setup();
    hal_mem_write32(ENTRY2 + GFX_ENTRY_OFF_ALT_BIT, 3u);
    hal_mem_write32(ENTRY2 + GFX_ENTRY_OFF_VBLANK_BIT, 0xFFFFFFFFu);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == (1u << 2));
    CHECK(hal_mem_read32(ENTRY2 + GFX_ENTRY_OFF_ALT_BIT) == 2u);
    finish_setup();
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 3u);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == (1u << 1));   /* sin el 3 */
    CHECK(hal_mem_read32(ENTRY2 + GFX_ENTRY_OFF_ALT_BIT) == 3u);

    /* +0x24 == 0 es un bit válido (sólo -1 se salta). */
    finish_setup();
    hal_mem_write32(ENTRY2 + GFX_ENTRY_OFF_VBLANK_BIT, 0u);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == ((1u << 0) | (1u << 3)));

    /* Fin de render pendiente, o sin entrada en curso: nada. */
    finish_setup();
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 1u);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 1u);
    finish_setup();
    hal_mem_write32(GFX_EOR_CURRENT_ENTRY_ADDR, 0u);
    gfx_frame_scheduler_finish(1u, 0u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
}

/* --- gfx_frame_node_start_render (estado 4) --- */

#define RS   GFX_RENDER_STATE_ADDR
#define PBUF 0x8C204000u

static int log3_is(size_t i, uint32_t fn, uint32_t a, uint32_t b, uint32_t c)
{
    return log_is(i, fn, a, b) && kofxi_stub_state()->unlifted_calls[i].c == c;
}

#define RTARGET 0x8C20D000u   /* framebuffer de destino del render */
#define CTX    (GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST)
#define SHADOW 0x8C209000u

static uint32_t start_setup(uint32_t mode)
{
    uint32_t n = node_at(1u);

    kofxi_stub_reset();
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(CTX + GFX_CTX_OFF_SHADOW, SHADOW);
    plant_node(1u, 4u, 9u, 0u, 0u);
    hal_mem_write32(n + GFX_NODE_OFF_MODE, mode);
    hal_mem_write32(n + GFX_ENTRY_OFF_ALT_BIT, 2u);
    hal_mem_write32(n + GFX_ENTRY_OFF_EOR_ARG, CTX);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_30, 0x30u);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_1A4, 0xA4u);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_1A8, 0xA8u);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_1AC, 0xACu);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_1B0, 0xB0u);
    hal_mem_write32(n + GFX_NODE_OFF_CFG_1C4, 0xC4u);
    hal_mem_write32(n + GFX_NODE_OFF_SLOT, 0x20u);
    hal_mem_write32(GFX_RENDER_TABLE_ADDR + 2u * 4u, RTARGET);
    hal_mem_write32(RTARGET + GFX_FB_OFF_LINESTRIDE, 0x2C2Cu);
    hal_mem_write32(RTARGET + GFX_FB_OFF_ADDR, 0x1C1Cu);
    hal_mem_write32(GFX_VBLANK_ARG_ADDR, 7u);
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 8u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_PERIOD, 30u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX, 5u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_RENDER_ARG, 0x2020u);
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 0x999u);
    return n;
}

static void test_start_prefijo_fog(void)
{
    uint32_t n = start_setup(1u);
    uint64_t w32;

    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 4u);   /* compuerta: slot 2 ocupado */
    hal_mem_write32(n + GFX_NODE_OFF_FOG_FLAG, 1u);
    hal_mem_write32(n + GFX_NODE_OFF_FOG_FLOAT, 0x3F800000u);
    hal_mem_write32(RS, 0x80u);
    hal_mem_write32(RS + 8u, 0x10u);
    hal_mem_write32(RS + 0xCu, 0x20u);
    w32 = kofxi_stub_state()->mem_write32_count;
    CHECK(gfx_frame_node_start_render(n) == (int32_t)GFX_START_RENDER_NOT_STARTED);
    /* bit 0 puesto y quitado (dos escrituras), float, +8, +0xC: cinco; la del
     * volcado de paleta (banderas a 0); y las 15 palabras + la longitud de
     * gfx_fog_params_pack con los parámetros a 0 (sin el bit 25). */
    CHECK(kofxi_stub_state()->mem_write32_count - w32 == 6u + 16u);
    CHECK(hal_mem_read32(RS) == 0x80u);
    CHECK(hal_mem_read32(RS + 0x10u) == 0x3F800000u);
    CHECK(hal_mem_read32(RS + 8u) == 0x11u && hal_mem_read32(RS + 0xCu) == 0x21u);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES) == 15u * 4u);
}

static void test_start_compuertas(void)
{
    uint32_t n;
    uint32_t w0;

    /* Slot ocupado en la máscara de vblank: no arranca y no escribe nada. */
    n = start_setup(1u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 4u);
    w0 = kofxi_stub_state()->mem_write_seq;
    CHECK(gfx_frame_node_start_render(n) == (int32_t)GFX_START_RENDER_NOT_STARTED);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(kofxi_stub_state()->mem_write_seq == w0 + 1u);   /* el volcado de paleta */

    /* 0x8C14BD9C == +0x28: tampoco. */
    n = start_setup(1u);
    hal_mem_write32(GFX_VBLANK_ARG_ADDR, 2u);
    CHECK(gfx_frame_node_start_render(n) == (int32_t)GFX_START_RENDER_NOT_STARTED);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_STATE) == 4u);

    /* Umbral de vblank == 1: ni compuerta ni bit de máscara. */
    n = start_setup(1u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 4u);
    hal_mem_write32(GFX_VBLANK_MASK_SET_ADDR, 0x100u);   /* la compuerta lo consumiría */
    hal_mem_write32(GFX_VBLANK_THRESHOLD_ADDR, 1u);
    CHECK(gfx_frame_node_start_render(n) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 4u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == 0x100u);
}

static void test_start_camino_a(void)
{
    KofxiStubState *st;
    uint32_t n = start_setup(2u);

    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_PERIOD, 1u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_MODE_A, 1u);
    kofxi_stub_seed_mmio(0xA05F810Cu, 0x1D00u);   /* SPG_STATUS: campo 1 */
    CHECK(gfx_frame_node_start_render(n) == 0);
    st = kofxi_stub_state();

    CHECK(hal_mem_read32(n + GFX_NODE_OFF_RENDER_TABLE) == RTARGET);
    CHECK(hal_mem_read32(n + GFX_ENTRY_OFF_VBLANK_BIT) == 2u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0x4u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_FLAG_ADDR) == 0u);
    /* Reset del núcleo del PVR (período 1), luego TCNT0 de la marca. */
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 2u) && mmio_is(1u, 1, 0xA05F8008u, 0u));
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 20u) == 0x999u);
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_MODE_2_ARG) ==
          n + GFX_NODE_OFF_CFG_1B4);
    CHECK(hal_mem_read32(GFX_RENDER_ID_TABLE_ADDR + 8u) == 1u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_RENDER_ID) == 1u);
    /* Espera de fin de render. */
    CHECK(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) == n);
    CHECK(hal_mem_read32(GFX_EOR_PENDING_ADDR) == 1u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_STATE) == 5u);
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 1u);

    /* Lo que sigue sin levantar: 04108A (el estado de render está en reposo:
     * gfx_render_state_apply no llama a nada). */
    CHECK(st->unlifted_call_count == 1u);
    CHECK(log_is(0u, 0x8C04108Au, CTX, 0u));
    /* gfx_render_start(ctx, destino): el bloque de registros de render, tras
     * el reset del núcleo (período 1) y la marca de tiempo. */
    {
        size_t r = 0u;

        while (r < st->mmio_count && !mmio_is(r, 1, 0xA05F802Cu, 0u)) {
            r++;
        }
        CHECK(r + 12u == st->mmio_count);
        CHECK(mmio_is(r + 1u, 1, 0xA05F8020u, 0u));
        CHECK(mmio_is(r + 2u, 1, 0xA05F80F4u, 0x60000u));
        CHECK(mmio_is(r + 3u, 1, 0xA05F8118u, 0u));
        CHECK(mmio_is(r + 4u, 1, 0xA05F8048u, 8u));
        CHECK(mmio_is(r + 5u, 1, 0xA05F808Cu, 0u));
        CHECK(mmio_is(r + 6u, 1, 0xA05F8088u, 0u));
        CHECK(mmio_is(r + 7u, 1, 0xA05F8068u, 0x00AB00A4u));
        CHECK(mmio_is(r + 8u, 1, 0xA05F806Cu, 0x00AF00A8u));
        CHECK(mmio_is(r + 9u, 1, 0xA05F804Cu, 0x2C2Cu));
        CHECK(mmio_is(r + 10u, 1, 0xA05F8060u, 0x1C1Cu));
        CHECK(mmio_is(r + 11u, 1, 0xA05F8014u, 1u));
    }
    /* Los setters del contexto, que ya son código levantado. */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_FLAGS) == 8u);          /* bit 3: +0x30 != 0 */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_PAIR_A) == 0x00AB00A4u); /* (0xAC-1) << 16 | 0xA4 */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_PAIR_B) == 0x00AF00A8u);
    CHECK(hal_mem_read32(CTX + GFX_CTX_OFF_CALLBACK) == GFX_MODE2_CALLBACK);
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_MODE) == 0x60000u);      /* campo 1: bits 17 y 18 */

    /* Modo B con refresco: sin callback de modo 2; gfx_display_update(0). */
    n = start_setup(2u);
    hal_mem_write32(GFX_FB_R_CTRL_SHADOW_ADDR, 0x101u);
    hal_mem_write32(GFX_VO_CONTROL_SHADOW_ADDR, 0x22u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_MODE_B, 1u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_REFRESH, 1u);
    CHECK(gfx_frame_node_start_render(n) == 0);
    CHECK(kofxi_stub_state()->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(CTX + GFX_CTX_OFF_CALLBACK) == 0u);
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_PRESENT_REFRESH) == 0u);
    /* La actualización de pantalla, TCNT0 y las 12 escrituras de gfx_render_start. */
    CHECK(kofxi_stub_state()->mmio_count == 16u);
    CHECK(mmio_is(3u, 0, SH4_TMU_TCNT0, 0u));
    CHECK(mmio_is(0u, 1, 0xA05F8044u, 0x100u));
    CHECK(mmio_is(1u, 1, 0xA05F80E8u, 0x22u));
    CHECK(mmio_is(2u, 1, 0xA05F8044u, 0x101u));
}

static void test_start_camino_b(void)
{
    KofxiStubState *st;
    uint32_t n = start_setup(0u);

    hal_mem_write32(n + GFX_NODE_OFF_RENDER_TABLE, PBUF);
    hal_mem_write32(PBUF + 0x0Cu, 0x0Cu);
    hal_mem_write32(PBUF + 0x10u, 0x10u);
    hal_mem_write32(PBUF + 0x18u, 0x02000000u);
    hal_mem_write32(PBUF + 0x1Cu, 0x1C1Cu);
    hal_mem_write32(RS + 0x78u, 0x7878u);
    CHECK(gfx_frame_node_start_render(n) == 0);
    st = kofxi_stub_state();

    /* Nada sin levantar en el camino B. */
    CHECK(st->unlifted_call_count == 0u);
    /* gfx_render_start_at(ctx, p+0x1C, arg): tras el reset del núcleo (el campo
     * bajo de shadow+0x24 cambió a 0x400) y el bloque de registros. */
    {
        size_t r = 0u;

        while (r < st->mmio_count && !mmio_is(r, 1, 0xA05F802Cu, 0u)) {
            r++;
        }
        CHECK(r >= 2u && mmio_is(r - 2u, 1, 0xA05F8008u, 2u) && mmio_is(r - 1u, 1, 0xA05F8008u, 0u));
        CHECK(r + 12u == st->mmio_count);
        CHECK(mmio_is(r + 9u, 1, 0xA05F804Cu, 0x1E1Eu));            /* (0x7878 << 4) >> 6 */
        CHECK(mmio_is(r + 10u, 1, 0xA05F8060u, 0x1001C1Cu));        /* 0x1C1C + 0x1000000 */
        CHECK(mmio_is(r + 11u, 1, 0xA05F8014u, 1u));
    }
    /* gfx_ctx_set_low3(ctx, +0x1C4 = 0xC4): otro modo -> 1, sobre el bit 3. */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_FLAGS) == 9u);
    /* gfx_ctx_set_low16 con los modos 0 y 0x2020: 0x400. */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_MODE) == 0x400u);
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_PAIR_A) == 0x000B0000u);   /* p+0xC - 1 */
    CHECK(hal_mem_read32(SHADOW + GFX_SHADOW_OFF_PAIR_B) == 0x000F0000u);   /* p+0x10 - 1 */
    CHECK(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + 20u) == 0x999u);
    CHECK(hal_mem_read32(n + GFX_NODE_OFF_STATE) == 5u);
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 40u);   /* período + 10 */

    /* Sin el bit 25 de p+0x18: el tercer argumento es p+0xC. */
    n = start_setup(0u);
    hal_mem_write32(n + GFX_NODE_OFF_RENDER_TABLE, PBUF);
    hal_mem_write32(PBUF + 0x0Cu, 0x0Cu);
    hal_mem_write32(PBUF + 0x1Cu, 0x1C1Cu);
    CHECK(gfx_frame_node_start_render(n) == 0);
    {
        size_t r = 0u;

        while (r < kofxi_stub_state()->mmio_count && !mmio_is(r, 1, 0xA05F804Cu, 3u)) {   /* (0x0C << 4) >> 6 */
            r++;
        }
        CHECK(r < kofxi_stub_state()->mmio_count);
    }

    /* Período 1: también resetea el núcleo del PVR en el camino B. */
    n = start_setup(0u);
    hal_mem_write32(n + GFX_NODE_OFF_RENDER_TABLE, PBUF);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_PERIOD, 1u);
    CHECK(gfx_frame_node_start_render(n) == 0);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 2u) && mmio_is(1u, 1, 0xA05F8008u, 0u));
    CHECK(hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) == 11u);
}

/* --- gfx_ta_list_desc_init --- */

static void test_ta_list_desc_init(void)
{
    KofxiStubState *st;
    uint32_t d = 0x8C206000u;

    kofxi_stub_reset();
    hal_mem_write16(d + GFX_XFER_OFF_DONE, 0xFFFFu);
    st = kofxi_stub_state();
    CHECK(gfx_ta_list_desc_init(d, 0x11u, 0x22u, 0x33u, 2u, 0x10u) == 0);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_COUNT) == 0x11u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_SRC) == 0x22u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_DST) == 0x10000000u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_LENGTH) == 0x33u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_STATE) == 2u);
    CHECK(hal_mem_read32(d + GFX_XFER_OFF_FLAGS) == 9u);
    CHECK(hal_mem_read16(d + GFX_XFER_OFF_EXPECTED) == 0x8010u);
    CHECK(hal_mem_read16(d + GFX_XFER_OFF_DONE) == 0u);
    CHECK(st->mem_write32_count == 6u && st->mem_write16_count == 3u); /* 1 del setup */

    /* Del sexto argumento sólo cuentan 16 bits. */
    CHECK(gfx_ta_list_desc_init(d, 0u, 0u, 0u, 0u, 0x12340001u) == 0);
    CHECK(hal_mem_read16(d + GFX_XFER_OFF_EXPECTED) == 0x8001u);
}

/* --- gfx_ta_xfer_start --- */

#define XD 0x8C208000u

static void xfer_start_setup(uint32_t mode, uint32_t flags)
{
    kofxi_stub_reset();
    hal_mem_write32(XD + GFX_XFER_OFF_STATE, mode);
    hal_mem_write32(XD + GFX_XFER_OFF_FLAGS, flags);
    hal_mem_write32(XD + GFX_XFER_OFF_LENGTH, 0x400u);
    hal_mem_write32(XD + GFX_XFER_OFF_SRC, 0x0C100000u);
    hal_mem_write32(XD + GFX_XFER_OFF_DST, 0x10000000u);
    hal_mem_write32(XD + GFX_XFER_OFF_COUNT, 0x3030u);
    hal_mem_write32(XD + GFX_XFER_OFF_SRC_STEP, 0x3434u);
    hal_mem_write32(XD + GFX_XFER_OFF_PVR_DIR, 0x3C3Cu);
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 0x555u);
}

/* Secuencia del canal 2 a partir del evento `i`; devuelve el siguiente. */
static size_t check_ch2(size_t i)
{
    CHECK(mmio_is(i, 0, SH4_DMAC_CHCR2, 0u));
    CHECK(mmio_is(i + 1u, 1, SH4_DMAC_CHCR2, 0u));
    CHECK(mmio_is(i + 2u, 1, SH4_DMAC_SAR2, 0x0C100000u));
    CHECK(mmio_is(i + 3u, 1, SH4_DMAC_DMATCR2, 0x20u));
    CHECK(mmio_is(i + 4u, 1, SH4_DMAC_CHCR2, 0x12C1u));
    CHECK(mmio_is(i + 5u, 1, SH4_DMAOR, 0x8201u));
    CHECK(mmio_is(i + 6u, 1, SB_C2DSTAT, 0x10000000u));
    CHECK(mmio_is(i + 7u, 1, SB_C2DLEN, 0x400u));
    CHECK(mmio_is(i + 8u, 1, SB_C2DST, 1u));
    return i + 9u;
}

static size_t check_pvr(size_t i, uint32_t dir)
{
    CHECK(mmio_is(i, 1, SB_PDAPRO, 0x6702007Fu));
    CHECK(mmio_is(i + 1u, 1, SB_PDSTAP, 0x10000000u));
    CHECK(mmio_is(i + 2u, 1, SB_PDSTAR, 0x0C100000u));
    CHECK(mmio_is(i + 3u, 1, SB_PDLEN, 0x400u));
    CHECK(mmio_is(i + 4u, 1, SB_PDDIR, dir));
    CHECK(mmio_is(i + 5u, 1, SB_PDTSEL, 0u));
    CHECK(mmio_is(i + 6u, 1, SB_PDEN, 1u));
    CHECK(mmio_is(i + 7u, 1, SB_PDST, 1u));
    return i + 8u;
}

/* Al final: TCNT0 leído y guardado en +0x24, estado 3. */
static void check_start_tail(size_t i)
{
    CHECK(mmio_is(i, 0, SH4_TMU_TCNT0, 0u));
    CHECK(kofxi_stub_state()->mmio_count == i + 1u);
    CHECK(hal_mem_read32(XD + GFX_XFER_OFF_TIME) == 0x555u);
    CHECK(hal_mem_read32(XD + GFX_XFER_OFF_UNK_28) == GFX_XFER_IN_FLIGHT);
}

static void test_xfer_start_modos(void)
{
    KofxiStubState *st;

    xfer_start_setup(0u, 0u);
    st = kofxi_stub_state();
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(0u));
    CHECK(st->unlifted_call_count == 0u);

    /* Modos 1 y 2 con un contexto que no es válido (+0x30 = 0x3030): la
     * preparación no hace nada y el canal 2 arranca igual. */
    xfer_start_setup(1u, 0u);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(0u));
    xfer_start_setup(2u, 0u);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(0u));

    /* Con un contexto válido, la preparación va delante del canal 2. */
    xfer_start_setup(1u, 0u);
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(XD + GFX_XFER_OFF_COUNT, GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(11u));
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 1u));
    xfer_start_setup(2u, 0u);
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(XD + GFX_XFER_OFF_COUNT, GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(4u));
    CHECK(mmio_is(0u, 1, 0xA05F8140u, 0u) && mmio_is(2u, 1, 0xA05F8160u, 0x80000000u));

    /* YUV: reset del TA y los dos registros del convertidor antes del DMA. */
    xfer_start_setup(3u, 0u);
    gfx_ta_xfer_start(XD);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 1u));
    CHECK(mmio_is(1u, 1, 0xA05F8008u, 0u));
    CHECK(mmio_is(2u, 1, 0xA05F814Cu, 0x3434u));
    CHECK(mmio_is(3u, 1, 0xA05F8148u, 0x3030u));
    check_start_tail(check_ch2(4u));
    CHECK(st->unlifted_call_count == 0u);

    /* Modo 4: canal 2 con el bit 3, PVR-DMA (PDDIR = +0x3C) sin él. */
    xfer_start_setup(4u, 8u);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_ch2(0u));
    xfer_start_setup(4u, 0u);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_pvr(0u, 0x3C3Cu));
    xfer_start_setup(4u, 0xFFFFFFF7u);
    gfx_ta_xfer_start(XD);
    check_start_tail(check_pvr(0u, 0x3C3Cu));

    /* Modos 5-7: PVR-DMA con PDDIR = +0x30, sea cual sea el bit 3. */
    {
        uint32_t mode;

        for (mode = 5u; mode <= 7u; mode++) {
            xfer_start_setup(mode, 8u);
            gfx_ta_xfer_start(XD);
            check_start_tail(check_pvr(0u, 0x3030u));
            CHECK(st->unlifted_call_count == 0u);
        }
    }

    /* Otro modo: no arranca nada, pero marca tiempo y estado. */
    {
        static const uint32_t other[] = { 8u, 99u, 0xFFFFFFFFu };
        size_t k;

        for (k = 0u; k < 3u; k++) {
            xfer_start_setup(other[k], 8u);
            gfx_ta_xfer_start(XD);
            check_start_tail(0u);
            CHECK(st->unlifted_call_count == 0u);
        }
    }
}

/* --- gfx_ta_xfer_schedule --- */

#define RING_DESC(ring, idx) \
    (GFX_TA_STATE_ADDR + GFX_TA_RING_BASE_OFF + (ring) * GFX_TA_RING_BYTES + \
     (idx) * GFX_TA_DESC_SIZE)

/* Anillo listo: un pendiente, cabeza `head`, descriptor con `flags` y modo 99
 * (el arranque sólo lee TCNT0). */
static void ring_ready(uint32_t ring, uint32_t head, uint32_t flags)
{
    hal_mem_write16(G + GFX_TA_OFF_PENDING_0 + ring * 6u, 1u);
    hal_mem_write16(G + GFX_TA_OFF_HEAD_0 + ring * 6u, head);
    hal_mem_write32(RING_DESC(ring, head) + GFX_XFER_OFF_FLAGS, flags);
    hal_mem_write32(RING_DESC(ring, head) + GFX_XFER_OFF_STATE, 99u);
}

static uint32_t active_of(uint32_t ring)
{
    return hal_mem_read32(G + GFX_TA_OFF_ACTIVE_0 + ring * 4u);
}

static void xsched_setup(void)
{
    kofxi_stub_reset();
    kofxi_stub_seed_mmio(SH4_TMU_TCNT0, 0x555u);
}

static void test_schedule_ocupado_y_vacio(void)
{
    KofxiStubState *st;

    /* Sección abierta: 0x102 y nada más, aunque haya trabajo. */
    xsched_setup();
    st = kofxi_stub_state();
    ring_ready(0u, 0u, 8u);
    hal_mem_write32(G + GFX_TA_OFF_BUILD_DEPTH, 1u);
    CHECK(gfx_ta_xfer_schedule() == 0x102u);
    CHECK(active_of(0u) == 0u && st->mmio_count == 0u);
    hal_mem_write32(G + GFX_TA_OFF_BUILD_DEPTH, 0xFFFFFFFFu);
    CHECK(gfx_ta_xfer_schedule() == 0x102u);

    /* Nada pendiente. */
    xsched_setup();
    CHECK(gfx_ta_xfer_schedule() == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 0u);
}

/* Cada anillo por separado: la cabeza es un s16 que indexa el anillo, y el
 * canal (TA o PVR) sale del bit 3 de las flags. */
static void test_schedule_un_anillo(void)
{
    uint32_t ring;

    for (ring = 0u; ring < 3u; ring++) {
        xsched_setup();
        ring_ready(ring, 5u, 8u);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(ring) == RING_DESC(ring, 5u));
        CHECK(hal_mem_read32(G + GFX_TA_OFF_TA_DESCRIPTOR) == RING_DESC(ring, 5u));
        CHECK(hal_mem_read32(G + GFX_TA_OFF_PVR_DESCRIPTOR) == 0u);
        CHECK(hal_mem_read32(RING_DESC(ring, 5u) + GFX_XFER_OFF_UNK_28) == GFX_XFER_IN_FLIGHT);
        CHECK(kofxi_stub_state()->mmio_count == 1u);

        xsched_setup();
        ring_ready(ring, 7u, 0u);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(ring) == RING_DESC(ring, 7u));
        CHECK(hal_mem_read32(G + GFX_TA_OFF_PVR_DESCRIPTOR) == RING_DESC(ring, 7u));
        CHECK(hal_mem_read32(G + GFX_TA_OFF_TA_DESCRIPTOR) == 0u);
    }
}

/* Pendientes <= 0 (con signo) o anillo con activo: no arranca. */
static void test_schedule_condiciones(void)
{
    uint32_t ring;
    static const uint32_t no_pending[] = { 0u, 0xFFFFu, 0x8000u };
    size_t k;

    for (ring = 0u; ring < 3u; ring++) {
        for (k = 0u; k < 3u; k++) {
            xsched_setup();
            ring_ready(ring, 1u, 8u);
            hal_mem_write16(G + GFX_TA_OFF_PENDING_0 + ring * 6u, no_pending[k]);
            CHECK(gfx_ta_xfer_schedule() == 0u);
            CHECK(active_of(ring) == 0u && kofxi_stub_state()->mmio_count == 0u);
        }
        /* Con muchos pendientes (0x7FFF, el mayor positivo) sí. */
        xsched_setup();
        ring_ready(ring, 1u, 8u);
        hal_mem_write16(G + GFX_TA_OFF_PENDING_0 + ring * 6u, 0x7FFFu);
        CHECK(gfx_ta_xfer_schedule() == 0u && active_of(ring) == RING_DESC(ring, 1u));

        xsched_setup();
        ring_ready(ring, 1u, 8u);
        hal_mem_write32(G + GFX_TA_OFF_ACTIVE_0 + ring * 4u, 0x1234u);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(ring) == 0x1234u && kofxi_stub_state()->mmio_count == 0u);
    }
}

/* Canal ocupado: con el anillo listo pero su canal en uso, no arranca. Los
 * anillos 0 y 1 comparan con los valores leídos AL ENTRAR; el 2 los relee. */
static void test_schedule_canal_ocupado(void)
{
    uint32_t ring;

    for (ring = 0u; ring < 3u; ring++) {
        xsched_setup();
        ring_ready(ring, 2u, 8u);
        hal_mem_write32(G + GFX_TA_OFF_TA_DESCRIPTOR, 0xAAAAu);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(ring) == 0u);
        CHECK(hal_mem_read32(G + GFX_TA_OFF_TA_DESCRIPTOR) == 0xAAAAu);

        xsched_setup();
        ring_ready(ring, 2u, 0u);
        hal_mem_write32(G + GFX_TA_OFF_PVR_DESCRIPTOR, 0xBBBBu);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(ring) == 0u);
        CHECK(hal_mem_read32(G + GFX_TA_OFF_PVR_DESCRIPTOR) == 0xBBBBu);

        /* Ocupar el canal contrario no estorba. */
        xsched_setup();
        ring_ready(ring, 2u, 8u);
        hal_mem_write32(G + GFX_TA_OFF_PVR_DESCRIPTOR, 0xBBBBu);
        CHECK(gfx_ta_xfer_schedule() == 0u && active_of(ring) == RING_DESC(ring, 2u));
    }
}

/* Anillo 0 y anillo 1 son un if/else: el 1 sólo se mira si el 0 no es
 * elegible. El 2 se mira siempre y relee los punteros de canal. */
static void test_schedule_anillo_0_o_1(void)
{
    static const uint32_t flags[] = { 8u, 0u };
    size_t k;

    /* Los dos listos: sólo el 0, aunque el canal del 1 esté libre. */
    for (k = 0u; k < 2u; k++) {
        xsched_setup();
        ring_ready(0u, 0u, flags[k]);
        ring_ready(1u, 1u, 8u ^ flags[k]);   /* el otro canal */
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(0u) == RING_DESC(0u, 0u));
        CHECK(active_of(1u) == 0u);
        CHECK(kofxi_stub_state()->mmio_count == 1u);
    }

    /* El 0 elegible pero con el canal ocupado: tampoco se mira el 1. */
    xsched_setup();
    ring_ready(0u, 0u, 8u);
    ring_ready(1u, 1u, 0u);
    hal_mem_write32(G + GFX_TA_OFF_TA_DESCRIPTOR, 0xAAAAu);
    CHECK(gfx_ta_xfer_schedule() == 0u);
    CHECK(active_of(0u) == 0u && active_of(1u) == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 0u);

    /* El 0 no elegible (sin pendientes o con activo): pasa al 1. */
    xsched_setup();
    ring_ready(1u, 1u, 0u);
    {
        uint64_t r32 = kofxi_stub_state()->mem_read32_count;

        CHECK(gfx_ta_xfer_schedule() == 0u && active_of(1u) == RING_DESC(1u, 1u));
        /* profundidad, TA, PVR, activo 1, flags, modo (el anillo 0 se
         * descarta por pendientes sin leer su activo) y la lectura de
         * `active_of` del CHECK: el anillo 1 no relee los punteros de canal
         * (con `fresh` serían 8). */
        CHECK(kofxi_stub_state()->mem_read32_count - r32 == 7u);
    }
    xsched_setup();
    ring_ready(0u, 0u, 8u);
    ring_ready(1u, 1u, 0u);
    hal_mem_write32(G + GFX_TA_OFF_ACTIVE_0, 0x1234u);
    CHECK(gfx_ta_xfer_schedule() == 0u && active_of(1u) == RING_DESC(1u, 1u));
}

/* El anillo 2 relee los punteros de canal: si el 0 o el 1 acaban de tomar el
 * suyo, lo ve ocupado; si tomaron el otro, arranca. */
static void test_schedule_anillo_2_relee(void)
{
    static const uint32_t flags[] = { 8u, 0u };
    size_t k;

    for (k = 0u; k < 2u; k++) {
        uint32_t ptr = flags[k] != 0u ? GFX_TA_OFF_TA_DESCRIPTOR
                                      : GFX_TA_OFF_PVR_DESCRIPTOR;
        uint32_t other = flags[k] != 0u ? GFX_TA_OFF_PVR_DESCRIPTOR
                                        : GFX_TA_OFF_TA_DESCRIPTOR;

        /* Tras el anillo 0. */
        xsched_setup();
        ring_ready(0u, 0u, flags[k]);
        ring_ready(2u, 2u, flags[k]);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(0u) == RING_DESC(0u, 0u) && active_of(2u) == 0u);
        CHECK(hal_mem_read32(G + ptr) == RING_DESC(0u, 0u));

        /* Tras el anillo 1 (el 0 sin trabajo). */
        xsched_setup();
        ring_ready(1u, 1u, flags[k]);
        ring_ready(2u, 2u, flags[k]);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(1u) == RING_DESC(1u, 1u) && active_of(2u) == 0u);

        /* Canales distintos: los dos arrancan. */
        xsched_setup();
        ring_ready(0u, 0u, flags[k]);
        ring_ready(2u, 2u, flags[k] ^ 8u);
        CHECK(gfx_ta_xfer_schedule() == 0u);
        CHECK(active_of(0u) == RING_DESC(0u, 0u));
        CHECK(active_of(2u) == RING_DESC(2u, 2u));
        CHECK(hal_mem_read32(G + other) == RING_DESC(2u, 2u));
        CHECK(kofxi_stub_state()->mmio_count == 2u);
    }

    /* La cabeza es un s16 con signo. */
    xsched_setup();
    ring_ready(0u, 0u, 0u);
    hal_mem_write16(G + GFX_TA_OFF_HEAD_0, 0xFFFFu);   /* -1 */
    CHECK(gfx_ta_xfer_schedule() == 0u);
    CHECK(active_of(0u) == G + GFX_TA_RING_BASE_OFF - GFX_TA_DESC_SIZE);
}

/* --- gfx_slot_alloc y gfx_vblank_slot_busy --- */

/* Máscara pendiente: sus bits salen de la de uso, el flag vale 1 sólo
 * durante esa escritura, y sin pendiente no se escribe nada. */
static void test_slot_alloc_pendiente(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_EOR_MASK_SET_ADDR, 0x6u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFu);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 8u);
    kofxi_stub_watch_write32(GFX_EOR_MASK_SET_FLAG_ADDR);
    st->region_count = 0u;
    st->mem_write32_count = 0u;
    CHECK(gfx_slot_alloc() == 1);      /* 0b1001: el 1 ya está libre */
    CHECK(hal_mem_read32(GFX_EOR_MASK_SET_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0x9u);
    CHECK(st->watch_count == 2u && st->watch_values[0] == 1u && st->watch_values[1] == 0u);
    CHECK(st->mem_write32_count == 4u);
    CHECK(st->region_count == 4u);
    CHECK(st->region_starts[0] == GFX_EOR_MASK_SET_ADDR);
    CHECK(st->region_starts[1] == GFX_EOR_MASK_SET_FLAG_ADDR);
    CHECK(st->region_starts[2] == GFX_EOR_MASK_CLEAR_ADDR);
    CHECK(st->region_starts[3] == GFX_EOR_MASK_SET_FLAG_ADDR);

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFu);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 8u);
    st->mem_write32_count = 0u;
    CHECK(gfx_slot_alloc() == 4);
    CHECK(st->mem_write32_count == 0u);
}

static void test_slot_alloc_umbral(void)
{
    KofxiStubState *st;
    uint64_t r32;

    /* Umbral 0: -1 sin mirar la máscara. */
    kofxi_stub_reset();
    CHECK(gfx_slot_alloc() == -1);

    /* Primer libre por debajo del umbral. */
    kofxi_stub_reset();
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x7u);
    CHECK(gfx_slot_alloc() == 3);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xBu);
    CHECK(gfx_slot_alloc() == 2);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFu);
    CHECK(gfx_slot_alloc() == -1);            /* todos ocupados */
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x10u);
    CHECK(gfx_slot_alloc() == 0);             /* el bit 4 es del umbral */
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFFFFFFF0u);
    CHECK(gfx_slot_alloc() == 0);

    /* Un slot >= 32 usa `1 << (slot & 31)`. */
    kofxi_stub_reset();
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 40u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0xFFFFFFFFu);
    CHECK(gfx_slot_alloc() == -1);

    /* Volumen de lecturas: pendiente, modo, umbral, y por vuelta la máscara
     * (y el umbral otra vez si sigue ocupado). Slot 2: 1 + 1 + 1 + 3 + 2. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 4u);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x3u);
    r32 = st->mem_read32_count;
    CHECK(gfx_slot_alloc() == 2);
    CHECK(st->mem_read32_count - r32 == 8u);
}

/* Con el modo puesto el único candidato es el 0/1 de 0x8C14BDBC. */
static void test_slot_alloc_modo(void)
{
    kofxi_stub_reset();
    hal_mem_write32(GFX_EOR_SKIP_MASKS_ADDR, 1u);
    hal_mem_write32(GFX_EOR_THRESHOLD_ADDR, 8u);   /* no cuenta */
    CHECK(gfx_slot_alloc() == 0);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x1u);
    CHECK(gfx_slot_alloc() == -1);
    hal_mem_write32(GFX_SLOT_TOGGLE_ADDR, 1u);
    CHECK(gfx_slot_alloc() == 1);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x2u);
    CHECK(gfx_slot_alloc() == -1);
    hal_mem_write32(GFX_SLOT_TOGGLE_ADDR, 2u);       /* fuera de 0/1: bit 2 */
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x3u);
    CHECK(gfx_slot_alloc() == 2);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR, 0x4u);
    CHECK(gfx_slot_alloc() == -1);
    /* Aplica la pendiente antes de mirar. */
    hal_mem_write32(GFX_EOR_MASK_SET_ADDR, 0x4u);
    CHECK(gfx_slot_alloc() == 2);
}

static void test_vblank_slot_busy(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0xAu);
    CHECK(gfx_vblank_slot_busy(0) == 0);
    CHECK(gfx_vblank_slot_busy(1) == 1);
    CHECK(gfx_vblank_slot_busy(2) == 0);
    CHECK(gfx_vblank_slot_busy(3) == 1);
    CHECK(gfx_vblank_slot_busy(4) == 0);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0x80000000u);
    CHECK(gfx_vblank_slot_busy(31) == 1);
    CHECK(gfx_vblank_slot_busy(30) == 0);

    /* shld: 32 (o múltiplo) da 0, 33 es 1, negativos desplazan a la izquierda. */
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0xFFFFFFFFu);
    CHECK(gfx_vblank_slot_busy(32) == 0);
    CHECK(gfx_vblank_slot_busy(33) == 1);
    CHECK(gfx_vblank_slot_busy(-1) == 0);
    CHECK(gfx_vblank_slot_busy(-32) == 1);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0x2u);
    CHECK(gfx_vblank_slot_busy(-1) == 0);   /* (0x2 << 1) & 1 = 0 */
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0x1u);
    CHECK(gfx_vblank_slot_busy(-1) == 0);
    CHECK(gfx_vblank_slot_busy(0) == 1);

    /* Pendiente: sus bits salen de la de uso antes de mirar; flag 1 y 0. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_VBLANK_MASK_SET_ADDR, 0x6u);
    hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR, 0xFu);
    kofxi_stub_watch_write32(GFX_VBLANK_MASK_SET_FLAG_ADDR);
    st->mem_write32_count = 0u;
    CHECK(gfx_vblank_slot_busy(1) == 0);
    CHECK(gfx_vblank_slot_busy(0) == 1);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) == 0x9u);
    CHECK(hal_mem_read32(GFX_VBLANK_MASK_SET_ADDR) == 0u);
    CHECK(st->watch_count == 2u && st->watch_values[0] == 1u && st->watch_values[1] == 0u);
    CHECK(st->mem_write32_count == 4u);
    /* La máscara EOR no se toca. */
    CHECK(hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) == 0u);
}

/* --- contextos de gráficos --- */

#define CPOOL GFX_CTX_POOL_ADDR
#define CENT(i) (CPOOL + GFX_CTX_POOL_OFF_FIRST + (i) * GFX_CTX_SIZE)
#define CSHADOW 0x8C20A000u

static void ctx_setup(uint32_t count)
{
    kofxi_stub_reset();
    hal_mem_write32(CPOOL + GFX_CTX_POOL_OFF_COUNT, count);
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_SHADOW, CSHADOW);
}

static void test_ctx_valid(void)
{
    KofxiStubState *st;
    uint64_t r32;
    uint32_t i;

    ctx_setup(0u);
    CHECK(gfx_ctx_valid(CENT(0u)) == 0u);

    ctx_setup(3u);
    st = kofxi_stub_state();
    for (i = 0u; i < 3u; i++) {
        r32 = st->mem_read32_count;
        CHECK(gfx_ctx_valid(CENT(i)) == 1u);
        CHECK(st->mem_read32_count - r32 == 1u + i);   /* cuenta releída por vuelta */
    }
    r32 = st->mem_read32_count;
    CHECK(gfx_ctx_valid(CENT(3u)) == 0u);              /* fuera de la cuenta */
    CHECK(st->mem_read32_count - r32 == 4u);
    CHECK(gfx_ctx_valid(CENT(1u) + 1u) == 0u);         /* no alineado */
    CHECK(gfx_ctx_valid(CENT(1u) - 4u) == 0u);
    CHECK(gfx_ctx_valid(0u) == 0u);
    CHECK(gfx_ctx_valid(CPOOL) == 0u);
    /* La cuenta se relee: si baja durante la búsqueda, se respeta. */
    hal_mem_write32(CPOOL + GFX_CTX_POOL_OFF_COUNT, 1u);
    CHECK(gfx_ctx_valid(CENT(1u)) == 0u);
    CHECK(st->mmio_count == 0u);
}

static void test_ctx_set_bit3(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_FLAGS, 0x12u);
    CHECK(gfx_ctx_set_bit3(CENT(0u), 1u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == 0x1Au);
    CHECK(gfx_ctx_set_bit3(CENT(0u), 0xF0u) == 0u);     /* cualquier no-cero */
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == 0x1Au);
    CHECK(gfx_ctx_set_bit3(CENT(0u), 0u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == 0x12u);
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_FLAGS, 0xFFFFFFFFu);
    CHECK(gfx_ctx_set_bit3(CENT(0u), 0u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == 0xFFFFFFF7u);

    /* Contexto no válido: 0xEEEE y nada escrito. */
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_bit3(CENT(1u), 1u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
}

static void test_ctx_set_pairs(void)
{
    KofxiStubState *st;
    uint32_t off;

    for (off = 0u; off < 2u; off++) {
        uint32_t shadow_off = off == 0u ? GFX_SHADOW_OFF_PAIR_A : GFX_SHADOW_OFF_PAIR_B;
        uint32_t (*set)(uint32_t, uint32_t, uint32_t) =
            off == 0u ? gfx_ctx_set_pair_a : gfx_ctx_set_pair_b;

        ctx_setup(1u);
        st = kofxi_stub_state();
        CHECK(set(CENT(0u), 0x123u, 0x456u) == 0u);
        CHECK(hal_mem_read32(CSHADOW + shadow_off) == 0x04560123u);
        /* Sólo cuentan 11 bits de cada uno. */
        CHECK(set(CENT(0u), 0xFFFFF800u | 0x7FFu, 0xFFFFF800u | 0x1u) == 0u);
        CHECK(hal_mem_read32(CSHADOW + shadow_off) == 0x000107FFu);
        CHECK(set(CENT(0u), 0x800u, 0x800u) == 0u);
        CHECK(hal_mem_read32(CSHADOW + shadow_off) == 0u);
        /* El otro campo no se toca. */
        CHECK(hal_mem_read32(CSHADOW + (off == 0u ? GFX_SHADOW_OFF_PAIR_B
                                                  : GFX_SHADOW_OFF_PAIR_A)) == 0u);
        st->mem_write32_count = 0u;
        CHECK(set(CENT(2u), 1u, 1u) == 0xEEEEu);
        CHECK(st->mem_write32_count == 0u);
    }
}

static void test_ctx_set_callback(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_ctx_set_callback(CENT(0u), 0x8C0292E0u) == 0u);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_CALLBACK) == 0x8C0292E0u);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_callback(CENT(0u), 0u) == 0xEEEEu);
    CHECK(gfx_ctx_set_callback(CENT(1u), 5u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_CALLBACK) == 0x8C0292E0u);
    /* Va al contexto, no al bloque sombra. */
    CHECK(hal_mem_read32(CSHADOW + GFX_CTX_OFF_CALLBACK) == 0u);
}

static void test_ctx_set_mode(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0xFFFFFFFFu);
    kofxi_stub_watch_write32(CSHADOW + GFX_SHADOW_OFF_MODE);
    CHECK(gfx_ctx_set_mode(CENT(0u), 1u) == 0u);
    /* Los valores intermedios también son escrituras: se borran los dos bits,
     * se pone el 17 y luego el 18. */
    CHECK(st->watch_count == 3u && st->watch_values[0] == 0xFFF9FFFFu &&
          st->watch_values[1] == 0xFFFBFFFFu && st->watch_values[2] == 0xFFFFFFFFu);
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0xFFFFFFFFu);
    CHECK(gfx_ctx_set_mode(CENT(0u), 0u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == 0xFFFBFFFFu);
    CHECK(gfx_ctx_set_mode(CENT(0u), 7u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == 0xFFFFFFFFu);
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0x00060001u);
    CHECK(gfx_ctx_set_mode(CENT(0u), 0u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == 0x00020001u);
    hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0u);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_mode(CENT(0u), 1u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == 0x60000u);
    CHECK(st->mem_write32_count == 3u);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_mode(CENT(0u), 0u) == 0u);
    CHECK(st->mem_write32_count == 2u);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_mode(CENT(4u), 1u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
}

static void test_display_update(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FB_R_CTRL_SHADOW_ADDR, 0x105u);
    hal_mem_write32(GFX_VO_CONTROL_SHADOW_ADDR, 0x22u);
    CHECK(gfx_display_update(1u) == 0u);
    CHECK(st->mmio_count == 3u);
    CHECK(mmio_is(0u, 1, 0xA05F8044u, 0x104u));   /* bit 0 fuera */
    CHECK(mmio_is(1u, 1, 0xA05F80E8u, 0x2Au));    /* con el bit 3 */
    CHECK(mmio_is(2u, 1, 0xA05F8044u, 0x105u));   /* restaurado */

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FB_R_CTRL_SHADOW_ADDR, 0x105u);
    hal_mem_write32(GFX_VO_CONTROL_SHADOW_ADDR, 0x22u);
    CHECK(gfx_display_update(0u) == 0u);
    CHECK(mmio_is(1u, 1, 0xA05F80E8u, 0x22u));
    CHECK(gfx_display_update(2u) == 0u);          /* sólo el 1 es especial */
    CHECK(mmio_is(4u, 1, 0xA05F80E8u, 0x22u));
    CHECK(st->mmio_count == 6u);
    /* Con FB_R_CTRL sin el bit 0 el primer valor no cambia. */
    hal_mem_write32(GFX_FB_R_CTRL_SHADOW_ADDR, 0x100u);
    CHECK(gfx_display_update(0u) == 0u);
    CHECK(mmio_is(6u, 1, 0xA05F8044u, 0x100u) && mmio_is(8u, 1, 0xA05F8044u, 0x100u));
}

/* --- niebla, y los dos campos de un contexto que salen de tablas --- */

static void test_fog_table_upload(void)
{
    KofxiStubState *st;
    uint32_t i;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 0x1Bu);        /* bit 2 apagado */
    CHECK(gfx_fog_table_upload() == 0x78u);
    CHECK(st->mmio_count == 0u);
    CHECK(hal_mem_read32(GFX_FOG_FLAGS_ADDR) == 0x1Bu);

    for (i = 0u; i < 128u; i++) {
        hal_mem_write32(GFX_FOG_TABLE_ADDR + i * 4u, 0xC0000000u + i * 0x111u);
    }
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 0x14u);
    st->mem_write32_count = 0u;
    CHECK(gfx_fog_table_upload() == 0x78u);
    CHECK(hal_mem_read32(GFX_FOG_FLAGS_ADDR) == 0x10u);    /* sólo el bit 2 */
    CHECK(st->mem_write32_count == 1u);
    CHECK(st->mmio_count == 128u);
    for (i = 0u; i < 128u; i++) {
        CHECK(mmio_is(i, 1, 0xA05F8200u + i * 4u, 0xC0000000u + i * 0x111u));
    }
    /* Ya sin el bit: no repite. */
    CHECK(gfx_fog_table_upload() == 0x78u);
    CHECK(st->mmio_count == 128u);
}

static void test_fog_flush(void)
{
    KofxiStubState *st;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_COL_VERT_ADDR, 0x11u);
    hal_mem_write32(GFX_FOG_COL_RAM_ADDR, 0x22u);
    hal_mem_write32(GFX_FOG_DENSITY_ADDR, 0x33u);
    hal_mem_write32(GFX_FOG_TABLE_ADDR, 0x44u);

    /* Sin banderas: nada. */
    gfx_fog_flush();
    CHECK(st->mmio_count == 0u);

    /* Cada bandera por separado: su registro con su valor, y sólo ella se baja. */
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 8u | 0x40u);
    gfx_fog_flush();
    CHECK(st->mmio_count == 1u && mmio_is(0u, 1, 0xA05F80B4u, 0x11u));
    CHECK(hal_mem_read32(GFX_FOG_FLAGS_ADDR) == 0x40u);

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_COL_RAM_ADDR, 0x22u);
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 1u);
    gfx_fog_flush();
    CHECK(st->mmio_count == 1u && mmio_is(0u, 1, 0xA05F80B0u, 0x22u));
    CHECK(hal_mem_read32(GFX_FOG_FLAGS_ADDR) == 0u);

    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_DENSITY_ADDR, 0x33u);
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 2u);
    gfx_fog_flush();
    CHECK(st->mmio_count == 1u && mmio_is(0u, 1, 0xA05F80B8u, 0x33u));

    /* Todas: tabla, luego VERT, RAM y DENSITY, en ese orden. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_COL_VERT_ADDR, 0x11u);
    hal_mem_write32(GFX_FOG_COL_RAM_ADDR, 0x22u);
    hal_mem_write32(GFX_FOG_DENSITY_ADDR, 0x33u);
    hal_mem_write32(GFX_FOG_TABLE_ADDR, 0x44u);
    hal_mem_write32(GFX_FOG_FLAGS_ADDR, 0xFu);
    gfx_fog_flush();
    CHECK(st->mmio_count == 131u);
    CHECK(mmio_is(0u, 1, 0xA05F8200u, 0x44u));
    CHECK(mmio_is(128u, 1, 0xA05F80B4u, 0x11u));
    CHECK(mmio_is(129u, 1, 0xA05F80B0u, 0x22u));
    CHECK(mmio_is(130u, 1, 0xA05F80B8u, 0x33u));
    CHECK(hal_mem_read32(GFX_FOG_FLAGS_ADDR) == 0u);
}

static void test_ctx_set_low3(void)
{
    static const uint32_t expected[] = { 1u, 0u, 2u, 3u, 4u, 6u, 1u, 1u, 1u };
    static const uint32_t mode[] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0xFFFFFFFFu };
    size_t k;
    KofxiStubState *st;

    for (k = 0u; k < 9u; k++) {
        ctx_setup(1u);
        hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_FLAGS, 0xFFFFFFF8u | 0u);
        CHECK(gfx_ctx_set_low3(CENT(0u), mode[k]) == 0u);
        CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == (0xFFFFFFF8u | expected[k]));
        /* Los otros bits se conservan, con el 3 incluido. */
        hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_FLAGS, 0x0000000Fu);
        CHECK(gfx_ctx_set_low3(CENT(0u), mode[k]) == 0u);
        CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_FLAGS) == (8u | expected[k]));
    }
    ctx_setup(1u);
    st = kofxi_stub_state();
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_low3(CENT(1u), 0u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
}

static void test_ctx_set_low16(void)
{
    static const uint32_t table[0x23] = {
        0x400, 0x401, 0x800, 0x472, 0x800, 0x400, 0x400, 0x400,
        0x400, 0x400, 0x8E3, 0x400, 0x400, 0x400, 0x400, 0x400,
        0x400, 0x400, 0x400, 0x400, 0x3DE, 0x3BF, 0x3A2, 0x387,
        0x36D, 0x400, 0x400, 0x400, 0x400, 0x400, 0x7BD, 0x780,
        0x745, 0x70F, 0x6DB
    };
    uint32_t mode;
    KofxiStubState *st;

    for (mode = 0u; mode < 0x23u; mode++) {
        ctx_setup(1u);
        hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0xABCD1234u);
        CHECK(gfx_ctx_set_low16(CENT(0u), mode) == 0u);
        CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == (0xABCD0000u | table[mode]));
    }
    /* Fuera de la tabla (sin signo): 0x400. */
    {
        static const uint32_t out[] = { 0x23u, 0x24u, 0x2020u, 0x80000000u, 0xFFFFFFFFu };
        size_t k;

        for (k = 0u; k < 5u; k++) {
            ctx_setup(1u);
            hal_mem_write32(CSHADOW + GFX_SHADOW_OFF_MODE, 0xABCD1234u);
            CHECK(gfx_ctx_set_low16(CENT(0u), out[k]) == 0u);
            CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_MODE) == 0xABCD0400u);
        }
    }
    ctx_setup(1u);
    st = kofxi_stub_state();
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_low16(CENT(1u), 2u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
}

#define SA_CTX 0x8C211000u
#define RSA    GFX_RENDER_STATE_ADDR

static void state_setup(void)
{
    kofxi_stub_reset();
    hal_mem_write32(RSA + GFX_RS_OFF_FLOAT_10, 0x3F800000u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_78, 0x78u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_7C, 0x7Cu);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_80, 0x80u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_84, 0x3F000000u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_88, 0x88u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_8C, 0x8Cu);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_90, 0x90u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_94, 0x94u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_98, 0x98u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS, 0xD0u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + 4u, 0xD1u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + 8u, 0xD2u);
}

static void state_ctx_setup(void)
{
    /* Dos contextos válidos, con su bloque sombra, para el bucle del bit 0x80
     * y las llamadas con contexto. */
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 2u);
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_SHADOW, CSHADOW);
    hal_mem_write32(CENT(1u) + GFX_CTX_OFF_SHADOW, CSHADOW + 0x100u);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS, CENT(0u));
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + 4u, CENT(1u));
}

static void test_render_state_apply(void)
{
    KofxiStubState *st;
    size_t k;
    /* Cada bit por sí solo: el registro que escribe y con qué valor. */
    static const struct { uint32_t bit; uint32_t reg; uint32_t value; } single[] = {
        { 2u,    0xA05F8078u, 0x3F000000u },   /* cull: sin signo */
        { 8u,    0xA05F80E4u, 0x1Fu },         /* (0x3FF & 0x3E0) >> 5 */
        { 0x10u, 0xA05F80BCu, 0x88u },
        { 0x20u, 0xA05F80C0u, 0x8Cu },
        { 0x40u, 0xA05F811Cu, 0x90u },
    };

    /* En reposo: sólo baja los pendientes; ninguna llamada. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_PENDING, 0x100u);   /* fuera de los bits usados */
    st->mem_write32_count = 0u;
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->unlifted_call_count == 0u && st->mmio_count == 0u);
    CHECK(st->mem_write32_count == 1u);
    CHECK(hal_mem_read32(RSA + GFX_RS_OFF_PENDING) == 0u);

    for (k = 0u; k < 5u; k++) {
        state_setup();
        state_ctx_setup();
        st = kofxi_stub_state();
        hal_mem_write32(RSA + GFX_RS_OFF_VAL_84, 0xBF000000u | 0x00FFFFFFu);   /* con el bit de signo */
        hal_mem_write32(RSA + GFX_RS_OFF_VAL_78, 0x3FFu);
        hal_mem_write32(RSA + GFX_RS_OFF_VAL_90, 0xABCDEF90u);
        hal_mem_write32(RSA + GFX_RS_OFF_PENDING, single[k].bit);
        CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
        CHECK(st->mmio_count == 1u);
        if (k == 0u) {
            CHECK(mmio_is(0u, 1, single[k].reg, 0x3FFFFFFFu));      /* bit 31 fuera */
        } else if (k == 4u) {
            CHECK(mmio_is(0u, 1, single[k].reg, 0x90u));            /* & 0xFF */
        } else {
            CHECK(mmio_is(0u, 1, single[k].reg, single[k].value));
        }
        CHECK(hal_mem_read32(RSA + GFX_RS_OFF_PENDING) == 0u);
    }

    /* Bit 4: FPU_SHAD_SCALE = (+0x7C << 8) | (+0x80 & 0xFF), y +0x80 se lee
     * antes que +0x7C. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_PENDING, 4u);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_7C, 0x7Cu);
    hal_mem_write32(RSA + GFX_RS_OFF_VAL_80, 0x1280u);
    kofxi_stub_mark_reads32(RSA + GFX_RS_OFF_VAL_80, 0xAA80u);
    kofxi_stub_mark2_reads32(RSA + GFX_RS_OFF_VAL_7C, 0xAA7Cu);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->unlifted_call_count == 2u && log_fn(0u) == 0xAA80u && log_fn(1u) == 0xAA7Cu);
    CHECK(st->mmio_count == 1u && mmio_is(0u, 1, 0xA05F8074u, 0x7C80u));

    /* Bit 0 de la bandera del slot: profundidad de fondo al bloque sombra del
     * contexto y el envío de los parámetros de niebla; baja sólo ese bit. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_SLOT_FLAGS + 3u * 4u, 0x3u);
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES, 0x40u);
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_DATA, 0xF06u);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_BG_DEPTH) == 0x3F800000u);
    CHECK(st->unlifted_call_count == 3u);
    CHECK(log_is(0u, 0x8C053278u, CENT(0u), 0u));
    CHECK(log3_is(1u, 0x8C053060u, 0x4242u, GFX_FOG_PACK_ADDR + 8u, 0x40u));
    CHECK(log_is(2u, 0x8C053220u, CENT(0u), 0xF06u));
    CHECK(hal_mem_read32(RSA + GFX_RS_OFF_SLOT_FLAGS + 3u * 4u) == 0x2u);
    CHECK(hal_mem_read32(RSA + GFX_RS_OFF_SLOT_FLAGS + 1u * 4u) == 0u);

    /* Sólo cuenta el bit 0 de la bandera del slot. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_SLOT_FLAGS + 3u * 4u, 0x2u);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_BG_DEPTH) == 0u);
    CHECK(hal_mem_read32(RSA + GFX_RS_OFF_SLOT_FLAGS + 3u * 4u) == 0x2u);
    /* La bandera depende de `count`. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_SLOT_FLAGS + 0u * 4u, 1u);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->unlifted_call_count == 0u);
    CHECK(hal_mem_read32(RSA + GFX_RS_OFF_SLOT_FLAGS) == 1u);
    /* Con un contexto no válido no escribe nada en la sombra. */
    state_setup();
    state_ctx_setup();
    hal_mem_write32(RSA + GFX_RS_OFF_SLOT_FLAGS + 3u * 4u, 1u);
    CHECK(gfx_render_state_apply(3u, CENT(0u) + 4u) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_BG_DEPTH) == 0u);

    /* El bloqueo enmascara los pendientes. */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_LOCK, 0xCEu);        /* enmascara 2, 4, 8, 0x40, 0x80 */
    hal_mem_write32(RSA + GFX_RS_OFF_PENDING, 0xFEu);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 1, 0xA05F80BCu, 0x88u) && mmio_is(1u, 1, 0xA05F80C0u, 0x8Cu));

    /* Todos a la vez: el orden 2, 4, 8, 0x10, 0x20, 0x40 y luego las dos
     * vueltas del 0x80 (el Y_COEFF de cada contexto). */
    state_setup();
    state_ctx_setup();
    st = kofxi_stub_state();
    hal_mem_write32(RSA + GFX_RS_OFF_PENDING, 0xFEu);
    CHECK(gfx_render_state_apply(3u, CENT(0u)) == 0u);
    CHECK(st->mmio_count == 6u);
    CHECK(mmio_is(0u, 1, 0xA05F8078u, 0x3F000000u & 0x7FFFFFFFu));
    CHECK(mmio_is(1u, 1, 0xA05F8074u, 0x7C80u));
    CHECK(mmio_is(2u, 1, 0xA05F80E4u, 0x3u));         /* (0x78 & 0x3E0) >> 5 */
    CHECK(mmio_is(3u, 1, 0xA05F80BCu, 0x88u));
    CHECK(mmio_is(4u, 1, 0xA05F80C0u, 0x8Cu));
    CHECK(mmio_is(5u, 1, 0xA05F811Cu, 0x90u));
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_Y_COEFF) == 0x9894u);
    CHECK(hal_mem_read32(CSHADOW + 0x100u + GFX_SHADOW_OFF_Y_COEFF) == 0x9894u);

    /* Bucle del bit 0x80: siempre dos vueltas, sea cual sea `count`. */
    {
        static const uint32_t counts[] = { 0u, 1u, 2u, 3u, 9u };

        for (k = 0u; k < 5u; k++) {
            state_setup();
            state_ctx_setup();
            st = kofxi_stub_state();
            hal_mem_write32(RSA + GFX_RS_OFF_PENDING, 0x80u);
            st->mem_write32_count = 0u;
            CHECK(gfx_render_state_apply(counts[k], CENT(0u)) == 0u);
            CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_Y_COEFF) == 0x9894u);
            CHECK(hal_mem_read32(CSHADOW + 0x100u + GFX_SHADOW_OFF_Y_COEFF) == 0x9894u);
            CHECK(st->mem_write32_count == 1u + 2u * 2u);   /* pendiente + 2×(global y sombra) */
        }
    }
}

/* Los ocho setters sueltos. */
static void test_render_setters(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_ctx_set_bg_depth(CENT(0u), 0x40490FDBu) == 0u);
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_BG_DEPTH) == 0x40490FDBu);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_bg_depth(CENT(1u), 5u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_pvr_set_cull_val(0xC0800000u) == 0u);
    CHECK(gfx_pvr_set_cull_val(0x7FFFFFFFu) == 0u);
    CHECK(gfx_pvr_set_cull_val(0x80000000u) == 0u);
    CHECK(mmio_is(0u, 1, 0xA05F8078u, 0x40800000u));
    CHECK(mmio_is(1u, 1, 0xA05F8078u, 0x7FFFFFFFu));
    CHECK(mmio_is(2u, 1, 0xA05F8078u, 0u));

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_pvr_set_shad_scale(0x12u, 0x34u) == 0u);
    CHECK(gfx_pvr_set_shad_scale(0x12u, 0xFFFFFF34u) == 0u);
    CHECK(gfx_pvr_set_shad_scale(0xFFu, 0u) == 0u);
    CHECK(mmio_is(0u, 1, 0xA05F8074u, 0x1234u) && mmio_is(1u, 1, 0xA05F8074u, 0x1234u));
    CHECK(mmio_is(2u, 1, 0xA05F8074u, 0xFF00u));

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_pvr_set_text_control(0x3FFu) == 0u);
    CHECK(gfx_pvr_set_text_control(0x1E0u) == 0u);
    CHECK(gfx_pvr_set_text_control(0xFFFFFC1Fu) == 0u);
    CHECK(mmio_is(0u, 1, 0xA05F80E4u, 0x1Fu) && mmio_is(1u, 1, 0xA05F80E4u, 0x0Fu));
    CHECK(mmio_is(2u, 1, 0xA05F80E4u, 0u));

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_pvr_set_fog_clamp_max(0xAABBCCDDu) == 0u);
    CHECK(gfx_pvr_set_fog_clamp_min(0x11223344u) == 0u);
    CHECK(gfx_pvr_set_pt_alpha_ref(0xFFFFFF7Fu) == 0u);
    CHECK(mmio_is(0u, 1, 0xA05F80BCu, 0xAABBCCDDu));
    CHECK(mmio_is(1u, 1, 0xA05F80C0u, 0x11223344u));
    CHECK(mmio_is(2u, 1, 0xA05F811Cu, 0x7Fu));

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_ctx_set_y_coeff(CENT(0u), 0x1234u, 0x5678u) == 0u);
    CHECK(hal_mem_read32(GFX_Y_COEFF_SHADOW_ADDR) == 0x7834u);     /* ((0x5678 & 0xFF) << 8) | (0x1234 & 0xFF) */
    CHECK(hal_mem_read32(CSHADOW + GFX_SHADOW_OFF_Y_COEFF) == 0x7834u);
    st->mem_write32_count = 0u;
    CHECK(gfx_ctx_set_y_coeff(CENT(1u), 1u, 2u) == 0xEEEEu);
    CHECK(st->mem_write32_count == 0u);
    CHECK(hal_mem_read32(GFX_Y_COEFF_SHADOW_ADDR) == 0x7834u);

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES, 0x24u);
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_DATA, 0xC0FFEEu);
    gfx_ctx_upload_fog_params(CENT(0u));
    CHECK(st->unlifted_call_count == 3u);
    CHECK(log_is(0u, 0x8C053278u, CENT(0u), 0u));
    CHECK(log3_is(1u, 0x8C053060u, 0x4242u, GFX_FOG_PACK_ADDR + 8u, 0x24u));
    CHECK(log_is(2u, 0x8C053220u, CENT(0u), 0xC0FFEEu));
}

/* --- rutinas de preparación del TA sobre un contexto --- */

static void test_ta_ctx_list_init(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT, 7u);
    hal_mem_write32(CENT(0u) + 0x38u, 0x38u);   /* TA_GLOB_TILE_CLIP */
    hal_mem_write32(CENT(0u) + 0x48u, 0x48u);   /* TA_ALLOC_CTRL */
    hal_mem_write32(CENT(0u) + 0x28u, 0x28u);   /* TA_OL_BASE */
    hal_mem_write32(CENT(0u) + 0x20u, 0x20u);   /* TA_ISP_BASE */
    hal_mem_write32(CENT(0u) + 0x30u, 0x30u);   /* TA_OL_LIMIT */
    hal_mem_write32(CENT(0u) + 0x2Cu, 0x2Cu);   /* TA_ISP_LIMIT */
    hal_mem_write32(CENT(0u) + 0x34u, 0x34u);   /* TA_NEXT_OPB_INIT */
    kofxi_stub_seed_mmio(0xA05F8144u, 0x99u);
    CHECK(gfx_ta_ctx_list_init(CENT(0u)) == 0u);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT) == 0u);
    CHECK(st->mmio_count == 11u);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 1u));
    CHECK(mmio_is(1u, 1, 0xA05F8008u, 0u));
    CHECK(mmio_is(2u, 1, 0xA05F813Cu, 0x38u));
    CHECK(mmio_is(3u, 1, 0xA05F8140u, 0x48u));
    CHECK(mmio_is(4u, 1, 0xA05F8124u, 0x28u));
    CHECK(mmio_is(5u, 1, 0xA05F8128u, 0x20u));
    CHECK(mmio_is(6u, 1, 0xA05F812Cu, 0x30u));
    CHECK(mmio_is(7u, 1, 0xA05F8130u, 0x2Cu));
    CHECK(mmio_is(8u, 1, 0xA05F8164u, 0x34u));
    CHECK(mmio_is(9u, 1, 0xA05F8144u, 0x80000000u));
    CHECK(mmio_is(10u, 0, 0xA05F8144u, 0u));

    /* El contador se pone a 0 ANTES de tocar el TA. */
    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT, 7u);
    CHECK(gfx_ta_ctx_list_init(CENT(0u)) == 0u);
    CHECK(st->mmio[0].mem_writes_before == 4u);   /* 2 de ctx_setup, 1 del test y la del contador */

    ctx_setup(1u);
    st = kofxi_stub_state();
    CHECK(gfx_ta_ctx_list_init(CENT(1u)) == 0xEEEEu);
    CHECK(st->mmio_count == 0u);
}

static void test_ta_ctx_list_cont(void)
{
    KofxiStubState *st;

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT, 2u);
    hal_mem_write32(CENT(0u) + 0x48u + 3u * 8u, 0xA1u);
    hal_mem_write32(CENT(0u) + 0x48u + 3u * 8u + 4u, 0xA2u);
    hal_mem_write32(CENT(0u) + 0x48u + 2u * 8u, 0xB1u);   /* la anterior: no */
    kofxi_stub_seed_mmio(0xA05F8144u, 0x5555u);
    CHECK(gfx_ta_ctx_list_cont(CENT(0u)) == 0x5555u);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT) == 3u);
    CHECK(st->mmio_count == 4u);
    CHECK(mmio_is(0u, 1, 0xA05F8140u, 0xA1u));
    CHECK(mmio_is(1u, 1, 0xA05F8124u, 0xA2u));
    CHECK(mmio_is(2u, 1, 0xA05F8160u, 0x80000000u));
    CHECK(mmio_is(3u, 0, 0xA05F8144u, 0u));

    CHECK(gfx_ta_ctx_list_cont(CENT(0u)) == 0x5555u);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT) == 4u);

    ctx_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT, 5u);
    CHECK(gfx_ta_ctx_list_cont(CENT(2u)) == 0xEEEEu);
    CHECK(hal_mem_read32(CENT(0u) + GFX_CTX_OFF_LIST_COUNT) == 5u);
    CHECK(st->mmio_count == 0u);
}

/* --- framebuffers y render --- */

#define FBB 0x8C20E000u

static void fb_setup(uint32_t flags, uint32_t mode)
{
    kofxi_stub_reset();
    hal_mem_write32(FBA + GFX_FB_OFF_ADDR, 0x1000u);
    hal_mem_write32(FBB + GFX_FB_OFF_ADDR, 0x2000u);
    hal_mem_write32(GFX_FB_SOF1_OFFSET_ADDR, 0x10u);
    hal_mem_write32(GFX_FB_SOF2_OFFSET_ADDR, 0x20u);
    hal_mem_write32(GFX_VIDEO_FLAGS_ADDR, flags);
    hal_mem_write32(GFX_FB_MODE_ADDR, mode);
}

/* Un solo framebuffer más los desfases. */
static void check_single(uint32_t fb_addr)
{
    KofxiStubState *st = kofxi_stub_state();

    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 1, 0xA05F8050u, fb_addr + 0x10u));
    CHECK(mmio_is(1u, 1, 0xA05F8054u, fb_addr + 0x20u));
}

/* Dos framebuffers, sin escritura. */
static void check_two_read_only(void)
{
    KofxiStubState *st = kofxi_stub_state();

    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 1, 0xA05F8050u, 0x1000u));
    CHECK(mmio_is(1u, 1, 0xA05F8054u, 0x2000u));
}

static void test_fb_set_sof(void)
{
    KofxiStubState *st;
    uint64_t r32;

    /* Modo distinto de 1 y sin las banderas: un solo framebuffer (a, o b si a es 0). */
    fb_setup(0u, 0u);
    CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
    check_single(0x1000u);
    fb_setup(0u, 2u);
    CHECK(gfx_fb_set_sof(0u, FBB) == 0u);
    check_single(0x2000u);
    fb_setup(0u, 0u);
    CHECK(gfx_fb_set_sof(0u, 0u) == 0xEEEEu);
    CHECK(kofxi_stub_state()->mmio_count == 0u);

    /* Modo 1: los dos framebuffers, y las direcciones de escritura también. */
    fb_setup(0u, 1u);
    st = kofxi_stub_state();
    CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
    CHECK(st->mmio_count == 4u);
    CHECK(mmio_is(0u, 1, 0xA05F8060u, 0x1000u) && mmio_is(1u, 1, 0xA05F8064u, 0x2000u));
    CHECK(mmio_is(2u, 1, 0xA05F8050u, 0x1000u) && mmio_is(3u, 1, 0xA05F8054u, 0x2000u));
    fb_setup(1u, 1u);
    CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 4u);
    /* Faltando uno de los dos: 0xEEEE y nada escrito. */
    fb_setup(0u, 1u);
    CHECK(gfx_fb_set_sof(0u, FBB) == 0xEEEEu);
    CHECK(gfx_fb_set_sof(FBA, 0u) == 0xEEEEu);
    CHECK(kofxi_stub_state()->mmio_count == 0u);

    /* Bit 0 puesto con modo != 1: un solo framebuffer. */
    fb_setup(1u, 0u);
    CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
    check_single(0x1000u);

    /* Bit 0 apagado y `& 0x2C == 0x20`: siempre dos framebuffers, y como el
     * modo no es 1 sólo las de lectura. */
    {
        static const uint32_t forced[] = { 0x20u, 0x22u, 0x30u, 0x12u | 0x20u, 0xFFFFFFD2u | 0x20u };
        size_t k;

        for (k = 0u; k < 5u; k++) {
            fb_setup(forced[k] & ~1u, 0u);
            CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
            check_two_read_only();
        }
    }
    /* Otras combinaciones de bits no lo fuerzan (con el modo 0: uno solo). */
    {
        /* Con el bit 0 puesto manda el modo aunque `& 0x2C == 0x20`. */
        static const uint32_t not_forced[] = { 0x00u, 0x2Cu, 0x08u, 0x24u, 0x28u, 0x10u,
                                               0x21u, 0x23u, 0x31u };
        size_t k;

        for (k = 0u; k < 9u; k++) {
            fb_setup(not_forced[k], 0u);
            CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
            check_single(0x1000u);
        }
    }
    /* Forzado con un framebuffer que falta. */
    fb_setup(0x20u, 0u);
    CHECK(gfx_fb_set_sof(0u, FBB) == 0xEEEEu);
    CHECK(gfx_fb_set_sof(FBA, 0u) == 0xEEEEu);

    /* Volumen de lecturas del camino forzado: banderas x2, dos direcciones y
     * el modo una vez. */
    fb_setup(0x20u, 0u);
    st = kofxi_stub_state();
    r32 = st->mem_read32_count;
    CHECK(gfx_fb_set_sof(FBA, FBB) == 0u);
    CHECK(st->mem_read32_count - r32 == 5u);
}

#define RS_CTX    (GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST)
#define RS_SHADOW 0x8C20F000u
#define RS_TARGET 0x8C210000u

static void render_setup(uint32_t cached)
{
    kofxi_stub_reset();
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT, 1u);
    hal_mem_write32(RS_CTX + GFX_CTX_OFF_SHADOW, RS_SHADOW);
    hal_mem_write32(RS_CTX + 0x24u, 0x2424u);
    hal_mem_write32(RS_CTX + 0x20u, 0x2020u);
    hal_mem_write32(RS_SHADOW + 0x24u, 0xAABB1234u);
    hal_mem_write32(RS_SHADOW + 0x28u, 0x28u);
    hal_mem_write32(RS_SHADOW + 0x04u, 0x44u);
    hal_mem_write32(RS_SHADOW + 0x08u, 0x88u);
    hal_mem_write32(RS_SHADOW + 0x0Cu, 0xCCCCCCCFu);
    hal_mem_write32(RS_SHADOW + 0x14u, 0x14u);
    hal_mem_write32(RS_SHADOW + 0x18u, 0x18u);
    hal_mem_write32(RS_TARGET + GFX_FB_OFF_LINESTRIDE, 0x2C2Cu);
    hal_mem_write32(RS_TARGET + GFX_FB_OFF_ADDR, 0x1C1Cu);
    hal_mem_write32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF, cached);
}

/* Las nueve primeras escrituras, comunes a gfx_render_start y gfx_render_start_at. */
static void check_render_block9(size_t r)
{
    CHECK(mmio_is(r, 1, 0xA05F802Cu, 0x2424u));
    CHECK(mmio_is(r + 1u, 1, 0xA05F8020u, 0x2020u));
    CHECK(mmio_is(r + 2u, 1, 0xA05F80F4u, 0xAABB1234u));
    CHECK(mmio_is(r + 3u, 1, 0xA05F8118u, 0x28u));
    CHECK(mmio_is(r + 4u, 1, 0xA05F8048u, 0x44u));
    CHECK(mmio_is(r + 5u, 1, 0xA05F808Cu, 0x88u));
    CHECK(mmio_is(r + 6u, 1, 0xA05F8088u, 0xCCCCCCC0u));
    CHECK(mmio_is(r + 7u, 1, 0xA05F8068u, 0x14u));
    CHECK(mmio_is(r + 8u, 1, 0xA05F806Cu, 0x18u));
}

static void check_render_block(size_t r, int with_w_sof1)
{
    check_render_block9(r);
    CHECK(mmio_is(r + 9u, 1, 0xA05F804Cu, 0x2C2Cu));
    if (with_w_sof1) {
        CHECK(mmio_is(r + 10u, 1, 0xA05F8060u, 0x1C1Cu));
        CHECK(mmio_is(r + 11u, 1, 0xA05F8014u, 1u));
    } else {
        CHECK(mmio_is(r + 10u, 1, 0xA05F8014u, 1u));
    }
}

static void test_render_start(void)
{
    KofxiStubState *st;

    /* Con el campo bajo igual al guardado: sin reset del núcleo. */
    render_setup(0x1234u);
    st = kofxi_stub_state();
    CHECK(gfx_render_start(RS_CTX, RS_TARGET) == 0u);
    CHECK(st->mmio_count == 12u);
    check_render_block(0u, 1);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x1234u);

    /* Distinto: el reset (2 y 0) va delante, y se guarda el nuevo. */
    render_setup(0u);
    st = kofxi_stub_state();
    CHECK(gfx_render_start(RS_CTX, RS_TARGET) == 0u);
    CHECK(st->mmio_count == 14u);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 2u) && mmio_is(1u, 1, 0xA05F8008u, 0u));
    check_render_block(2u, 1);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x1234u);
    /* Sólo cuentan los 16 bits bajos. */
    render_setup(0xFFFF1234u);
    CHECK(gfx_render_start(RS_CTX, RS_TARGET) == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 14u);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x1234u);

    /* Con el modo de framebuffer distinto de 0 no se escribe FB_W_SOF1. */
    render_setup(0x1234u);
    hal_mem_write32(GFX_FB_MODE_ADDR, 1u);
    CHECK(gfx_render_start(RS_CTX, RS_TARGET) == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 11u);
    check_render_block(0u, 0);

    /* Contexto no válido o destino 0: 0xEEEE, sin MMIO y sin tocar el guardado. */
    render_setup(0x77u);
    st = kofxi_stub_state();
    CHECK(gfx_render_start(RS_CTX + 4u, RS_TARGET) == 0xEEEEu);
    CHECK(gfx_render_start(RS_CTX, 0u) == 0xEEEEu);
    CHECK(st->mmio_count == 0u);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x77u);
}

static void test_render_start_at(void)
{
    KofxiStubState *st;

    render_setup(0x1234u);
    st = kofxi_stub_state();
    CHECK(gfx_render_start_at(RS_CTX, 0x00ABCDEFu, 0x7878u) == 0u);
    CHECK(st->mmio_count == 12u);
    check_render_block9(0u);   /* las nueve primeras coinciden con gfx_render_start */
    CHECK(mmio_is(9u, 1, 0xA05F804Cu, 0x1E1Eu));
    CHECK(mmio_is(10u, 1, 0xA05F8060u, 0x01ABCDEFu));
    CHECK(mmio_is(11u, 1, 0xA05F8014u, 1u));

    /* Con el campo bajo distinto, el reset del núcleo va primero. */
    render_setup(0u);
    st = kofxi_stub_state();
    CHECK(gfx_render_start_at(RS_CTX, 0x100u, 0x40u) == 0u);
    CHECK(st->mmio_count == 14u);
    CHECK(mmio_is(0u, 1, 0xA05F8008u, 2u) && mmio_is(1u, 1, 0xA05F8008u, 0u));
    CHECK(mmio_is(11u, 1, 0xA05F804Cu, 0x10u));     /* (0x40 << 4) >> 6 */
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x1234u);

    /* La cuenta se hace en 32 bits sin signo. */
    render_setup(0x1234u);
    CHECK(gfx_render_start_at(RS_CTX, 0xFF000000u, 0x0FFFFFFFu) == 0u);
    CHECK(mmio_is(9u, 1, 0xA05F804Cu, 0x03FFFFFFu));
    CHECK(mmio_is(10u, 1, 0xA05F8060u, 0u));         /* 0xFF000000 + 0x1000000 envuelve */
    render_setup(0x1234u);
    CHECK(gfx_render_start_at(RS_CTX, 0u, 0x10000000u) == 0u);
    CHECK(mmio_is(9u, 1, 0xA05F804Cu, 0u));

    /* Con un modo de framebuffer distinto de 0: 0xEEEE sin tocar nada. */
    render_setup(0x77u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_FB_MODE_ADDR, 1u);
    CHECK(gfx_render_start_at(RS_CTX, 0x100u, 0x40u) == 0xEEEEu);
    CHECK(st->mmio_count == 0u);
    CHECK(hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_RENDER_MODE_CACHE_OFF) == 0x77u);
    hal_mem_write32(GFX_FB_MODE_ADDR, 0u);
    CHECK(gfx_render_start_at(RS_CTX + 4u, 0x100u, 0x40u) == 0xEEEEu);
    CHECK(st->mmio_count == 0u);
}

/* --- copia de memoria y paleta --- */

static void copy_case(uint32_t dst, uint32_t src, uint32_t len, uint64_t r8, uint64_t r16,
                      uint64_t r32, uint64_t w8, uint64_t w16, uint64_t w32)
{
    KofxiStubState *st;
    uint32_t i;

    kofxi_stub_reset();
    st = kofxi_stub_state();
    for (i = 0u; i < 0x40u; i++) {
        kofxi_stub_sdram()[0x00300000u + i] = 0xFFu;
        kofxi_stub_sdram()[0x00301000u + i] = (uint8_t)(i + 1u);
    }
    st->mem_read8_count = st->mem_read16_count = st->mem_read32_count = 0u;
    st->mem_write8_count = st->mem_write16_count = st->mem_write32_count = 0u;
    gfx_mem_copy(dst, src, len);
    for (i = 0u; i < 0x40u; i++) {
        uint32_t addr = 0x8C300000u + i;
        uint8_t v = kofxi_stub_sdram()[0x00300000u + i];
        int inside = addr >= dst && addr < dst + len;

        CHECK(v == (inside ? kofxi_stub_sdram()[(src & 0x00FFFFFFu) + (addr - dst)] : 0xFFu));
    }
    CHECK(st->mem_read8_count == r8 && st->mem_read16_count == r16 && st->mem_read32_count == r32);
    CHECK(st->mem_write8_count == w8 && st->mem_write16_count == w16 && st->mem_write32_count == w32);
    CHECK(st->mmio_count == 0u);   /* SDRAM a SDRAM: nada por MMIO */
}

static void test_mem_copy(void)
{
    KofxiStubState *st;

    /* Origen 0x8C301000: el ancho lo fija la alineación de dst | src | len. */
    copy_case(0x8C300000u, 0x8C301000u, 0x20u, 0u, 0u, 8u, 0u, 0u, 8u);   /* 8 bytes: 2+2 de 32 */
    copy_case(0x8C300008u, 0x8C301008u, 0x10u, 0u, 0u, 4u, 0u, 0u, 4u);
    copy_case(0x8C300004u, 0x8C301000u, 0x10u, 0u, 0u, 4u, 0u, 0u, 4u);   /* dst no alineado a 8 */
    copy_case(0x8C300000u, 0x8C301004u, 0x10u, 0u, 0u, 4u, 0u, 0u, 4u);   /* src no alineado a 8 */
    copy_case(0x8C300000u, 0x8C301000u, 0x0Cu, 0u, 0u, 3u, 0u, 0u, 3u);   /* len no múltiplo de 8 */
    copy_case(0x8C300002u, 0x8C301000u, 0x08u, 0u, 4u, 0u, 0u, 4u, 0u);
    copy_case(0x8C300000u, 0x8C301002u, 0x08u, 0u, 4u, 0u, 0u, 4u, 0u);
    copy_case(0x8C300000u, 0x8C301000u, 0x06u, 0u, 3u, 0u, 0u, 3u, 0u);
    copy_case(0x8C300001u, 0x8C301000u, 0x08u, 8u, 0u, 0u, 8u, 0u, 0u);
    copy_case(0x8C300000u, 0x8C301001u, 0x08u, 8u, 0u, 0u, 8u, 0u, 0u);
    copy_case(0x8C300000u, 0x8C301000u, 0x05u, 5u, 0u, 0u, 5u, 0u, 0u);
    copy_case(0x8C300003u, 0x8C301003u, 0x01u, 1u, 0u, 0u, 1u, 0u, 0u);

    /* Destino en registros del PVR: por hal_mmio, con el mismo ancho. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    {
        uint32_t i;

        for (i = 0u; i < 0x10u; i++) {
            kofxi_stub_sdram()[0x00301000u + i] = (uint8_t)(0x10u + i);
        }
    }
    gfx_mem_copy(0xA05F9000u, 0x8C301000u, 0x10u);
    CHECK(st->mmio_count == 4u);
    CHECK(mmio_is(0u, 1, 0xA05F9000u, 0x13121110u) && mmio_is(1u, 1, 0xA05F9004u, 0x17161514u));
    CHECK(mmio_is(2u, 1, 0xA05F9008u, 0x1B1A1918u) && mmio_is(3u, 1, 0xA05F900Cu, 0x1F1E1D1Cu));
    CHECK(st->mmio[0].width == 32u && st->mmio[3].width == 32u);
    CHECK(st->mem_write32_count == 0u);
    /* Origen en registros: las dos mitades se leen en orden (la baja primero)
     * y después se escriben en la SDRAM. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    kofxi_stub_seed_mmio(0xA05F8140u, 0x11111111u);
    kofxi_stub_seed_mmio(0xA05F8144u, 0x22222222u);
    gfx_mem_copy(0x8C300000u, 0xA05F8140u, 0x08u);
    CHECK(st->mmio_count == 2u);
    CHECK(mmio_is(0u, 0, 0xA05F8140u, 0u) && mmio_is(1u, 0, 0xA05F8144u, 0u));
    CHECK(hal_mem_read32(0x8C300000u) == 0x11111111u && hal_mem_read32(0x8C300004u) == 0x22222222u);
    /* Con el origen a 4 bytes: palabras sueltas. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    gfx_mem_copy(0xA05F9000u, 0x8C301004u, 0x08u);
    CHECK(st->mmio_count == 2u && st->mmio[0].width == 32u);
    /* Impar: bytes y medias palabras por MMIO. */
    kofxi_stub_reset();
    st = kofxi_stub_state();
    gfx_mem_copy(0xA05F9002u, 0x8C301000u, 0x04u);
    CHECK(st->mmio_count == 2u && st->mmio[0].width == 16u && st->mmio[0].addr == 0xA05F9002u);
    kofxi_stub_reset();
    st = kofxi_stub_state();
    gfx_mem_copy(0xA05F9001u, 0x8C301000u, 0x03u);
    CHECK(st->mmio_count == 3u && st->mmio[0].width == 8u && st->mmio[2].addr == 0xA05F9003u);
}

#define PAL(i) (GFX_PALETTE_TABLE_ADDR + (i) * 4u)

static void palette_setup(uint32_t flags)
{
    uint32_t i;

    kofxi_stub_reset();
    for (i = 0u; i < 0x400u; i++) {
        hal_mem_write32(PAL(i), 0xA0000000u + i);
    }
    hal_mem_write32(GFX_PALETTE_CTRL_VALUE_ADDR, 0xC7u);
    hal_mem_write32(GFX_PALETTE_FLAGS_ADDR, flags);
    kofxi_stub_state()->mem_write32_count = 0u;
}

static void test_palette_flush(void)
{
    KofxiStubState *st;
    uint32_t i;
    size_t e;

    /* Sin banderas: nada por MMIO, y las banderas quedan a 0. */
    palette_setup(0u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_PALETTE_DIRTY_LO_ADDR, 0x5u);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 0u && hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR) == 0x5u);
    palette_setup(0x18u);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 0u && hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) == 0u);

    /* Bit 0: sólo PAL_RAM_CTRL. */
    palette_setup(1u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_PALETTE_DIRTY_LO_ADDR, 0x5u);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 1u && mmio_is(0u, 1, 0xA05F8108u, 0xC7u));
    CHECK(hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR) == 0x5u);   /* no se toca */

    /* Bit 1: las 1024 palabras, y con el 2 el bit 4 no cuenta. */
    palette_setup(2u | 4u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_PALETTE_DIRTY_LO_ADDR, 0x5u);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 1024u);
    for (e = 0u; e < 1024u; e++) {
        CHECK(mmio_is(e, 1, 0xA05F9000u + (uint32_t)e * 4u, 0xA0000000u + (uint32_t)e));
    }
    CHECK(hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR) == 0x5u);   /* el bit 4 no corrió */
    palette_setup(3u);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(kofxi_stub_state()->mmio_count == 1025u);
    CHECK(mmio_is(0u, 1, 0xA05F8108u, 0xC7u));

    /* Bit 2: los grupos marcados, cada uno como 16 palabras (8 pares). */
    palette_setup(4u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_PALETTE_DIRTY_LO_ADDR, (1u << 0) | (1u << 5) | (1u << 31));
    hal_mem_write32(GFX_PALETTE_DIRTY_HI_ADDR, (1u << 1) | (1u << 31));
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 5u * 16u);
    {
        static const uint32_t groups[5] = { 0u, 5u, 31u, 0x200u / 16u * 0u + 0x200u + 16u, 0x200u + 16u * 31u };
        size_t g;

        for (g = 0u; g < 5u; g++) {
            uint32_t first = groups[g];   /* índice de la primera entrada del grupo */

            if (g == 0u) first = 0u;
            if (g == 1u) first = 5u * 16u;
            if (g == 2u) first = 31u * 16u;
            for (i = 0u; i < 16u; i++) {
                CHECK(mmio_is(g * 16u + i, 1, 0xA05F9000u + (first + i) * 4u,
                              0xA0000000u + first + i));
            }
        }
    }
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_HI_ADDR) == 0u);
    CHECK(hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) == 0u);

    /* Sólo la mitad alta, y con el bit 0 delante. */
    palette_setup(5u);
    st = kofxi_stub_state();
    hal_mem_write32(GFX_PALETTE_DIRTY_HI_ADDR, 1u << 3);
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 1u + 16u);
    CHECK(mmio_is(0u, 1, 0xA05F8108u, 0xC7u));
    CHECK(mmio_is(1u, 1, 0xA05F9000u + (0x200u + 3u * 16u) * 4u, 0xA0000000u + 0x200u + 3u * 16u));
    CHECK(hal_mem_read32(GFX_PALETTE_DIRTY_HI_ADDR) == 0u);

    /* Máscaras a 0: sin copias, pero se escriben igualmente. */
    palette_setup(4u);
    st = kofxi_stub_state();
    CHECK(gfx_palette_flush() == 0u);
    CHECK(st->mmio_count == 0u);
    CHECK(st->mem_write32_count == 3u);   /* las dos máscaras y las banderas */
}

/* --- empaquetado de parámetros de niebla --- */

#define FP_PARAMS 0x8C212000u

static void fog_pack_setup(uint32_t flags, uint32_t word4)
{
    uint32_t off;

    kofxi_stub_reset();
    hal_mem_write32(FP_PARAMS, flags);
    hal_mem_write32(FP_PARAMS + 4u, word4);
    for (off = 8u; off <= 0x60u; off += 4u) {
        hal_mem_write32(FP_PARAMS + off, 0x1000u + off);
    }
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES, 0xDEADu);
}

/* Compara el buffer con la lista de desplazamientos esperada (la cabecera
 * aparte). */
static void check_fog_pack(uint32_t header, const uint32_t *offsets, size_t n)
{
    size_t i;

    CHECK(hal_mem_read32(GFX_FOG_PACK_ADDR + 8u) == header);
    for (i = 0u; i < n; i++) {
        CHECK(hal_mem_read32(GFX_FOG_PACK_ADDR + 8u + (uint32_t)(i + 1u) * 4u) == 0x1000u + offsets[i]);
    }
    CHECK(hal_mem_read32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES) == (uint32_t)(n + 1u) * 4u);
    /* Nada más allá. */
    CHECK(hal_mem_read32(GFX_FOG_PACK_ADDR + 8u + (uint32_t)(n + 1u) * 4u) == 0u);
}

static void test_fog_params_pack(void)
{
    /* Sin el bit 25: sólo los campos fijos y uno de cada bloque. */
    static const uint32_t none[] = { 0x08, 0x0C, 0x10, 0x14, 0x18, 0x24, 0x2C, 0x30, 0x34,
                                     0x40, 0x48, 0x4C, 0x50, 0x5C };
    /* Bit 25 (flags bit 3), con el 22 (bit 0) y sin el 24 (bit 2). */
    static const uint32_t b25_b22[] = { 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x24, 0x2C, 0x30, 0x34,
                                        0x38, 0x40, 0x48, 0x4C, 0x50, 0x54, 0x5C };
    /* Bit 25 sin el 22 y sin el 24. */
    static const uint32_t b25_only[] = { 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x2C, 0x30,
                                         0x34, 0x38, 0x3C, 0x40, 0x48, 0x4C, 0x50, 0x54, 0x58, 0x5C };
    /* Bit 25 con el 24 y sin el 22. */
    static const uint32_t b25_b24[] = { 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30,
                                        0x34, 0x38, 0x3C, 0x40, 0x44, 0x48, 0x4C, 0x50, 0x54, 0x58, 0x5C, 0x60 };
    /* Bit 25 con el 24 y el 22. */
    static const uint32_t b25_all[] = { 0x08, 0x0C, 0x10, 0x14, 0x18, 0x1C, 0x24, 0x28, 0x2C, 0x30,
                                        0x34, 0x38, 0x40, 0x44, 0x48, 0x4C, 0x50, 0x54, 0x5C, 0x60 };
    KofxiStubState *st;
    uint32_t flags;

    fog_pack_setup(0u, 0u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(0u, none, sizeof none / sizeof none[0]);

    /* Los flags 0-2 sin el bit 3 (bit 25) no añaden campos: sólo el bit 22 y
     * el 24 de la cabecera, que sólo cuentan con el 25. */
    for (flags = 0u; flags < 8u; flags++) {
        fog_pack_setup(flags, 0u);
        CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
        check_fog_pack(flags << 22, none, sizeof none / sizeof none[0]);
    }
    fog_pack_setup(8u | 1u, 0u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(9u << 22, b25_b22, sizeof b25_b22 / sizeof b25_b22[0]);
    fog_pack_setup(8u, 0u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(8u << 22, b25_only, sizeof b25_only / sizeof b25_only[0]);
    fog_pack_setup(8u | 4u, 0u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(12u << 22, b25_b24, sizeof b25_b24 / sizeof b25_b24[0]);
    fog_pack_setup(8u | 4u | 1u, 0u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(13u << 22, b25_all, sizeof b25_all / sizeof b25_all[0]);

    /* La cabecera: (params[4] & 0xFC300000) | ((params[0] & 0xF) << 22); el
     * bit 23 no cambia lo demás y los bits altos de params[0] no cuentan. */
    fog_pack_setup(0xFFFFFFF0u | 2u, 0xFFFFFFFFu);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(0xFC300000u | (2u << 22), none, sizeof none / sizeof none[0]);
    fog_pack_setup(0u, 0x03CFFFFFu);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(0u, none, sizeof none / sizeof none[0]);
    /* Los bits 24-25 de params[4] no están en la máscara: las banderas salen
     * sólo de params[0]. */
    fog_pack_setup(0u, 3u << 24);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(0u, none, sizeof none / sizeof none[0]);
    /* Sí pasan los bits 26-31 y 20-21. */
    fog_pack_setup(8u | 4u | 1u, 0x00300000u);
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    check_fog_pack(0x00300000u | (13u << 22), b25_all, sizeof b25_all / sizeof b25_all[0]);

    /* Escribe palabra a palabra y la longitud, y nada más. */
    fog_pack_setup(0u, 0u);
    st = kofxi_stub_state();
    st->mem_write32_count = 0u;
    CHECK(gfx_fog_params_pack(FP_PARAMS) == 0u);
    CHECK(st->mem_write32_count == 15u + 1u);
}

int main(void)
{
    test_el_slot_sale_del_id_de_fase();
    test_lee_la_tabla_dos_veces_y_nada_mas();
    test_los_handlers_eligen_su_fase_y_devuelven_1();
    test_los_parametros_se_ignoran();
    test_irq_hblank_de_punta_a_punta();
    test_irq_ch2_dma_apaga_chcr2();
    test_irq_otras_fuentes_no_tocan_chcr2();
    test_irq_fuente_baja_no_despacha();
    test_irq_overflow_del_ta();
    test_ta_overflow_elige_callback_por_fuente();
    test_pvr_read_reg();
    test_xfer_sin_descriptor();
    test_xfer_bit_por_fuente();
    test_xfer_barrera();
    test_xfer_arranca_ch2();
    test_xfer_arranca_pvr_dma();
    test_xfer_cierre();
    test_vblank_sin_pendiente();
    test_vblank_diferido();
    test_vblank_mascaras();
    test_eor_sin_pendiente();
    test_eor_completo();
    test_eor_compuertas();
    test_pvr_write_y_reset();
    test_watchdog_cuenta_y_no_salta();
    test_watchdog_salta();
    test_vblank_llama_al_watchdog_primero();
    test_node_find_head();
    test_node_retire();
    test_node_arm_vblank();
    test_scheduler_sin_nodos();
    test_scheduler_despacha_por_estado();
    test_scheduler_condiciones();
    test_submit_sin_slot();
    test_submit_dos_listas();
    test_submit_una_y_ninguna();
    test_desc_alloc_primero();
    test_desc_alloc_anidado();
    test_desc_alloc_anillos();
    test_desc_alloc_fallos();
    test_desc_alloc_indice_e_id();
    test_desc_submit();
    test_desc_setters();
    test_dma_src_translate();
    test_slot_arm_mask();
    test_pvr_read_field();
    test_mem_zero();
    test_mem_copy();
    test_palette_flush();
    test_ctx_valid();
    test_ctx_set_bit3();
    test_ctx_set_pairs();
    test_ctx_set_callback();
    test_ctx_set_mode();
    test_display_update();
    test_render_state_apply();
    test_render_setters();
    test_render_start_at();
    test_fb_set_sof();
    test_render_start();
    test_ta_ctx_list_init();
    test_ta_ctx_list_cont();
    test_fog_params_pack();
    test_fog_table_upload();
    test_fog_flush();
    test_ctx_set_low3();
    test_ctx_set_low16();
    test_slot_alloc_pendiente();
    test_slot_alloc_umbral();
    test_slot_alloc_modo();
    test_vblank_slot_busy();
    test_xfer_start_modos();
    test_schedule_ocupado_y_vacio();
    test_schedule_un_anillo();
    test_schedule_condiciones();
    test_schedule_canal_ocupado();
    test_schedule_anillo_0_o_1();
    test_schedule_anillo_2_relee();
    test_finish_compuertas();
    test_finish_despachado();
    test_finish_no_despachado();
    test_start_prefijo_fog();
    test_start_compuertas();
    test_start_camino_a();
    test_start_camino_b();
    test_ta_list_desc_init();

    if (failures != 0) {
        fprintf(stderr, "%d comprobaciones fallaron\n", failures);
        return 1;
    }
    printf("gfx: todas las comprobaciones pasaron\n");
    return 0;
}
