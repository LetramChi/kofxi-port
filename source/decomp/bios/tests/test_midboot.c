#include <assert.h>
#include <setjmp.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#include "boot.h"
#include "gfx.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_sh4.h"

enum stop_reason {
    STOP_NONE,
    STOP_HW,
    STOP_CART,
    STOP_DRAW_ERROR
};

static jmp_buf stop_env;
static enum stop_reason stopped;
static uint32_t coin_value;
static uint32_t dma_reads;
static uint32_t mem_read_seed;
static uint32_t mem_reads;
static uint32_t mem_writes;
static uint32_t vram_writes;
static uint32_t marker_value;
static uint32_t marker_writes;
static uint32_t force_mismatch;
static uint32_t draw_count;
static uint32_t blit_count;
static uint32_t vsync_count;
static uint32_t write_addr[16];
static uint32_t write_value[16];
static uint32_t write_count;

static uint32_t lfsr(uint32_t seed)
{
    uint32_t bit = (seed ^ (seed >> 1) ^ (seed >> 21) ^
                    (seed >> 31) ^ 1u) & 1u;
    return bit | (seed << 1);
}

static void reset_state(void)
{
    stopped = STOP_NONE;
    coin_value = 1u;
    dma_reads = 0u;
    mem_read_seed = 0x80000000u;
    mem_reads = 0u;
    mem_writes = 0u;
    vram_writes = 0u;
    marker_value = 0u;
    marker_writes = 0u;
    force_mismatch = 0u;
    draw_count = 0u;
    blit_count = 0u;
    vsync_count = 0u;
    write_count = 0u;
}

uint32_t gfx_lfsr_next(uint32_t seed)
{
    return lfsr(seed);
}

void gfx_blit_rom_to_vram(uint32_t stride, uint32_t src, uint32_t dst,
                          uint32_t width, uint32_t height)
{
    static const uint32_t expected[3][5] = {
        {0x500u, 0x1498u, 0xA503E458u, 0x3Cu, 0x48u},
        {0x500u, 0x5818u, 0xA5043548u, 0x58u, 0x30u},
        {0x500u, 0x9A18u, 0xA5052668u, 0x10u, 0x10u}
    };
    assert(blit_count < 3u);
    assert(stride == expected[blit_count][0]);
    assert(src == expected[blit_count][1]);
    assert(dst == expected[blit_count][2]);
    assert(width == expected[blit_count][3]);
    assert(height == expected[blit_count][4]);
    blit_count++;
}

void gfx_wait_vsync_n(uint32_t count)
{
    vsync_count = count;
}

void gfx_draw_string(uint32_t rom_off, uint32_t dst, uint32_t len)
{
    if (draw_count == 0u) {
        assert(rom_off == 0xC34u && dst == 0xA5041200u && len == 8u);
    } else {
        assert(rom_off == 0xC3Cu && dst == 0xA504B168u && len == 17u);
    }
    draw_count++;
    if (draw_count == 2u) {
        stopped = STOP_DRAW_ERROR;
        longjmp(stop_env, 1);
    }
}

uint8_t hal_mmio_read8(uint32_t addr) { (void)addr; return 0u; }
uint16_t hal_mmio_read16(uint32_t addr) { (void)addr; return 0u; }

uint32_t hal_mmio_read32(uint32_t addr)
{
    if (addr >= SDRAM_P2_BASE && addr <= SDRAM_P2_BASE + 0x00FFFFFCu) {
        mem_read_seed = lfsr(mem_read_seed);
        mem_reads++;
        return force_mismatch ? (mem_read_seed ^ 1u) : mem_read_seed;
    }
    if (addr == SB_GDST) {
        return dma_reads++ == 0u ? 1u : 0u;
    }
    if (addr == AW_COIN_INPUT) {
        return coin_value;
    }
    if (addr == PVR_SPG_STATUS) {
        return 0u;
    }
    if (addr == 0x0CFFFFFCu) {
        return marker_value;
    }
    return 0u;
}

/* test_video_error se corta en el primer gfx_draw_string, antes del halt. */
void hal_sh4_halt(void)
{
    abort();
}

void hal_mmio_write8(uint32_t addr, uint8_t value)
{
    (void)addr;
    (void)value;
    assert(0);
}

void hal_mmio_write16(uint32_t addr, uint16_t value)
{
    (void)addr;
    (void)value;
    assert(0);
}

void hal_mmio_write32(uint32_t addr, uint32_t value)
{
    if (write_count < 16u) {
        write_addr[write_count] = addr;
        write_value[write_count] = value;
    }
    write_count++;
    if (addr >= SDRAM_P2_BASE && addr <= SDRAM_P2_BASE + 0x00FFFFFCu) {
        mem_writes++;
    }
    if (addr >= VRAM64_BASE && addr < VRAM64_BASE + 0x00096000u) {
        vram_writes++;
    }
    if (addr == 0x0CFFFFFCu) {
        marker_writes++;
        marker_value = value;
    }
}

void boot_hw_stop(void)
{
    stopped = STOP_HW;
    longjmp(stop_env, 1);
}

void boot_cart_check(void)
{
    stopped = STOP_CART;
    longjmp(stop_env, 1);
}

static void test_memtest(void)
{
    reset_state();
    if (setjmp(stop_env) == 0) {
        boot_memtest_run();
    }
    assert(stopped == STOP_HW);
    assert(mem_writes == 0x00400000u);
    assert(mem_reads == 0x00400000u);
}

static void test_hw(void)
{
    reset_state();
    coin_value = 0u;
    if (setjmp(stop_env) == 0) {
        boot_hw_init();
    }
    assert(stopped == STOP_CART);
    assert(write_addr[0] == SB_GDAPRO && write_value[0] == 0x8843007Fu);
    assert(write_addr[9] == SB_GDST && write_value[9] == 1u);
    assert(dma_reads == 2u);
}

static void test_memtest_failure(void)
{
    reset_state();
    force_mismatch = 1u;
    if (setjmp(stop_env) == 0) {
        boot_memtest_run();
    }
    assert(stopped == STOP_HW);
    assert(mem_writes == 0x00400000u);
    assert(mem_reads == 1u);
    assert(marker_writes == 1u);
    assert(marker_value == 0xFFu);
}

static void test_video_normal(void)
{
    reset_state();
    if (setjmp(stop_env) == 0) {
        boot_video_show_logo();
    }
    assert(stopped == STOP_CART);
    assert(blit_count == 3u);
    assert(vsync_count == 300u);
    assert(vram_writes == 2u * 0x00025800u);
    assert(draw_count == 0u);
}

static void test_video_error(void)
{
    reset_state();
    marker_value = 0xFFu;
    if (setjmp(stop_env) == 0) {
        boot_video_splash_wait();
    }
    assert(stopped == STOP_DRAW_ERROR);
    assert(vsync_count == 300u);
    assert(vram_writes == 0x00025800u);
    assert(draw_count == 2u);
}

int main(void)
{
    test_memtest();
    test_memtest_failure();
    test_hw();
    test_video_normal();
    test_video_error();
    puts("midboot tests: PASS");
    return 0;
}
