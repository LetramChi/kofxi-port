// Replays captured Atomiswave texture sources; timing covers only the cache's VRAM check.
#include "dream/render/background.h"
#include "dream/render/display_list.h"
#include "dream/render/vk/offscreen.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace {
template <typename T>
bool read_binary(const std::string& path, std::vector<T>& data) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input || input.tellg() <= 0) return false;
    const auto bytes = static_cast<std::size_t>(input.tellg());
    if (bytes % sizeof(T)) return false;
    data.resize(bytes / sizeof(T));
    input.seekg(0);
    return static_cast<bool>(input.read(reinterpret_cast<char*>(data.data()), bytes));
}

double median_tracking_us(dream::render::vk::TextureCache& cache) {
    for (unsigned n = 0; n < 40; ++n) cache.invalidate_changed_vram();
    std::array<double, 15> times{};
    constexpr unsigned repeats = 60;
    for (double& time : times) {
        const auto start = std::chrono::steady_clock::now();
        for (unsigned n = 0; n < repeats; ++n) cache.invalidate_changed_vram();
        time = std::chrono::duration<double, std::micro>(
            std::chrono::steady_clock::now() - start).count() / repeats;
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}
}  // namespace

int main(int argc, char** argv) {
    using namespace dream::render;
    if (argc < 2) {
        std::fprintf(stderr, "Usage: kofxi_texture_capture_bench capture.bin [capture.bin ...]\n");
        return 2;
    }
    vk::Context context;
    if (!context.create({VK_KHR_SURFACE_EXTENSION_NAME}, false)) return 1;
    constexpr unsigned width = 640, height = 480;
    vk::Offscreen target;
    if (!target.create(context, width, height)) return 1;
    vk::Renderer renderer;
    if (!renderer.create(context, target.render_pass())) return 1;
    std::vector<std::uint8_t> vram(8 * 1024 * 1024), captured_vram;
    std::vector<std::uint32_t> regs, words;
    renderer.set_memory(vram.data(), vram.size(), nullptr, PaletteFormat::Argb1555);
    // Leave the renderer and its cache alive across captures, including the last-to-first transition.
    for (unsigned pass = 0; pass < 2; ++pass) {
        for (int i = 1; i < argc; ++i) {
            const std::string path = argv[i];
            if (!read_binary(path, words) || !read_binary(path + ".vram", captured_vram) ||
                captured_vram.size() != vram.size() || !read_binary(path + ".vram.regs", regs) ||
                regs.size() * sizeof(regs[0]) < 0x2000) {
                std::fprintf(stderr, "Invalid or missing capture data for %s\n", path.c_str());
                return 3;
            }
            std::copy(captured_vram.begin(), captured_vram.end(), vram.begin());
            DisplayList decoder;
            decoder.feed_stream(words.data(), words.size());
            add_background(decoder.frame(), regs.data(), vram.data(), vram.size());
            auto& cache = renderer.textures();
            cache.set_palette(regs.data() + 0x1000 / 4,
                              static_cast<PaletteFormat>(regs[0x108 / 4] & 3u));
            vk::FrameGeometry geometry;
            geometry.width = width;
            geometry.height = height;
            geometry.alpha_ref = static_cast<float>(regs[0x11C / 4] & 255u) / 255.0f;
            if (!target.render(renderer, decoder.frame(), geometry)) {
                std::fprintf(stderr, "%s\n", target.error().c_str());
                return 4;
            }
            std::uint64_t hash = 14695981039346656037ull;
            for (unsigned p = 0; p < width * height; ++p) {
                hash ^= target.pixels()[p];
                hash *= 1099511628211ull;
            }
            std::printf("pass=%u scene=%d polygons=%zu entries=%zu pixel_hash=%016llx stage_us=%.3f\n",
                        pass, i, static_cast<std::size_t>(decoder.frame().polygon_count()),
                        cache.size(), static_cast<unsigned long long>(hash), median_tracking_us(cache));
        }
    }
    return 0;
}
