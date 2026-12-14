// Rendering a frame at the guest's own resolution (WP2.3 step 6).
//
// The renderer draws into an image of its own rather than straight into the window. Two reasons,
// and both matter more than the extra copy costs:
//
//   * The guest expects the frame to end up in video memory, at the address FB_W_SOF1 names. A
//     title that renders geometry and then writes pixels over it, or samples what it just drew as
//     a texture, only works when the rendered frame is really there. That needs the pixels back on
//     the host, which needs somewhere to read them from.
//   * Render size and window size stop being the same number. Drawing at two or four times the
//     guest's resolution is then a change to one argument rather than a change to the design.
//
// The readback is synchronous: record, submit, wait. A frame is a megabyte or so and the guest is
// blocked on the render anyway, which is exactly what the hardware makes it do.
#pragma once

#include <cstdint>
#include <string>

#include "dream/render/vk/context.h"
#include "dream/render/vk/renderer.h"
#include "dream/render/vk/resources.h"

#include <vulkan/vulkan.h>

namespace dream::render::vk {

// 0.9.14 (issue #5): la GPU no termino un cuadro en un segundo. Con el driver asi, cualquier espera sin tope
// (vkDeviceWaitIdle al cerrar) puede no volver nunca y dejar el proceso colgado en segundo plano.
bool gpu_stalled() noexcept;

class Offscreen {
public:
    Offscreen() = default;
    ~Offscreen();
    Offscreen(const Offscreen&) = delete;
    Offscreen& operator=(const Offscreen&) = delete;

    // Colour and depth attachments at `width` by `height`, a render pass that leaves the colour
    // image ready to copy, and the command buffer and fence used to submit one frame.
    bool create(Context& ctx, std::uint32_t width, std::uint32_t height);
    void destroy();

    // The render pass the renderer's pipelines are built against. Valid after create().
    VkRenderPass render_pass() const noexcept { return render_pass_; }
    VkExtent2D extent() const noexcept { return extent_; }
    std::uint32_t width() const noexcept { return extent_.width; }
    std::uint32_t height() const noexcept { return extent_.height; }

    // Draws one decoded frame. Fase 9.6: ya no espera a que la GPU termine; la espera se hace en
    // pixels() (cuando la CPU necesita los pixeles) o al empezar el siguiente render (antes de tocar
    // buffers que la GPU podria estar usando). Asi la GPU dibuja mientras la CPU sigue emulando.
    // pixel_buffer() se usa en la misma cola de la GPU, ordenada por la barrera final del render.
    bool render(Renderer& renderer, const Frame& frame, const FrameGeometry& geometry);

    // The last rendered frame as RGBA8888, width() * height() pixels, row 0 at the top. Null
    // before the first successful render().
    const std::uint32_t* pixels() const noexcept;
    VkBuffer pixel_buffer() const noexcept {
        return have_pixels_ ? readback_.handle() : VK_NULL_HANDLE;
    }

    const std::string& error() const noexcept { return error_; }
    std::uint64_t frames = 0;
    mutable double prepare_ms = 0.0, wait_ms = 0.0;  // cumulative time spent preparing and waiting
    // Espera el render pendiente (si hay). Devuelve false si la GPU no termino en un segundo.
    bool finish() const noexcept;

private:
    Context* ctx_ = nullptr;
    VkExtent2D extent_{};
    AttachmentImage colour_, depth_;
    // Depth-peeling copies: the opaque depth bounds the layers, and the two previous/next images
    // ping-pong the last peeled layer without sampling the depth attachment being written.
    AttachmentImage opaque_depth_, peeled_depth_[2];
    VkRenderPass render_pass_ = VK_NULL_HANDLE;
    VkFramebuffer framebuffer_ = VK_NULL_HANDLE;
    VkRenderPass peel_depth_pass_ = VK_NULL_HANDLE;
    VkRenderPass peel_colour_pass_ = VK_NULL_HANDLE;
    VkFramebuffer peel_framebuffer_ = VK_NULL_HANDLE;
    VkCommandPool pool_ = VK_NULL_HANDLE;
    VkCommandBuffer cmd_ = VK_NULL_HANDLE;
    VkFence fence_ = VK_NULL_HANDLE;
    HostBuffer readback_;
    bool have_pixels_ = false;
    mutable bool pending_ = false;
    mutable std::string error_;
};

}  // namespace dream::render::vk
