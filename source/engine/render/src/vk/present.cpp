// See present.h.
#include "dream/render/vk/present.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "present_frag.h"
#include "present_vert.h"
#ifdef KOFXI_WINDOWS_UI
#include "kofxi_overlay_frag.h"
#include <algorithm>
#include <cmath>
#endif

namespace dream::render::vk {

namespace {

struct PushConstants {
    float scale[2];
    float offset[2];
    float texel[2];  // one source texel in texture coordinates
    float taps[2];   // source texels per output pixel, per axis; 1 or less when magnifying
    float mode[2];   // x: 1 = SHARP+ (KOF XI, fase 10.3)
};

VkShaderModule make_module(VkDevice device, const std::uint32_t* code, std::size_t bytes) {
    VkShaderModuleCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = bytes;
    ci.pCode = code;
    VkShaderModule m = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &ci, nullptr, &m);
    return m;
}

}  // namespace

Presenter::~Presenter() {
    destroy();
}

bool Presenter::create(Context& ctx, VkRenderPass render_pass) {
    ctx_ = &ctx;
    render_pass_ = render_pass;
    VkDevice dev = ctx.device();

    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo dslci{};
    dslci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dslci.bindingCount = 1;
    dslci.pBindings = &binding;
    if (vkCreateDescriptorSetLayout(dev, &dslci, nullptr, &set_layout_) != VK_SUCCESS) {
        error_ = "vkCreateDescriptorSetLayout failed for the presenter";
        return false;
    }
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
    VkDescriptorPoolCreateInfo dpci{};
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = 1;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes = &size;
    if (vkCreateDescriptorPool(dev, &dpci, nullptr, &pool_) != VK_SUCCESS) {
        error_ = "vkCreateDescriptorPool failed for the presenter";
        return false;
    }
    VkDescriptorSetAllocateInfo dsai{};
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = pool_;
    dsai.descriptorSetCount = 1;
    dsai.pSetLayouts = &set_layout_;
    if (vkAllocateDescriptorSets(dev, &dsai, &set_) != VK_SUCCESS) {
        error_ = "vkAllocateDescriptorSets failed for the presenter";
        return false;
    }

    VkSamplerCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = smooth ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.minFilter = sci.magFilter;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = sci.addressModeU;
    sci.addressModeW = sci.addressModeU;
    sci.maxLod = VK_LOD_CLAMP_NONE;
    if (vkCreateSampler(dev, &sci, nullptr, &sampler_) != VK_SUCCESS) {
        error_ = "vkCreateSampler failed for the presenter";
        return false;
    }

    // Both stages share one range: the vertex shader fits the quad, the fragment shader
    // resolves with it.
    VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                              sizeof(PushConstants)};
    VkPipelineLayoutCreateInfo plci{};
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts = &set_layout_;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &range;
    if (vkCreatePipelineLayout(dev, &plci, nullptr, &layout_) != VK_SUCCESS) {
        error_ = "vkCreatePipelineLayout failed for the presenter";
        return false;
    }

    vs_ = make_module(dev, present_vert, sizeof present_vert);
#ifdef KOFXI_WINDOWS_UI
    fs_ = artwork ? make_module(dev, kofxi_overlay_frag, sizeof(kofxi_overlay_frag)) :
                    make_module(dev, present_frag, sizeof present_frag);
#else
    fs_ = make_module(dev, present_frag, sizeof present_frag);
#endif
    if (!vs_ || !fs_) {
        error_ = "the presentation shaders would not load";
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vs_;
    stages[0].pName = "main";
    stages[1] = stages[0];
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fs_;

    // No vertex buffer: the triangle's corners come from gl_VertexIndex.
    VkPipelineVertexInputStateCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    // The finished frame owns every pixel it covers: no depth test, no blending.
    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    VkPipelineColorBlendAttachmentState blend{};
    blend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (layer) {
        // Capa de texto (fase 10.3): premultiplicada, encima del cuadro.
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstColorBlendFactor = blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.colorBlendOp = blend.alphaBlendOp = VK_BLEND_OP_ADD;
    }
#ifdef KOFXI_WINDOWS_UI
    if (artwork) {
        blend.blendEnable = VK_TRUE;
        blend.srcColorBlendFactor = blend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blend.dstColorBlendFactor = blend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blend.colorBlendOp = blend.alphaBlendOp = VK_BLEND_OP_ADD;
    }
#endif
    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments = &blend;
    const VkDynamicState dynamic[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dy{};
    dy.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dy.dynamicStateCount = 2;
    dy.pDynamicStates = dynamic;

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
    if (vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &gpci, nullptr, &pipeline_) !=
        VK_SUCCESS) {
        error_ = "vkCreateGraphicsPipelines failed for the presenter";
        return false;
    }
    return true;
}

