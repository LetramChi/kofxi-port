/*
 * test_registry.c — registry_register_handler contra la stub de tests.
 * Ver decomp/kofxi/include/registry.h y docs/decomp/kofxi/registry.md.
 *
 * Lo que estas pruebas fijan, y que un "inserta en una lista ordenada"
 * genérico no distinguiría:
 *
 *  - el swap 0x900↔0x930 (etc.) ANTES de calcular la categoría y de guardar
 *    el id;
 *  - que una prioridad igual entra DELANTE de la existente (`cmp/hs`);
 *  - que la prioridad se compara como r6 de 32 bits, sin truncar;
 *  - el camino de priority == 0x10: bit y registro por grupo (las dos
 *    fórmulas distintas), offset de VBR, y que la entrada va a la cabeza
 *    aunque la búsqueda se haya detenido más adentro;
 *  - la sección crítica: tres lecturas de SR, dos escrituras, IMASK
 *    restaurado;
 *  - pool lleno: devuelve 0 sin escribir nada en la SDRAM.
 */
#include <stdio.h>
#include <stdint.h>

#include "hal_mem.h"
#include "hal_regs.h"
#include "hal_sh4.h"
#include "kofxi_stub.h"
#include "registry.h"

static int failures;
#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; \
} } while (0)

#define VBR_BASE    0x8C00F400u
#define SR_INITIAL  0x40000030u   /* IMASK = 3, más un bit fuera de IMASK */
#define HANDLER     0x8C0FC970u

static uint32_t slot_addr(uint32_t index)
{
    return REGISTRY_ENTRY_POOL_ADDR + index * REGISTRY_ENTRY_SIZE;
}

static uint32_t head_of(uint32_t category)
{
    return hal_mem_read32(REGISTRY_CATEGORY_HEADS_ADDR + category * 4u);
}

static void setup(void)
{
    kofxi_stub_reset();
    hal_sh4_write_sr(SR_INITIAL);
    hal_sh4_write_vbr(VBR_BASE);
    kofxi_stub_state()->sr_write_count = 0u;
}

/* Lista vacía, registro lógico. Fija el swap, el layout de la entrada, el
 * índice devuelto y la sección crítica. */
static void test_lista_vacia_y_swap(void)
{
    KofxiStubState *st;
    uint32_t e = slot_addr(1u);

    setup();
    CHECK(registry_register_handler(0x900, HANDLER, 0x50u, 0xABCD1234u) == 1);

    /* 0x900 queda bajo la categoría 0x93, y la 0x90 intacta. */
    CHECK(head_of(0x93u) == e);
    CHECK(head_of(0x90u) == 0u);
    CHECK(hal_mem_read32(e + REGISTRY_OFF_HANDLER) == HANDLER);
    CHECK(hal_mem_read32(e + REGISTRY_OFF_NEXT) == 0u);
    CHECK(hal_mem_read32(e + REGISTRY_OFF_USER_DATA) == 0xABCD1234u);
    CHECK(hal_mem_read8(e + REGISTRY_OFF_PRIORITY) == 0x50u);
    CHECK(hal_mem_read8(e + REGISTRY_OFF_IN_USE) == 1u);
    CHECK(hal_mem_read16(e + REGISTRY_OFF_ID) == 0x930u);
    /* El slot 0 no se usa nunca. */
    CHECK(hal_mem_read8(slot_addr(0u) + REGISTRY_OFF_IN_USE) == 0u);

    st = kofxi_stub_state();
    CHECK(st->sr_read_count == 3u);
    CHECK(st->sr_write_count == 2u);
    CHECK(st->sr_writes[0] == 0x400000F0u);
    CHECK(st->sr_writes[1] == SR_INITIAL);
    CHECK(st->mmio_count == 0u);
    CHECK(st->vbr_read_count == 0u);

    /* Los seis del swap, en los dos sentidos. */
    {
        static const int16_t from[6] = { 0x900, 0x910, 0x920, 0x930, 0x940, 0x950 };
        static const uint16_t to[6] = { 0x930, 0x940, 0x950, 0x900, 0x910, 0x920 };
        int i;

        for (i = 0; i < 6; i++) {
            setup();
            CHECK(registry_register_handler(from[i], HANDLER, 0x50u, 0u) == 1);
            CHECK(head_of((uint32_t)to[i] >> 4) == e);
            CHECK(hal_mem_read16(e + REGISTRY_OFF_ID) == to[i]);
        }
        /* Y uno fuera del swap no se toca. */
        setup();
        CHECK(registry_register_handler(0x960, HANDLER, 0x50u, 0u) == 1);
        CHECK(head_of(0x96u) == e);
    }
}

