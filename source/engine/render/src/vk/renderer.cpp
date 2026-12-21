// See renderer.h.
#include "dream/render/vk/renderer.h"
#include <chrono>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cstring>
#include <vector>

#include "dream/render/tsp.h"

#include "geometry_frag.h"
#include "geometry_vert.h"

namespace dream::render::vk {

namespace {

// Vertex layout handed to the shaders: position (x, y, 1/w), texture coordinates, base colour and
// offset colour as floats. Nine floats; unpacking the colours here keeps the shader simple and the
// cost is a frame's worth of arithmetic on the CPU, which is nothing beside the draw calls.
constexpr std::size_t kFloatsPerVertex = 3 + 2 + 4 + 4;

// ISP/TSP instruction word (Flycast's ISP_TSP union): the fields that decide pipeline state.
constexpr std::uint32_t isp_depth_mode(std::uint32_t isp) {
    return (isp >> 29) & 7u;
}
constexpr std::uint32_t isp_cull_mode(std::uint32_t isp) {
    return (isp >> 27) & 3u;
}
constexpr std::uint32_t isp_z_write_disable(std::uint32_t isp) {
    return (isp >> 26) & 1u;
}

// The hardware's eight depth comparisons, in its own order. The depth buffer holds a logarithm of
// 1/w, so "nearer" is a larger value and the senses are the reverse of the usual convention.
VkCompareOp depth_compare(std::uint32_t mode) {
    switch (mode) {
        case 0:
            return VK_COMPARE_OP_NEVER;
        case 1:
            return VK_COMPARE_OP_LESS;
        case 2:
            return VK_COMPARE_OP_EQUAL;
        case 3:
            return VK_COMPARE_OP_LESS_OR_EQUAL;
        case 4:
            return VK_COMPARE_OP_GREATER;
        case 5:
            return VK_COMPARE_OP_NOT_EQUAL;
        case 6:
            return VK_COMPARE_OP_GREATER_OR_EQUAL;
        default:
            return VK_COMPARE_OP_ALWAYS;
    }
}

// Culling is by signed area on the hardware, with two thresholds we cannot express directly. Modes
// 2 and 3 are the ordinary back-face and front-face cases; 0 and 1 disable it.
VkCullModeFlags cull_flags(std::uint32_t mode) {
    switch (mode) {
        case 2:
            return VK_CULL_MODE_FRONT_BIT;
        case 3:
            return VK_CULL_MODE_BACK_BIT;
        default:
            return VK_CULL_MODE_NONE;
    }
}

void unpack_colour(std::uint32_t argb, float* out) {
    out[0] = static_cast<float>((argb >> 16) & 0xFFu) / 255.0f;  // r
    out[1] = static_cast<float>((argb >> 8) & 0xFFu) / 255.0f;   // g
    out[2] = static_cast<float>(argb & 0xFFu) / 255.0f;          // b
    out[3] = static_cast<float>((argb >> 24) & 0xFFu) / 255.0f;  // a
}

VkShaderModule make_module(VkDevice device, const std::uint32_t* code, std::size_t bytes) {
    VkShaderModuleCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = bytes;
    ci.pCode = code;
    VkShaderModule m = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &ci, nullptr, &m);
    return m;
}

struct PushConstants {
    float scale[2];
    float offset[2];
    std::int32_t mode;
    float alpha_ref;
    std::int32_t peel;  // 0 normal, 1..N layer; matches the fragment shader's push constant
};

// What identifies a texture within one frame: the control word, plus the TSP bits that carry the
// size. Everything the sampler reads is decided per texture in prepare(), so it does not belong
// here; two polygons that share these bits share the decoded image.
constexpr std::uint64_t texture_key(const Polygon& p) {
    return (static_cast<std::uint64_t>(p.tcw) << 32) | (p.tsp & 0x3Fu);
}

// Parameter control word and TSP fields the fragment shader needs.
constexpr std::uint32_t pcw_texture(std::uint32_t p) {
    return (p >> 3) & 1u;
}
constexpr std::uint32_t pcw_offset(std::uint32_t p) {
    return (p >> 2) & 1u;
}
// The hardware's eight blend factors. Index 2 and 3 mean "the other colour", which is the
// destination colour for a source factor and the source colour for a destination factor; the rest
// are the same on both sides.
VkBlendFactor src_factor(std::uint32_t instr) {
    switch (instr) {
        case 0:
            return VK_BLEND_FACTOR_ZERO;
        case 1:
            return VK_BLEND_FACTOR_ONE;
        case 2:
            return VK_BLEND_FACTOR_DST_COLOR;
        case 3:
            return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
        case 4:
            return VK_BLEND_FACTOR_SRC_ALPHA;
        case 5:
            return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case 6:
            return VK_BLEND_FACTOR_DST_ALPHA;
        default:
            return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    }
}
VkBlendFactor dst_factor(std::uint32_t instr) {
    switch (instr) {
        case 0:
            return VK_BLEND_FACTOR_ZERO;
        case 1:
            return VK_BLEND_FACTOR_ONE;
        case 2:
            return VK_BLEND_FACTOR_SRC_COLOR;
        case 3:
            return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
        case 4:
            return VK_BLEND_FACTOR_SRC_ALPHA;
        case 5:
            return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        case 6:
            return VK_BLEND_FACTOR_DST_ALPHA;
        default:
            return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    }
}

}  // namespace

