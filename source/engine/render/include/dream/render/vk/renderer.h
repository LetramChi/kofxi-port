// Drawing a decoded frame (WP2.3 step 3). Opaque geometry only for now: depth, culling and
// per-vertex colour, no textures and no transparency. The pipeline state that varies per polygon
// (depth compare, depth write, culling) comes from the hardware's own ISP word, so the pipelines
// are cached on exactly the bits that matter.
#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "dream/render/display_list.h"
#include "dream/render/vk/context.h"
#include "dream/render/vk/resources.h"
#include "dream/render/vk/texture_cache.h"

#include <vulkan/vulkan.h>

namespace dream::render::vk {

// What the guest's registers say the frame is, so the projection matches the game's own idea of
// the screen rather than the window.
struct FrameGeometry {
    // The region of the guest's screen to show. Normally the whole 640x480 framebuffer; a
    // bring-up can widen it to see geometry the game places off-screen.
    float left = 0, top = 0;
    float width = 640, height = 480;
    // The punch-through threshold, from the hardware's PT_ALPHA_REF register (PVR + 0x11C).
    float alpha_ref = 1.0f / 255.0f;
};

class Renderer {
public:
    Renderer() = default;
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    bool create(Context& ctx, VkRenderPass render_pass);
    // Points the renderer at the guest's video and palette memory so textures can be decoded.
    void set_memory(const std::uint8_t* vram, std::size_t vram_size,
                    const std::uint32_t* palette_ram, PaletteFormat palette_format);
    TextureCache& textures() noexcept { return textures_; }
    void destroy();

    // Records the draw commands for one decoded frame. The caller has already begun the render
    // pass and set the viewport and scissor.
    // `upload` is a command buffer outside a render pass, where textures are uploaded; it may be
    // the same buffer as `cmd` provided draw() is called before the render pass begins.
    void draw(VkCommandBuffer cmd, const Frame& frame, const FrameGeometry& geometry,
              VkExtent2D target);
    // Depth peeling: the passes draw either the solid lists or one translucent layer. Pipelines
    // are tied to the render pass they were created for, so the caller provides the peel pass and
    // the two depth views (opaque bounds and the previous blended layer).
    enum class DrawMode { All, OpaqueOnly, TranslucentLayer, TranslucentDepth };
    void set_peel_render_passes(VkRenderPass depth_pass, VkRenderPass colour_pass);
    void set_peel_depth_views(VkImageView opaque, VkImageView previous);
    void draw_part(VkCommandBuffer cmd, const Frame& frame, const FrameGeometry& geometry,
                   VkExtent2D target, DrawMode mode, int peel_layer);
    // Decodes and uploads every texture the frame needs. Call outside the render pass.
    void prepare(VkCommandBuffer upload, const Frame& frame);
    // Bring-up aid: draw every list with blending off, to see the geometry a frame contains
    // without transparency hiding any of it.
    bool draw_all_lists = false;

    const std::string& error() const noexcept { return error_; }

    // Tirones al crear pipelines (KOF XI, fase 10.4). La primera vez que el juego usa una
    // combinacion de profundidad y mezcla, el driver compila sus shaders y ese cuadro puede tardar
    // decenas o cientos de ms. Una cache de pipelines en disco (datos del driver) mas la lista de
    // combinaciones ya vistas permiten crearlas todas al arrancar, antes de jugar.
    // set_pipeline_cache_data: antes de create(). warm(): crea ahora (y despues de cada cambio de
    // pasadas) las combinaciones de una sesion anterior.
    void set_pipeline_cache_data(std::vector<std::uint8_t> data) { cache_seed_ = std::move(data); }
    std::vector<std::uint8_t> pipeline_cache_data() const;
    std::vector<std::uint16_t> pipeline_keys() const;
    void warm(const std::vector<std::uint16_t>& keys);
    double pipeline_ms = 0.0;               // tiempo total creando pipelines
    std::uint32_t pipelines_created = 0;    // pipelines creadas (incluye las del arranque)
    std::uint32_t pipelines_in_play = 0;    // creadas mientras se jugaba (fuera de warm)
    double pipeline_worst_ms = 0.0;

    // Diagnostics from the last draw.
    std::uint32_t drawn_polygons = 0, drawn_vertices = 0, pipelines = 0, textured_polygons = 0,
                  blended_polygons = 0, punch_through_polygons = 0;

private:
    // The pipeline state a polygon can vary. Packed so it can key the cache.
    struct PipelineKey {
        std::uint32_t depth_mode : 3;  // ISP DepthMode
        std::uint32_t depth_write : 1;
        std::uint32_t cull_mode : 2;  // ISP CullMode
        std::uint32_t src_blend : 3;  // TSP SrcInstr
        std::uint32_t dst_blend : 3;  // TSP DstInstr
        std::uint32_t blend : 1;      // blending on at all (the translucent list)
        std::uint32_t peel : 1;       // depth-peeling layer pipeline (LESS, depth writes on)
        std::uint32_t no_colour : 1;  // peeling depth pre-pass: depth only, no colour writes
        std::uint32_t padding : 17;
        std::uint32_t bits() const noexcept {
            return depth_mode | (depth_write << 3) | (cull_mode << 4) | (src_blend << 6) |
                   (dst_blend << 9) | (blend << 12) | (peel << 13) | (no_colour << 14);
        }
        bool operator==(const PipelineKey& o) const noexcept { return bits() == o.bits(); }
    };
    struct KeyHash {
        std::size_t operator()(const PipelineKey& k) const noexcept { return k.bits(); }
    };

    VkPipeline pipeline_for(const PipelineKey& key);
    VkPipelineCache cache_ = VK_NULL_HANDLE;
    std::vector<std::uint8_t> cache_seed_;
    std::vector<std::uint16_t> seen_keys_, warm_keys_;
    bool warming_ = false;
    void warm_now();

    Context* ctx_ = nullptr;
    VkRenderPass render_pass_ = VK_NULL_HANDLE;
    VkRenderPass peel_depth_pass_ = VK_NULL_HANDLE;
    VkRenderPass peel_colour_pass_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout depth_layout_ = VK_NULL_HANDLE;
    VkDescriptorPool depth_pool_ = VK_NULL_HANDLE;
    VkDescriptorSet depth_set_ = VK_NULL_HANDLE;
    VkSampler depth_sampler_ = VK_NULL_HANDLE;
    AttachmentImage dummy_depth_;
    VkShaderModule vs_ = VK_NULL_HANDLE, fs_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    std::unordered_map<PipelineKey, VkPipeline, KeyHash> pipelines_;
    VkDescriptorSetLayout set_layout_ = VK_NULL_HANDLE;
    TextureCache textures_;
    std::unordered_map<std::uint64_t, VkDescriptorSet> frame_sets_;
    VkDescriptorSet fallback_set_ = VK_NULL_HANDLE;
    HostBuffer vertices_;
    std::vector<float> staging_;  // vertex data in the shader's layout
    std::string error_;
};

}  // namespace dream::render::vk
