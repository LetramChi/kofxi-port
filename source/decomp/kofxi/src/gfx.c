/*
 * gfx.c — driver de gráficos. Ver gfx.h y docs/decomp/kofxi/gfx.md.
 */
#include "gfx.h"

#include "dispatch.h"
#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"
#include "libc.h"

/* 0x8C042AA0 | gfx_irq_handler | lifted
 *
 * ABI estándar SH: r4 = source_id (el `p_user_data` con el que se registró,
 * 0x11..0x1E en el juego). Lo llama registry_dispatch_category para las 14
 * categorías de IRQ gráficas. El original devuelve 0 en r0, pero su único
 * caller lo descarta, así que aquí es `void` y entra en la familia
 * void(uint32_t) de la tabla de despacho.
 *
 * Detalles que el ASM fija y que el C conserva:
 *
 * - `+0x04` del estado se guarda, se pone a 15 (en el delay slot del `bf/s`,
 *   así que pasa SIEMPRE, incluso con source_id <= 15), luego a source_id, y
 *   al final se restaura. Es un marcador de "fuente en curso" que anida.
 * - Comparaciones sin signo: `cmp/hi 15` y `cmp/hs 32`.
 * - source_id >= 32 no vuelve nunca: `bra .` en 0x8C042B00. Se mapea a
 *   hal_sh4_halt(). La restauración de `+0x04` no ocurre.
 * - Con source_id == 0x12 (ch2-DMA) apaga DE/TE de CHCR2 ANTES del ACK.
 * - El ACK lee primero los bits (+4) y después el registro (+0), y escribe
 *   `*reg = bits`. El registro sale de una tabla estática de la imagen; son
 *   todos SB_ISTNRM o SB_ISTERR, por eso va por hal_mmio.
 * - `g_gfx_irq_last_source` se escribe antes de leer la entrada del
 *   callback, y es su DIRECCIÓN lo que recibe el callback en r4. De la
 *   entrada se lee `arg` (+8) antes que `pfn` (+0).
 */
void gfx_irq_handler(uint32_t source_id)
{
    uint32_t state = GFX_IRQ_STATE_ADDR;
    uint32_t saved = hal_mem_read32(state + GFX_IRQ_OFF_CURRENT);

    hal_mem_write32(state + GFX_IRQ_OFF_CURRENT, 15u);
    if (source_id > 15u) {
        uint32_t ack;
        uint32_t bits;
        uint32_t cb;
        uint32_t arg;

        if (source_id >= 32u) {
            hal_sh4_halt();
        }

        ack = GFX_IRQ_ACK_TABLE_ADDR + (source_id - 16u) * 8u;
        hal_mem_write32(state + GFX_IRQ_OFF_CURRENT, source_id);
        if (source_id == 0x12u) {
            hal_mmio_write32(SH4_DMAC_CHCR2,
                             hal_mmio_read32(SH4_DMAC_CHCR2) & ~3u);
        }
        bits = hal_mem_read32(ack + 4u);
        hal_mmio_write32(hal_mem_read32(ack), bits);

        cb = state + GFX_IRQ_OFF_CALLBACKS + source_id * GFX_IRQ_CALLBACK_SIZE;
        hal_mem_write32(GFX_IRQ_LAST_SOURCE_ADDR, source_id);
        arg = hal_mem_read32(cb + GFX_IRQ_CB_OFF_ARG);
        kofxi_call_u32_u32(hal_mem_read32(cb + GFX_IRQ_CB_OFF_PFN),
                           GFX_IRQ_LAST_SOURCE_ADDR, arg);
    }
    hal_mem_write32(state + GFX_IRQ_OFF_CURRENT, saved);
}

/* 0x8C043CA0 | gfx_frame_phase_dispatch | lifted
 *
 * ABI estándar SH: r4 = id de fase, resultado en r0. Devuelve siempre 0.
 *
 * ASM (0x8C043CA0, 34 bytes):
 *
 *   sts.l PR,@-r15          ; prólogo
 *   add   #-0x8,r15         ; 8 bytes de locales
 *   mov   r4,r2
 *   mov.l 0x8c043ce0,r3     ; r3 = *0x8C043CE0 = 0x8C148E74 (la tabla)
 *   shll2 r2 ; shll r2      ; r2 = phase_id * 8
 *   mov.l r4,@r15           ; spill muerto
 *   add   r3,r2             ; r2 = &tabla[phase_id]
 *   mov   r2,r4
 *   mov.l r2,@(0x4,r15)     ; spill muerto
 *   mov.l @r2,r1            ; r1 = entrada.pfn
 *   jsr   @r1
 *   _mov.l @(0x4,r4),r4     ; delay slot: r4 = entrada.arg
 *   ...
 *   rts
 *   _mov  #0x0,r0           ; devuelve 0, NO lo que devolvió el callback
 *
 * Tres cosas que el ASM fija y que este C conserva:
 *
 * - **El callback recibe UN solo argumento.** Sólo se carga r4 (el delay slot
 *   lo pisa con `entrada.arg`); r5 y r6 quedan con lo que hubiera. El
 *   decompilado de Ghidra muestra tres argumentos, pero eso es una suposición
 *   suya, no lo que hace el código: por eso aquí es la familia
 *   `void(uint32_t)` de la tabla de despacho.
 * - **Se lee `pfn` ANTES que `arg`.** Observable por la HAL.
 * - **No hay comprobación de rango ni de NULL.** Un `phase_id` fuera de la
 *   tabla lee basura y salta a ella. Se conserva: es el comportamiento del
 *   original, y con los ids reales (0,1,2,4) cae dentro de las 6 entradas
 *   pobladas. Los dos spills a la pila son código muerto del compilador
 *   original y no se replican.
 *
 * El `int32_t` del id no es cosmético: el ASM desplaza sin extender a sin
 * signo, así que un id negativo indexaría hacia atrás desde la tabla.
 */
int32_t gfx_frame_phase_dispatch(int32_t phase_id)
{
    uint32_t entry = GFX_FRAME_PHASE_TABLE_ADDR +
                     (uint32_t)(phase_id * (int32_t)GFX_FRAME_PHASE_ENTRY_SIZE);
    uint32_t pfn = hal_mem_read32(entry + GFX_FRAME_PHASE_OFF_PFN);
    uint32_t arg = hal_mem_read32(entry + GFX_FRAME_PHASE_OFF_ARG);

    /*
     * El original hace `jsr @r1` a una dirección guest. En el port eso pasa
     * por la tabla de despacho estática, porque Switch y PS4 no permiten
     * generar código en runtime (ver docs/plans/plan_port_multiplataforma.md).
     */
    kofxi_call_u32(pfn, arg);
    return 0;
}

/* 0x8C026FE0 | gfx_hblank_in_handler | lifted
 *
 * Callback de la fuente 0x1E (H Blank-in). 14 bytes, Ghidra no tenía límites
 * de función aquí: se creó a mano.
 *
 *   sts.l PR,@-r15
 *   mov.l 0x8c027040,r3     ; r3 = 0x8C043CA0 = gfx_frame_phase_dispatch
 *   jsr   @r3
 *   _mov  #2,r4             ; delay slot: fase 2
 *   lds.l @r15+,PR
 *   rts
 *   _mov  #1,r0             ; devuelve 1
 *
 * **Devuelve 1, no lo que devolvió `gfx_frame_phase_dispatch`** (que es 0).
 * El valor se calcula en el delay slot del `rts`, después de la llamada, así
 * que pisa r0. Una versión previa de gfx.md lo documentaba como
 * `return gfx_frame_phase_dispatch(2);`, que da 0: está corregido.
 *
 * El destino del `jsr` es una constante del pool (0x8C027040 contiene
 * 0x8C043CA0), no un puntero variable, así que en C es una llamada directa y
 * no pasa por la tabla de despacho.
 */
int32_t gfx_hblank_in_handler(uint32_t p_source_id, uint32_t p_arg)
{
    (void)p_source_id;
    (void)p_arg;

    gfx_frame_phase_dispatch(GFX_PHASE_HBLANK_IN);
    return 1;
}

/* 0x8C026FEE | gfx_hazard_strip_handler | lifted
 *
 * Callback de la fuente 0x1A (ERR Hazard Strip Buffer). Idéntica a
 * `gfx_hblank_in_handler` salvo el id de fase: 4 en vez de 2. Mismo pool,
 * mismo `mov #1,r0` en el delay slot del `rts`.
 *
 * La fase 4 está dentro de la tabla (6 entradas pobladas) y apunta a
 * 0x8C0429E0, el destino por defecto compartido: no hay acceso fuera de
 * rango, pese a que la tabla parezca de 4 entradas mirando sólo la imagen
 * estática. Ver gfx.md § La tabla de fases.
 */
int32_t gfx_hazard_strip_handler(uint32_t p_source_id, uint32_t p_arg)
{
    (void)p_source_id;
    (void)p_arg;

    gfx_frame_phase_dispatch(GFX_PHASE_HAZARD_STRIP);
    return 1;
}

/* 0x8C052F88 | gfx_ta_overflow_handler | lifted
 *
 * Callback de las fuentes 0x1B (TA Object List Pointer Overflow) y 0x1C
 * (TA ISP/TSP Parameter Overflow). `p_source_id` es la dirección de
 * `g_gfx_irq_last_source`; `p_arg` se ignora. Devuelve 1 siempre.
 *
 * - El descriptor del TA (`+0x1C`) se lee SIEMPRE, en el delay slot del
 *   `bt/s`, aunque la fuente no sea ninguna de las dos.
 * - El callback de cada error es opcional (test de NULL) y recibe el
 *   descriptor como único argumento.
 */
int32_t gfx_ta_overflow_handler(uint32_t p_source_id, uint32_t p_arg)
{
    uint32_t source = hal_mem_read32(p_source_id);
    uint32_t descriptor = hal_mem_read32(GFX_TA_STATE_ADDR +
                                         GFX_TA_OFF_TA_DESCRIPTOR);
    uint32_t pfn;

    (void)p_arg;

    if (source == 0x1Bu) {
        pfn = hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_OBJ_OVF);
        if (pfn != 0u) {
            kofxi_call_u32(pfn, descriptor);
        }
    } else if (source == 0x1Cu) {
        pfn = hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PFN_PARAM_OVF);
        if (pfn != 0u) {
            kofxi_call_u32(pfn, descriptor);
        }
    }
    return 1;
}

/* 0x8C04070A | gfx_pvr_read_reg | lifted
 *
 * `return *(0xA05F8000 + offset)`: lee un registro del PVR por offset. Hoja
 * de tres instrucciones con 14 call sites en el driver de gráficos, todos
 * indirectos (por pool).
 */
uint32_t gfx_pvr_read_reg(uint32_t offset)
{
    return hal_mmio_read32(GFX_PVR_REG_BASE + offset);
}

/* Anillo `ring` de GfxTaState (0, 1 o 2): baja los pendientes, avanza la
 * cabeza módulo 32 (con relectura) y limpia el "activo". Los tres casos del
 * ASM son el mismo código con offsets distintos: +6 en los u16, +4 en el
 * activo. */
static void gfx_ta_ring_retire(uint32_t ring, uint32_t zero)
{
    uint32_t pending = GFX_TA_STATE_ADDR + GFX_TA_OFF_PENDING_0 + ring * 6u;
    uint32_t head = GFX_TA_STATE_ADDR + GFX_TA_OFF_HEAD_0 + ring * 6u;

    hal_mem_write16(pending, (uint16_t)(hal_mem_read16(pending) - 1u));
    hal_mem_write16(head, (uint16_t)(hal_mem_read16(head) + 1u));
    hal_mem_write16(head, (uint16_t)(hal_mem_read16(head) & 31u));
    hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_ACTIVE_0 + ring * 4u, zero);
}

/* Arranque por el canal 2 del DMAC hacia el FIFO del TA. Mismo orden que el
 * camino inline de gfx_list_transfer_complete. La lectura de CHCR2 se
 * descarta, pero ocurre. */
static void gfx_xfer_start_ch2(uint32_t desc)
{
    (void)hal_mmio_read32(SH4_DMAC_CHCR2);
    hal_mmio_write32(SH4_DMAC_CHCR2, 0u);
    hal_mmio_write32(SH4_DMAC_SAR2, hal_mem_read32(desc + GFX_XFER_OFF_SRC));
    hal_mmio_write32(SH4_DMAC_DMATCR2,
                     hal_mem_read32(desc + GFX_XFER_OFF_LENGTH) >> 5);
    hal_mmio_write32(SH4_DMAC_CHCR2, 0x12C1u);
    hal_mmio_write32(SH4_DMAOR, 0x8201u);
    hal_mmio_write32(SB_C2DSTAT, hal_mem_read32(desc + GFX_XFER_OFF_DST));
    hal_mmio_write32(SB_C2DLEN, hal_mem_read32(desc + GFX_XFER_OFF_LENGTH));
    hal_mmio_write32(SB_C2DST, 1u);
}

/* Arranque por PVR-DMA; `dir_off` es el campo del descriptor que va a PDDIR
 * (+0x3C en el modo 4, +0x30 en los modos 5-7). */
static void gfx_xfer_start_pvr(uint32_t desc, uint32_t dir_off)
{
    hal_mmio_write32(SB_PDAPRO, 0x6702007Fu);
    hal_mmio_write32(SB_PDSTAP, hal_mem_read32(desc + GFX_XFER_OFF_DST));
    hal_mmio_write32(SB_PDSTAR, hal_mem_read32(desc + GFX_XFER_OFF_SRC));
    hal_mmio_write32(SB_PDLEN, hal_mem_read32(desc + GFX_XFER_OFF_LENGTH));
    hal_mmio_write32(SB_PDDIR, hal_mem_read32(desc + dir_off));
    hal_mmio_write32(SB_PDTSEL, 0u);
    hal_mmio_write32(SB_PDEN, 1u);
    hal_mmio_write32(SB_PDST, 1u);
}

/* 0x8C026260 | gfx_ta_xfer_start | lifted
 *
 * Arranca la transferencia de un descriptor según su modo (`+0x08`):
 *
 *   0       canal 2 del DMAC
 *   1       gfx_ta_ctx_list_init(+0x30) y luego canal 2 (primera lista de la lista 0)
 *   2       gfx_ta_ctx_list_cont(+0x30) y luego canal 2 (primera lista de las demás)
 *   3       YUV: reset del TA (SOFTRESET 1 y 0), TA_YUV_TEX_CTRL = +0x34,
 *           TA_YUV_TEX_BASE = +0x30, y canal 2
 *   4       canal 2 si el bit 3 de `+0x04`, si no PVR-DMA con PDDIR = +0x3C
 *   5,6,7   PVR-DMA con PDDIR = +0x30
 *   otro    no arranca nada
 *
 * En todos los casos termina con `+0x24 = TCNT0` (inicio) y `+0x28 = 3` (en
 * curso). Los modos 1 y 2 (marca de gfx_ta_list_desc_init) llaman antes a
 * una rutina de preparación con `+0x30`, que en las listas es el valor del
 * slot del nodo; sus efectos no están mapeados.
 */
