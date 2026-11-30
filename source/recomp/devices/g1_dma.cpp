#include "g1_dma.h"

#include <algorithm>

namespace kofxi {

G1Dma::G1Dma(dream::sched::Scheduler& sched, dream::holly::Intc& holly, dream::mem::DcMemory& memory,
             DmaSource* source)
    : sched_(sched), holly_(holly), memory_(memory), source_(source) {
    event_ = sched_.add("g1dma", [this](std::uint64_t, std::uint64_t) { step(); });
}

std::uint32_t G1Dma::read(std::uint32_t addr, unsigned) {
    return regs_[((addr - kBase) & 0xFCu) / 4];
}

void G1Dma::write(std::uint32_t addr, std::uint32_t value, unsigned size) {
    const std::uint32_t off = (addr - kBase) & 0xFCu;
    switch (off) {
        case kGdStar:
            regs_[off / 4] = value & 0x1FFFFFE0u;
            return;
        case kGdLen:
            regs_[off / 4] = value & 0x01FFFFFFu;
            return;
        case kGdDir:
            regs_[off / 4] = value & 1u;
            return;
        case kGdEn:
            regs_[off / 4] = value & 1u;
            if ((value & 1u) == 0 && regs_[kGdSt / 4] == 1u) {  // Naomi_DmaEnable: aborta
                regs_[kGdSt / 4] = 0;
                sched_.cancel(event_);
                ++aborted;
            }
            return;
        case kGdSt:
            if ((value & 1u) == 0 || regs_[kGdSt / 4] == 1u)
                return;  // como Flycast: SB_GDST no guarda el valor escrito
            start();
            return;
        case kGdStarD:
        case kGdLenD:  // solo lectura
            return;
        default:  // temporizaciones, SB_G1SYSM, etc.: se guardan
            (void)size;
            regs_[off / 4] = value;
            return;
    }
}

void G1Dma::start() {
    if (regs_[kGdEn / 4] == 0) {  // Flycast: "Invalid NAOMI-DMA start, SB_GDEN=0"
        ++ignored_starts;
        return;
    }
    if (!source_) {  // sin dispositivo: completa al instante, como Flycast sin cartucho
        regs_[kGdStarD / 4] = regs_[kGdStar / 4] + regs_[kGdLen / 4];
        regs_[kGdLenD / 4] = regs_[kGdLen / 4];
        holly_.raise(dream::holly::Irq::GdromDma);
        return;
    }
    regs_[kGdSt / 4] = 1;
    regs_[kGdStarD / 4] = regs_[kGdStar / 4] & 0x1FFFFFE0u;
    regs_[kGdLenD / 4] = 0;
    source_->dma_begin(regs_[kGdStar / 4], regs_[kGdLen / 4]);
    ++transfers;
    sched_.request(event_, std::min<std::uint32_t>(regs_[kGdLen / 4], 1024u) * kCyclesPerByte);
}

void G1Dma::step() {
    std::uint32_t start = regs_[kGdStarD / 4];
    std::uint32_t len =
        std::min<std::uint32_t>(((regs_[kGdLen / 4] + 31u) & ~31u) - regs_[kGdLenD / 4], 1024u);
    regs_[kGdLenD / 4] += len;
    while (len > 0) {
        std::uint8_t buf[32];
        const std::uint32_t got = source_->dma_read(buf, std::min(len, 32u));
        if (got == 0) {  // "Aborted DMA transfer. Read past end of cart?": el resto a cero
            for (std::uint32_t i = 0; i < len; i += 4, start += 4)
                memory_.write32(start, 0);
            break;
        }
        for (std::uint32_t i = 0; i < got; i += 4) {
            const std::uint32_t w = static_cast<std::uint32_t>(buf[i]) | (static_cast<std::uint32_t>(buf[i + 1]) << 8) |
                                    (static_cast<std::uint32_t>(buf[i + 2]) << 16) |
                                    (static_cast<std::uint32_t>(buf[i + 3]) << 24);
            memory_.write32(start + i, w);
        }
        bytes += got;
        len -= got;
        start += got;
    }
    regs_[kGdStarD / 4] = start;
    if (regs_[kGdLen / 4] <= regs_[kGdLenD / 4]) {
        regs_[kGdSt / 4] = 0;
        holly_.raise(dream::holly::Irq::GdromDma);
    } else {
        sched_.request(event_, std::min<std::uint32_t>(regs_[kGdLen / 4] - regs_[kGdLenD / 4], 1024u) * kCyclesPerByte);
    }
}

}  // namespace kofxi