/* Orden ascendente por prioridad; una igual entra DELANTE. */
static void test_orden_por_prioridad(void)
{
    static const uint32_t expected[4] = { 2u, 4u, 1u, 3u };
    uint32_t node;
    int i = 0;

    setup();
    CHECK(registry_register_handler(0xA00, HANDLER, 0x50u, 1u) == 1);
    CHECK(registry_register_handler(0xA00, HANDLER, 0x30u, 2u) == 2);
    CHECK(registry_register_handler(0xA00, HANDLER, 0x70u, 3u) == 3);
    CHECK(registry_register_handler(0xA00, HANDLER, 0x50u, 4u) == 4);

    for (node = head_of(0xA0u); node != 0u && i < 5;
         node = hal_mem_read32(node + REGISTRY_OFF_NEXT), i++) {
        CHECK(i < 4 && node == slot_addr(expected[i]));
    }
    CHECK(i == 4);
}

/* En el camino general la cabeza se RELEE (`mov.l @(r0,r8),r3` en
 * 0x8C0392B6) en vez de reutilizar lo que dejó la búsqueda. El resultado es
 * el mismo, pero la lectura es observable: dos read32 en total, no uno. */
static void test_camino_general_relee_la_cabeza(void)
{
    KofxiStubState *st;
    uint64_t r32;

    setup();
    CHECK(registry_register_handler(0xA00, HANDLER, 0x50u, 0u) == 1);
    st = kofxi_stub_state();
    r32 = st->mem_read32_count;
    CHECK(registry_register_handler(0xA00, HANDLER, 0x30u, 0u) == 2);
    CHECK(st->mem_read32_count - r32 == 2u);
    CHECK(head_of(0xA0u) == slot_addr(2u));
}

/* r6 se compara entero: 0x150 no es "0x50", va detrás de un nodo 0x60. */
static void test_prioridad_sin_truncar(void)
{
    setup();
    CHECK(registry_register_handler(0xA00, HANDLER, 0x60u, 0u) == 1);
    CHECK(registry_register_handler(0xA00, HANDLER, 0x150u, 0u) == 2);
    CHECK(head_of(0xA0u) == slot_addr(1u));
    CHECK(hal_mem_read32(slot_addr(1u) + REGISTRY_OFF_NEXT) == slot_addr(2u));
    CHECK(hal_mem_read8(slot_addr(2u) + REGISTRY_OFF_PRIORITY) == 0x50u);
}

/* Primer slot libre, saltando ocupados; y pool lleno. */
static void test_slots(void)
{
    KofxiStubState *st;
    uint64_t w8, w16, w32;
    uint32_t i;

    setup();
    hal_mem_write8(slot_addr(1u) + REGISTRY_OFF_IN_USE, 1u);
    hal_mem_write8(slot_addr(3u) + REGISTRY_OFF_IN_USE, 1u);
    CHECK(registry_register_handler(0xA00, HANDLER, 0x50u, 0u) == 2);

    setup();
    for (i = 1u; i < REGISTRY_ENTRY_POOL_COUNT; i++) {
        hal_mem_write8(slot_addr(i) + REGISTRY_OFF_IN_USE, 1u);
    }
    st = kofxi_stub_state();
    w8 = st->mem_write8_count;
    w16 = st->mem_write16_count;
    w32 = st->mem_write32_count;
    CHECK(registry_register_handler(0x900, HANDLER, 0x10u, 0u) == 0);
    CHECK(st->mem_write8_count == w8);
    CHECK(st->mem_write16_count == w16);
    CHECK(st->mem_write32_count == w32);
    CHECK(st->mmio_count == 0u);
    CHECK(head_of(0x93u) == 0u);
    CHECK(st->sr_write_count == 2u);
    CHECK(st->sr_writes[1] == SR_INITIAL);
}

/* priority == 0x10: registro y bit por grupo, y el offset de VBR. */
static void check_irq(int16_t id, uint32_t reg, uint32_t bit, uint32_t vbr_off)
{
    KofxiStubState *st;
    uint32_t other = vbr_off == REGISTRY_VBR_OFF_LEVEL6 ?
                     REGISTRY_VBR_OFF_LEVEL4 : REGISTRY_VBR_OFF_LEVEL6;

    setup();
    kofxi_stub_seed_mmio(reg, 0x80000000u);   /* el OR conserva lo previo */
    CHECK(registry_register_handler(id, HANDLER, 0x10u, 0x1Du) == 1);

    st = kofxi_stub_state();
    CHECK(st->mmio_count == 2u);
    CHECK(st->mmio[0].is_write == 0u && st->mmio[0].addr == reg);
    CHECK(st->mmio[1].is_write == 1u && st->mmio[1].addr == reg);
    CHECK(st->mmio[1].value == (0x80000000u | (1u << bit)));
    /* La máscara se escribe antes que cualquier cosa en la SDRAM. */
    CHECK(st->mmio[1].mem_writes_before == 0u);
    CHECK(st->vbr_read_count == 1u);
    CHECK(hal_mem_read32(VBR_BASE + vbr_off) == REGISTRY_IRQ_TRAMPOLINE_ADDR);
    CHECK(hal_mem_read32(VBR_BASE + other) == 0u);
}

