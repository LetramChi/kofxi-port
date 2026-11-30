/*
 * registry.c — registro de handlers. Ver registry.h y
 * docs/decomp/kofxi/registry.md.
 */
#include "registry.h"

#include "dispatch.h"
#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

static uint32_t registry_head_addr(int16_t id)
{
    /* `exts.w` + `shad -4` + `shll2`: índice con signo, en aritmética de
     * 32 bits sin signo para que un id negativo haga wrap como el SH-4. */
    return REGISTRY_CATEGORY_HEADS_ADDR +
           (uint32_t)(((int32_t)id) >> 4) * 4u;
}

/* `mov.l @rN,r0; or rM,r0; mov.l r0,@rN` sobre una máscara de Holly. */
static void registry_mask_set_bit(uint32_t reg, uint32_t shift)
{
    uint32_t value = hal_mmio_read32(reg);

    hal_mmio_write32(reg, value | (1u << shift));
}

static void registry_fill_entry(uint32_t entry, uint32_t handler,
                                uint32_t user_data, uint32_t priority,
                                int16_t id)
{
    hal_mem_write32(entry + REGISTRY_OFF_HANDLER, handler);
    hal_mem_write32(entry + REGISTRY_OFF_USER_DATA, user_data);
    hal_mem_write8(entry + REGISTRY_OFF_PRIORITY, (uint8_t)priority);
    hal_mem_write8(entry + REGISTRY_OFF_IN_USE, 1u);
    hal_mem_write16(entry + REGISTRY_OFF_ID, (uint16_t)id);
}

/* 0x8C0390FC | registry_register_handler | lifted
 *
 * ABI estándar SH: r4 = id, r5 = handler (dirección guest), r6 = priority,
 * r7 = user_data; resultado en r0. Devuelve el ÍNDICE del slot (1..255) en
 * el pool, o 0 si está lleno. No es un puntero.
 *
 * Detalles que el ASM fija y que el C conserva:
 *
 * - Sección crítica inline: `SR` se lee DOS veces al entrar (una para
 *   guardar IMASK, otra para el read/modify/write que lo pone a 0xF) y una
 *   al salir, igual que en cart_io_set_irq_mask. El IMASK se guarda en la
 *   pila como 16 bits y se restaura con `& 0xF`.
 * - `priority` se toma como el r6 COMPLETO: la búsqueda compara el byte de
 *   la entrada (`extu.b`) contra r6 con `cmp/hs` de 32 bits, y el sentinela
 *   es `cmp/eq #16` también sobre los 32 bits. Sólo se trunca al guardarlo.
 * - Swap de ids 0x900↔0x930, 0x910↔0x940, 0x920↔0x950 antes de todo; el id
 *   que se usa y se guarda es el ya cambiado.
 * - La búsqueda de posición deja `prev` inicializado a la CABEZA, no a 0.
 *   Por eso "lista vacía" se reconoce como `found == 0 && prev == 0`.
 * - Con priority == 0x10 la entrada va SIEMPRE a la cabeza con
 *   `next = found`, aunque la búsqueda se haya detenido más adentro. Los
 *   nodos entre la cabeza y `found` (prioridad < 0x10) quedan fuera de la
 *   lista pero con `in_use = 1`. Es lo que hace el original.
 * - El bit de máscara NO se calcula igual en todos los grupos:
 *     grupo 9: (id>>4)&0xF, +7 si id >= 0x9C0          -> SB_IML6NRM
 *     grupo C: (id>>4)&0xF                              -> SB_IML6ERR
 *     grupo A: ((id & 0xFF) >> 5) + 12                  -> SB_IML4NRM
 *     grupo B: (id & 0xFF) >> 5                         -> SB_IML4EXT
 *   9 y C instalan el trampolín en VBR+0x224; A y B en VBR+0x22C.
 * - En el camino general la cabeza se RELEE para decidir si la nueva
 *   entrada va delante de la cabeza.
 */
