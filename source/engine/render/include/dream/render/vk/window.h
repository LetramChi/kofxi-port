// SDL3 window and Vulkan swapchain (WP2.3). Presentation only: what to draw comes from the
// renderer, and the probe draws a triangle to prove the stack works on this machine.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "dream/render/input.h"
#include "dream/render/pad_slots.h"
#include "dream/render/vk/context.h"
#include "dream/render/vk/resources.h"

#include <vulkan/vulkan.h>

#ifdef KOFXI_WINDOWS_UI
#include "arcade_buttons.h"
#include <array>
#endif

struct SDL_Window;
struct SDL_Gamepad;

namespace dream::render::vk {

// The controls a Dreamcast pad offers, as the window sees them. SDL's key codes stop here: the
// launcher maps these onto the Maple controller, so the keyboard layout lives in one place and the
// runtime never learns what a keyboard is.
//
//   arrow keys   d-pad          Z X A S   the A, B, X and Y buttons
//   return       start          Q W       the left and right analogue triggers
//   F12          screenshot     F11       capture everything about this frame
//   F2           the desktop system menu
//   escape       quit, or back while the binding screen is up
//
// These are the launcher's own keys and are deliberately not bindable. Menu and Back in particular
// are the way out of a layout that no longer works, so they cannot be rebound away.
enum class Control : unsigned {
    Up,
    Down,
    Left,
    Right,
    A,
    B,
    X,
    Y,
    Start,
    LeftTrigger,
    RightTrigger,
    Screenshot,
    Capture,
    ToggleFps,
    Menu,
    Back,
    Options,
    Mute,
#ifdef KOFXI_WINDOWS_UI
    ToggleOverlay,
    ToggleFullscreen,
#endif
    ToggleNames,  // 9.13: sin tecla (antes F7); PLAYERS en el menu
    // 9.13: las teclas del programa iguales a las del port PS2.
    PictureLook,  // F2: SHARP / SHARP+ / SMOOTH
    History,      // F3: historial de entradas
    TrainRecKey,  // F4: (reservada; la grabacion va por el boton TRAINING REC/PLAY, F4 de fabrica)
    PointSave,    // F5: guardar el punto de batalla (como mantener TRAINING POINT)
    FrameMeter,   // F6
    Hitboxes,     // F7
    PointLoad,    // F8: volver al punto (como tocar TRAINING POINT)
    Pause,        // F10
    FrameStep,    // F12: un cuadro
    Chat,         // Tab: escribir en el chat de la partida en red (0.9.20)
    Count
};

class Window {
public:
    Window() = default;
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // How finished frames reach the display. FIFO is vsync and is the only mode Vulkan guarantees
    // exists, so it is the default and the fallback. The others matter for measurement: under FIFO
    // the swapchain paces the whole run to the panel, so an unthrottled windowed benchmark reports
    // the refresh rate rather than what the emulator can do.
    enum class PresentMode { Fifo, Mailbox, Immediate };
    // Call before create(). A mode the surface does not offer falls back to FIFO rather than
    // failing: a benchmark flag should not be able to stop the window opening.
    void set_present_mode(PresentMode m) noexcept { wanted_present_ = m; }

