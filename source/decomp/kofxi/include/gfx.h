/*
 * gfx.h — driver de gráficos (PVR2/Holly): los callbacks de IRQ y el
 * despachador por fase de frame.
 *
 * Contexto: el cuarto eslabón de la cadena de interrupciones. El hardware
 * levanta una de las 14 fuentes gráficas, `irq_dispatch_trampoline` decodifica
 * el nivel, `registry_dispatch_category` recorre la categoría,
 * `gfx_irq_handler` hace el ACK y llama al callback por fuente — y esos
 * callbacks son lo que hay aquí.
 *
 * De las 14 fuentes, cuatro son "eventos de frame" (end-of-render, vblank-in,
 * hblank-in, hazard-strip) y las cuatro terminan llamando a la MISMA función,
 * `gfx_frame_phase_dispatch`, con un id de fase distinto. Ese es el quinto
 * nivel de indirección: `gfx_irq_handler` despacha por *fuente de hardware*,
 * éste por *fase lógica del frame*.
 *
 * Análisis completo: docs/decomp/kofxi/gfx.md
 */
#ifndef KOFXI_GFX_H
#define KOFXI_GFX_H

#include <stdint.h>

/*
 * Tabla de callbacks por fase de frame, en memoria del guest. Son parejas
 * {dirección de función, argumento} de 8 bytes.
 *
 * La dirección es una CONSTANTE del pool de literales del original
 * (`mov.l 0x8C043CE0,r3` carga el long que hay en 0x8C043CE0, que vale
 * 0x8C148E74), no una global que se relea en cada llamada. Por eso está aquí
 * como `#define` y no como lectura por hal_mem: quien cambie la tabla cambia
 * su CONTENIDO, nunca su dirección.
 *
 * 0x8C148E74 cae en BSS, fuera de la imagen cargada (0x8C010000–0x8C13281F):
 * en la imagen estática solo se ven ceros y se rellena durante el arranque,
 * igual que la tabla de callbacks de `gfx_irq_handler` y que las listas del
 * registro. Leída en flycast en un boot real tiene al menos 6 entradas
 * pobladas, ninguna NULL (ver gfx.md § La tabla de fases).
 */
#define GFX_FRAME_PHASE_TABLE_ADDR 0x8C148E74u
#define GFX_FRAME_PHASE_ENTRY_SIZE 0x08u
#define GFX_FRAME_PHASE_OFF_PFN    0x00u
#define GFX_FRAME_PHASE_OFF_ARG    0x04u

/* Ids de fase que usa cada handler de IRQ. Ver gfx.md § El patrón común. */
#define GFX_PHASE_END_OF_RENDER 0
#define GFX_PHASE_VBLANK_IN     1
#define GFX_PHASE_HBLANK_IN     2
#define GFX_PHASE_HAZARD_STRIP  4

/*
 * Estado de gfx_irq_handler, en memoria del guest. La base es una constante
 * del pool (`0x8C042B80`), igual que la de la tabla de fases.
 *
 *  +0x04        fuente en curso: 15 al entrar, luego el source_id; se
 *               restaura al salir (anidamiento de interrupciones)
 *  +0x30 + id*16  entrada de callback por fuente: {pfn, ?, arg, índice}
 *
 * La tabla de ACK sí está en la imagen (datos estáticos): 16 entradas de
 * 8 bytes {registro, bits} para las fuentes 0x10..0x1F.
 */
#define GFX_IRQ_STATE_ADDR         0x8C148EF4u
#define GFX_IRQ_OFF_CURRENT        0x04u
#define GFX_IRQ_OFF_CALLBACKS      0x30u
#define GFX_IRQ_CALLBACK_SIZE      0x10u
#define GFX_IRQ_CB_OFF_PFN         0x00u
#define GFX_IRQ_CB_OFF_ARG         0x08u
#define GFX_IRQ_ACK_TABLE_ADDR     0x8C121E84u
#define GFX_IRQ_LAST_SOURCE_ADDR   0x8C149144u  /* g_gfx_irq_last_source */

/* Estado central del TA (GfxTaState). Ver gfx.md § Struct GfxTaState. */
#define GFX_TA_STATE_ADDR          0x8C15CA80u
#define GFX_TA_OFF_NEXT_ID         0x04u  /* siguiente id de descriptor (1 .. 0x7FFFFFFF) */
#define GFX_TA_OFF_BUILD_DEPTH     0x08u  /* descriptores en construcción; >0 = IMASK=0xF */
#define GFX_TA_OFF_SAVED_IMASK     0x0Cu  /* IMASK al abrir la sección crítica */
#define GFX_TA_OFF_PFN_OBJ_OVF     0x10u
#define GFX_TA_OFF_PFN_PARAM_OVF   0x14u
#define GFX_TA_OFF_TA_DESCRIPTOR   0x1Cu
#define GFX_TA_OFF_PVR_DESCRIPTOR  0x18u
/* Tres anillos de 32 entradas: {pendientes (s16), cabeza (u16), activo}. */
#define GFX_TA_OFF_ACTIVE_0        0x20u
#define GFX_TA_OFF_HEAD_0          0x2Eu
#define GFX_TA_OFF_PENDING_0       0x30u
/* Por anillo (0, 1, 2), a paso 6: índice de asignación en `+0x2C` y
 * pendientes en `+0x30`. Cada anillo son 32 descriptores de 0x40 bytes;
 * el 0 empieza en `+0x40` y los siguientes a paso 0x800. */
