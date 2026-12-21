// 0.9.28: la revision de la memoria de video y la decodificacion de texturas repartidas entre nucleos dan
// exactamente la misma imagen que en un solo hilo. 64 texturas de 8x8 (RGB565 lineales, en varias paginas),
// 300 cuadros con escrituras al azar en la memoria (algunos cuadros cambian muchas a la vez, como los
// efectos de fuego y hielo). Imprime la huella de todos los cuadros: correr con y sin KOFXI_RENDER_THREADS=1
// y comparar (ctest lo hace con kofxi.texture_parallel_*). Corre en Mesa Lavapipe.
#include <cstdio>
#include <cstring>
#include <random>
#include <vector>
#include "dream/render/vk/offscreen.h"

int main() {
    using namespace dream::render;
    vk::Context ctx;
    if (!ctx.create({VK_KHR_SURFACE_EXTENSION_NAME}, false)) {
        std::fprintf(stderr, "SKIP: Vulkan unavailable: %s\n", ctx.error().c_str());
        return 77;
    }
    constexpr unsigned kCols = 16, kRows = 4, kW = kCols * 8, kH = kRows * 8;
    vk::Offscreen target;
    if (!target.create(ctx, kW, kH)) { std::fprintf(stderr, "offscreen: %s\n", target.error().c_str()); return 1; }
    vk::Renderer renderer;
    if (!renderer.create(ctx, target.render_pass())) { std::fprintf(stderr, "renderer: %s\n", renderer.error().c_str()); return 1; }
    std::vector<std::uint8_t> memory(1024 * 1024);
    std::mt19937 rng(28);
    for (auto& b : memory) b = static_cast<std::uint8_t>(rng());
    renderer.set_memory(memory.data(), memory.size(), nullptr, PaletteFormat::Argb1555);
    Frame frame;
    for (unsigned i = 0; i < kCols * kRows; ++i) {
        const float x = static_cast<float>((i % kCols) * 8), y = static_cast<float>((i / kCols) * 8);
        const auto first = static_cast<unsigned>(frame.vertices.size());
        for (const Vertex v : {Vertex{x, y, 1, 0, 0, 0xFFFFFFFFu, 0}, Vertex{x, y + 8, 1, 0, 1, 0xFFFFFFFFu, 0},
                              Vertex{x + 8, y, 1, 1, 0, 0xFFFFFFFFu, 0}, Vertex{x + 8, y + 8, 1, 1, 1, 0xFFFFFFFFu, 0}})
            frame.vertices.push_back(v);
        Polygon poly;
        poly.first = first;
        poly.count = 4;
        poly.pcw = 8;
        poly.isp = 7u << 29;
        poly.tsp = 3u << 22;  // 8x8, puntos
        // Cada textura ocupa 128 bytes; separadas 1 KB para caer en paginas distintas (y algunas compartidas).
        poly.tcw = (1u << 27) | (1u << 26) | ((i * 1024u) / 8u);
        frame.lists[0].push_back(poly);
    }
    frame.min_z = frame.max_z = 1;
    vk::FrameGeometry geometry;
    geometry.width = kW;
    geometry.height = kH;
    std::uint64_t digest = 14695981039346656037ull;
    for (int f = 0; f < 300; ++f) {
        const unsigned writes = (f % 25 == 0) ? 60u : rng() % 6u;  // a veces muchas texturas cambian a la vez
        for (unsigned w = 0; w < writes; ++w) {
            const unsigned tex = rng() % (kCols * kRows);
            const unsigned off = tex * 1024u + (rng() % 128u);
            memory[off] = static_cast<std::uint8_t>(rng());
        }
        if (!target.render(renderer, frame, geometry)) {
            std::fprintf(stderr, "render: %s\n", target.error().c_str());
            return 1;
        }
        for (unsigned i = 0; i < kW * kH; ++i) {
            digest ^= target.pixels()[i];
            digest *= 1099511628211ull;
        }
    }
    std::printf("texture_parallel digest=%016llx decoded=%u updates=%u predecoded=%llu\n",
                static_cast<unsigned long long>(digest), renderer.textures().decoded,
                renderer.textures().guest_updates,
                static_cast<unsigned long long>(renderer.textures().predecoded_used));
    return 0;
}
