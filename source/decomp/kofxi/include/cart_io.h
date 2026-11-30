/*
 * cart_io.h — transporte cart/G1 de KOF XI (0x8C03E410–0x8C03FBF9).
 *
 * Ver docs/decomp/kofxi/cart_io.md. Este primer lote son las 5 hojas puras
 * del módulo (candado de init, IMASK del SH-4 y el par de "abort" del
 * GD-DMA); el resto del módulo (loaders EPR/MPR_FILE, dispatcher de modo)
 * llega en lotes posteriores. La explicación detallada de cada función vive
 * en cart_io.c, junto a su cuerpo; aquí sólo el marcador de convención.
 *
 * Todas operan sobre hardware o memoria del guest, así que las direcciones
 * son `uint32_t` y los accesos pasan por hal_mem.h / hal_mmio.h / hal_sh4.h.
 */
#ifndef KOFXI_CART_IO_H
#define KOFXI_CART_IO_H

#include <stdint.h>
#include <stddef.h>

typedef struct CartIoHandle {
    uint32_t unk_0x00;
    uint32_t unk_0x04;
    uint32_t unk_0x08;
    int32_t last_error;
    uint32_t unk_0x10[2];
    uint32_t size;
    uint32_t position;
    uint32_t unk_0x20[8];
} CartIoHandle;

/* Aserciones de layout compatibles con el build C99 estricto. */
typedef char CartIoHandle_size_check[sizeof(CartIoHandle) == 0x40 ? 1 : -1];
typedef char CartIoHandle_error_check[offsetof(CartIoHandle, last_error) == 0x0c ? 1 : -1];
typedef char CartIoHandle_limit_check[offsetof(CartIoHandle, size) == 0x18 ? 1 : -1];
typedef char CartIoHandle_position_check[offsetof(CartIoHandle, position) == 0x1c ? 1 : -1];

/* entry_sp es r15 ANTES del prólogo; estado guest explícito para el bug del
 * slot sin inicializar. El caller levantado debe suministrar su pila guest.
 * No es un cuarto argumento del ABI SH-4 original (r4/r5/r6). */
/* 0x8C03EDFC | cart_io_handle_seek | lifted */
int32_t cart_io_handle_seek(int32_t handle, int32_t offset, int32_t whence, uint32_t entry_sp);

/* 0x8C03EFE2 | cart_io_get_reader_context | lifted */
uint32_t cart_io_get_reader_context(void);

/* 0x8C03F12A | cart_io_start_mpr_record_dma | lifted */
int32_t cart_io_start_mpr_record_dma(uint32_t dest, uint16_t record_index, int32_t record_count);

/* 0x8C03FBD4 | cart_io_select_mpr_bank | lifted */
void cart_io_select_mpr_bank(uint16_t bank);

/* 0x8C03F04C | cart_io_release_init_lock | lifted */
void cart_io_release_init_lock(void);

/* 0x8C03F0FA | cart_io_set_irq_mask | lifted */
uint32_t cart_io_set_irq_mask(uint32_t new_mask);

/* 0x8C03F364 | cart_io_dma_abort | lifted */
void cart_io_dma_abort(void);

/* 0x8C03F374 | cart_io_dma_abort_if_idle | lifted */
int cart_io_dma_abort_if_idle(void);

#endif /* KOFXI_CART_IO_H */
