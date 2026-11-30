#include <assert.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "boot.h"
#include "gfx.h"
#include "hal_mmio.h"
#include "hal_regs.h"
#include "hal_rom.h"
#include "hal_sh4.h"

enum test_mode { MODE_CART_OK, MODE_CART_BAD, MODE_BACKUP_OK,
                 MODE_BACKUP_BAD, MODE_LAUNCH };
enum stop_reason { STOP_NONE, STOP_BACKUP, STOP_LAUNCH, STOP_JUMP, STOP_BLINK };

static uint8_t rom[BIOS_ROM_SIZE];
static jmp_buf stop_env;
static enum test_mode mode;
static enum stop_reason stopped;
static uint32_t writes32;
static uint32_t writes8;
static uint32_t reads8;
static uint32_t draw_count;
static uint32_t wait_count;
static uint32_t gd_status_reads;
static uint32_t jump_addr;
static uint32_t sr_value;
static uint32_t addr_log[16];
static uint32_t value_log[16];
static uint32_t log_count;
static uint32_t addr8_log[274];
static uint8_t value8_log[274];

static void put32(uint32_t off, uint32_t value)
{
    rom[off] = (uint8_t)value;
    rom[off + 1u] = (uint8_t)(value >> 8);
    rom[off + 2u] = (uint8_t)(value >> 16);
    rom[off + 3u] = (uint8_t)(value >> 24);
}

static void reset_state(enum test_mode next_mode)
{
    mode = next_mode;
    stopped = STOP_NONE;
    writes32 = writes8 = reads8 = draw_count = wait_count = 0u;
    gd_status_reads = jump_addr = sr_value = log_count = 0u;
}

const uint8_t *hal_rom_data(void) { return rom; }

void gfx_draw_string(uint32_t off, uint32_t dst, uint32_t len)
{
    static const uint32_t expected[][3] = {
        {0xC4Du, 0xA5041200u, 8u}, {0xC55u, 0xA504B060u, 0x22u},
        {0xC77u, 0xA5041200u, 6u}, {0xC7Du, 0xA504B0C0u, 0x1Bu}
    };
    uint32_t base = mode == MODE_BACKUP_BAD ? 2u : 0u;
    assert(draw_count < 2u);
    if (off != expected[base + draw_count][0]) {
        fprintf(stderr, "draw mismatch mode=%u count=%u off=%08x expected=%08x\n",
                (unsigned)mode, draw_count, off, expected[base + draw_count][0]);
    }
    assert(off == expected[base + draw_count][0]);
    assert(dst == expected[base + draw_count][1]);
    assert(len == expected[base + draw_count][2]);
    draw_count++;
}

void gfx_wait_vsync_n(uint32_t count)
{
    wait_count++;
    if (mode == MODE_CART_BAD) {
        assert(count == (wait_count == 1u ? 0xB4u : 0x258u));
        if (wait_count == 3u) {
            stopped = STOP_BLINK;
            longjmp(stop_env, 1);
        }
    } else {
        assert(count == 0xB4u);
    }
}

uint8_t hal_mmio_read8(uint32_t addr)
{
    assert(mode == MODE_BACKUP_BAD);
    assert(addr == 0xA0010000u || addr == 0xA0018000u ||
           addr == 0xA001C000u);
    reads8++;
    return 0xFFu;
}

uint16_t hal_mmio_read16(uint32_t addr) { (void)addr; assert(0); return 0u; }

uint32_t hal_mmio_read32(uint32_t addr)
{
    if (addr == SB_GDST) {
        return gd_status_reads++ == 0u ? 1u : 0u;
    }
    if (addr >= 0xAC010000u && addr < 0xAC010100u) {
        uint32_t off = addr - 0xAC010000u;
        if (mode == MODE_CART_OK || mode == MODE_CART_BAD) {
            return mode == MODE_CART_BAD && off == 0u ? 0u : rom_rd_u32le(0xA00u + off);
        }
        if (mode == MODE_LAUNCH) {
            if (off == 0x60u) return 0x2468ACE0u;
            if (off == 0x64u) return 0x0C100000u;
            if (off == 0x68u) return 0x00100000u;
            if (off == 0x6Cu) return 0x0C020000u;
        }
        return 0x11223344u + (off - 0x10u);
    }
    if (addr >= BIOS_FLASH_BACKUP_ID && addr < BIOS_FLASH_BACKUP_ID + 0x40u) {
        uint32_t off = addr - BIOS_FLASH_BACKUP_ID;
        return mode == MODE_BACKUP_BAD && off == 0u ? 0u : 0x11223344u + off;
    }
    return 0u;
}

void hal_mmio_write8(uint32_t addr, uint8_t value)
{
    assert(writes8 < 274u);
    addr8_log[writes8] = addr;
    value8_log[writes8] = value;
    writes8++;
}

void hal_mmio_write16(uint32_t addr, uint16_t value)
{
    (void)addr;
    (void)value;
    assert(0);
}

void hal_mmio_write32(uint32_t addr, uint32_t value)
{
    if (log_count < 16u) {
        addr_log[log_count] = addr;
        value_log[log_count] = value;
    }
    log_count++;
    writes32++;
}

void hal_sh4_write_sr(uint32_t value) { sr_value = value; }

