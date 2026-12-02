#include "aw_board.h"

namespace kofxi {

std::uint32_t AwBoard::read(std::uint32_t addr, unsigned) {
    switch (addr & 0x7FFu) {
        case 0x280: {
            ++coin_reads;
            if (skip_pending_) {
                skip_pending_ = false;
                return 0;
            }
            std::uint8_t in = 0xF;
            const std::uint8_t pressed = coins_ ? coins_() : 0;
            const std::uint64_t now = now_ ? now_() : 0;
            for (int slot = 0; slot < 4; ++slot) {
                if (pressed & (1u << slot)) {
                    if (chute_time_[slot] == 0 || now - chute_time_[slot] < kCoinPulseCycles) {
                        if (chute_time_[slot] == 0) {
                            chute_time_[slot] = now ? now : 1;  // 0 = "suelta"
                            ++coin_pulses;
                        }
                        in &= ~(1u << slot);
                    }
                } else {
                    chute_time_[slot] = 0;
                }
            }
            return in;
        }
        case 0x284: return maple_devs_;
        case 0x288: return 0;
        case 0x28C: return output_;
        default:
            ++unhandled_reads;
            return 0xFF;
    }
}

void AwBoard::write(std::uint32_t addr, std::uint32_t value, unsigned) {
    switch (addr & 0x7FFu) {
        case 0x284: maple_devs_ = value & 0xF0; return;
        case 0x288: return;
        case 0x28C: output_ = static_cast<std::uint8_t>(value); return;
        default: ++unhandled_writes; return;
    }
}

}  // namespace kofxi