void Presenter::destroy_image() {
    if (!ctx_ || !ctx_->device())
        return;
    VkDevice dev = ctx_->device();
    if (view_)
        vkDestroyImageView(dev, view_, nullptr);
    if (image_)
        vkDestroyImage(dev, image_, nullptr);
    if (memory_)
        vkFreeMemory(dev, memory_, nullptr);
    view_ = VK_NULL_HANDLE;
    image_ = VK_NULL_HANDLE;
    memory_ = VK_NULL_HANDLE;
    width_ = height_ = 0;
    uploaded_ = false;
}

void Presenter::destroy() {
    if (ctx_ && ctx_->device()) {
        VkDevice dev = ctx_->device();
        destroy_image();
        if (pipeline_)
            vkDestroyPipeline(dev, pipeline_, nullptr);
        if (layout_)
            vkDestroyPipelineLayout(dev, layout_, nullptr);
        if (vs_)
            vkDestroyShaderModule(dev, vs_, nullptr);
        if (fs_)
            vkDestroyShaderModule(dev, fs_, nullptr);
        if (sampler_)
            vkDestroySampler(dev, sampler_, nullptr);
        if (pool_)
            vkDestroyDescriptorPool(dev, pool_, nullptr);  // frees set_ with it
        if (set_layout_)
            vkDestroyDescriptorSetLayout(dev, set_layout_, nullptr);
    }
    pipeline_ = VK_NULL_HANDLE;
    layout_ = VK_NULL_HANDLE;
    vs_ = fs_ = VK_NULL_HANDLE;
    sampler_ = VK_NULL_HANDLE;
    pool_ = VK_NULL_HANDLE;
    set_ = VK_NULL_HANDLE;
    set_layout_ = VK_NULL_HANDLE;
    staging_.destroy();
    ctx_ = nullptr;
}

bool Presenter::set_smooth(bool on) {
    smooth = on;
    if (!ctx_)
        return true;
    VkDevice dev = ctx_->device();
    if (sampler_)
        vkDestroySampler(dev, sampler_, nullptr);
    VkSamplerCreateInfo sci{};
    sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sci.magFilter = smooth ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
    sci.minFilter = sci.magFilter;
    sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sci.addressModeV = sci.addressModeU;
    sci.addressModeW = sci.addressModeU;
    sci.maxLod = VK_LOD_CLAMP_NONE;
    if (vkCreateSampler(dev, &sci, nullptr, &sampler_) != VK_SUCCESS) {
        sampler_ = VK_NULL_HANDLE;
        error_ = "vkCreateSampler failed for the presenter";
        return false;
    }
    // The combined image sampler keeps its view: only the filter changed.
    if (set_ != VK_NULL_HANDLE && view_ != VK_NULL_HANDLE) {
        VkDescriptorImageInfo dii{};
        dii.sampler = sampler_;
        dii.imageView = view_;
        dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = set_;
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &dii;
        vkUpdateDescriptorSets(dev, 1, &write, 0, nullptr);
    }
    return true;
}