Renderer::~Renderer() {
    destroy();
}

bool Renderer::create(Context& ctx, VkRenderPass render_pass) {
    ctx_ = &ctx;
    render_pass_ = render_pass;
    {
        // Cache de pipelines (fase 10.4). Datos de otro driver o de otra GPU: el driver los ignora.
        VkPipelineCacheCreateInfo pcci{};
        pcci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
        pcci.initialDataSize = cache_seed_.size();
        pcci.pInitialData = cache_seed_.empty() ? nullptr : cache_seed_.data();
        if (vkCreatePipelineCache(ctx.device(), &pcci, nullptr, &cache_) != VK_SUCCESS) {
            pcci.initialDataSize = 0;
            pcci.pInitialData = nullptr;
            if (vkCreatePipelineCache(ctx.device(), &pcci, nullptr, &cache_) != VK_SUCCESS) cache_ = VK_NULL_HANDLE;
        }
        cache_seed_.clear();
        cache_seed_.shrink_to_fit();
    }
    vs_ = make_module(ctx.device(), geometry_vert, sizeof geometry_vert);
    fs_ = make_module(ctx.device(), geometry_frag, sizeof geometry_frag);
    if (!vs_ || !fs_) {
        error_ = "failed to create the geometry shader modules";
        return false;
    }

    // One combined image sampler: the polygon's texture.
    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dslci{};
    dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dslci.bindingCount = 1;
    dslci.pBindings = &binding;
    if (vkCreateDescriptorSetLayout(ctx.device(), &dslci, nullptr, &set_layout_) != VK_SUCCESS) {
        error_ = "vkCreateDescriptorSetLayout failed";
        return false;
    }
    if (!textures_.create(ctx, set_layout_)) {
        error_ = textures_.error();
        return false;
    }

    // Set 1 carries the depth textures for peeling. It always exists so a single pipeline layout
    // works for both the normal and the peeling pass; without peeling it points at a 1x1 dummy.
    VkDescriptorSetLayoutBinding depth_bindings[2]{};
    for (unsigned i = 0; i < 2; ++i) {
        depth_bindings[i].binding = i;
        depth_bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        depth_bindings[i].descriptorCount = 1;
        depth_bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    VkDescriptorSetLayoutCreateInfo depth_layout_info{};
    depth_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    depth_layout_info.bindingCount = 2;
    depth_layout_info.pBindings = depth_bindings;
    if (vkCreateDescriptorSetLayout(ctx.device(), &depth_layout_info, nullptr, &depth_layout_) !=
        VK_SUCCESS) {
        error_ = "vkCreateDescriptorSetLayout(depth) failed";
        return false;
    }
    if (!dummy_depth_.create(ctx, pick_depth_format(ctx.physical_device()), {1, 1},
                             VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT)) {
        error_ = "could not create the dummy depth image";
        return false;
    }
    VkSamplerCreateInfo depth_sampler_info{};
    depth_sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    depth_sampler_info.magFilter = VK_FILTER_NEAREST;
    depth_sampler_info.minFilter = VK_FILTER_NEAREST;
    depth_sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    depth_sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    depth_sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    depth_sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    if (vkCreateSampler(ctx.device(), &depth_sampler_info, nullptr, &depth_sampler_) !=
        VK_SUCCESS) {
        error_ = "vkCreateSampler(depth) failed";
        return false;
    }
    VkDescriptorPoolSize depth_pool_size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2};
    VkDescriptorPoolCreateInfo depth_pool_info{};
    depth_pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    depth_pool_info.maxSets = 1;
    depth_pool_info.poolSizeCount = 1;
    depth_pool_info.pPoolSizes = &depth_pool_size;
    if (vkCreateDescriptorPool(ctx.device(), &depth_pool_info, nullptr, &depth_pool_) != VK_SUCCESS) {
        error_ = "vkCreateDescriptorPool(depth) failed";
        return false;
    }
    VkDescriptorSetAllocateInfo depth_alloc{};
    depth_alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    depth_alloc.descriptorPool = depth_pool_;
    depth_alloc.descriptorSetCount = 1;
    depth_alloc.pSetLayouts = &depth_layout_;
    if (vkAllocateDescriptorSets(ctx.device(), &depth_alloc, &depth_set_) != VK_SUCCESS) {
        error_ = "vkAllocateDescriptorSets(depth) failed";
        return false;
    }
    set_peel_depth_views(VK_NULL_HANDLE, VK_NULL_HANDLE);

    VkPushConstantRange range{};
    range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    range.size = sizeof(PushConstants);
    const VkDescriptorSetLayout layouts[2] = {set_layout_, depth_layout_};
    VkPipelineLayoutCreateInfo plci{};
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 2;
    plci.pSetLayouts = layouts;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &range;
    if (vkCreatePipelineLayout(ctx.device(), &plci, nullptr, &layout_) != VK_SUCCESS) {
        error_ = "vkCreatePipelineLayout failed";
        return false;
    }
    return true;
}

