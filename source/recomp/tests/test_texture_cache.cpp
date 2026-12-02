// GPU regression using synthetic textures only. Can run on Mesa Lavapipe.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
#include "dream/render/vk/offscreen.h"

int main(int argc, char** argv) {
    const bool allow_coarse = argc == 2 && std::strcmp(argv[1], "--allow-coarse") == 0;
    using namespace dream::render;
    vk::Context ctx;
    // Context currently enables the swapchain device extension even headless;
    // declare its instance dependency so validation can check the refresh paths.
    if (!ctx.create({VK_KHR_SURFACE_EXTENSION_NAME}, true)) {
        std::fprintf(stderr, "SKIP: Vulkan unavailable: %s\n", ctx.error().c_str());
        return 77;
    }
    vk::Offscreen target;
    if (!target.create(ctx, 32, 16)) { std::fprintf(stderr, "offscreen: %s\n", target.error().c_str()); return 1; }
    vk::Renderer renderer;
    if (!renderer.create(ctx, target.render_pass())) { std::fprintf(stderr, "renderer: %s\n", renderer.error().c_str()); return 1; }
    std::vector<std::uint8_t> memory(1024 * 1024);
    const auto fill = [&](unsigned offset, unsigned colour) {
        for (unsigned i = 0; i < 64; ++i) {
            memory[offset + 2 * i] = static_cast<std::uint8_t>(colour);
            memory[offset + 2 * i + 1] = static_cast<std::uint8_t>(colour >> 8);
        }
    };
    fill(0, 0xF800);      // red RGB565, page 0
    fill(256, 0x07E0);    // green RGB565, same page, disjoint source bytes
    renderer.set_memory(memory.data(), memory.size(), nullptr, PaletteFormat::Argb1555);
    Frame frame;
    for (unsigned i = 0; i < 2; ++i) {
        const float x = static_cast<float>(i * 16);
        const auto first = static_cast<unsigned>(frame.vertices.size());
        for (const Vertex v : {Vertex{x, 0, 1, 0, 0, 0xFFFFFFFFu, 0},
                              Vertex{x, 16, 1, 0, 1, 0xFFFFFFFFu, 0},
                              Vertex{x + 16, 0, 1, 1, 0, 0xFFFFFFFFu, 0},
                              Vertex{x + 16, 16, 1, 1, 1, 0xFFFFFFFFu, 0}})
            frame.vertices.push_back(v);
        Polygon poly;
        poly.first = first;
        poly.count = 4;
        poly.pcw = 8;                     // textured
        poly.isp = 7u << 29;              // depth always, no culling
        poly.tsp = 3u << 22;              // fog disabled; point-filtered 8x8
        poly.tcw = (1u << 27) | (1u << 26) | (i * 256 / 8); // RGB565, linear
        frame.lists[0].push_back(poly);
    }
    frame.min_z = frame.max_z = 1;
    vk::FrameGeometry geometry;
    geometry.width = 32;
    geometry.height = 16;
    std::uint64_t image_digest = 14695981039346656037ull;
    const auto draw = [&] {
        if (!target.render(renderer, frame, geometry)) {
            std::fprintf(stderr, "render: %s\n", target.error().c_str());
            return false;
        }
        for (unsigned i = 0; i < 32 * 16; ++i) {
            image_digest ^= target.pixels()[i];
            image_digest *= 1099511628211ull;
        }
        return true;
    };
    const auto pixel = [&](unsigned x) { return target.pixels()[8 * 32 + x]; };
    const auto check = [](bool ok, const char* message) {
        if (!ok) std::fprintf(stderr, "FAIL: %s\n", message);
        return ok;
    };
    if (!draw() || !check(pixel(8) == 0xFF0000FFu && pixel(24) == 0xFF00FF00u,
                         "initial red and green quads")) return 1;
    if (!draw() || !check(renderer.textures().decoded == 2,
                         "unchanged VRAM must reuse both uploads")) return 1;
    fill(0, 0x001F); // same address and texture words, different pixels; palette unchanged
    if (!draw() || !check(pixel(8) == 0xFFFF0000u && pixel(24) == 0xFF00FF00u,
                         "guest rewrite must show blue, preserving green")) return 1;
    if (!check(allow_coarse || (renderer.textures().decoded == 3 && renderer.textures().guest_updates == 1),
               "only changed source bytes should cause re-upload, even on a shared page")) return 1;
    const auto decoded = renderer.textures().decoded;
    if (!draw() || !check(renderer.textures().decoded == decoded,
                         "new contents should remain cached")) return 1;
    memory[128] = 0x55; // immediately beyond the first texture, before the second
    if (!draw() || !check(pixel(8) == 0xFFFF0000u && pixel(24) == 0xFF00FF00u,
                         "adjacent source write must preserve both rendered textures")) return 1;
    if (!check(allow_coarse || renderer.textures().decoded == decoded,
               "adjacent write must not retire either texture")) return 1;
    fill(256, 0xFFFF);
    if (!draw() || !check(pixel(8) == 0xFFFF0000u && pixel(24) == 0xFFFFFFFFu,
                         "second texture must still update after adjacent write")) return 1;
    memory.back() = 0x11; // final byte of backing memory, no cached source overlaps
    const auto after_update = renderer.textures().decoded;
    if (!draw() || !check(renderer.textures().decoded == after_update,
                         "unrelated final page write must preserve uploads")) return 1;
    std::printf("image_digest=%016llx decoded=%u updates=%u\n",
                static_cast<unsigned long long>(image_digest), renderer.textures().decoded,
                renderer.textures().guest_updates);
    if (!check(renderer.textures().resource_allocations == 3 &&
               renderer.textures().reused_uploads == 2,
               "rewrites must reuse image allocations, including stable fallback")) return 1;
    // Explicit writeback invalidation must use the same refresh path.
    fill(0, 0xF800);
    renderer.textures().invalidate_range(0, 128);
    if (!draw() || !check(pixel(8) == 0xFF0000FFu &&
                         renderer.textures().resource_allocations == 3,
                         "explicit invalidation must update pixels without reallocating")) return 1;
    std::uint32_t palette[1024]{};
    palette[1] = 0xFFFF0000u;
    std::fill(memory.begin() + 1024, memory.begin() + 1088, 1);
    renderer.textures().set_palette(palette, PaletteFormat::Argb8888);
    frame.lists[0][1].tcw = (6u << 27) | (1024 / 8); // twiddled Palette8
    if (!draw() || !check(pixel(24) == 0xFF0000FFu,
                         "indexed texture must initially use red palette entry")) return 1;
    const auto before_palette = renderer.textures().resource_allocations;
    palette[1] = 0xFF00FF00u;
    renderer.textures().set_palette(palette, PaletteFormat::Argb8888);
    if (!draw() || !check(pixel(24) == 0xFF00FF00u &&
                         renderer.textures().resource_allocations == before_palette,
                         "palette change must update indexed pixels without reallocating")) return 1;
    // A dirty entry must select the sampler a fresh upload would choose now.
    for (unsigned i = 0; i < 64; ++i) {
        const unsigned colour = (i & 1) ? 0x001F : 0xF800;
        memory[2 * i] = static_cast<std::uint8_t>(colour);
        memory[2 * i + 1] = static_cast<std::uint8_t>(colour >> 8);
    }
    frame.lists[0][0].tsp |= 1u << 13; // bilinear, while the previous upload used point
    renderer.textures().invalidate_range(0, 128);
    if (!draw()) return 1;
    const std::vector<std::uint32_t> refreshed(target.pixels(), target.pixels() + 32 * 16);
    renderer.textures().invalidate();
    if (!draw() || !check(std::equal(refreshed.begin(), refreshed.end(), target.pixels()),
                         "dirty sampler change must match a fresh upload")) return 1;
    frame.lists[0][0].tsp &= ~(1u << 13);
    // Retained dirty entries cannot consume the entire descriptor pool forever.
    // Each old key becomes dirty, then a new key is requested on the next draw.
    frame.lists[0].resize(1);
    const auto before_pressure = renderer.textures().resource_allocations;
    const auto before_recycling = renderer.textures().recycled_keys;
    for (unsigned i = 0; i < 2060; ++i) {
        const auto offset = 4096 + i * 256;
        fill(offset, (i & 1) ? 0x001F : 0xF800);
        renderer.textures().invalidate_range(0, static_cast<std::uint32_t>(memory.size()));
        frame.lists[0][0].tcw = (1u << 27) | (1u << 26) | (offset / 8);
        if (!draw() || !check(pixel(8) == ((i & 1) ? 0xFFFF0000u : 0xFF0000FFu),
                             "pool pressure must preserve new texture pixels")) return 1;
    }
    if (!check(renderer.textures().failed == 0 && renderer.textures().size() <= 2047,
               "dirty entries must be reclaimed before exhausting descriptor pool")) return 1;
    if (!check(renderer.textures().resource_allocations == before_pressure &&
               renderer.textures().recycled_keys >= before_recycling + 2060,
               "compatible dirty images must service new keys without allocating")) return 1;
    renderer.textures().retained_image_budget_bytes = 1; // force trimming unused dirty images
    renderer.textures().invalidate_range(0, static_cast<std::uint32_t>(memory.size()));
    // A different shape cannot reuse an 8x8 allocation. Required live images
    // (including fallback) may exceed the soft budget; rendering must still work.
    for (unsigned i = 0; i < 128; ++i) {
        memory[2 * i] = 0;
        memory[2 * i + 1] = 0xF8;
    }
    frame.lists[0][0].tcw = (1u << 27) | (1u << 26);
    frame.lists[0][0].tsp = (3u << 22) | 8u; // 16x8
    if (!draw() || !check(pixel(8) == 0xFF0000FFu &&
                         renderer.textures().budget_evictions > 0 &&
                         renderer.textures().failed == 0,
                         "soft budget must trim dirty entries and retain required rendering")) return 1;
    // Base-only decoding must ignore unused mip data, but never codebook/base writes.
    renderer.textures().retained_image_budget_bytes = 64ull * 1024 * 1024;
    std::fill(memory.begin(), memory.end(), 0);
    palette[1] = 0xFFFF0000u;
    palette[2] = 0xFF0000FFu;
    renderer.textures().set_palette(palette, PaletteFormat::Argb8888);
    frame.lists[0][0].tcw = (6u << 27) | (1u << 31) | (1024 / 8);
    frame.lists[0][0].tsp = 3u << 22; // mipmapped 8x8 Palette8; base offset 22
    std::fill(memory.begin() + 1046, memory.begin() + 1110, 1);
    if (!draw() || !check(pixel(8) == 0xFF0000FFu, "mip base initially red")) return 1;
    const auto before_mip = renderer.textures().decoded;
    memory[1025] = 0xFF; // unused 2x2/4x4 chain, not the uploaded base
    if (!draw() || !check(renderer.textures().decoded == before_mip,
                         "unused mip write must not decode base again")) return 1;
    renderer.textures().invalidate_range(1025, 1026);
    if (!draw() || !check(renderer.textures().decoded == before_mip,
                         "explicit mip invalidation must also ignore unused levels")) return 1;
    std::fill(memory.begin() + 1046, memory.begin() + 1110, 2);
    if (!draw() || !check(pixel(8) == 0xFFFF0000u &&
                         renderer.textures().decoded == before_mip + 1,
                         "mip base write must update visible pixels")) return 1;
    // VQ 8x8: codebook at 2048, unused mip indices 4096..4101, base at 4102.
    frame.lists[0][0].tcw = (1u << 27) | (1u << 30) | (1u << 31) | (2048 / 8);
    for (unsigned i = 0; i < 4; ++i) { memory[2048 + i * 2] = 0; memory[2049 + i * 2] = 0xF8; }
    if (!draw() || !check(pixel(8) == 0xFF0000FFu, "VQ mip base reads red codebook")) return 1;
    const auto before_vq = renderer.textures().decoded;
    memory[4097] = 99;
    if (!draw() || !check(renderer.textures().decoded == before_vq,
                         "unused VQ mip indices must not invalidate base")) return 1;
    for (unsigned i = 0; i < 4; ++i) { memory[2048 + i * 2] = 0xE0; memory[2049 + i * 2] = 7; }
    if (!draw() || !check(pixel(8) == 0xFF00FF00u &&
                         renderer.textures().decoded == before_vq + 1,
                         "VQ codebook write must refresh visible pixels")) return 1;
    // Rebind a non-page-aligned backing, then use a page for the first time. Its
    // baseline must be taken on insertion, before the first guest write to it.
    std::vector<std::uint8_t> fresh(memory.size() + 128, 0);
    renderer.set_memory(fresh.data(), fresh.size(), nullptr, PaletteFormat::Argb1555);
    const unsigned tail = static_cast<unsigned>(memory.size());
    frame.lists[0][0].tcw = (1u << 27) | (1u << 26) | (tail / 8);
    frame.lists[0][0].tsp = 0;
    for (unsigned i = 0; i < 64; ++i) fresh[tail + 2*i + 1] = 0xF8;
    if (!draw() || !check(pixel(8) == 0xFF0000FFu, "tail-page insertion")) return 1;
    for (unsigned i = 0; i < 64; ++i) {
        fresh[tail + 2*i] = 0x1F;
        fresh[tail + 2*i + 1] = 0;
    }
    if (!draw() || !check(pixel(8) == 0xFFFF0000u, "first write to newly watched tail page")) return 1;
    renderer.set_memory(memory.data(), memory.size(), nullptr, PaletteFormat::Argb1555);
    // Host point-sampling override: the guest TSP word still asks for bilinear, but the cache
    // must build a different sampler (the override is part of the sampler key) and report it.
    // This is the runtime equivalent of the Dreamcast port's bits-13-14 clear, without touching
    // guest state.
    renderer.textures().set_force_point_sampling(true);
    const auto forced_before = renderer.textures().forced_point_samplers;
    frame.lists[0][0].tcw = (1u << 27) | (1u << 26); // linear RGB565, offset 0
    frame.lists[0][0].tsp = (3u << 22) | (1u << 13); // bilinear, 8x8
    if (!draw() || !check(renderer.textures().forced_point_samplers > forced_before,
                         "host override must build a point sampler for a bilinear TSP word"))
        return 1;
    renderer.textures().set_force_point_sampling(false);
    std::printf("PASS: explicit invalidation, mip/VQ ranges, palette refresh and 2060 new keys; "
                "allocations=%u reused=%u\n", renderer.textures().resource_allocations,
                renderer.textures().reused_uploads);
    std::printf("PASS: VRAM rewrite updates pixels; unchanged textures stay cached (%s)\n",
                ctx.caps().device_name.c_str());
    renderer.destroy();
    if (!check(renderer.textures().live_image_bytes == 0,
               "destroy must release all tracked image allocations including fallback")) return 1;
}