static void test_irq_por_grupo(void)
{
    /* Grupo 9: (id>>4)&0xF, +7 desde 0x9C0. 0x900 pasa por el swap. */
    check_irq(0x900, SB_IML6NRM, 3u, REGISTRY_VBR_OFF_LEVEL6);
    check_irq(0x9B0, SB_IML6NRM, 11u, REGISTRY_VBR_OFF_LEVEL6);
    check_irq(0x9C0, SB_IML6NRM, 19u, REGISTRY_VBR_OFF_LEVEL6);
    check_irq(0x9E0, SB_IML6NRM, 21u, REGISTRY_VBR_OFF_LEVEL6);
    /* Grupo C: (id>>4)&0xF. */
    check_irq(0xC20, SB_IML6ERR, 2u, REGISTRY_VBR_OFF_LEVEL6);
    /* Grupos A y B: (id & 0xFF) >> 5, con +12 en el A. */
    check_irq(0xA40, SB_IML4NRM, 14u, REGISTRY_VBR_OFF_LEVEL4);
    check_irq(0xAE0, SB_IML4NRM, 19u, REGISTRY_VBR_OFF_LEVEL4);
    check_irq(0xB60, SB_IML4EXT, 3u, REGISTRY_VBR_OFF_LEVEL4);
    check_irq(0xB10, SB_IML4EXT, 0u, REGISTRY_VBR_OFF_LEVEL4);

    /* Otro grupo: sin máscara ni VBR, pero sí encola. */
    setup();
    CHECK(registry_register_handler(0xD00, HANDLER, 0x10u, 0u) == 1);
    CHECK(kofxi_stub_state()->mmio_count == 0u);
    CHECK(kofxi_stub_state()->vbr_read_count == 0u);
    CHECK(head_of(0xD0u) == slot_addr(1u));
}

/* Con 0x10 la entrada va SIEMPRE a la cabeza, con next = el nodo donde se
 * detuvo la búsqueda. El nodo de prioridad menor queda fuera de la lista. */
static void test_irq_va_a_la_cabeza(void)
{
    setup();
    CHECK(registry_register_handler(0xD00, HANDLER, 0x05u, 0u) == 1);
    CHECK(registry_register_handler(0xD00, HANDLER, 0x20u, 0u) == 2);
    CHECK(hal_mem_read32(slot_addr(1u) + REGISTRY_OFF_NEXT) == slot_addr(2u));

    CHECK(registry_register_handler(0xD00, HANDLER, 0x10u, 0u) == 3);
    CHECK(head_of(0xD0u) == slot_addr(3u));
    CHECK(hal_mem_read32(slot_addr(3u) + REGISTRY_OFF_NEXT) == slot_addr(2u));
    /* El 0x05 sigue ocupado, pero ya nadie apunta a él. */
    CHECK(hal_mem_read8(slot_addr(1u) + REGISTRY_OFF_IN_USE) == 1u);
}

/* --- irq_dispatch_trampoline --- */

#define LIBC_RNG_STATE_ADDR 0x8C1327ECu   /* donde libc_srand deja su arg */

/* Una entrada con libc_srand en `category`, con user_data = la categoría:
 * el valor que quede en el estado del RNG dice qué categoría se despachó. */
static void plant_category(uint32_t category, uint32_t slot)
{
    uint32_t e = slot_addr(slot);

    hal_mem_write32(e + REGISTRY_OFF_HANDLER, HANDLER);
    hal_mem_write32(e + REGISTRY_OFF_NEXT, 0u);
    hal_mem_write32(e + REGISTRY_OFF_USER_DATA, category << 4);
    hal_mem_write32(REGISTRY_CATEGORY_HEADS_ADDR + category * 4u, e);
}

static uint32_t last_dispatched(void)
{
    return hal_mem_read32(LIBC_RNG_STATE_ADDR);
}

