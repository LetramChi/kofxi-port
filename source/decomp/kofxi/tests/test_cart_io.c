#include <stdio.h>
#include <stdint.h>
#include "cart_io.h"
#include "hal_mem.h"
#include "hal_regs.h"
#include "kofxi_stub.h"

static int failures;
#define CHECK(c) do { if (!(c)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; \
} } while (0)

static void event(size_t i, uint8_t width, uint32_t addr, uint32_t value,
                  uint32_t writes)
{
    const KofxiMmioEvent *e = &kofxi_stub_state()->mmio[i];
    CHECK(e->is_write == 1u);
    CHECK(e->width == width);
    CHECK(e->addr == addr);
    CHECK(e->value == value);
    CHECK(e->mem_writes_before == writes);
}

static void test_bank_context(void)
{
    KofxiStubState *s;
    kofxi_stub_reset();
    hal_mem_write32(0x8C148140u, 0xAABBCCDDu);
    s = kofxi_stub_state();
    cart_io_select_mpr_bank(0xF123u);
    CHECK(s->mmio_count == 3u);
    event(0, 16, AW_EPR_OFFSETL, 0xFFFFu, 1);
    event(1, 16, AW_EPR_OFFSETH, 0x7Fu, 1);
    event(2, 16, AW_PIO_DATA, 0xF123u, 1);
    CHECK(hal_mem_read32(0x8C148140u) == 0xAABBF123u);
    CHECK(s->mem_write16_count == 1u);
    hal_mem_write32(0x8C148144u, 0xDEADBEEFu);
    {
        uint64_t reads = s->mem_read32_count;
        CHECK(cart_io_get_reader_context() == 0xDEADBEEFu);
        CHECK(s->mem_read32_count == reads + 1u);
    }
}

static void test_dma_guards(void)
{
    KofxiStubState *s;
    unsigned i;
    for (i = 0; i < 2; ++i) {
        kofxi_stub_reset();
        hal_mem_write32(0x8C148150u + i * 4u, 0x80000000u);
        s = kofxi_stub_state();
        CHECK(cart_io_start_mpr_record_dma(1u, 0, 0) == -1);
        CHECK(s->mem_read32_count == i + 1u);
        CHECK(s->mem_write_seq == 1u);
        CHECK(s->mmio_count == 0u && s->cache_invalidate_count == 0u);
    }
    kofxi_stub_reset();
    s = kofxi_stub_state();
    CHECK(cart_io_start_mpr_record_dma(1u, 0, 0) == 0);
    CHECK(cart_io_start_mpr_record_dma(0x8C008001u, 0, 1) == -3);
    CHECK(s->mem_write_seq == 0u);
    CHECK(s->mmio_count == 0u && s->cache_invalidate_count == 0u);
}

static void dma(uint32_t dest, int32_t count, int cache)
{
    KofxiStubState *s;
    kofxi_stub_reset();
    s = kofxi_stub_state();
    CHECK(cart_io_start_mpr_record_dma(dest, 0xFEDCu, count) == 0);
    CHECK(s->mmio_count == 9u);
    CHECK(s->cache_invalidate_count == (size_t)cache);
    if (cache) {
        CHECK(s->cache_addr == dest);
        CHECK(s->cache_length == ((uint32_t)count << 6));
        CHECK(s->cache_mem_writes_before == 0u && s->cache_mmio_before == 0u);
    }
    event(0, 16, AW_EPR_OFFSETL, 0xFFFFu, 1);
    event(1, 16, AW_EPR_OFFSETH, 0x7Fu, 1);
    event(2, 16, AW_PIO_DATA, 0, 1);
    event(3, 16, AW_MPR_RECORD_INDEX, 0xFEDCu, 2);
    event(4, 32, SB_GDSTAR, dest & 0x1FFFFFE0u, 2);
    event(5, 32, SB_GDLEN, (uint32_t)count << 6, 2);
    event(6, 32, SB_GDDIR, 1, 2);
    event(7, 32, SB_GDEN, 1, 2);
    event(8, 32, SB_GDST, 1, 2);
    CHECK(s->mem_write32_count == 1u && s->mem_write16_count == 1u);
    CHECK(hal_mem_read32(0x8C148150u) == 1u);
    CHECK(cart_io_start_mpr_record_dma(dest, 0, count) == -1);
    CHECK(s->mmio_count == 9u);
}

