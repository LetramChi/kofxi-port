/*
 * cart_io.c — transporte cart/G1 de KOF XI. Ver cart_io.h y
 * docs/decomp/kofxi/cart_io.md § Lote 1.
 */

#include "cart_io.h"

#include "hal_mem.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

/*
 * Globals nuevos del lote 1 (docs/decomp/kofxi/cart_io.md § Globals nuevos).
 * En Ghidra: g_dwCartIoDmaActive / g_dwCartIoOpBusy (prefijo húngaro exigido
 * por el linter); nombre canónico en C según CONVENTIONS.md.
 */
#define CART_IO_DMA_ACTIVE_ADDR 0x8C148150u
#define CART_IO_OP_BUSY_ADDR    0x8C148154u
#define CART_IO_MPR_BANK_ADDR   0x8C148140u
#define CART_IO_CONTEXT_ADDR    0x8C148144u
#define CART_IO_TABLE_ADDR      0x8C148148u

static uint32_t cart_io_seek_entry(uint32_t frame)
{
    uint32_t index = hal_mem_read32(frame + 12u) - 1u;
    return hal_mem_read32(CART_IO_TABLE_ADDR) + (index << 6);
}

/* 0x8C03EDFC | cart_io_handle_seek | lifted
 * r4/r5/r6 = handle/offset/whence. entry_sp explicita el estado de r15.
 * Conserva el frame de 16 bytes y las relecturas de tabla del ASM.
 */
int32_t cart_io_handle_seek(int32_t handle, int32_t offset, int32_t whence,
                            uint32_t entry_sp)
{
    uint32_t frame = entry_sp - 16u;
    uint32_t entry, value, size;
    hal_mem_write32(frame + 12u, (uint32_t)handle);
    hal_mem_write32(frame + 8u, (uint32_t)offset);
    hal_mem_write32(frame + 4u, (uint32_t)whence);
    if (hal_mem_read32(cart_io_seek_entry(frame)) == 0u)
        return -8;
    if (hal_mem_read32(cart_io_seek_entry(frame) + 4u) == 0u)
        return -8;
    switch (hal_mem_read32(frame + 4u)) {
    case 0u:
        hal_mem_write32(frame, hal_mem_read32(frame + 8u));
        break;
    case 1u:
        entry = cart_io_seek_entry(frame);
        value = hal_mem_read32(frame + 8u);
        value += hal_mem_read32(entry + 28u);
        hal_mem_write32(frame, value);
        break;
    case 2u:
        entry = cart_io_seek_entry(frame);
        value = hal_mem_read32(frame + 8u);
        value = hal_mem_read32(entry + 24u) - value;
        hal_mem_write32(frame, value);
        break;
    default:
        /* ORIGINAL BUG: whence inválido lee el slot guest sin inicializar.
         * Se conserva su contenido previo, sin leer basura de la pila C. */
        break;
    }
    size = hal_mem_read32(cart_io_seek_entry(frame) + 24u);
    value = hal_mem_read32(frame);
    if (value > size) {
        hal_mem_write32(cart_io_seek_entry(frame) + 12u, (uint32_t)-11);
        return -11;
    }
    entry = cart_io_seek_entry(frame);
    hal_mem_write32(entry + 28u, hal_mem_read32(frame));
    return 0;
}

/* 0x8C03EFE2 | cart_io_get_reader_context | lifted */
uint32_t cart_io_get_reader_context(void)
{
    return hal_mem_read32(CART_IO_CONTEXT_ADDR);
}

/* 0x8C03F12A | cart_io_start_mpr_record_dma | lifted
 * El desplazamiento se hace sin signo: también replica count negativo y
 * overflow. El original no valida ninguno de los dos casos.
 */
