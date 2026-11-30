/* 0x000002C0 | boot_memtest_run | lifted */

#include <stdint.h>

#include "boot.h"
#include "gfx.h"
#include "hal_mmio.h"
#include "hal_regs.h"

#define BOOT_MEMTEST_SEED         0x80000000u
#define BOOT_MEMTEST_WORD_COUNT   0x00400000u
#define BOOT_MEMTEST_ERROR_MARKER 0x0CFFFFFCu
#define BOOT_MEMTEST_ERROR_VALUE  0x000000FFu

void boot_memtest_run(void)
{
    uint32_t addr;
    uint32_t count;
    uint32_t value;

    value = BOOT_MEMTEST_SEED;
    addr = SDRAM_P2_BASE;
    count = BOOT_MEMTEST_WORD_COUNT;
    do {
        value = gfx_lfsr_next(value);
        hal_mmio_write32(addr, value);
        addr += 4u;
        count--;
    } while (count != 0u);

    value = BOOT_MEMTEST_SEED;
    addr = SDRAM_P2_BASE;
    count = BOOT_MEMTEST_WORD_COUNT;
    for (;;) {
        value = gfx_lfsr_next(value);
        if (hal_mmio_read32(addr) != value) {
            hal_mmio_write32(BOOT_MEMTEST_ERROR_MARKER,
                             BOOT_MEMTEST_ERROR_VALUE);
            break;
        }
        addr += 4u;
        count--;
        if (count == 0u) {
            break;
        }
    }

    boot_hw_init();
}
