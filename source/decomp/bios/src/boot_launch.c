/* boot_launch.c — DMA final desde el cartucho y salto al ejecutable. */

#include "boot.h"

#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

/* 0x000008C0 | boot_launch_game | verified */
void boot_launch_game(void)
{
    uint32_t header_base = 0xAC010000u;
    uint32_t offset = hal_mmio_read32(header_base + 0x60u);
    uint32_t destination = hal_mmio_read32(header_base + 0x64u);
    uint32_t length = hal_mmio_read32(header_base + 0x68u);
    uint32_t entry = hal_mmio_read32(header_base + 0x6Cu);
    uint32_t dma_offset = offset >> 1;
    uint32_t dma_reg;

    /* 0x08E2–0x08EA: the high half derives from the already-shifted r2,
       exactly matching `shlr; ...; shlr16`. */
    hal_mmio_write32(AW_EPR_OFFSETL, dma_offset);
    hal_mmio_write32(AW_EPR_OFFSETH, dma_offset >> 16);

    /* 0x08EC–0x0900: preserve the non-contiguous Holly register writes. */
    dma_reg = SB_GDSTAR;
    hal_mmio_write32(dma_reg, destination);
    dma_reg += 4u;
    hal_mmio_write32(dma_reg, length);
    dma_reg += 4u;
    hal_mmio_write32(dma_reg, 1u);
    dma_reg += 8u;
    hal_mmio_write32(dma_reg, 1u);
    dma_reg += 4u;
    hal_mmio_write32(dma_reg, 1u);
    while ((hal_mmio_read32(dma_reg) & 1u) != 0u) {
        /* 0x0902 and 0x0904 are nops before the 32-bit GDST poll. */
    }
    dma_reg -= 4u;
    hal_mmio_write32(dma_reg, 0u);

    /* 0x0948–0x095C: CCR write followed by the eight literal nops before
       `ldc r0,SR`; the ordering boundary is represented by this sequence. */
    hal_mmio_write32(SH4_CCR, 0x00000808u);
    hal_sh4_write_sr(0x700000F0u);
    hal_sh4_jump_to(0xA0000000u | entry);
}