void gfx_ta_xfer_start(uint32_t desc)
{
    switch (hal_mem_read32(desc + GFX_XFER_OFF_STATE)) {
    case 0u:
        gfx_xfer_start_ch2(desc);
        break;
    case 1u:
        gfx_ta_ctx_list_init(hal_mem_read32(desc + GFX_XFER_OFF_COUNT));
        gfx_xfer_start_ch2(desc);
        break;
    case 2u:
        gfx_ta_ctx_list_cont(hal_mem_read32(desc + GFX_XFER_OFF_COUNT));
        gfx_xfer_start_ch2(desc);
        break;
    case 3u:
        gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 1u);
        gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 0u);
        gfx_pvr_write_reg(GFX_PVR_TA_YUV_TEX_CTRL,
                          hal_mem_read32(desc + GFX_XFER_OFF_SRC_STEP));
        gfx_pvr_write_reg(GFX_PVR_TA_YUV_TEX_BASE,
                          hal_mem_read32(desc + GFX_XFER_OFF_COUNT));
        gfx_xfer_start_ch2(desc);
        break;
    case 4u:
        if ((hal_mem_read32(desc + GFX_XFER_OFF_FLAGS) & 8u) != 0u) {
            gfx_xfer_start_ch2(desc);
        } else {
            gfx_xfer_start_pvr(desc, GFX_XFER_OFF_PVR_DIR);
        }
        break;
    case 5u:
    case 6u:
    case 7u:
        gfx_xfer_start_pvr(desc, GFX_XFER_OFF_COUNT);
        break;
    default:
        break;
    }
    hal_mem_write32(desc + GFX_XFER_OFF_TIME, hal_mmio_read32(SH4_TMU_TCNT0));
    hal_mem_write32(desc + GFX_XFER_OFF_UNK_28, GFX_XFER_IN_FLIGHT);
}

/* Decide si el descriptor `desc` (cabeza del anillo) puede arrancar y, si
 * puede, lo anota como activo en GfxTaState (+0x1C con el bit 3 de `+0x04`,
 * +0x18 si no). `busy_ta`/`busy_pvr` son los valores con los que se compara;
 * con `fresh` se vuelven a leer de GfxTaState. */
static uint32_t gfx_xfer_claim(uint32_t g, uint32_t desc, uint32_t busy_ta,
                               uint32_t busy_pvr, int fresh)
{
    if ((hal_mem_read32(desc + GFX_XFER_OFF_FLAGS) & 8u) != 0u) {
        uint32_t busy = fresh ? hal_mem_read32(g + GFX_TA_OFF_TA_DESCRIPTOR) : busy_ta;

        if (busy != 0u) {
            return 0u;
        }
        hal_mem_write32(g + GFX_TA_OFF_TA_DESCRIPTOR, desc);
    } else {
        uint32_t busy = fresh ? hal_mem_read32(g + GFX_TA_OFF_PVR_DESCRIPTOR) : busy_pvr;

        if (busy != 0u) {
            return 0u;
        }
        hal_mem_write32(g + GFX_TA_OFF_PVR_DESCRIPTOR, desc);
    }
    return desc;
}

/* 0x8C026500 | gfx_ta_xfer_schedule | lifted
 *
 * Planificador de transferencias. Con la sección crítica de construcción
 * abierta (`GfxTaState+8 != 0`) devuelve 0x102 sin hacer nada. Si no:
 *
 *   - anillo 0 y anillo 1 son un if/else: el 1 sólo se mira si el 0 no es
 *     elegible (sin pendientes, o con descriptor activo). Si el 0 es
 *     elegible se procese o no (canal ocupado), el 1 no se toca;
 *   - el anillo 2 se mira siempre.
 *
 * Un anillo es elegible con pendientes (s16 > 0) y sin activo
 * (+0x20/+0x24/+0x28). Entonces toma la cabeza de retirada (s16 en +0x2E/
 * +0x34/+0x3A) y, si el canal que necesita (TA o PVR-DMA, por el bit 3 de
 * +0x04) está libre, lo marca como activo y llama a gfx_ta_xfer_start.
 * Devuelve 0.
 *
 * Los punteros de canal (+0x1C, +0x18) se leen al entrar y los anillos 0 y 1
 * usan esas lecturas; el 2 los relee. Como el 1 sólo corre si el 0 no
 * escribió nada, las lecturas de entrada nunca están desactualizadas: la
 * diferencia es sólo el número de lecturas, que se conserva.
 */
uint32_t gfx_ta_xfer_schedule(void)
{
    uint32_t g = GFX_TA_STATE_ADDR;
    uint32_t busy_ta;
    uint32_t busy_pvr = 0u;
    uint32_t ring;
    int ring0_eligible = 0;

    if (hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) != 0u) {
        return GFX_TA_XFER_BUSY;
    }
    busy_ta = hal_mem_read32(g + GFX_TA_OFF_TA_DESCRIPTOR);
    for (ring = 0u; ring < GFX_TA_RING_COUNT; ring++) {
        int16_t pending;
        uint32_t active;
        uint32_t desc;

        if (ring == 1u && ring0_eligible) {
            continue;
        }
        pending = (int16_t)hal_mem_read16(g + GFX_TA_OFF_PENDING_0 +
                                          ring * GFX_TA_RING_STRIDE);
        active = g + GFX_TA_OFF_ACTIVE_0 + ring * GFX_TA_ACTIVE_STRIDE;
        if (ring == 0u) {
            busy_pvr = hal_mem_read32(g + GFX_TA_OFF_PVR_DESCRIPTOR);
        }
        if (pending <= 0 || hal_mem_read32(active) != 0u) {
            continue;
        }
        if (ring == 0u) {
            ring0_eligible = 1;
        }
        desc = g + GFX_TA_RING_BASE_OFF + ring * GFX_TA_RING_BYTES +
               (uint32_t)(int32_t)(int16_t)hal_mem_read16(
                   g + GFX_TA_OFF_HEAD_0 + ring * GFX_TA_RING_STRIDE) *
                   GFX_TA_DESC_SIZE;
        desc = gfx_xfer_claim(g, desc, busy_ta, busy_pvr, ring == 2u);
        if (desc != 0u) {
            hal_mem_write32(active, desc);
            gfx_ta_xfer_start(desc);
        }
    }
    return 0u;
}

/* 0x8C052CE0 | gfx_list_transfer_complete | lifted
 *
 * Callback de 9 fuentes: PVR-DMA (0x11), ch2-DMA (0x12), YUV (0x13) y las
 * seis listas del TA (0x15-0x19). `p_source_id` es la dirección de
 * `g_gfx_irq_last_source`; `p_arg` se ignora. Devuelve 1 siempre.
 *
 * 1. Descriptor: `GfxTaState+0x18` para 0x11, `+0x1C` para el resto; si es
 *    NULL, sale. La fuente se lee DOS veces (0x8C052CE8 y 0x8C052CFE).
 * 2. Marca el bit de la fuente en `+0x1E` (u16). 0x11/0x12/0x13 ponen
 *    0x4000/0x8000/0x0100 y siguen; las listas 0x19..0x15 ponen 1..0x10 y
 *    además llaman a gfx_ta_capture_pointers(desc->+0x30). Otra fuente no
 *    marca nada.
 * 3. Barrera: si `(+0x1C & +0x1E) != +0x1C` sale. `+0x1C` se lee dos veces.
 * 4. Si hay trabajo (`+0x08 == 4` y `+0x30 != 0`), arranca la siguiente
 *    transferencia por el canal 2 del DMAC (bit 3 de `+0x04`) o por PVR-DMA,
 *    y sale. `SB_PDTSEL` se escribe con 0, no con la fuente.
 * 5. Si no, retira del anillo `+0x20`, limpia el puntero de descriptor de
 *    GfxTaState, convierte `+0x24` en tiempo transcurrido
 *    (`(t0 - TCNT0) * 128 / 100`, TCNT0 descuenta), llama al callback
 *    opcional `+0x18` y a gfx_ta_xfer_schedule.
 */
int32_t gfx_list_transfer_complete(uint32_t p_source_id, uint32_t p_arg)
{
    uint32_t desc;
    uint32_t source;
    uint32_t bit = 0u;
    int capture = 0;
    uint32_t elapsed;

    (void)p_arg;

    if (hal_mem_read32(p_source_id) == 0x11u) {
        desc = hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PVR_DESCRIPTOR);
    } else {
        desc = hal_mem_read32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR);
    }
    if (desc == 0u) {
        return 1;
    }

    source = hal_mem_read32(p_source_id);
    switch (source) {
    case 0x11u: bit = 0x4000u; break;
    case 0x12u: bit = 0x8000u; break;
    case 0x13u: bit = 0x0100u; break;
    case 0x19u: bit = 0x01u; capture = 1; break;
    case 0x18u: bit = 0x02u; capture = 1; break;
    case 0x17u: bit = 0x04u; capture = 1; break;
    case 0x16u: bit = 0x08u; capture = 1; break;
    case 0x15u: bit = 0x10u; capture = 1; break;
    default: break;
    }
    if (bit != 0u) {
        hal_mem_write16(desc + GFX_XFER_OFF_DONE,
                        (uint16_t)(hal_mem_read16(desc + GFX_XFER_OFF_DONE) | bit));
        if (capture) {
            gfx_ta_capture_pointers(hal_mem_read32(desc + GFX_XFER_OFF_COUNT));
        }
    }

    {
        uint16_t expected = hal_mem_read16(desc + GFX_XFER_OFF_EXPECTED);
        uint16_t done = hal_mem_read16(desc + GFX_XFER_OFF_DONE);

        if ((uint16_t)(expected & done) !=
            hal_mem_read16(desc + GFX_XFER_OFF_EXPECTED)) {
            return 1;
        }
    }

    if (hal_mem_read32(desc + GFX_XFER_OFF_STATE) == 4u &&
        hal_mem_read32(desc + GFX_XFER_OFF_COUNT) > 0u) {
        uint32_t flags = hal_mem_read32(desc + GFX_XFER_OFF_FLAGS);
        uint32_t value;

        hal_mem_write32(desc + GFX_XFER_OFF_COUNT,
                        hal_mem_read32(desc + GFX_XFER_OFF_COUNT) - 1u);
        /* Primero el campo, después el paso: el orden de las lecturas es
         * observable y C no lo fija entre los operandos de `+`. */
        value = hal_mem_read32(desc + GFX_XFER_OFF_SRC);
        value += hal_mem_read32(desc + GFX_XFER_OFF_SRC_STEP);
        hal_mem_write32(desc + GFX_XFER_OFF_SRC, value);
        value = hal_mem_read32(desc + GFX_XFER_OFF_DST);
        value += hal_mem_read32(desc + GFX_XFER_OFF_DST_STEP);
        hal_mem_write32(desc + GFX_XFER_OFF_DST, value);
        hal_mem_write16(desc + GFX_XFER_OFF_DONE, 0u);

        if ((flags & 8u) != 0u) {
            /* Canal 2 del DMAC. La lectura de CHCR2 se descarta, pero ocurre. */
            (void)hal_mmio_read32(SH4_DMAC_CHCR2);
            hal_mmio_write32(SH4_DMAC_CHCR2, 0u);
            hal_mmio_write32(SH4_DMAC_SAR2, hal_mem_read32(desc + GFX_XFER_OFF_SRC));
            hal_mmio_write32(SH4_DMAC_DMATCR2,
                             hal_mem_read32(desc + GFX_XFER_OFF_LENGTH) >> 5);
            hal_mmio_write32(SH4_DMAC_CHCR2, 0x12C1u);
            hal_mmio_write32(SH4_DMAOR, 0x8201u);
            hal_mmio_write32(SB_C2DSTAT, hal_mem_read32(desc + GFX_XFER_OFF_DST));
            hal_mmio_write32(SB_C2DLEN, hal_mem_read32(desc + GFX_XFER_OFF_LENGTH));
            hal_mmio_write32(SB_C2DST, 1u);
        } else {
            hal_mmio_write32(SB_PDAPRO, 0x6702007Fu);
            hal_mmio_write32(SB_PDSTAP, hal_mem_read32(desc + GFX_XFER_OFF_DST));
            hal_mmio_write32(SB_PDSTAR, hal_mem_read32(desc + GFX_XFER_OFF_SRC));
            hal_mmio_write32(SB_PDLEN, hal_mem_read32(desc + GFX_XFER_OFF_LENGTH));
            hal_mmio_write32(SB_PDDIR, hal_mem_read32(desc + GFX_XFER_OFF_PVR_DIR));
            hal_mmio_write32(SB_PDTSEL, 0u);
            hal_mmio_write32(SB_PDEN, 1u);
            hal_mmio_write32(SB_PDST, 1u);
        }
        return 1;
    }

    switch (hal_mem_read32(desc + GFX_XFER_OFF_RING)) {
    case 0u: gfx_ta_ring_retire(0u, 0u); break;
    case 1u: gfx_ta_ring_retire(1u, 0u); break;
    case 2u: gfx_ta_ring_retire(2u, 0u); break;
    default: break;
    }

    if ((hal_mem_read32(desc + GFX_XFER_OFF_FLAGS) & 8u) != 0u) {
        hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_TA_DESCRIPTOR, 0u);
    } else {
        hal_mem_write32(GFX_TA_STATE_ADDR + GFX_TA_OFF_PVR_DESCRIPTOR, 0u);
    }

    {
        uint32_t now = hal_mmio_read32(SH4_TMU_TCNT0);

        elapsed = (hal_mem_read32(desc + GFX_XFER_OFF_TIME) - now) << 7;
    }
    hal_mem_write32(desc + GFX_XFER_OFF_TIME, libc_udiv(100u, elapsed));
    hal_mem_write32(desc + GFX_XFER_OFF_UNK_28, 0u);

    if (hal_mem_read32(desc + GFX_XFER_OFF_CALLBACK) != 0u) {
        kofxi_call_u32(hal_mem_read32(desc + GFX_XFER_OFF_CALLBACK), desc);
    }
    gfx_ta_xfer_schedule();
    return 1;
}

/* 0x8C058A60 | gfx_ta_capture_pointers | lifted
 *
 * Guarda en `dst+0x40` el TA_ITP_CURRENT (posición de escritura de
 * parámetros ISP/TSP) y en `dst+0x44` el TA_NEXT_OPB, leídos con
 * gfx_pvr_read_reg, en ese orden. El r0 que queda es el de la segunda
 * lectura; su caller directo lo descarta, así que aquí es void.
 *
 * (Una nota vieja decía que FUN_8c026500 la pasaba como callback a
 * FUN_8c026260. Era un literal mal leído: la referencia de 0x8C026506 es el
 * opcode `mov.l r12,@-r15`, no un puntero. Nadie la usa como callback.)
 */
void gfx_ta_capture_pointers(uint32_t dst)
{
    hal_mem_write32(dst + GFX_XFER_OFF_TA_ITP,
                    gfx_pvr_read_reg(GFX_PVR_TA_ITP_CURRENT));
    hal_mem_write32(dst + GFX_XFER_OFF_TA_NEXT_OPB,
                    gfx_pvr_read_reg(GFX_PVR_TA_NEXT_OPB));
}

/* `mov #1,rN; shad rM,rN`: con rM >= 0 desplaza a la izquierda (5 bits); con
 * rM < 0 desplaza a la derecha, y a un 1 eso siempre lo deja en 0. */
static uint32_t gfx_shad_one(uint32_t n)
{
    return (int32_t)n >= 0 ? 1u << (n & 31u) : 0u;
}

/* El bit `bit` de la entrada va a la máscara de "set" (OR) o a la de
 * "clear" (AND con el complemento) según el flag. Dos máscaras distintas,
 * no set/clear sobre la misma. */
static void gfx_update_event_masks(uint32_t bit, uint32_t flag_addr,
                                   uint32_t set_addr, uint32_t clear_addr)
{
    uint32_t mask = gfx_shad_one(bit);

    if (hal_mem_read32(flag_addr) != 0u) {
        hal_mem_write32(set_addr, hal_mem_read32(set_addr) | mask);
    } else {
        hal_mem_write32(clear_addr, hal_mem_read32(clear_addr) & ~mask);
    }
}