void Renderer::set_peel_render_passes(VkRenderPass depth_pass, VkRenderPass colour_pass) {
    if (peel_depth_pass_ == depth_pass && peel_colour_pass_ == colour_pass)
        return;
    peel_depth_pass_ = depth_pass;
    peel_colour_pass_ = colour_pass;
    for (auto& [key, pipeline] : pipelines_)
        vkDestroyPipeline(ctx_->device(), pipeline, nullptr);
    pipelines_.clear();
    pipelines = 0;
    warm_now();  // las mismas combinaciones, para las pasadas nuevas
}

std::vector<std::uint8_t> Renderer::pipeline_cache_data() const {
    std::vector<std::uint8_t> out;
    if (!ctx_ || !cache_) return out;
    std::size_t size = 0;
    if (vkGetPipelineCacheData(ctx_->device(), cache_, &size, nullptr) != VK_SUCCESS || size == 0) return out;
    out.resize(size);
    if (vkGetPipelineCacheData(ctx_->device(), cache_, &size, out.data()) != VK_SUCCESS) out.clear();
    else out.resize(size);
    return out;
}

std::vector<std::uint16_t> Renderer::pipeline_keys() const { return seen_keys_; }

void Renderer::warm(const std::vector<std::uint16_t>& keys) {
    for (auto k : keys)
        if (std::find(warm_keys_.begin(), warm_keys_.end(), k) == warm_keys_.end()) warm_keys_.push_back(k);
    warm_now();
}

void Renderer::warm_now() {
    if (!ctx_ || !render_pass_ || warm_keys_.empty()) return;
    warming_ = true;
    for (auto bits : warm_keys_) {
        PipelineKey key{};
        key.depth_mode = bits & 7u;
        key.depth_write = (bits >> 3) & 1u;
        key.cull_mode = (bits >> 4) & 3u;
        key.src_blend = (bits >> 6) & 7u;
        key.dst_blend = (bits >> 9) & 7u;
        key.blend = (bits >> 12) & 1u;
        key.peel = (bits >> 13) & 1u;
        key.no_colour = (bits >> 14) & 1u;
        pipeline_for(key);
    }
    warming_ = false;
}