    // Opens the window and creates the context, surface and swapchain. False on failure with
    // error() set; a machine with no display is an ordinary failure, not an exception.
    bool create(const char* title, int width, int height, bool want_validation);
    void destroy();
#ifdef KOFXI_WINDOWS_UI
    void start_fullscreen(bool enabled) noexcept { initial_fullscreen_ = enabled; }
    // 9.13: la ventana se crea oculta y aparece con el primer cuadro (o al llamar a show()).
    void show();
    // 9.13: arranca en pantalla completa y sigue oculta (show() la muestra con el tamano de la pantalla).
    bool hidden_fullscreen() const noexcept { return hidden_ && initial_fullscreen_; }
    bool fullscreen() const noexcept;
    bool set_fullscreen(bool enabled);
    // Forma de la ventana (9.9.3): 16:9 (juego 4:3 al centro, marco a los lados) o 4:3. start_ fija la
    // forma con que se crea; set_ pide un cambio y apply_ lo hace cuando la ventana es ventana (en
    // pantalla completa espera a salir de ella). Se llama cada cuadro y no hace nada sin cambio pendiente.
    void start_windowed_wide(bool wide) noexcept { wide_target_ = wide; }
    void set_windowed_wide(bool wide) noexcept {
        if (wide != wide_target_) {
            wide_target_ = wide;
            shape_pending_ = true;
        }
    }
    void apply_windowed_shape();
    // Desde el cambio de modo hasta que la swapchain nueva quedo hecha (o 20 cuadros si no hizo
    // falta rehacerla). Quien toca audio lo usa para pausar limpio durante esa ventana.
    // Incluye los cuadros que siguen a la swapchain nueva hasta que el ritmo se normaliza: en Intel,
    // al entrar a pantalla completa hay una segunda pausa 2 o 3 cuadros despues de rehacerla.
    bool mode_change_settling() const noexcept { return settle_frames_ > 0 || post_frames_ > 0; }
#endif

    // Acquires the next image. Returns false when the swapchain needs rebuilding (a resize), in
    // which case the caller should call recreate_swapchain() and try again.
    bool begin_frame(std::uint32_t& image_index, VkCommandBuffer& cmd);
    bool end_frame(std::uint32_t image_index);
    bool recreate_swapchain();

    // True while the user has not closed the window; pumps the event queue and refreshes the
    // control state below.
    bool poll();

    // Held down as of the last poll().
    bool held(Control c) const noexcept;
    // Went down since the previous poll(): for controls that act once rather than hold.
    bool pressed(Control c) const noexcept;
    // Digitos, punto, dos puntos y retroceso ('\b') tecleados desde el poll() anterior, para los
    // campos de texto del menu (la IP de NETPLAY). No cambia lo que llega al juego.
    const std::string& typed() const noexcept { return typed_; }
    // 0.9.24: linea de chat como en Fightcade. Encendido, el teclado escribe y no juega: las teclas del jugador
    // y las del programa (F1, flechas, Enter...) no cuentan, y Enter y Esc llegan en typed() como '\r' y '\x1b'.
    // El control sigue jugando. Las letras con tilde y la ene llegan como su letra sin tilde.
    // Al apagarlo, las teclas que siguen apretadas (el Enter que mando la linea) no llegan al juego hasta soltarlas.
    void set_text_mode(bool on) noexcept;
    bool text_mode() const noexcept { return text_mode_; }
    // T abre el chat salvo que T sea un boton del juego en el teclado de algun jugador (Tab siempre lo abre).
    bool chat_key_t() const noexcept { return chat_t_free_; }
    // 0.9.25: teclado en pantalla. En la Steam Deck (SteamDeck=1) la entrada de texto solo esta activa mientras se
    // escribe (linea de chat, filas de texto del menu): asi SDL abre el teclado de Steam justo ahi y no al arrancar.
    // En los demas sistemas no hace nada (la entrada de texto queda siempre activa, como antes).
    void set_screen_keyboard(bool on) noexcept;
    // 0.9.24: rueda de frases rapidas con el mando de este PC (el primero). `button`: boton de SDL que se mantiene
    // (SDL_GamepadButton), o -1 fuera de una partida en red. Mantenido 0,3 s sin tocar otro boton abre la rueda; la
    // palanca o la cruceta eligen (0 arriba, 1 arriba-derecha... en sentido horario; -1 al centro) y al soltar se
    // toma la eleccion. Un toque corto sigue llegando al juego al soltarlo (con SELECT, la moneda para volver a
    // entrar en red); mantenido no. Con la rueda abierta el mando no juega.
    void set_quick_wheel(int button) noexcept;
    bool quick_wheel_open() const noexcept { return wheel_open_; }
    int quick_wheel_dir() const noexcept { return wheel_dir_; }
    int take_quick_wheel() noexcept {
        const int r = wheel_result_;
        wheel_result_ = -1;
        return r;
    }
    // 0.9.25: con la rueda abierta, A (el boton de abajo) pide escribir un mensaje en vez de elegir una frase.
    bool take_quick_wheel_type() noexcept {
        const bool r = wheel_type_;
        wheel_type_ = false;
        return r;
    }
    // 9.13: el raton, para el menu (como el del port PS2). Posicion en pixeles de la ventana (los del
    // swapchain), y lo que paso desde el poll() anterior: si se movio, clics (1 izquierdo, 3 derecho) y rueda.
    int mouse_x() const noexcept { return mouse_x_; }
    int mouse_y() const noexcept { return mouse_y_; }
    bool mouse_moved() const noexcept { return mouse_moved_; }
    bool mouse_clicked(int button) const noexcept { return button >= 1 && button <= 3 && mouse_click_[button - 1]; }
    int mouse_wheel() const noexcept { return mouse_wheel_; }
    // Copia un texto al portapapeles del sistema (codigo de partida, fase 10.5).
    void set_clipboard(const std::string& text);