#define GFX_TA_OFF_ALLOC_0         0x2Cu
#define GFX_TA_RING_STRIDE         6u
#define GFX_TA_RING_COUNT          3u
#define GFX_TA_RING_SIZE           32u
#define GFX_TA_RING_BASE_OFF       0x40u
#define GFX_TA_RING_BYTES          0x800u
#define GFX_TA_DESC_SIZE           0x40u
#define GFX_TA_ACTIVE_STRIDE       4u   /* activos en +0x20/+0x24/+0x28 */
#define GFX_TA_XFER_BUSY           0x102u  /* lo que devuelve el planificador con la sección abierta */
#define GFX_XFER_IN_FLIGHT         3u   /* estado (+0x28) de un descriptor ya arrancado */
#define GFX_TA_DESC_ID_LIMIT       0x80000000u

/*
 * Descriptor de transferencia que consume gfx_list_transfer_complete. Sólo
 * offsets: el significado de varios campos es de confianza M/B (gfx.md).
 */
#define GFX_XFER_OFF_FLAGS         0x04u  /* bit 3: canal 2 del DMAC; si no, PVR-DMA */
#define GFX_XFER_OFF_STATE         0x08u  /* 4 = hay transferencias encoladas */
#define GFX_XFER_OFF_LENGTH        0x0Cu
#define GFX_XFER_OFF_SRC           0x10u
#define GFX_XFER_OFF_DST           0x14u
#define GFX_XFER_OFF_CALLBACK      0x18u  /* opcional, recibe el descriptor */
#define GFX_XFER_OFF_EXPECTED      0x1Cu  /* u16: máscara de fuentes esperadas */
#define GFX_XFER_OFF_DONE          0x1Eu  /* u16: fuentes que ya avisaron */
#define GFX_XFER_OFF_ID            0x00u  /* id de asignación, nunca 0 */
#define GFX_XFER_OFF_ALLOC_RING    0x20u  /* anillo del que salió */
#define GFX_XFER_MODE_YUV          3u   /* gfx_ta_xfer_start: reinicia el TA y carga la conversión YUV */
#define GFX_XFER_OFF_LIST          0x2Cu  /* índice de lista (lo pone gfx_ta_desc_set_list) */
#define GFX_XFER_OFF_RING          0x20u  /* 0/1/2: anillo de GfxTaState */
#define GFX_XFER_OFF_TIME          0x24u  /* TCNT0 al empezar; luego lo transcurrido */
#define GFX_XFER_OFF_UNK_28        0x28u
#define GFX_XFER_OFF_COUNT         0x30u  /* transferencias que quedan (y arg de captura) */
#define GFX_XFER_OFF_SRC_STEP      0x34u
#define GFX_XFER_OFF_DST_STEP      0x38u
#define GFX_XFER_OFF_PVR_DIR       0x3Cu
#define GFX_XFER_OFF_TA_ITP        0x40u  /* los escribe gfx_ta_capture_pointers */
#define GFX_XFER_OFF_TA_NEXT_OPB   0x44u

/* Base de los registros del PVR que lee gfx_pvr_read_reg. */
#define GFX_PVR_REG_BASE           0xA05F8000u
#define GFX_PVR_SOFTRESET          0x008u  /* bit 0 TA, bit 1 núcleo, bit 2 SDRAM */
#define GFX_PVR_SPG_STATUS         0x10Cu
#define GFX_SPG_STATUS_FIELDNUM    0x400u
#define GFX_PVR_TA_NEXT_OPB        0x134u
#define GFX_PVR_TA_YUV_TEX_BASE    0x148u
#define GFX_PVR_TA_YUV_TEX_CTRL    0x14Cu
#define GFX_PVR_TA_ITP_CURRENT     0x138u

/*
 * Globals de los handlers de vblank y fin de render (gfx.md § Cambios
 * aplicados en Ghidra tiene el par húngaro/snake_case de cada uno).
 */