bool Presenter::ensure_image(std::uint32_t width, std::uint32_t height) {
    if (image_ && width == width_ && height == height_)
        return true;
    destroy_image();
    VkDevice dev = ctx_->device();

    VkImageCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent = {width, height, 1};
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(dev, &ici, nullptr, &image_) != VK_SUCCESS) {
        error_ = "vkCreateImage failed for the presenter";
        return false;
    }
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(dev, image_, &req);
    const std::uint32_t type = find_memory_type(ctx_->physical_device(), req.memoryTypeBits,
                                                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type == UINT32_MAX) {
        error_ = "no device-local memory for the presenter's image";
        return false;
    }
    VkMemoryAllocateInfo mai{};
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = req.size;
    mai.memoryTypeIndex = type;
    if (vkAllocateMemory(dev, &mai, nullptr, &memory_) != VK_SUCCESS) {
        error_ = "vkAllocateMemory failed for the presenter's image";
        return false;
    }
    vkBindImageMemory(dev, image_, memory_, 0);

    VkImageViewCreateInfo vci{};
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = image_;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = VK_FORMAT_R8G8B8A8_UNORM;
    vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    if (vkCreateImageView(dev, &vci, nullptr, &view_) != VK_SUCCESS) {
        error_ = "vkCreateImageView failed for the presenter";
        return false;
    }

    VkDescriptorImageInfo dii{};
    dii.sampler = sampler_;
    dii.imageView = view_;
    dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = set_;
    write.dstBinding = 0;
    write.descriptorCount = 1;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.pImageInfo = &dii;
    vkUpdateDescriptorSets(dev, 1, &write, 0, nullptr);

    width_ = width;
    height_ = height;
    return true;
}

bool Presenter::upload(
    VkCommandBuffer cmd, const std::uint32_t* rgba, std::uint32_t width, std::uint32_t height,
    const std::function<void(std::uint32_t*, std::uint32_t, std::uint32_t)>& decorate) {
    if (!ctx_ || !rgba || width == 0 || height == 0)
        return false;
    const VkDeviceSize bytes = static_cast<VkDeviceSize>(width) * height * 4;
    if (!staging_.ensure(*ctx_, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) {
        error_ = "could not allocate the presenter's staging buffer";
        return false;
    }
    staging_.write(rgba, static_cast<std::size_t>(bytes));
    if (decorate)
        decorate(static_cast<std::uint32_t*>(staging_.mapped()), width, height);

    return upload_buffer(cmd, staging_.handle(), width, height);
}

bool Presenter::upload_buffer(VkCommandBuffer cmd, VkBuffer buffer, std::uint32_t width,
                              std::uint32_t height) {
    if (!ctx_ || !buffer || width == 0 || height == 0 || !ensure_image(width, height))
        return false;
    // The image was either just created (undefined) or read by the fragment shader last frame.
    // Either way it becomes a transfer destination, and the copy waits for that read to finish.
    VkImageMemoryBarrier to_dst{};
    to_dst.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_dst.oldLayout =
        uploaded_ ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
    to_dst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_dst.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_dst.image = image_;
    to_dst.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    to_dst.srcAccessMask = uploaded_ ? VK_ACCESS_SHADER_READ_BIT : 0;
    to_dst.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(
        cmd, uploaded_ ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &to_dst);

    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {width, height, 1};
    vkCmdCopyBufferToImage(cmd, buffer, image_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
                           &copy);

    VkImageMemoryBarrier to_read = to_dst;
    to_read.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    to_read.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    to_read.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_read.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                         0, 0, nullptr, 0, nullptr, 1, &to_read);
    uploaded_ = true;
    return true;
}

struct Presenter::Fit {
    PushConstants push;
    VkRect2D clip;
};