int32_t cart_io_start_mpr_record_dma(uint32_t dest, uint16_t record_index,
                                    int32_t record_count)
{
    uint32_t length = (uint32_t)record_count << 6;
    uint32_t region = dest & 0xE0000000u;
    if (hal_mem_read32(CART_IO_DMA_ACTIVE_ADDR) != 0u ||
        hal_mem_read32(CART_IO_OP_BUSY_ADDR) != 0u)
        return -1;
    if (record_count == 0)
        return 0;
    if ((dest & 31u) != 0u)
        return -3;
    if (region != 0xA0000000u && region != 0xE0000000u)
        hal_sh4_dcache_invalidate_range(dest, length);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 1u);
    cart_io_select_mpr_bank(0u);
    hal_mmio_write16(AW_MPR_RECORD_INDEX, record_index);
    hal_mmio_write32(SB_GDSTAR, dest & 0x1FFFFFE0u);
    hal_mmio_write32(SB_GDLEN, length);
    hal_mmio_write32(SB_GDDIR, 1u);
    hal_mmio_write32(SB_GDEN, 1u);
    hal_mmio_write32(SB_GDST, 1u);
    return 0;
}

/* 0x8C03FBD4 | cart_io_select_mpr_bank | lifted
 * Cuatro stores de 16 bits; no enmascara bank a 2 bits en software.
 */
void cart_io_select_mpr_bank(uint16_t bank)
{
    hal_mmio_write16(AW_EPR_OFFSETL, 0xFFFFu);
    hal_mmio_write16(AW_EPR_OFFSETH, 0x7Fu);
    hal_mmio_write16(AW_PIO_DATA, bank);
    hal_mem_write16(CART_IO_MPR_BANK_ADDR, bank);
}

/* 0x8C03F04C | cart_io_release_init_lock | lifted
 *
 * Release del candado acquire/release compartido por las 5 inicializaciones
 * perezosas de FUN_8c0fc0e8 (el acquire es 0x8C03F000, fuera de este lote).
 * Un único store incondicional, sin lectura previa.
 */
void cart_io_release_init_lock(void)
{
    hal_mem_write32(CART_IO_OP_BUSY_ADDR, 0u);
}

/* 0x8C03F0FA | cart_io_set_irq_mask | lifted
 *
 * Primitiva de CPU pura sobre SR del SH-4: lee SR, extrae IMASK (bits 7:4),
 * fija IMASK al nuevo valor (enmascarado a 4 bits) sin tocar el resto de SR,
 * y devuelve el IMASK anterior. ABI original: r4 = new_mask -> r0.
 */
uint32_t cart_io_set_irq_mask(uint32_t new_mask)
{
    /*
     * DOS lecturas de SR, no una. El ASM hace `stc SR,r0` en 0x8C03F0FE para
     * extraer el IMASK anterior y **vuelve a leer** con `stc SR,r3` en
     * 0x8C03F110 para recuperar los bits a conservar. El valor final es el
     * mismo (nada modifica SR entre medias), pero el número de accesos SÍ es
     * observable a través de la HAL, así que se replica tal cual. Reutilizar
     * la primera lectura sería el mismo tipo de diferencia que ya se corrigió
     * en libc_strncmp.
     */
    uint32_t old_imask = (hal_sh4_read_sr() >> 4) & 0xFu;
    uint32_t new_sr = (hal_sh4_read_sr() & ~0xF0u) | ((new_mask & 0xFu) << 4);

    hal_sh4_write_sr(new_sr);
    return old_imask;
}

/* 0x8C03F364 | cart_io_dma_abort | lifted
 *
 * Dos stores incondicionales, sin condición ni lectura previa: apaga el
 * GD-DMA de Holly y limpia el reflejo por software del estado "activo".
 */
void cart_io_dma_abort(void)
{
    hal_mmio_write32(SB_GDEN, 0u);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 0u);
}

/* 0x8C03F374 | cart_io_dma_abort_if_idle | lifted
 *
 * Igual que cart_io_dma_abort pero gateada: si SB_GDST indica DMA en curso
 * (bit 0 puesto) no toca nada y devuelve 0; si no, hace el mismo abort y
 * devuelve 1. Es la versión "segura" que no interrumpe un DMA en curso.
 */
int cart_io_dma_abort_if_idle(void)
{
    uint32_t gdst = hal_mmio_read32(SB_GDST);

    if ((gdst & 1u) != 0u) {
        return 0;
    }

    hal_mmio_write32(SB_GDEN, 0u);
    hal_mem_write32(CART_IO_DMA_ACTIVE_ADDR, 0u);
    return 1;
}
