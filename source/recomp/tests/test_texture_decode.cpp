#include <doctest.h>
#include "dream/render/texture.h"
#include <chrono>
#include <cstdio>

bool reference_decode(std::uint32_t, std::uint32_t, const std::vector<std::uint8_t>&,
                      const std::uint32_t*, std::vector<std::uint32_t>&);

TEST_CASE("texture decoder preserves the pinned decoder across formats and layouts") {
    std::vector<std::uint8_t> memory(4 * 1024 * 1024);
    std::uint32_t random = 1, palette[1024];
    for (auto& byte : memory) { random = random * 1664525u + 1013904223u; byte = static_cast<std::uint8_t>(random >> 24); }
    for (auto& pixel : palette) { random = random * 1664525u + 1013904223u; pixel = random; }
    std::vector<std::uint32_t> expected, actual;
    for (unsigned format = 0; format < 7; ++format)
        for (unsigned layout = 0; layout < 4; ++layout)
            for (unsigned w = 0; w < 5; ++w)
                for (unsigned h = 0; h < 5; ++h) {
                    const auto tcw = (format << 27) | ((layout & 1) << 30) | ((layout >> 1) << 31) | 16;
                    const auto tsp = (w << 3) | h;
                    dream::render::TextureInfo info;
                    if (!dream::render::describe_texture(tcw, tsp, 0, info)) continue;
                    const bool ref = reference_decode(tcw, tsp, memory, palette, expected);
                    const bool result = dream::render::decode_texture(info, memory.data(), memory.size(), palette, actual);
                    REQUIRE(result == ref);
                    CHECK(actual == expected);
                }
}

TEST_CASE("large twiddled texture decoding avoids per-texel bit walks") {
    std::vector<std::uint8_t> memory(2 * 1024 * 1024, 0xAB);
    std::uint32_t palette[1024]{};
    for (unsigned i = 0; i < 1024; ++i) palette[i] = i;
    const auto tcw = 6u << 27; // Palette8, twiddled 1024x1024
    const auto tsp = 63u;
    dream::render::TextureInfo info;
    REQUIRE(dream::render::describe_texture(tcw, tsp, 0, info));
    std::vector<std::uint32_t> expected, actual;
    double ref_ms = 0, fast_ms = 0;
    for (unsigned trial = 0; trial < 8; ++trial) {
        auto start = std::chrono::steady_clock::now();
        REQUIRE(reference_decode(tcw, tsp, memory, palette, expected));
        ref_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        start = std::chrono::steady_clock::now();
        REQUIRE(dream::render::decode_texture(info, memory.data(), memory.size(), palette, actual));
        fast_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        REQUIRE(actual == expected);
    }
    std::printf("decode benchmark: pinned %.3f ms, patched %.3f ms (8 decodes)\n", ref_ms, fast_ms);
    // A deliberately broad gate: a substantial algorithmic change, not a timing micro-tweak.
    CHECK(fast_ms < ref_ms * 0.8);
}