bool Presenter::fit(VkExtent2D target, Fit& out) const {
    if (!uploaded_ || !pipeline_ || target.width == 0 || target.height == 0)
        return false;
    // Fit the guest's aspect ratio inside the window: shrink whichever axis has room to spare.
    const float image_aspect = static_cast<float>(width_) / static_cast<float>(height_);
    const float target_aspect =
        static_cast<float>(target.width) / static_cast<float>(target.height);
    PushConstants push{{1.0f, 1.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {1.0f, 1.0f}, {crt ? 3.0f : sharp_plus ? 1.0f : 0.0f, 0.0f}};
    if (target_aspect > image_aspect)
        push.scale[0] = image_aspect / target_aspect;
    else
        push.scale[1] = target_aspect / image_aspect;
    VkRect2D clip{{0, 0}, target};

#ifdef KOFXI_WINDOWS_UI
    if (artwork) {
        // The 4:3 opening keeps the same height as the game on narrow and ultrawide displays.
        const float game_height = std::min(float(target.height), float(target.width) * 0.75f);
        push.scale[0] = game_height * image_aspect / float(target.width);
        push.scale[1] = game_height / float(target.height);
    }
    // The oversized presentation triangle also covers the clamped edge outside the intended quad.
    // Scissor each layer so the uncovered bars remain black.
    const auto edge = [](unsigned size, float scale) {
        return std::clamp(static_cast<int>(std::round(size * (1.0f - scale) * 0.5f)), 0, int(size / 2));
    };
    const int x = edge(target.width, push.scale[0]), y = edge(target.height, push.scale[1]);
    clip = {{x, y}, {target.width - 2u * unsigned(x), target.height - 2u * unsigned(y)}};
#endif
    // How many source pixels each drawn pixel covers. --scale draws the guest's 640x480 at a
    // multiple of that and the window is usually smaller than the result, so this is normally
    // above 1 and the fragment shader averages rather than picking one sample out of several.
    // Measured against the drawn area rather than the whole window, because letterboxing means
    // they are not the same thing.
    const float drawn_w = static_cast<float>(target.width) * push.scale[0];
    const float drawn_h = static_cast<float>(target.height) * push.scale[1];
    push.texel[0] = 1.0f / static_cast<float>(width_);
    push.texel[1] = 1.0f / static_cast<float>(height_);
    if (drawn_w > 0.0f)
        push.taps[0] = static_cast<float>(width_) / drawn_w;
    if (drawn_h > 0.0f)
        push.taps[1] = static_cast<float>(height_) / drawn_h;
    out.push = push;
    out.clip = clip;
    return true;
}

VkRect2D Presenter::frame_rect(VkExtent2D target) const {
    Fit f{};
    if (!fit(target, f)) return VkRect2D{{0, 0}, {0, 0}};
    return f.clip;
}

bool Presenter::draw(VkCommandBuffer cmd, VkExtent2D target, const VkRect2D* hole) {
    Fit f{};
    if (!fit(target, f))
        return false;
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof f.push, &f.push);
    const int cx0 = f.clip.offset.x, cy0 = f.clip.offset.y;
    const int cx1 = cx0 + static_cast<int>(f.clip.extent.width), cy1 = cy0 + static_cast<int>(f.clip.extent.height);
    int hx0 = cx1, hy0 = cy1, hx1 = cx1, hy1 = cy1;  // sin agujero
    if (hole && hole->extent.width && hole->extent.height) {
        hx0 = std::clamp(hole->offset.x, cx0, cx1);
        hy0 = std::clamp(hole->offset.y, cy0, cy1);
        hx1 = std::clamp(hole->offset.x + static_cast<int>(hole->extent.width), cx0, cx1);
        hy1 = std::clamp(hole->offset.y + static_cast<int>(hole->extent.height), cy0, cy1);
    }
    if (hx1 <= hx0 || hy1 <= hy0) {
        vkCmdSetScissor(cmd, 0, 1, &f.clip);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        return true;
    }
    // La tijera menos el agujero: arriba y abajo a lo ancho, izquierda y derecha a la altura del agujero.
    const auto band = [&](int x0, int y0, int x1, int y1) {
        if (x1 <= x0 || y1 <= y0) return;
        const VkRect2D r{{x0, y0}, {static_cast<std::uint32_t>(x1 - x0), static_cast<std::uint32_t>(y1 - y0)}};
        vkCmdSetScissor(cmd, 0, 1, &r);
        vkCmdDraw(cmd, 3, 1, 0, 0);
    };
    band(cx0, cy0, cx1, hy0);
    band(cx0, hy1, cx1, cy1);
    band(cx0, hy0, hx0, hy1);
    band(hx1, hy0, cx1, hy1);
    return true;
}

