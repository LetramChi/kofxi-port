/* boot_backup.c — ID persistente del cartucho y borrado AMD de respaldo. */

#include "boot.h"
#include "gfx.h"

#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_rom.h"

/* 0x000007A4 | boot_backup_check | verified */
void boot_backup_check(void)
{
    uint32_t flash = BIOS_FLASH_BACKUP_ID;
    uint32_t header = 0xAC010010u;
    uint32_t count = 0x10u;

    do {
        uint32_t stored = hal_mmio_read32(flash);
        uint32_t current = hal_mmio_read32(header);
        flash += 4u;
        header += 4u;

        if (stored != current) {
            uint32_t clear_addr;
            uint32_t clear_count;
            uint32_t sector;
            uint32_t sector_count;
            uint32_t word_count;
            uint32_t source;
            uint32_t destination;

            gfx_draw_string(0x00000C77u, 0xA5041200u, 6u);
            gfx_draw_string(0x00000C7Du, 0xA504B0C0u, 0x1Bu);

            clear_addr = 0xA0200000u;
            clear_count = 0x00008000u;
            do {
                hal_mmio_write32(clear_addr, 0u);
                clear_addr += 4u;
                --clear_count;
            } while (clear_count != 0u);

            /* 0x0814–0x0838: three exact AMD sector-erase transactions.
               The writes are bytes even where the addresses are word-aligned. */
            sector = 0x0000085Cu;
            sector_count = 3u;
            do {
                uint32_t sector_addr = rom_rd_u32le(sector);
                sector += 4u;
                hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK1, 0xAAu);
                hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK2, 0x55u);
                hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK1, 0x80u);
                hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK1, 0xAAu);
                hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK2, 0x55u);
                hal_mmio_write8(sector_addr, 0x30u);
                while (hal_mmio_read8(sector_addr) != 0xFFu) {
                    /* poll uses `mov.b`, so this is strictly an 8-bit read */
                }
                --sector_count;
            } while (sector_count != 0u);

            /* 0x0868–0x0896: program the 16 header words byte by byte.
               `shlr8` makes the source progression explicitly unsigned. */
            source = 0xAC010010u;
            destination = BIOS_FLASH_BACKUP_ID;
            word_count = 0x10u;
            do {
                uint32_t word = hal_mmio_read32(source);
                uint32_t byte_count = 4u;
                source += 4u;
                do {
                    volatile uint32_t delay = 0x00001FFFu;
                    hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK1, 0xAAu);
                    hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK2, 0x55u);
                    hal_mmio_write8(BIOS_FLASH_CMD_UNLOCK1, 0xA0u);
                    hal_mmio_write8(destination, (uint8_t)word);
                    do {
                        /* 0x0886 is `nop`; volatile preserves the `dt` delay. */
                        --delay;
                    } while (delay != 0u);
                    ++destination;
                    word >>= 8;
                    --byte_count;
                } while (byte_count != 0u);
                --word_count;
            } while (word_count != 0u);

            gfx_wait_vsync_n(0xB4u);
            boot_launch_game();
        }
        --count;
    } while (count != 0u);

    boot_launch_game();
}
