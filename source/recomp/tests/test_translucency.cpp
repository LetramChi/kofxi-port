// Measures the per-strip translucency sort against a per-pixel reference.
//
// Two full-screen translucent quads cross in depth: one is nearer on the left half and the other
// on the right half. A per-pixel sort must blend the nearer surface last everywhere. The renderer
// sorts whole polygons by their nearest vertex, so both quads tie and one is drawn last over the
// whole frame: the half where that quad is farther comes out in the wrong order.
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "dream/render/vk/offscreen.h"

namespace {
constexpr unsigned kSize = 32;
constexpr float kNear = 0.9f, kFar = 0.1f;
constexpr float kAlpha = 0.5f;
const struct { float r, g, b; } kRed{1.0f, 0.0f, 0.0f}, kBlue{0.0f, 0.0f, 1.0f};

std::uint32_t colour(float r, float g, float b, float a) {
    return (static_cast<std::uint32_t>(a * 255.0f + 0.5f) << 24) |
           (static_cast<std::uint32_t>(r * 255.0f + 0.5f) << 16) |
           (static_cast<std::uint32_t>(g * 255.0f + 0.5f) << 8) |
           static_cast<std::uint32_t>(b * 255.0f + 0.5f);
}
}  // namespace

int main() {
    using namespace dream::render;
    vk::Context ctx;
    if (!ctx.create({VK_KHR_SURFACE_EXTENSION_NAME}, true)) {
        std::fprintf(stderr, "SKIP: Vulkan unavailable: %s\n", ctx.error().c_str());
        return 77;
    }
    vk::Offscreen target;
    if (!target.create(ctx, kSize, kSize)) return 1;
    vk::Renderer renderer;
    if (!renderer.create(ctx, target.render_pass())) return 1;

    Frame frame;
    const auto quad = [&](float left_z, float right_z, std::uint32_t colour, unsigned list) {
        const auto first = static_cast<unsigned>(frame.vertices.size());
        for (const Vertex v : {Vertex{0, 0, left_z, 0, 0, colour, 0},
                               Vertex{0, static_cast<float>(kSize), left_z, 0, 1, colour, 0},
                               Vertex{static_cast<float>(kSize), 0, right_z, 1, 0, colour, 0},
                               Vertex{static_cast<float>(kSize), static_cast<float>(kSize), right_z,
                                      1, 1, colour, 0}})
            frame.vertices.push_back(v);
        Polygon p;
        p.first = first;
        p.count = 4;
        p.pcw = 0;                                 // untextured
        p.isp = 7u << 29;                          // depth always, no culling
        p.tsp = (4u << 29) | (5u << 26) | (1u << 20);  // src alpha blend, use texture/vertex alpha
        frame.lists[list].push_back(p);
    };
    // A nearer on the left, B nearer on the right; both report the same nearest vertex, so the
    // polygon sort cannot tell which one should be last on which half.
    quad(kNear, kFar, colour(kRed.r, kRed.g, kRed.b, kAlpha), static_cast<unsigned>(ListType::Translucent));
    quad(kFar, kNear, colour(kBlue.r, kBlue.g, kBlue.b, kAlpha), static_cast<unsigned>(ListType::Translucent));
    frame.min_z = kFar;
    frame.max_z = kNear;
    vk::FrameGeometry geometry;
    geometry.width = kSize;
    geometry.height = kSize;
    const auto measure = [&]() {
        struct Result { unsigned wrong, total, wrong_left; };
        if (!target.render(renderer, frame, geometry)) return Result{0, 0, 0};
        unsigned wrong = 0, total = 0, wrong_left = 0;
        for (unsigned y = 0; y < kSize; ++y) {
            for (unsigned x = 0; x < kSize; ++x) {
                const float t = (static_cast<float>(x) + 0.5f) / static_cast<float>(kSize);
                const float za = kNear + (kFar - kNear) * t;
                const float zb = kFar + (kNear - kFar) * t;
                const auto first_colour = za > zb ? kBlue : kRed;   // farther first
                const auto second_colour = za > zb ? kRed : kBlue;  // nearer last
                const float r = kAlpha * second_colour.r + (1.0f - kAlpha) * kAlpha * first_colour.r;
                const float g = kAlpha * second_colour.g + (1.0f - kAlpha) * kAlpha * first_colour.g;
                const float b = kAlpha * second_colour.b + (1.0f - kAlpha) * kAlpha * first_colour.b;
                const std::uint32_t pixel = target.pixels()[y * kSize + x];
                const int dr = static_cast<int>((pixel & 0xFFu)) - static_cast<int>(r * 255.0f + 0.5f);
                const int dg = static_cast<int>((pixel >> 8) & 0xFFu) - static_cast<int>(g * 255.0f + 0.5f);
                const int db = static_cast<int>((pixel >> 16) & 0xFFu) - static_cast<int>(b * 255.0f + 0.5f);
                const bool differs = dr * dr + dg * dg + db * db > 100;
                ++total;
                if (differs) {
                    ++wrong;
                    if (x < kSize / 2) ++wrong_left;
                }
            }
        }
        return Result{wrong, total, wrong_left};
    };
    const auto whole = measure();
    const auto pixel_at = [&](unsigned x, unsigned y) {
        const auto v = target.pixels()[y * kSize + x];
        return std::array<unsigned, 3>{v & 0xFFu, (v >> 8) & 0xFFu, (v >> 16) & 0xFFu};
    };
    { const auto l = pixel_at(4, 16), r = pixel_at(28, 16);
      std::printf("whole samples left=(%u,%u,%u) right=(%u,%u,%u)\n", l[0],l[1],l[2], r[0],r[1],r[2]); }
    std::printf("translucency whole-polygon: %u/%u pixels differ (%.1f%%), %u on the wrong half\n",
                whole.wrong, whole.total, 100.0 * whole.wrong / whole.total, whole.wrong_left);
    setenv("KOFXI_TRANSLUCENT_SPLIT", "8", 1);
    const auto cells = measure();
    { const auto l = pixel_at(4, 16), r = pixel_at(28, 16);
      std::printf("cells samples left=(%u,%u,%u) right=(%u,%u,%u)\n", l[0],l[1],l[2], r[0],r[1],r[2]); }
    std::printf("translucency 8x8 cells: %u/%u pixels differ (%.1f%%), %u on the wrong half\n",
                cells.wrong, cells.total, 100.0 * cells.wrong / cells.total, cells.wrong_left);
    unsetenv("KOFXI_TRANSLUCENT_SPLIT");
    setenv("KOFXI_TRANSLUCENT_PEEL", "1", 1);
    const auto one = measure();
    { const auto l = pixel_at(4, 16), r = pixel_at(28, 16);
      std::printf("peel1 samples left=(%u,%u,%u) right=(%u,%u,%u)\n", l[0],l[1],l[2], r[0],r[1],r[2]); }
    std::printf("translucency 1 peel layer: %u/%u pixels differ (%.1f%%)\n", one.wrong, one.total,
                100.0 * one.wrong / one.total);
    setenv("KOFXI_TRANSLUCENT_PEEL", "2", 1);
    const auto peel = measure();
    { const auto l = pixel_at(4, 16), r = pixel_at(28, 16);
      std::printf("peel samples left=(%u,%u,%u) right=(%u,%u,%u)\n", l[0],l[1],l[2], r[0],r[1],r[2]); }
    std::printf("translucency 2 peel layers: %u/%u pixels differ (%.1f%%), %u on the wrong half\n",
                peel.wrong, peel.total, 100.0 * peel.wrong / peel.total, peel.wrong_left);
    unsetenv("KOFXI_TRANSLUCENT_PEEL");
    renderer.destroy();
    // The whole-polygon order is known to be wrong on intersecting surfaces; the split must reduce
    // that error substantially. A per-pixel path should reach zero and the thresholds then tighten.
    return whole.wrong > 0 && cells.wrong * 2 < whole.wrong && peel.wrong == 0 ? 0 : 1;
}
