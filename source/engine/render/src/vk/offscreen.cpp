// See offscreen.h.
#include "dream/render/vk/offscreen.h"

#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <atomic>

namespace dream::render::vk {
namespace {
struct FrameDigestLog {
    FILE* file = nullptr;
    FrameDigestLog() {
        if (const char* path = std::getenv("DREAM_RENDER_DIGEST")) {
            file = std::fopen(path, "wb");
            if (!file) std::fprintf(stderr, "render digest: cannot open output\n");
        }
    }
    ~FrameDigestLog() { if (file) std::fclose(file); }
};
void record_frame_digest(const std::uint32_t* pixels, std::uint64_t frame,
                         std::uint32_t width, std::uint32_t height) {
    static FrameDigestLog log;
    if (!log.file) return;
    // Readback mappings may be uncached/write-combined. Copy sequentially to
    // ordinary host RAM before the dependent hash loop, rather than making one
    // slow mapped read per pixel. Diagnostic output remains identical.
    static std::vector<std::uint32_t> host_pixels;
    host_pixels.resize(static_cast<std::size_t>(width) * height);
    std::memcpy(host_pixels.data(), pixels, host_pixels.size() * sizeof(std::uint32_t));
    std::uint64_t hash = 14695981039346656037ull;
    for (const auto pixel : host_pixels) {
        hash ^= pixel;
        hash *= 1099511628211ull;
    }
    std::fprintf(log.file, "%llu,%u,%u,%016llx\n",
                 static_cast<unsigned long long>(frame), width, height,
                 static_cast<unsigned long long>(hash));
}
} // namespace

Offscreen::~Offscreen() {
    destroy();
}

bool Offscreen::create(Context& ctx, std::uint32_t width, std::uint32_t height) {
    destroy();
    ctx_ = &ctx;
    extent_ = {width, height};
    if (width == 0 || height == 0) {
        error_ = "an offscreen target needs a non-empty size";
        return false;
    }

    // TRANSFER_SRC as well as COLOR_ATTACHMENT: the frame is copied back to the host after it is
    // drawn, and on some drivers an image without that usage cannot be a copy source at all.
    if (!colour_.create(ctx, VK_FORMAT_R8G8B8A8_UNORM, extent_,
                        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                        VK_IMAGE_ASPECT_COLOR_BIT)) {
        error_ = "could not create the offscreen colour attachment";
        return false;
    }
    const VkFormat depth_format = pick_depth_format(ctx.physical_device());
    if (!depth_.create(ctx, depth_format, extent_,
                       VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                       VK_IMAGE_ASPECT_DEPTH_BIT)) {
        error_ = "could not create the offscreen depth attachment";
        return false;
    }

    VkAttachmentDescription attachments[2]{};
    attachments[0].format = VK_FORMAT_R8G8B8A8_UNORM;
    attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    attachments[1].format = depth_format;
    attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    // The depth is copied for peeling, so it must survive the pass.
    attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    const VkAttachmentReference colour_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    const VkAttachmentReference depth_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colour_ref;
    subpass.pDepthStencilAttachment = &depth_ref;
    // The copy that follows the render pass reads the colour attachment, so the transfer stage has
    // to wait for the writes the subpass made.
    VkSubpassDependency after{};
    after.srcSubpass = 0;
    after.dstSubpass = VK_SUBPASS_EXTERNAL;
    after.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    after.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    after.dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
    after.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;

    VkRenderPassCreateInfo rpci{};
    rpci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rpci.attachmentCount = 2;
    rpci.pAttachments = attachments;
    rpci.subpassCount = 1;
    rpci.pSubpasses = &subpass;
    rpci.dependencyCount = 1;
    rpci.pDependencies = &after;
    if (vkCreateRenderPass(ctx.device(), &rpci, nullptr, &render_pass_) != VK_SUCCESS) {
        error_ = "vkCreateRenderPass failed for the offscreen target";
        return false;
    }

    const VkImageView views[2] = {colour_.view(), depth_.view()};
    VkFramebufferCreateInfo fbci{};
    fbci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    fbci.renderPass = render_pass_;
    fbci.attachmentCount = 2;
    fbci.pAttachments = views;
    fbci.width = width;
    fbci.height = height;
    fbci.layers = 1;
    if (vkCreateFramebuffer(ctx.device(), &fbci, nullptr, &framebuffer_) != VK_SUCCESS) {
        error_ = "vkCreateFramebuffer failed for the offscreen target";
        return false;
    }

    VkCommandPoolCreateInfo cpci{};
    cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpci.queueFamilyIndex = ctx.queue_family();
    cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    if (vkCreateCommandPool(ctx.device(), &cpci, nullptr, &pool_) != VK_SUCCESS) {
        error_ = "vkCreateCommandPool failed for the offscreen target";
        return false;
    }
    VkCommandBufferAllocateInfo cbai{};
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = pool_;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(ctx.device(), &cbai, &cmd_) != VK_SUCCESS) {
        error_ = "vkAllocateCommandBuffers failed for the offscreen target";
        return false;
    }
    VkFenceCreateInfo fci{};
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (vkCreateFence(ctx.device(), &fci, nullptr, &fence_) != VK_SUCCESS) {
        error_ = "vkCreateFence failed for the offscreen target";
        return false;
    }
    if (!readback_.ensure(ctx, static_cast<VkDeviceSize>(width) * height * 4,
                          VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) {
        error_ = "could not allocate the readback buffer";
        return false;
    }
    // Depth-peeling support. The sampled copies must match the depth attachment's format so the
    // depth aspect can be copied into them.
    if (!opaque_depth_.create(ctx, depth_format, extent_,
                              VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                              VK_IMAGE_ASPECT_DEPTH_BIT) ||
        !peeled_depth_[0].create(ctx, depth_format, extent_,
                                 VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                                 VK_IMAGE_ASPECT_DEPTH_BIT) ||
        !peeled_depth_[1].create(ctx, depth_format, extent_,
                                 VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                                 VK_IMAGE_ASPECT_DEPTH_BIT)) {
        error_ = "could not create the depth-peeling images";
        return false;
    }
    VkAttachmentDescription peel_attachments[2]{};
    peel_attachments[0] = attachments[0];
    peel_attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;  // keep the opaque colour
    peel_attachments[0].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    peel_attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    peel_attachments[1] = attachments[1];
    peel_attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;  // far plane, one layer per pass
    peel_attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    peel_attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkRenderPassCreateInfo peel_info{};
    peel_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    peel_info.attachmentCount = 2;
    peel_info.pAttachments = peel_attachments;
    peel_info.subpassCount = 1;
    peel_info.pSubpasses = &subpass;
    peel_info.dependencyCount = 1;
    peel_info.pDependencies = &after;
    if (vkCreateRenderPass(ctx.device(), &peel_info, nullptr, &peel_depth_pass_) != VK_SUCCESS) {
        error_ = "vkCreateRenderPass failed for the peeling target";
        return false;
    }
    VkAttachmentDescription colour_attachments[2]{};
    colour_attachments[0] = peel_attachments[0];
    colour_attachments[1] = peel_attachments[1];
    colour_attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;  // keep the depth pre-pass result
    colour_attachments[1].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkRenderPassCreateInfo colour_info{};
    colour_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    colour_info.attachmentCount = 2;
    colour_info.pAttachments = colour_attachments;
    colour_info.subpassCount = 1;
    colour_info.pSubpasses = &subpass;
    colour_info.dependencyCount = 1;
    colour_info.pDependencies = &after;
    if (vkCreateRenderPass(ctx.device(), &colour_info, nullptr, &peel_colour_pass_) !=
        VK_SUCCESS) {
        error_ = "vkCreateRenderPass failed for the peeling colour pass";
        return false;
    }
    VkFramebufferCreateInfo peel_fb{};
    peel_fb.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    peel_fb.renderPass = peel_depth_pass_;
    peel_fb.attachmentCount = 2;
    peel_fb.pAttachments = views;
    peel_fb.width = width;
    peel_fb.height = height;
    peel_fb.layers = 1;
    if (vkCreateFramebuffer(ctx.device(), &peel_fb, nullptr, &peel_framebuffer_) != VK_SUCCESS) {
        error_ = "vkCreateFramebuffer failed for the peeling target";
        return false;
    }
    return true;
}

void Offscreen::destroy() {
    finish();
    if (ctx_ && ctx_->device()) {
        VkDevice dev = ctx_->device();
        if (fence_)
            vkDestroyFence(dev, fence_, nullptr);
        if (pool_)
            vkDestroyCommandPool(dev, pool_, nullptr);  // frees cmd_ with it
        if (framebuffer_)
            vkDestroyFramebuffer(dev, framebuffer_, nullptr);
        if (peel_framebuffer_)
            vkDestroyFramebuffer(dev, peel_framebuffer_, nullptr);
        if (render_pass_)
            vkDestroyRenderPass(dev, render_pass_, nullptr);
        if (peel_depth_pass_)
            vkDestroyRenderPass(dev, peel_depth_pass_, nullptr);
        if (peel_colour_pass_)
            vkDestroyRenderPass(dev, peel_colour_pass_, nullptr);
    }
    fence_ = VK_NULL_HANDLE;
    pool_ = VK_NULL_HANDLE;
    cmd_ = VK_NULL_HANDLE;
    framebuffer_ = VK_NULL_HANDLE;
    peel_framebuffer_ = VK_NULL_HANDLE;
    render_pass_ = VK_NULL_HANDLE;
    peel_depth_pass_ = VK_NULL_HANDLE;
    peel_colour_pass_ = VK_NULL_HANDLE;
    readback_.destroy();
    colour_.destroy();
    depth_.destroy();
    opaque_depth_.destroy();
    peeled_depth_[0].destroy();
    peeled_depth_[1].destroy();
    have_pixels_ = false;
    ctx_ = nullptr;
}

namespace {
std::atomic<bool> g_gpu_stalled{false};
}
bool gpu_stalled() noexcept { return g_gpu_stalled.load(std::memory_order_relaxed); }

bool Offscreen::finish() const noexcept {
    if (!pending_ || !ctx_)
        return true;
    pending_ = false;
    // One second is far longer than any frame takes; waiting for ever would turn a lost device
    // into a hung launcher with nothing on screen to say so.
    const auto wait_started = std::chrono::steady_clock::now();
    const VkResult wait_result =
        vkWaitForFences(ctx_->device(), 1, &fence_, VK_TRUE, 1'000'000'000ull);
    wait_ms += std::chrono::duration<double, std::milli>(
                   std::chrono::steady_clock::now() - wait_started)
                   .count();
    if (wait_result != VK_SUCCESS) {
        error_ = "the GPU did not finish the frame within a second";
        g_gpu_stalled.store(true, std::memory_order_relaxed);
        return false;
    }
    record_frame_digest(static_cast<const std::uint32_t*>(readback_.mapped()), frames, extent_.width,
                        extent_.height);
    return true;
}

bool Offscreen::render(Renderer& renderer, const Frame& frame, const FrameGeometry& geometry) {
    if (!ctx_ || !cmd_)
        return false;
    // El render anterior tiene que haber terminado antes de reutilizar el comando y de que prepare()
    // escriba texturas y geometria que la GPU podria estar leyendo.
    if (!finish())
        return false;
    vkResetCommandBuffer(cmd_, 0);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(cmd_, &bi) != VK_SUCCESS) {
        error_ = "vkBeginCommandBuffer failed";
        return false;
    }

    const auto prepare_started = std::chrono::steady_clock::now();
    renderer.prepare(cmd_, frame);  // texture uploads happen outside the render pass
    prepare_ms += std::chrono::duration<double, std::milli>(
                      std::chrono::steady_clock::now() - prepare_started)
                      .count();

    VkClearValue clears[2]{};
    clears[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
    clears[1].depthStencil = {0.0f, 0};  // the hardware's depth grows towards the viewer
    VkRenderPassBeginInfo rpbi{};
    rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpbi.renderPass = render_pass_;
    rpbi.framebuffer = framebuffer_;
    rpbi.renderArea.extent = extent_;
    rpbi.clearValueCount = 2;
    rpbi.pClearValues = clears;
    vkCmdBeginRenderPass(cmd_, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
    const VkViewport viewport{
        0.0f, 0.0f, static_cast<float>(extent_.width), static_cast<float>(extent_.height),
        0.0f, 1.0f};
    const VkRect2D scissor{{0, 0}, extent_};
    vkCmdSetViewport(cmd_, 0, 1, &viewport);
    vkCmdSetScissor(cmd_, 0, 1, &scissor);
    const int peel_requested = [] {
        const char* value = std::getenv("KOFXI_TRANSLUCENT_PEEL");
        return value ? std::atoi(value) : 0;
    }();
    // -1 is a diagnostic: draw only the solid lists, to tell whether a missing sprite belongs to
    // them or is being covered by a translucent layer.
    const bool opaque_only = peel_requested < 0;
    const int peel_layers = std::clamp(peel_requested, 0, 16);
    if (opaque_only) {
        renderer.draw_part(cmd_, frame, geometry, extent_, Renderer::DrawMode::OpaqueOnly, 0);
    } else if (peel_layers > 0) {
        renderer.set_peel_render_passes(peel_depth_pass_, peel_colour_pass_);
        renderer.draw_part(cmd_, frame, geometry, extent_, Renderer::DrawMode::OpaqueOnly, 0);
    } else {
        renderer.draw(cmd_, frame, geometry, extent_);
    }
    vkCmdEndRenderPass(cmd_);

    if (peel_layers > 0) {
        // Depth peeling, farthest layer first so the normal source-alpha blend stays back to
        // front. Each pass writes the layer it drew into the shared depth attachment; that copy is
        // the bound the next pass discards against.
        const auto image_barrier = [&](VkImage image, VkImageAspectFlags aspect,
                                       VkImageLayout from, VkImageLayout to,
                                       VkAccessFlags src_access, VkAccessFlags dst_access,
                                       VkPipelineStageFlags src_stage,
                                       VkPipelineStageFlags dst_stage) {
            VkImageMemoryBarrier barrier{};
            barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            barrier.oldLayout = from;
            barrier.newLayout = to;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image;
            barrier.subresourceRange = {aspect, 0, 1, 0, 1};
            barrier.srcAccessMask = src_access;
            barrier.dstAccessMask = dst_access;
            vkCmdPipelineBarrier(cmd_, src_stage, dst_stage, 0, 0, nullptr, 0, nullptr, 1,
                                 &barrier);
        };
        const auto copy_depth = [&](AttachmentImage& destination) {
            image_barrier(depth_.image(), VK_IMAGE_ASPECT_DEPTH_BIT,
                          VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                          VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                          VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                          VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            image_barrier(destination.image(), VK_IMAGE_ASPECT_DEPTH_BIT,
                          VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                          VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                          VK_PIPELINE_STAGE_TRANSFER_BIT);
            VkImageCopy region{};
            region.srcSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1};
            region.dstSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1};
            region.extent = {extent_.width, extent_.height, 1};
            vkCmdCopyImage(cmd_, depth_.image(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           destination.image(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
            image_barrier(destination.image(), VK_IMAGE_ASPECT_DEPTH_BIT,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                          VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                          VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
            image_barrier(depth_.image(), VK_IMAGE_ASPECT_DEPTH_BIT,
                          VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                          VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                          VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                          VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT);
        };
        image_barrier(colour_.image(), VK_IMAGE_ASPECT_COLOR_BIT,
                      VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_READ_BIT,
                      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
        copy_depth(opaque_depth_);
        for (int layer = 1; layer <= peel_layers; ++layer) {
            renderer.set_peel_depth_views(
                opaque_depth_.view(),
                layer > 1 ? peeled_depth_[(layer - 2) % 2].view() : VK_NULL_HANDLE);
            VkClearValue peel_clears[2]{};
            peel_clears[1].depthStencil = {1.0f, 0};
            // First the layer's depth (colour writes off), then that exact layer's colour. One pass
            // cannot do both: fragments of several layers would blend before depth settles.
            VkRenderPassBeginInfo depth_begin{};
            depth_begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            depth_begin.renderPass = peel_depth_pass_;
            depth_begin.framebuffer = peel_framebuffer_;
            depth_begin.renderArea.extent = extent_;
            depth_begin.clearValueCount = 2;
            depth_begin.pClearValues = peel_clears;
            vkCmdBeginRenderPass(cmd_, &depth_begin, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdSetViewport(cmd_, 0, 1, &viewport);
            vkCmdSetScissor(cmd_, 0, 1, &scissor);
            renderer.draw_part(cmd_, frame, geometry, extent_,
                               Renderer::DrawMode::TranslucentDepth, layer);
            vkCmdEndRenderPass(cmd_);

            VkRenderPassBeginInfo colour_begin{};
            colour_begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            colour_begin.renderPass = peel_colour_pass_;
            colour_begin.framebuffer = peel_framebuffer_;
            colour_begin.renderArea.extent = extent_;
            colour_begin.clearValueCount = 2;
            colour_begin.pClearValues = peel_clears;
            vkCmdBeginRenderPass(cmd_, &colour_begin, VK_SUBPASS_CONTENTS_INLINE);
            vkCmdSetViewport(cmd_, 0, 1, &viewport);
            vkCmdSetScissor(cmd_, 0, 1, &scissor);
            renderer.draw_part(cmd_, frame, geometry, extent_,
                               Renderer::DrawMode::TranslucentLayer, layer);
            vkCmdEndRenderPass(cmd_);
            copy_depth(peeled_depth_[(layer - 1) % 2]);
        }
        image_barrier(colour_.image(), VK_IMAGE_ASPECT_COLOR_BIT,
                      VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                      VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                      VK_PIPELINE_STAGE_TRANSFER_BIT);
    }

    // The render pass left the colour image as a transfer source, so the copy needs no barrier of
    // its own; the subpass dependency above orders it.
    // The presenter may still be reading the previous frame from this buffer on the same
    // graphics queue. Order that transfer read before overwriting it with the next frame.
    vkCmdPipelineBarrier(cmd_, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         0, 0, nullptr, 0, nullptr, 0, nullptr);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {extent_.width, extent_.height, 1};
    vkCmdCopyImageToBuffer(cmd_, colour_.image(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           readback_.handle(), 1, &copy);
    VkBufferMemoryBarrier to_host{};
    to_host.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    to_host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_host.dstAccessMask = VK_ACCESS_HOST_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT;
    to_host.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_host.buffer = readback_.handle();
    to_host.offset = 0;
    to_host.size = VK_WHOLE_SIZE;
    vkCmdPipelineBarrier(cmd_, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_HOST_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                         0, nullptr, 1, &to_host, 0, nullptr);
    if (vkEndCommandBuffer(cmd_) != VK_SUCCESS) {
        error_ = "vkEndCommandBuffer failed";
        return false;
    }

    vkResetFences(ctx_->device(), 1, &fence_);
    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd_;
    if (vkQueueSubmit(ctx_->queue(), 1, &si, fence_) != VK_SUCCESS) {
        error_ = "vkQueueSubmit failed";
        return false;
    }
    pending_ = true;
    have_pixels_ = true;
    ++frames;
    return true;
}

const std::uint32_t* Offscreen::pixels() const noexcept {
    if (!have_pixels_)
        return nullptr;
    finish();  // la CPU va a leer (o dibujar encima de) los pixeles: esperar a la GPU
    return static_cast<const std::uint32_t*>(readback_.mapped());
}

}  // namespace dream::render::vk