VkExtent2D Presenter::layer_extent(VkExtent2D target, std::uint32_t w, std::uint32_t h) {
    if (target.width == 0 || target.height == 0 || w == 0 || h == 0) return {0, 0};
    const float image_aspect = static_cast<float>(w) / static_cast<float>(h);
    const float target_aspect = static_cast<float>(target.width) / static_cast<float>(target.height);
    float sx = 1.0f, sy = 1.0f;
    if (target_aspect > image_aspect) sx = image_aspect / target_aspect;
    else sy = target_aspect / image_aspect;
    auto fit = [](std::uint32_t size, float scale) {
        auto v = static_cast<std::uint32_t>(std::lround(static_cast<float>(size) * scale));
        if ((size - v) & 1u) ++v;  // misma paridad: el cuadro centrado empieza en un pixel entero
        return std::min(std::max(v, 2u), size);
    };
    return {fit(target.width, sx), fit(target.height, sy)};
}

bool Presenter::draw_layer(VkCommandBuffer cmd, VkExtent2D target, const VkRect2D* box) {
    if (!uploaded_ || !pipeline_ || target.width == 0 || target.height == 0)
        return false;
    PushConstants push{{static_cast<float>(width_) / static_cast<float>(target.width),
                        static_cast<float>(height_) / static_cast<float>(target.height)},
                       {0.0f, 0.0f},
                       {1.0f / static_cast<float>(width_), 1.0f / static_cast<float>(height_)},
                       {1.0f, 1.0f},
                       {2.0f, 0.0f}};
    const int x = static_cast<int>(target.width - width_) / 2, y = static_cast<int>(target.height - height_) / 2;
    VkRect2D clip{{std::max(0, x), std::max(0, y)}, {std::min(width_, target.width), std::min(height_, target.height)}};
    if (box) {  // 0.9.28: solo la parte de la capa que tiene algo
        const int x0 = std::max(clip.offset.x, x + box->offset.x), y0 = std::max(clip.offset.y, y + box->offset.y);
        const int x1 = std::min(clip.offset.x + static_cast<int>(clip.extent.width), x + box->offset.x + static_cast<int>(box->extent.width));
        const int y1 = std::min(clip.offset.y + static_cast<int>(clip.extent.height), y + box->offset.y + static_cast<int>(box->extent.height));
        if (x1 <= x0 || y1 <= y0) return true;  // nada que dibujar
        clip = {{x0, y0}, {static_cast<std::uint32_t>(x1 - x0), static_cast<std::uint32_t>(y1 - y0)}};
    }
    vkCmdSetScissor(cmd, 0, 1, &clip);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof push, &push);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    return true;
}

bool Presenter::draw_layer_at(VkCommandBuffer cmd, VkExtent2D target, int x, int y) {
    if (!uploaded_ || !pipeline_ || target.width == 0 || target.height == 0)
        return false;
    // El triangulo grande se recorta con la tijera a la capa; su centro se corre a (x, y) en
    // coordenadas normalizadas (la y de Vulkan crece hacia abajo).
    const float cx = static_cast<float>(x) + static_cast<float>(width_) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height_) * 0.5f;
    PushConstants push{{static_cast<float>(width_) / static_cast<float>(target.width),
                        static_cast<float>(height_) / static_cast<float>(target.height)},
                       {(cx - static_cast<float>(target.width) * 0.5f) / (static_cast<float>(target.width) * 0.5f),
                        (cy - static_cast<float>(target.height) * 0.5f) / (static_cast<float>(target.height) * 0.5f)},
                       {1.0f / static_cast<float>(width_), 1.0f / static_cast<float>(height_)},
                       {1.0f, 1.0f},
                       {2.0f, 0.0f}};
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(target.width), x + static_cast<int>(width_));
    const int y1 = std::min(static_cast<int>(target.height), y + static_cast<int>(height_));
    if (x1 <= x0 || y1 <= y0) return false;
    const VkRect2D clip{{x0, y0}, {static_cast<std::uint32_t>(x1 - x0), static_cast<std::uint32_t>(y1 - y0)}};
    vkCmdSetScissor(cmd, 0, 1, &clip);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout_, 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof push, &push);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    return true;
}

}  // namespace dream::render::vk
