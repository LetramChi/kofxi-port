// Cartucho AW: formulas de offset de cada modo (Flycast awcartridge.cpp recalc_dma_offset) y banco.
#include <cstdint>
#include <vector>

#include "aw_cart.h"
#include "doctest.h"
#include "synth_rom.h"

using kofxi::AwCart;

namespace {
struct Rig {
    synth::Rom rom;
    AwCart cart{rom.img};
    void w(std::uint32_t reg, std::uint32_t v) { cart.write(reg, v, 2); }
    std::vector<std::uint8_t> dma(std::uint32_t n) {
        std::vector<std::uint8_t> out;
        while (out.size() < n) {
            std::uint8_t b[32];
            const std::uint32_t got = cart.dma_read(b, static_cast<std::uint32_t>(n - out.size()));
            if (!got) break;
            out.insert(out.end(), b, b + got);
        }
        return out;
    }
    // Comprueba que los siguientes n bytes del DMA son pat(abs+i).
    bool matches(std::uint32_t abs, std::uint32_t n) {
        auto d = dma(n);
        if (d.size() != n) return false;
        for (std::uint32_t i = 0; i < n; ++i)
            if (d[i] != synth::pat(abs + i)) return false;
        return true;
    }
    void select_bank(std::uint32_t bank) {  // la secuencia de cart_io_select_mpr_bank (0x8C03FBD4)
        w(AwCart::kEprOffsetL, 0xFFFF);
        w(AwCart::kEprOffsetH, 0x7F);
        w(AwCart::kPioData, bank);
    }
};
}  // namespace

TEST_CASE("awcart: mpr_offset sale de la cabecera (0x58)") {
    Rig r;
    CHECK(r.cart.mpr_offset() == 0x02000000u);
}

TEST_CASE("awcart: modo EPR, dma = epr_offset*2 y limite = mpr_offset") {
    Rig r;
    r.w(AwCart::kEprOffsetL, 0x0234);
    r.w(AwCart::kEprOffsetH, 0x0000);
    CHECK(r.cart.dma_offset() == 0x0468u);
    CHECK(r.cart.dma_limit() == 0x02000000u);
    CHECK(r.matches(0x0468, 96));  // tres bloques de 32
    CHECK(r.cart.dma_offset() == 0x0468u + 96);
    // la mitad alta del offset cuenta (bit 16 -> byte 0x20000*... queda fuera del segmento -> ceros)
    r.w(AwCart::kEprOffsetL, 0x0010);
    r.w(AwCart::kEprOffsetH, 0x0001);
    CHECK(r.cart.dma_offset() == 0x00010010u * 2);
}

TEST_CASE("awcart: modo MPR_RECORD, dma = mpr_offset + idx*0x40") {
    Rig r;
    r.w(AwCart::kMprRecordIndex, 5);
    CHECK(r.cart.dma_offset() == 0x02000000u + 5 * 0x40);
    CHECK(r.cart.dma_limit() == 0x08000000u);
    CHECK(r.matches(0x02000000u + 0x140, 64));  // record 5, 64 bytes
}

TEST_CASE("awcart: modo MPR_FILE, dma = mpr_offset + abs + file_offset*2") {
    Rig r;
    r.w(AwCart::kMprFirstFileIndex, 3);
    r.w(AwCart::kMprFileOffsetL, 0x0010);
    r.w(AwCart::kMprFileOffsetH, 0x0000);
    // abs del record 3 = 0x1000: 0x02000000 + 0x1000 + 0x10*2
    CHECK(r.cart.dma_offset() == 0x02000000u + 0x1000u + 0x20u);
    CHECK(r.matches(0x02001020u, 64));
    // offset de 32 bits: la mitad alta, y la mascara 0x7FFFFFF
    r.w(AwCart::kMprFileOffsetL, 0x0000);
    r.w(AwCart::kMprFileOffsetH, 0x0000);
    CHECK(r.cart.dma_offset() == 0x02001000u);
    r.w(AwCart::kMprFileOffsetH, 0x0001);  // 0x00010000 palabras = 0x20000 bytes
    CHECK(r.cart.dma_offset() == 0x02000000u + 0x1000u + 0x20000u);
}

