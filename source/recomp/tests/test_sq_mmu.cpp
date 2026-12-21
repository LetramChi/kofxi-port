#include <doctest.h>
#include <stdexcept>
#include "dream/runtime/mem/dc_memory.h"

using dream::mem::DcMemory;

TEST_CASE("UNI observer sees direct RAM reads and scoped instruction PCs") {
    DcMemory m;
    constexpr std::uint32_t addr=0x8C200000u;
    m.write64(addr,0xFEDCBA9876543210ull);
    unsigned calls=0;
    std::uint32_t observed_addr=0,observed_pc=0;
    std::uint64_t observed_value=0;
    unsigned observed_size=0;
    m.on_ram_read=[&](std::uint32_t a,std::uint64_t v,unsigned s) {
        ++calls; observed_addr=a; observed_value=v; observed_size=s;
        observed_pc=m.read_instruction_pc;
    };
    CHECK(m.read8(0x0C200000u)==0x10u);
    CHECK(observed_addr==0x0C200000u); CHECK(observed_size==1); CHECK(observed_pc==0);
    CHECK(m.read16_at(0x8C08304Cu,0xAC200000u)==0x3210u);
    CHECK(observed_pc==0x8C08304Cu); CHECK(observed_size==2);
    CHECK(m.read_instruction_pc==0);
    CHECK(m.read32(0xCC200000u)==0x76543210u);
    CHECK(observed_pc==0); CHECK(observed_size==4);
    CHECK(m.read64_at(0x8C090000u,addr)==0xFEDCBA9876543210ull);
    CHECK(observed_value==0xFEDCBA9876543210ull); CHECK(observed_size==8); CHECK(calls==4);
    m.read_instruction_pc=0x1234;
    m.on_ram_read=[](std::uint32_t,std::uint64_t,unsigned) { throw std::runtime_error("observer"); };
    CHECK_THROWS_AS(m.read16_at(0x8C08304Cu,addr),std::runtime_error);
    CHECK(m.read_instruction_pc==0x1234);
    m.on_ram_read={}; m.read_instruction_pc=0;
    CHECK(m.read64(addr)==0xFEDCBA9876543210ull);
}

namespace {
void map_page(DcMemory& m, unsigned slot, unsigned va, unsigned pa, unsigned flags) {
    m.write32(0xF6000000u + slot * 256, va | 0x100u);
    m.write32(0xF7000000u + slot * 256, pa | flags | 0x100u);
}
void fill_queue(DcMemory& m, unsigned va) {
    for (unsigned i = 0; i < 8; ++i) m.write32(va + i * 4, 0x12340000u + i);
}
}

TEST_CASE("SQ uses QACR with MMU off, UTLB with MMU on") {
    DcMemory m;
    constexpr unsigned va = 0xE0100040u;
    fill_queue(m, va);
    m.set_qacr(0, 0x0C);
    m.sq_flush(va);
    CHECK(m.read32(0x0C100040u) == 0x12340000u);
    map_page(m, 17, 0xE0100000u, 0x0C200000u, 0xBE);
    m.write32(0xFF000010u, 1);
    m.set_qacr(0, 0);
    m.sq_flush(va);
    CHECK(m.read32(0x0C200040u) == 0x12340000u);
    CHECK(m.read32(0x0C20005Cu) == 0x12340007u);
    CHECK(m.read32(0xF6001100u) == 0xE0100300u);
    m.write32(0xFF000010u, 5);
    CHECK(m.read32(0xFF000010u) == 1);
    CHECK((m.read32(0xF6001100u) & 0x100u) == 0);
    CHECK_THROWS_AS(m.sq_flush(va), std::runtime_error);
}

TEST_CASE("SQ page sizes, ASIDs and second queue") {
    for (unsigned size = 0; size < 4; ++size) {
        DcMemory m;
        const unsigned flags = ((size & 1u) << 4) | ((size & 2u) << 6);
        map_page(m, 3, 0xE0200007u, 0x0C400000u, flags);
        m.write32(0xFF000010u, 1);
        constexpr unsigned va = 0xE0200060u;
        fill_queue(m, va);
        CHECK_THROWS_AS(m.sq_flush(va), std::runtime_error);
        m.write32(0xFF000000u, 7);
        m.sq_flush(va);
        CHECK(m.read32(0x0C400060u) == 0x12340000u);
        CHECK(m.read32(0x0C40007Cu) == 0x12340007u);
        map_page(m, 4, 0xE0200007u, 0x0C500000u, flags);
        CHECK_THROWS_AS(m.sq_flush(va), std::runtime_error);
    }
}

// 0.9.28: the direct main-RAM path of the tagged reads and of the 8/16-bit stores gives the same bytes as
// the virtual path, and an observer turns it off.
TEST_CASE("0.9.28 fast tagged RAM reads and 8/16-bit stores match the virtual path") {
    DcMemory slow, fast;
    fast.enable_fast_writes();
    dream::Memory& a = slow;
    dream::Memory& b = fast;
    const std::uint32_t addrs[] = {0x8C200001u, 0x0C3FFFFEu, 0xAC123456u, 0xCDFFFFF0u, 0x8C000000u};
    std::uint32_t seed = 0x12345u;
    for (int round = 0; round < 2000; ++round) {
        seed = seed * 1103515245u + 12345u;
        const std::uint32_t addr = addrs[round % 5] + ((seed >> 8) & 0x3Fu);
        switch (round % 3) {
            case 0: a.write8_at(1, addr, static_cast<std::uint8_t>(seed)); b.write8_at(1, addr, static_cast<std::uint8_t>(seed)); break;
            case 1: a.write16_at(1, addr & ~1u, static_cast<std::uint16_t>(seed)); b.write16_at(1, addr & ~1u, static_cast<std::uint16_t>(seed)); break;
            default: a.write32_at(1, addr & ~3u, seed); b.write32_at(1, addr & ~3u, seed); break;
        }
        CHECK(a.read8_at(2, addr) == b.read8_at(2, addr));
        CHECK(a.read16_at(2, addr & ~1u) == b.read16_at(2, addr & ~1u));
        CHECK(a.read32_at(2, addr & ~3u) == b.read32_at(2, addr & ~3u));
    }
    // An observer turns the direct path off: the reads are seen again with their PC.
    unsigned seen = 0;
    std::uint32_t pc = 0;
    fast.on_ram_read = [&](std::uint32_t, std::uint64_t, unsigned) { ++seen; pc = fast.read_instruction_pc; };
    fast.enable_fast_writes();
    (void)b.read16_at(0x8C0A0000u, 0x8C200000u);
    CHECK(seen == 1);
    CHECK(pc == 0x8C0A0000u);
}