#define GFX_VBLANK_PENDING_ADDR       0x8C14BD98u
#define GFX_VBLANK_DEFER_COUNTER_ADDR 0x8C14BDA4u  /* int32 */
#define GFX_VBLANK_CURRENT_ENTRY_ADDR 0x8C14BDA0u
#define GFX_VBLANK_THRESHOLD_ADDR     0x8C14ABB4u
#define GFX_VBLANK_MASK_SET_FLAG_ADDR 0x8C14ABD8u
#define GFX_VBLANK_MASK_SET_ADDR      0x8C14ABCCu
#define GFX_VBLANK_MASK_CLEAR_ADDR    0x8C14ABC0u
#define GFX_VBLANK_COUNTER_ADDR       0x8C14AB78u
#define GFX_EOR_PENDING_ADDR          0x8C14BD8Cu
#define GFX_EOR_CURRENT_ENTRY_ADDR    0x8C14BD90u
#define GFX_EOR_LAST_ENTRY_ADDR       0x8C14BD94u
#define GFX_EOR_THRESHOLD_ADDR        0x8C14ABB0u
#define GFX_EOR_MASK_SET_FLAG_ADDR    0x8C14ABD4u
#define GFX_EOR_MASK_SET_ADDR         0x8C14ABC8u
#define GFX_EOR_MASK_CLEAR_ADDR       0x8C14ABBCu
#define GFX_SLOT_TOGGLE_ADDR          0x8C14BDBCu  /* 0/1; alterna en gfx_slot_arm_mask con el modo puesto */
#define GFX_EOR_SKIP_MASKS_ADDR       0x8C14BDC0u  /* sin nombre: !=0 salta umbral y máscaras */

/* Tabla de planificación de frame (constante del pool, no puntero). */
#define GFX_FRAME_SCHEDULE_ADDR       0x8C14A238u
#define GFX_SCHED_OFF_EOR_ARG         0x18u   /* 2º argumento de FUN_8c045860 */
#define GFX_SCHED_OFF_WATCHDOG_ARGS   0x7D8u  /* 2 × u32 para FUN_8c041460 */
#define GFX_SCHED_OFF_WATCHDOG_PERIOD 0x82Cu  /* recarga del watchdog; 1 = sin llamadas */
#define GFX_SCHED_OFF_WATCHDOG_FIRED  0x830u  /* veces que saltó el watchdog */
#define GFX_WATCHDOG_COUNTER_ADDR     0x8C14BDB4u
#define GFX_SCHED_OFF_EOR_TIMES       0x914u  /* 8 × u32: t0 y luego t0 - TCNT0 */
#define GFX_SCHED_OFF_EOR_INDEX       0x938u  /* índice del anillo, & 7 */

/*
 * Nodos del pipeline de frame: 8 de 0x230 bytes a partir de 0x8C14ABDC,
 * enlazados en una lista doble. `+0x14` es el estado (2, 4, 6, 7, 8...) y
 * `+0x18` el estado final; al alcanzarlo, gfx_frame_node_retire_if_done lo
 * saca de la lista.
 */
#define GFX_NODE_TABLE_ADDR           0x8C14ABDCu
#define GFX_NODE_SIZE                 0x230u
#define GFX_NODE_TABLE_SIZE           0x1180u  /* 8 nodos */
#define GFX_NODE_OFF_ACTIVE           0x00u
#define GFX_NODE_OFF_PREV             0x0Cu
#define GFX_NODE_OFF_NEXT             0x10u
#define GFX_NODE_OFF_STATE            0x14u
#define GFX_NODE_OFF_FINAL_STATE      0x18u
#define GFX_NODE_OFF_LIST_BIT         0x1Cu
#define GFX_NODE_OFF_WAIT_EOR         0x38u   /* estado 4: si != 0, sólo en fase 1 */
#define GFX_NODE_OFF_VBLANK_ARG       0x28u
#define GFX_NODE_OFF_VBLANK_DEFER     0x2Cu
#define GFX_NODE_OFF_PRESENT_ARG      0x40u
#define GFX_NODE_OFF_SLOT             0x20u   /* estado 2: slot de FUN_8c0281ae */
#define GFX_NODE_OFF_SLOT_VALUE       0x3Cu   /* estado 2: tabla 0x8C14BD60[slot] */
#define GFX_NODE_OFF_LIST_ARG_A       0x44u   /* [lista][tipo], 5 u32 por lista */
#define GFX_NODE_OFF_LIST_ARG_B       0xE4u   /* ídem */
#define GFX_NODE_OFF_LIST_TYPES       0x184u  /* u32 por lista: bits 0-4 = tipos presentes */

/* Estado 4 (gfx_frame_node_start_render). */
#define GFX_NODE_OFF_MODE             0x08u   /* 0 = camino B; 2 = registra callback */
#define GFX_NODE_OFF_RENDER_TABLE     0x40u   /* camino A: 0x8C14BD68[+0x28]; B: puntero */
#define GFX_NODE_OFF_CFG_30           0x30u
#define GFX_NODE_OFF_CFG_1A4          0x1A4u
#define GFX_NODE_OFF_CFG_1A8          0x1A8u
#define GFX_NODE_OFF_CFG_1AC          0x1ACu
#define GFX_NODE_OFF_CFG_1B0          0x1B0u
#define GFX_NODE_OFF_CFG_1B4          0x1B4u
#define GFX_NODE_OFF_CFG_1C4          0x1C4u
#define GFX_NODE_OFF_FOG_FLAG         0x1C8u
#define GFX_NODE_OFF_FOG_ARG          0x1CCu
#define GFX_NODE_OFF_FOG_FLOAT        0x1E4u
#define GFX_NODE_OFF_RENDER_ID        0x34u
#define GFX_RENDER_STATE_ADDR         0x8C14BDC4u  /* +0 flags, +8/+0xC, +0x10 float, +0x78 */
#define GFX_RENDER_TABLE_ADDR         0x8C14BD68u
#define GFX_RENDER_ID_TABLE_ADDR      0x8C14BD78u
#define GFX_SCHED_OFF_MODE_2_ARG      0x828u
#define GFX_SCHED_OFF_RENDER_ARG      0x20u
#define GFX_START_RENDER_NOT_STARTED  0xEEEEu
#define GFX_MODE2_CALLBACK            0x8C0292E0u

