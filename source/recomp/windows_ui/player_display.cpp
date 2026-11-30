#include "player_display.h"
#include "lodepng/lodepng.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>

namespace kofxi::desktop {
namespace fs = std::filesystem;

bool read_overlay(const fs::path& path, std::uint32_t limit, unsigned& width, unsigned& height,
                  std::vector<std::uint32_t>& pixels) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        std::fprintf(stderr, "overlay: no se pudo abrir el PNG configurado en kofxi.toml\n");
        return false;
    }
    const auto length = file.tellg();
    if (length <= 0 || length > std::streamoff(128 * 1024 * 1024)) {
        std::fprintf(stderr, "overlay: tamano de archivo PNG no admitido\n");
        return false;
    }
    std::vector<unsigned char> data(static_cast<std::size_t>(length));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(data.data()), length)) return false;
    LodePNGState state;
    lodepng_state_init(&state);
    const unsigned header = lodepng_inspect(&width, &height, &state, data.data(), data.size());
    lodepng_state_cleanup(&state);
    if (header || !width || !height || width > limit || height > limit ||
        std::uint64_t(width) * height > 32ull * 1024 * 1024) {
        std::fprintf(stderr, "overlay: cabecera o dimensiones PNG no admitidas\n");
        return false;
    }
    unsigned char* decoded = nullptr;
    const unsigned err = lodepng_decode32(&decoded, &width, &height, data.data(), data.size());
    std::unique_ptr<unsigned char, decltype(&std::free)> image(decoded, std::free);
    if (err) {
        std::fprintf(stderr, "overlay PNG: %s\n", lodepng_error_text(err));
        return false;
    }
    const auto count = std::size_t(width) * height;
    pixels.resize(count);
    // Premultiplication before sampling avoids coloured fringes at transparent edges.
    for (std::size_t i = 0; i < count; ++i) {
        const auto* p = image.get() + 4 * i;
        const unsigned a = p[3];
        const auto pm = [a](unsigned v) { return (v * a + 127) / 255; };
        pixels[i] = pm(p[0]) | (pm(p[1]) << 8) | (pm(p[2]) << 16) | (a << 24);
    }
    return true;
}

}  // namespace kofxi::desktop
