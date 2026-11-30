// Cartucho Atomiswave (placa de ROM tipo 2, la de KOF XI): registros AW_* en 0x005F7000.
// Comportamiento tomado de Flycast core/hw/naomi/awcartridge.cpp (a su vez de MAME awboard.cpp,
// BSD-3-Clause; Flycast y dream-recomp son GPL-2.0, ADR 1). Diferencia buscada: los datos ya
// vienen descifrados (aw_rom.h), asi que no hay decrypt16.
//
// Modos de DMA (recalc_dma_offset en Flycast):
//   EPR         dma = epr_offset*2,                          limite = mpr_offset
//   MPR_RECORD  dma = mpr_offset + record_index*0x40,        limite = min(0x8000000, RomSize)
//   MPR_FILE    dma = (mpr_offset + abs + file_offset*2) & 0x7FFFFFF   con
//               abs = u32 en (mpr_bank*0x8000000 + mpr_offset + first_file_index*0x40 + 8)
//   y, si dma >= mpr_offset, se suma mpr_bank*0x8000000 (y al limite) al final.
#pragma once

#include <cstdint>
#include <cstdio>
#include <map>
#include <string>

#include "aw_rom.h"
#include "dma_source.h"
#include "dream/runtime/mem/dc_memory.h"

namespace kofxi {

class AwCart final : public dream::mem::MmioHandler, public DmaSource {
public:
    static constexpr std::uint32_t kBase = 0x005F7000u, kEnd = 0x005F7100u;
    static constexpr std::uint32_t kEprOffsetL = 0x005F7000u, kEprOffsetH = 0x005F7004u,
                                   kMprRecordIndex = 0x005F700Cu, kMprFirstFileIndex = 0x005F7010u,
                                   kMprFileOffsetL = 0x005F7014u, kMprFileOffsetH = 0x005F7018u,
                                   kPioData = 0x005F7080u;
    static constexpr std::uint32_t kBankStride = 0x8000000u;  // una ventana de mask ROM

    enum class Mode { Epr, MprRecord, MprFile };

    // `rom` debe sobrevivir al cartucho. `trace` (opcional) recibe una linea por evento.
    explicit AwCart(const RomImage& rom, std::FILE* trace = nullptr);
    ~AwCart() override;

    std::uint32_t read(std::uint32_t addr, unsigned size) override;
    void write(std::uint32_t addr, std::uint32_t value, unsigned size) override;

    void dma_begin(std::uint32_t dest, std::uint32_t len) override;
    std::uint32_t dma_read(std::uint8_t* dst, std::uint32_t want) override;

    // Estado (para tests e informes)
    std::uint32_t mpr_offset() const noexcept { return mpr_offset_; }
    std::uint32_t dma_offset() const noexcept { return dma_offset_; }
    std::uint32_t dma_limit() const noexcept { return dma_limit_; }
    std::uint32_t mpr_bank() const noexcept { return mpr_bank_; }
    Mode mode() const noexcept { return mode_; }

    // Contadores
    std::uint64_t dma_starts = 0, dma_bytes = 0, dma_past_end = 0, unhandled_reads = 0,
                  unhandled_writes = 0, pio_reads = 0, bank3_dmas = 0;

private:
    void recalc(Mode mode);
    std::uint16_t word(std::uint32_t word_index) const;  // ROM descifrada, con el wrap de Flycast
    void log_unhandled(bool write, std::uint32_t addr, unsigned size, std::uint32_t data);

    const RomImage& rom_;
    std::FILE* trace_;
    std::uint32_t mpr_offset_ = 0, mpr_bank_ = 0, epr_offset_ = 0, mpr_file_offset_ = 0;
    std::uint16_t mpr_record_index_ = 0, mpr_first_file_index_ = 0;
    std::uint32_t dma_offset_ = 0, dma_limit_ = 0;
    Mode mode_ = Mode::Epr;
    std::uint32_t dma_start_offset_ = 0;
    // Resumen: (modo, offset de inicio) -> veces, bytes pedidos (para el informe de MPR)
    struct Seen {
        std::uint64_t count = 0, bytes = 0;
        std::uint32_t a = 0, b = 0;  // record index o (first, file_offset)
    };
    std::map<std::pair<int, std::uint32_t>, Seen> seen_;
    std::map<std::uint32_t, std::uint64_t> unhandled_;
};

}  // namespace kofxi