/* 0x8C040694 | gfx_mem_zero | lifted
 *
 * Pone a cero `len` bytes desde `dst`, con el acceso más ancho que permita
 * la alineación de `dst | len`: 8 bytes (par de fr0/fr1 a 0.0 con PR/SZ
 * cambiado por `fschg`), 4, 2 o 1. Cada camino cuenta con `dt` DESPUÉS de
 * escribir, así que `len == 0` no escribe nada y sigue hasta desbordar el
 * contador: el original corrompería toda la memoria. Aquí se detiene la
 * máquina.
 *
 * El acceso de 8 bytes se hace con dos escrituras de 32: la HAL no tiene
 * de 64 y el valor es cero.
 */
void gfx_mem_zero(uint32_t dst, uint32_t len)
{
    uint32_t count;

    if (len == 0u) {
        hal_sh4_halt();
    }
    if (((dst | len) & 7u) == 0u) {
        for (count = len >> 3; count != 0u; count--) {
            hal_mem_write32(dst, 0u);
            hal_mem_write32(dst + 4u, 0u);
            dst += 8u;
        }
    } else if (((dst | len) & 3u) == 0u) {
        for (count = len >> 2; count != 0u; count--) {
            hal_mem_write32(dst, 0u);
            dst += 4u;
        }
    } else if (((dst | len) & 1u) == 0u) {
        for (count = len >> 1; count != 0u; count--) {
            hal_mem_write16(dst, 0u);
            dst += 2u;
        }
    } else {
        for (count = len; count != 0u; count--) {
            hal_mem_write8(dst, 0u);
            dst += 1u;
        }
    }
}

/* Sección crítica de construcción de descriptores: al pasar de 0 a 1
 * descriptores en construcción se guarda IMASK en `+0x0C` y se sube a 0xF; al
 * volver a 0 se restaura. */
static void gfx_ta_desc_close_section(uint32_t g)
{
    uint32_t saved = hal_mem_read32(g + GFX_TA_OFF_SAVED_IMASK);

    hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | ((saved & 0xFu) << 4));
}

/* 0x8C025F00 | gfx_ta_desc_alloc | lifted
 *
 * Reserva un descriptor de transferencia de 0x40 bytes del anillo `ring`
 * (0, 1 o 2) de GfxTaState. Devuelve la dirección, o 0 si el anillo está
 * lleno (32 pendientes, comparación con signo) o `ring` no es 0/1/2.
 *
 * Abre la sección crítica (IMASK = 0xF) si no había ninguna abierta, y la
 * deja abierta: la cierra gfx_ta_desc_submit. Si falla, la contabilidad se
 * deshace aquí mismo. Con éxito el descriptor sale a cero con `+0x28 = 1`
 * (en construcción), `+0x20 = ring` y `+0x00` = un id que sube desde 1 y
 * vuelve a 1 al llegar a 0x80000000.
 *
 * El contador de pendientes y el índice se leen dos veces cada uno: una para
 * comparar/incrementar y otra para releer y enmascarar el índice con 0x1F.
 */
uint32_t gfx_ta_desc_alloc(uint32_t ring)
{
    uint32_t g = GFX_TA_STATE_ADDR;
    uint32_t desc = 0u;

    if (hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) == 0u) {
        hal_mem_write32(g + GFX_TA_OFF_SAVED_IMASK,
                        (hal_sh4_read_sr() >> 4) & 0xFu);
        hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | 0xF0u);
    }
    hal_mem_write32(g + GFX_TA_OFF_BUILD_DEPTH,
                    hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) + 1u);

    if (ring < GFX_TA_RING_COUNT) {
        uint32_t pending = g + GFX_TA_OFF_PENDING_0 + ring * GFX_TA_RING_STRIDE;
        uint32_t alloc = g + GFX_TA_OFF_ALLOC_0 + ring * GFX_TA_RING_STRIDE;

        if ((int16_t)hal_mem_read16(pending) < (int16_t)GFX_TA_RING_SIZE) {
            uint32_t index;

            hal_mem_write16(pending, (uint16_t)(hal_mem_read16(pending) + 1u));
            index = hal_mem_read16(alloc);
            hal_mem_write16(alloc, (uint16_t)(index + 1u));
            desc = g + GFX_TA_RING_BASE_OFF + ring * GFX_TA_RING_BYTES +
                   (uint32_t)(int32_t)(int16_t)index * GFX_TA_DESC_SIZE;
            hal_mem_write16(alloc, (uint16_t)(hal_mem_read16(alloc) &
                                               (GFX_TA_RING_SIZE - 1u)));
        }
    }

    if (desc == 0u) {
        uint32_t depth = hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) - 1u;

        hal_mem_write32(g + GFX_TA_OFF_BUILD_DEPTH, depth);
        if (depth == 0u) {
            gfx_ta_desc_close_section(g);
        }
        return 0u;
    }

    gfx_mem_zero(desc, GFX_TA_DESC_SIZE);
    hal_mem_write32(desc + GFX_XFER_OFF_UNK_28, 1u);
    hal_mem_write32(desc + GFX_XFER_OFF_ALLOC_RING, ring);
    {
        uint32_t id = hal_mem_read32(g + GFX_TA_OFF_NEXT_ID);

        hal_mem_write32(g + GFX_TA_OFF_NEXT_ID, id + 1u);
        hal_mem_write32(desc + GFX_XFER_OFF_ID, id);
    }
    if (hal_mem_read32(g + GFX_TA_OFF_NEXT_ID) >= GFX_TA_DESC_ID_LIMIT) {
        hal_mem_write32(g + GFX_TA_OFF_NEXT_ID, 1u);
    }
    return desc;
}

/* 0x8C026640 | gfx_ta_desc_submit | lifted
 *
 * Cierra la construcción de un descriptor: lo pasa a `+0x28 = 2` (listo),
 * baja la profundidad de la sección crítica, llama al planificador de
 * transferencias gfx_ta_xfer_schedule (con la sección todavía abierta, si había
 * anidamiento, o con IMASK=0xF si era la última) y, si la profundidad llegó
 * a 0, restaura IMASK. Es la contraparte de gfx_ta_desc_alloc.
 *
 * Devuelve r0 = `desc->+0x00` (el id): lo lee al entrar y lo recupera de la
 * pila al salir, pasando por encima del SR restaurado. Los callers lo
 * descartan.
 */
uint32_t gfx_ta_desc_submit(uint32_t desc)
{
    uint32_t g = GFX_TA_STATE_ADDR;
    uint32_t id = hal_mem_read32(desc + GFX_XFER_OFF_ID);

    hal_mem_write32(desc + GFX_XFER_OFF_UNK_28, 2u);
    hal_mem_write32(g + GFX_TA_OFF_BUILD_DEPTH,
                    hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) - 1u);
    gfx_ta_xfer_schedule();
    if (hal_mem_read32(g + GFX_TA_OFF_BUILD_DEPTH) == 0u) {
        gfx_ta_desc_close_section(g);
    }
    return id;
}

/* 0x8C0269A0 | gfx_ta_desc_set_callback | lifted
 *
 * `desc->+0x18 = callback`: el callback opcional que gfx_list_transfer_complete
 * llama al cerrar la transferencia, con el descriptor. */
void gfx_ta_desc_set_callback(uint32_t desc, uint32_t callback)
{
    hal_mem_write32(desc + GFX_XFER_OFF_CALLBACK, callback);
}

/* 0x8C043EA0 | gfx_ta_desc_set_list | lifted
 *
 * `desc->+0x2C = list`. Lo único que se sabe del campo es lo que pasa el
 * único caller conocido: el índice de la lista del TA. */
void gfx_ta_desc_set_list(uint32_t desc, uint32_t list)
{
    hal_mem_write32(desc + GFX_XFER_OFF_LIST, list);
}

/* 0x8C039DEA | gfx_dma_src_translate | lifted
 *
 * Los 24 bits bajos de `addr` con una base según el rango: >= 0xE1000000
 * (comparación sin signo) -> 0x10000000; el resto -> 0x8C000000. */
uint32_t gfx_dma_src_translate(uint32_t addr)
{
    uint32_t base = addr >= GFX_DMA_SRC_THRESHOLD ? GFX_DMA_SRC_BASE_HIGH
                                                  : GFX_DMA_SRC_BASE_LOW;

    return base | (addr & 0x00FFFFFFu);
}

/* `shld rM,rN`: rM >= 0 desplaza rN a la izquierda (rM & 31); rM < 0, a la
 * derecha lógica por (-rM) & 31, y un desplazamiento de 32 lo deja en 0. */
static uint32_t gfx_shld(uint32_t value, uint32_t count)
{
    if ((int32_t)count >= 0) {
        return value << (count & 31u);
    }
    count = (0u - count) & 31u;
    return count == 0u ? 0u : value >> count;
}

/* Aplica una máscara pendiente: si `set` no es 0, lo pone a 0 y quita esos
 * bits de `clear`, con el flag puesto sólo durante la escritura. */
static void gfx_mask_apply_pending(uint32_t set_addr, uint32_t flag_addr,
                                   uint32_t clear_addr)
{
    uint32_t pending = hal_mem_read32(set_addr);

    if (pending != 0u) {
        hal_mem_write32(set_addr, 0u);
        hal_mem_write32(flag_addr, 1u);
        hal_mem_write32(clear_addr, hal_mem_read32(clear_addr) & ~pending);
        hal_mem_write32(flag_addr, 0u);
    }
}

/* 0x8C0281AE | gfx_slot_alloc | lifted
 *
 * Busca un slot libre en la máscara de fin de render (0x8C14ABBC, bit = en
 * uso). Primero aplica la máscara pendiente 0x8C14ABC8 (los bits que hay
 * ahí se quitan de la de uso). Con el modo 0x8C14BDC0 puesto el único
 * candidato es el 0/1 de 0x8C14BDBC: lo devuelve si su bit está libre y -1 si
 * no. Sin el modo, el primero libre por debajo del umbral 0x8C14ABB0 (-1 si
 * el umbral es 0 o están todos). El umbral se relee en cada vuelta.
 *
 * El nodo que le pasa gfx_frame_node_submit_lists en r4 no se usa: la primera
 * instrucción lo pisa.
 */
int32_t gfx_slot_alloc(void)
{
    uint32_t slot;

    gfx_mask_apply_pending(GFX_EOR_MASK_SET_ADDR, GFX_EOR_MASK_SET_FLAG_ADDR,
                           GFX_EOR_MASK_CLEAR_ADDR);
    if (hal_mem_read32(GFX_EOR_SKIP_MASKS_ADDR) != 0u) {
        uint32_t bit = gfx_shad_one(hal_mem_read32(GFX_SLOT_TOGGLE_ADDR));

        if ((hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) & bit) != 0u) {
            return -1;
        }
        return (int32_t)hal_mem_read32(GFX_SLOT_TOGGLE_ADDR);
    }
    if (hal_mem_read32(GFX_EOR_THRESHOLD_ADDR) == 0u) {
        return -1;
    }
    slot = 0u;
    do {
        if ((hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) & gfx_shad_one(slot)) == 0u) {
            return (int32_t)slot;
        }
        slot++;
    } while (slot < hal_mem_read32(GFX_EOR_THRESHOLD_ADDR));
    return -1;
}

/* 0x8C028040 | gfx_vblank_slot_busy | lifted
 *
 * Aplica la máscara pendiente de vblank (0x8C14ABCC sobre 0x8C14ABC0, flag
 * 0x8C14ABD8) y devuelve el bit `slot` de la de uso: `(mask shld -slot) & 1`.
 * Con `slot` negativo desplaza a la izquierda; con un múltiplo de 32 distinto
 * de 0 el resultado es 0 (y con 0 la máscara queda igual). */
int32_t gfx_vblank_slot_busy(int32_t slot)
{
    gfx_mask_apply_pending(GFX_VBLANK_MASK_SET_ADDR, GFX_VBLANK_MASK_SET_FLAG_ADDR,
                           GFX_VBLANK_MASK_CLEAR_ADDR);
    return (int32_t)(gfx_shld(hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR),
                              0u - (uint32_t)slot) & 1u);
}

/* 0x8C053C20 | gfx_ctx_valid | lifted
 *
 * 1 si `ctx` es la dirección de una de las entradas de la tabla de contextos
 * (0x8C15B1BC + 0x18 + i * 0x8C, i < cuenta), 0 si no. La cuenta (+0x0C) se
 * lee una vez y se relee tras cada entrada que no coincide; con cuenta 0
 * devuelve 0 sin comparar nada. */
uint32_t gfx_ctx_valid(uint32_t ctx)
{
    uint32_t i = 0u;

    if (hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT) == 0u) {
        return 0u;
    }
    for (;;) {
        if (ctx == GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_FIRST + i * GFX_CTX_SIZE) {
            return 1u;
        }
        i++;
        if (i >= hal_mem_read32(GFX_CTX_POOL_ADDR + GFX_CTX_POOL_OFF_COUNT)) {
            return 0u;
        }
    }
}

/* 0x8C045906 | gfx_ctx_set_bit3 | lifted
 *
 * Pone (`on != 0`) o quita el bit 3 de `+0x04` del bloque sombra del
 * contexto. Devuelve 0, o 0xEEEE si el contexto no es válido. */
uint32_t gfx_ctx_set_bit3(uint32_t ctx, uint32_t on)
{
    uint32_t shadow;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    if (on != 0u) {
        hal_mem_write32(shadow + GFX_SHADOW_OFF_FLAGS,
                        hal_mem_read32(shadow + GFX_SHADOW_OFF_FLAGS) | 8u);
    } else {
        hal_mem_write32(shadow + GFX_SHADOW_OFF_FLAGS,
                        hal_mem_read32(shadow + GFX_SHADOW_OFF_FLAGS) & ~8u);
    }
    return 0u;
}

/* Los dos setters de pares: `((high & 0x7FF) << 16) | (low & 0x7FF)` en
 * `+0x14` o `+0x18` del bloque sombra. Dos campos de 11 bits. */
static uint32_t gfx_ctx_set_pair(uint32_t ctx, uint32_t low, uint32_t high,
                                 uint32_t offset)
{
    uint32_t shadow;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    hal_mem_write32(shadow + offset, ((high & 0x7FFu) << 16) | (low & 0x7FFu));
    return 0u;
}

/* 0x8C0445E0 | gfx_ctx_set_pair_a | lifted */
uint32_t gfx_ctx_set_pair_a(uint32_t ctx, uint32_t low, uint32_t high)
{
    return gfx_ctx_set_pair(ctx, low, high, GFX_SHADOW_OFF_PAIR_A);
}

/* 0x8C04461E | gfx_ctx_set_pair_b | lifted */
uint32_t gfx_ctx_set_pair_b(uint32_t ctx, uint32_t low, uint32_t high)
{
    return gfx_ctx_set_pair(ctx, low, high, GFX_SHADOW_OFF_PAIR_B);
}

/* 0x8C044040 | gfx_ctx_set_callback | lifted
 *
 * `ctx->+0x14 = callback` (en el propio contexto, no en el bloque sombra).
 * 0xEEEE si el contexto no es válido o el callback es 0. */
uint32_t gfx_ctx_set_callback(uint32_t ctx, uint32_t callback)
{
    if (gfx_ctx_valid(ctx) == 0u || callback == 0u) {
        return GFX_CTX_INVALID;
    }
    hal_mem_write32(ctx + GFX_CTX_OFF_CALLBACK, callback);
    return 0u;
}

/* 0x8C043EC0 | gfx_ctx_set_mode | lifted
 *
 * Campo de los bits 17-18 de `+0x24` del bloque sombra: se borra, se pone el
 * bit 17 y, con `high != 0`, también el 18. Tres lecturas-escritura de la
 * palabra, en ese orden. */