/* gfx_ta_list_desc_init: destino y flags de una transferencia de lista. */
#define GFX_TA_FIFO_ADDR              0x10000000u  /* FIFO de polígonos del TA */
#define GFX_XFER_FLAGS_TA_LIST        9u           /* bit 3: canal 2 del DMAC */
#define GFX_XFER_DONE_CH2_DMA         0x8000u      /* bit de fin del ch2-DMA */

/* Estado 2 (gfx_frame_node_submit_lists). */
#define GFX_SLOT_TABLE_ADDR           0x8C14BD60u
#define GFX_LIST_COUNT_ADDR           0x8C14BDA8u
#define GFX_SUBMIT_TIME_ADDR          0x8C14AB6Cu  /* TCNT0 al empezar a encolar */
#define GFX_LIST_TYPES_PER_LIST       5u
#define GFX_LIST_MAX                  8u           /* lo que cabe en el marco del original */
#define GFX_LIST_END_CB_LAST          0x8C02848Eu  /* callback de fin, última lista */
#define GFX_LIST_END_CB_OTHER         0x8C028920u  /* callback de fin, las demás */
#define GFX_DMA_SRC_THRESHOLD         0xE1000000u  /* gfx_dma_src_translate */
#define GFX_DMA_SRC_BASE_HIGH         0x10000000u
#define GFX_DMA_SRC_BASE_LOW          0x8C000000u

/* Tercera familia de máscaras (bit `+0x1C` de los nodos). */
#define GFX_LIST_THRESHOLD_ADDR       0x8C14ABACu
#define GFX_LIST_MASK_SET_FLAG_ADDR   0x8C14ABD0u
#define GFX_LIST_MASK_SET_ADDR        0x8C14ABC4u
#define GFX_LIST_MASK_CLEAR_ADDR      0x8C14ABB8u

#define GFX_VBLANK_ARG_ADDR           0x8C14BD9Cu
#define GFX_SCHED_OFF_PRESENT_MODE_A  0x28u
#define GFX_SCHED_OFF_PRESENT_MODE_B  0x2Cu
#define GFX_SCHED_OFF_PRESENT_REFRESH 0x93Cu

/* Campos de la entrada en curso que tocan los dos handlers. */
#define GFX_ENTRY_OFF_CALLBACK_GATE   0x08u   /* EoR: llama si es 0 */
#define GFX_ENTRY_OFF_EVENT_TYPE      0x14u   /* 8 = vblank, 6 = EoR */
#define GFX_ENTRY_OFF_EOR_BIT         0x20u
#define GFX_ENTRY_OFF_VBLANK_BIT      0x24u
#define GFX_ENTRY_OFF_EOR_ARG         0x3Cu
#define GFX_ENTRY_OFF_ALT_BIT         0x28u   /* alterna 2/3; lo escribe el cierre */

#define GFX_PHASE_END_OF_RENDER_U 0u
#define GFX_PHASE_VBLANK_IN_U     1u

/* 0x8C042AA0 | gfx_irq_handler | lifted */
void gfx_irq_handler(uint32_t source_id);

/* 0x8C043CA0 | gfx_frame_phase_dispatch | lifted */
int32_t gfx_frame_phase_dispatch(int32_t phase_id);

/*
 * Los callbacks de IRQ reciben (r4, r5) = (dirección de
 * `g_gfx_irq_last_source`, argumento de la entrada de la tabla) de manos de
 * `gfx_irq_handler`. Estos dos IGNORAN ambos: cada uno sabe implícitamente qué
 * fuente es porque es una dirección de función distinta por fuente. Los
 * parámetros se conservan en la firma porque el sitio de llamada los pasa y
 * porque los otros cuatro callbacks del módulo sí los leen.
 */

/* 0x8C0282C6 | gfx_vblank_in_handler | lifted */
int32_t gfx_vblank_in_handler(uint32_t p_source_id, uint32_t p_arg);

/* 0x8C028396 | gfx_end_of_render_handler | lifted */
int32_t gfx_end_of_render_handler(uint32_t p_source_id, uint32_t p_arg);

/* 0x8C028260 | gfx_render_watchdog | lifted */
void gfx_render_watchdog(void);

/* 0x8C027F02 | gfx_frame_node_find_head | lifted */
uint32_t gfx_frame_node_find_head(void);

