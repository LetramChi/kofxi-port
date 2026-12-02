/* 0x00000350 | boot_hw_init | lifted */

#include <stdint.h>

#include "boot.h"
#include "hal_mmio.h"
#include "hal_regs.h"

#define BOOT_HW_GDAPRO_VALUE  0x8843007Fu
#define BOOT_HW_G1CRC_VALUE   0x00000A32u
#define BOOT_HW_G1GDRC_VALUE  0x0000600Au
#define BOOT_HW_DMA_DST       0x0C010000u
#define BOOT_HW_DMA_LENGTH    0x00000100u
#define BOOT_HW_DMA_DIRECTION 0x00000001u
#define BOOT_HW_DMA_ENABLE    0x00000001u
#define BOOT_HW_DMA_START     0x00000001u

void boot_hw_init(void)
{
    uint32_t coin;

    hal_mmio_write32(SB_GDAPRO, BOOT_HW_GDAPRO_VALUE);
    hal_mmio_write32(SB_G1CRC, BOOT_HW_G1CRC_VALUE);
    hal_mmio_write32(SB_G1GDRC, BOOT_HW_G1GDRC_VALUE);
    hal_mmio_write32(AW_EPR_OFFSETL, 0u);
    hal_mmio_write32(AW_EPR_OFFSETH, 0u);
    hal_mmio_write32(SB_GDSTAR, BOOT_HW_DMA_DST);
    hal_mmio_write32(SB_GDLEN, BOOT_HW_DMA_LENGTH);
    hal_mmio_write32(SB_GDDIR, BOOT_HW_DMA_DIRECTION);
    hal_mmio_write32(SB_GDEN, BOOT_HW_DMA_ENABLE);
    hal_mmio_write32(SB_GDST, BOOT_HW_DMA_START);

    while ((hal_mmio_read32(SB_GDST) & 1u) != 0u) {
        /* Wait for the G1 DMA start bit to clear. */
    }

    coin = hal_mmio_read32(AW_COIN_INPUT);
    if ((coin & 0x3u) == 0u) {
        boot_cart_check();
    }
    boot_video_show_logo();
}