uint32_t gfx_ctx_set_mode(uint32_t ctx, uint32_t high)
{
    uint32_t shadow;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    hal_mem_write32(shadow + GFX_SHADOW_OFF_MODE,
                    hal_mem_read32(shadow + GFX_SHADOW_OFF_MODE) & 0xFFF9FFFFu);
    hal_mem_write32(shadow + GFX_SHADOW_OFF_MODE,
                    hal_mem_read32(shadow + GFX_SHADOW_OFF_MODE) | 0x20000u);
    if (high != 0u) {
        hal_mem_write32(shadow + GFX_SHADOW_OFF_MODE,
                        hal_mem_read32(shadow + GFX_SHADOW_OFF_MODE) | 0x40000u);
    }
    return 0u;
}

/* 0x8C040D20 | gfx_display_update | lifted
 *
 * Reescribe VO_CONTROL (0xE8) con FB_R_CTRL (0x44) apagado durante el cambio:
 * FB_R_CTRL sombra sin el bit 0, VO_CONTROL sombra (con `blank == 1`, más el
 * bit 3), y FB_R_CTRL restaurado. Devuelve 0. Con `blank != 1` la sombra de
 * VO_CONTROL se lee DESPUÉS de la primera escritura; con `blank == 1`, antes. */
uint32_t gfx_display_update(uint32_t blank)
{
    uint32_t vo;

    gfx_pvr_write_reg(GFX_PVR_FB_R_CTRL,
                      hal_mem_read32(GFX_FB_R_CTRL_SHADOW_ADDR) & ~1u);
    vo = hal_mem_read32(GFX_VO_CONTROL_SHADOW_ADDR);
    if (blank == 1u) {
        vo |= 8u;
    }
    gfx_pvr_write_reg(GFX_PVR_VO_CONTROL, vo);
    gfx_pvr_write_reg(GFX_PVR_FB_R_CTRL, hal_mem_read32(GFX_FB_R_CTRL_SHADOW_ADDR));
    return 0u;
}

/* 0x8C04526E | gfx_fog_table_upload | lifted
 *
 * Con el bit 2 de las banderas de niebla (0x8C148E40) puesto, lo quita y
 * escribe las 128 palabras de la tabla (0x8C148C40) en FOG_TABLE (0x200..).
 * Cada vuelta lee la palabra y luego escribe el registro. Devuelve 0x78 (una
 * constante que queda en r0; el único caller lo descarta). */
uint32_t gfx_fog_table_upload(void)
{
    if ((hal_mem_read32(GFX_FOG_FLAGS_ADDR) & 4u) != 0u) {
        uint32_t offset;

        hal_mem_write32(GFX_FOG_FLAGS_ADDR,
                        hal_mem_read32(GFX_FOG_FLAGS_ADDR) & ~4u);
        for (offset = 0u; offset < GFX_FOG_TABLE_BYTES; offset += 4u) {
            uint32_t value = hal_mem_read32(GFX_FOG_TABLE_ADDR + offset);

            gfx_pvr_write_reg(GFX_PVR_FOG_TABLE + offset, value);
        }
    }
    return 0x78u;
}

/* Un bit pendiente de las banderas de niebla: lo lee, lo quita (relectura y
 * escritura) y escribe el registro con el valor guardado. */
static void gfx_fog_flush_bit(uint32_t bit, uint32_t reg, uint32_t value_addr)
{
    if ((hal_mem_read32(GFX_FOG_FLAGS_ADDR) & bit) != 0u) {
        uint32_t value;

        hal_mem_write32(GFX_FOG_FLAGS_ADDR,
                        hal_mem_read32(GFX_FOG_FLAGS_ADDR) & ~bit);
        value = hal_mem_read32(value_addr);
        gfx_pvr_write_reg(reg, value);
    }
}

/* 0x8C0452E0 | gfx_fog_flush | lifted
 *
 * Vuelca al PVR la configuración de niebla pendiente, en este orden: la tabla
 * (bit 2), FOG_COL_VERT (bit 3), FOG_COL_RAM (bit 0) y FOG_DENSITY (bit 1).
 * Las banderas se releen para cada bit. No toma argumentos (resuelve el
 * pendiente sobre su r4). */
void gfx_fog_flush(void)
{
    if ((hal_mem_read32(GFX_FOG_FLAGS_ADDR) & 4u) != 0u) {
        gfx_fog_table_upload();
    }
    gfx_fog_flush_bit(8u, GFX_PVR_FOG_COL_VERT, GFX_FOG_COL_VERT_ADDR);
    gfx_fog_flush_bit(1u, GFX_PVR_FOG_COL_RAM, GFX_FOG_COL_RAM_ADDR);
    gfx_fog_flush_bit(2u, GFX_PVR_FOG_DENSITY, GFX_FOG_DENSITY_ADDR);
}

/* 0x8C045860 | gfx_ctx_set_low3 | lifted
 *
 * Bits 0-2 de `shadow+0x04`: 0->1, 1->0, 2->2, 3->3, 4->4, 5->6, cualquier
 * otro -> 1. 0xEEEE si el contexto no es válido, 0 si no. */
uint32_t gfx_ctx_set_low3(uint32_t ctx, uint32_t mode)
{
    uint32_t shadow;
    uint32_t value;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    switch (mode) {
    case 0u: value = 1u; break;
    case 1u: value = 0u; break;
    case 2u: value = 2u; break;
    case 3u: value = 3u; break;
    case 4u: value = 4u; break;
    case 5u: value = 6u; break;
    default: value = 1u; break;
    }
    hal_mem_write32(shadow + GFX_SHADOW_OFF_FLAGS,
                    (hal_mem_read32(shadow + GFX_SHADOW_OFF_FLAGS) & ~7u) | (value & 7u));
    return 0u;
}

/* Valor de 16 bits que gfx_ctx_set_low16 pone según el modo (0..0x22). El
 * resto, y los modos que no figuran, dan 0x400. */
static const uint16_t gfx_low16_by_mode[0x23] = {
    0x400, 0x401, 0x800, 0x472, 0x800, 0x400, 0x400, 0x400,
    0x400, 0x400, 0x8E3, 0x400, 0x400, 0x400, 0x400, 0x400,
    0x400, 0x400, 0x400, 0x400, 0x3DE, 0x3BF, 0x3A2, 0x387,
    0x36D, 0x400, 0x400, 0x400, 0x400, 0x400, 0x7BD, 0x780,
    0x745, 0x70F, 0x6DB
};

/* 0x8C044160 | gfx_ctx_set_low16 | lifted
 *
 * Los 16 bits bajos de `shadow+0x24` = gfx_low16_by_mode[mode] (0x400 con
 * mode >= 0x23, comparación sin signo); los altos se conservan. La tabla de
 * saltos del original (0x8C0441C8, 35 words relativos a la instrucción
 * `braf`) se ha resuelto entrada por entrada. 0xEEEE si el contexto no es
 * válido, 0 si no. */
uint32_t gfx_ctx_set_low16(uint32_t ctx, uint32_t mode)
{
    uint32_t shadow;
    uint32_t value;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    value = mode < 0x23u ? gfx_low16_by_mode[mode] : 0x400u;
    hal_mem_write32(shadow + GFX_SHADOW_OFF_MODE,
                    (hal_mem_read32(shadow + GFX_SHADOW_OFF_MODE) & 0xFFFF0000u) | value);
    return 0u;
}

/* 0x8C044320 | gfx_ta_ctx_list_init | lifted
 *
 * Arranca la lista inicial del TA con la imagen de registros de un contexto:
 * `ctx+0x10 = 0`, reset del TA (SOFTRESET 1 y 0), TA_GLOB_TILE_CLIP,
 * TA_ALLOC_CTRL, TA_OL_BASE, TA_ISP_BASE, TA_OL_LIMIT, TA_ISP_LIMIT y
 * TA_NEXT_OPB_INIT desde `+0x38/+0x48/+0x28/+0x20/+0x30/+0x2C/+0x34`, y
 * TA_LIST_INIT = 0x80000000; luego relee TA_LIST_INIT. Devuelve 0, o 0xEEEE
 * si el contexto no es válido. */
uint32_t gfx_ta_ctx_list_init(uint32_t ctx)
{
    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    hal_mem_write32(ctx + GFX_CTX_OFF_LIST_COUNT, 0u);
    gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 1u);
    gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 0u);
    gfx_pvr_write_reg(GFX_PVR_TA_GLOB_TILE_CLIP, hal_mem_read32(ctx + GFX_CTX_OFF_TILE_CLIP));
    gfx_pvr_write_reg(GFX_PVR_TA_ALLOC_CTRL, hal_mem_read32(ctx + GFX_CTX_OFF_ALLOC_CTRL));
    gfx_pvr_write_reg(GFX_PVR_TA_OL_BASE, hal_mem_read32(ctx + GFX_CTX_OFF_OL_BASE));
    gfx_pvr_write_reg(GFX_PVR_TA_ISP_BASE, hal_mem_read32(ctx + GFX_CTX_OFF_ISP_BASE));
    gfx_pvr_write_reg(GFX_PVR_TA_OL_LIMIT, hal_mem_read32(ctx + GFX_CTX_OFF_OL_LIMIT));
    gfx_pvr_write_reg(GFX_PVR_TA_ISP_LIMIT, hal_mem_read32(ctx + GFX_CTX_OFF_ISP_LIMIT));
    gfx_pvr_write_reg(GFX_PVR_TA_NEXT_OPB_INIT,
                      hal_mem_read32(ctx + GFX_CTX_OFF_NEXT_OPB_INIT));
    gfx_pvr_write_reg(GFX_PVR_TA_LIST_INIT, GFX_TA_LIST_GO);
    (void)gfx_pvr_read_reg(GFX_PVR_TA_LIST_INIT);
    return 0u;
}

/* 0x8C040E20 | gfx_ta_ctx_list_cont | lifted
 *
 * Continúa la lista del TA con la siguiente pareja del contexto: incrementa
 * `ctx+0x10` (n), TA_ALLOC_CTRL = `[ctx+0x48+8n]`, TA_OL_BASE =
 * `[ctx+0x4C+8n]`, TA_LIST_CONT = 0x80000000, y sale por un salto de cola a
 * gfx_pvr_read_reg(TA_LIST_INIT), así que devuelve ESE valor (los callers lo
 * descartan). 0xEEEE si el contexto no es válido. */
uint32_t gfx_ta_ctx_list_cont(uint32_t ctx)
{
    uint32_t n;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    n = hal_mem_read32(ctx + GFX_CTX_OFF_LIST_COUNT) + 1u;
    hal_mem_write32(ctx + GFX_CTX_OFF_LIST_COUNT, n);
    gfx_pvr_write_reg(GFX_PVR_TA_ALLOC_CTRL,
                      hal_mem_read32(ctx + GFX_CTX_OFF_ALLOC_CTRL + n * 8u));
    gfx_pvr_write_reg(GFX_PVR_TA_OL_BASE,
                      hal_mem_read32(ctx + GFX_CTX_OFF_ALLOC_CTRL + n * 8u + 4u));
    gfx_pvr_write_reg(GFX_PVR_TA_LIST_CONT, GFX_TA_LIST_GO);
    return gfx_pvr_read_reg(GFX_PVR_TA_LIST_INIT);
}

/* 0x8C0418F6 | gfx_fb_set_sof | lifted
 *
 * Fija las direcciones de lectura de los dos campos (FB_R_SOF1/SOF2) con las
 * de los framebuffers `a` y `b` (dirección en `+0x1C`), o con un solo
 * framebuffer más los desfases 0x8C148B24/28 (`a` si no es 0, si no `b`).
 * Elige el primer camino (dos framebuffers) si el modo 0x8C148B48 es 1 salvo
 * cuando 0x8C148A90 tiene el bit 0 apagado y `& 0x2C == 0x20`, que lo elige
 * siempre. En el modo 1 escribe además las de escritura (FB_W_SOF1/SOF2).
 * Devuelve 0, o 0xEEEE si falta un framebuffer. */
uint32_t gfx_fb_set_sof(uint32_t a, uint32_t b)
{
    uint32_t sof1;
    uint32_t sof2;
    int two_buffers;

    if ((hal_mem_read32(GFX_VIDEO_FLAGS_ADDR) & 1u) == 1u) {
        two_buffers = hal_mem_read32(GFX_FB_MODE_ADDR) == 1u;
    } else if ((hal_mem_read32(GFX_VIDEO_FLAGS_ADDR) & 0x2Cu) == 0x20u) {
        two_buffers = 1;
    } else {
        two_buffers = hal_mem_read32(GFX_FB_MODE_ADDR) == 1u;
    }

    if (two_buffers) {
        if (a == 0u) {
            return GFX_CTX_INVALID;
        }
        sof1 = hal_mem_read32(a + GFX_FB_OFF_ADDR);
        if (b == 0u) {
            return GFX_CTX_INVALID;
        }
        sof2 = hal_mem_read32(b + GFX_FB_OFF_ADDR);
        if (hal_mem_read32(GFX_FB_MODE_ADDR) == 1u) {
            gfx_pvr_write_reg(GFX_PVR_FB_W_SOF1, sof1);
            gfx_pvr_write_reg(GFX_PVR_FB_W_SOF2, sof2);
        }
    } else {
        uint32_t fb = a != 0u ? a : b;
        uint32_t offset;

        if (fb == 0u) {
            return GFX_CTX_INVALID;
        }
        offset = hal_mem_read32(GFX_FB_SOF1_OFFSET_ADDR);
        sof1 = hal_mem_read32(fb + GFX_FB_OFF_ADDR) + offset;
        offset = hal_mem_read32(GFX_FB_SOF2_OFFSET_ADDR);
        sof2 = hal_mem_read32(fb + GFX_FB_OFF_ADDR) + offset;
    }
    gfx_pvr_write_reg(GFX_PVR_FB_R_SOF1, sof1);
    gfx_pvr_write_reg(GFX_PVR_FB_R_SOF2, sof2);
    return 0u;
}

/* Parte común de gfx_render_start y gfx_render_start_at: la caché del campo
 * bajo de `shadow+0x24` (con reset del núcleo si cambió) y las nueve
 * primeras escrituras de registros. */
static void gfx_render_program(uint32_t ctx, uint32_t shadow)
{
    uint32_t pool = GFX_CTX_POOL_ADDR;
    uint32_t cached;
    uint32_t mode = hal_mem_read32(shadow + GFX_SHADOW_OFF_MODE);

    cached = hal_mem_read32(pool + GFX_RENDER_MODE_CACHE_OFF);
    hal_mem_write32(pool + GFX_RENDER_MODE_CACHE_OFF, mode & 0xFFFFu);
    if (cached != hal_mem_read32(pool + GFX_RENDER_MODE_CACHE_OFF)) {
        gfx_pvr_reset_core();
    }
    gfx_pvr_write_reg(GFX_PVR_REGION_BASE, hal_mem_read32(ctx + GFX_CTX_POOL_OFF_FIRST + 0xCu));
    gfx_pvr_write_reg(GFX_PVR_PARAM_BASE, hal_mem_read32(ctx + GFX_CTX_POOL_OFF_FIRST + 0x8u));
    gfx_pvr_write_reg(GFX_PVR_SCALER_CTL, hal_mem_read32(shadow + 0x24u));
    gfx_pvr_write_reg(GFX_PVR_Y_COEFF, hal_mem_read32(shadow + 0x28u));
    gfx_pvr_write_reg(GFX_PVR_FB_W_CTRL, hal_mem_read32(shadow + 0x04u));
    gfx_pvr_write_reg(GFX_PVR_ISP_BACKGND_T, hal_mem_read32(shadow + 0x08u));
    gfx_pvr_write_reg(GFX_PVR_ISP_BACKGND_D, hal_mem_read32(shadow + 0x0Cu) & 0xFFFFFFF0u);
    gfx_pvr_write_reg(GFX_PVR_FB_X_CLIP, hal_mem_read32(shadow + 0x14u));
    gfx_pvr_write_reg(GFX_PVR_FB_Y_CLIP, hal_mem_read32(shadow + 0x18u));
}