    // Escape closes the window by default. The binding screen turns that off while it is up, so
    // that backing out of a capture is not also the end of the run; Control::Back still reports
    // the press either way.
    // 0.9.17: atajo del mando para el menu ademas de Guide (SystemSettings::menu_button).
    void set_menu_chord(unsigned chord) noexcept { menu_chord_ = chord; }
    void set_escape_quits(bool yes) noexcept {
        escape_quits_ = yes;
        if (!yes) quit_armed_ms_ = 0;  // un Esc del menu no cuenta como el primero de los dos
    }
    // Doble toque para salir (9.9b, como RetroArch): el primer Esc solo arma la salida por
    // kQuitWindowMs; un segundo Esc en ese tiempo cierra. true mientras hay que mostrar el aviso.
    static constexpr std::uint64_t kQuitWindowMs = 2000;
    bool quit_prompt() const noexcept;

    // --- the guest pad, through the player's bindings ------------------------------------------
    //
    // Control above is the launcher's own fixed keys (screenshot, capture, the menu). PadControl is
    // what the player binds, and the two are separate so that rebinding the game's buttons can
    // never take the menu key away and leave no way back.

    // Resolves the portable names in `b` to SDL codes once, here, rather than per frame.
    void set_bindings(const Bindings& b);
    const Bindings& bindings() const noexcept { return bindings_; }

    bool pad_held(PadControl c, unsigned player = 0) const noexcept;
    bool pad_pressed(PadControl c, unsigned player = 0) const noexcept;
    // 0 to 1. A digital source reads 1 while held, except that a trigger with the ramp enabled
    // rises over about 150 ms, because a keyboard accelerator that is only ever fully down or
    // fully up is most of why a driving game needs a pad.
    float pad_value(PadControl c, unsigned player = 0) const noexcept;

    // "KEYBOARD", then the P1 and P2 gamepads ("" when that player has none). Rebuilt on hot-plug.
    const std::vector<std::string>& devices() const noexcept { return devices_; }
    bool gamepad_connected() const noexcept { return !pads_.empty(); }
    // 0.9.25: mandos estables (pad_slots.h). SWAP CONTROLLERS cambia el mando de P1 por el de P2.
    void swap_pads();
    // Aviso en pantalla de lo ultimo que paso con los mandos ("P1 CONTROLLER DISCONNECTED"...), una vez.
    std::string take_pad_notice() { return std::exchange(pad_notice_, std::string()); }

    // Rebinding: the next physical input becomes a Binding rather than reaching the game. Escape
    // cancels. While capturing, pad_held() reports nothing, so the key being bound cannot also be
    // played.
    // Keys: solo teclas (pagina KEYBOARD). Pad: solo botones y ejes (pagina GAMEPAD). Escape
    // cancela y Supr deja la fila sin asignar en ambas.
    enum class CaptureFilter { Any, Keys, Pad };
    void begin_capture(CaptureFilter filter = CaptureFilter::Any) noexcept;
    void cancel_capture() noexcept;
    bool capturing() const noexcept { return capturing_; }
    // True once, on the poll that captured something. `cancelled` distinguishes escape from a
    // binding, because those mean different things to the caller.
    bool take_capture(Binding& out, bool& cancelled) noexcept;

