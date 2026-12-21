// Putting the guest's framebuffer on screen (WP2.3 step 6).
//
// The window shows what the video hardware would be scanning out, which is the buffer FB_R_SOF1
// points at, decoded from video memory. Deliberately not "whatever the renderer drew last": a
// title that writes pixels into the framebuffer directly, for a video sequence or a 2D overlay, is
// then shown correctly without the renderer knowing anything about it, and double buffering works
// because the guest nominates the buffer rather than the renderer guessing.
//
// One texture, one fullscreen triangle. The image keeps the guest's aspect ratio inside whatever
// the window happens to be, so a resized window letterboxes instead of stretching.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "dream/render/vk/context.h"
#include "dream/render/vk/resources.h"

#include <vulkan/vulkan.h>

namespace dream::render::vk {

class Presenter {
public:
    Presenter() = default;
    ~Presenter();
    Presenter(const Presenter&) = delete;
    Presenter& operator=(const Presenter&) = delete;

    // `render_pass` is the window's, since that is where the triangle is drawn.
    bool create(Context& ctx, VkRenderPass render_pass);
    void destroy();

    // Uploads one decoded framebuffer. `rgba` is width * height pixels, row 0 at the top. Call
    // outside the render pass: it records a copy. A changed size reallocates the image.
    //
    // `decorate`, when given, is called with the frame already copied into the staging buffer and
    // before it is handed to the GPU, so an overlay can be composited in place. Doing it here
    // rather than in the caller saves copying the whole frame a second time to change a corner of
    // it, and leaves the caller's own buffer untouched: what it hands in is still the guest's
    // picture, which is what a screenshot wants.
    bool upload(VkCommandBuffer cmd, const std::uint32_t* rgba, std::uint32_t width,
                std::uint32_t height,
                const std::function<void(std::uint32_t* pixels, std::uint32_t width,
                                         std::uint32_t height)>& decorate = {});
    // Use an already filled GPU transfer-source buffer when no CPU-drawn controls are visible.
    bool upload_buffer(VkCommandBuffer cmd, VkBuffer buffer, std::uint32_t width,
                       std::uint32_t height);
    // Draws the uploaded image, fitted to `target`. Call inside the window's render pass. False
    // when nothing has been uploaded yet, which leaves the cleared background showing.
    // 0.9.28: `hole` (en pixeles de `target`) queda sin dibujar: el overlay no se pinta detras del cuadro del
    // juego, que lo tapa entero (es opaco). Mismo resultado con menos pixeles para la GPU.
    bool draw(VkCommandBuffer cmd, VkExtent2D target, const VkRect2D* hole = nullptr);
    // 0.9.28: lo que draw() cubre en `target` (su tijera). Vacio si todavia no hay imagen.
    VkRect2D frame_rect(VkExtent2D target) const;

    // The sampler's own filter, which now only decides how a *magnified* image is stretched: the
    // guest's pixels shown as pixels, or blurred between them. Minification no longer goes through
    // it at all -- draw() measures how many source pixels each drawn pixel covers and the fragment
    // shader averages them, so --scale finally produces the anti-aliasing it was already paying
    // for.
    bool smooth = false;
    // SHARP+ (KOF XI, fase 10.3): whole-number magnification with only the remainder smoothed. Needs
    // the linear sampler, so set_smooth(true) goes with it.
    bool sharp_plus = false;
    // CRT (KOF XI 0.9.15): scanlines and an aperture-grille mask, as in the KOF XI PS2 port. Linear sampler too.
    bool crt = false;
    // Capa de texto nitido (KOF XI, fase 10.3). Select before create(): the image is premultiplied
    // RGBA blended over the frame, drawn pixel for pixel with draw_layer().
    bool layer = false;
    // Size of the layer for a frame of w x h shown in `target`: the drawn area, with the same parity
    // as the window on each axis so the centred quad starts on a whole pixel.
    static VkExtent2D layer_extent(VkExtent2D target, std::uint32_t w, std::uint32_t h);
    // Draws the uploaded layer centred in `target` at exactly its own size.
    // 0.9.28: `box` (en pixeles de la capa) limita el dibujo a la parte con algo: afuera la capa es
    // transparente y no cambia nada. Con solo el contador de FPS es una esquina, no todo el cuadro.
    bool draw_layer(VkCommandBuffer cmd, VkExtent2D target, const VkRect2D* box = nullptr);
    // 9.9.3: igual, pero con la esquina superior izquierda de la capa en (x, y) de `target` en vez de
    // centrada (paneles laterales a cada lado del cuadro).
    bool draw_layer_at(VkCommandBuffer cmd, VkExtent2D target, int x, int y);
#ifdef KOFXI_WINDOWS_UI
    // Select before create(). Artwork is a separate premultiplied layer over the final frame.
    bool artwork = false;
#endif
    // Changes the magnification filter while the presenter is live: the sampler is rebuilt and the
    // descriptor points at it, so a settings screen can switch it without recreating the window.
    bool set_smooth(bool on);

    const std::string& error() const noexcept { return error_; }

private:
    // 0.9.28: las constantes y la tijera de draw(), para draw() y frame_rect() (los dos iguales).
    struct Fit;
    bool fit(VkExtent2D target, Fit& out) const;
    bool ensure_image(std::uint32_t width, std::uint32_t height);
    void destroy_image();

    Context* ctx_ = nullptr;
    VkRenderPass render_pass_ = VK_NULL_HANDLE;
    VkShaderModule vs_ = VK_NULL_HANDLE, fs_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout set_layout_ = VK_NULL_HANDLE;
    VkDescriptorPool pool_ = VK_NULL_HANDLE;
    VkDescriptorSet set_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
    VkSampler sampler_ = VK_NULL_HANDLE;
    VkImage image_ = VK_NULL_HANDLE;
    VkDeviceMemory memory_ = VK_NULL_HANDLE;
    VkImageView view_ = VK_NULL_HANDLE;
    HostBuffer staging_;
    std::uint32_t width_ = 0, height_ = 0;
    bool uploaded_ = false;
    std::string error_;
};

}  // namespace dream::render::vk
