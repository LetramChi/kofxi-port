// See window.h.
#include "dream/render/vk/window.h"

#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

namespace dream::render::vk {

namespace {
constexpr std::uint32_t kFramesInFlight = 2;

// The keyboard layout, in Control order. Scancodes rather than key codes, so the physical key is
// the same wherever the layout puts the letter on it.
#ifdef KOFXI_WINDOWS_UI
constexpr auto kBindingsKey = SDL_SCANCODE_F1;  // 9.13: F1 abre el menu, como en el port PS2 (F2 tambien)
constexpr auto kBindingsButton = SDL_GAMEPAD_BUTTON_INVALID;
#else
constexpr auto kBindingsKey = SDL_SCANCODE_F1;
constexpr auto kBindingsButton = SDL_GAMEPAD_BUTTON_BACK;
#endif
constexpr SDL_Scancode kScancodes[static_cast<unsigned>(Control::Count)] = {
    SDL_SCANCODE_UP,     SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
    SDL_SCANCODE_Z,      SDL_SCANCODE_X,    SDL_SCANCODE_A,    SDL_SCANCODE_S,
    SDL_SCANCODE_RETURN, SDL_SCANCODE_Q,    SDL_SCANCODE_W,
    // 9.13: las teclas F como en el port PS2. La captura pasa a Impr Pant; FPS + STATS, PLAYERS y el overlay
    // quedan en el menu (F10, F7 y F8 son ahora pausa, cajas y volver al punto). F2 ya no abre el menu (F1).
    SDL_SCANCODE_PRINTSCREEN,
    SDL_SCANCODE_F11,    SDL_SCANCODE_UNKNOWN, kBindingsKey,   SDL_SCANCODE_ESCAPE,
    SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_F9,
#ifdef KOFXI_WINDOWS_UI
    SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN,
#endif
    SDL_SCANCODE_UNKNOWN,
    SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_F5, SDL_SCANCODE_F6,
    SDL_SCANCODE_F7, SDL_SCANCODE_F8, SDL_SCANCODE_F10, SDL_SCANCODE_F12,
    SDL_SCANCODE_TAB,  // 0.9.20: chat en red
};

// The same controls on a pad, so somebody rebinding a pad does not have to reach for the keyboard
// to do it. Fixed like the keys above and for the same reason: these are the way out of a layout
// that no longer works. Back (select) opens the screen, south confirms, east goes back -- SDL's
// positional names, so the physical button is the same whatever the face labels say. INVALID means
// the control is keyboard-only: a screenshot is not something to hit by accident mid-race.
constexpr SDL_GamepadButton kNavButtons[static_cast<unsigned>(Control::Count)] = {
    SDL_GAMEPAD_BUTTON_DPAD_UP,    SDL_GAMEPAD_BUTTON_DPAD_DOWN, SDL_GAMEPAD_BUTTON_DPAD_LEFT,
    SDL_GAMEPAD_BUTTON_DPAD_RIGHT, SDL_GAMEPAD_BUTTON_SOUTH,     SDL_GAMEPAD_BUTTON_EAST,
    SDL_GAMEPAD_BUTTON_INVALID,    SDL_GAMEPAD_BUTTON_INVALID,   SDL_GAMEPAD_BUTTON_START,
    SDL_GAMEPAD_BUTTON_INVALID,    SDL_GAMEPAD_BUTTON_INVALID,   SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_INVALID,    SDL_GAMEPAD_BUTTON_INVALID,   kBindingsButton,
    SDL_GAMEPAD_BUTTON_EAST,       SDL_GAMEPAD_BUTTON_INVALID,   SDL_GAMEPAD_BUTTON_INVALID,
#ifdef KOFXI_WINDOWS_UI
    SDL_GAMEPAD_BUTTON_INVALID,    SDL_GAMEPAD_BUTTON_INVALID,
#endif
    SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID, SDL_GAMEPAD_BUTTON_INVALID,
    SDL_GAMEPAD_BUTTON_INVALID,
};
}  // namespace

Window::~Window() {
    destroy();
}

bool Window::create(const char* title, int width, int height, bool want_validation) {
    // Gamepads are optional: a machine with none, or an SDL built without the subsystem, still
    // gets a window and a keyboard. Failing the whole launch over a missing joystick driver would
    // be a poor trade.
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        SDL_ClearError();
#ifdef _WIN32
    // 9.13: la ventana usa el icono del programa (recurso 1 de version.rc), como en el port PS2.
    SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON, "1");
    SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL, "1");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        error_ = std::string("SDL_Init: ") + SDL_GetError();
        return false;
    }
    SDL_WindowFlags flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE;
#ifdef KOFXI_WINDOWS_UI
    // 9.13: oculta hasta el primer cuadro (show()): sin el rectangulo blanco de Windows al abrir.
    flags |= SDL_WINDOW_HIDDEN;
    hidden_ = true;
#endif
#ifdef KOFXI_WINDOWS_UI
    if (initial_fullscreen_) flags |= SDL_WINDOW_FULLSCREEN;
#endif
    window_ = SDL_CreateWindow(title, width, height, flags);
    if (!window_) {
        error_ = std::string("SDL_CreateWindow: ") + SDL_GetError();
        return false;
    }
#ifdef KOFXI_WINDOWS_UI
    // 9.13: como en el port PS2, la ventana mide tres cuartos del alto de la pantalla (en multiplos de 8),
    // con la forma pedida (16:9 o 4:3) y nunca mas del 95% del ancho. Se calcula en pixeles reales y se
    // pasa a las coordenadas de la ventana, que con la escala de Windows (125%, 150%) no son pixeles.
    // Tambien al arrancar en pantalla completa: es el tamano que toma la ventana al salir con F11.
    if (width > 0 && height > 0) {
        const SDL_DisplayID display = SDL_GetDisplayForWindow(window_) ? SDL_GetDisplayForWindow(window_) : SDL_GetPrimaryDisplay();
        const SDL_DisplayMode* mode = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
        if (mode && mode->w > 0 && mode->h > 0) {
            const float density = mode->pixel_density > 0 ? mode->pixel_density : 1.0f;
            const int dw = static_cast<int>(std::lround(mode->w * density)), dh = static_cast<int>(std::lround(mode->h * density));
            const double ratio = static_cast<double>(width) / static_cast<double>(height);
            int ph = std::max(480, dh * 3 / 4 / 8 * 8);
            int pw = static_cast<int>(std::lround(ph * ratio));
            if (pw > dw * 95 / 100) {
                pw = dw * 95 / 100;
                ph = static_cast<int>(std::lround(pw / ratio));
            }
            const float per = SDL_GetWindowPixelDensity(window_) > 0 ? SDL_GetWindowPixelDensity(window_) : 1.0f;  // pixeles por coordenada
            const int nw = static_cast<int>(std::lround(pw / per)), nh = static_cast<int>(std::lround(ph / per));
            if (nw > 0 && nh > 0) {
                // En pantalla completa SDL lo guarda como el tamano de la ventana para cuando se salga.
                SDL_SetWindowSize(window_, nw, nh);
                windowed_w_ = nw;
                windowed_h_ = nh;
                windowed_display_ = display;
                if (!initial_fullscreen_) {
                    SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
                    windowed_w_ = windowed_h_ = 0;  // ya tiene su tamano
                }
            }
            std::printf("window: pantalla %dx%d, ventana %dx%d pixeles\n", dw, dh, pw, ph);
        }
    }
#endif
#ifdef KOFXI_WINDOWS_UI
    fullscreen_target_ = initial_fullscreen_;
    // KOFXI_SYNC_WINDOW=1 vuelve a esperar a que Windows termine el cambio de modo (comportamiento
    // de la base 7), para comparar.
    if (const char* v = std::getenv("KOFXI_SYNC_WINDOW"); v && *v == '1') sync_window_ = true;
