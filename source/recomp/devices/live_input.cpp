#include "versus.h"

namespace {
std::uint16_t player2_buttons = 0xFFFFu;
bool player2_sampled = false;
}

void kofxi_set_p2_live_input(std::uint16_t buttons) {
    player2_buttons = buttons;
    player2_sampled = true;
}

bool kofxi_has_p2_live_input() { return player2_sampled; }

std::uint16_t kofxi_p2_live_input() { return player2_buttons; }

// Para el rollback (kofxi_input_snap.h).
void kofxi_p2_live_restore(std::uint16_t buttons, bool sampled) {
    player2_buttons = buttons;
    player2_sampled = sampled;
}
