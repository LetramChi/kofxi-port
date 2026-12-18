// 0.9.25: mandos estables. Ver pad_slots.h.
#include "dream/render/pad_slots.h"

#include <utility>

namespace dream::render {

std::array<int, PadSlots::kSlots> PadSlots::assign(const std::vector<Pad>& pads) {
    std::array<int, kSlots> out;
    out.fill(kNone);
    std::vector<bool> used(pads.size(), false);
    std::array<bool, kSlots> back{};
    const auto was = present_;
    auto take = [&](unsigned s, std::size_t i) {
        out[s] = static_cast<int>(i);
        used[i] = true;
        slot_conn_[s] = pads[i].conn;
    };

    // 1: los que siguen conectados, en su lugar.
    for (unsigned s = 0; s < kSlots; ++s) {
        if (!was[s]) continue;
        for (std::size_t i = 0; i < pads.size(); ++i)
            if (!used[i] && pads[i].conn == slot_conn_[s] && pads[i].id == slot_id_[s]) {
                take(s, i);
                break;
            }
    }
    // 3: los que vuelven, al lugar reservado con su identidad.
    for (unsigned s = 0; s < kSlots; ++s) {
        if (out[s] != kNone || slot_id_[s].empty()) continue;
        for (std::size_t i = 0; i < pads.size(); ++i)
            if (!used[i] && pads[i].id == slot_id_[s]) {
                take(s, i);
                back[s] = true;
                break;
            }
    }
    // 4: los demas, al primer lugar libre (aunque tenga reserva: se cambio de mando).
    for (std::size_t i = 0; i < pads.size(); ++i) {
        if (used[i]) continue;
        for (unsigned s = 0; s < kSlots; ++s) {
            if (out[s] != kNone) continue;
            take(s, i);
            slot_id_[s] = pads[i].id;
            break;
        }
    }

    for (unsigned s = 0; s < kSlots; ++s) {
        present_[s] = out[s] != kNone;
        changes_[s] = Change::None;
        if (present_[s] && !was[s]) changes_[s] = back[s] ? Change::Reconnected : Change::Connected;
        else if (present_[s] && was[s] && back[s]) changes_[s] = Change::Reconnected;
        else if (!present_[s] && was[s]) changes_[s] = Change::Disconnected;
    }
    return out;
}

void PadSlots::swap() {
    std::swap(slot_id_[0], slot_id_[1]);
    std::swap(slot_conn_[0], slot_conn_[1]);
    std::swap(present_[0], present_[1]);
    changes_.fill(Change::None);
}

void PadSlots::forget_absent() {
    for (unsigned s = 0; s < kSlots; ++s)
        if (!present_[s]) slot_id_[s].clear();
}

}  // namespace dream::render