#endif
    if (const char* v = std::getenv("KOFXI_OLD_SWAPCHAIN"); v && *v == '0') reuse_old_swapchain_ = false;
    // Texto de verdad segun la distribucion del teclado (fase 9.4b): la '|' sale en una tecla distinta en
    // cada pais (sola, con Mayus o con AltGr) y por codigo de tecla no siempre se reconoce.
    // 0.9.25: en la Steam Deck, solo mientras se escribe (set_screen_keyboard): si no, Steam abre su teclado al arrancar.
    if (const char* deck = std::getenv("SteamDeck"); deck && std::strcmp(deck, "1") == 0) deck_ = true;
    if (!deck_) SDL_StartTextInput(window_);

    std::uint32_t ext_count = 0;
    const char* const* sdl_exts = SDL_Vulkan_GetInstanceExtensions(&ext_count);
    std::vector<const char*> extensions(sdl_exts, sdl_exts + ext_count);
    if (!ctx_.create(extensions, want_validation)) {
        error_ = ctx_.error();
        return false;
    }

    if (!SDL_Vulkan_CreateSurface(window_, ctx_.instance(), nullptr, &surface_)) {
        error_ = std::string("SDL_Vulkan_CreateSurface: ") + SDL_GetError();
        return false;
    }
    VkBool32 supported = VK_FALSE;
    vkGetPhysicalDeviceSurfaceSupportKHR(ctx_.physical_device(), ctx_.queue_family(), surface_,
                                         &supported);
    if (!supported) {
        error_ = "the graphics queue cannot present to this surface";
        return false;
    }

    VkCommandPoolCreateInfo pci{};
    pci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = ctx_.queue_family();
    vkCreateCommandPool(ctx_.device(), &pci, nullptr, &pool_);

    cmds_.resize(kFramesInFlight);
    VkCommandBufferAllocateInfo cai{};
    cai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cai.commandPool = pool_;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = kFramesInFlight;
    vkAllocateCommandBuffers(ctx_.device(), &cai, cmds_.data());

    fences_.resize(kFramesInFlight);
    acquired_.resize(kFramesInFlight);
    for (std::uint32_t i = 0; i < kFramesInFlight; ++i) {
        VkFenceCreateInfo fci{};
        fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        vkCreateFence(ctx_.device(), &fci, nullptr, &fences_[i]);
        VkSemaphoreCreateInfo sci{};
        sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        vkCreateSemaphore(ctx_.device(), &sci, nullptr, &acquired_[i]);
    }
    // Whatever is already plugged in, plus the default bindings, so a pad works on a first run
    // with no configuration file and no visit to any UI.
    refresh_devices();
    set_bindings(Bindings::defaults());
    return create_swapchain();
}

// FIFO is the only mode the specification requires a surface to support, so everything else is
// asked for and accepted only if the surface offers it. Silently falling back is deliberate: this
// is reached from a measurement flag, and a benchmark option that can refuse to open a window is
// worse than one that quietly measures the default.
VkPresentModeKHR Window::choose_present_mode() const {
    if (wanted_present_ == PresentMode::Fifo)
        return VK_PRESENT_MODE_FIFO_KHR;
    const VkPresentModeKHR want = wanted_present_ == PresentMode::Mailbox
                                      ? VK_PRESENT_MODE_MAILBOX_KHR
                                      : VK_PRESENT_MODE_IMMEDIATE_KHR;
    std::uint32_t count = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(ctx_.physical_device(), surface_, &count, nullptr);
    std::vector<VkPresentModeKHR> modes(count);
    if (count)
        vkGetPhysicalDeviceSurfacePresentModesKHR(ctx_.physical_device(), surface_, &count,
                                                  modes.data());
    for (VkPresentModeKHR m : modes)
        if (m == want)
            return want;
    std::fprintf(stderr, "present mode not available on this surface; using vsync\n");
    return VK_PRESENT_MODE_FIFO_KHR;
}

