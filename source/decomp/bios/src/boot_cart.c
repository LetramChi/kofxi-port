/* boot_cart.c — comprobación de cabecera del cartucho y ERROR 01. */

#include "boot.h"
#include "gfx.h"

#include "hal_mmio.h"
#include "hal_rom.h"

/* 0x00000538 | boot_cart_check | verified */
void boot_cart_check(void)
{
    uint32_t header = 0xAC010000u;
    uint32_t signature = 0x00000A00u;
    uint32_t count = 4u;

    do {
        uint32_t expected = rom_rd_u32le(signature);
        uint32_t actual = hal_mmio_read32(header);
        signature += 4u;
        header += 4u;

        if (actual != expected) {
            uint32_t r1;
            uint32_t r2;
            uint32_t r3;
            uint32_t r0;

            gfx_draw_string(0x00000C4Du, 0xA5041200u, 8u);
            gfx_draw_string(0x00000C55u, 0xA504B060u, 0x22u);
            gfx_wait_vsync_n(0xB4u);

            /* 0x057A–0x0586: framebuffer base, word count, and fill are
               literals from 0x0698–0x06A0.  Keep the 32-bit write pattern. */
            r1 = 0xA5096000u;
            r2 = 0x00025800u;
            r0 = 0x10821082u;
            do {
                hal_mmio_write32(r1, r0);
                r1 += 4u;
                --r2;
            } while (r2 != 0u);

            /* 0x0588–0x05B4: first sparse pattern. */
            r1 = 0xA5096000u;
            r2 = 0x00000500u;
            r3 = 0x00000015u;
            do {
                uint32_t r4 = r1;
                uint32_t r5 = 0x000001E0u;
                r0 = 0x0000FFFFu;
                if (r3 == 0x00000001u) {
                    r0 = 0xFFFF0000u;
                }
                do {
                    hal_mmio_write32(r4, r0);
                    r4 += r2;
                    --r5;
                } while (r5 != 0u);
                r1 += 0x00000040u;
                if (r3 == 0x00000002u) {
                    r1 -= 0x00000004u;
                }
                --r3;
            } while (r3 != 0u);

            /* 0x05B6–0x05EC: second sparse pattern. */
            r1 = 0xA5096000u;
            r2 = 0x00000010u;
            do {
                uint32_t r6 = r1;
                uint32_t r5 = 0x00000003u;
                do {
                    uint32_t r4 = r6;
                    uint32_t r3_inner = 0x00000140u;
                    r0 = 0x528A528Au;
                    if (r5 == 0x00000002u) {
                        r0 = 0xAD55AD55u;
                    }
                    do {
                        hal_mmio_write32(r4, r0);
                        r4 += 4u;
                        --r3_inner;
                    } while (r3_inner != 0u);
                    r6 += 0x00000500u;
                    --r5;
                } while (r5 != 0u);
                r1 += 0x0000A000u;
                if (r2 == 0x00000002u) {
                    r1 -= 0x00000A00u;
                }
                --r2;
            } while (r2 != 0u);

            /* 0x05EE–0x0606: all-ones fill. */
            r1 = 0xA50C86C0u;
            r2 = 0x000000A2u;
            do {
                uint32_t r4 = r1;
                r0 = 0xFFFFFFFFu;
                uint32_t r3_inner = 0x00000060u;
                do {
                    hal_mmio_write32(r4, r0);
                    r4 += 4u;
                    --r3_inner;
                } while (r3_inner != 0u);
                r1 += 0x00000500u;
                --r2;
            } while (r2 != 0u);

            /* 0x0608–0x0614: final solid fill before the 16-bit pattern. */
            r1 = 0xA5192000u;
            r2 = 0x00025800u;
            r0 = 0x10821082u;
            do {
                hal_mmio_write32(r1, r0);
                r1 += 4u;
                --r2;
            } while (r2 != 0u);

            /* 0x0616–0x0652: copy 16-bit ROM words as replicated
               32-bit pixels.  The high/low duplication is `shll16; or`. */
            r1 = 0x00000714u;
            r2 = 0xA51B5080u;
            r3 = 0x00000004u;
            do {
                uint32_t r7 = r2;
                uint32_t r4 = 0x00000010u;
                do {
                    uint32_t pixel = (uint32_t)(int32_t)(int16_t)rom_rd_u16le(r1);
                    uint32_t r8;
                    uint32_t r5 = 0x00000040u;
                    r1 += 2u;
                    pixel &= 0x0000FFFFu;
                    pixel = (pixel << 16) | pixel;
                    r8 = r7;
                    do {
                        uint32_t r9 = r8;
                        uint32_t r6 = 0x00000010u;
                        do {
                            hal_mmio_write32(r9, pixel);
                            r9 += 4u;
                            --r6;
                        } while (r6 != 0u);
                        r8 += 0x00000500u;
                        --r5;
                    } while (r5 != 0u);
                    r7 += 0x00000040u;
                    --r4;
                } while (r4 != 0u);
                r2 += 0x00014000u;
                --r3;
            } while (r3 != 0u);

            /* 0x0654–0x0672 never returns. */
            for (;;) {
                uint32_t source = 0x00000794u;
                uint32_t blink = 0x00000002u;
                do {
                    hal_mmio_write32(0xA05F8050u, rom_rd_u32le(source));
                    source += 4u;
                    hal_mmio_write32(0xA05F8054u, rom_rd_u32le(source));
                    source += 4u;
                    gfx_wait_vsync_n(0x00000258u);
                    --blink;
                } while (blink != 0u);
            }
        }
        --count;
    } while (count != 0u);

    boot_backup_check();
}