/* 0x8C028F80 | gfx_frame_node_retire_if_done | lifted */
int32_t gfx_frame_node_retire_if_done(uint32_t node);

/* 0x8C0296A0 | gfx_frame_node_arm_vblank | lifted */
int32_t gfx_frame_node_arm_vblank(uint32_t node);

/* 0x8C044100 | gfx_ta_list_desc_init | lifted */
int32_t gfx_ta_list_desc_init(uint32_t desc, uint32_t count, uint32_t src,
                              uint32_t length, uint32_t state,
                              uint32_t type_bit);

/* 0x8C040694 | gfx_mem_zero | lifted */
void gfx_mem_zero(uint32_t dst, uint32_t len);

/* 0x8C025F00 | gfx_ta_desc_alloc | lifted */
uint32_t gfx_ta_desc_alloc(uint32_t ring);

/* 0x8C026640 | gfx_ta_desc_submit | lifted */
uint32_t gfx_ta_desc_submit(uint32_t desc);

/* 0x8C0269A0 | gfx_ta_desc_set_callback | lifted */
void gfx_ta_desc_set_callback(uint32_t desc, uint32_t callback);

/* 0x8C043EA0 | gfx_ta_desc_set_list | lifted */
void gfx_ta_desc_set_list(uint32_t desc, uint32_t list);

/* 0x8C039DEA | gfx_dma_src_translate | lifted */
uint32_t gfx_dma_src_translate(uint32_t addr);

/* 0x8C0281AE | gfx_slot_alloc | lifted */
int32_t gfx_slot_alloc(void);

/* 0x8C028040 | gfx_vblank_slot_busy | lifted */
int32_t gfx_vblank_slot_busy(int32_t slot);

/* Contextos de gráficos: tabla en 0x8C15B1BC (cuenta en +0x0C, entradas de
 * 0x8C bytes desde +0x18). `+0x88` de cada uno apunta a un bloque de
 * registros sombra. Los setters devuelven 0, o 0xEEEE si el contexto no es
 * válido. */
#define GFX_CTX_POOL_ADDR          0x8C15B1BCu
#define GFX_CTX_POOL_OFF_COUNT     0x0Cu
#define GFX_CTX_POOL_OFF_FIRST     0x18u
#define GFX_CTX_SIZE               0x8Cu
#define GFX_CTX_OFF_CALLBACK       0x14u
#define GFX_CTX_OFF_SHADOW         0x88u
#define GFX_CTX_INVALID            0xEEEEu
#define GFX_SHADOW_OFF_FLAGS       0x04u   /* bit 3 lo pone gfx_ctx_set_bit3 */
#define GFX_SHADOW_OFF_PAIR_A      0x14u
#define GFX_SHADOW_OFF_PAIR_B      0x18u
#define GFX_SHADOW_OFF_MODE        0x24u   /* bits 17-18: gfx_ctx_set_mode */
#define GFX_PVR_FB_R_CTRL          0x044u
#define GFX_PVR_VO_CONTROL         0x0E8u
#define GFX_FB_R_CTRL_SHADOW_ADDR  0x8C148AB0u
#define GFX_VO_CONTROL_SHADOW_ADDR 0x8C148AECu

/* 0x8C053C20 | gfx_ctx_valid | lifted */
uint32_t gfx_ctx_valid(uint32_t ctx);

/* 0x8C045906 | gfx_ctx_set_bit3 | lifted */
uint32_t gfx_ctx_set_bit3(uint32_t ctx, uint32_t on);

/* 0x8C0445E0 | gfx_ctx_set_pair_a | lifted */
uint32_t gfx_ctx_set_pair_a(uint32_t ctx, uint32_t low, uint32_t high);

/* 0x8C04461E | gfx_ctx_set_pair_b | lifted */
uint32_t gfx_ctx_set_pair_b(uint32_t ctx, uint32_t low, uint32_t high);

/* 0x8C044040 | gfx_ctx_set_callback | lifted */
uint32_t gfx_ctx_set_callback(uint32_t ctx, uint32_t callback);

/* 0x8C043EC0 | gfx_ctx_set_mode | lifted */
uint32_t gfx_ctx_set_mode(uint32_t ctx, uint32_t high);

/* 0x8C040D20 | gfx_display_update | lifted */
uint32_t gfx_display_update(uint32_t blank);

/* 0x8C045860 | gfx_ctx_set_low3 | lifted */
uint32_t gfx_ctx_set_low3(uint32_t ctx, uint32_t mode);

/* 0x8C044160 | gfx_ctx_set_low16 | lifted */
uint32_t gfx_ctx_set_low16(uint32_t ctx, uint32_t mode);

/* Niebla: banderas de trabajo pendiente en 0x8C148E40 (bit 2 = tabla, bit 3 =
 * FOG_COL_VERT, bit 0 = FOG_COL_RAM, bit 1 = FOG_DENSITY) y sus valores. */