bool Window::create_swapchain() {
    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx_.physical_device(), surface_, &caps);

    std::uint32_t format_count = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx_.physical_device(), surface_, &format_count, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx_.physical_device(), surface_, &format_count,
                                         formats.data());
    VkSurfaceFormatKHR chosen = formats[0];
    for (const auto& f : formats)
        if (f.format == VK_FORMAT_B8G8R8A8_UNORM &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            chosen = f;
    format_ = chosen.format;

    extent_ = caps.currentExtent;
    if (extent_.width == 0xFFFFFFFFu) {
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window_, &w, &h);
        extent_.width = std::clamp(static_cast<std::uint32_t>(w), caps.minImageExtent.width,
                                   caps.maxImageExtent.width);
        extent_.height = std::clamp(static_cast<std::uint32_t>(h), caps.minImageExtent.height,
                                    caps.maxImageExtent.height);
    }
    if (extent_.width == 0 || extent_.height == 0)
        return true;  // minimised: nothing to build yet

    std::uint32_t image_count = caps.minImageCount + 1;
    if (caps.maxImageCount != 0)
        image_count = std::min(image_count, caps.maxImageCount);

    VkSwapchainCreateInfoKHR sci{};
    sci.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    sci.surface = surface_;
    sci.minImageCount = image_count;
    sci.imageFormat = format_;
    sci.imageColorSpace = chosen.colorSpace;
    sci.imageExtent = extent_;
    sci.imageArrayLayers = 1;
    // TRANSFER_SRC so read_pixels() can copy the presented image out for a screenshot.
    sci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = caps.currentTransform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = choose_present_mode();
    sci.clipped = VK_TRUE;
    // La swapchain anterior le permite al driver reutilizar lo que pueda en vez de partir de cero.
    sci.oldSwapchain = old_swapchain_;
    if (vkCreateSwapchainKHR(ctx_.device(), &sci, nullptr, &swapchain_) != VK_SUCCESS) {
        error_ = "vkCreateSwapchainKHR failed";
        return false;
    }

    std::uint32_t count = 0;
    vkGetSwapchainImagesKHR(ctx_.device(), swapchain_, &count, nullptr);
    images_.resize(count);
    vkGetSwapchainImagesKHR(ctx_.device(), swapchain_, &count, images_.data());

    // Colour and depth. The renderer writes depth from the fragment shader (the hardware's depth
    // is 1/w), so a depth attachment is needed even for opaque geometry.
    depth_format_ = pick_depth_format(ctx_.physical_device());
    if (depth_format_ == VK_FORMAT_UNDEFINED) {
        error_ = "no supported depth format";
        return false;
    }
    if (!depth_.create(ctx_, depth_format_, extent_, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                       VK_IMAGE_ASPECT_DEPTH_BIT)) {
        error_ = "could not create the depth buffer";
        return false;
    }

    VkAttachmentDescription attachments[2]{};
    attachments[0].format = format_;
    attachments[0].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachments[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    attachments[1].format = depth_format_;
    attachments[1].samples = VK_SAMPLE_COUNT_1_BIT;
    attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachments[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachments[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachments[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colour_ref{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depth_ref{1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colour_ref;
    subpass.pDepthStencilAttachment = &depth_ref;
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstAccessMask =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rci{};
    rci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    rci.attachmentCount = 2;
    rci.pAttachments = attachments;
    rci.subpassCount = 1;
    rci.pSubpasses = &subpass;
    rci.dependencyCount = 1;
    rci.pDependencies = &dep;
    vkCreateRenderPass(ctx_.device(), &rci, nullptr, &render_pass_);

    views_.resize(count);
    framebuffers_.resize(count);
    // The frame fence only covers rendering, not completion of presentation's
    // semaphore wait. Reuse a present semaphore only after reacquiring its image.
    rendered_.resize(count, VK_NULL_HANDLE);
    suboptimal_acquire_ = false;
    for (std::uint32_t i = 0; i < count; ++i) {
        VkImageViewCreateInfo vci{};
        vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vci.image = images_[i];
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = format_;
        vci.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCreateImageView(ctx_.device(), &vci, nullptr, &views_[i]);
        const VkImageView fb_attachments[2] = {views_[i], depth_.view()};
        VkFramebufferCreateInfo fci{};
        fci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fci.renderPass = render_pass_;
        fci.attachmentCount = 2;
        fci.pAttachments = fb_attachments;
        fci.width = extent_.width;
        fci.height = extent_.height;
        fci.layers = 1;
        vkCreateFramebuffer(ctx_.device(), &fci, nullptr, &framebuffers_[i]);
        VkSemaphoreCreateInfo semaphore_info{};
        semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        if (vkCreateSemaphore(ctx_.device(), &semaphore_info, nullptr, &rendered_[i]) != VK_SUCCESS) {
            error_ = "vkCreateSemaphore failed for swapchain image";
            return false;
        }
    }
    return true;
}

void Window::destroy_swapchain(bool keep_handle) {
    if (!ctx_.device())
        return;
    vkDeviceWaitIdle(ctx_.device());
    for (VkSemaphore semaphore : rendered_)
        if (semaphore) vkDestroySemaphore(ctx_.device(), semaphore, nullptr);
    rendered_.clear();
    for (VkFramebuffer f : framebuffers_) vkDestroyFramebuffer(ctx_.device(), f, nullptr);
    for (VkImageView v : views_) vkDestroyImageView(ctx_.device(), v, nullptr);
    framebuffers_.clear();
    views_.clear();
    images_.clear();
    depth_.destroy();
    if (render_pass_) {
        vkDestroyRenderPass(ctx_.device(), render_pass_, nullptr);
        render_pass_ = VK_NULL_HANDLE;
    }
    if (swapchain_ && !keep_handle) {
        vkDestroySwapchainKHR(ctx_.device(), swapchain_, nullptr);
        swapchain_ = VK_NULL_HANDLE;
    }
}

bool Window::recreate_swapchain() {
    // Minimizada no hay nada que construir: se espera a que vuelva en vez de intentarlo en cada
    // cuadro (cada intento esperaba a la GPU entera).
    if (!swapchain_ && window_ && (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED))
        return true;
    ++recreates_;
    const std::uint64_t t0 = SDL_GetTicksNS();
    bool ok;
    if (reuse_old_swapchain_ && swapchain_) {
        // Todo lo que cuelga de la swapchain se libera, pero ella misma se entrega como
        // oldSwapchain y se destruye recien cuando la nueva existe.
        destroy_swapchain(true);
        old_swapchain_ = swapchain_;
        swapchain_ = VK_NULL_HANDLE;
        ok = create_swapchain();
        vkDestroySwapchainKHR(ctx_.device(), old_swapchain_, nullptr);
        old_swapchain_ = VK_NULL_HANDLE;
    } else {
        destroy_swapchain();
        ok = create_swapchain();
    }
    const std::uint64_t t1 = SDL_GetTicksNS();
    if (settle_frames_ > 0) {
        const double swap_ms = static_cast<double>(t1 - t0) / 1e6;
        const double total_ms = static_cast<double>(t1 - mode_start_ns_) / 1e6;
        ++mode_swaps_;
        mode_swap_ms_sum_ += swap_ms;
        mode_swap_ms_max_ = std::max(mode_swap_ms_max_, swap_ms);
        mode_total_ms_sum_ += total_ms;
        mode_total_ms_max_ = std::max(mode_total_ms_max_, total_ms);
        settle_frames_ = 0;
        // Se sigue en "cambio de modo" hasta 4 cuadros seguidos normales (o 60 cuadros como tope):
        // el audio no se retoma en medio de la segunda pausa.
        post_frames_ = 60;
        smooth_frames_ = 0;
        last_begin_ns_ = 0;
    }
    return ok;
}

bool Window::surface_changed() const {
    VkSurfaceCapabilitiesKHR caps{};
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(ctx_.physical_device(), surface_, &caps) != VK_SUCCESS)
        return true;
    if (caps.currentExtent.width == 0xFFFFFFFFu) {
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window_, &w, &h);
        return static_cast<std::uint32_t>(w) != extent_.width || static_cast<std::uint32_t>(h) != extent_.height;
    }
    return caps.currentExtent.width != extent_.width || caps.currentExtent.height != extent_.height;
}

#ifdef KOFXI_WINDOWS_UI
bool Window::fullscreen() const noexcept {
    // El modo pedido, no las banderas de SDL: sin esperar a Windows, las banderas pueden ir un
    // cuadro atrasadas y el menu mostraria el modo anterior. Los eventos de SDL lo corrigen si el
    // cambio no se completo.
    return window_ && fullscreen_target_;
}

bool Window::set_fullscreen(bool enabled) {
    if (!window_)
        return false;
    // Sin SDL_SyncWindow: esperar a que Windows termine el cambio congelaba el juego. La ventana
    // nueva llega con el siguiente cuadro (SUBOPTIMAL con otro tamano) y ahi se rehace la swapchain.
    const std::uint64_t t0 = SDL_GetTicksNS();
    bool ok = SDL_SetWindowFullscreen(window_, enabled);
    if (ok && sync_window_)
        ok = SDL_SyncWindow(window_);
    if (!ok) {
        std::fprintf(stderr, "display mode: %s\n", SDL_GetError());
        return false;
    }
    if (!enabled && windowed_w_ > 0) {
        // 9.13: el juego arranco en pantalla completa: al salir, la ventana toma el tamano calculado al
        // crearla (tres cuartos del alto de la pantalla), una sola vez; despues se respeta el que se elija.
        SDL_SetWindowSize(window_, windowed_w_, windowed_h_);
        SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED_DISPLAY(windowed_display_), SDL_WINDOWPOS_CENTERED_DISPLAY(windowed_display_));
        windowed_w_ = windowed_h_ = 0;
    }
    const double sdl_ms = static_cast<double>(SDL_GetTicksNS() - t0) / 1e6;
    fullscreen_target_ = enabled;
    ++mode_changes_;
    mode_sdl_ms_sum_ += sdl_ms;
    mode_sdl_ms_max_ = std::max(mode_sdl_ms_max_, sdl_ms);
    mode_start_ns_ = t0;
    settle_frames_ = 20;
    return true;
}

void Window::apply_windowed_shape() {
    if (!shape_pending_ || !window_ || fullscreen_target_ || mode_change_settling()) return;
    const SDL_WindowFlags flags = SDL_GetWindowFlags(window_);
    if (flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MINIMIZED)) return;  // todavia cambiando: otro cuadro
    shape_pending_ = false;
    if (flags & SDL_WINDOW_MAXIMIZED) return;  // maximizada: el cuadro ya se ajusta solo, con bandas
    int w = 0, h = 0, x = 0, y = 0;
    if (!SDL_GetWindowSize(window_, &w, &h) || !SDL_GetWindowPosition(window_, &x, &y) || w <= 0 || h <= 0) return;
    const double ratio = wide_target_ ? 16.0 / 9.0 : 4.0 / 3.0;
    int nh = h;
    int nw = static_cast<int>(std::lround(nh * ratio));
    int top = 0, left = 0, bottom = 0, right = 0;
    SDL_GetWindowBordersSize(window_, &top, &left, &bottom, &right);
    SDL_Rect area{0, 0, 0, 0};
    const SDL_DisplayID display = SDL_GetDisplayForWindow(window_);
    const bool have_area = display != 0 && SDL_GetDisplayUsableBounds(display, &area) && area.w > 0 && area.h > 0;
    if (have_area) {
        // Que entre en el escritorio con sus bordes: si no cabe, se achica manteniendo la forma.
        const int max_w = std::max(320, area.w - left - right), max_h = std::max(240, area.h - top - bottom);
        if (nw > max_w) {
            nw = max_w;
            nh = static_cast<int>(std::lround(nw / ratio));
        }
        if (nh > max_h) {
            nh = max_h;
            nw = static_cast<int>(std::lround(nh * ratio));
        }
    }
    // Se queda centrada donde estaba, sin salirse del escritorio.
    int nx = x + w / 2 - nw / 2, ny = y + h / 2 - nh / 2;
    if (have_area) {
        nx = std::clamp(nx, area.x + left, std::max(area.x + left, area.x + area.w - right - nw));
        ny = std::clamp(ny, area.y + top, std::max(area.y + top, area.y + area.h - bottom - nh));
    }
    SDL_SetWindowSize(window_, nw, nh);
    SDL_SetWindowPosition(window_, nx, ny);
    std::printf("window: forma %s (%dx%d)\n", wide_target_ ? "16:9" : "4:3", nw, nh);
}

bool Window::desktop_button(SDL_Gamepad* g, int code) const {
    if (code == SDL_GAMEPAD_BUTTON_BACK) return false;
    for (std::size_t i = 0; i < arcade_buttons_.size(); ++i) {
        if (!g || player_pad_[i] != g) continue;
        const auto& pad = arcade_buttons_[i];
        if ((code == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER && pad.block_shoulder) ||
            (code == SDL_GAMEPAD_BUTTON_START && pad.block_start)) return false;
        break;
    }
    return SDL_GetGamepadButton(g, static_cast<SDL_GamepadButton>(code));
}

bool Window::desktop_key(const bool* keys, int code) const {
    return keys && !(block_return_ && code == SDL_SCANCODE_RETURN) && keys[code];
}
#endif

namespace {
// 0.9.25: identidad de un mando, la misma si se desconecta y vuelve. El numero de serie si lo informa; si no, el handle
// de Steam Input (mandos de Steam, Steam Deck); si no, el modelo (GUID de SDL, que ya incluye fabricante, producto y
// bus) con su nombre. La ruta del dispositivo no sirve: en Linux cambia en cada conexion (/dev/input/eventN).
std::string pad_identity(SDL_Gamepad* g) {
    if (const char* serial = SDL_GetGamepadSerial(g); serial && *serial) return std::string("serial:") + serial;
    if (const Uint64 steam = SDL_GetGamepadSteamHandle(g)) return "steam:" + std::to_string(steam);
    char guid[64] = {};
    SDL_GUIDToString(SDL_GetGamepadGUIDForID(SDL_GetGamepadID(g)), guid, static_cast<int>(sizeof guid));
    const char* name = SDL_GetGamepadName(g);
    return std::string("model:") + guid + ":" + (name ? name : "");
}

std::string upper(std::string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}
}  // namespace

void Window::refresh_devices(bool notify) {
    for (SDL_Gamepad* g : pads_)
        if (g)
            SDL_CloseGamepad(g);
    pads_.clear();
    int count = 0;
    if (SDL_JoystickID* ids = SDL_GetGamepads(&count)) {
        for (int i = 0; i < count; ++i)
            if (SDL_Gamepad* g = SDL_OpenGamepad(ids[i])) pads_.push_back(g);
        SDL_free(ids);
    }
    apply_slots(notify);
}

void Window::apply_slots(bool notify) {
#ifdef KOFXI_WINDOWS_UI
    arcade_buttons_ = {};
#endif
    std::vector<PadSlots::Pad> list;
    for (SDL_Gamepad* g : pads_) list.push_back({pad_identity(g), static_cast<unsigned>(SDL_GetGamepadID(g))});
    const auto at = slots_.assign(list);
    devices_.assign(1, "KEYBOARD");
    for (unsigned p = 0; p < PadSlots::kSlots; ++p) {
        player_pad_[p] = at[p] == PadSlots::kNone ? nullptr : pads_[static_cast<std::size_t>(at[p])];
        const char* name = player_pad_[p] ? SDL_GetGamepadName(player_pad_[p]) : nullptr;
        devices_.push_back(player_pad_[p] ? (name && *name ? name : "GAMEPAD") : "");
        const char* what = nullptr;
        switch (slots_.changes()[p]) {
            case PadSlots::Change::Connected: what = "connected"; break;
            case PadSlots::Change::Reconnected: what = "reconnected"; break;
            case PadSlots::Change::Disconnected: what = "disconnected"; break;
            default: break;
        }
        if (!what) continue;
        // En el log siempre (para revisar una partida en red); en pantalla, solo lo que pasa con el juego andando.
        std::fprintf(stderr, "mando P%u %s: %s (%s)\n", p + 1, what, devices_.back().empty() ? "-" : devices_.back().c_str(),
                     slots_.id(p).c_str());
        if (notify) {
            std::string line = "P" + std::to_string(p + 1) + " CONTROLLER " + upper(what);
            if (slots_.changes()[p] == PadSlots::Change::Connected) line += ": " + upper(devices_.back());
            pad_notice_ = pad_notice_.empty() ? line : pad_notice_ + "   " + line;
        }
    }
}

void Window::swap_pads() {
    slots_.swap();
    apply_slots(false);
    std::fprintf(stderr, "mandos: P1 y P2 cambiados (SWAP CONTROLLERS)\n");
}

void Window::set_bindings(const Bindings& b) {
    bindings_ = b;
#ifdef KOFXI_WINDOWS_UI
    auto& service = bindings_.keyboard[PadControl::Service];
    if (service.source == BindSource::Key && SDL_GetScancodeFromName(service.code.c_str()) == SDL_SCANCODE_F2)
        service.code = "9";  // Older saved layouts used F2 for both the board and the system menu.
#endif
    // Names to codes once, here. Doing it per frame would mean a string lookup per control per
    // frame, and would also mean a typo in the file costing performance rather than being noticed.
    auto resolve = [](const DeviceBindings& d, Resolved* out, bool keyboard) {
        for (unsigned i = 0; i < kPadControlCount; ++i) {
            const Binding& bind = d.b[i];
            out[i] = Resolved{};
            if (!bind.bound())
                continue;
            if (keyboard && bind.source == BindSource::Key) {
                const SDL_Scancode sc = SDL_GetScancodeFromName(bind.code.c_str());
                if (sc != SDL_SCANCODE_UNKNOWN)
                    out[i] = Resolved{BindSource::Key, static_cast<int>(sc), 1};
            } else if (!keyboard && bind.source == BindSource::Button) {
                const SDL_GamepadButton bt = SDL_GetGamepadButtonFromString(bind.code.c_str());
                if (bt != SDL_GAMEPAD_BUTTON_INVALID)
                    out[i] = Resolved{BindSource::Button, static_cast<int>(bt), 1};
            } else if (!keyboard && bind.source == BindSource::Axis) {
                const SDL_GamepadAxis ax = SDL_GetGamepadAxisFromString(bind.code.c_str());
                if (ax != SDL_GAMEPAD_AXIS_INVALID)
                    out[i] = Resolved{BindSource::Axis, static_cast<int>(ax), bind.sign};
            }
            // Anything that did not resolve stays unbound: an unknown name must not throw, and
            // must not silently become scancode 0, which is a real key.
        }
    };
    resolve(bindings_.keyboard, key_, true);
    resolve(bindings_.gamepad, gpad_, false);
    resolve(bindings_.keyboard2, key2_, true);
    resolve(bindings_.gamepad2, gpad2_, false);
    chat_t_free_ = true;  // 0.9.24
    for (unsigned i = 0; i < kPadControlCount; ++i)
        if ((key_[i].source == BindSource::Key && key_[i].code == SDL_SCANCODE_T) ||
            (key2_[i].source == BindSource::Key && key2_[i].code == SDL_SCANCODE_T))
            chat_t_free_ = false;
    SDL_ClearError();
}

void Window::begin_capture(CaptureFilter filter) noexcept {
    capture_filter_ = filter;
    capturing_ = true;
    captured_ = false;
    capture_cancelled_ = false;
    capture_ = Binding{};
}

void Window::cancel_capture() noexcept {
    capturing_ = false;
    captured_ = false;
}

bool Window::take_capture(Binding& out, bool& cancelled) noexcept {
    if (!captured_)
        return false;
    captured_ = false;
    out = capture_;
    cancelled = capture_cancelled_;
    return true;
}

bool Window::poll() {
    // A capture consumes the physical input that ends it, so the key being bound does not also
    // reach the game on the same frame.
    bool captured_this_poll = false;
    typed_.clear();
    mouse_moved_ = false;
    mouse_wheel_ = 0;
    mouse_click_[0] = mouse_click_[1] = mouse_click_[2] = false;
#ifdef KOFXI_WINDOWS_UI
    using Pad = kofxi::desktop::ArcadeButtons;
    bool open_system = false, capture_frame = false, toggle_art = false, toggle_fullscreen = false;
#endif
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        // '|' para "EQUIPO | NOMBRE": llega como texto, sea cual sea la tecla en ese teclado.
        if (ev.type == SDL_EVENT_TEXT_INPUT && !capturing_ && ev.text.text) {
            for (const char* c = ev.text.text; *c; ++c) {
                if (text_mode_) {
                    // 0.9.25: en la linea de chat todo lo imprimible llega por aqui (con la distribucion del teclado, y
                    // tambien desde el teclado en pantalla de Steam, que puede mandar solo texto), en mayusculas.
                    const unsigned char u = static_cast<unsigned char>(*c);
                    if (drop_t_ && (u == 't' || u == 'T')) {  // la T que abrio la linea llego tarde como texto
                        drop_t_ = false;
                        continue;
                    }
                    drop_t_ = false;
                    if (u >= 32 && u < 127 && u != '|') typed_ += static_cast<char>(u >= 'a' && u <= 'z' ? u - 32 : u);
                } else if (*c == '|' || *c == '?' || *c == '!' || *c == '\'') {
                    typed_ += *c;  // ? ! ' para el chat (0.9.20)
                }
            }
            // 0.9.24: la letra con tilde o la ene (teclado en castellano) pasa como su letra sin tilde: la fuente
            // del juego solo tiene mayusculas sin tilde. Las letras comunes ya llegan por la tecla, mas abajo.
            static const struct { const char* utf8; char base; } kAccents[] = {
                {"\xc3\xa1", 'A'}, {"\xc3\xa9", 'E'}, {"\xc3\xad", 'I'}, {"\xc3\xb3", 'O'}, {"\xc3\xba", 'U'},
                {"\xc3\xbc", 'U'}, {"\xc3\xb1", 'N'}, {"\xc3\x81", 'A'}, {"\xc3\x89", 'E'}, {"\xc3\x8d", 'I'},
                {"\xc3\x93", 'O'}, {"\xc3\x9a", 'U'}, {"\xc3\x9c", 'U'}, {"\xc3\x91", 'N'}, {"\xc3\xa0", 'A'},
                {"\xc3\xa8", 'E'}, {"\xc3\xa7", 'C'}, {"\xc3\x87", 'C'}};
            for (const auto& a : kAccents)
                for (const char* f = std::strstr(ev.text.text, a.utf8); f; f = std::strstr(f + 2, a.utf8))
                    typed_ += a.base;
        }
        if (text_mode_ && ev.type == SDL_EVENT_KEY_DOWN && !capturing_) {
            if (ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) typed_ += '\r';
            else if (ev.key.key == SDLK_ESCAPE) typed_ += '\x1b';
        }
        if (ev.type == SDL_EVENT_KEY_DOWN && !capturing_) {
            const SDL_Keycode k = ev.key.key;
            if (k == SDLK_V && (ev.key.mod & SDL_KMOD_CTRL)) {
                // Ctrl+V: pega una IP o un nombre. Letras, digitos, espacio, punto, guion y dos puntos
                // (el menu filtra segun la fila); '\x16' adelante avisa que reemplace lo escrito.
                if (char* clip = SDL_GetClipboardText()) {
                    std::string got;
                    for (const char* c = clip; *c && got.size() < 24; ++c)
                        if ((*c >= '0' && *c <= '9') || (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') ||
                            *c == '.' || *c == ':' || *c == '-' || *c == ' ' || *c == '|')
                            got += *c;
                    SDL_free(clip);
                    if (!got.empty()) typed_ += '\x16' + got;
                }
                continue;
            }
            if (text_mode_) {  // 0.9.25: las letras llegan como texto (arriba); por tecla solo el retroceso
                if (k == SDLK_BACKSPACE) typed_ += '\b';
            } else if (k >= SDLK_0 && k <= SDLK_9 && !(ev.key.mod & SDL_KMOD_SHIFT)) typed_ += static_cast<char>('0' + (k - SDLK_0));
            else if (k >= SDLK_KP_1 && k <= SDLK_KP_9) typed_ += static_cast<char>('1' + (k - SDLK_KP_1));
            else if (k == SDLK_KP_0) typed_ += '0';
            else if (k == SDLK_PERIOD || k == SDLK_KP_PERIOD || k == SDLK_COMMA) typed_ += '.';
            else if (k == SDLK_COLON || (k == SDLK_SEMICOLON && (ev.key.mod & SDL_KMOD_SHIFT))) typed_ += ':';
            else if (k == SDLK_BACKSPACE) typed_ += '\b';
            // Letras, espacio y guion para el nombre del jugador (fase 9.4). Por codigo de tecla, asi
            // la letra es la de la distribucion del teclado.
            else if (k >= SDLK_A && k <= SDLK_Z && !(ev.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT)))
                typed_ += static_cast<char>('A' + (k - SDLK_A));
            else if (k == SDLK_SPACE) typed_ += ' ';
            else if (k == SDLK_MINUS || k == SDLK_KP_MINUS) typed_ += '-';
        }
#ifdef KOFXI_WINDOWS_UI
        if (ev.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
            arcade_buttons_ = {};
            block_return_ = false;
        }
        if (ev.type == SDL_EVENT_KEY_UP && ev.key.scancode == SDL_SCANCODE_RETURN)
            block_return_ = false;
        if (!capturing_ && !captured_this_poll && ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
            const bool alt_enter = ev.key.scancode == SDL_SCANCODE_RETURN && (ev.key.mod & SDL_KMOD_ALT);
            if (ev.key.scancode == SDL_SCANCODE_F11 || alt_enter) {
                if (ev.key.scancode == SDL_SCANCODE_F11 && (ev.key.mod & SDL_KMOD_CTRL)) {
                    capture_frame = true;
                } else {
                    if (alt_enter) block_return_ = true;
                    toggle_fullscreen = true;
                }
                continue;
            }
        }
        // 0.9.17: el boton Guide (Xbox, PS, Home) abre y cierra el menu, como en el port PS2.
        if (!capturing_ && !captured_this_poll && ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
            ev.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE)
            open_system = true;
        if (!capturing_ && !captured_this_poll &&
            (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || ev.type == SDL_EVENT_GAMEPAD_BUTTON_UP)) {
            const unsigned code = ev.gbutton.button;
            if (code == SDL_GAMEPAD_BUTTON_BACK || code == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER ||
                code == SDL_GAMEPAD_BUTTON_START) {
                for (std::size_t p = 0; p < arcade_buttons_.size(); ++p) {
                    if (!player_pad_[p] || SDL_GetGamepadID(player_pad_[p]) != ev.gbutton.which) continue;
                    auto key = code == SDL_GAMEPAD_BUTTON_BACK ? Pad::Button::Back :
                               code == SDL_GAMEPAD_BUTTON_START ? Pad::Button::Start : Pad::Button::Shoulder;
                    const auto action = arcade_buttons_[p].change(key, ev.gbutton.down, escape_quits_, menu_chord_);
                    open_system |= action == Pad::Action::System;
                    break;
                }
            }
        }
#endif
        if (ev.type == SDL_EVENT_MOUSE_MOTION || ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            // Puntos de la ventana a pixeles (pantallas con escala, Retina).
            const float density = window_ ? SDL_GetWindowPixelDensity(window_) : 1.0f;
            const float mx = ev.type == SDL_EVENT_MOUSE_MOTION ? ev.motion.x : ev.button.x;
            const float my = ev.type == SDL_EVENT_MOUSE_MOTION ? ev.motion.y : ev.button.y;
            mouse_x_ = static_cast<int>(mx * (density > 0 ? density : 1.0f));
            mouse_y_ = static_cast<int>(my * (density > 0 ? density : 1.0f));
            if (ev.type == SDL_EVENT_MOUSE_MOTION) mouse_moved_ = true;
            else if (ev.button.button >= 1 && ev.button.button <= 3) mouse_click_[ev.button.button - 1] = true;
        }
        if (ev.type == SDL_EVENT_MOUSE_WHEEL) mouse_wheel_ += ev.wheel.y > 0 ? 1 : ev.wheel.y < 0 ? -1 : 0;
        switch (ev.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                running_ = false;
                break;
            case SDL_EVENT_GAMEPAD_ADDED:
            case SDL_EVENT_GAMEPAD_REMOVED:
                // Hot-plug: rebuild the list and drop every held state. A pad yanked mid-race must
                // release the accelerator rather than leave it held at its last value.
                {
                    // 9.9.1: queda en el log, para ver en una sesion en red cuando se desconecto un mando.
                    const char* pad_name = SDL_GetGamepadNameForID(ev.gdevice.which);
                    std::fprintf(stderr, "mando %s: %s\n",
                                 ev.type == SDL_EVENT_GAMEPAD_ADDED ? "conectado" : "desconectado",
                                 pad_name ? pad_name : "(sin nombre)");
                }
                refresh_devices(true);
                for (unsigned i = 0; i < kPadControlCount; ++i) {
                    pad_held_[i] = false;
                    pad_pressed_[i] = false;
                    pad_value_[i] = 0.0f;
                    ramp_[i] = 0.0f;
                    pad2_held_[i] = false;
                    pad2_pressed_[i] = false;
                    pad2_value_[i] = 0.0f;
                    ramp2_[i] = 0.0f;
                }
                break;
            case SDL_EVENT_KEY_DOWN:
                if (capturing_ && !captured_this_poll && !ev.key.repeat) {
                    // Escape cancela y Supr desasigna en cualquier pagina; otra tecla solo cuenta
                    // en la pagina KEYBOARD, porque la del mando nunca leeria una tecla.
                    const bool escape = ev.key.key == SDLK_ESCAPE;
                    const bool clear = ev.key.scancode == SDL_SCANCODE_DELETE;
                    if (escape || clear || capture_filter_ != CaptureFilter::Pad) {
                        captured_this_poll = true;
                        captured_ = true;
                        capturing_ = false;
                        if (escape) {
                            capture_cancelled_ = true;
                        } else if (clear) {
                            capture_ = Binding{};  // sin asignar
                        } else if (const char* n = SDL_GetScancodeName(ev.key.scancode); n && *n) {
                            capture_ = Binding{BindSource::Key, n, 1};
                        } else {
                            capture_cancelled_ = true;
                        }
                    }
                } else if (ev.key.key == SDLK_ESCAPE && escape_quits_ && !text_mode_ && !ev.key.repeat) {  // 0.9.24: Esc cierra el chat, no el juego
                    const std::uint64_t now = SDL_GetTicks();
                    if (quit_armed_ms_ && now - quit_armed_ms_ <= kQuitWindowMs) {
                        running_ = false;
                    } else {
                        quit_armed_ms_ = now;
                        std::fprintf(stderr, "Esc: pulsa Esc otra vez para salir\n");
                    }
                }
                break;
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                if (capturing_ && !captured_this_poll && capture_filter_ != CaptureFilter::Keys) {
                    if (const char* n = SDL_GetGamepadStringForButton(
                            static_cast<SDL_GamepadButton>(ev.gbutton.button));
                        n && *n) {
                        captured_this_poll = true;
                        captured_ = true;
                        capturing_ = false;
                        capture_ = Binding{BindSource::Button, n, 1};
                    }
                }
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                // Well past any plausible dead zone, so resting drift never binds an axis by
                // itself while the user is thinking about which button to press.
                if (capturing_ && !captured_this_poll && capture_filter_ != CaptureFilter::Keys &&
                    std::abs(ev.gaxis.value) > 20000) {
                    if (const char* n = SDL_GetGamepadStringForAxis(
                            static_cast<SDL_GamepadAxis>(ev.gaxis.axis));
                        n && *n) {
                        captured_this_poll = true;
                        captured_ = true;
                        capturing_ = false;
                        capture_ = Binding{BindSource::Axis, n, ev.gaxis.value < 0 ? -1 : 1};
                    }
                }
                break;
#ifdef KOFXI_WINDOWS_UI
            case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
                fullscreen_target_ = true;
                break;
            case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
                fullscreen_target_ = false;
                break;
#endif
            default:
                break;
        }
    }

    // Read the whole keyboard rather than tracking key events: a frame wants the state as it is
    // now, and a key pressed and released between two polls should not be missed or repeated.
    const bool* keys = SDL_GetKeyboardState(nullptr);
    // 0.9.24: rueda de frases rapidas (ver set_quick_wheel). Antes que las monedas: el boton de la rueda no pone.
    SDL_Gamepad* const wheel_pad = wheel_button_ >= 0 ? player_pad_[0] : nullptr;
    {
        const bool down = wheel_pad && !capturing_ &&
                          SDL_GetGamepadButton(wheel_pad, static_cast<SDL_GamepadButton>(wheel_button_));
        bool other = false;  // otro boton apretado mientras se mantiene: es un atajo (Select + RB), no la rueda
        if (wheel_pad)
            for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b)
                if (b != wheel_button_ && b != SDL_GAMEPAD_BUTTON_DPAD_UP && b != SDL_GAMEPAD_BUTTON_DPAD_DOWN &&
                    b != SDL_GAMEPAD_BUTTON_DPAD_LEFT && b != SDL_GAMEPAD_BUTTON_DPAD_RIGHT &&
                    SDL_GetGamepadButton(wheel_pad, static_cast<SDL_GamepadButton>(b)))
                    other = true;
        const std::uint64_t t = SDL_GetTicksNS();
        if (down && !wheel_down_) {
            wheel_down_ = true;
            wheel_spoiled_ = other;
            wheel_since_ns_ = t;
        }
        if (down && !wheel_open_ && other) wheel_spoiled_ = true;
        if (down && !wheel_open_ && !wheel_spoiled_ && t - wheel_since_ns_ >= 300000000ull) {
            wheel_open_ = true;
#ifdef KOFXI_WINDOWS_UI
            // Mantenido para la rueda: al soltarlo no pone moneda (un toque corto si, como siempre).
            if (wheel_button_ == SDL_GAMEPAD_BUTTON_BACK && !arcade_buttons_.empty()) arcade_buttons_[0].used = true;
#endif
        }
        {
            const bool south = wheel_pad && SDL_GetGamepadButton(wheel_pad, SDL_GAMEPAD_BUTTON_SOUTH);
            if (wheel_open_ && south && !wheel_south_was_) {  // 0.9.25: A en la rueda: escribir un mensaje
                wheel_type_ = true;
                wheel_open_ = false;
                wheel_spoiled_ = true;  // al soltar SELECT no se manda frase ni moneda
                wheel_hold_ = true;     // y el mando sigue sin jugar hasta soltarlo (la A no golpea)
                wheel_dir_ = -1;
            }
            wheel_south_was_ = south;
        }
        if (wheel_open_ && wheel_pad) {
            float dx = 0, dy = 0;
            if (SDL_GetGamepadButton(wheel_pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) dx -= 1;
            if (SDL_GetGamepadButton(wheel_pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) dx += 1;
            if (SDL_GetGamepadButton(wheel_pad, SDL_GAMEPAD_BUTTON_DPAD_UP)) dy -= 1;
            if (SDL_GetGamepadButton(wheel_pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) dy += 1;
            if (dx == 0 && dy == 0) {
                dx = static_cast<float>(SDL_GetGamepadAxis(wheel_pad, SDL_GAMEPAD_AXIS_LEFTX)) / 32767.0f;
                dy = static_cast<float>(SDL_GetGamepadAxis(wheel_pad, SDL_GAMEPAD_AXIS_LEFTY)) / 32767.0f;
            }
            if (dx * dx + dy * dy < 0.25f) {
                wheel_dir_ = -1;
            } else {
                // 0 arriba y en sentido horario, de a 45 grados.
                const float a = std::atan2(dx, -dy);  // 0 arriba, positivo hacia la derecha
                int sector = static_cast<int>(std::lround(a / 0.78539816f));
                wheel_dir_ = (sector + 8) % 8;
            }
        }
        if (wheel_tap_polls_ > 0) --wheel_tap_polls_;
        if (!down && !wheel_south_was_) wheel_hold_ = false;  // SELECT y A sueltos: el mando vuelve a jugar
        if (!down && wheel_down_) {
            wheel_down_ = false;
            if (!wheel_open_ && !wheel_spoiled_) wheel_tap_polls_ = 4;  // toque corto: llega al juego ahora (moneda)
            if (wheel_open_) wheel_result_ = wheel_dir_;
            wheel_open_ = false;
            wheel_spoiled_ = false;
            wheel_dir_ = -1;
        }
    }
#ifdef KOFXI_WINDOWS_UI
    auto key_down = [this, keys](int c) { return desktop_key(keys, c); };
    auto button_down = [this](SDL_Gamepad* g, int c) { return desktop_button(g, c); };
    bool coin[2]{};

    for (std::size_t p = 0; p < arcade_buttons_.size(); ++p)
        coin[p] = arcade_buttons_[p].coin(escape_quits_ && !capturing_ && !captured_this_poll);
#else
    auto key_down = [keys](int c) { return keys && keys[c]; };
    auto button_down = [](SDL_Gamepad* g, int c) { return SDL_GetGamepadButton(g, static_cast<SDL_GamepadButton>(c)); };
#endif
    // 0.9.24: una tecla que seguia apretada al cerrar el chat no juega hasta soltarla.
    for (int i = 0; i < 512; ++i)
        if (key_wait_release_[i] && !key_down(i)) key_wait_release_[i] = false;
    auto game_key = [&](int code) { return key_down(code) && !(code >= 0 && code < 512 && key_wait_release_[code]); };
    for (unsigned i = 0; i < static_cast<unsigned>(Control::Count); ++i) {
        const bool was = held_[i];
        bool now = game_key(kScancodes[i]);
        // 0.9.24: T tambien abre el chat (como en Fightcade), si no es un boton del juego.
        if (i == static_cast<unsigned>(Control::Chat) && chat_t_free_ && key_down(SDL_SCANCODE_T)) now = true;
        // F2 is a media key on Macs unless Fn is held, so the same screen answers to P as well.
        // Fixed like the rest of the navigation keys: a player can rebind the game's buttons, not
        // the way out of the game.
#ifndef KOFXI_WINDOWS_UI
        if (i == static_cast<unsigned>(Control::Options) && keys && keys[SDL_SCANCODE_P])
            now = true;
#endif
        if (kNavButtons[i] != SDL_GAMEPAD_BUTTON_INVALID)
            for (SDL_Gamepad* g : pads_)
                if (g && !(g == wheel_pad && kNavButtons[i] == wheel_button_) && button_down(g, kNavButtons[i]))
                    now = true;
        if (text_mode_ && i != static_cast<unsigned>(Control::Chat)) now = false;  // 0.9.24: escribiendo en el chat
        held_[i] = now;
        pressed_[i] = now && !was && !text_mode_;
#ifdef KOFXI_WINDOWS_UI
        if (i == static_cast<unsigned>(Control::ToggleFullscreen)) pressed_[i] = toggle_fullscreen;
        if (i == static_cast<unsigned>(Control::Options)) pressed_[i] |= open_system;
        if (i == static_cast<unsigned>(Control::Capture)) pressed_[i] = capture_frame;
        if (i == static_cast<unsigned>(Control::ToggleOverlay)) pressed_[i] = toggle_art;
#endif
    }

    // Seconds since the last poll, for the trigger ramp. Measured rather than assumed, so the ramp
    // takes the same wall time on a fast host as on a slow one.
    const std::uint64_t now_ns = SDL_GetTicksNS();
    float dt = last_poll_ns_ ? static_cast<float>(now_ns - last_poll_ns_) * 1e-9f : 0.0f;
    last_poll_ns_ = now_ns;
    dt = std::clamp(dt, 0.0f, 0.25f);  // a long stall must not jump the ramp to full

    const float dead = static_cast<float>(bindings_.deadzone_percent) / 100.0f;
    for (unsigned i = 0; i < kPadControlCount; ++i) {
        // Digital and analogue sources are gathered separately, because only a digital one ramps.
        // A pad's real trigger position must pass straight through, or a pad would feel worse than
        // the keyboard it is replacing.
        bool digital_on = false;
#ifdef KOFXI_WINDOWS_UI
        digital_on = i == static_cast<unsigned>(PadControl::Coin) && coin[0];
#endif
        float analogue = 0.0f;
        // While capturing, the game gets nothing: a key held down to bind it must not also drive.
        if (!capturing_) {
            if (!text_mode_ && key_[i].source == BindSource::Key && game_key(key_[i].code))
                digital_on = true;
            SDL_Gamepad* g = player_pad_[0];  // 0.9.25: el mando de P1 (PadSlots), no el primero conectado
            if (g && (wheel_open_ || wheel_hold_)) g = nullptr;  // 0.9.24: eligiendo en la rueda, el mando no juega
            if (g) {
                if (gpad_[i].source == BindSource::Button && g == wheel_pad && gpad_[i].code == wheel_button_) {
                    // 0.9.24: el boton de la rueda llega al juego solo como toque corto, al soltarlo (si es la
                    // moneda, pone una); mantenido es la rueda.
                    if (wheel_tap_polls_ > 0) digital_on = true;
                } else if (gpad_[i].source == BindSource::Button) {
                    if (button_down(g, gpad_[i].code))
                        digital_on = true;
                } else if (gpad_[i].source == BindSource::Axis) {
                    const float raw = static_cast<float>(SDL_GetGamepadAxis(
                                          g, static_cast<SDL_GamepadAxis>(gpad_[i].code))) /
                                      32767.0f;
                    // Only the bound half counts, so left and right are separate bindings on one
                    // stick.
                    const float half = gpad_[i].sign < 0 ? -raw : raw;
                    if (half > dead) {
                        // Rescaled from the dead zone's edge rather than from zero, or the stick
                        // would jump to `dead` the instant it left the centre.
                        analogue =
                            std::max(analogue, std::min(1.0f, (half - dead) / (1.0f - dead)));
                    }
                }
            }
        }

        const bool is_trigger = i == static_cast<unsigned>(PadControl::LeftTrigger) ||
                                i == static_cast<unsigned>(PadControl::RightTrigger);
        float value = analogue;
        if (is_trigger && bindings_.trigger_ramp) {
            constexpr float kRampSeconds = 0.15f;
            ramp_[i] = digital_on ? std::min(1.0f, ramp_[i] + dt / kRampSeconds) : 0.0f;
            value = std::max(value, ramp_[i]);
        } else {
            ramp_[i] = 0.0f;
            if (digital_on)
                value = 1.0f;
        }

        const bool was = pad_held_[i];
        pad_held_[i] = value > 0.0f;
        pad_pressed_[i] = pad_held_[i] && !was;
        pad_value_[i] = value;

        bool digital2 = false;
#ifdef KOFXI_WINDOWS_UI
        digital2 = i == static_cast<unsigned>(PadControl::Coin) && coin[1];
#endif
        float analogue2 = 0.0f;
        if (!capturing_) {
            if (!text_mode_ && key2_[i].source == BindSource::Key && game_key(key2_[i].code))
                digital2 = true;
            SDL_Gamepad* g2 = player_pad_[1];
            if (g2) {
                if (gpad2_[i].source == BindSource::Button)
                    digital2 = digital2 || button_down(g2, gpad2_[i].code);
                else if (gpad2_[i].source == BindSource::Axis) {
                    const float raw = static_cast<float>(SDL_GetGamepadAxis(
                        g2, static_cast<SDL_GamepadAxis>(gpad2_[i].code))) / 32767.0f;
                    const float half = gpad2_[i].sign < 0 ? -raw : raw;
                    if (half > dead)
                        analogue2 = std::max(analogue2,
                            std::min(1.0f, (half - dead) / (1.0f - dead)));
                }
            }
        }
        float value2 = analogue2;
        if (is_trigger && bindings_.trigger_ramp) {
            ramp2_[i] = digital2 ? std::min(1.0f, ramp2_[i] + dt / 0.15f) : 0.0f;
            value2 = std::max(value2, ramp2_[i]);
        } else if (digital2) {
            ramp2_[i] = 0.0f;
            value2 = 1.0f;
        } else {
            ramp2_[i] = 0.0f;
        }
        const bool was2 = pad2_held_[i];
        pad2_held_[i] = value2 > 0.0f;
        pad2_pressed_[i] = pad2_held_[i] && !was2;
        pad2_value_[i] = value2;
    }
    return running_;
}

void Window::set_quick_wheel(int button) noexcept {
    if (button == wheel_button_) return;
    wheel_button_ = button;
    wheel_down_ = wheel_open_ = wheel_spoiled_ = false;
    wheel_dir_ = wheel_result_ = -1;
    wheel_tap_polls_ = 0;
    wheel_type_ = wheel_hold_ = false;
}

void Window::set_screen_keyboard(bool on) noexcept {
    if (!deck_ || !window_ || on == screen_keyboard_) return;
    screen_keyboard_ = on;
    if (on) SDL_StartTextInput(window_);
    else SDL_StopTextInput(window_);
}

void Window::set_text_mode(bool on) noexcept {
    if (on && !text_mode_) {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        drop_t_ = keys && keys[SDL_SCANCODE_T];
    }
    if (text_mode_ && !on) {
        int n = 0;
        const bool* keys = SDL_GetKeyboardState(&n);
        for (int i = 0; keys && i < n && i < 512; ++i) key_wait_release_[i] = keys[i];
    }
    text_mode_ = on;
}

bool Window::pad_held(PadControl c, unsigned player) const noexcept {
    return player == 0 ? pad_held_[static_cast<unsigned>(c)]
                       : pad2_held_[static_cast<unsigned>(c)];
}

bool Window::pad_pressed(PadControl c, unsigned player) const noexcept {
    return player == 0 ? pad_pressed_[static_cast<unsigned>(c)]
                       : pad2_pressed_[static_cast<unsigned>(c)];
}

float Window::pad_value(PadControl c, unsigned player) const noexcept {
    return player == 0 ? pad_value_[static_cast<unsigned>(c)]
                       : pad2_value_[static_cast<unsigned>(c)];
}

bool Window::held(Control c) const noexcept {
    return held_[static_cast<unsigned>(c)];
}

bool Window::pressed(Control c) const noexcept {
    return pressed_[static_cast<unsigned>(c)];
}

void Window::show() {
    if (!hidden_ || !window_) return;
    hidden_ = false;
    SDL_ShowWindow(window_);
    if (!initial_fullscreen_) {
        SDL_RaiseWindow(window_);
        return;
    }
    // 9.13: oculta, la ventana de pantalla completa todavia mide lo de la ventana normal; la pantalla completa
    // se aplica al mostrarla. Se espera ese cambio y se rehace la swapchain con el tamano de la pantalla, asi el
    // primer cuadro no sale en una esquina.
    SDL_SyncWindow(window_);
    recreate_swapchain();
}

bool Window::begin_frame(std::uint32_t& image_index, VkCommandBuffer& cmd) {
    if (settle_frames_ > 0)
        --settle_frames_;
    if (post_frames_ > 0) {
        const std::uint64_t now = SDL_GetTicksNS();
        if (last_begin_ns_) {
            const double dt = static_cast<double>(now - last_begin_ns_) / 1e6;
            mode_post_ms_max_ = std::max(mode_post_ms_max_, dt);
            if (dt > 25.0) {
                ++mode_post_slow_;
                smooth_frames_ = 0;
            } else if (++smooth_frames_ >= 4) {
                post_frames_ = 1;  // termina en este cuadro
            }
        }
        last_begin_ns_ = now;
        --post_frames_;
    }
    if (!swapchain_)
        return false;
    vkWaitForFences(ctx_.device(), 1, &fences_[frame_], VK_TRUE, UINT64_MAX);
    if (capture_fence_ == fences_[frame_]) capture_fence_ = VK_NULL_HANDLE;
    capture_ready_ = false;
    const VkResult r = vkAcquireNextImageKHR(ctx_.device(), swapchain_, UINT64_MAX,
                                             acquired_[frame_], VK_NULL_HANDLE, &image_index);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) {
        ++acquire_out_of_date_;
        return false;
    }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
        error_ = "vkAcquireNextImageKHR failed";
        return false;
    }
    // SUBOPTIMAL still acquired an image and signaled its semaphore. Consume
    // that semaphore through submission/presentation before recreating.
    suboptimal_acquire_ = r == VK_SUBOPTIMAL_KHR && surface_changed();
    if (r == VK_SUBOPTIMAL_KHR && !suboptimal_acquire_) ++suboptimal_kept_;
    vkResetFences(ctx_.device(), 1, &fences_[frame_]);
    cmd = cmds_[frame_];
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return true;
}