/* Un solo bit pendiente y sin enmascarar, despacha su categoría. */
static void check_one(int16_t intevt, uint32_t st_reg, uint32_t ml_reg,
                      uint32_t bit, uint32_t expected)
{
    setup();
    plant_category(expected >> 4, 1u);
    kofxi_stub_seed_mmio(st_reg, 1u << bit);
    kofxi_stub_seed_mmio(ml_reg, 1u << bit);
    CHECK(irq_dispatch_trampoline(intevt) == 0);
    CHECK(last_dispatched() == expected);
}

/* Un bit que la fórmula no cubre no despacha nada. */
static void check_none(int16_t intevt, uint32_t st_reg, uint32_t ml_reg,
                       uint32_t bit)
{
    uint32_t cat;

    setup();
    for (cat = 0x90u; cat < 0xC8u; cat++) {
        plant_category(cat, 1u + (cat - 0x90u));
    }
    kofxi_stub_seed_mmio(st_reg, 1u << bit);
    kofxi_stub_seed_mmio(ml_reg, 1u << bit);
    CHECK(irq_dispatch_trampoline(intevt) == 0);
    CHECK(last_dispatched() == 0u);
}

static void test_trampolin_mapeo_de_bits(void)
{
    /* Nivel 6, NRM: bits 0-11 de 16 en 16, 19-21 con -7. */
    check_one(0x320, SB_ISTNRM, SB_IML6NRM, 0u, 0x900u);
    check_one(0x320, SB_ISTNRM, SB_IML6NRM, 3u, 0x930u);
    check_one(0x320, SB_ISTNRM, SB_IML6NRM, 11u, 0x9B0u);
    check_one(0x320, SB_ISTNRM, SB_IML6NRM, 19u, 0x9C0u);
    check_one(0x320, SB_ISTNRM, SB_IML6NRM, 21u, 0x9E0u);
    check_none(0x320, SB_ISTNRM, SB_IML6NRM, 12u);
    check_none(0x320, SB_ISTNRM, SB_IML6NRM, 18u);
    check_none(0x320, SB_ISTNRM, SB_IML6NRM, 22u);
    /* Nivel 6, ERR: bits 0-7. */
    check_one(0x320, SB_ISTERR, SB_IML6ERR, 0u, 0xC00u);
    check_one(0x320, SB_ISTERR, SB_IML6ERR, 7u, 0xC70u);
    check_none(0x320, SB_ISTERR, SB_IML6ERR, 8u);
    /* Nivel 4, NRM: bits 12-18 de 32 en 32. */
    check_one(0x360, SB_ISTNRM, SB_IML4NRM, 12u, 0xA00u);
    check_one(0x360, SB_ISTNRM, SB_IML4NRM, 14u, 0xA40u);
    check_one(0x360, SB_ISTNRM, SB_IML4NRM, 18u, 0xAC0u);
    check_none(0x360, SB_ISTNRM, SB_IML4NRM, 11u);
    check_none(0x360, SB_ISTNRM, SB_IML4NRM, 19u);
    /* Nivel 4, EXT: bits 0-3 de 32 en 32. */
    check_one(0x360, SB_ISTEXT, SB_IML4EXT, 0u, 0xB00u);
    check_one(0x360, SB_ISTEXT, SB_IML4EXT, 3u, 0xB60u);
    check_none(0x360, SB_ISTEXT, SB_IML4EXT, 4u);
    /* El código se toma con `>> 4`: los 4 bits bajos no cuentan. */
    check_one(0x32F, SB_ISTNRM, SB_IML6NRM, 3u, 0x930u);
}

/* La máscara filtra: pendiente sin habilitar no despacha. */
static void test_trampolin_respeta_la_mascara(void)
{
    setup();
    plant_category(0x93u, 1u);
    kofxi_stub_seed_mmio(SB_ISTNRM, 1u << 3);
    kofxi_stub_seed_mmio(SB_IML6NRM, 1u << 4);
    CHECK(irq_dispatch_trampoline(0x320) == 0);
    CHECK(last_dispatched() == 0u);
}

/* Nivel 6: ERR antes que NRM, y dentro de cada uno de bit bajo a alto; el
 * último despachado es el NRM más alto. Orden de lecturas y SR. */