#define GFX_FOG_FLAGS_ADDR         0x8C148E40u
#define GFX_FOG_COL_VERT_ADDR      0x8C148E44u
#define GFX_FOG_COL_RAM_ADDR       0x8C148E48u
#define GFX_FOG_DENSITY_ADDR       0x8C148E4Cu
#define GFX_FOG_TABLE_ADDR         0x8C148C40u   /* 128 u32 -> FOG_TABLE */
#define GFX_PVR_FOG_COL_RAM        0x0B0u
#define GFX_PVR_FOG_COL_VERT       0x0B4u
#define GFX_PVR_FOG_DENSITY        0x0B8u
#define GFX_PVR_FOG_TABLE          0x200u
#define GFX_FOG_TABLE_BYTES        0x200u

/* 0x8C04526E | gfx_fog_table_upload | lifted */
uint32_t gfx_fog_table_upload(void);

/* 0x8C0452E0 | gfx_fog_flush | lifted */
void gfx_fog_flush(void);

/* Framebuffer y render. `0x8C148A90` (bit 0, bits 5/3/2), `0x8C148B48` (modo,
 * 1 = doble escritura) y los desfases 0x8C148B24/28 son globals de la
 * configuración de vídeo. Un "framebuffer" tiene su dirección VRAM en `+0x1C`
 * y su ancho de línea en `+0x2C`. */
#define GFX_VIDEO_FLAGS_ADDR       0x8C148A90u
#define GFX_FB_MODE_ADDR           0x8C148B48u
#define GFX_FB_SOF1_OFFSET_ADDR    0x8C148B24u
#define GFX_FB_SOF2_OFFSET_ADDR    0x8C148B28u
#define GFX_FB_OFF_ADDR            0x1Cu
#define GFX_FB_OFF_LINESTRIDE      0x2Cu
#define GFX_PVR_STARTRENDER        0x014u
#define GFX_PVR_PARAM_BASE         0x020u
#define GFX_PVR_REGION_BASE        0x02Cu
#define GFX_PVR_FB_W_CTRL          0x048u
#define GFX_PVR_FB_W_LINESTRIDE    0x04Cu
#define GFX_PVR_FB_R_SOF1          0x050u
#define GFX_PVR_FB_R_SOF2          0x054u
#define GFX_PVR_FB_W_SOF1          0x060u
#define GFX_PVR_FB_W_SOF2          0x064u
#define GFX_PVR_FB_X_CLIP          0x068u
#define GFX_PVR_FB_Y_CLIP          0x06Cu
#define GFX_PVR_ISP_BACKGND_D      0x088u
#define GFX_PVR_ISP_BACKGND_T      0x08Cu
#define GFX_PVR_SCALER_CTL         0x0F4u
#define GFX_PVR_Y_COEFF            0x118u
#define GFX_RENDER_VRAM64_OFFSET   0x1000000u
#define GFX_RENDER_MODE_CACHE_OFF  0x3B4u   /* en la tabla de contextos: último `shadow+0x24 & 0xFFFF` */

/* 0x8C0443E0 | gfx_render_start_at | lifted */
uint32_t gfx_render_start_at(uint32_t ctx, uint32_t vram_addr, uint32_t width);

/*
 * 0x8C047760 | gfx_render_state_apply | lifted
 *
 * Estado de render pendiente en 0x8C14BDC4 (GFX_RENDER_STATE_ADDR): `+0` es
 * una máscara de "bloqueado", `+4` los cambios pendientes, `+8 + 4n` las
 * banderas de cada slot y `+0x10`, `+0x78..+0x98` los valores.
 */
#define GFX_RS_WATCHDOG_ARG_BYTES  8u   /* 2 × u32 en sched+0x7D8 */
#define GFX_RS_OFF_LOCK            0x00u
#define GFX_RS_OFF_PENDING         0x04u
#define GFX_RS_OFF_SLOT_FLAGS      0x08u
#define GFX_RS_OFF_FLOAT_10        0x10u
#define GFX_RS_OFF_VAL_78          0x78u
#define GFX_RS_OFF_VAL_7C          0x7Cu
#define GFX_RS_OFF_VAL_80          0x80u
#define GFX_RS_OFF_VAL_84          0x84u
#define GFX_RS_OFF_VAL_88          0x88u
#define GFX_RS_OFF_VAL_8C          0x8Cu
#define GFX_RS_OFF_VAL_90          0x90u
#define GFX_RS_OFF_VAL_94          0x94u
#define GFX_RS_OFF_VAL_98          0x98u
uint32_t gfx_render_state_apply(uint32_t count, uint32_t ctx);

/* Registros del PVR y globales que tocan los setters del estado de render. */
#define GFX_PVR_FPU_SHAD_SCALE     0x074u
#define GFX_PVR_FPU_CULL_VAL       0x078u
#define GFX_PVR_FOG_CLAMP_MAX      0x0BCu
#define GFX_PVR_FOG_CLAMP_MIN      0x0C0u
#define GFX_PVR_TEXT_CONTROL       0x0E4u
#define GFX_PVR_PT_ALPHA_REF       0x11Cu
#define GFX_Y_COEFF_SHADOW_ADDR    0x8C148AE4u
#define GFX_SHADOW_OFF_BG_DEPTH    0x0Cu
#define GFX_SHADOW_OFF_Y_COEFF     0x28u