bool Window::end_frame(std::uint32_t image_index) {
    VkCommandBuffer cmd = cmds_[frame_];
    vkEndCommandBuffer(cmd);
    const VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &acquired_[frame_];
    si.pWaitDstStageMask = &wait_stage;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cmd;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &rendered_[image_index];
    vkQueueSubmit(ctx_.queue(), 1, &si, fences_[frame_]);

    VkPresentInfoKHR pi{};
    pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &rendered_[image_index];
    pi.swapchainCount = 1;
    pi.pSwapchains = &swapchain_;
    pi.pImageIndices = &image_index;
    const VkResult r = vkQueuePresentKHR(ctx_.queue(), &pi);
    if (hidden_) show();  // por si nadie la mostro: con el primer cuadro
    frame_ = (frame_ + 1) % kFramesInFlight;
    if (r == VK_ERROR_OUT_OF_DATE_KHR) ++present_out_of_date_;
    bool ok = r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR;
    if (r == VK_SUBOPTIMAL_KHR) {
        if (surface_changed()) {
            ok = false;
            ++suboptimal_recreated_;
        } else {
            ++suboptimal_kept_;
        }
    }
    if (suboptimal_acquire_) ++suboptimal_recreated_;
    return ok && !suboptimal_acquire_;
}

bool Window::capture_pixels(VkCommandBuffer cmd, std::uint32_t image_index) {
    capture_ready_ = false;
    if (image_index >= images_.size() || !cmd) return false;
    // A viewer can request captures on consecutive frames. Finish the previous
    // copy before resizing/reusing its buffer; begin_frame clears a fence that
    // it already waited on, before resetting that same handle for the new frame.
    if (capture_fence_ != VK_NULL_HANDLE) {
        if (vkWaitForFences(ctx_.device(), 1, &capture_fence_, VK_TRUE, 1'000'000'000ull) != VK_SUCCESS)
            return false;
        capture_fence_ = VK_NULL_HANDLE;
    }
    const auto width = extent_.width, height = extent_.height;
    const VkDeviceSize bytes = static_cast<VkDeviceSize>(width) * height * 4;
    if (!capture_readback_.ensure(ctx_, bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT)) return false;
    const VkImage image = images_[image_index];
    VkImageMemoryBarrier to_src{};
    to_src.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    to_src.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    to_src.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    to_src.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_src.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_src.image = image;
    to_src.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    to_src.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    to_src.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &to_src);

    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    copy.imageExtent = {width, height, 1};
    vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, capture_readback_.handle(), 1,
                           &copy);

    VkBufferMemoryBarrier to_host{};
    to_host.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    to_host.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    to_host.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    to_host.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_host.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    to_host.buffer = capture_readback_.handle();
    to_host.offset = 0;
    to_host.size = VK_WHOLE_SIZE;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0,
                         0, nullptr, 1, &to_host, 0, nullptr);
    VkImageMemoryBarrier back = to_src;
    back.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    back.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    back.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    back.dstAccessMask = 0;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0,
                         0, nullptr, 0, nullptr, 1, &back);
    capture_extent_ = extent_;
    capture_fence_ = fences_[frame_];
    capture_ready_ = true;
    return true;
}

