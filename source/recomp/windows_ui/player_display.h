#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace kofxi::desktop {

struct PlayerDisplay {
    bool show_console = false;
    bool fullscreen = false;
    bool overlay_enabled = true;
    std::filesystem::path png;
};

// Overlay paths are relative to the portable kit root, one level above config/.
PlayerDisplay read_display(const std::filesystem::path& game_config);
bool store_fullscreen(const std::filesystem::path& game_config, bool enabled);
bool read_overlay(const std::filesystem::path& path, std::uint32_t limit, unsigned& width,
                  unsigned& height, std::vector<std::uint32_t>& pixels);

}  // namespace kofxi::desktop