/* 0x8C0537E0 | gfx_ctx_set_bg_depth | lifted */
uint32_t gfx_ctx_set_bg_depth(uint32_t ctx, uint32_t depth_bits);
/* 0x8C053880 | gfx_pvr_set_cull_val | lifted */
uint32_t gfx_pvr_set_cull_val(uint32_t float_bits);
/* 0x8C053840 | gfx_pvr_set_shad_scale | lifted */
uint32_t gfx_pvr_set_shad_scale(uint32_t high, uint32_t low);
/* 0x8C0539E0 | gfx_pvr_set_text_control | lifted */
uint32_t gfx_pvr_set_text_control(uint32_t value);
/* 0x8C053BC0 | gfx_pvr_set_fog_clamp_max | lifted */
uint32_t gfx_pvr_set_fog_clamp_max(uint32_t value);
/* 0x8C053BD8 | gfx_pvr_set_fog_clamp_min | lifted */
uint32_t gfx_pvr_set_fog_clamp_min(uint32_t value);
/* 0x8C0539A0 | gfx_pvr_set_pt_alpha_ref | lifted */
uint32_t gfx_pvr_set_pt_alpha_ref(uint32_t value);
/* 0x8C053A20 | gfx_ctx_set_y_coeff | lifted */
uint32_t gfx_ctx_set_y_coeff(uint32_t ctx, uint32_t low, uint32_t high);
/* 0x8C043DA0 | gfx_ctx_upload_fog_params | lifted */
void gfx_ctx_upload_fog_params(uint32_t ctx);

/* Sin levantar; los llama gfx_ctx_upload_fog_params. FUN_8c053278 devuelve un
 * manejador por su segundo parámetro (en el original, un puntero a un local
 * de la pila; aquí, un puntero del host a un local: no es una dirección de la
 * guest). */
void FUN_8c053278(uint32_t ctx, uint32_t *handle_out);
void FUN_8c053060(uint32_t handle, uint32_t data_addr, uint32_t bytes);
void FUN_8c053220(uint32_t ctx, uint32_t header);

/* Paleta: tabla sombra de 1024 palabras en 0x8C149228 (a continuación, las
 * banderas 0x8C14A228: bit 0 = PAL_RAM_CTRL, bit 1 = subir todo, bit 2 = subir
 * los grupos de 16 entradas marcados en 0x8C14A22C (entradas 0-511) y
 * 0x8C14A230 (512-1023)). La paleta del PVR está en 0xA05F9000. */
#define GFX_PALETTE_TABLE_ADDR     0x8C149228u
#define GFX_PALETTE_FLAGS_ADDR     0x8C14A228u
#define GFX_PALETTE_DIRTY_LO_ADDR  0x8C14A22Cu
#define GFX_PALETTE_DIRTY_HI_ADDR  0x8C14A230u
#define GFX_PALETTE_CTRL_VALUE_ADDR 0x8C14A234u
#define GFX_PALETTE_RAM_ADDR       0xA05F9000u
#define GFX_PALETTE_RAM_OFFSET     0x1000u
#define GFX_PALETTE_ENTRIES        0x400u
#define GFX_PALETTE_GROUP_BYTES    0x40u
#define GFX_PALETTE_GROUPS         0x20u
#define GFX_PVR_PAL_RAM_CTRL       0x108u

/* 0x8C040640 | gfx_mem_copy | lifted */
void gfx_mem_copy(uint32_t dst, uint32_t src, uint32_t len);

/* 0x8C026B18 | gfx_palette_flush | lifted */
uint32_t gfx_palette_flush(void);

/* Buffer de parámetros de niebla que arma gfx_fog_params_pack: `+4` es la
 * longitud en bytes y las palabras empiezan en `+8`. */
#define GFX_FOG_PACK_ADDR          0x8C149148u
#define GFX_FOG_PACK_OFF_BYTES     0x04u
#define GFX_FOG_PACK_OFF_DATA      0x08u
#define GFX_FOG_PACK_HEADER_MASK   0xFC300000u

/* 0x8C043A00 | gfx_fog_params_pack | lifted */
uint32_t gfx_fog_params_pack(uint32_t params);

/* 0x8C0418F6 | gfx_fb_set_sof | lifted */
uint32_t gfx_fb_set_sof(uint32_t a, uint32_t b);

/* 0x8C0444E0 | gfx_render_start | lifted */
uint32_t gfx_render_start(uint32_t ctx, uint32_t target);

/* 0x8C02809E | gfx_slot_arm_mask | lifted */
void gfx_slot_arm_mask(uint32_t slot);

/* 0x8C0266A0 | gfx_pvr_read_field | lifted */
uint32_t gfx_pvr_read_field(void);