/* 0x8C0444E0 | gfx_render_start | lifted
 *
 * Programa los registros de render desde el bloque sombra del contexto y el
 * framebuffer `target` y lanza STARTRENDER. Sale con 0xEEEE si el contexto no
 * es válido o `target` es 0. Antes de nada compara el campo bajo de
 * `shadow+0x24` con el último que guardó (tabla de contextos + 0x3B4): si
 * cambió, hace primero gfx_pvr_reset_core. Después, en este orden:
 * REGION_BASE (0x2C) = ctx+0x24, PARAM_BASE (0x20) = ctx+0x20, SCALER_CTL
 * (0xF4) = shadow+0x24, 0x118 = shadow+0x28, FB_W_CTRL (0x48) = shadow+0x04,
 * ISP_BACKGND_T (0x8C) = shadow+0x08, ISP_BACKGND_D (0x88) = shadow+0x0C sin
 * los 4 bits bajos, FB_X_CLIP (0x68) = shadow+0x14, FB_Y_CLIP (0x6C) =
 * shadow+0x18, FB_W_LINESTRIDE (0x4C) = target+0x2C, con el modo 0x8C148B48
 * a 0 FB_W_SOF1 (0x60) = target+0x1C, y STARTRENDER = 1. Devuelve 0. */
uint32_t gfx_render_start(uint32_t ctx, uint32_t target)
{
    uint32_t shadow;

    if (gfx_ctx_valid(ctx) == 0u || target == 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    gfx_render_program(ctx, shadow);
    gfx_pvr_write_reg(GFX_PVR_FB_W_LINESTRIDE, hal_mem_read32(target + GFX_FB_OFF_LINESTRIDE));
    if (hal_mem_read32(GFX_FB_MODE_ADDR) == 0u) {
        gfx_pvr_write_reg(GFX_PVR_FB_W_SOF1, hal_mem_read32(target + GFX_FB_OFF_ADDR));
    }
    gfx_pvr_write_reg(GFX_PVR_STARTRENDER, 1u);
    return 0u;
}

/* 0x8C0443E0 | gfx_render_start_at | lifted
 *
 * Variante de gfx_render_start con el destino dado por una dirección y un
 * ancho en vez de un framebuffer, y sólo con el modo de framebuffer
 * 0x8C148B48 a 0 (con otro devuelve 0xEEEE, igual que con un contexto no
 * válido). Mismo bloque de registros; después FB_W_LINESTRIDE =
 * `(width << 4) >> 6`, FB_W_SOF1 = `vram_addr + 0x1000000` y STARTRENDER. */
uint32_t gfx_render_start_at(uint32_t ctx, uint32_t vram_addr, uint32_t width)
{
    uint32_t shadow;
    uint32_t stride;

    if (gfx_ctx_valid(ctx) == 0u || hal_mem_read32(GFX_FB_MODE_ADDR) != 0u) {
        return GFX_CTX_INVALID;
    }
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    gfx_render_program(ctx, shadow);
    stride = (width << 4) >> 6;
    gfx_pvr_write_reg(GFX_PVR_FB_W_LINESTRIDE, stride);
    gfx_pvr_write_reg(GFX_PVR_FB_W_SOF1, vram_addr + GFX_RENDER_VRAM64_OFFSET);
    gfx_pvr_write_reg(GFX_PVR_STARTRENDER, 1u);
    return 0u;
}

/* 0x8C047760 | gfx_render_state_apply | lifted
 *
 * Aplica el estado de render pendiente (0x8C14BDC4). Lee la máscara de
 * bloqueo (+0) y los cambios pendientes (+4), pone los pendientes a 0 y se
 * queda con `pendientes & ~bloqueo`. Después:
 *   - si el bit 0 de las banderas del slot (`+8 + 4*count`):
 *     gfx_ctx_set_bg_depth(ctx, float de +0x10), gfx_ctx_upload_fog_params(ctx)
 *     y baja ese bit;
 *   - por cada bit de la máscara, en este orden: 2 -> gfx_pvr_set_cull_val
 *     (float de +0x84); 4 -> gfx_pvr_set_shad_scale(+0x7C, +0x80); 8 ->
 *     gfx_pvr_set_text_control(+0x78); 0x10 -> gfx_pvr_set_fog_clamp_max(+0x88);
 *     0x20 -> gfx_pvr_set_fog_clamp_min(+0x8C); 0x40 ->
 *     gfx_pvr_set_pt_alpha_ref(+0x90);
 *   - el bit 0x80: SIEMPRE dos vueltas, gfx_ctx_set_y_coeff(tabla[i], +0x94, +0x98),
 *     con las dos palabras de sched+0x7D8. El ASM reutiliza r12 (que era
 *     `count*4`) como máscara del bit 8 con `mov #0x8,r12` (0x8C0477CC), así
 *     que su cota es 8 y no depende de `count`; éste sólo indexa las
 *     banderas del slot.
 * Devuelve 0. En la llamada de +0x7C/+0x80 el ASM lee +0x80 antes que +0x7C. */
uint32_t gfx_render_state_apply(uint32_t count, uint32_t ctx)
{
    uint32_t rs = GFX_RENDER_STATE_ADDR;
    uint32_t bytes = count << 2;
    uint32_t lock = hal_mem_read32(rs + GFX_RS_OFF_LOCK);
    uint32_t pending = hal_mem_read32(rs + GFX_RS_OFF_PENDING);
    uint32_t slot_flags;

    hal_mem_write32(rs + GFX_RS_OFF_PENDING, 0u);
    slot_flags = hal_mem_read32(rs + GFX_RS_OFF_SLOT_FLAGS + bytes);
    pending &= ~lock;
    if ((slot_flags & 1u) != 0u) {
        gfx_ctx_set_bg_depth(ctx, hal_mem_read32(rs + GFX_RS_OFF_FLOAT_10));
        gfx_ctx_upload_fog_params(ctx);
        hal_mem_write32(rs + GFX_RS_OFF_SLOT_FLAGS + bytes,
                        hal_mem_read32(rs + GFX_RS_OFF_SLOT_FLAGS + bytes) & ~1u);
    }
    if ((pending & 2u) != 0u) {
        gfx_pvr_set_cull_val(hal_mem_read32(rs + GFX_RS_OFF_VAL_84));
    }
    if ((pending & 4u) != 0u) {
        uint32_t b = hal_mem_read32(rs + GFX_RS_OFF_VAL_80);
        uint32_t a = hal_mem_read32(rs + GFX_RS_OFF_VAL_7C);

        gfx_pvr_set_shad_scale(a, b);
    }
    if ((pending & 8u) != 0u) {
        gfx_pvr_set_text_control(hal_mem_read32(rs + GFX_RS_OFF_VAL_78));
    }
    if ((pending & 0x10u) != 0u) {
        gfx_pvr_set_fog_clamp_max(hal_mem_read32(rs + GFX_RS_OFF_VAL_88));
    }
    if ((pending & 0x20u) != 0u) {
        gfx_pvr_set_fog_clamp_min(hal_mem_read32(rs + GFX_RS_OFF_VAL_8C));
    }
    if ((pending & 0x40u) != 0u) {
        gfx_pvr_set_pt_alpha_ref(hal_mem_read32(rs + GFX_RS_OFF_VAL_90));
    }
    if ((pending & 0x80u) != 0u) {
        uint32_t i = 0u;

        do {
            uint32_t c = hal_mem_read32(rs + GFX_RS_OFF_VAL_98);
            uint32_t b = hal_mem_read32(rs + GFX_RS_OFF_VAL_94);
            uint32_t a = hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_ARGS + i);

            gfx_ctx_set_y_coeff(a, b, c);
            i += 4u;
        } while (i < GFX_RS_WATCHDOG_ARG_BYTES);
    }
    return 0u;
}

/* Las direcciones que copia gfx_mem_copy pueden ser SDRAM (alias 0x0C...) o
 * registros/paleta del PVR (0xA05F...): lo que no es SDRAM va por hal_mmio. */
static int gfx_addr_is_ram(uint32_t addr)
{
    return ((addr & 0x1FFFFFFFu) >> 24) == 0x0Cu;
}

static uint32_t gfx_load(uint32_t addr, unsigned width)
{
    if (gfx_addr_is_ram(addr)) {
        return width == 32u ? hal_mem_read32(addr)
             : width == 16u ? hal_mem_read16(addr) : hal_mem_read8(addr);
    }
    return width == 32u ? hal_mmio_read32(addr)
         : width == 16u ? hal_mmio_read16(addr) : hal_mmio_read8(addr);
}

static void gfx_store(uint32_t addr, unsigned width, uint32_t value)
{
    if (gfx_addr_is_ram(addr)) {
        if (width == 32u) {
            hal_mem_write32(addr, value);
        } else if (width == 16u) {
            hal_mem_write16(addr, (uint16_t)value);
        } else {
            hal_mem_write8(addr, (uint8_t)value);
        }
        return;
    }
    if (width == 32u) {
        hal_mmio_write32(addr, value);
    } else if (width == 16u) {
        hal_mmio_write16(addr, (uint16_t)value);
    } else {
        hal_mmio_write8(addr, (uint8_t)value);
    }
}

/* 0x8C040640 | gfx_mem_copy | lifted
 *
 * Copia `len` bytes de `src` a `dst` con el acceso más ancho que permita la
 * alineación de `dst | src | len`: 8 bytes (par de fr0/fr1 con SZ=1), 4, 2 o
 * 1. Hermana de gfx_mem_zero, con las mismas reglas (len == 0 se desbordaría
 * en el original: aquí, hal_sh4_halt). El acceso de 8 bytes se hace con dos
 * de 32 (lee las dos mitades y luego las escribe); cada lado va por la HAL de
 * memoria o de MMIO según su dirección. */
void gfx_mem_copy(uint32_t dst, uint32_t src, uint32_t len)
{
    uint32_t alignment = dst | src | len;
    uint32_t count;

    if (len == 0u) {
        hal_sh4_halt();
    }
    if ((alignment & 7u) == 0u) {
        for (count = len >> 3; count != 0u; count--) {
            uint32_t lo = gfx_load(src, 32u);
            uint32_t hi = gfx_load(src + 4u, 32u);

            gfx_store(dst, 32u, lo);
            gfx_store(dst + 4u, 32u, hi);
            src += 8u;
            dst += 8u;
        }
    } else if ((alignment & 3u) == 0u) {
        for (count = len >> 2; count != 0u; count--) {
            gfx_store(dst, 32u, gfx_load(src, 32u));
            src += 4u;
            dst += 4u;
        }
    } else if ((alignment & 1u) == 0u) {
        for (count = len >> 1; count != 0u; count--) {
            gfx_store(dst, 16u, gfx_load(src, 16u));
            src += 2u;
            dst += 2u;
        }
    } else {
        for (count = len; count != 0u; count--) {
            gfx_store(dst, 8u, gfx_load(src, 8u));
            src += 1u;
            dst += 1u;
        }
    }
}

/* 0x8C026B18 | gfx_palette_flush | lifted
 *
 * Vuelca la paleta pendiente al PVR según las banderas (0x8C14A228), que se
 * releen en cada comprobación:
 *   bit 0  PAL_RAM_CTRL (0x108) = [0x8C14A234];
 *   bit 1  las 1024 palabras de la tabla a 0xA05F9000.. (por gfx_pvr_write_reg);
 *   bit 2  (si no el 1) cada grupo de 16 entradas marcado en 0x8C14A22C
 *          (entradas 0-511) y en 0x8C14A230 (512-1023) se copia con
 *          gfx_mem_copy (0x40 bytes); después las dos máscaras a 0.
 * Siempre acaba con las banderas a 0. Devuelve 0. No usa el argumento que le
 * pasa start_render (lo primero que hace es cargar r4 con otra cosa). */
uint32_t gfx_palette_flush(void)
{
    uint32_t i;

    if ((hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) & 1u) != 0u) {
        gfx_pvr_write_reg(GFX_PVR_PAL_RAM_CTRL, hal_mem_read32(GFX_PALETTE_CTRL_VALUE_ADDR));
    }
    if ((hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) & 2u) != 0u) {
        for (i = 0u; i < GFX_PALETTE_ENTRIES; i++) {
            gfx_pvr_write_reg(GFX_PALETTE_RAM_OFFSET + i * 4u,
                              hal_mem_read32(GFX_PALETTE_TABLE_ADDR + i * 4u));
        }
    } else if ((hal_mem_read32(GFX_PALETTE_FLAGS_ADDR) & 4u) != 0u) {
        if (hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR) != 0u) {
            for (i = 0u; i < GFX_PALETTE_GROUPS; i++) {
                if ((gfx_shad_one(i) & hal_mem_read32(GFX_PALETTE_DIRTY_LO_ADDR)) != 0u) {
                    gfx_mem_copy(GFX_PALETTE_RAM_ADDR + i * GFX_PALETTE_GROUP_BYTES,
                                 GFX_PALETTE_TABLE_ADDR + i * GFX_PALETTE_GROUP_BYTES,
                                 GFX_PALETTE_GROUP_BYTES);
                }
            }
        }
        if (hal_mem_read32(GFX_PALETTE_DIRTY_HI_ADDR) != 0u) {
            for (i = 0u; i < GFX_PALETTE_GROUPS; i++) {
                if ((gfx_shad_one(i) & hal_mem_read32(GFX_PALETTE_DIRTY_HI_ADDR)) != 0u) {
                    uint32_t offset = (GFX_PALETTE_ENTRIES / 2u + i * 16u) * 4u;

                    gfx_mem_copy(GFX_PALETTE_RAM_ADDR + offset,
                                 GFX_PALETTE_TABLE_ADDR + offset,
                                 GFX_PALETTE_GROUP_BYTES);
                }
            }
        }
        hal_mem_write32(GFX_PALETTE_DIRTY_LO_ADDR, 0u);
        hal_mem_write32(GFX_PALETTE_DIRTY_HI_ADDR, 0u);
    }
    hal_mem_write32(GFX_PALETTE_FLAGS_ADDR, 0u);
    return 0u;
}

/* Apila una palabra en el buffer de parámetros de niebla. */
static void gfx_fog_pack_push(uint32_t *count, uint32_t value)
{
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_DATA + *count * 4u, value);
    (*count)++;
}

/* 0x8C043A00 | gfx_fog_params_pack | lifted
 *
 * Serializa el bloque de parámetros de niebla `params` (el de `node+0x1CC`)
 * en 0x8C149148: palabras desde `+8` y, al final, su longitud en bytes en
 * `+4`. La primera palabra es `(params[4] & 0xFC300000) | ((params[0] & 0xF)
 * << 22)`; los bits 22, 24 y 25 de esa palabra (los tres bajos de
 * `params[0]` salvo el 1, o sea el 0, el 2 y el 3) deciden qué campos entran:
 *
 *   siempre      [0] cabecera, +8 +0xC +0x10 +0x14 +0x18
 *   bit 25 (=b3) +0x1C, +0x20 salvo con el bit 22, +0x24, +0x28 con el bit 24
 *   si no        +0x24
 *   siempre      +0x2C +0x30 +0x34
 *   bit 25       +0x38, +0x3C salvo con el bit 22, +0x40, +0x44 con el bit 24
 *   si no        +0x40
 *   siempre      +0x48 +0x4C +0x50
 *   bit 25       +0x54, +0x58 salvo con el bit 22, +0x5C, +0x60 con el bit 24
 *   si no        +0x5C
 *
 * Devuelve 0. Los significados de los campos no están mapeados. */