void Renderer::set_peel_depth_views(VkImageView opaque, VkImageView previous) {
    if (!depth_set_)
        return;
    const VkImageView views[2] = {opaque ? opaque : dummy_depth_.view(),
                                  previous ? previous : dummy_depth_.view()};
    VkDescriptorImageInfo info[2]{};
    VkWriteDescriptorSet writes[2]{};
    for (unsigned i = 0; i < 2; ++i) {
        info[i].sampler = depth_sampler_;
        info[i].imageView = views[i];
        info[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = depth_set_;
        writes[i].dstBinding = i;
        writes[i].descriptorCount = 1;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        writes[i].pImageInfo = &info[i];
    }
    vkUpdateDescriptorSets(ctx_->device(), 2, writes, 0, nullptr);
}

VkPipeline Renderer::pipeline_for(const PipelineKey& key) {
    if (auto it = pipelines_.find(key); it != pipelines_.end())
        return it->second;

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vs_;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fs_;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = static_cast<std::uint32_t>(kFloatsPerVertex * sizeof(float));
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    const std::array<VkVertexInputAttributeDescription, 4> attributes{{
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
        {1, 0, VK_FORMAT_R32G32_SFLOAT, 3 * sizeof(float)},
        {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 5 * sizeof(float)},
        {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 9 * sizeof(float)},
    }};
    VkPipelineVertexInputStateCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vi.vertexBindingDescriptionCount = 1;
    vi.pVertexBindingDescriptions = &binding;
    vi.vertexAttributeDescriptionCount = static_cast<std::uint32_t>(attributes.size());
    vi.pVertexAttributeDescriptions = attributes.data();

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;

    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = cull_flags(key.cull_mode);
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = key.depth_write ? VK_TRUE : VK_FALSE;
    // Peeling finds the layer with LESS (farthest first) in the depth-only pass, then draws exactly
    // that layer with EQUAL in the colour pass.
    ds.depthCompareOp = key.peel
                             ? (key.no_colour ? VK_COMPARE_OP_LESS : VK_COMPARE_OP_LESS_OR_EQUAL)
                             : depth_compare(key.depth_mode);

    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = key.no_colour
                               ? 0u
                               : (VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                  VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT);
    if (key.blend) {
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = src_factor(key.src_blend);
        blend.dstColorBlendFactor = dst_factor(key.dst_blend);
        blend.colorBlendOp = VK_BLEND_OP_ADD;
        blend.srcAlphaBlendFactor = blend.srcColorBlendFactor;
        blend.dstAlphaBlendFactor = blend.dstColorBlendFactor;
        blend.alphaBlendOp = VK_BLEND_OP_ADD;
    }
    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &blend;

    const VkDynamicState dynamics[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy{};
    dy.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dy.dynamicStateCount = 2;
    dy.pDynamicStates = dynamics;

    VkGraphicsPipelineCreateInfo gpci{};
    gpci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    gpci.stageCount = 2;
    gpci.pStages = stages;
    gpci.pVertexInputState = &vi;
    gpci.pInputAssemblyState = &ia;
    gpci.pViewportState = &vp;
    gpci.pRasterizationState = &rs;
    gpci.pMultisampleState = &ms;
    gpci.pDepthStencilState = &ds;
    gpci.pColorBlendState = &cb;
    gpci.pDynamicState = &dy;
    gpci.layout = layout_;
    gpci.renderPass = render_pass_;
    if (key.peel) {
        const VkRenderPass pass = key.no_colour && peel_depth_pass_ ? peel_depth_pass_
                                                                  : peel_colour_pass_;
        if (pass)
            gpci.renderPass = pass;
    }

    VkPipeline pipeline = VK_NULL_HANDLE;
    const auto t0 = std::chrono::steady_clock::now();
    if (vkCreateGraphicsPipelines(ctx_->device(), cache_, 1, &gpci, nullptr, &pipeline) !=
        VK_SUCCESS) {
        error_ = "vkCreateGraphicsPipelines failed";
        return VK_NULL_HANDLE;
    }
    const double took_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    pipeline_ms += took_ms;
    pipeline_worst_ms = std::max(pipeline_worst_ms, took_ms);
    ++pipelines_created;
    if (!warming_) ++pipelines_in_play;
    const auto bits = static_cast<std::uint16_t>(key.bits());
    if (std::find(seen_keys_.begin(), seen_keys_.end(), bits) == seen_keys_.end()) seen_keys_.push_back(bits);
    pipelines_.emplace(key, pipeline);
    pipelines = static_cast<std::uint32_t>(pipelines_.size());
    return pipeline;
}

void Renderer::set_memory(const std::uint8_t* vram, std::size_t vram_size,
                          const std::uint32_t* palette_ram, PaletteFormat palette_format) {
    textures_.set_memory(vram, vram_size, palette_ram, palette_format);
    textures_.invalidate_changed_vram();
    frame_sets_.clear();
}

// Textures are decoded and uploaded before the render pass begins, because a copy cannot be
// recorded inside one. The descriptor sets are remembered for the draw that follows.
void Renderer::prepare(VkCommandBuffer upload, const Frame& frame) {
    ++textures_.render_serial;
    textures_.invalidate_changed_vram();
    frame_sets_.clear();
    fallback_set_ = textures_.fallback(upload);
    // Two passes, because whether a texture is addressed with repeat or clamp is a property of
    // every polygon that samples it, not of the first one seen. One strip that genuinely wraps is
    // enough to need repeat for all of them; the union is the safe way round, since clamping
    // something that does tile would lose the repetition, while repeating something that does not
    // only costs the seam this is here to remove.
    struct Use {
        std::uint32_t tcw = 0, tsp = 0;
        bool tiled = false;
    };
    std::unordered_map<std::uint64_t, Use> used;
    for (const auto& list : frame.lists)
        for (const Polygon& p : list) {
            if (!pcw_texture(p.pcw))
                continue;
            Use& u = used[texture_key(p)];
            u.tcw = p.tcw;
            u.tsp = p.tsp;
            u.tiled = u.tiled || polygon_tiles(frame, p);
        }
    // 0.9.28: las que hay que decodificar, en paralelo antes; get() las sube en el mismo orden de siempre.
    {
        std::vector<TextureCache::Want> wants;
        wants.reserve(used.size());
        for (const auto& [key, u] : used) wants.push_back({u.tcw, u.tsp, u.tiled});
        textures_.predecode(wants);
    }
    for (const auto& [key, u] : used)
        frame_sets_[key] = textures_.get(upload, u.tcw, u.tsp, u.tiled);
    textures_.drop_predecoded();
}

void Renderer::draw(VkCommandBuffer cmd, const Frame& frame, const FrameGeometry& geometry,
                    VkExtent2D target) {
    draw_part(cmd, frame, geometry, target, DrawMode::All, 0);
}

void Renderer::draw_part(VkCommandBuffer cmd, const Frame& frame, const FrameGeometry& geometry,
                         VkExtent2D target, DrawMode mode, int peel_layer) {
    drawn_polygons = 0;
    drawn_vertices = 0;
    textured_polygons = 0;
    blended_polygons = 0;
    punch_through_polygons = 0;
    if (frame.vertices.empty())
        return;

    // Opt-in interim ordering: split each translucent quad into a grid of cells and sort the cells
    // instead of the whole quad. A per-pixel order needs depth peeling or OIT; this reduces the
    // error where a single depth cannot represent a sloped surface, at the cost of more triangles.
    const int split = [] {
        const char* value = std::getenv("KOFXI_TRANSLUCENT_SPLIT");
        const int parsed = value ? std::atoi(value) : 0;
        return std::clamp(parsed, 0, 16);
    }();
    std::vector<Vertex> split_vertices;
    std::vector<Polygon> split_polygons;
    if (split > 1) {
        std::size_t translucent = 0;
        for (const Polygon& p : frame.lists[static_cast<unsigned>(ListType::Translucent)])
            translucent += p.count == 4 ? static_cast<std::size_t>(split) * split : 1;
        split_vertices.reserve(translucent * 4);
        split_polygons.reserve(translucent);
    }
    struct Item {
        const Polygon* poly;
        float depth;  // 1/w: larger is nearer
        float farthest = 0.0f;
        bool blended;
        bool alpha_test;
    };
    std::vector<Item> items;
    const auto add_list = [&](ListType list, bool blended, bool alpha_test) {
        for (const Polygon& p : frame.lists[static_cast<unsigned>(list)]) {
            if (list == ListType::Translucent && split > 1 && p.count == 4) {
                // The decoder emits quads as TL, BL, TR, BR. Interpolating them in screen space
                // keeps the display list's attributes: the shader applies the perspective divide.
                const Vertex& tl = frame.vertices[p.first + 0];
                const Vertex& bl = frame.vertices[p.first + 1];
                const Vertex& tr = frame.vertices[p.first + 2];
                const Vertex& br = frame.vertices[p.first + 3];
                // Position and 1/w are linear in screen space; UV and colours are not. The shader
                // multiplies them by 1/w and divides afterwards, so the split corners must carry the
                // perspective-correct value, not a plain screen-space interpolation.
                const auto corner = [](const Vertex& tl, const Vertex& bl, const Vertex& tr,
                                       const Vertex& br, float s, float t) {
                    const float w0 = (1.0f - s) * (1.0f - t), w1 = (1.0f - s) * t;
                    const float w2 = s * (1.0f - t), w3 = s * t;
                    const float z = w0 * tl.z + w1 * bl.z + w2 * tr.z + w3 * br.z;
                    const float denom = w0 * tl.z + w1 * bl.z + w2 * tr.z + w3 * br.z;
                    const auto blend = [&](float a, float b, float c, float d) {
                        return denom != 0.0f
                                   ? (w0 * a * tl.z + w1 * b * bl.z + w2 * c * tr.z + w3 * d * br.z) /
                                         denom
                                   : a;
                    };
                    const auto blend_colour = [&](std::uint32_t a, std::uint32_t b,
                                                  std::uint32_t c, std::uint32_t d) {
                        std::uint32_t value = 0;
                        for (unsigned shift = 0; shift < 32; shift += 8) {
                            const float channel =
                                blend(static_cast<float>((a >> shift) & 0xFFu),
                                      static_cast<float>((b >> shift) & 0xFFu),
                                      static_cast<float>((c >> shift) & 0xFFu),
                                      static_cast<float>((d >> shift) & 0xFFu));
                            value |= static_cast<std::uint32_t>(std::clamp(channel, 0.0f, 255.0f) +
                                                                0.5f)
                                     << shift;
                        }
                        return value;
                    };
                    Vertex vertex;
                    vertex.x = w0 * tl.x + w1 * bl.x + w2 * tr.x + w3 * br.x;
                    vertex.y = w0 * tl.y + w1 * bl.y + w2 * tr.y + w3 * br.y;
                    vertex.z = z;
                    vertex.u = blend(tl.u, bl.u, tr.u, br.u);
                    vertex.v = blend(tl.v, bl.v, tr.v, br.v);
                    vertex.base = blend_colour(tl.base, bl.base, tr.base, br.base);
                    vertex.offset = blend_colour(tl.offset, bl.offset, tr.offset, br.offset);
                    return vertex;
                };
                for (int row = 0; row < split; ++row) {
                    const float t0 = static_cast<float>(row) / split;
                    const float t1 = static_cast<float>(row + 1) / split;
                    for (int column = 0; column < split; ++column) {
                        const float s0 = static_cast<float>(column) / split;
                        const float s1 = static_cast<float>(column + 1) / split;
                        const Vertex top_left = corner(tl, bl, tr, br, s0, t0);
                        const Vertex bottom_left = corner(tl, bl, tr, br, s0, t1);
                        const Vertex top_right = corner(tl, bl, tr, br, s1, t0);
                        const Vertex bottom_right = corner(tl, bl, tr, br, s1, t1);
                        Polygon cell = p;
                        // Split vertices are appended after the frame's own, so offsets into the
                        // packed buffer include that prefix.
                        cell.first = static_cast<std::uint32_t>(frame.vertices.size() +
                                                                split_vertices.size());
                        cell.count = 4;
                        split_vertices.push_back(top_left);
                        split_vertices.push_back(bottom_left);
                        split_vertices.push_back(top_right);
                        split_vertices.push_back(bottom_right);
                        split_polygons.push_back(cell);
                        const float centre = 0.25f * (top_left.z + bottom_left.z +
                                                      top_right.z + bottom_right.z);
                        items.push_back({&split_polygons.back(), centre, centre, blended, alpha_test});
                    }
                }
                continue;
            }
            float nearest = 0.0f, farthest = 1.0f;
            for (std::uint32_t i = 0; i < p.count; ++i) {
                nearest = std::max(nearest, frame.vertices[p.first + i].z);
                farthest = std::min(farthest, frame.vertices[p.first + i].z);
            }
            items.push_back({&p, nearest, farthest, blended, alpha_test});
        }
    };
    if (mode != DrawMode::TranslucentLayer) {
        add_list(ListType::Opaque, false, false);
        add_list(ListType::PunchThrough, false, true);
    }
    const std::size_t translucent_start = items.size();
    if (mode != DrawMode::OpaqueOnly)
        add_list(ListType::Translucent, true, false);
    // Back to front: the farthest surface has the smallest 1/w and must be drawn first.
    std::stable_sort(items.begin() + static_cast<std::ptrdiff_t>(translucent_start), items.end(),
                     [](const Item& a, const Item& b) { return a.depth < b.depth; });
    // Diagnostic: count translucent pairs that overlap on screen and whose depth ranges interleave.
    // Those are exactly the pairs a per-polygon sort cannot order correctly. Off by default; the
    // pair scan is quadratic and only runs for measurement.
    if (std::getenv("KOFXI_TRANSLUCENT_OVERLAP")) {
        static std::uint64_t frames = 0, pairs = 0, crossing = 0, frames_with = 0, skipped = 0;
        struct Report {
            ~Report() {
                std::fprintf(stderr,
                    "translucent overlap: frames=%llu pairs=%llu crossing=%llu "
                    "frames_with_crossing=%llu skipped_frames=%llu\n",
                    static_cast<unsigned long long>(frames),
                    static_cast<unsigned long long>(pairs),
                    static_cast<unsigned long long>(crossing),
                    static_cast<unsigned long long>(frames_with),
                    static_cast<unsigned long long>(skipped));
            }
        };
        static Report report;
        ++frames;
        const std::size_t first = translucent_start;
        const std::size_t last = items.size();
        if (last - first > 2048) {
            ++skipped;
        } else {
            bool any = false;
            for (std::size_t i = first; i < last; ++i) {
                const Item& a = items[i];
                float ax0 = 1e30f, ax1 = -1e30f, ay0 = 1e30f, ay1 = -1e30f;
                for (std::uint32_t v = 0; v < a.poly->count; ++v) {
                    const Vertex& vertex = frame.vertices[a.poly->first + v];
                    ax0 = std::min(ax0, vertex.x); ax1 = std::max(ax1, vertex.x);
                    ay0 = std::min(ay0, vertex.y); ay1 = std::max(ay1, vertex.y);
                }
                for (std::size_t j = i + 1; j < last; ++j) {
                    const Item& b = items[j];
                    float bx0 = 1e30f, bx1 = -1e30f, by0 = 1e30f, by1 = -1e30f;
                    for (std::uint32_t v = 0; v < b.poly->count; ++v) {
                        const Vertex& vertex = frame.vertices[b.poly->first + v];
                        bx0 = std::min(bx0, vertex.x); bx1 = std::max(bx1, vertex.x);
                        by0 = std::min(by0, vertex.y); by1 = std::max(by1, vertex.y);
                    }
                    if (std::max(ax0, bx0) >= std::min(ax1, bx1) ||
                        std::max(ay0, by0) >= std::min(ay1, by1))
                        continue;
                    ++pairs;
                    if (a.farthest < b.depth && b.farthest < a.depth) {
                        ++crossing;
                        any = true;
                    }
                }
            }
            if (any) ++frames_with;
        }
    }

    // Pack the vertices into the shader's layout. Split cells are appended after the frame's own
    // vertices, so the original polygon offsets stay valid.
    const std::vector<Vertex>* source_vertices = &frame.vertices;
    std::vector<Vertex> combined_vertices;
    if (!split_vertices.empty()) {
        combined_vertices = frame.vertices;
        combined_vertices.insert(combined_vertices.end(), split_vertices.begin(),
                                 split_vertices.end());
        source_vertices = &combined_vertices;
    }
    staging_.resize(source_vertices->size() * kFloatsPerVertex);
    float* out = staging_.data();
    for (const Vertex& v : *source_vertices) {
        out[0] = v.x;
        out[1] = v.y;
        out[2] = v.z;
        out[3] = v.u;
        out[4] = v.v;
        unpack_colour(v.base, out + 5);
        unpack_colour(v.offset, out + 9);
        out += kFloatsPerVertex;
    }
    const VkDeviceSize bytes = staging_.size() * sizeof(float);
    if (!vertices_.ensure(*ctx_, bytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT))
        return;
    vertices_.write(staging_.data(), static_cast<std::size_t>(bytes));

    // The guest draws to its own framebuffer size; the window may be any size, and the viewport
    // the caller set already stretches one to the other.
    PushConstants push{};
    push.scale[0] = 2.0f / geometry.width;
    push.scale[1] = 2.0f / geometry.height;
    push.offset[0] = -1.0f - 2.0f * geometry.left / geometry.width;
    push.offset[1] = -1.0f - 2.0f * geometry.top / geometry.height;
    (void)target;

    const VkDeviceSize zero = 0;
    VkBuffer buffer = vertices_.handle();
    vkCmdBindVertexBuffers(cmd, 0, 1, &buffer, &zero);

    // Opaque geometry only in this step. Punch-through and translucent lists need the alpha test
    // and the sorted pass, which are steps 4 and 5.
    // The hardware draws the lists in a fixed order and the game relies on it: opaque geometry
    // first, then punch-through (opaque with holes, so it can also write depth), then translucent
    // blended over the result.
    //
    // Translucent polygons are sorted back to front per strip. That is the fallback the hardware
    // does not need: a real PowerVR sorts per pixel, so two translucent surfaces that intersect
    // come out right and a per-strip sort cannot. Per-pixel sorting is a later refinement
    // (docs/runtime-render.md); a per-strip sort is what most Dreamcast rendering used for years
    // and is right for all but intersecting transparency.
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 1, 1, &depth_set_, 0,
                            nullptr);
    if (std::getenv("KOFXI_DRAW_DEBUG")) {
        unsigned use_alpha = 0, opaque_blend = 0, additive = 0;
        for (const Polygon& p : frame.lists[2]) {
            if (tsp_use_alpha(p.tsp)) ++use_alpha;
            if (tsp_src_instr(p.tsp) == 4 && tsp_dst_instr(p.tsp) == 5 && !tsp_use_alpha(p.tsp))
                ++opaque_blend;
            if (tsp_src_instr(p.tsp) == 1) ++additive;
        }
        std::fprintf(stderr,
                     "draw mode=%u items=%zu translucent=%zu opaque=%zu use_alpha=%u "
                     "opaque_blend=%u one_src=%u\n",
                     static_cast<unsigned>(mode), items.size(), frame.lists[2].size(),
                     frame.lists[0].size(), use_alpha, opaque_blend, additive);
    }
    VkPipeline bound = VK_NULL_HANDLE;
    for (const Item& item : items) {
        const Polygon& p = *item.poly;
        PipelineKey key{};
        key.depth_mode = isp_depth_mode(p.isp) & 7u;
        // A translucent surface tests depth but does not write it: writing would hide surfaces
        // behind it that still have to be blended in.
        // The depth pre-pass writes the layer's depth; the colour pass tests against it but does
        // not write, so the same layer is not blended twice.
        key.depth_write = (mode == DrawMode::TranslucentDepth)
                              ? 1u
                              : (peel_layer > 0 ? 0u
                                                : ((item.blended || isp_z_write_disable(p.isp)) ? 0u
                                                                                                : 1u));
        key.cull_mode = isp_cull_mode(p.isp) & 3u;
        key.blend = item.blended ? 1u : 0u;
        key.src_blend = tsp_src_instr(p.tsp) & 7u;
        key.dst_blend = tsp_dst_instr(p.tsp) & 7u;
        key.peel = peel_layer > 0 ? 1u : 0u;
        key.no_colour = mode == DrawMode::TranslucentDepth ? 1u : 0u;
        key.padding = 0;
        VkPipeline pipeline = pipeline_for(key);
        if (!pipeline)
            continue;
        if (pipeline != bound) {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
            bound = pipeline;
        }
        // A polygon whose texture could not be decoded draws untextured rather than not at all:
        // a flat shape in the right place says more during bring-up than a hole.
        VkDescriptorSet set = VK_NULL_HANDLE;
        if (pcw_texture(p.pcw)) {
            const auto it = frame_sets_.find(texture_key(p));
            if (it != frame_sets_.end())
                set = it->second;
        }
        push.mode = 0;
        if (set) {
            push.mode = static_cast<std::int32_t>(tsp_shading_instruction(p.tsp)) | 4;
            if (tsp_ignore_texture_alpha(p.tsp))
                push.mode |= 8;
            ++textured_polygons;
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set, 0,
                                    nullptr);
        } else if (fallback_set_) {
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1,
                                    &fallback_set_, 0, nullptr);
        }
        if (pcw_offset(p.pcw))
            push.mode |= 16;
        if (item.alpha_test) {
            push.mode |= 32;
            ++punch_through_polygons;
        }
        if (tsp_use_alpha(p.tsp))
            push.mode |= 64;
        if (item.blended)
            ++blended_polygons;
        push.alpha_ref = geometry.alpha_ref;
        push.peel = peel_layer;
        vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           0, sizeof push, &push);
        vkCmdDraw(cmd, p.count, 1, p.first, 0);
        ++drawn_polygons;
        drawn_vertices += p.count;
    }
}

