// Render a --dump-ta capture with its matching VRAM/register snapshot, without a window.
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
#include "dream/render/background.h"
#include "dream/render/display_list.h"
#include "dream/render/vk/offscreen.h"

namespace {
template<class T> std::vector<T> read(const std::string& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) throw std::runtime_error("cannot open " + path);
    const auto bytes = f.tellg();
    if (bytes <= 0 || static_cast<std::size_t>(bytes) % sizeof(T))
        throw std::runtime_error("invalid size: " + path);
    std::vector<T> out(static_cast<std::size_t>(bytes) / sizeof(T));
    f.seekg(0);
    if (!f.read(reinterpret_cast<char*>(out.data()), bytes))
        throw std::runtime_error("cannot read " + path);
    return out;
}
}
int main(int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: kofxi_render_capture CAPTURE.bin OUTPUT.ppm\n"
                             "Accepts --dump-ta .bin or F11 .ta with matching .vram/.vram.regs\n");
        return 2;
    }
    try {
        auto words = read<std::uint32_t>(argv[1]);
        std::filesystem::path base(argv[1]);
        if (base.extension() == ".ta") base.replace_extension();
        auto vram = read<std::uint8_t>(base.string() + ".vram");
        auto regs = read<std::uint32_t>(base.string() + ".vram.regs");
        if (regs.size() != 0x2000 / 4 || vram.size() != 8 * 1024 * 1024 || words.size() % 8)
            throw std::runtime_error("invalid TA/VRAM/register capture sizes");
        dream::render::DisplayList decoder;
        decoder.feed_stream(words.data(), words.size());
        dream::render::add_background(decoder.frame(), regs.data(), vram.data(), vram.size());
        dream::render::vk::Context ctx;
        if (!ctx.create({}, false)) throw std::runtime_error(ctx.error());
        dream::render::vk::Offscreen offscreen;
        if (!offscreen.create(ctx, 640, 480)) throw std::runtime_error(offscreen.error());
        dream::render::vk::Renderer renderer;
        if (!renderer.create(ctx, offscreen.render_pass())) throw std::runtime_error(renderer.error());
        renderer.set_memory(vram.data(), vram.size(), regs.data() + 0x1000 / 4,
            static_cast<dream::render::PaletteFormat>(regs[0x108 / 4] & 3));
        dream::render::vk::FrameGeometry geometry;
        geometry.alpha_ref = static_cast<float>(regs[0x11C / 4] & 255) / 255.0f;
        if (!offscreen.render(renderer, decoder.frame(), geometry))
            throw std::runtime_error(offscreen.error());
        std::ofstream out(argv[2], std::ios::binary);
        out << "P6\n640 480\n255\n";
        for (unsigned i = 0; i < 640 * 480; ++i) {
            const auto p = offscreen.pixels()[i];
            const char rgb[] = {static_cast<char>(p), static_cast<char>(p >> 8), static_cast<char>(p >> 16)};
            out.write(rgb, 3);
        }
        out.close();
        if (!out) throw std::runtime_error("cannot write output image");
        std::printf("%s: %u polygons, %u vertices, textures %u decoded / %u failed -> %s\n",
            ctx.caps().device_name.c_str(), renderer.drawn_polygons, renderer.drawn_vertices,
            renderer.textures().decoded, renderer.textures().failed, argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
