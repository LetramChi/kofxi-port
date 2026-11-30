// GD-DMA del System Bus G1 (0x005F7400..0x5F74FF) para Atomiswave. Sustituye al RegisterFile
// inerte de boot_main.cpp: SB_GDST=1 arranca una transferencia desde un DmaSource (el cartucho)
// hacia RAM. Modelo de Flycast core/hw/naomi/naomi.cpp (Naomi_DmaStart / naomiDmaSched /
// Naomi_DmaEnable, GPL-2.0): bloques de 32 bytes, rafagas de <=1024 bytes por evento, 27 ciclos
// SH-4 por byte en Atomiswave (~7 MB/s), longitud redondeada a 32, interrupcion GdromDma al final.
// No usa runtime/gdrom: el GD-ROM HLE de la BIOS del runtime no toca estos registros.
#pragma once

#include <array>
#include <cstdint>

#include "dma_source.h"
#include "dream/runtime/holly/intc.h"
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sched/scheduler.h"

namespace kofxi {

class G1Dma final : public dream::mem::MmioHandler {
public:
    static constexpr std::uint32_t kBase = 0x005F7400u, kEnd = 0x005F7500u;
    static constexpr std::uint32_t kGdStar = 0x04, kGdLen = 0x08, kGdDir = 0x0C, kGdEn = 0x14,
                                   kGdSt = 0x18, kGdStarD = 0xF4, kGdLenD = 0xF8;
    static constexpr std::uint64_t kCyclesPerByte = 27;  // Atomiswave (Naomi_setDmaDelay)

    G1Dma(dream::sched::Scheduler& sched, dream::holly::Intc& holly, dream::mem::DcMemory& memory,
          DmaSource* source);

    std::uint32_t read(std::uint32_t addr, unsigned size) override;
    void write(std::uint32_t addr, std::uint32_t value, unsigned size) override;

    std::uint32_t reg(std::uint32_t offset) const noexcept { return regs_[offset / 4]; }
    std::uint64_t transfers = 0, bytes = 0, ignored_starts = 0, aborted = 0;

private:
    void start();
    void step();

    dream::sched::Scheduler& sched_;
    dream::holly::Intc& holly_;
    dream::mem::DcMemory& memory_;
    DmaSource* source_;
    std::array<std::uint32_t, 0x100 / 4> regs_{};
    int event_ = -1;
};

}  // namespace kofxi