bool Window::read_pixels(std::vector<std::uint8_t>& out, std::uint32_t& width,
                         std::uint32_t& height) {
    if (!capture_ready_) return false;
    if (capture_fence_ != VK_NULL_HANDLE) {
        if (vkWaitForFences(ctx_.device(), 1, &capture_fence_, VK_TRUE, 1'000'000'000ull) != VK_SUCCESS)
            return false;
        capture_fence_ = VK_NULL_HANDLE;
    }
    width = capture_extent_.width;
    height = capture_extent_.height;
    // The swapchain format is BGRA; hand back RGB.
    out.resize(static_cast<std::size_t>(width) * height * 3);
    const auto* src = static_cast<const std::uint8_t*>(capture_readback_.mapped());
    if (!src)
        return false;
    for (std::size_t i = 0, n = static_cast<std::size_t>(width) * height; i < n; ++i) {
        out[i * 3 + 0] = src[i * 4 + 2];
        out[i * 3 + 1] = src[i * 4 + 1];
        out[i * 3 + 2] = src[i * 4 + 0];
    }
    return true;
}

void Window::destroy() {
    if (recreates_ || suboptimal_kept_)
        std::fprintf(stderr,
                     "swapchain: %llu recreaciones (adquirir fuera de fecha %llu, presentar fuera de fecha "
                     "%llu, suboptimo con cambio de tamano %llu), suboptimo sin cambio ignorado %llu\n",
                     (unsigned long long)recreates_, (unsigned long long)acquire_out_of_date_,
                     (unsigned long long)present_out_of_date_, (unsigned long long)suboptimal_recreated_,
                     (unsigned long long)suboptimal_kept_);
    if (mode_changes_)
        std::fprintf(stderr,
                     "cambio de modo: %llu veces, pausa total peor %.1f ms (prom %.1f) en %llu con "
                     "swapchain nueva; SDL peor %.1f ms (prom %.1f); swapchain peor %.1f ms (prom "
                     "%.1f); despues de rehacer peor %.1f ms, %llu cuadros lentos; esperar a Windows %s, "
                     "reutilizar swapchain %s\n",
                     (unsigned long long)mode_changes_, mode_total_ms_max_,
                     mode_swaps_ ? mode_total_ms_sum_ / mode_swaps_ : 0.0,
                     (unsigned long long)mode_swaps_, mode_sdl_ms_max_,
                     mode_sdl_ms_sum_ / mode_changes_, mode_swap_ms_max_,
                     mode_swaps_ ? mode_swap_ms_sum_ / mode_swaps_ : 0.0, mode_post_ms_max_,
                     (unsigned long long)mode_post_slow_, sync_window_ ? "si" : "no",
                     reuse_old_swapchain_ ? "si" : "no");
    if (ctx_.device()) {
        vkDeviceWaitIdle(ctx_.device());
        destroy_swapchain();
        for (VkFence f : fences_) vkDestroyFence(ctx_.device(), f, nullptr);
        for (VkSemaphore s : acquired_) vkDestroySemaphore(ctx_.device(), s, nullptr);
        fences_.clear();
        acquired_.clear();
        rendered_.clear();
        if (pool_) {
            vkDestroyCommandPool(ctx_.device(), pool_, nullptr);
            pool_ = VK_NULL_HANDLE;
        }
    }
    if (surface_ && ctx_.instance()) {
        vkDestroySurfaceKHR(ctx_.instance(), surface_, nullptr);
        surface_ = VK_NULL_HANDLE;
    }
    capture_readback_.destroy();
    capture_fence_ = VK_NULL_HANDLE;
    capture_ready_ = false;
    ctx_.destroy();
    for (SDL_Gamepad* g : pads_)
        if (g)
            SDL_CloseGamepad(g);
    pads_.clear();
    player_pad_ = {};
    devices_.clear();
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        // Only the subsystem this class started. SDL_Quit() shuts down every subsystem in the
        // process, including the audio one the launcher's sink is still holding a stream from,
        // and the sink's destructor then runs against a torn-down subsystem and crashes the exit.
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
}

// SDL knows where each host keeps per-user settings, which is the only reason this lives in the
// SDL layer rather than beside the binding model: the model stays free of SDL so it can be tested
// on a runner with no window.
std::string default_bindings_path() {
    // 9.13: solo si no hay carpeta config (no pasa en el kit).
    char* dir = SDL_GetPrefPath("LetramChi", "KOFXI");
    if (!dir)
        return {};
    std::string path = std::string(dir) + "bindings.txt";
    SDL_free(dir);
    return path;
}

void Window::set_clipboard(const std::string& text) { SDL_SetClipboardText(text.c_str()); }

bool Window::quit_prompt() const noexcept {
    return quit_armed_ms_ && escape_quits_ && SDL_GetTicks() - quit_armed_ms_ <= kQuitWindowMs;
}

}  // namespace dream::render::vk