    // Record a capture after ending the render pass, while image_index is still
    // acquired and before end_frame() releases it to presentation.
    bool capture_pixels(VkCommandBuffer cmd, std::uint32_t image_index);
    // Wait for that capture and copy 8-bit RGB rows, top to bottom. Call after
    // end_frame() and before the next begin_frame(). No access to a released image.
    bool read_pixels(std::vector<std::uint8_t>& out, std::uint32_t& width, std::uint32_t& height);

    Context& context() noexcept { return ctx_; }
    VkRenderPass render_pass() const noexcept { return render_pass_; }
    VkFramebuffer framebuffer(std::uint32_t i) const noexcept { return framebuffers_[i]; }
    VkExtent2D extent() const noexcept { return extent_; }
    const std::string& error() const noexcept { return error_; }

private:
    bool create_swapchain();
    void destroy_swapchain(bool keep_handle = false);

    SDL_Window* window_ = nullptr;
    Context ctx_;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkSwapchainKHR old_swapchain_ = VK_NULL_HANDLE;  // se pasa al driver al rehacerla
    bool reuse_old_swapchain_ = true;
    VkFormat format_ = VK_FORMAT_UNDEFINED;
    VkExtent2D extent_{};
    std::vector<VkImage> images_;
    std::vector<VkImageView> views_;
    std::vector<VkFramebuffer> framebuffers_;
    VkRenderPass render_pass_ = VK_NULL_HANDLE;
    AttachmentImage depth_;
    VkFormat depth_format_ = VK_FORMAT_UNDEFINED;
    VkCommandPool pool_ = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> cmds_;
    std::vector<VkFence> fences_;
    std::vector<VkSemaphore> acquired_, rendered_;
    std::uint32_t frame_ = 0;
    HostBuffer capture_readback_;
    VkFence capture_fence_ = VK_NULL_HANDLE;
    VkExtent2D capture_extent_{};
    bool capture_ready_ = false;
    bool suboptimal_acquire_ = false;
    // SUBOPTIMAL solo obliga a recrear si la superficie cambio de tamano. Algunos drivers (NVIDIA
    // en laptops hibridas, al volver de minimizar) lo devuelven en cada cuadro con el mismo tamano;
    // recrear cada vez descartaba la mitad de los cuadros.
    bool surface_changed() const;
    std::uint64_t recreates_ = 0, acquire_out_of_date_ = 0, present_out_of_date_ = 0,
                  suboptimal_kept_ = 0, suboptimal_recreated_ = 0;
    bool held_[static_cast<unsigned>(Control::Count)]{};
    bool pressed_[static_cast<unsigned>(Control::Count)]{};
    std::string typed_;
    bool text_mode_ = false;    // 0.9.24: chat
    bool key_wait_release_[512]{};  // teclas apretadas al salir del chat: esperan a soltarse
    bool chat_t_free_ = true;   // T no es un boton del juego en el teclado
    int wheel_button_ = -1;     // 0.9.24: rueda de frases rapidas
    bool wheel_down_ = false, wheel_open_ = false, wheel_spoiled_ = false;
    std::uint64_t wheel_since_ns_ = 0;
    int wheel_dir_ = -1, wheel_result_ = -1;
    unsigned wheel_tap_polls_ = 0;
    bool wheel_type_ = false, wheel_south_was_ = false, wheel_hold_ = false;
    bool deck_ = false, screen_keyboard_ = false;  // 0.9.25
    bool drop_t_ = false;  // la T que abrio el chat no se escribe  // toque corto del boton de la rueda: llega al juego unos cuadros
    int mouse_x_ = -1, mouse_y_ = -1, mouse_wheel_ = 0;
    bool mouse_moved_ = false, mouse_click_[3] = {false, false, false};
    bool running_ = true;
    std::string error_;