uint32_t gfx_fog_params_pack(uint32_t params)
{
    uint32_t count = 0u;
    uint32_t flags = hal_mem_read32(params);
    uint32_t header = hal_mem_read32(params + 4u);
    int b22;
    int b24;
    int b25;

    header = (header & GFX_FOG_PACK_HEADER_MASK) | ((flags & 0xFu) << 22);
    b22 = (int)((header >> 22) & 1u);
    b24 = (int)((header >> 24) & 1u);
    b25 = (int)((header >> 25) & 1u);

    gfx_fog_pack_push(&count, header);
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x08u));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x0Cu));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x10u));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x14u));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x18u));
    if (b25) {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x1Cu));
        if (!b22) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x20u));
        }
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x24u));
        if (b24) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x28u));
        }
    } else {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x24u));
    }
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x2Cu));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x30u));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x34u));
    if (b25) {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x38u));
        if (!b22) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x3Cu));
        }
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x40u));
        if (b24) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x44u));
        }
    } else {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x40u));
    }
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x48u));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x4Cu));
    gfx_fog_pack_push(&count, hal_mem_read32(params + 0x50u));
    if (b25) {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x54u));
        if (!b22) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x58u));
        }
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x5Cu));
        if (b24) {
            gfx_fog_pack_push(&count, hal_mem_read32(params + 0x60u));
        }
    } else {
        gfx_fog_pack_push(&count, hal_mem_read32(params + 0x5Cu));
    }
    hal_mem_write32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES, count << 2);
    return 0u;
}

/* 0x8C0537E0 | gfx_ctx_set_bg_depth | lifted
 *
 * `shadow+0x0C = depth_bits` (el `float` de profundidad de fondo, por su
 * patrón de 32 bits; es lo que gfx_render_start vuelca a ISP_BACKGND_D).
 * 0xEEEE si el contexto no es válido, 0 si no. */
uint32_t gfx_ctx_set_bg_depth(uint32_t ctx, uint32_t depth_bits)
{
    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    hal_mem_write32(hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW) + GFX_SHADOW_OFF_BG_DEPTH,
                    depth_bits);
    return 0u;
}

/* 0x8C053880 | gfx_pvr_set_cull_val | lifted
 *
 * FPU_CULL_VAL (0x78) = el `float` sin signo (bit 31 a 0). Sólo lee fr4: el
 * pendiente sobre su `r4` queda resuelto. Devuelve 0. */
uint32_t gfx_pvr_set_cull_val(uint32_t float_bits)
{
    gfx_pvr_write_reg(GFX_PVR_FPU_CULL_VAL, float_bits & 0x7FFFFFFFu);
    return 0u;
}

/* 0x8C053840 | gfx_pvr_set_shad_scale | lifted
 *
 * FPU_SHAD_SCALE (0x74) = `(high << 8) | (low & 0xFF)`. Devuelve 0. */
uint32_t gfx_pvr_set_shad_scale(uint32_t high, uint32_t low)
{
    gfx_pvr_write_reg(GFX_PVR_FPU_SHAD_SCALE, (high << 8) | (low & 0xFFu));
    return 0u;
}

/* 0x8C0539E0 | gfx_pvr_set_text_control | lifted
 *
 * TEXT_CONTROL (0xE4) = `(value & 0x3E0) >> 5` (los 5 bits 5-9, con `shad`;
 * el valor es positivo, así que da igual aritmético que lógico). Devuelve 0. */
uint32_t gfx_pvr_set_text_control(uint32_t value)
{
    gfx_pvr_write_reg(GFX_PVR_TEXT_CONTROL, (value & 0x3E0u) >> 5);
    return 0u;
}

/* 0x8C053BC0 | gfx_pvr_set_fog_clamp_max | lifted: FOG_CLAMP_MAX (0xBC) = value. */
uint32_t gfx_pvr_set_fog_clamp_max(uint32_t value)
{
    gfx_pvr_write_reg(GFX_PVR_FOG_CLAMP_MAX, value);
    return 0u;
}

/* 0x8C053BD8 | gfx_pvr_set_fog_clamp_min | lifted: FOG_CLAMP_MIN (0xC0) = value. */
uint32_t gfx_pvr_set_fog_clamp_min(uint32_t value)
{
    gfx_pvr_write_reg(GFX_PVR_FOG_CLAMP_MIN, value);
    return 0u;
}

/* 0x8C0539A0 | gfx_pvr_set_pt_alpha_ref | lifted: PT_ALPHA_REF (0x11C) = value & 0xFF. */
uint32_t gfx_pvr_set_pt_alpha_ref(uint32_t value)
{
    gfx_pvr_write_reg(GFX_PVR_PT_ALPHA_REF, value & 0xFFu);
    return 0u;
}

/* 0x8C053A20 | gfx_ctx_set_y_coeff | lifted
 *
 * `((high & 0xFF) << 8) | (low & 0xFF)` va a la global 0x8C148AE4 y de ahí
 * (se relee) a `shadow+0x28` (el Y_COEFF, 0x118, que vuelca gfx_render_start).
 * 0xEEEE si el contexto no es válido, 0 si no. */
uint32_t gfx_ctx_set_y_coeff(uint32_t ctx, uint32_t low, uint32_t high)
{
    uint32_t shadow;

    if (gfx_ctx_valid(ctx) == 0u) {
        return GFX_CTX_INVALID;
    }
    hal_mem_write32(GFX_Y_COEFF_SHADOW_ADDR, ((high & 0xFFu) << 8) | (low & 0xFFu));
    shadow = hal_mem_read32(ctx + GFX_CTX_OFF_SHADOW);
    hal_mem_write32(shadow + GFX_SHADOW_OFF_Y_COEFF, hal_mem_read32(GFX_Y_COEFF_SHADOW_ADDR));
    return 0u;
}

/* 0x8C043DA0 | gfx_ctx_upload_fog_params | lifted
 *
 * Entrega al contexto los parámetros de niebla que armó gfx_fog_params_pack
 * (0x8C149148): pide un manejador (FUN_8c053278), le pasa los datos y su
 * longitud (FUN_8c053060) y la cabecera al contexto (FUN_8c053220). El valor
 * de retorno del original es el de la última llamada; sus callers lo
 * descartan. */
void gfx_ctx_upload_fog_params(uint32_t ctx)
{
    uint32_t handle = 0u;
    uint32_t bytes;

    FUN_8c053278(ctx, &handle);
    bytes = hal_mem_read32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_BYTES);
    FUN_8c053060(handle, GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_DATA, bytes);
    FUN_8c053220(ctx, hal_mem_read32(GFX_FOG_PACK_ADDR + GFX_FOG_PACK_OFF_DATA));
}

/* 0x8C02809E | gfx_slot_arm_mask | lifted
 *
 * Suma el bit `slot` a la máscara de "clear" de fin de render
 * (0x8C14ABBC), con el flag 0x8C14ABD4 puesto sólo durante la escritura.
 * Con `slot` negativo el bit es 0 (`shad`). Si el modo 0x8C14BDC0 está
 * puesto, alterna el 0/1 de 0x8C14BDBC. */
void gfx_slot_arm_mask(uint32_t slot)
{
    uint32_t bit;

    hal_mem_write32(GFX_EOR_MASK_SET_FLAG_ADDR, 1u);
    bit = gfx_shad_one(slot);
    hal_mem_write32(GFX_EOR_MASK_CLEAR_ADDR,
                    hal_mem_read32(GFX_EOR_MASK_CLEAR_ADDR) | bit);
    hal_mem_write32(GFX_EOR_MASK_SET_FLAG_ADDR, 0u);
    if (hal_mem_read32(GFX_EOR_SKIP_MASKS_ADDR) != 0u) {
        hal_mem_write32(GFX_SLOT_TOGGLE_ADDR,
                        (hal_mem_read32(GFX_SLOT_TOGGLE_ADDR) + 1u) & 1u);
    }
}

/* 0x8C0266A0 | gfx_pvr_read_field | lifted
 *
 * Bit 10 de SPG_STATUS (offset 0x10C): el número de campo en entrelazado.
 * Devuelve 0 o 1. */
uint32_t gfx_pvr_read_field(void)
{
    return (gfx_pvr_read_reg(GFX_PVR_SPG_STATUS) & GFX_SPG_STATUS_FIELDNUM) >> 10;
}

/* 0x8C0282C6 | gfx_vblank_in_handler | lifted
 *
 * Callback de la fuente 0x1D (V Blank-in). Ignora sus dos parámetros y
 * devuelve 0.
 *
 * - Si hay vblank pendiente, baja el contador de diferimiento y sólo cuando
 *   queda NEGATIVO (`cmp/pz` sobre una relectura) procesa la entrada en
 *   curso: tipo de evento 8, bit `+0x24` a una de dos máscaras si está bajo
 *   el umbral (comparación sin signo), `+0x24 = -1` y pendiente a 0.
 * - La entrada en curso se relee de su global en cada uso (tres veces).
 * - Siempre: gfx_render_watchdog, gfx_frame_scheduler_run(1),
 *   gfx_frame_phase_dispatch(1), contador de vblanks + 1.
 */
int32_t gfx_vblank_in_handler(uint32_t p_source_id, uint32_t p_arg)
{
    (void)p_source_id;
    (void)p_arg;

    if (hal_mem_read32(GFX_VBLANK_PENDING_ADDR) != 0u) {
        hal_mem_write32(GFX_VBLANK_DEFER_COUNTER_ADDR,
                        hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) - 1u);
        if ((int32_t)hal_mem_read32(GFX_VBLANK_DEFER_COUNTER_ADDR) < 0) {
            uint32_t bit;

            hal_mem_write32(hal_mem_read32(GFX_VBLANK_CURRENT_ENTRY_ADDR) +
                            GFX_ENTRY_OFF_EVENT_TYPE, 8u);
            bit = hal_mem_read32(hal_mem_read32(GFX_VBLANK_CURRENT_ENTRY_ADDR) +
                                 GFX_ENTRY_OFF_VBLANK_BIT);
            if (bit < hal_mem_read32(GFX_VBLANK_THRESHOLD_ADDR)) {
                gfx_update_event_masks(bit, GFX_VBLANK_MASK_SET_FLAG_ADDR,
                                       GFX_VBLANK_MASK_SET_ADDR,
                                       GFX_VBLANK_MASK_CLEAR_ADDR);
            }
            hal_mem_write32(hal_mem_read32(GFX_VBLANK_CURRENT_ENTRY_ADDR) +
                            GFX_ENTRY_OFF_VBLANK_BIT, 0xFFFFFFFFu);
            hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 0u);
        }
    }

    gfx_render_watchdog();
    gfx_frame_scheduler_run(GFX_PHASE_VBLANK_IN_U);
    gfx_frame_phase_dispatch(GFX_PHASE_VBLANK_IN);
    hal_mem_write32(GFX_VBLANK_COUNTER_ADDR,
                    hal_mem_read32(GFX_VBLANK_COUNTER_ADDR) + 1u);
    return 0;
}

/* 0x8C028396 | gfx_end_of_render_handler | lifted
 *
 * Callback de la fuente 0x14 (End of Render). También lo llama
 * gfx_render_watchdog cuando el render no termina. Ignora sus parámetros y devuelve
 * 0. Sin fin de render pendiente no hace NADA (a diferencia de vblank).
 *
 * - Anillo de 8 tiempos en la tabla de planificación: el índice se
 *   incrementa ANTES de usarlo (se usa el viejo), el slot pasa a
 *   `slot - TCNT0`, y el índice se enmascara con & 7 en una relectura.
 * - Tipo de evento 6. El callback gfx_ctx_set_low3(entry->+0x3C, sched+0x18) se
 *   llama cuando `entry->+0x08` es CERO.
 * - Si el global 0x8C14BDC0 no es cero, se salta umbral, máscaras y el
 *   `+0x20 = -1`. Si no, igual que vblank pero con el bit en `+0x20`.
 * - Guarda la entrada en curso como "última", gfx_frame_scheduler_run(0) y
 *   gfx_frame_phase_dispatch(0).
 */
int32_t gfx_end_of_render_handler(uint32_t p_source_id, uint32_t p_arg)
{
    uint32_t index;
    uint32_t slot;
    uint32_t now;

    (void)p_source_id;
    (void)p_arg;

    if (hal_mem_read32(GFX_EOR_PENDING_ADDR) == 0u) {
        return 0;
    }

    index = hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX, index + 1u);
    slot = GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_TIMES + index * 4u;
    now = hal_mmio_read32(SH4_TMU_TCNT0);
    hal_mem_write32(slot, hal_mem_read32(slot) - now);
    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_EOR_INDEX,
                    hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                   GFX_SCHED_OFF_EOR_INDEX) & 7u);
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 0u);

    hal_mem_write32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                    GFX_ENTRY_OFF_EVENT_TYPE, 6u);
    if (hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                       GFX_ENTRY_OFF_CALLBACK_GATE) == 0u) {
        uint32_t b = hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                    GFX_SCHED_OFF_EOR_ARG);
        uint32_t a = hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                                    GFX_ENTRY_OFF_EOR_ARG);

        gfx_ctx_set_low3(a, b);
    }

    if (hal_mem_read32(GFX_EOR_SKIP_MASKS_ADDR) == 0u) {
        uint32_t bit = hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                                      GFX_ENTRY_OFF_EOR_BIT);

        if (bit < hal_mem_read32(GFX_EOR_THRESHOLD_ADDR)) {
            gfx_update_event_masks(bit, GFX_EOR_MASK_SET_FLAG_ADDR,
                                   GFX_EOR_MASK_SET_ADDR,
                                   GFX_EOR_MASK_CLEAR_ADDR);
        }
        hal_mem_write32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                        GFX_ENTRY_OFF_EOR_BIT, 0xFFFFFFFFu);
    }

    hal_mem_write32(GFX_EOR_LAST_ENTRY_ADDR,
                    hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR));
    gfx_frame_scheduler_run(GFX_PHASE_END_OF_RENDER_U);
    gfx_frame_phase_dispatch(GFX_PHASE_END_OF_RENDER);
    return 0;
}

/* 0x8C028260 | gfx_render_watchdog | lifted
 *
 * Lo llama gfx_vblank_in_handler en cada vblank. Mientras haya un fin de
 * render pendiente, baja un contador; cuando llega a CERO (relectura, `tst`)
 * da el render por colgado:
 *
 * - cuenta el disparo en sched+0x830 (antes de la llamada: la escritura va
 *   en el delay slot del `bsr`),
 * - llama él mismo a gfx_end_of_render_handler (r4/r5 quedan con lo que
 *   hubiera; el handler los ignora),
 * - resetea el núcleo del PVR,
 * - si el período (sched+0x82C) no es 1, llama a FUN_8c041460 con cada una
 *   de las dos entradas de sched+0x7D8 (bucle do-while de 2 vueltas),
 * - recarga el contador con el período.
 *
 * Void: su único caller descarta r0.
 */
void gfx_render_watchdog(void)
{
    uint32_t i;

    if (hal_mem_read32(GFX_EOR_PENDING_ADDR) == 0u) {
        return;
    }
    hal_mem_write32(GFX_WATCHDOG_COUNTER_ADDR,
                    hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) - 1u);
    if (hal_mem_read32(GFX_WATCHDOG_COUNTER_ADDR) != 0u) {
        return;
    }

    hal_mem_write32(GFX_FRAME_SCHEDULE_ADDR + GFX_SCHED_OFF_WATCHDOG_FIRED,
                    hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                   GFX_SCHED_OFF_WATCHDOG_FIRED) + 1u);
    gfx_end_of_render_handler(0u, 0u);
    gfx_pvr_reset_core();

    if (hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                       GFX_SCHED_OFF_WATCHDOG_PERIOD) != 1u) {
        for (i = 0u; i < 8u; i += 4u) {
            FUN_8c041460(hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                        GFX_SCHED_OFF_WATCHDOG_ARGS + i));
        }
    }

    hal_mem_write32(GFX_WATCHDOG_COUNTER_ADDR,
                    hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                   GFX_SCHED_OFF_WATCHDOG_PERIOD));
}

