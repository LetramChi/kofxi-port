/* 0x000003D0 | boot_video_show_logo | lifted */

#include <stdint.h>

#include "boot.h"
#include "gfx.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

#define BOOT_VIDEO_FB_STRIDE       0x00000500u
#define BOOT_VIDEO_FB_DWORD_COUNT  0x00025800u
#define BOOT_VIDEO_LOGO_FILL        0xFFFFFFFFu
#define BOOT_VIDEO_SPLASH_FILL      0x528A528Au
#define BOOT_VIDEO_SPLASH_VSYNCS    0x0000012Cu
#define BOOT_VIDEO_ERROR_MARKER     0x0CFFFFFCu
#define BOOT_VIDEO_ERROR_VALUE      0x000000FFu
#define BOOT_VIDEO_ERROR00_ROM      0x00000C34u
#define BOOT_VIDEO_MAINMEM_ROM      0x00000C3Cu

void boot_video_show_logo(void)
{
    uint32_t addr;
    uint32_t count;
    uint32_t control;

    hal_mmio_write32(PVR_FB_R_SOF1, 0u);
    hal_mmio_write32(PVR_FB_R_SOF2, BOOT_VIDEO_FB_STRIDE);

    control = hal_mmio_read32(PVR_FB_W_CTRL);
    control = (control & ~0x8u) | 0x8u;
    hal_mmio_write32(PVR_FB_W_CTRL, control);

    addr = VRAM64_BASE;
    count = BOOT_VIDEO_FB_DWORD_COUNT;
    do {
        hal_mmio_write32(addr, BOOT_VIDEO_LOGO_FILL);
        addr += 4u;
        count--;
    } while (count != 0u);

    gfx_blit_rom_to_vram(BOOT_VIDEO_FB_STRIDE, 0x00001498u,
                         0xA503E458u, 0x0000003Cu, 0x00000048u);
    gfx_blit_rom_to_vram(BOOT_VIDEO_FB_STRIDE, 0x00005818u,
                         0xA5043548u, 0x00000058u, 0x00000030u);
    gfx_blit_rom_to_vram(BOOT_VIDEO_FB_STRIDE, 0x00009A18u,
                         0xA5052668u, 0x00000010u, 0x00000010u);

    boot_video_splash_wait();
}

/* 0x00000484 | boot_video_splash_wait | lifted */
void boot_video_splash_wait(void)
{
    uint32_t addr;
    uint32_t count;
    uint32_t control;

    control = hal_mmio_read32(PVR_FB_R_CTRL);
    hal_mmio_write32(PVR_FB_R_CTRL, control | 0x5u);

    while ((hal_mmio_read32(PVR_SPG_STATUS) & PVR_SPG_STATUS_VSYNC) != 0u) {
        /* Wait for the currently asserted vertical-sync bit to clear. */
    }

    control = hal_mmio_read32(PVR_VO_CONTROL);
    hal_mmio_write32(PVR_VO_CONTROL, control & ~0x8u);

    gfx_wait_vsync_n(BOOT_VIDEO_SPLASH_VSYNCS);

    control = hal_mmio_read32(PVR_VO_CONTROL);
    hal_mmio_write32(PVR_VO_CONTROL, control | 0x8u);

    addr = VRAM64_BASE;
    count = BOOT_VIDEO_FB_DWORD_COUNT;
    do {
        hal_mmio_write32(addr, BOOT_VIDEO_SPLASH_FILL);
        addr += 4u;
        count--;
    } while (count != 0u);

    control = hal_mmio_read32(PVR_VO_CONTROL);
    hal_mmio_write32(PVR_VO_CONTROL, control & ~0x8u);

    if (hal_mmio_read32(BOOT_VIDEO_ERROR_MARKER) != BOOT_VIDEO_ERROR_VALUE) {
        boot_cart_check();
    }

    gfx_draw_string(BOOT_VIDEO_ERROR00_ROM, 0xA5041200u, 0x00000008u);
    gfx_draw_string(BOOT_VIDEO_MAINMEM_ROM, 0xA504B168u, 0x00000011u);
    /* 0x04EA: bra 0x04EA (bucle infinito sin efectos) */
    hal_sh4_halt();
}