void Renderer::destroy() {
    if (!ctx_ || !ctx_->device())
        return;
    vkDeviceWaitIdle(ctx_->device());
    for (auto& [key, pipeline] : pipelines_) vkDestroyPipeline(ctx_->device(), pipeline, nullptr);
    pipelines_.clear();
    if (cache_) {
        vkDestroyPipelineCache(ctx_->device(), cache_, nullptr);
        cache_ = VK_NULL_HANDLE;
    }
    textures_.destroy();
    if (set_layout_) {
        vkDestroyDescriptorSetLayout(ctx_->device(), set_layout_, nullptr);
        set_layout_ = VK_NULL_HANDLE;
    }
    if (depth_pool_) {
        vkDestroyDescriptorPool(ctx_->device(), depth_pool_, nullptr);
        depth_pool_ = VK_NULL_HANDLE;
        depth_set_ = VK_NULL_HANDLE;
    }
    if (depth_layout_) {
        vkDestroyDescriptorSetLayout(ctx_->device(), depth_layout_, nullptr);
        depth_layout_ = VK_NULL_HANDLE;
    }
    if (depth_sampler_) {
        vkDestroySampler(ctx_->device(), depth_sampler_, nullptr);
        depth_sampler_ = VK_NULL_HANDLE;
    }
    dummy_depth_.destroy();
    vertices_.destroy();
    if (layout_) {
        vkDestroyPipelineLayout(ctx_->device(), layout_, nullptr);
        layout_ = VK_NULL_HANDLE;
    }
    if (vs_) {
        vkDestroyShaderModule(ctx_->device(), vs_, nullptr);
        vs_ = VK_NULL_HANDLE;
    }
    if (fs_) {
        vkDestroyShaderModule(ctx_->device(), fs_, nullptr);
        fs_ = VK_NULL_HANDLE;
    }
    ctx_ = nullptr;
}

}  // namespace dream::render::vk
