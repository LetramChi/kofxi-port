// Compile the pinned decoder in a separate namespace as a differential reference.
// No ROM data; this deliberately does not include the patched decoder.
#define dream reference_dream
#include "../../third_party/dream-recomp/render/src/texture.cpp"
#undef dream

bool reference_decode(std::uint32_t tcw, std::uint32_t tsp,
                      const std::vector<std::uint8_t>& memory, const std::uint32_t* palette,
                      std::vector<std::uint32_t>& out) {
    reference_dream::render::TextureInfo info;
    if (!reference_dream::render::describe_texture(tcw, tsp, 0, info)) return false;
    return reference_dream::render::decode_texture(info, memory.data(), memory.size(), palette, out);
}