/* 0x8C0290A0 | gfx_frame_node_submit_lists | lifted */
int32_t gfx_frame_node_submit_lists(uint32_t node);

/* 0x8C029360 | gfx_frame_node_start_render | lifted */
int32_t gfx_frame_node_start_render(uint32_t node);

/* 0x8C029740 | gfx_frame_scheduler_finish | lifted */
void gfx_frame_scheduler_finish(uint32_t phase, uint32_t dispatched);

/* 0x8C0298A0 | gfx_frame_scheduler_run | lifted */
int32_t gfx_frame_scheduler_run(uint32_t phase);

/* 0x8C040700 | gfx_pvr_write_reg | lifted */
int32_t gfx_pvr_write_reg(uint32_t offset, uint32_t value);

/* 0x8C043D14 | gfx_pvr_reset_core | lifted */
int32_t gfx_pvr_reset_core(void);

/*
 * Sin levantar todavía; se declaran para que el código levantado conserve
 * las llamadas. Los tests las definen (ver kofxi_stub.c).
 *
 * De gfx_frame_node_submit_lists (estado 2):
 * (0x8C02809E, 0x8C025F00, 0x8C039DEA, 0x8C0269A0, 0x8C043EA0 y 0x8C026640
 * ya están levantadas: ver más abajo.)
 * De gfx_frame_node_start_render (estado 4), todos sin levantar:
 * 0x8C026B18, 0x8C0452E0, 0x8C043A00, 0x8C04108A,
 * 
 * (0x8C045860 es gfx_ctx_set_low3: el callback opcional de fin de render.)
 * 0x8C041460 — la llama el watchdog con cada una de las dos entradas de
 *              sched+0x7D8.
 */
void FUN_8c04108a(uint32_t a);
void FUN_8c041460(uint32_t arg);

/* 0x8C026FE0 | gfx_hblank_in_handler | lifted */
int32_t gfx_hblank_in_handler(uint32_t p_source_id, uint32_t p_arg);

/* 0x8C026FEE | gfx_hazard_strip_handler | lifted */
int32_t gfx_hazard_strip_handler(uint32_t p_source_id, uint32_t p_arg);

/* 0x8C04070A | gfx_pvr_read_reg | lifted */
uint32_t gfx_pvr_read_reg(uint32_t offset);

/* 0x8C052CE0 | gfx_list_transfer_complete | lifted */
int32_t gfx_list_transfer_complete(uint32_t p_source_id, uint32_t p_arg);

/* 0x8C058A60 | gfx_ta_capture_pointers | lifted */
void gfx_ta_capture_pointers(uint32_t dst);

/* 0x8C026260 | gfx_ta_xfer_start | lifted */
void gfx_ta_xfer_start(uint32_t desc);

/* 0x8C026500 | gfx_ta_xfer_schedule | lifted */
uint32_t gfx_ta_xfer_schedule(void);

/* Los llama gfx_ta_xfer_start con `desc->+0x30` (modos 1 y 2). Programan los
 * registros del TA con lo que guarda el contexto: `+0x10` cuenta las
 * continuaciones, `+0x20..+0x38` son la imagen de los registros del TA y
 * `+0x48 + 8n` los pares (ALLOC_CTRL, OL_BASE) de la continuación n. */
#define GFX_CTX_OFF_LIST_COUNT     0x10u
#define GFX_CTX_OFF_ISP_BASE       0x20u
#define GFX_CTX_OFF_OL_BASE        0x28u
#define GFX_CTX_OFF_ISP_LIMIT      0x2Cu
#define GFX_CTX_OFF_OL_LIMIT       0x30u
#define GFX_CTX_OFF_NEXT_OPB_INIT  0x34u
#define GFX_CTX_OFF_TILE_CLIP      0x38u
#define GFX_CTX_OFF_ALLOC_CTRL     0x48u
#define GFX_PVR_TA_OL_BASE         0x124u
#define GFX_PVR_TA_ISP_BASE        0x128u
#define GFX_PVR_TA_OL_LIMIT        0x12Cu
#define GFX_PVR_TA_ISP_LIMIT       0x130u
#define GFX_PVR_TA_GLOB_TILE_CLIP  0x13Cu
#define GFX_PVR_TA_ALLOC_CTRL      0x140u
#define GFX_PVR_TA_LIST_INIT       0x144u
#define GFX_PVR_TA_LIST_CONT       0x160u
#define GFX_PVR_TA_NEXT_OPB_INIT   0x164u
#define GFX_TA_LIST_GO             0x80000000u

/* 0x8C044320 | gfx_ta_ctx_list_init | lifted */
uint32_t gfx_ta_ctx_list_init(uint32_t ctx);

/* 0x8C040E20 | gfx_ta_ctx_list_cont | lifted */
uint32_t gfx_ta_ctx_list_cont(uint32_t ctx);

/* 0x8C052F88 | gfx_ta_overflow_handler | lifted */
int32_t gfx_ta_overflow_handler(uint32_t p_source_id, uint32_t p_arg);

#endif /* KOFXI_GFX_H */