int32_t registry_register_handler(int16_t id, uint32_t handler,
                                  uint32_t priority, uint32_t user_data)
{
    uint16_t saved_imask;
    uint32_t found;
    uint32_t prev;
    uint32_t index;
    uint32_t entry;
    int32_t result;

    saved_imask = (uint16_t)((hal_sh4_read_sr() >> 4) & 0xFu);
    hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | 0xF0u);

    switch (id) {
    case 0x900: id = 0x930; break;
    case 0x910: id = 0x940; break;
    case 0x920: id = 0x950; break;
    case 0x930: id = 0x900; break;
    case 0x940: id = 0x910; break;
    case 0x950: id = 0x920; break;
    default: break;
    }

    /* Primer nodo con prioridad >= la pedida, y el anterior a él. */
    found = hal_mem_read32(registry_head_addr(id));
    prev = found;
    while (found != 0u &&
           (uint32_t)hal_mem_read8(found + REGISTRY_OFF_PRIORITY) < priority) {
        prev = found;
        found = hal_mem_read32(found + REGISTRY_OFF_NEXT);
    }

    /* Primer slot libre; el 0 no se usa nunca. */
    for (index = 1u; index < REGISTRY_ENTRY_POOL_COUNT; index++) {
        uint32_t slot = REGISTRY_ENTRY_POOL_ADDR + index * REGISTRY_ENTRY_SIZE;

        if (hal_mem_read8(slot + REGISTRY_OFF_IN_USE) == 0u) {
            break;
        }
    }

    if (index >= REGISTRY_ENTRY_POOL_COUNT) {
        result = 0;
    } else if ((found == 0u && prev == 0u) ||
               priority == REGISTRY_PRIORITY_IRQ) {
        if (priority == REGISTRY_PRIORITY_IRQ) {
            uint32_t bit = (uint32_t)(((int32_t)id) >> 4) & 0xFu;
            uint32_t bit_ab = (uint32_t)(uint8_t)id >> 5;

            switch (((int32_t)id) >> 8) {
            case 0x9:
                if (id >= 0x9C0) {
                    bit += 7u;
                }
                registry_mask_set_bit(SB_IML6NRM, bit);
                hal_mem_write32(hal_sh4_read_vbr() + REGISTRY_VBR_OFF_LEVEL6,
                                REGISTRY_IRQ_TRAMPOLINE_ADDR);
                break;
            case 0xC:
                registry_mask_set_bit(SB_IML6ERR, bit);
                hal_mem_write32(hal_sh4_read_vbr() + REGISTRY_VBR_OFF_LEVEL6,
                                REGISTRY_IRQ_TRAMPOLINE_ADDR);
                break;
            case 0xA:
                registry_mask_set_bit(SB_IML4NRM, bit_ab + 12u);
                hal_mem_write32(hal_sh4_read_vbr() + REGISTRY_VBR_OFF_LEVEL4,
                                REGISTRY_IRQ_TRAMPOLINE_ADDR);
                break;
            case 0xB:
                registry_mask_set_bit(SB_IML4EXT, bit_ab);
                hal_mem_write32(hal_sh4_read_vbr() + REGISTRY_VBR_OFF_LEVEL4,
                                REGISTRY_IRQ_TRAMPOLINE_ADDR);
                break;
            default:
                break;
            }
        }

        /* A la cabeza. Orden de stores del ASM: cabeza, next, y el resto. */
        entry = REGISTRY_ENTRY_POOL_ADDR + index * REGISTRY_ENTRY_SIZE;
        hal_mem_write32(registry_head_addr(id), entry);
        hal_mem_write32(entry + REGISTRY_OFF_NEXT, found);
        registry_fill_entry(entry, handler, user_data, priority, id);
        result = (int32_t)index;
    } else {
        entry = REGISTRY_ENTRY_POOL_ADDR + index * REGISTRY_ENTRY_SIZE;
        if (hal_mem_read32(registry_head_addr(id)) == found) {
            hal_mem_write32(entry + REGISTRY_OFF_NEXT, found);
            hal_mem_write32(registry_head_addr(id), entry);
        } else {
            hal_mem_write32(prev + REGISTRY_OFF_NEXT, entry);
            hal_mem_write32(entry + REGISTRY_OFF_NEXT, found);
        }
        registry_fill_entry(entry, handler, user_data, priority, id);
        result = (int32_t)index;
    }

    hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) |
                     (((uint32_t)saved_imask & 0xFu) << 4));
    return result;
}

/* 0x8C03931C | registry_dispatch_category | lifted
 *
 * ABI estándar SH: r4 = id (16 bits con signo), resultado en r0. Devuelve
 * siempre 0.
 *
 * Recorre la lista enlazada de la categoría del `id` y llama a cada handler
 * con su `p_user_data`. Es el "broadcast" del registro, y el tercer eslabón
 * de la cadena de interrupciones:
 *
 *   irq_dispatch_trampoline -> ESTA -> gfx_irq_handler (y demás handlers)
 *
 * Detalles que el ASM fija y que el C conserva:
 *
 * - `exts.w r4,r14` antes del desplazamiento: el id se extiende con SIGNO
 *   desde 16 bits. Con los ids reales (0x900..0xC30) da igual, pero un id
 *   negativo indexaría hacia atrás, y replicarlo cuesta lo mismo que no
 *   hacerlo.
 * - `shad r3,r14` con r3 = -4 es un desplazamiento aritmético a la derecha
 *   de 4: la categoría es `id >> 4`.
 * - El bucle es `while (entry != NULL)` con el test ANTES de la primera
 *   iteración (el `bra` salta directo al `tst`), así que una categoría vacía
 *   no llama a nadie.
 * - El orden es: leer el handler, leer el user_data, llamar, y sólo después
 *   leer el `next`. Se conserva porque los accesos son observables por la
 *   HAL, y porque un handler que se desregistrara a sí mismo vería un `next`
 *   leído después de correr, no antes.
 */