/* 0x8C040700 | gfx_pvr_write_reg | lifted
 *
 * `*(0xA05F8000 + offset) = value; return 1;` La hermana de escritura de
 * gfx_pvr_read_reg, con ~150 call sites indirectos en el driver.
 */
int32_t gfx_pvr_write_reg(uint32_t offset, uint32_t value)
{
    hal_mmio_write32(GFX_PVR_REG_BASE + offset, value);
    return 1;
}

/* 0x8C043D14 | gfx_pvr_reset_core | lifted
 *
 * SOFTRESET = 2 (núcleo) y luego 0. La segunda escritura es un salto de cola
 * (`jmp`), así que devuelve el 1 de gfx_pvr_write_reg.
 */
int32_t gfx_pvr_reset_core(void)
{
    gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 2u);
    return gfx_pvr_write_reg(GFX_PVR_SOFTRESET, 0u);
}

/* 0x8C027F02 | gfx_frame_node_find_head | lifted
 *
 * Primer nodo de la tabla con `+0x00 == 1` (activo) y `+0x0C == 0` (sin
 * anterior): la cabeza de la lista. 0 si no hay. No usa argumentos: el
 * planificador le pasa la fase en r4, pero la pisa en la primera
 * instrucción útil.
 */
uint32_t gfx_frame_node_find_head(void)
{
    uint32_t off;

    for (off = 0u; off < GFX_NODE_TABLE_SIZE; off += GFX_NODE_SIZE) {
        uint32_t node = GFX_NODE_TABLE_ADDR + off;

        if (hal_mem_read32(node + GFX_NODE_OFF_ACTIVE) == 1u &&
            hal_mem_read32(node + GFX_NODE_OFF_PREV) == 0u) {
            return node;
        }
    }
    return 0u;
}

/* Bit `+off` del nodo a su familia de máscaras, si no es -1 y está bajo el
 * umbral. Mismo patrón que los handlers de vblank y fin de render. */
static void gfx_node_release_bit(uint32_t node, uint32_t off, uint32_t threshold,
                                 uint32_t flag, uint32_t set, uint32_t clear)
{
    uint32_t bit;

    if (hal_mem_read32(node + off) == 0xFFFFFFFFu) {
        return;
    }
    bit = hal_mem_read32(node + off);
    if (bit < hal_mem_read32(threshold)) {
        gfx_update_event_masks(bit, flag, set, clear);
    }
}

/* 0x8C028F80 | gfx_frame_node_retire_if_done | lifted
 *
 * Devuelve 1 si el nodo sigue vivo (estado != estado final). Si llegó al
 * final: suelta sus tres bits (`+0x1C` lista, `+0x20` fin de render, `+0x24`
 * vblank) en sus máscaras, lo marca inactivo, lo desenlaza de la lista doble
 * y devuelve 0. Su `next` queda intacto: el planificador lo sigue leyendo.
 * Cada bit se lee dos veces (test de -1 y uso).
 */
int32_t gfx_frame_node_retire_if_done(uint32_t node)
{
    uint32_t prev;
    uint32_t next;
    uint32_t state = hal_mem_read32(node + GFX_NODE_OFF_STATE);

    /* Estado antes que estado final: C no fija el orden entre los operandos
     * de `!=`, y las lecturas son observables. */
    if (state != hal_mem_read32(node + GFX_NODE_OFF_FINAL_STATE)) {
        return 1;
    }

    gfx_node_release_bit(node, GFX_NODE_OFF_LIST_BIT, GFX_LIST_THRESHOLD_ADDR,
                         GFX_LIST_MASK_SET_FLAG_ADDR, GFX_LIST_MASK_SET_ADDR,
                         GFX_LIST_MASK_CLEAR_ADDR);
    gfx_node_release_bit(node, GFX_ENTRY_OFF_EOR_BIT, GFX_EOR_THRESHOLD_ADDR,
                         GFX_EOR_MASK_SET_FLAG_ADDR, GFX_EOR_MASK_SET_ADDR,
                         GFX_EOR_MASK_CLEAR_ADDR);
    gfx_node_release_bit(node, GFX_ENTRY_OFF_VBLANK_BIT, GFX_VBLANK_THRESHOLD_ADDR,
                         GFX_VBLANK_MASK_SET_FLAG_ADDR, GFX_VBLANK_MASK_SET_ADDR,
                         GFX_VBLANK_MASK_CLEAR_ADDR);

    hal_mem_write32(node + GFX_NODE_OFF_ACTIVE, 0u);
    prev = hal_mem_read32(node + GFX_NODE_OFF_PREV);
    next = hal_mem_read32(node + GFX_NODE_OFF_NEXT);
    if (prev != 0u) {
        if (next != 0u) {
            hal_mem_write32(prev + GFX_NODE_OFF_NEXT, next);
            hal_mem_write32(next + GFX_NODE_OFF_PREV, prev);
        } else {
            hal_mem_write32(prev + GFX_NODE_OFF_NEXT, 0u);
        }
    } else if (next != 0u) {
        hal_mem_write32(next + GFX_NODE_OFF_PREV, 0u);
    }
    return 0;
}

/* 0x8C0296A0 | gfx_frame_node_arm_vblank | lifted
 *
 * Nodo en estado 6 (render terminado): arma el vblank. Vblank pendiente,
 * contador de diferimiento = `+0x2C`, el nodo pasa a ser la entrada en curso
 * de vblank, `0x8C14BD9C = +0x28`, estado 7. Luego, según dos modos de la
 * tabla de planificación, gfx_fb_set_sof(+0x40, +0x40) o gfx_fb_set_sof(+0x40, 0)
 * o nada; y si sched+0x93C estaba puesto, lo baja y llama a gfx_display_update(0).
 * Devuelve 0.
 */
int32_t gfx_frame_node_arm_vblank(uint32_t node)
{
    uint32_t sched = GFX_FRAME_SCHEDULE_ADDR;

    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 1u);
    hal_mem_write32(GFX_VBLANK_DEFER_COUNTER_ADDR,
                    hal_mem_read32(node + GFX_NODE_OFF_VBLANK_DEFER));
    hal_mem_write32(GFX_VBLANK_CURRENT_ENTRY_ADDR, node);
    hal_mem_write32(GFX_VBLANK_ARG_ADDR,
                    hal_mem_read32(node + GFX_NODE_OFF_VBLANK_ARG));
    hal_mem_write32(node + GFX_NODE_OFF_STATE, 7u);

    if (hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_MODE_A) != 0u) {
        uint32_t arg = hal_mem_read32(node + GFX_NODE_OFF_PRESENT_ARG);

        gfx_fb_set_sof(arg, arg);
    } else if (hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_MODE_B) == 0u) {
        gfx_fb_set_sof(hal_mem_read32(node + GFX_NODE_OFF_PRESENT_ARG), 0u);
    }

    if (hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_REFRESH) != 0u) {
        hal_mem_write32(sched + GFX_SCHED_OFF_PRESENT_REFRESH, 0u);
        gfx_display_update(0u);
    }
    return 0;
}

/* 0x8C0298A0 | gfx_frame_scheduler_run | lifted
 *
 * El planificador del pipeline de frame. Lo llaman los handlers de fin de
 * render (fase 0) y vblank (fase 1). Devuelve 0.
 *
 * Sin cabeza de lista no hace nada (ni toca SR). Si la hay, con IMASK=0xF
 * (dos lecturas de SR al entrar, una al salir) recorre los nodos; a los que
 * siguen vivos y no tienen el bit 0 del estado, los despacha por estado:
 *
 *   2 -> gfx_frame_node_submit_lists
 *   4 -> gfx_frame_node_start_render, si (+0x38 == 0 o fase == 1) y no hay fin de render
 *        pendiente; si devuelve 0, cuenta como despachado
 *   6 -> gfx_frame_node_arm_vblank, si no hay vblank pendiente y fase != 0
 *
 * El siguiente se lee DESPUÉS de procesar el nodo. Al final,
 * gfx_frame_scheduler_finish(fase, despachado).
 */
int32_t gfx_frame_scheduler_run(uint32_t phase)
{
    uint32_t node = gfx_frame_node_find_head();
    uint32_t saved_imask;
    uint32_t dispatched = 0u;

    if (node == 0u) {
        return 0;
    }

    saved_imask = (hal_sh4_read_sr() >> 4) & 0xFu;
    hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | 0xF0u);

    do {
        if (gfx_frame_node_retire_if_done(node) != 0 &&
            (hal_mem_read32(node + GFX_NODE_OFF_STATE) & 1u) == 0u) {
            switch (hal_mem_read32(node + GFX_NODE_OFF_STATE)) {
            case 2u:
                gfx_frame_node_submit_lists(node);
                break;
            case 4u:
                if ((hal_mem_read32(node + GFX_NODE_OFF_WAIT_EOR) == 0u ||
                     phase == 1u) &&
                    hal_mem_read32(GFX_EOR_PENDING_ADDR) == 0u &&
                    gfx_frame_node_start_render(node) == 0) {
                    dispatched = 1u;
                }
                break;
            case 6u:
                if (hal_mem_read32(GFX_VBLANK_PENDING_ADDR) == 0u && phase != 0u) {
                    gfx_frame_node_arm_vblank(node);
                }
                break;
            default:
                break;
            }
        }
        node = hal_mem_read32(node + GFX_NODE_OFF_NEXT);
    } while (node != 0u);

    gfx_frame_scheduler_finish(phase, dispatched);
    hal_sh4_write_sr((hal_sh4_read_sr() & 0xFFFFFF0Fu) | ((saved_imask & 0xFu) << 4));
    return 0;
}

/* 0x8C0290A0 | gfx_frame_node_submit_lists | lifted
 *
 * Nodo en estado 2: reserva un slot y encola sus listas de display. Devuelve
 * 0 siempre.
 *
 * 1. slot = gfx_slot_alloc(); con -1 no hace nada más. gfx_slot_arm_mask(slot);
 *    `+0x3C = 0x8C14BD60[slot]`, `+0x20 = slot`, estado 3.
 * 2. Para cada lista (el contador 0x8C14BDA8 se relee en cada vuelta), el
 *    tipo más alto presente entre los bits 4..0 de `+0x184[lista]` (la
 *    máscara se relee por cada bit probado) va a un array local.
 * 3. 0x8C14AB6C = TCNT0.
 * 4. Para cada lista y cada tipo 0..4 presente (máscara releída por tipo):
 *    marca de inicio (1 en el primer tipo de la lista 0, 2 en el primer tipo
 *    de las demás, 0 en el resto), manejador = FUN_8c025f00(0), y
 *    gfx_ta_list_desc_init(h, +0x3C, gfx_dma_src_translate(node[0x44+20l+4t]),
 *    node[0xE4+20l+4t], marca, 1 << t). En el último tipo de la lista,
 *    callback de fin (0x8C02848E si es la última lista, 0x8C028920 si no) y
 *    FUN_8c043ea0(h, lista). Siempre FUN_8c026640(h).
 *
 * Los cinco tipos coinciden con las cinco listas del TA (opaca, volumen
 * opaco, translúcida, volumen translúcido, punch-through). El array local
 * tiene sitio para 8 listas en el marco del original; con más, el original
 * escribiría encima de sus registros guardados. Aquí se detiene la máquina.
 */
int32_t gfx_frame_node_submit_lists(uint32_t node)
{
    uint32_t last_type[GFX_LIST_MAX];
    uint32_t slot;
    uint32_t list;

    slot = (uint32_t)gfx_slot_alloc();
    if (slot == 0xFFFFFFFFu) {
        return 0;
    }
    gfx_slot_arm_mask(slot);
    hal_mem_write32(node + GFX_NODE_OFF_SLOT_VALUE,
                    hal_mem_read32(GFX_SLOT_TABLE_ADDR + slot * 4u));
    hal_mem_write32(node + GFX_NODE_OFF_SLOT, slot);
    hal_mem_write32(node + GFX_NODE_OFF_STATE, 3u);

    for (list = 0u; list < hal_mem_read32(GFX_LIST_COUNT_ADDR); list++) {
        int32_t type;

        for (type = 4; type >= 0; type--) {
            if ((hal_mem_read32(node + GFX_NODE_OFF_LIST_TYPES + list * 4u) &
                 (1u << type)) != 0u) {
                if (list >= GFX_LIST_MAX) {
                    hal_sh4_halt();   /* el original pisaría su marco */
                }
                last_type[list] = (uint32_t)type;
                break;
            }
        }
    }

    hal_mem_write32(GFX_SUBMIT_TIME_ADDR, hal_mmio_read32(SH4_TMU_TCNT0));

    for (list = 0u; list < hal_mem_read32(GFX_LIST_COUNT_ADDR); list++) {
        int first = 1;
        uint32_t type;

        for (type = 0u; type < GFX_LIST_TYPES_PER_LIST; type++) {
            uint32_t mark;
            uint32_t h;
            uint32_t arg_b;
            uint32_t translated;
            uint32_t field = list * 20u + type * 4u;

            if ((hal_mem_read32(node + GFX_NODE_OFF_LIST_TYPES + list * 4u) &
                 (1u << type)) == 0u) {
                continue;
            }
            if (first) {
                mark = list != 0u ? 2u : 1u;
                first = 0;
            } else {
                mark = 0u;
            }
            h = gfx_ta_desc_alloc(0u);
            arg_b = hal_mem_read32(node + GFX_NODE_OFF_LIST_ARG_B + field);
            translated = gfx_dma_src_translate(
                hal_mem_read32(node + GFX_NODE_OFF_LIST_ARG_A + field));
            gfx_ta_list_desc_init(h, hal_mem_read32(node + GFX_NODE_OFF_SLOT_VALUE),
                         translated, arg_b, mark, 1u << type);
            if (type == last_type[list]) {
                if (list == hal_mem_read32(GFX_LIST_COUNT_ADDR) - 1u) {
                    gfx_ta_desc_set_callback(h, GFX_LIST_END_CB_LAST);
                } else {
                    gfx_ta_desc_set_callback(h, GFX_LIST_END_CB_OTHER);
                }
                gfx_ta_desc_set_list(h, list);
            }
            gfx_ta_desc_submit(h);
        }
    }
    return 0;
}

/* 0x8C029740 | gfx_frame_scheduler_finish | lifted
 *
 * Cierre de gfx_frame_scheduler_run. Sólo actúa con el modo 0x8C14BDC0
 * puesto (el mismo que hace a gfx_end_of_render_handler saltarse sus
 * máscaras) y fuera de la fase 0: son las máscaras que el handler no tocó.
 *
 * - Si se despachó algo: el bit `+0x20` de la última entrada de fin de
 *   render a la familia de fin de render (si está bajo el umbral, sin signo)
 *   y `+0x20 = -1`.
 * - Si no, y no hay fin de render pendiente pero sí entrada en curso: su bit
 *   `+0x24` (salvo -1) a la familia de vblank y `+0x24 = -1`; luego un bit
 *   que alterna 2/3 (`((+0x28 + 1) & 1) + 2`) también a vblank;
 *   `0x8C14BD9C = -1`, `+0x28 =` ese bit, vblank pendiente a 0, y salto de
 *   cola a FUN_8c029360 con la entrada en curso.
 *
 * Las globales se releen en cada uso. Void: el r0 (el del salto de cola, o
 * lo que hubiera) lo descarta su único caller.
 */