void hal_sh4_jump_to(uint32_t addr)
{
    jump_addr = addr;
    stopped = STOP_JUMP;
    longjmp(stop_env, 1);
}

void boot_backup_stop(void)
{
    stopped = STOP_BACKUP;
    longjmp(stop_env, 1);
}

void boot_launch_stop(void)
{
    stopped = STOP_LAUNCH;
    longjmp(stop_env, 1);
}

static void test_cart_ok(void)
{
    reset_state(MODE_CART_OK);
    if (setjmp(stop_env) == 0) boot_cart_check();
    assert(stopped == STOP_BACKUP && draw_count == 0u && writes32 == 0u);
}

static void test_cart_bad(void)
{
    reset_state(MODE_CART_BAD);
    if (setjmp(stop_env) == 0) boot_cart_check();
    assert(stopped == STOP_BLINK);
    assert(draw_count == 2u && wait_count == 3u);
    assert(writes32 == 413732u);
}

static void test_backup_ok(void)
{
    reset_state(MODE_BACKUP_OK);
    if (setjmp(stop_env) == 0) boot_backup_check();
    assert(stopped == STOP_LAUNCH && writes8 == 0u && draw_count == 0u);
}

static void test_backup_bad(void)
{
    static const uint32_t sectors[3] = {
        0xA0010000u, 0xA0018000u, 0xA001C000u
    };
    uint32_t i;
    reset_state(MODE_BACKUP_BAD);
    if (setjmp(stop_env) == 0) boot_backup_check();
    assert(stopped == STOP_LAUNCH);
    assert(draw_count == 2u && wait_count == 1u);
    assert(writes32 == 0x8000u);
    assert(writes8 == 274u && reads8 == 3u);
    for (i = 0u; i < 3u; ++i) {
        uint32_t n = i * 6u;
        assert(addr8_log[n] == BIOS_FLASH_CMD_UNLOCK1 && value8_log[n] == 0xAAu);
        assert(addr8_log[n + 1u] == BIOS_FLASH_CMD_UNLOCK2 && value8_log[n + 1u] == 0x55u);
        assert(addr8_log[n + 2u] == BIOS_FLASH_CMD_UNLOCK1 && value8_log[n + 2u] == 0x80u);
        assert(addr8_log[n + 3u] == BIOS_FLASH_CMD_UNLOCK1 && value8_log[n + 3u] == 0xAAu);
        assert(addr8_log[n + 4u] == BIOS_FLASH_CMD_UNLOCK2 && value8_log[n + 4u] == 0x55u);
        assert(addr8_log[n + 5u] == sectors[i] && value8_log[n + 5u] == 0x30u);
    }
    for (i = 0u; i < 64u; ++i) {
        uint32_t n = 18u + i * 4u;
        uint32_t word_off = (i / 4u) * 4u;
        uint32_t word = 0x11223344u + word_off;
        uint8_t expected = (uint8_t)(word >> ((i % 4u) * 8u));
        assert(addr8_log[n] == BIOS_FLASH_CMD_UNLOCK1 && value8_log[n] == 0xAAu);
        assert(addr8_log[n + 1u] == BIOS_FLASH_CMD_UNLOCK2 && value8_log[n + 1u] == 0x55u);
        assert(addr8_log[n + 2u] == BIOS_FLASH_CMD_UNLOCK1 && value8_log[n + 2u] == 0xA0u);
        assert(addr8_log[n + 3u] == BIOS_FLASH_BACKUP_ID + i);
        assert(value8_log[n + 3u] == expected);
    }
}

static void test_launch(void)
{
    reset_state(MODE_LAUNCH);
    if (setjmp(stop_env) == 0) boot_launch_game();
    assert(stopped == STOP_JUMP);
    assert(log_count == 9u && gd_status_reads == 2u);
    assert(addr_log[0] == AW_EPR_OFFSETL && value_log[0] == 0x12345670u);
    assert(addr_log[1] == AW_EPR_OFFSETH && value_log[1] == 0x1234u);
    assert(addr_log[2] == SB_GDSTAR && value_log[2] == 0x0C100000u);
    assert(addr_log[3] == SB_GDLEN && value_log[3] == 0x00100000u);
    assert(addr_log[4] == SB_GDDIR && value_log[4] == 1u);
    assert(addr_log[5] == SB_GDEN && value_log[5] == 1u);
    assert(addr_log[6] == SB_GDST && value_log[6] == 1u);
    assert(addr_log[7] == SB_GDEN && value_log[7] == 0u);
    assert(addr_log[8] == SH4_CCR && value_log[8] == 0x808u);
    assert(sr_value == 0x700000F0u && jump_addr == 0xAC020000u);
}

int main(void)
{
    memset(rom, 0, sizeof rom);
    put32(0xA00u, 0x54535953u);
    put32(0xA04u, 0x585F4D45u);
    put32(0xA08u, 0x20505041u);
    put32(0xA0Cu, 0x20202020u);
    put32(0x85Cu, 0xA0010000u);
    put32(0x860u, 0xA0018000u);
    put32(0x864u, 0xA001C000u);
    test_cart_ok();
    test_cart_bad();
    test_backup_ok();
    test_backup_bad();
    test_launch();
    puts("finalboot tests: PASS");
    return 0;
}