    // One binding resolved to the codes SDL actually compares against.
    struct Resolved {
        BindSource source = BindSource::None;
        int code = 0;
        int sign = 1;
    };
    Bindings bindings_;
    Resolved key_[kPadControlCount]{};
    Resolved gpad_[kPadControlCount]{};
    Resolved key2_[kPadControlCount]{};
    Resolved gpad2_[kPadControlCount]{};
    bool pad_held_[kPadControlCount]{};
    bool pad_pressed_[kPadControlCount]{};
    float pad_value_[kPadControlCount]{};
    bool pad2_held_[kPadControlCount]{};
    bool pad2_pressed_[kPadControlCount]{};
    float pad2_value_[kPadControlCount]{};
    // How long each trigger has been held, for the ramp. In poll ticks rather than seconds, scaled
    // by the measured frame interval, so a fast host does not ramp faster than a slow one.
    float ramp_[kPadControlCount]{};
    float ramp2_[kPadControlCount]{};
    std::uint64_t last_poll_ns_ = 0;

    std::vector<SDL_Gamepad*> pads_;  // todos los mandos conectados
    std::array<SDL_Gamepad*, 2> player_pad_{};  // 0.9.25: el de P1 y el de P2 (PadSlots), o nullptr
    PadSlots slots_;
    std::string pad_notice_;
    std::vector<std::string> devices_;
    void refresh_devices(bool notify = false);
    void apply_slots(bool notify);
    VkPresentModeKHR choose_present_mode() const;

    bool capturing_ = false, captured_ = false, capture_cancelled_ = false;
    CaptureFilter capture_filter_ = CaptureFilter::Any;
    // Cambio de modo: cuantas veces, y cuanto duro la pausa desde la llamada a SDL hasta tener la
    // swapchain nueva. Se informa al cerrar.
    int settle_frames_ = 0;
    int post_frames_ = 0, smooth_frames_ = 0;  // fase posterior a la swapchain nueva
    std::uint64_t last_begin_ns_ = 0;
    double mode_post_ms_max_ = 0;
    std::uint64_t mode_post_slow_ = 0;  // cuadros de mas de 25 ms en esa fase
    std::uint64_t mode_start_ns_ = 0;
    std::uint64_t mode_changes_ = 0;
    double mode_sdl_ms_max_ = 0, mode_sdl_ms_sum_ = 0;
    double mode_swap_ms_max_ = 0, mode_swap_ms_sum_ = 0;
    double mode_total_ms_max_ = 0, mode_total_ms_sum_ = 0;
    std::uint64_t mode_swaps_ = 0;
    bool fullscreen_target_ = false;
    bool sync_window_ = false;
    bool escape_quits_ = true;
    unsigned menu_chord_ = 0;
    std::uint64_t quit_armed_ms_ = 0;
#ifdef KOFXI_WINDOWS_UI
    bool initial_fullscreen_ = false, block_return_ = false;
    bool hidden_ = false;
    int windowed_w_ = 0, windowed_h_ = 0;  // 9.13: tamano de la ventana al salir de pantalla completa
    std::uint32_t windowed_display_ = 0;
    bool wide_target_ = true, shape_pending_ = false;
    std::array<kofxi::desktop::ArcadeButtons, 2> arcade_buttons_{};
    bool desktop_button(SDL_Gamepad* g, int code) const;
    bool desktop_key(const bool* keys, int code) const;
#endif
    PresentMode wanted_present_ = PresentMode::Fifo;
    Binding capture_{};
};

// Where a player's bindings are kept when nothing else is asked for: the host's own per-user
// settings directory, so one layout follows them across every title rather than being written
// beside whichever game happened to be running. Empty when SDL cannot name such a place, which the
// caller should treat as "do not persist" rather than as a failure.
std::string default_bindings_path();

}  // namespace dream::render::vk