TEST_CASE("awcart: centinela 0x7FFFFF + escritura PIO elige banco y se suma al offset") {
    Rig r;
    r.select_bank(2);
    CHECK(r.cart.mpr_bank() == 2);
    // el banco no recalcula por si solo (Flycast): el siguiente registro MPR lo aplica
    r.w(AwCart::kMprRecordIndex, 5);
    CHECK(r.cart.dma_offset() == 0x02000000u + 5 * 0x40 + 2 * 0x8000000u);
    CHECK(r.cart.dma_limit() == 0x14000000u);  // min(0x8000000 + 2*0x8000000, RomSize)
    CHECK(r.matches(0x12000140u, 64));
    // MPR_FILE en banco 2: abs se lee del record 3 de ESE banco
    r.w(AwCart::kMprFirstFileIndex, 3);
    r.w(AwCart::kMprFileOffsetL, 0x0008);
    CHECK(r.cart.dma_offset() == 0x02000000u + 0x1000u + 2 * 0x800u + 0x10u + 2 * 0x8000000u);
    CHECK(r.matches(0x12002010u, 32));
}

TEST_CASE("awcart: PIO solo cambia banco con epr_offset == 0x7FFFFF; bits altos se ignoran") {
    Rig r;
    r.w(AwCart::kEprOffsetL, 0x1234);
    r.w(AwCart::kEprOffsetH, 0);
    r.w(AwCart::kPioData, 3);
    CHECK(r.cart.mpr_bank() == 0);
    r.select_bank(0xFE);  // & 3
    CHECK(r.cart.mpr_bank() == 2);
}

TEST_CASE("awcart: leer mas alla del limite devuelve 0 bytes (Flycast: aborta el DMA)") {
    Rig r;
    r.w(AwCart::kEprOffsetL, 0xFFF0);
    r.w(AwCart::kEprOffsetH, 0x0100);  // epr_offset = 0x0100FFF0 -> dma 0x0201FFE0 >= mpr_offset
    CHECK(r.cart.dma_offset() >= r.cart.dma_limit());
    std::uint8_t b[32];
    CHECK(r.cart.dma_read(b, 32) == 0);
    CHECK(r.cart.dma_past_end == 1);
}

TEST_CASE("awcart: registros no manejados devuelven 0xFFFF y se cuentan") {
    Rig r;
    CHECK(r.cart.read(0x005F7008u, 2) == 0xFFFFu);
    r.cart.write(0x005F7008u, 1, 2);
    CHECK(r.cart.unhandled_reads == 1);
    CHECK(r.cart.unhandled_writes == 1);
}

TEST_CASE("awcart: AW_PIO_DATA lee una palabra en epr_offset (con banco si >= mpr_offset/2)") {
    Rig r;
    r.w(AwCart::kEprOffsetL, 0x0100);
    r.w(AwCart::kEprOffsetH, 0);
    const std::uint32_t exp = synth::pat(0x200) | (synth::pat(0x201) << 8);
    CHECK(r.cart.read(AwCart::kPioData, 2) == exp);
}

TEST_CASE("awcart: AW_PIO_DATA suma el banco cuando el offset cae en la zona de mask ROM") {
    Rig r;
    r.select_bank(2);
    r.w(AwCart::kEprOffsetL, 0x0080);
    r.w(AwCart::kEprOffsetH, 0x0100);  // palabra 0x01000080 >= mpr_offset/2
    // + banco 2 * 0x4000000 palabras = byte 0x12000100
    const std::uint32_t exp = synth::pat(0x12000100u) | (synth::pat(0x12000101u) << 8);
    CHECK(r.cart.read(AwCart::kPioData, 2) == exp);
    // el offset se recorta a 26 bits
    r.w(AwCart::kEprOffsetH, 0x0500);  // 0x05000080 & 0x3FFFFFF == 0x01000080
    CHECK(r.cart.read(AwCart::kPioData, 2) == exp);
}
