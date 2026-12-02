// Imagen ROM sintetica para los tests: el byte en el offset absoluto `o` vale pat(o), asi que
// cualquier DMA se comprueba contra el offset absoluto esperado (derivado a mano en el test).
#pragma once

#include <cstdint>
#include <vector>

#include "aw_rom.h"

namespace synth {

inline std::uint8_t pat(std::uint32_t o) { return static_cast<std::uint8_t>((o * 7u) ^ (o >> 8) ^ (o >> 16) ^ (o >> 24) * 13u); }

constexpr std::uint32_t kMprOffset = 0x02000000u;
constexpr std::uint32_t kTotal = 0x14000000u;  // como kofxi
constexpr std::uint32_t kAbsFile3 = 0x1000u;   // FILE_ABS_OFFSET del record 3 (relativo a mpr_offset)

struct Rom {
    kofxi::SegmentRomImage img{kTotal};
    std::vector<std::vector<std::uint8_t>> bufs;

    void seg(std::uint32_t off, std::uint32_t len) {
        std::vector<std::uint8_t> v(len);
        for (std::uint32_t i = 0; i < len; ++i) v[i] = pat(off + i);
        bufs.push_back(std::move(v));
        img.add(off, bufs.back().data(), len, "seg");
    }
    void put32(std::size_t seg_index, std::uint32_t local, std::uint32_t v) {
        for (int i = 0; i < 4; ++i) bufs[seg_index][local + i] = static_cast<std::uint8_t>(v >> (8 * i));
    }
    // EPR (con cabecera: mpr_offset en 0x58) y, por banco, una ventana con records y datos.
    Rom() {
        seg(0, 0x4000);  // EPR
        put32(0, 0x58, kMprOffset);
        for (std::uint32_t bank = 0; bank < 3; ++bank) {
            const std::uint32_t base = kMprOffset + bank * 0x8000000u;
            seg(base, 0x4000);
            // record 3: FILE_ABS_OFFSET en +8 (relativo a mpr_offset)
            put32(bufs.size() - 1, 3 * 0x40 + 8, kAbsFile3 + bank * 0x800u);  // distinto por banco
        }
    }
};

}  // namespace synth
