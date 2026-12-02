#pragma once
#include <string>
#include <vector>

namespace kofxi::desktop {
// Appends portable defaults when launched without --config. All state is beside the game.
bool prepare_windows_launch(std::vector<std::string>& args);
}