int32_t registry_dispatch_category(int16_t id)
{
    /* La categoría indexa un array de punteros, de ahí el *4. */
    uint32_t category = (uint32_t)(((int32_t)id) >> 4);
    uint32_t entry = hal_mem_read32(REGISTRY_CATEGORY_HEADS_ADDR + category * 4u);

    while (entry != 0u) {
        uint32_t handler = hal_mem_read32(entry + REGISTRY_OFF_HANDLER);
        uint32_t user_data = hal_mem_read32(entry + REGISTRY_OFF_USER_DATA);

        /*
         * El original hace `jsr @r3` a una dirección guest. En el port eso
         * pasa por la tabla de despacho estática, porque Switch y PS4 no
         * permiten generar código en runtime (ver
         * docs/plans/plan_port_multiplataforma.md).
         */
        kofxi_call_u32(handler, user_data);

        entry = hal_mem_read32(entry + REGISTRY_OFF_NEXT);
    }
    return 0;
}

/* `mov #1,rN; shad rM,rN`: 1 << bit, para los tests de bit de los bucles. */
static uint32_t registry_bit(uint32_t n)
{
    return 1u << n;
}

/* 0x8C039342 | irq_dispatch_trampoline | lifted
 *
 * ABI estándar SH: r4 = código de excepción (INTEVT), resultado en r0,
 * siempre 0. Es lo que registry_register_handler instala en VBR+0x224 y
 * VBR+0x22C: el manejador central de interrupciones del binario.
 *
 * Detalles que el ASM fija y que el C conserva:
 *
 * - `code = (int16)r4 >> 4`, aritmético.
 * - Sube IMASK al nivel de la interrupción (6 o 4) y NO lo restaura: en el
 *   original lo restaura el `rte` que vuelve de la excepción (SSR). En el
 *   port, quien llama al trampolín hace de `rte`; ver hal_host_pump_irqs.
 * - Nivel 6: primero `ISTERR & IML6ERR` (bits 0-7 -> 0xC00 + bit*16) y
 *   después SIEMPRE `ISTNRM & IML6NRM` (bits 0-11 -> 0x900 + bit*16, y bits
 *   19-21 -> 0x900 + (bit-7)*16). Cada par se lee estado-y-luego-máscara, y
 *   un par a cero se salta sin recorrer los bits.
 * - Nivel 4: `(ISTNRM & IML4NRM) >> 12`, bits 0-6 -> 0xA00 + bit*32. SÓLO si
 *   eso da cero mira `ISTEXT & IML4EXT`, bits 0-3 -> 0xB00 + bit*32 (y ese
 *   bucle recorre los 4 bits aunque el par dé cero).
 * - 0x3A y cualquier otro código: no hace nada.
 * - Los bucles de nivel 4 prueban la condición ANTES de la primera vuelta
 *   (`(1 << n) != límite`); los de nivel 6, al final (`n < límite`, sin
 *   signo). Con límites constantes el resultado es el mismo.
 */
int32_t irq_dispatch_trampoline(int16_t exception_code)
{
    int32_t code = ((int32_t)exception_code) >> 4;
    uint32_t pending;
    uint32_t n;

    if (code == REGISTRY_INTEVT_LVL6) {
        hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | 0x60u);

        pending = hal_mmio_read32(SB_ISTERR);
        pending &= hal_mmio_read32(SB_IML6ERR);
        if (pending != 0u) {
            for (n = 0u; n < 8u; n++) {
                if ((pending & registry_bit(n)) != 0u) {
                    registry_dispatch_category((int16_t)(0x0C00u + n * 16u));
                }
            }
        }

        pending = hal_mmio_read32(SB_ISTNRM);
        pending &= hal_mmio_read32(SB_IML6NRM);
        if (pending != 0u) {
            for (n = 0u; n < 12u; n++) {
                if ((pending & registry_bit(n)) != 0u) {
                    registry_dispatch_category((int16_t)(0x0900u + n * 16u));
                }
            }
            for (n = 19u; n < 22u; n++) {
                if ((pending & registry_bit(n)) != 0u) {
                    registry_dispatch_category(
                        (int16_t)(0x0900u + (n - 7u) * 16u));
                }
            }
        }
    } else if (code == REGISTRY_INTEVT_LVL4) {
        hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | 0x40u);

        pending = hal_mmio_read32(SB_ISTNRM);
        pending = (pending & hal_mmio_read32(SB_IML4NRM)) >> 12;
        if (pending != 0u) {
            for (n = 0u; registry_bit(n) != 0x80u; n++) {
                if ((pending & registry_bit(n)) != 0u) {
                    registry_dispatch_category((int16_t)(0x0A00u + n * 32u));
                }
            }
        } else {
            pending = hal_mmio_read32(SB_ISTEXT);
            pending &= hal_mmio_read32(SB_IML4EXT);
            for (n = 0u; registry_bit(n) != 0x10u; n++) {
                if ((pending & registry_bit(n)) != 0u) {
                    registry_dispatch_category((int16_t)(0x0B00u + n * 32u));
                }
            }
        }
    }
    return 0;
}