void gfx_frame_scheduler_finish(uint32_t phase, uint32_t dispatched)
{
    uint32_t alt;

    if (hal_mem_read32(GFX_EOR_SKIP_MASKS_ADDR) == 0u || phase == 0u) {
        return;
    }

    if (dispatched != 0u) {
        uint32_t bit;

        if (hal_mem_read32(GFX_EOR_LAST_ENTRY_ADDR) == 0u) {
            return;
        }
        bit = hal_mem_read32(hal_mem_read32(GFX_EOR_LAST_ENTRY_ADDR) +
                             GFX_ENTRY_OFF_EOR_BIT);
        if (bit < hal_mem_read32(GFX_EOR_THRESHOLD_ADDR)) {
            gfx_update_event_masks(bit, GFX_EOR_MASK_SET_FLAG_ADDR,
                                   GFX_EOR_MASK_SET_ADDR,
                                   GFX_EOR_MASK_CLEAR_ADDR);
        }
        hal_mem_write32(hal_mem_read32(GFX_EOR_LAST_ENTRY_ADDR) +
                        GFX_ENTRY_OFF_EOR_BIT, 0xFFFFFFFFu);
        return;
    }

    if (hal_mem_read32(GFX_EOR_PENDING_ADDR) != 0u ||
        hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) == 0u) {
        return;
    }

    if (hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                       GFX_ENTRY_OFF_VBLANK_BIT) != 0xFFFFFFFFu) {
        uint32_t bit = hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                                      GFX_ENTRY_OFF_VBLANK_BIT);

        if (bit < hal_mem_read32(GFX_VBLANK_THRESHOLD_ADDR)) {
            gfx_update_event_masks(bit, GFX_VBLANK_MASK_SET_FLAG_ADDR,
                                   GFX_VBLANK_MASK_SET_ADDR,
                                   GFX_VBLANK_MASK_CLEAR_ADDR);
        }
        hal_mem_write32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                        GFX_ENTRY_OFF_VBLANK_BIT, 0xFFFFFFFFu);
    }
    alt = ((hal_mem_read32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                           GFX_ENTRY_OFF_ALT_BIT) + 1u) & 1u) + 2u;
    if (alt < hal_mem_read32(GFX_VBLANK_THRESHOLD_ADDR)) {
        gfx_update_event_masks(alt, GFX_VBLANK_MASK_SET_FLAG_ADDR,
                               GFX_VBLANK_MASK_SET_ADDR,
                               GFX_VBLANK_MASK_CLEAR_ADDR);
    }
    hal_mem_write32(GFX_VBLANK_ARG_ADDR, 0xFFFFFFFFu);
    hal_mem_write32(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR) +
                    GFX_ENTRY_OFF_ALT_BIT, alt);
    hal_mem_write32(GFX_VBLANK_PENDING_ADDR, 0u);
    gfx_frame_node_start_render(hal_mem_read32(GFX_EOR_CURRENT_ENTRY_ADDR));
}

/* sched[0x914 + sched[0x938] * 4] = TCNT0: marca de tiempo en el anillo de
 * gfx_end_of_render_handler, en el slot actual (índice leído, sin tocarlo). */
static void gfx_sched_stamp_eor_slot(void)
{
    uint32_t sched = GFX_FRAME_SCHEDULE_ADDR;
    uint32_t slot = sched + GFX_SCHED_OFF_EOR_TIMES +
                    hal_mem_read32(sched + GFX_SCHED_OFF_EOR_INDEX) * 4u;

    hal_mem_write32(slot, hal_mmio_read32(SH4_TMU_TCNT0));
}

/* El nodo pasa a esperar su fin de render: entrada en curso, pendiente,
 * estado 5 y watchdog cargado con el período (+ extra). */
static void gfx_node_await_eor(uint32_t node, uint32_t extra)
{
    hal_mem_write32(GFX_EOR_CURRENT_ENTRY_ADDR, node);
    hal_mem_write32(GFX_EOR_PENDING_ADDR, 1u);
    hal_mem_write32(node + GFX_NODE_OFF_STATE, 5u);
    hal_mem_write32(GFX_WATCHDOG_COUNTER_ADDR,
                    hal_mem_read32(GFX_FRAME_SCHEDULE_ADDR +
                                   GFX_SCHED_OFF_WATCHDOG_PERIOD) + extra);
}

/* 0x8C029360 | gfx_frame_node_start_render | lifted
 *
 * Nodo en estado 4: arranca su render. Devuelve 0 si lo arrancó (el nodo
 * queda en estado 5 esperando el fin de render) y 0xEEEE si no; el
 * planificador cuenta el 0 como "despachado".
 *
 * Prefijo: gfx_palette_flush(), gfx_fog_flush(). Si `+0x1C8`: bit 0 de
 * 0x8C14BDC4 a 1, copia (de bits, vía fmov.s) `+0x1E4` a 0x8C14BDC4+0x10,
 * gfx_fog_params_pack(node + 0x1CC), bit 0 de +0x08 y +0x0C a 1, y bit 0 de +0 a 0.
 *
 * Camino A (`+0x08` != 0): con el umbral de vblank distinto de 1, no arranca
 * si gfx_vblank_slot_busy(+0x28) != 0 o si 0x8C14BD9C == +0x28. Si arranca: reset
 * del núcleo del PVR si el período es 1; `+0x40 = 0x8C14BD68[+0x28]`,
 * `+0x24 = +0x28`; (umbral != 1) flag de vblank a 1, bit `+0x24` OR en la
 * máscara de clear de vblank, flag a 0; la cadena de configuración; con
 * `+0x08 == 2` y el modo B apagado, sched+0x828 = node + 0x1B4 y
 * gfx_ctx_set_callback(+0x3C, 0x8C0292E0) y FUN_8c04108a(+0x3C); refresco si modo B;
 * FUN_8c047760; marca de tiempo; con modo A, un id de gfx_pvr_read_field va a
 * 0x8C14BD78[+0x28] y a `+0x34`; FUN_8c0444e0; y a esperar el fin de render.
 *
 * Camino B (`+0x08` == 0): reset si período 1; con p = `+0x40`, la cadena
 * con los tamaños de p; marca de tiempo; FUN_8c0443e0 con 0x8C14BDC4+0x78 o
 * p+0xC según el bit 25 de p+0x18; y a esperar con período + 10.
 *
 * Cada campo del nodo se lee en cada uso, en el orden del ASM (los
 * argumentos de cada llamada se leen de derecha a izquierda salvo donde se
 * indica).
 *
 * (Las dos llamadas que esta nota decía sin argumentos claros, FUN_8c0452e0 y
 * FUN_8c0266a0, ya están levantadas: gfx_fog_flush y gfx_pvr_read_field no
 * toman ninguno.)
 */
int32_t gfx_frame_node_start_render(uint32_t node)
{
    uint32_t sched = GFX_FRAME_SCHEDULE_ADDR;
    uint32_t rs = GFX_RENDER_STATE_ADDR;
    uint32_t a;
    uint32_t b;
    uint32_t c;

    gfx_palette_flush();
    gfx_fog_flush();

    if (hal_mem_read32(node + GFX_NODE_OFF_FOG_FLAG) != 0u) {
        uint32_t off;

        hal_mem_write32(rs, hal_mem_read32(rs) | 1u);
        hal_mem_write32(rs + 0x10u, hal_mem_read32(node + GFX_NODE_OFF_FOG_FLOAT));
        gfx_fog_params_pack(node + GFX_NODE_OFF_FOG_ARG);
        for (off = 0u; off < 8u; off += 4u) {
            hal_mem_write32(rs + 8u + off, hal_mem_read32(rs + 8u + off) | 1u);
        }
        hal_mem_write32(rs, hal_mem_read32(rs) & 0xFFFFFFFEu);
    }

    if (hal_mem_read32(node + GFX_NODE_OFF_MODE) != 0u) {
        /* --- Camino A --- */
        if (hal_mem_read32(GFX_VBLANK_THRESHOLD_ADDR) != 1u) {
            if (gfx_vblank_slot_busy((int32_t)hal_mem_read32(node + GFX_ENTRY_OFF_ALT_BIT)) != 0) {
                return (int32_t)GFX_START_RENDER_NOT_STARTED;
            }
            a = hal_mem_read32(node + GFX_ENTRY_OFF_ALT_BIT);
            if (hal_mem_read32(GFX_VBLANK_ARG_ADDR) == a) {
                return (int32_t)GFX_START_RENDER_NOT_STARTED;
            }
        }
        if (hal_mem_read32(sched + GFX_SCHED_OFF_WATCHDOG_PERIOD) == 1u) {
            gfx_pvr_reset_core();
        }
        hal_mem_write32(node + GFX_NODE_OFF_RENDER_TABLE,
                        hal_mem_read32(GFX_RENDER_TABLE_ADDR +
                                       hal_mem_read32(node + GFX_ENTRY_OFF_ALT_BIT) * 4u));
        hal_mem_write32(node + GFX_ENTRY_OFF_VBLANK_BIT,
                        hal_mem_read32(node + GFX_ENTRY_OFF_ALT_BIT));
        if (hal_mem_read32(GFX_VBLANK_THRESHOLD_ADDR) != 1u) {
            uint32_t bit = hal_mem_read32(node + GFX_ENTRY_OFF_VBLANK_BIT);

            hal_mem_write32(GFX_VBLANK_MASK_SET_FLAG_ADDR, 1u);
            hal_mem_write32(GFX_VBLANK_MASK_CLEAR_ADDR,
                            hal_mem_read32(GFX_VBLANK_MASK_CLEAR_ADDR) |
                            gfx_shad_one(bit));
            hal_mem_write32(GFX_VBLANK_MASK_SET_FLAG_ADDR, 0u);
        }

        b = hal_mem_read32(node + GFX_NODE_OFF_CFG_30);
        gfx_ctx_set_bit3(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b);
        c = hal_mem_read32(node + GFX_NODE_OFF_CFG_1AC);
        b = hal_mem_read32(node + GFX_NODE_OFF_CFG_1A4);
        gfx_ctx_set_pair_a(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b, c - 1u);
        c = hal_mem_read32(node + GFX_NODE_OFF_CFG_1B0);
        b = hal_mem_read32(node + GFX_NODE_OFF_CFG_1A8);
        gfx_ctx_set_pair_b(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b, c - 1u);

        if (hal_mem_read32(node + GFX_NODE_OFF_MODE) == 2u &&
            hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_MODE_B) == 0u) {
            hal_mem_write32(sched + GFX_SCHED_OFF_MODE_2_ARG,
                            node + GFX_NODE_OFF_CFG_1B4);
            gfx_ctx_set_callback(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG),
                         GFX_MODE2_CALLBACK);
            FUN_8c04108a(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG));
        }

        if (hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_MODE_B) != 0u &&
            hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_REFRESH) != 0u) {
            hal_mem_write32(sched + GFX_SCHED_OFF_PRESENT_REFRESH, 0u);
            gfx_display_update(0u);
        }

        b = hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG);
        gfx_render_state_apply(hal_mem_read32(node + GFX_NODE_OFF_SLOT), b);
        gfx_sched_stamp_eor_slot();

        if (hal_mem_read32(sched + GFX_SCHED_OFF_PRESENT_MODE_A) != 0u) {
            uint32_t id_slot = GFX_RENDER_ID_TABLE_ADDR +
                               hal_mem_read32(node + GFX_ENTRY_OFF_ALT_BIT) * 4u;
            uint32_t id = gfx_pvr_read_field();

            hal_mem_write32(id_slot, id);
            hal_mem_write32(node + GFX_NODE_OFF_RENDER_ID, id);
            gfx_ctx_set_mode(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), id);
        }

        b = hal_mem_read32(node + GFX_NODE_OFF_RENDER_TABLE);
        gfx_render_start(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b);
        gfx_node_await_eor(node, 0u);
        return 0;
    }

    /* --- Camino B --- */
    {
        uint32_t p;
        uint32_t size_10;
        uint32_t arg;

        if (hal_mem_read32(sched + GFX_SCHED_OFF_WATCHDOG_PERIOD) == 1u) {
            gfx_pvr_reset_core();
        }
        b = hal_mem_read32(node + GFX_NODE_OFF_CFG_30);
        p = hal_mem_read32(node + GFX_NODE_OFF_RENDER_TABLE);
        gfx_ctx_set_bit3(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b);
        size_10 = hal_mem_read32(p + 0x10u) - 1u;
        c = hal_mem_read32(p + 0x0Cu);
        gfx_ctx_set_pair_a(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), 0u, c - 1u);
        gfx_ctx_set_pair_b(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), 0u, size_10);
        b = hal_mem_read32(node + GFX_NODE_OFF_CFG_1C4);
        gfx_ctx_set_low3(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b);
        b = hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG);
        gfx_render_state_apply(hal_mem_read32(node + GFX_NODE_OFF_SLOT), b);
        gfx_ctx_set_low16(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), 0u);
        gfx_sched_stamp_eor_slot();

        {
            uint32_t flags = hal_mem_read32(p + 0x18u);

            b = hal_mem_read32(p + 0x1Cu);
            if ((flags & 0x02000000u) != 0u) {
                arg = hal_mem_read32(rs + 0x78u);
            } else {
                arg = hal_mem_read32(p + 0x0Cu);
            }
        }
        gfx_render_start_at(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b, arg);
        b = hal_mem_read32(sched + GFX_SCHED_OFF_RENDER_ARG);
        gfx_ctx_set_low16(hal_mem_read32(node + GFX_ENTRY_OFF_EOR_ARG), b);
        gfx_node_await_eor(node, 10u);
        return 0;
    }
}

/* 0x8C044100 | gfx_ta_list_desc_init | lifted
 *
 * Rellena un descriptor de transferencia (el mismo que consume
 * gfx_list_transfer_complete) para enviar una lista de display al TA por el
 * canal 2 del DMAC. Devuelve 0.
 *
 *   +0x30 = count (el +0x3C del nodo), +0x10 = origen, +0x14 = 0x10000000
 *   (FIFO del TA), +0x0C = longitud, +0x08 = estado (la marca 0/1/2),
 *   +0x04 = 9 (bit 3: ch2-DMA), +0x1C = tipo | 0x8000, +0x1E = 0.
 *
 * La máscara esperada pide dos avisos: el fin del ch2-DMA (0x8000) y el fin
 * de la lista de ese tipo en el TA (1, 2, 4, 8 o 0x10). Los dos últimos
 * argumentos llegan por la pila; del sexto sólo se leen 16 bits (`mov.w`).
 * Orden de escrituras del ASM: +0x30, +0x10, +0x14, +0x0C, +0x08, +0x04,
 * +0x1C, +0x1E.
 */
int32_t gfx_ta_list_desc_init(uint32_t desc, uint32_t count, uint32_t src,
                              uint32_t length, uint32_t state,
                              uint32_t type_bit)
{
    hal_mem_write32(desc + GFX_XFER_OFF_COUNT, count);
    hal_mem_write32(desc + GFX_XFER_OFF_SRC, src);
    hal_mem_write32(desc + GFX_XFER_OFF_DST, GFX_TA_FIFO_ADDR);
    hal_mem_write32(desc + GFX_XFER_OFF_LENGTH, length);
    hal_mem_write32(desc + GFX_XFER_OFF_STATE, state);
    hal_mem_write32(desc + GFX_XFER_OFF_FLAGS, GFX_XFER_FLAGS_TA_LIST);
    hal_mem_write16(desc + GFX_XFER_OFF_EXPECTED,
                    (uint16_t)((uint16_t)type_bit | GFX_XFER_DONE_CH2_DMA));
    hal_mem_write16(desc + GFX_XFER_OFF_DONE, 0u);
    return 0;
}