static void test_trampolin_nivel6_orden(void)
{
    KofxiStubState *st;

    setup();
    plant_category(0xC10u >> 4, 1u);
    plant_category(0x900u >> 4, 2u);
    plant_category(0x950u >> 4, 3u);
    kofxi_stub_seed_mmio(SB_ISTERR, 0x2u);
    kofxi_stub_seed_mmio(SB_IML6ERR, 0xFFu);
    kofxi_stub_seed_mmio(SB_ISTNRM, 0x21u);
    kofxi_stub_seed_mmio(SB_IML6NRM, 0xFFFFFFFFu);
    CHECK(irq_dispatch_trampoline(0x320) == 0);
    CHECK(last_dispatched() == 0x950u);

    st = kofxi_stub_state();
    CHECK(st->mmio_count == 4u);
    CHECK(st->mmio[0].addr == SB_ISTERR && st->mmio[1].addr == SB_IML6ERR);
    CHECK(st->mmio[2].addr == SB_ISTNRM && st->mmio[3].addr == SB_IML6NRM);
    /* IMASK = 6, y no se restaura: lo hace el `rte`. */
    CHECK(st->sr_write_count == 1u);
    CHECK(st->sr_writes[0] == ((SR_INITIAL & 0xFFFFFF0Fu) | 0x60u));

    /* Solo ERR pendiente: NRM se lee igual. */
    setup();
    plant_category(0xC10u >> 4, 1u);
    kofxi_stub_seed_mmio(SB_ISTERR, 0x2u);
    kofxi_stub_seed_mmio(SB_IML6ERR, 0x2u);
    CHECK(irq_dispatch_trampoline(0x320) == 0);
    CHECK(last_dispatched() == 0xC10u);
    CHECK(kofxi_stub_state()->mmio_count == 4u);
}

/* Nivel 4: EXT sólo se mira si la parte NRM dio cero. */
static void test_trampolin_nivel4_ext_solo_si_nrm_vacio(void)
{
    KofxiStubState *st;

    setup();
    plant_category(0xA00u >> 4, 1u);
    plant_category(0xB00u >> 4, 2u);
    kofxi_stub_seed_mmio(SB_ISTNRM, 1u << 12);
    kofxi_stub_seed_mmio(SB_IML4NRM, 1u << 12);
    kofxi_stub_seed_mmio(SB_ISTEXT, 1u);
    kofxi_stub_seed_mmio(SB_IML4EXT, 1u);
    CHECK(irq_dispatch_trampoline(0x360) == 0);
    CHECK(last_dispatched() == 0xA00u);

    st = kofxi_stub_state();
    CHECK(st->mmio_count == 2u);
    CHECK(st->mmio[0].addr == SB_ISTNRM && st->mmio[1].addr == SB_IML4NRM);
    CHECK(st->sr_write_count == 1u);
    CHECK(st->sr_writes[0] == ((SR_INITIAL & 0xFFFFFF0Fu) | 0x40u));

    /* NRM pendiente por debajo del bit 12 cuenta como vacío. */
    setup();
    plant_category(0xB00u >> 4, 1u);
    kofxi_stub_seed_mmio(SB_ISTNRM, 1u << 3);
    kofxi_stub_seed_mmio(SB_IML4NRM, 1u << 3);
    kofxi_stub_seed_mmio(SB_ISTEXT, 1u);
    kofxi_stub_seed_mmio(SB_IML4EXT, 1u);
    CHECK(irq_dispatch_trampoline(0x360) == 0);
    CHECK(last_dispatched() == 0xB00u);
    st = kofxi_stub_state();
    CHECK(st->mmio_count == 4u);
    CHECK(st->mmio[2].addr == SB_ISTEXT && st->mmio[3].addr == SB_IML4EXT);
}

/* 0x3A0 y códigos desconocidos: nada de nada. */
static void test_trampolin_otros_codigos(void)
{
    static const int16_t codes[3] = { 0x3A0, 0x340, 0x100 };
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        CHECK(irq_dispatch_trampoline(codes[i]) == 0);
        CHECK(kofxi_stub_state()->mmio_count == 0u);
        CHECK(kofxi_stub_state()->sr_write_count == 0u);
        CHECK(kofxi_stub_state()->sr_read_count == 0u);
    }
}

int main(void)
{
    test_lista_vacia_y_swap();
    test_orden_por_prioridad();
    test_camino_general_relee_la_cabeza();
    test_prioridad_sin_truncar();
    test_slots();
    test_irq_por_grupo();
    test_irq_va_a_la_cabeza();
    test_trampolin_mapeo_de_bits();
    test_trampolin_respeta_la_mascara();
    test_trampolin_nivel6_orden();
    test_trampolin_nivel4_ext_solo_si_nrm_vacio();
    test_trampolin_otros_codigos();

    if (failures != 0) {
        fprintf(stderr, "registry: %d comprobaciones fallaron\n", failures);
        return 1;
    }
    printf("registry: todas las comprobaciones pasaron\n");
    return 0;
}