#define ENTRY 0x8C020040u
#define SP 0x8C00F000u
static void seek_setup(uint32_t size, uint32_t position, uint32_t stale)
{
    kofxi_stub_reset();
    hal_mem_write32(0x8C148148u, ENTRY - 64u);
    hal_mem_write32(ENTRY, 1u);
    hal_mem_write32(ENTRY + 4u, 2u);
    hal_mem_write32(ENTRY + 12u, 0x12345678u);
    hal_mem_write32(ENTRY + 24u, size);
    hal_mem_write32(ENTRY + 28u, position);
    hal_mem_write32(SP - 16u, stale);
}

static void seek(int32_t offset, int32_t whence, uint32_t size,
                 uint32_t position, uint32_t stale, int32_t result,
                 uint32_t expected)
{
    uint64_t reads, writes;
    seek_setup(size, position, stale);
    reads = kofxi_stub_state()->mem_read32_count;
    writes = kofxi_stub_state()->mem_write32_count;
    CHECK(cart_io_handle_seek(2, offset, whence, SP) == result);
    /* ASM: guards, tabla releída en cada uso y frame guest completo. */
    CHECK(kofxi_stub_state()->mem_read32_count - reads ==
          (uint64_t)((whence == 1 || whence == 2 ? 18 :
                     whence == 0 ? 15 : 14) - (result == -11 ? 1 : 0)));
    CHECK(kofxi_stub_state()->mem_write32_count - writes ==
          (uint64_t)(whence >= 0 && whence <= 2 ? 5 : 4));
    CHECK(hal_mem_read32(ENTRY + 28u) == expected);
    CHECK(hal_mem_read32(ENTRY + 12u) ==
          (result == -11 ? (uint32_t)-11 : 0x12345678u));
    CHECK(hal_mem_read32(SP - 4u) == 2u);
    CHECK(hal_mem_read32(SP - 8u) == (uint32_t)offset);
    CHECK(hal_mem_read32(SP - 12u) == (uint32_t)whence);
}

int main(void)
{
    unsigned i;
    test_bank_context();
    test_dma_guards();
    for (i = 0; i < 8; ++i)
        dma((i << 29) | 0x0C008000u, 2, i != 5 && i != 7);
    dma(0x8C008000u, -1, 1);
    dma(0x8C008000u, 0x04000000, 1); /* longitud DMA con wrap a cero */
    seek(100, 0, 100, 20, 77, 0, 100);
    seek(-1, 0, 100, 20, 77, -11, 20);
    seek(1, 0, 0x80000000u, 20, 77, 0, 1);
    seek(-5, 1, 100, 20, 77, 0, 15);
    seek(10, 1, 100, 0xFFFFFFFEu, 77, 0, 8);
    seek(10, 2, 100, 20, 77, 0, 90);
    seek(-1, 2, 100, 20, 77, -11, 20);
    seek(101, 2, 100, 20, 77, -11, 20);
    seek(999, 3, 100, 20, 42, 0, 42);
    seek(0, -1, 100, 20, 101, -11, 20);
    for (i = 0; i < 2; ++i) {
        seek_setup(100, 20, 77);
        hal_mem_write32(ENTRY + i * 4u, 0);
        CHECK(cart_io_handle_seek(2, 0, 0, SP) == -8);
        CHECK(hal_mem_read32(ENTRY + 28u) == 20);
        CHECK(hal_mem_read32(ENTRY + 12u) == 0x12345678u);
        CHECK(hal_mem_read32(SP - 16u) == 77);
    }
    return failures ? 1 : 0;
}
