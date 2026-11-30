// GD-DMA G1 respaldado por el cartucho: arranque, temporizacion, interrupcion, aborto.
#include <cstdint>

#include "aw_cart.h"
#include "doctest.h"
#include "dream/runtime/system.h"
#include "g1_dma.h"
#include "synth_rom.h"

using kofxi::AwCart;
using kofxi::G1Dma;

namespace {
struct Rig {
    dream::System sys;
    synth::Rom rom;
    AwCart cart{rom.img};
    G1Dma g1{sys.sched, sys.holly, sys.memory, &cart};
    void w(std::uint32_t off, std::uint32_t v) { g1.write(G1Dma::kBase + off, v, 4); }
    void cw(std::uint32_t reg, std::uint32_t v) { cart.write(reg, v, 2); }
    void go(std::uint32_t dest, std::uint32_t len) {
        w(G1Dma::kGdStar, dest);
        w(G1Dma::kGdLen, len);
        w(G1Dma::kGdDir, 1);
        w(G1Dma::kGdEn, 1);
        w(G1Dma::kGdSt, 1);
    }
    std::uint8_t ram(std::uint32_t phys) { return sys.memory.read8(0xA0000000u | phys); }
};
}  // namespace

TEST_CASE("g1dma: DMA de records MPR llega a RAM, tarda len*27 ciclos y levanta GdromDma") {
    Rig r;
    r.cw(AwCart::kMprRecordIndex, 8);  // record 8 -> mpr_offset + 0x200 (el 3 lleva la tabla de archivos)
    r.go(0x0C200000u, 4 * 0x40);       // 4 records, como cart_io_start_mpr_record_dma
    CHECK(r.g1.reg(G1Dma::kGdSt) == 1);
    CHECK(r.g1.read(G1Dma::kBase + G1Dma::kGdSt, 4) == 1);
    r.sys.sched.advance(256 * 27 - 1);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 1);
    CHECK_FALSE(r.sys.holly.raised(dream::holly::Irq::GdromDma));
    r.sys.sched.advance(1);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 0);
    CHECK(r.sys.holly.raised(dream::holly::Irq::GdromDma));
    CHECK(r.g1.reg(G1Dma::kGdLenD) == 256);
    CHECK(r.g1.reg(G1Dma::kGdStarD) == 0x0C200100u);
    for (std::uint32_t i = 0; i < 256; ++i)
        REQUIRE(r.ram(0x0C200000u + i) == synth::pat(0x02000000u + 8 * 0x40 + i));
}

TEST_CASE("g1dma: rafagas de 1024 bytes, una por evento") {
    Rig r;
    r.cw(AwCart::kMprRecordIndex, 0);
    r.go(0x0C300000u, 2500);  // se redondea a 2528 (multiplo de 32)
    r.sys.sched.advance(1024 * 27);
    CHECK(r.g1.reg(G1Dma::kGdLenD) == 1024);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 1);
    r.sys.sched.advance(1024 * 27);
    CHECK(r.g1.reg(G1Dma::kGdLenD) == 2048);
    r.sys.sched.advance(480 * 27);
    CHECK(r.g1.reg(G1Dma::kGdLenD) == 2528);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 0);
    CHECK(r.sys.holly.raised(dream::holly::Irq::GdromDma));
    CHECK(r.ram(0x0C300000u + 2527) == synth::pat(0x02000000u + 2527));
}

TEST_CASE("g1dma: con GDEN=0 el arranque se ignora; GDEN=0 durante el DMA lo aborta") {
    Rig r;
    r.cw(AwCart::kMprRecordIndex, 0);
    r.w(G1Dma::kGdStar, 0x0C200000u);
    r.w(G1Dma::kGdLen, 64);
    r.w(G1Dma::kGdSt, 1);  // GDEN=0
    CHECK(r.g1.reg(G1Dma::kGdSt) == 0);
    CHECK(r.g1.ignored_starts == 1);
    r.go(0x0C200000u, 4096);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 1);
    r.w(G1Dma::kGdEn, 0);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 0);
    r.sys.sched.advance(300000);
    CHECK_FALSE(r.sys.holly.raised(dream::holly::Irq::GdromDma));
    CHECK(r.g1.aborted == 1);
}

TEST_CASE("g1dma: leer mas alla del final de la ROM rellena con ceros y termina") {
    Rig r;
    // EPR: limite = mpr_offset; arrancar 32 bytes antes del final -> 32 reales + 32 ceros
    r.cw(AwCart::kEprOffsetL, static_cast<std::uint32_t>((0x02000000u - 32) / 2) & 0xFFFF);
    r.cw(AwCart::kEprOffsetH, static_cast<std::uint32_t>((0x02000000u - 32) / 2) >> 16);
    for (std::uint32_t i = 0; i < 64; ++i) r.sys.memory.write8(0xAC240000u + i, 0xEE);
    r.go(0x0C240000u, 64);
    r.sys.sched.advance(64 * 27 + 10);
    CHECK(r.g1.reg(G1Dma::kGdSt) == 0);
    CHECK(r.sys.holly.raised(dream::holly::Irq::GdromDma));
    CHECK(r.cart.dma_past_end == 1);
    CHECK(r.ram(0x0C240000u + 63) == 0);
}

TEST_CASE("g1dma: un segundo arranque con el DMA en curso no reinicia nada") {
    Rig r;
    r.cw(AwCart::kMprRecordIndex, 8);
    r.go(0x0C200000u, 4096);
    r.sys.sched.advance(1024 * 27);  // primera rafaga hecha
    r.w(G1Dma::kGdSt, 1);
    CHECK(r.g1.transfers == 1);
    CHECK(r.g1.reg(G1Dma::kGdLenD) == 1024);
    CHECK(r.cart.dma_starts == 1);
}
