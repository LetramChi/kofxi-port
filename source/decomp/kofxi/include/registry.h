/*
 * registry.h — registro de handlers del binario.
 *
 * Servicio compartido con ~30 call sites por medio binario. Mantiene una
 * lista enlazada ordenada por prioridad **por categoría** (`id >> 4`), sobre
 * un pool común de 256 entradas de 16 bytes en memoria del guest.
 *
 * Es por donde el juego instala también sus manejadores de interrupción
 * reales: con `priority == 0x10` el registro habilita además el bit
 * correspondiente en la máscara de Holly e instala un trampolín en la tabla
 * de `VBR`.
 *
 * Análisis completo: docs/decomp/kofxi/registry.md
 */
#ifndef KOFXI_REGISTRY_H
#define KOFXI_REGISTRY_H

#include <stdint.h>

/*
 * Layout de una entrada, en memoria del guest. 16 bytes.
 * Se describe como offsets y no como struct del host a propósito: vive en la
 * SDRAM del guest y se accede por hal_mem, nunca por puntero del host.
 */
#define REGISTRY_ENTRY_SIZE      0x10u
#define REGISTRY_OFF_HANDLER     0x00u  /* dirección guest de la función */
#define REGISTRY_OFF_NEXT        0x04u  /* dirección guest de la siguiente */
#define REGISTRY_OFF_USER_DATA   0x08u  /* argumento del handler */
#define REGISTRY_OFF_PRIORITY    0x0Cu  /* uint8; 0x10 = es una IRQ real */
#define REGISTRY_OFF_IN_USE      0x0Du  /* uint8 */
#define REGISTRY_OFF_ID          0x0Eu  /* uint16 */

/* Pool de entradas y cabezas de lista por categoría, en memoria del guest.
 * Adyacentes: el pool son 256 × 16 = 0x1000 bytes y acaba donde empiezan las
 * cabezas. */
#define REGISTRY_ENTRY_POOL_ADDR     0x8C146238u
#define REGISTRY_ENTRY_POOL_COUNT    0x100u
#define REGISTRY_CATEGORY_HEADS_ADDR 0x8C147238u

/* Sentinela de `priority`: además de encolar, habilita una IRQ de Holly. */
#define REGISTRY_PRIORITY_IRQ        0x10u

/* Lo que registry_register_handler instala en la tabla relativa a VBR. */
#define REGISTRY_IRQ_TRAMPOLINE_ADDR 0x8C039342u  /* irq_dispatch_trampoline */
#define REGISTRY_VBR_OFF_LEVEL6      0x224u       /* grupos 9 y C */
#define REGISTRY_VBR_OFF_LEVEL4      0x22Cu       /* grupos A y B */

/* 0x8C0390FC | registry_register_handler | lifted */
int32_t registry_register_handler(int16_t id, uint32_t handler,
                                  uint32_t priority, uint32_t user_data);

/* 0x8C03931C | registry_dispatch_category | lifted */
int32_t registry_dispatch_category(int16_t id);

/* Códigos INTEVT >> 4 que reconoce irq_dispatch_trampoline. */
#define REGISTRY_INTEVT_LVL6   0x32
#define REGISTRY_INTEVT_LVL4   0x36
#define REGISTRY_INTEVT_OTHER  0x3A   /* rama vacía en esta imagen */

/* 0x8C039342 | irq_dispatch_trampoline | lifted */
int32_t irq_dispatch_trampoline(int16_t exception_code);

#endif /* KOFXI_REGISTRY_H */
