// Generic launcher (WP2.6 acceptance, WP3.1): boots a translated title on the runtime without any
// graphics and reports what it did. Each game target compiles this file together with its emitted
// units; the per-game TOML says what to load.
//
//   <game>_boot --config games/crazytaxi/crazytaxi.toml [--stop-on-ta] [--max-frames N]
//               [--max-seconds S] [--report FILE]
//
// Exit code 0 when the run reached the requested stop (the first TA FIFO write with --stop-on-ta,
// otherwise the frame or time limit), 1 on a fault, 2 on a setup error.
#include <functional>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <csignal>
#include <cstdio>
#include <exception>
#include <cstdlib>
#include <cstring>

// 0.9.28: compilacion de medicion para la optimizacion guiada por perfil (KOFXI_PGO_GEN, solo con
// -fprofile-instr-generate): el perfil se escribe al empezar a cerrar o relanzar, antes de que un cierre forzado lo
// pierda.
#ifdef KOFXI_PGO_GEN
extern "C" int __llvm_profile_write_file(void);
void kofxi_pgo_write() {
    std::fprintf(stderr, "pgo: perfil escrito (%d)\n", __llvm_profile_write_file());
}
#else
void kofxi_pgo_write() {}
#endif
#if defined(__APPLE__) || defined(__linux__)
#include <execinfo.h>
#endif
#if defined(_WIN32)
// Optional native crash reporter: see kofxi_crash_filter below. Player builds are MSVC on Windows
// and there is no in-process handler by default, so an access violation in translated code was
// ending the process with only an exit code. windows.h is included here and nowhere else in this
// file so the guard is local to the reporter.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#endif
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#include "dream/runtime/aica/aica.h"
#include "dream/runtime/aica/rtc.h"
#include "dream/runtime/gdrom/disc.h"
#include "dream/runtime/hle/bios.h"
#include "dream/runtime/holly/g2dma.h"
#include "dream/runtime/holly/sysblock.h"
#include "dream/runtime/maple/maple.h"
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/pvr/core.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/dmac.h"
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/system.h"
#include "versus.h"
#include "host_sampler.h"
#include "kofxi_cheats.h"
#include "kofxi_restart.h"
#include "kofxi_net.h"
#include "kofxi_net_lobby.h"
#include "kofxi_portmap.h"
#include "kofxi_frameprof.h"
#include "kofxi_spectate.h"
#include "kofxi_http.h"
#include "kofxi_replay.h"
#include "kofxi_update.h"
#include "kofxi_combo.h"
#include "kofxi_framedata.h"
#include "kofxi_dummy.h"
#include <atomic>
#include <mutex>
#ifdef DREAM_DEV_INTERPRETER
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/devinterp/replay.h"
#endif
#include "dream/translator/config/game_config.h"

// --verificar-replays [CARPETA] (9.9b): reproduce todas las repeticiones a toda velocidad y sale con
// 0 si todas siguen iguales, 1 si alguna se separa.
static bool g_verify_replays = false;
static std::string g_verify_dir;
static int g_verify_exit = -1;

// KOF XI: defined in recomp/devices/register_devices.cpp (patches/0002).
void kofxi_register_devices(dream::System& sys);
void kofxi_watch_start(const void* addr, const char* name);
void kofxi_watch_report();
// true mientras el rollback re-simula cuadros ya jugados: no se dibuja, no suena y no se espera.
bool kofxi_rollback_resimulating();
// Juego en red (kofxi_net.cpp): que hacer mientras se espera al rival, y cuanto alargar el ritmo.
void kofxi_net_set_host_wait(std::function<void()> fn);
long long kofxi_net_take_pace_debt_ns();
bool kofxi_net_fast_forward();
bool kofxi_net_audio_muted();
// Prueba de lag interno (KOFXI_LAGTEST=1, fase 9.6): ve cada render, tambien los de la simulacion de prueba.
void kofxi_lagtest_render(const std::vector<std::uint32_t>& stream, const std::uint32_t* regs);
// Run-ahead sin red (fase 9.6, recomp/devices/kofxi_idle.cpp).
void kofxi_runahead_set(unsigned frames);
bool kofxi_runahead_active();      // los cuadros reales no se dibujan ni se presentan: lo hace la rafaga
int kofxi_runahead_render_mode();  // -1 sin run-ahead, 0 no dibujar este render, 1 dibujarlo
bool kofxi_runahead_take_present();  // presentar en este vblank (ultimo cuadro adelantado)
bool kofxi_runahead_real_vblank();   // vblank real sin rafaga desde el anterior: presentarlo normal (10.5)
void kofxi_runahead_tick(double work_ms);  // trabajo de un cuadro real con su rafaga (seguro automatico)

// 0.9.23: RUN-AHEAD AUTO y el seguro del sonido. Viven aqui (no en kofxi_idle.cpp) porque no son simulacion:
// solo deciden cuando pedir el run-ahead. AUTO empieza apagado y lo enciende cuando el PC demuestra margen (10 s
// seguidos con el trabajo de cada cuadro bajo 16 ms y bajo 5 ms en promedio: con la rafaga el trabajo es mas o
// menos el doble). Un corte de sonido con el run-ahead andando lo apaga dos minutos, en AUTO y en 1 FRAME.
namespace ra_auto {
unsigned user = 0;        // lo elegido en el menu: 0 OFF, 1 un cuadro, 2 AUTO
unsigned n = 0, over = 0, hold = 0;
double sum = 0;
bool said = false;
// 0.9.26.1: menu de TEST de la placa. Con run-ahead el reinicio que hace la placa para entrar al menu quedaba a
// 0.19x y la ventana en "No responde". Al pulsar TEST se apaga el run-ahead hasta pasar dos reinicios del juego
// (entrar al menu y salir de el); apply() lo cuenta, porque corre al empezar cada sesion.
unsigned test_block = 0;
bool test_seen = false;  // TEST ya visto en esta sesion (para no repetir)
inline void board_test() {
    if (test_seen) return;
    test_seen = true;
    test_block = 2;
    kofxi_runahead_set(0);
    std::fprintf(stderr, "kofxi run-ahead: TEST de la placa; apagado hasta salir del menu de TEST\n");
}
inline void apply(unsigned setting) {
    user = std::min(setting, 2u);
    n = over = hold = 0;
    sum = 0;
    if (test_block) {
        kofxi_runahead_set(0);
        return;
    }
    kofxi_runahead_set(user == 1 ? 1u : 0u);
}
// Al empezar cada sesion del juego (tambien tras un reinicio dentro del proceso).
inline void new_session(unsigned setting) {
    test_seen = false;
    if (test_block && --test_block == 0) std::fprintf(stderr, "kofxi run-ahead: fuera del menu de TEST; vuelve el ajuste\n");
    apply(setting);
}
inline void tick(double work_ms) {
    if (work_ms > 200.0) return;  // pausa (menu, ventana movida)
    if (test_block) return;
    if (hold > 0) {
        if (--hold == 0 && user == 1 && !test_block) kofxi_runahead_set(1);
        return;
    }
    if (user != 2 || kofxi_runahead_active()) return;
    ++n;
    sum += work_ms;
    if (work_ms > 16.0) ++over;
    if (n < 600) return;
    const double avg = sum / n;
    if (avg < 5.0 && over == 0) {
        kofxi_runahead_set(1);
        std::fprintf(stderr, "kofxi run-ahead AUTO: se enciende (trabajo por cuadro prom %.1f ms)\n", avg);
    } else if (!said) {
        said = true;
        std::fprintf(stderr, "kofxi run-ahead AUTO: sigue apagado (trabajo por cuadro prom %.1f ms, %u sobre 16 ms)\n", avg, over);
    }
    n = over = 0;
    sum = 0;
}
inline void audio_short() {
    if (!kofxi_runahead_active()) return;
    kofxi_runahead_set(0);
    hold = 7200;  // dos minutos
    n = over = 0;
    sum = 0;
    std::fprintf(stderr, "kofxi run-ahead: corte de sonido; se apaga dos minutos\n");
}
}  // namespace ra_auto
// Opt-in direct fight entry, run at the vblank boundary (register_devices.cpp).
void kofxi_direct_entry_vblank(dream::System& sys);
// State hashes are sampled synchronously at the VBlank-out boundary.
void kofxi_state_hash_vblank(dream::System& sys);
void kofxi_start_mode(unsigned mode, const unsigned* six_characters);
// KOF XI: defined in recomp/devices/register_devices.cpp (patches/0004); replaces maple.attach(0, pad).
void kofxi_attach_input(dream::System& sys, dream::maple::Bus& maple,
                        std::unique_ptr<dream::maple::Controller> pad);
#ifdef DREAM_WITH_AUDIO
#include "dream/audio/sink.h"
#endif
#include "kofxi_crash.h"  // 0.9.19 / 0.9.24: tambien sin ventana (print_guest_backtrace, salida)
#include "kofxi_names.h"
#include "kofxi_input_audit.h"
#include "kofxi_sdk.h"
#include "kofxi_sdk_loads.h"
#ifdef DREAM_WITH_RENDERER
#include <thread>
#include <SDL3/SDL.h>

#include "dream/render/background.h"
#include "dream/render/display_list.h"
#include "dream/render/framebuffer.h"
#include "dream/render/input_menu.h"
#include "dream/render/socd.h"
#include "dream/render/overlay.h"
#include "dream/render/screen_layout.h"
#include "dream/render/vk/offscreen.h"
#include "dream/render/vk/present.h"
#include "dream/render/vk/renderer.h"
#include "dream/render/vk/window.h"
#ifdef KOFXI_WINDOWS_UI
#include "player_display.h"
#include "portable_profile.h"
#include "portable_win.h"

#endif

// 0.9.28: el rectangulo con algun pixel no transparente de una capa premultiplicada (alfa en el byte alto);
// vacio si no hay nada. Se calcula solo al subir la capa (cuando cambia lo que muestra).
static VkRect2D layer_box(const std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
    std::uint32_t x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (std::uint32_t y = 0; y < h; ++y) {
        const std::uint32_t* row = px + static_cast<std::size_t>(y) * w;
        std::uint32_t first = w, last = 0;
        for (std::uint32_t x = 0; x < w; ++x)
            if (row[x]) { first = x; break; }
        if (first == w) continue;
        for (std::uint32_t x = w; x-- > first;)
            if (row[x]) { last = x; break; }
        x0 = std::min(x0, first);
        x1 = std::max(x1, last + 1);
        if (y0 == h) y0 = y;
        y1 = y + 1;
    }
    if (x1 <= x0 || y1 <= y0) return VkRect2D{{0, 0}, {0, 0}};
    return VkRect2D{{static_cast<std::int32_t>(x0), static_cast<std::int32_t>(y0)}, {x1 - x0, y1 - y0}};
}

#endif

namespace {

// Volumen general del host (0 a 10), lo fija el menu SYSTEM; solo afecta a lo que suena por el dispositivo.
[[maybe_unused]] static unsigned g_master_volume = 10;
// Mute rapido (F9 en la ventana): no cambia el volumen guardado.
[[maybe_unused]] static bool g_host_muted = false;
// 9.13 (como el port PS2): TRAINING > PAUSE (F10) y ONE FRAME ON (F12), solo sin red. Con la pausa puesta el juego
// no avanza; cada paso deja pasar un cuadro.
static bool g_train_paused = false;
static unsigned g_train_steps = 0;
// F5 / F8: guardar el punto / volver a el (lo mismo que mantener o tocar TRAINING POINT); se cumple en el vblank.
static bool g_point_save_req = false, g_point_load_req = false;
// Aviso corto arriba del cuadro (2 s) al cambiar algo con una tecla F, como en el port PS2.
static std::string g_note_text;
static std::chrono::steady_clock::time_point g_note_until{};
static void show_note(std::string text, int ms = 2000) {
    g_note_text = std::move(text);
    g_note_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
}
// El dispositivo de audio de la sesion, para pausarlo limpio durante un cambio de pantalla
// completa (la ventana vive en Live y el audio en main).
#ifdef DREAM_WITH_AUDIO
[[maybe_unused]] static dream::audio::Sink* g_live_sink = nullptr;
#endif

struct StopRun {
    const char* why;
};

#ifdef _WIN32
// Native crash reporter, installed only when DREAM_CRASH_REPORT names a file. It writes a minidump
// there and prints the exception code, the faulting address and the return addresses of the
// faulting stack as module-relative RVAs. Every translated guest function is a real C++ function
// (`fn_<address>`), so symbolising those RVAs against the matching kofxi_boot.map names the guest
// call chain even though the guest PC in the SH-4 context is only refreshed at interrupt checks.
// Read-only and off by default: no code runs and no guest or host state changes while the run is
// healthy, so this cannot affect a measurement or a comparison.
std::uint64_t kofxi_module_rva(const void* p) {
    const auto base = reinterpret_cast<std::uintptr_t>(::GetModuleHandleW(nullptr));
    const auto addr = reinterpret_cast<std::uintptr_t>(p);
    return static_cast<std::uint64_t>(addr - base);
}

// Basename of the module that owns `p`, or "?" when the address is not in a loaded image. The
// topmost faulting PC is often in a system DLL (the graphics driver, SDL), which no map file can
// name, so the reporter has to say which image it fell in.
const char* kofxi_module_name(const void* p, char* out, std::size_t n) {
    HMODULE mod = nullptr;
    if (!::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                  GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              static_cast<LPCSTR>(p), &mod) ||
        !mod)
        return "?";
    char full[MAX_PATH] = {};
    if (!::GetModuleFileNameA(mod, full, MAX_PATH))
        return "?";
    const char* slash = std::strrchr(full, '\\');
    std::snprintf(out, n, "%s", slash ? slash + 1 : full);
    return out;
}

LONG WINAPI kofxi_crash_filter(EXCEPTION_POINTERS* info) {
    const char* path = std::getenv("DREAM_CRASH_REPORT");
    if (!path || !*path)
        return EXCEPTION_CONTINUE_SEARCH;
    const EXCEPTION_RECORD* er = info->ExceptionRecord;
    {
        char mod[MAX_PATH] = {};
        std::fprintf(stderr, "crash: code=0x%08lx module=%s rva=0x%llx thread=%lu\n",
                     static_cast<unsigned long>(er->ExceptionCode),
                     kofxi_module_name(er->ExceptionAddress, mod, sizeof mod),
                     static_cast<unsigned long long>(kofxi_module_rva(er->ExceptionAddress)),
                     static_cast<unsigned long>(::GetCurrentThreadId()));
    }
    if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2) {
        const auto fault = static_cast<std::uintptr_t>(er->ExceptionInformation[1]);
        std::fprintf(stderr, "crash: access %s at 0x%llx rva=0x%llx\n",
                     er->ExceptionInformation[0] ? "write" : "read",
                     static_cast<unsigned long long>(fault),
                     static_cast<unsigned long long>(kofxi_module_rva(
                         reinterpret_cast<const void*>(fault))));
    }
    // The general-purpose registers and the top of the faulting thread's stack. A fault inside a
    // leaf helper (memcpy, strlen, ...) leaves the caller's arguments in the registers or in the
    // caller's frame, which is all a post-mortem needs to tell a wild pointer from an over-long
    // count. Read-only, and the stack it reads belongs to the faulting thread.
    {
        const CONTEXT& c = *info->ContextRecord;
        std::fprintf(stderr,
                     "crash: rip=%llx rsp=%llx rbp=%llx rax=%llx rbx=%llx rcx=%llx rdx=%llx\n",
                     c.Rip, c.Rsp, c.Rbp, c.Rax, c.Rbx, c.Rcx, c.Rdx);
        std::fprintf(stderr, "crash: rsi=%llx rdi=%llx r8=%llx r9=%llx r10=%llx r11=%llx\n",
                     c.Rsi, c.Rdi, c.R8, c.R9, c.R10, c.R11);
        std::fprintf(stderr, "crash: r12=%llx r13=%llx r14=%llx r15=%llx\n", c.R12, c.R13, c.R14,
                     c.R15);
        std::fprintf(stderr, "crash: stack:\n");
        const auto* sp = reinterpret_cast<const unsigned long long*>(
            static_cast<std::uintptr_t>(c.Rsp));
        for (unsigned i = 0; i < 24; ++i)
            std::fprintf(stderr, "  [rsp+%02x] %016llx\n", i * 8, sp[i]);
    }
    HANDLE h = ::CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                             nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION mei{};
        mei.ThreadId = ::GetCurrentThreadId();
        mei.ExceptionPointers = info;
        mei.ClientPointers = FALSE;
        ::MiniDumpWriteDump(::GetCurrentProcess(), ::GetCurrentProcessId(), h,
                            static_cast<MINIDUMP_TYPE>(MiniDumpNormal | MiniDumpWithDataSegs |
                                                       MiniDumpWithHandleData |
                                                       MiniDumpWithThreadInfo),
                            &mei, nullptr, nullptr);
        ::CloseHandle(h);
        std::fprintf(stderr, "crash: minidump %s\n", path);
    } else {
        std::fprintf(stderr, "crash: cannot write minidump %s (err %lu)\n", path,
                     static_cast<unsigned long>(::GetLastError()));
    }
    // 0.9.24: la pila se recorre una vez y sirve para crash.txt (funciones del juego con su nombre del SDK) y para
    // la lista de abajo en startup.log.
    const HANDLE proc = ::GetCurrentProcess();
    const HANDLE thread = ::GetCurrentThread();
    ::SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    ::SymInitialize(proc, nullptr, TRUE);
    void* pcs[48] = {};
    int npcs = 0;
    {
        CONTEXT wctx = *info->ContextRecord;
        STACKFRAME64 wf{};
        wf.AddrPC.Offset = wctx.Rip;
        wf.AddrPC.Mode = AddrModeFlat;
        wf.AddrFrame.Offset = wctx.Rbp;
        wf.AddrFrame.Mode = AddrModeFlat;
        wf.AddrStack.Offset = wctx.Rsp;
        wf.AddrStack.Mode = AddrModeFlat;
        while (npcs < 48 && ::StackWalk64(IMAGE_FILE_MACHINE_AMD64, proc, thread, &wf, &wctx, nullptr,
                                          ::SymFunctionTableAccess64, ::SymGetModuleBase64, nullptr) &&
               wf.AddrPC.Offset)
            pcs[npcs++] = reinterpret_cast<void*>(static_cast<std::uintptr_t>(wf.AddrPC.Offset));
    }
    {   // 0.9.19: logs\\crash.txt, con lo mismo que en Linux y macOS (version, escena e inputs de la sesion).
        char mod[MAX_PATH] = {};
        char what[256];
        std::snprintf(what, sizeof what, "exception 0x%08lx in %s+0x%llx",
                      static_cast<unsigned long>(er->ExceptionCode),
                      kofxi_module_name(er->ExceptionAddress, mod, sizeof mod),
                      static_cast<unsigned long long>(kofxi_module_rva(er->ExceptionAddress)));
        HANDLE t = ::CreateFileA("logs\\crash.txt", GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
        if (t != INVALID_HANDLE_VALUE) {
            kofxi::crash_write_report(
                [](const char* text, std::size_t size, void* c) {
                    DWORD done = 0;
                    ::WriteFile(*static_cast<HANDLE*>(c), text, static_cast<DWORD>(size), &done, nullptr);
                },
                &t, what, pcs, npcs);
            const char tail[] = "\nThe native stack is in logs\\startup.log and logs\\crash.dmp.\n";
            DWORD done = 0;
            ::WriteFile(t, tail, sizeof tail - 1, &done, nullptr);
            ::CloseHandle(t);
            std::fprintf(stderr, "crash: details in logs\\crash.txt\n");
        }
    }
    std::fprintf(stderr, "crash: stack (rva [, symbol] [, game function]):\n");
    for (int i = 0; i < npcs; ++i) {
        const DWORD64 pc = static_cast<DWORD64>(reinterpret_cast<std::uintptr_t>(pcs[i]));
        char gname[192] = {};
        if (const std::uint32_t g = kofxi::guest_from_host(pcs[i])) {
            gname[0] = ' ';
            gname[1] = ' ';
            kofxi::format_guest_name(g, gname + 2, sizeof gname - 2);
        }
        struct {
            SYMBOL_INFO info;
            char buf[512];
        } sym{};
        sym.info.SizeOfStruct = sizeof(SYMBOL_INFO);
        sym.info.MaxNameLen = sizeof(sym.buf);
        DWORD64 disp = 0;
        char mod[MAX_PATH] = {};
        const auto rva = static_cast<unsigned long long>(kofxi_module_rva(
            reinterpret_cast<const void*>(static_cast<std::uintptr_t>(pc))));
        kofxi_module_name(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(pc)), mod,
                          sizeof mod);
        if (::SymFromAddr(proc, pc, &disp, &sym.info))
            std::fprintf(stderr, "  %s rva=0x%llx %s+0x%llx%s\n", mod, rva, sym.info.Name,
                         static_cast<unsigned long long>(disp), gname);
        else if ((_stricmp(mod, "KOFXI.exe") == 0 || _stricmp(mod, "kofxi_boot.exe") == 0))
            std::fprintf(stderr, "  %s rva=0x%llx%s\n", mod, rva, gname);
        else {
            const auto mbase = reinterpret_cast<std::uintptr_t>(::GetModuleHandleA(mod));
            const auto off = static_cast<std::uintptr_t>(pc) - mbase;
            std::fprintf(stderr, "  %s +0x%llx\n", mod,
                         static_cast<unsigned long long>(off));
        }
    }
    std::fflush(stderr);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Vigilante de bloqueos (fase 10.5). Si el hilo principal deja de avanzar 5 s (la ventana queda en "No
// responde"), se detiene un instante, se anota su pila en startup.log con las direcciones relativas
// al EXE (se traducen a funciones con el EXE de la misma version) y sigue. Una vez por bloqueo.
extern std::atomic<std::uint64_t> g_kofxi_heartbeat;
void kofxi_print_thread_stack(HANDLE thread, CONTEXT ctx) {
    static bool sym_ready = false;
    const HANDLE proc = ::GetCurrentProcess();
    if (!sym_ready) {
        ::SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
        ::SymInitialize(proc, nullptr, TRUE);
        sym_ready = true;
    }
    STACKFRAME64 frame{};
    frame.AddrPC.Offset = ctx.Rip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = ctx.Rbp;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Offset = ctx.Rsp;
    frame.AddrStack.Mode = AddrModeFlat;
    for (unsigned i = 0; i < 40; ++i) {
        if (!::StackWalk64(IMAGE_FILE_MACHINE_AMD64, proc, thread, &frame, &ctx, nullptr,
                           ::SymFunctionTableAccess64, ::SymGetModuleBase64, nullptr))
            break;
        const DWORD64 pc = frame.AddrPC.Offset;
        if (!pc) break;
        char mod[MAX_PATH] = {};
        const void* at = reinterpret_cast<const void*>(static_cast<std::uintptr_t>(pc));
        kofxi_module_name(at, mod, sizeof mod);
        char gname[192] = {};  // 0.9.24: la funcion del juego, con su nombre del SDK si lo tiene
        if (const std::uint32_t g = kofxi::guest_from_host(at)) {
            gname[0] = ' ';
            gname[1] = ' ';
            kofxi::format_guest_name(g, gname + 2, sizeof gname - 2);
        }
        if ((_stricmp(mod, "KOFXI.exe") == 0 || _stricmp(mod, "kofxi_boot.exe") == 0))
            std::fprintf(stderr, "  %s rva=0x%llx%s\n", mod, static_cast<unsigned long long>(kofxi_module_rva(at)),
                         gname);
        else {
            const auto mbase = reinterpret_cast<std::uintptr_t>(::GetModuleHandleA(mod));
            std::fprintf(stderr, "  %s +0x%llx\n", mod,
                         static_cast<unsigned long long>(static_cast<std::uintptr_t>(pc) - mbase));
        }
    }
}
// 0.9.14 (issue #5): tope para el cierre. Con la GPU detenida (un cuadro no termino en un segundo) no se
// espera nada; si no, hay 4 s para liberar todo. Pasado eso, se termina el proceso.
void kofxi_force_exit(int rc, const char* why) {
    kofxi_pgo_write();
    std::fprintf(stderr, "salida: %s; cierre forzado para no dejar el juego colgado\n", why);
    std::fflush(stderr);
    std::fflush(stdout);
    ::TerminateProcess(::GetCurrentProcess(), static_cast<UINT>(rc));
}
void kofxi_arm_exit_watchdog(int rc) {
    kofxi_pgo_write();
#ifdef DREAM_WITH_RENDERER
    if (dream::render::vk::gpu_stalled()) kofxi_force_exit(rc, "la GPU no respondia");
#endif
    std::thread([rc] {
        std::this_thread::sleep_for(std::chrono::seconds(4));
        kofxi_force_exit(rc, "liberar la ventana y la GPU tardo mas de 4 s");
    }).detach();
}
void kofxi_start_hang_watchdog() {
    static bool started = false;
    if (started) return;
    started = true;
    HANDLE main_thread = nullptr;
    if (!::DuplicateHandle(::GetCurrentProcess(), ::GetCurrentThread(), ::GetCurrentProcess(), &main_thread,
                           THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0))
        return;
    std::thread([main_thread] {
        std::uint64_t last = 0;
        unsigned still = 0;
        bool reported = false;
        for (;;) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const std::uint64_t now = g_kofxi_heartbeat.load(std::memory_order_relaxed);
            if (now != last || now == 0) {  // avanza (o aun no arranca el juego)
                if (reported && now != last)
                    std::fprintf(stderr, "bloqueo: el juego volvio a avanzar tras %u s\n", still);
                last = now;
                still = 0;
                reported = false;
                continue;
            }
            if (++still < 5 || reported) continue;
            reported = true;
            std::fprintf(stderr, "bloqueo: el juego no avanza hace 5 s (si estabas moviendo la ventana, es normal). "
                                 "Pila del hilo principal:\n");
            if (::SuspendThread(main_thread) != static_cast<DWORD>(-1)) {
                CONTEXT ctx{};
                ctx.ContextFlags = CONTEXT_FULL;
                if (::GetThreadContext(main_thread, &ctx)) kofxi_print_thread_stack(main_thread, ctx);
                ::ResumeThread(main_thread);
            }
            std::fflush(stderr);
        }
    }).detach();
}
// (fin de la parte solo de Windows)
#else
// Mac y Linux: el mismo tope para el cierre (issue #5), con _exit en vez de TerminateProcess.
void kofxi_force_exit(int rc, const char* why) {
    kofxi_pgo_write();
    std::fprintf(stderr, "salida: %s; cierre forzado para no dejar el juego colgado\n", why);
    std::fflush(stderr);
    std::fflush(stdout);
    std::_Exit(rc);
}
void kofxi_arm_exit_watchdog(int rc) {
    kofxi_pgo_write();
#ifdef DREAM_WITH_RENDERER
    if (dream::render::vk::gpu_stalled()) kofxi_force_exit(rc, "la GPU no respondia");
#endif
    std::thread([rc] {
        std::this_thread::sleep_for(std::chrono::seconds(4));
        kofxi_force_exit(rc, "liberar la ventana y la GPU tardo mas de 4 s");
    }).detach();
}
#endif

// A saved choice must never override what the caller put in the environment: a script or a
// launcher that sets a variable is stating an intent for this run, while the settings file states
// one for the next.
#ifdef DREAM_WITH_RENDERER
// The system screen's file. Plain key=value, one per line, next to the bindings: small enough to
// read with the same eyes and no parser worth a dependency. Unknown keys are ignored so a newer
// build can add one without breaking an older settings file.
// Servidor de partidas por internet (fase 10.2): "net_server=" en la seccion del sistema del TOML.
// Vacio: el que trae el juego (kofxi_net_lobby.cpp); "off" lo desactiva.
std::string g_net_server;

// Latido del bucle principal (fase 10.5): sube en cada lectura de controles y en cada presentacion. Si
// deja de subir, el vigilante (Windows) anota donde quedo detenido el hilo principal.
std::atomic<std::uint64_t> g_kofxi_heartbeat{0};

// Version del juego (fase 10.5): la pone recomp/CMakeLists.txt. Se ve en la portada del menu F2.
#ifndef KOFXI_VERSION
#define KOFXI_VERSION "dev"
#endif

// Aviso de version nueva: una consulta a GitHub en segundo plano al abrir el juego (solo lee el nombre
// de la ultima version publicada). KOFXI_UPDATE_CHECK=0 la desactiva. Vacio: no hay nada mas nuevo.
std::mutex g_update_mutex;
std::string g_update_newer;
KofxiUpdateInfo g_update_info;  // 9.9.1: adjuntos del release para actualizar desde el menu
std::atomic<bool> g_update_done{false};
std::atomic<bool> g_update_started{false};  // 0.9.24: el hilo de la consulta llego a arrancar
// Instalacion en curso (9.9.1): estado para el menu, protegido por g_update_mutex.
struct UpdateRun {
    bool busy = false, done = false, failed = false;
    std::string line;
} g_update_run;

// "0.9.10" > "0.9.9": se comparan los numeros uno a uno.
bool version_newer(const std::string& a, const std::string& b) {
    auto parts = [](const std::string& v) {
        std::vector<int> out;
        int n = -1;
        for (char c : v) {
            if (c >= '0' && c <= '9') n = (n < 0 ? 0 : n) * 10 + (c - '0');
            else if (c == '.') { out.push_back(n < 0 ? 0 : n); n = -1; }
            else if (n >= 0) break;
        }
        if (n >= 0) out.push_back(n);
        return out;
    };
    // Desde la 0.9.13 las versiones van como 0.9.x hasta la 1.0.0. Las de antes (8.x y 9.x, hasta la 9.12.1) se leen
    // como 0.8.x / 0.9.x, asi una 0.9.13 no se cree mas vieja que una 9.12.1 y la 1.0.0 queda sobre todas.
    auto normal = [](std::vector<int> v) {
        if (!v.empty() && (v[0] == 8 || v[0] == 9)) v.insert(v.begin(), 0);
        return v;
    };
    const auto x = normal(parts(a)), y = normal(parts(b));
    if (x.empty() || y.empty()) return false;
    for (std::size_t i = 0; i < std::max(x.size(), y.size()); ++i) {
        const int p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
        if (p != q) return p > q;
    }
    return false;
}

void start_update_check() {
    const char* off = std::getenv("KOFXI_UPDATE_CHECK");
    const char* restarts = std::getenv("KOFXI_RESTART_COUNT");
    if ((off && std::string(off) == "0") || (restarts && std::atoi(restarts) > 0) ||
        std::string(KOFXI_VERSION) == "dev") {
        g_update_done = true;
        return;
    }
    g_update_started = true;
    std::thread([] {
        KofxiHttpResult r;
        std::string newer;
        KofxiUpdateInfo info;
        // KOFXI_UPDATE_PRERELEASE=1 (solo para probar la actualizacion): tambien los pre-release.
        const char* pre = std::getenv("KOFXI_UPDATE_PRERELEASE");
        const bool any = pre && std::string(pre) == "1";
        const std::string url = any ? "https://api.github.com/repos/LetramChi/kofxi-port/releases?per_page=1"
                                    : "https://api.github.com/repos/LetramChi/kofxi-port/releases/latest";
        if (kofxi_http("GET", url, "", r, 6000) && r.status == 200) {
            if (kofxi_update_parse_release(r.body, info)) {
                const std::string& tag = info.version;
                std::printf("version: esta %s, ultima publicada %s%s%s\n", KOFXI_VERSION, tag.c_str(),
                            any ? " (incluye pre-release)" : "",
                            info.installable() ? "" : " (sin zip o SHA256.txt: solo descarga a mano)");
                if (version_newer(tag, KOFXI_VERSION)) newer = tag;
            }
        } else {
            std::printf("version: no se pudo consultar GitHub (%s)\n",
                        r.error.empty() ? std::to_string(r.status).c_str() : r.error.c_str());
        }
        {
            std::lock_guard<std::mutex> lock(g_update_mutex);
            g_update_newer = newer;
            g_update_info = info;
        }
        g_update_done = true;
    }).detach();
}

// 9.9.1: descarga e instala en otro hilo; el menu muestra el progreso y, al terminar, el bucle
// principal relanza el juego (el exe nuevo ya esta en su lugar).
void start_update_install() {
    KofxiUpdateInfo info;
    {
        std::lock_guard<std::mutex> lock(g_update_mutex);
        if (g_update_run.busy) return;
        info = g_update_info;
        g_update_run = UpdateRun{};
        g_update_run.busy = true;
        g_update_run.line = "STARTING THE UPDATE...";
    }
    std::thread([info] {
        std::string error;
        std::error_code ec;
        const bool ok = kofxi_update_install(info, std::filesystem::current_path(ec), [](int, const std::string& line) {
            std::lock_guard<std::mutex> lock(g_update_mutex);
            g_update_run.line = line;
        }, error);
        std::lock_guard<std::mutex> lock(g_update_mutex);
        g_update_run.busy = false;
        g_update_run.done = ok;
        g_update_run.failed = !ok;
        g_update_run.line = ok ? "UPDATED. RESTARTING..." : "UPDATE FAILED: " + error;
        std::fprintf(stderr, "actualizacion: %s\n", ok ? "lista, se relanza el juego" : "fallo");
    }).detach();
}

// Lo escrito en HOST IP / CODE es un codigo de internet si son 6 letras y numeros sin puntos (con o
// sin guion); si no, es una IP.
std::string match_code_of(const std::string& text) {
    std::string code;
    bool letter = false;
    for (char c : text) {
        if (c == '-' || c == ' ') continue;
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (c >= 'A' && c <= 'Z') letter = true;
        else if (c < '0' || c > '9') return {};
        code += c;
    }
    return code.size() == 6 && letter ? code : std::string();
}

// 0.9.18: Steam Deck (SteamDeck=1 lo pone Steam; el fabricante de la placa es Valve).
bool is_steam_deck() {
    if (const char* e = std::getenv("SteamDeck"); e && std::string(e) == "1") return true;
#ifdef __linux__
    std::ifstream vendor("/sys/class/dmi/id/sys_vendor");
    std::string v;
    if (std::getline(vendor, v) && v.rfind("Valve", 0) == 0) return true;
#endif
    return false;
}

dream::render::SystemSettings load_settings(const std::string& path) {
    dream::render::SystemSettings s{};
    bool legacy_judge_p1 = false;
    bool deck_menu_done = false;
    std::ifstream file;
    std::istringstream profile;
#ifdef KOFXI_WINDOWS_UI
    const bool unified = std::filesystem::path(path).extension() == ".toml";
    if (unified) profile.str(kofxi::desktop::profile_text(path, kofxi::desktop::ProfilePart::system));
    else
#endif
        file.open(path);
    std::istream& in = file.is_open() ? static_cast<std::istream&>(file) : profile;
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        std::string key = line.substr(0, eq), value = line.substr(eq + 1);
        while (!key.empty() && (key.back() == '\r' || key.back() == ' '))
            key.pop_back();
        while (!value.empty() && (value.back() == '\r' || value.back() == ' '))
            value.pop_back();
        if (key == "scale")
            s.scale = std::clamp(static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10)),
                                 1u, 3u);
        else if (key == "filter")
        {
            s.smooth = value == "smooth";
            s.sharp_plus = value == "sharp+";
            s.crt = value == "crt";
        }
        else if (key == "textures")
            s.bilinear = value != "point";
        else if (key == "present")
            s.present = value == "immediate" ? 1u : value == "mailbox" ? 2u : 0u;
        else if (key == "fps")
            s.show_fps = value == "on";
        else if (key == "low_latency")
            s.low_latency = value != "off";
        else if (key == "run_ahead")
            s.run_ahead = value == "auto" ? 2u  // 0.9.23
                                            : static_cast<unsigned>(std::clamp(std::atoi(value.c_str()), 0, 1));  // 9.8: 2 pasa a 1
        else if (key == "gpu")
            s.gpu = value == "integrated" ? 1u : value == "dedicated" ? 2u : 0u;
        else if (key == "overlay") {
            s.overlay = value == "on";
            s.overlay_set = true;
        }
        else if (key == "window")
            s.window_wide = value != "4:3";  // 9.9.3: 16:9 por defecto
        else if (key == "overlay_image")
            s.overlay_image = value == "default" ? std::string() : value;  // 9.13
        else if (key == "overlay_labels")
            s.overlay_labels = value != "off";
        else if (key == "volume")
            s.master_volume = static_cast<unsigned>(std::min(10ul, std::strtoul(value.c_str(), nullptr, 10)));
        else if (key == "cheat_p1_health")
            s.cheat_health[0] = value == "on";
        else if (key == "cheat_p2_health")
            s.cheat_health[1] = value == "on";
        else if (key == "cheat_p1_super")
            s.cheat_super[0] = value == "on";
        else if (key == "cheat_p2_super")
            s.cheat_super[1] = value == "on";
        else if (key == "cheat_p1_tag")
            s.cheat_tag[0] = value == "on";
        else if (key == "cheat_p2_tag")
            s.cheat_tag[1] = value == "on";
        else if (key == "cheat_p2_ko")
            s.cheat_p2_ko = value == "on";
        else if (key == "menu_button_deck")
            deck_menu_done = value == "1";
        else if (key == "socd")
            s.socd = value == "up_priority" ? 1u : value == "last_input" ? 2u : value == "off" ? 3u : 0u;
        else if (key == "menu_button")
            s.menu_button = value == "select_rb" ? 1u : value == "select_start" ? 2u : 0u;
        else if (key == "cheat_judge")
            s.cheat_judge = static_cast<unsigned>(std::min(3ul, std::strtoul(value.c_str(), nullptr, 10)));
        else if (key == "cheat_judge_p1")  // clave antigua: equivale a P1 WIN
            legacy_judge_p1 = value == "on";
        else if (key == "cheat_round_time")
            s.cheat_round_time = static_cast<unsigned>(std::min(99ul, std::strtoul(value.c_str(), nullptr, 10)));
        else if (key == "cheat_p1_ko")
            s.cheat_p1_ko = value == "on";
        else if (key == "unlock_bosses")
            s.unlock_bosses = value == "on";
        else if (key == "free_play")  // 0.9.24
            s.free_play = value == "on";
        else if (key == "cheat_vs_limit")
            s.cheat_vs_limit = static_cast<unsigned>(std::min(5ul, std::strtoul(value.c_str(), nullptr, 10)));
        else if (key == "cheat_stage")
            s.cheat_stage = static_cast<unsigned>(std::min(9ul, std::strtoul(value.c_str(), nullptr, 10)));
        else if (key == "same_chars")
            s.same_chars = value == "on";
        else if (key == "cheat_time_stop")
            s.cheat_time_stop = value == "on";
        else if (key == "cheat_select_free")
            s.cheat_select_free = value == "on";
        else if (key == "cheat_ldm_any")
            s.cheat_ldm_any = value == "on";
        else if (key == "cheat_cpu_stop")
            s.cheat_cpu_stop = value == "on";
        else if (key == "net_mode") {
            s.net_host = value != "join" && value != "watch";
            s.net_watch = value == "watch";
        }
        else if (key == "net_address") {
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            s.net_address = v.substr(0, 21);
        } else if (key == "net_delay") {
            s.net_delay = value == "auto"       ? dream::render::kNetDelayAuto
                          : value == "auto_low" ? dream::render::kNetDelayAutoLow
                                                : static_cast<unsigned>(std::min(6ul, std::strtoul(value.c_str(), nullptr, 10)));
        } else if (key == "net_recent") {
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            s.net_recent.clear();
            s.net_recent_names.clear();
            std::size_t at = 0;
            while (at <= v.size() && s.net_recent.size() < 5) {
                std::size_t comma = v.find(',', at);
                if (comma == std::string::npos) comma = v.size();
                // "ip|NOMBRE" desde la fase 9.4 (antes solo la IP).
                std::string ip = v.substr(at, comma - at), who;
                if (const auto bar = ip.find('|'); bar != std::string::npos) {
                    who = kofxi_net_clean_name(ip.substr(bar + 1));
                    ip = ip.substr(0, bar);
                }
                ip = ip.substr(0, 21);
                if (!ip.empty()) {
                    s.net_recent.push_back(ip);
                    s.net_recent_names.push_back(who);
                }
                at = comma + 1;
            }
        } else if (key == "net_names") {
            s.net_show_names = value == "on";
        } else if (key == "net_score") {
            s.net_show_score = value == "on";
        } else if (key == "combo_damage") {
            (void)value;  // 9.9.3: el dano del combo es parte del juego; ya no se apaga
        } else if (key == "save_replays") {
            s.save_replays = value != "off";
        } else if (key == "show_watchers") {
            s.show_watchers = value != "off";
        } else if (key == "stream_files") {
            s.stream_files = value == "on";
        } else if (key == "replay_info") {
            s.replay_info = value != "off";
        } else if (key == "input_history") {
            s.input_history = value != "off";
        } else if (key == "frame_meter") {
            s.frame_meter = value == "on";
        } else if (key == "meter_position") {
            s.meter_top = value == "top";
        } else if (key == "hitboxes") {
            s.hitboxes = value == "on";
        } else if (key == "hitbox_sync") {
            s.hitbox_sync = value != "off";
        } else if (key == "dummy" || key == "dummy_guard" || key == "dummy_guard_type" || key == "dummy_stance") {
            const unsigned v = static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10));
            if (key == "dummy") s.dummy_side = std::min(v, 3u);
            else if (key == "dummy_guard") s.dummy_guard = std::min(v, 3u);
            else if (key == "dummy_guard_type") s.dummy_guard_type = std::min(v, 1u);
            else s.dummy_stance = std::min(v, 4u);
        } else if (key == "dummy_swap") {
            s.dummy_swap = value == "on";
        } else if (key == "rec_slot" || key == "rec_playback" || key == "rec_reversal" || key == "rec_type" ||
                   key == "rec_countdown" || key == "rec_align") {
            const unsigned v = static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10));
            if (key == "rec_slot") s.rec_slot = std::min(v, 3u);
            else if (key == "rec_playback") s.rec_playback = std::min(v, 3u);
            else if (key == "rec_reversal") s.rec_reversal = std::min(v, 4u);
            else if (key == "rec_type") s.rec_type = std::min(v, 1u);
            else if (key == "rec_align") s.rec_align = std::min(v, 1u);
            else s.rec_countdown = std::min(v, 5u);
        } else if (key == "take_side" || key == "take_other") {
            const unsigned v = static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10));
            if (key == "take_side") s.take_side = std::min(v, 1u);
            else s.take_other = std::min(v, 2u);
        } else if (key == "rec_offset") {
            s.rec_offset = std::clamp(static_cast<int>(std::strtol(value.c_str(), nullptr, 10)), -5, 5);
        } else if (key == "rec_hotkey") {
            s.rec_hotkey = value != "off";
        } else if (key == "net_full_stats") {
            s.net_full_stats = value == "on";
        } else if (key == "update_skip") {  // 0.9.26
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            s.update_skip = v.substr(0, 24);
        } else if (key == "net_name") {
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            s.net_name = kofxi_net_clean_name(v);
        } else if (key == "p2_name") {  // 9.9.3: jugador 2 sin red
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            s.p2_name = kofxi_net_clean_name(v);
        }
        else if (key == "net_set") {
            const unsigned long n = std::strtoul(value.c_str(), nullptr, 10);
            s.net_set = n == 3 || n == 5 || n == 10 ? static_cast<unsigned>(n) : 0u;
        } else if (key == "net_upnp")
            s.net_upnp = value != "off";
        else if (key == "net_chat")
            s.net_chat = value != "off";
        else if (key == "net_phrases") {  // 0.9.24: 8 campos separados por '|'; vacio = la de fabrica
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            std::size_t at = 0;
            for (unsigned i = 0; i < 8; ++i) {
                std::size_t bar = v.find('|', at);
                if (bar == std::string::npos) bar = v.size();
                std::string t;
                for (char c : v.substr(at < v.size() ? at : v.size(), bar > at ? bar - at : 0))
                    if (c >= 32 && c < 127 && t.size() < dream::render::kQuickPhraseMax && !(c == ' ' && t.empty()))
                        t += static_cast<char>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
                while (!t.empty() && t.back() == ' ') t.pop_back();
                s.net_phrases[i] = t == dream::render::default_quick_phrase(i) ? std::string() : t;
                at = bar + 1;
            }
        }
        else if (key == "net_wheel")  // 0.9.24
            s.net_wheel = value == "r3" ? 1u : value == "l3" ? 2u : value == "off" ? 3u : 0u;
        else if (key == "net_window")
            s.net_window = static_cast<unsigned>(std::clamp(std::strtoul(value.c_str(), nullptr, 10), 4ul, 8ul));
        else if (key == "net_server") {
            std::string v = value;
            if (v.size() >= 2 && v.front() == '"' && v.back() == '"') v = v.substr(1, v.size() - 2);
            g_net_server = v;
        }
    }
    if (legacy_judge_p1 && s.cheat_judge == 0) s.cheat_judge = 1;
    if (s.net_name.empty()) s.net_name = kofxi_net_default_name();  // el nombre del PC
    // 0.9.18: en la Steam Deck el boton Steam (Guide) es de Steam: el menu abre con SELECT + START. Se aplica una
    // vez (tambien sobre la configuracion de la 0.9.17, que guardaba GUIDE); despues vale lo que elija el jugador.
    if (!deck_menu_done && is_steam_deck()) s.menu_button = 2;
    return s;
}

bool save_settings(const std::string& path, const dream::render::SystemSettings& s) {
    std::ostringstream out;
    out << "scale=" << s.scale << '\n';
    out << "filter=" << (s.crt ? "crt" : s.sharp_plus ? "sharp+" : s.smooth ? "smooth" : "sharp") << '\n';
    out << "textures=" << (s.bilinear ? "bilinear" : "point") << '\n';
    out << "present=" << (s.present == 1 ? "immediate" : s.present == 2 ? "mailbox" : "vsync")
        << '\n';
    out << "fps=" << (s.show_fps ? "on" : "off") << '\n';
    out << "low_latency=" << (s.low_latency ? "on" : "off") << '\n';
    out << "run_ahead=" << (s.run_ahead == 2 ? std::string("auto") : std::to_string(std::min(s.run_ahead, 1u))) << '\n';
    if (s.overlay_set) out << "overlay=" << (s.overlay ? "on" : "off") << '\n';
    out << "gpu=" << (s.gpu == 1 ? "integrated" : s.gpu == 2 ? "dedicated" : "auto") << '\n';
    out << "window=" << (s.window_wide ? "16:9" : "4:3") << '\n';
    out << "overlay_image=" << (s.overlay_image.empty() ? std::string("default") : s.overlay_image) << '\n';
    out << "overlay_labels=" << (s.overlay_labels ? "on" : "off") << '\n';
    out << "volume=" << s.master_volume << '\n';
    out << "cheat_p1_health=" << (s.cheat_health[0] ? "on" : "off") << '\n';
    out << "cheat_p2_health=" << (s.cheat_health[1] ? "on" : "off") << '\n';
    out << "cheat_p1_super=" << (s.cheat_super[0] ? "on" : "off") << '\n';
    out << "cheat_p2_super=" << (s.cheat_super[1] ? "on" : "off") << '\n';
    out << "cheat_p1_tag=" << (s.cheat_tag[0] ? "on" : "off") << '\n';
    out << "cheat_p2_tag=" << (s.cheat_tag[1] ? "on" : "off") << '\n';
    out << "cheat_p2_ko=" << (s.cheat_p2_ko ? "on" : "off") << '\n';
    out << "cheat_judge=" << s.cheat_judge << '\n';
    out << "menu_button=" << (s.menu_button == 1 ? "select_rb" : s.menu_button == 2 ? "select_start" : "guide") << '\n';
    if (is_steam_deck()) out << "menu_button_deck=1\n";
    {
        static const char* const kSocd[] = {"neutral", "up_priority", "last_input", "off"};
        out << "socd=" << kSocd[std::min(s.socd, 3u)] << '\n';
    }
    out << "cheat_round_time=" << s.cheat_round_time << '\n';
    out << "cheat_p1_ko=" << (s.cheat_p1_ko ? "on" : "off") << '\n';
    out << "unlock_bosses=" << (s.unlock_bosses ? "on" : "off") << '\n';
    out << "free_play=" << (s.free_play ? "on" : "off") << '\n';
    out << "cheat_stage=" << s.cheat_stage << '\n';
    out << "cheat_vs_limit=" << s.cheat_vs_limit << '\n';
    out << "same_chars=" << (s.same_chars ? "on" : "off") << '\n';
    out << "cheat_time_stop=" << (s.cheat_time_stop ? "on" : "off") << '\n';
    out << "cheat_select_free=" << (s.cheat_select_free ? "on" : "off") << '\n';
    out << "cheat_ldm_any=" << (s.cheat_ldm_any ? "on" : "off") << '\n';
    out << "cheat_cpu_stop=" << (s.cheat_cpu_stop ? "on" : "off") << '\n';
    out << "net_mode=" << (s.net_host ? "host" : s.net_watch ? "watch" : "join") << '\n';
    if (!s.net_address.empty()) out << "net_address=" << s.net_address << '\n';
    if (s.net_delay == dream::render::kNetDelayAuto) out << "net_delay=auto\n";
    else if (s.net_delay == dream::render::kNetDelayAutoLow) out << "net_delay=auto_low\n";
    else out << "net_delay=" << s.net_delay << '\n';
    if (!s.net_recent.empty()) {
        out << "net_recent=";
        for (std::size_t i = 0; i < s.net_recent.size(); ++i) {
            out << (i ? "," : "") << s.net_recent[i];
            if (i < s.net_recent_names.size() && !s.net_recent_names[i].empty()) out << '|' << s.net_recent_names[i];
        }
        out << '\n';
    }
    if (!s.net_name.empty()) out << "net_name=" << s.net_name << '\n';
    if (!s.update_skip.empty()) out << "update_skip=" << s.update_skip << '\n';  // 0.9.26
    if (!s.p2_name.empty()) out << "p2_name=" << kofxi_net_clean_name(s.p2_name) << '\n';
    out << "net_names=" << (s.net_show_names ? "on" : "off") << '\n';
    out << "net_score=" << (s.net_show_score ? "on" : "off") << '\n';
    out << "net_full_stats=" << (s.net_full_stats ? "on" : "off") << '\n';
    out << "show_watchers=" << (s.show_watchers ? "on" : "off") << '\n';
    out << "stream_files=" << (s.stream_files ? "on" : "off") << '\n';
    out << "replay_info=" << (s.replay_info ? "on" : "off") << '\n';
    out << "input_history=" << (s.input_history ? "on" : "off") << '\n';
    out << "frame_meter=" << (s.frame_meter ? "on" : "off") << '\n';
    out << "meter_position=" << (s.meter_top ? "top" : "bottom") << '\n';
    out << "hitboxes=" << (s.hitboxes ? "on" : "off") << '\n';
    out << "hitbox_sync=" << (s.hitbox_sync ? "on" : "off") << '\n';
    out << "dummy=" << s.dummy_side << '\n';
    out << "dummy_guard=" << s.dummy_guard << '\n';
    out << "dummy_guard_type=" << s.dummy_guard_type << '\n';
    out << "dummy_stance=" << s.dummy_stance << '\n';
    out << "dummy_swap=" << (s.dummy_swap ? "on" : "off") << '\n';
    out << "rec_slot=" << s.rec_slot << '\n';
    out << "rec_playback=" << s.rec_playback << '\n';
    out << "rec_reversal=" << s.rec_reversal << '\n';
    out << "rec_hotkey=" << (s.rec_hotkey ? "on" : "off") << '\n';
    out << "rec_type=" << s.rec_type << '\n';
    out << "rec_countdown=" << s.rec_countdown << '\n';
    out << "rec_offset=" << s.rec_offset << '\n';
    out << "rec_align=" << s.rec_align << '\n';
    out << "take_side=" << s.take_side << '\n';
    out << "take_other=" << s.take_other << '\n';
    out << "save_replays=" << (s.save_replays ? "on" : "off") << '\n';
    out << "net_window=" << s.net_window << '\n';
    out << "net_set=" << s.net_set << '\n';
    out << "net_upnp=" << (s.net_upnp ? "on" : "off") << '\n';
    out << "net_chat=" << (s.net_chat ? "on" : "off") << '\n';
    {
        static const char* const kWheel[] = {"select", "r3", "l3", "off"};
        out << "net_wheel=" << kWheel[s.net_wheel % 4] << '\n';
        out << "net_phrases=";
        for (unsigned i = 0; i < 8; ++i) out << (i ? "|" : "") << s.net_phrases[i];
        out << '\n';
    }
    if (!g_net_server.empty()) out << "net_server=" << g_net_server << '\n';
#ifdef KOFXI_WINDOWS_UI
    if (std::filesystem::path(path).extension() == ".toml")
        return kofxi::desktop::store_profile(path, kofxi::desktop::ProfilePart::system, out.str());
#endif
    std::ofstream file(path);
    file << out.str();
    file.close();
    return bool(file);
}

// La página CHEATS escribe estas opciones en el runtime de KOF XI; el menú las cambia en vivo y
// apply_system() las vuelve a publicar. En headless se usa KOFXI_CHEATS (ver kofxi_cheats.h).
void apply_cheats_from_settings(const dream::render::SystemSettings& s) {
    kofxi::CheatOptions c;
    for (unsigned i = 0; i < 2; ++i) {
        c.health[i] = s.cheat_health[i];
        c.super[i] = s.cheat_super[i];
        c.tag[i] = s.cheat_tag[i];
    }
    c.p2_ko = s.cheat_p2_ko;
    c.p1_ko = s.cheat_p1_ko;
    c.judge = s.cheat_judge;
    c.round_time = s.cheat_round_time;
    c.unlock_bosses = s.unlock_bosses;
    c.same_chars = s.same_chars;
    c.time_stop = s.cheat_time_stop;
    c.select_free = s.cheat_select_free;
    c.ldm_any = s.cheat_ldm_any;
    c.cpu_stop = s.cheat_cpu_stop;
    c.stage = s.cheat_stage;
    c.vs_limit = s.cheat_vs_limit;
    kofxi::set_cheats(c);
}

dream::render::vk::Window::PresentMode present_mode_from(unsigned choice) {
    using PM = dream::render::vk::Window::PresentMode;
    return choice == 1 ? PM::Immediate : choice == 2 ? PM::Mailbox : PM::Fifo;
}

std::string default_settings_path() {
    const std::string bindings = dream::render::vk::default_bindings_path();
    const auto slash = bindings.find_last_of("/\\");
    return (slash == std::string::npos ? std::string() : bindings.substr(0, slash + 1)) +
           "settings.txt";
}
#endif

// The guest program counter in the context is only refreshed where the emitted code checks for an
// interrupt, so it names the last such point and not the instruction that faulted. The host stack
// does name it: every guest function is a real C++ function called `fn_<address>`, so walking the
// host stack and keeping those frames gives the guest call chain exactly, innermost first. Cheap,
// and it needs nothing tracked while the run is going well.
void print_guest_backtrace() {
#if defined(__APPLE__) || defined(__linux__)
    void* frames[64];
    const int n = ::backtrace(frames, 64);
    // 0.9.24: con la tabla de funciones del runtime (kofxi_names), en vez de buscar "fn_8c" en los nombres que
    // da backtrace_symbols: tambien sirve con el ejecutable sin simbolos y suma el nombre del SDK.
    std::fprintf(stderr, "  guest call chain (innermost first):\n");
    const unsigned shown = kofxi::write_guest_frames(
        [](const char* t, std::size_t len, void*) { std::fwrite(t, 1, len, stderr); }, nullptr, frames, n, 12);
    if (shown == 0)
        std::fprintf(stderr,
                     "    (no emitted frames on the stack; the fault is in the runtime "
                     "or in interpreted code)\n");
#else
    std::fprintf(stderr, "  guest call chain: not available on this platform\n");
#endif
}

#ifdef DREAM_WITH_RENDERER
// The windowed mode (WP2.3 step 6). Nothing here is constructed without --window, so the default
// run stays exactly as headless as it was, which is what CI builds and what the emitter's
// differential tests use.
//
// The guest still nominates what is shown: at vertical blank the address in FB_R_SOF1 decides.
// What differs is where those pixels are read from.
//
//   the guest displays a buffer we rendered    the rendered image is shown directly, at whatever
//                                              resolution --scale asked for
//   the guest displays anything else           that buffer is decoded out of video memory, which
//                                              is how a title's own pixel writes appear
//
// What it deliberately does *not* do by default is write the rendered frame back into video
// memory. That is exact, and it is what a render to texture needs, but on Crazy Taxi the write
// lands on top of texture data the title has in the same memory and erases its logo. Until the
// written region can be worked out precisely enough to be safe, --framebuffer-writeback turns it
// on and the default leaves video memory alone. Flycast reaches the same conclusion from the other
// direction: its framebuffer emulation is off unless a title needs it.
struct Live {
    struct Measurement {
        std::chrono::duration<double>& elapsed;
        std::uint64_t& samples;
        std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now();
        ~Measurement() {
            elapsed += std::chrono::steady_clock::now() - started;
            ++samples;
        }
    };

    struct PresentStageTiming {
        Live& owner;
        unsigned stage;
        std::chrono::steady_clock::time_point started{};
        PresentStageTiming(Live& live, unsigned index) : owner(live), stage(index) {
            if (owner.profile_present || owner.slow_log)
                started = std::chrono::steady_clock::now();
        }
        ~PresentStageTiming() {
            const auto ended = std::chrono::steady_clock::now();
            if (owner.profile_present) {
                owner.present_stage_elapsed[stage] += ended - started;
                ++owner.present_stage_samples[stage];
            }
            if (owner.slow_log)
                owner.frame_stage_ms[stage] +=
                    std::chrono::duration<double, std::milli>(ended - started).count();
        }
    };

    Live(dream::mem::DcMemory& memory, const dream::pvr::Core& pvr) : memory_(&memory), pvr_(&pvr) {}

    // Reinicio del juego dentro de la misma ventana: el sistema anterior desaparece y el nuevo trae su
    // propia VRAM y registros PVR. La ventana, el renderizador y los menus se conservan.
    void rebind(dream::mem::DcMemory& memory, const dream::pvr::Core& pvr) {
        memory_ = &memory;
        pvr_ = &pvr;
        renderer.set_memory(memory_->vram(), dream::mem::DcMemory::kVramSize,
                            pvr_->reg_block() + 0x1000 / 4, palette_format());
        renderer.textures().invalidate();
        last_stream.clear();
        have_frame = false;
    }
    // Antes de destruir el sistema: nada de esta clase vuelve a tocar su memoria.
    void detach() { memory_ = nullptr; pvr_ = nullptr; }

    // `scale` multiplies the resolution the geometry is drawn at. The frame is resampled back to
    // the guest's own framebuffer on the way into video memory, so a higher setting sharpens the
    // geometry without lying to the guest about the size of its screen.
#ifdef KOFXI_WINDOWS_UI
    ~Live() {
        if (window.context().device()) vkDeviceWaitIdle(window.context().device());
    }

    std::filesystem::path display_profile;
    void toggle_fullscreen() {
        const bool target = !window.fullscreen();
        // El cambio congela unos cuadros mientras Windows y el driver rehacen la ventana: el audio
        // se detiene limpio en vez de quedarse sin muestras, y se retoma cuando la swapchain nueva
        // existe (ver release_audio_after_mode_change).
        if (g_live_sink && g_live_sink->is_open()) g_live_sink->hold();
        if (window.set_fullscreen(target)) {
            if (!kofxi::desktop::store_fullscreen(display_profile, target))
                std::fprintf(stderr, "display mode changed for this session; cannot save the TOML\n");
        } else if (g_live_sink) {
            g_live_sink->release();
        }
        system.set_fullscreen(window.fullscreen());
    }
    void release_audio_after_mode_change() {
        if (g_live_sink && g_live_sink->held() && !window.mode_change_settling())
            g_live_sink->release();
    }
    // 9.9.3: el marco se ve con WINDOW 16:9 donde sobra ancho a los lados del cuadro 4:3 (pantalla
    // completa de un monitor ancho o ventana ancha). Con WINDOW 4:3 solo se ve el juego y ni se carga.
    bool overlay_fits() const {
        const VkExtent2D e = window.extent();
        if (!settings.window_wide) return false;  // WINDOW 4:3: solo el juego, tambien en pantalla completa
        return e.height != 0 && static_cast<std::uint64_t>(e.width) * 100u > static_cast<std::uint64_t>(e.height) * 136u;
    }
    // 9.13: el arte que dibuja el port (como en el port PS2): franjas diagonales finas sobre un azul
    // oscuro, una linea naranja junto al cuadro del juego y un brillo suave. Se dibuja al tamano de la
    // ventana, para que la linea quede justo en el borde del cuadro 4:3.
    static void builtin_art(unsigned W, unsigned H, unsigned picture_w, std::vector<std::uint32_t>& out) {
        // El centro transparente: el arte se dibuja despues del juego (como el PNG, que tiene el centro vacio).
        out.assign(static_cast<std::size_t>(W) * H, 0x00000000u);
        const int w = static_cast<int>(W), h = static_cast<int>(H);
        const int gx = std::max(0, (w - static_cast<int>(picture_w)) / 2);
        const int k = std::max(1, h / 720), line = 2 * k, glow = 28 * k;
        auto px = [](int r, int g, int b) {
            return 0xFF000000u | static_cast<std::uint32_t>(std::clamp(r, 0, 255)) |
                   static_cast<std::uint32_t>(std::clamp(g, 0, 255)) << 8 | static_cast<std::uint32_t>(std::clamp(b, 0, 255)) << 16;
        };
        for (int y = 0; y < h; ++y) {
            const double t = static_cast<double>(y) / std::max(1, h - 1);
            const double br = 24 - 13 * t, bg = 26 - 14 * t, bb = 34 - 18 * t;
            for (int side = 0; side < 2; ++side) {
                const int x0 = side == 0 ? 0 : w - gx;
                for (int x = 0; x < gx; ++x) {
                    const int wx = x0 + x;
                    double r = br, g = bg, b = bb;
                    if (((wx + y) / (6 * k)) % 2) r += 3, g += 3, b += 4;
                    const int from_picture = side == 0 ? gx - 1 - x : x;
                    if (from_picture < line) {
                        r = 236, g = 150, b = 40;
                    } else if (from_picture < line + glow) {
                        const double a = 0.22 * (1.0 - static_cast<double>(from_picture - line) / glow);
                        r += (236 - r) * a, g += (150 - g) * a, b += (40 - b) * a;
                    }
                    const int from_edge = side == 0 ? x : gx - 1 - x;
                    if (from_edge < k) r *= 0.5, g *= 0.5, b *= 0.5;
                    out[static_cast<std::size_t>(y) * W + static_cast<std::size_t>(wx)] =
                        px(static_cast<int>(r), static_cast<int>(g), static_cast<int>(b));
                }
            }
        }
    }
    // 9.13 (como el port PS2): un PNG propio cubre la ventana (la escala mayor, centrado, suavizado) y solo
    // se usan los costados, oscurecidos con un tinte azul-negro para que el texto de los paneles se lea con
    // cualquier imagen. El centro no importa: el juego se dibuja encima.
    static void png_art(const std::vector<std::uint32_t>& png, unsigned pw, unsigned ph, unsigned W, unsigned H,
                        unsigned picture_w, std::vector<std::uint32_t>& out) {
        out.assign(static_cast<std::size_t>(W) * H, 0xFF000000u);
        if (png.empty() || !pw || !ph) return;
        const int w = static_cast<int>(W), h = static_cast<int>(H);
        const int gx = std::max(0, (w - static_cast<int>(picture_w)) / 2);
        const double scale = std::max(static_cast<double>(w) / pw, static_cast<double>(h) / ph);
        const double ox = (w - pw * scale) / 2.0, oy = (h - ph * scale) / 2.0;
        for (int y = 0; y < h; ++y) {
            const double sy = std::clamp((y + 0.5 - oy) / scale - 0.5, 0.0, static_cast<double>(ph - 1));
            const int y0 = static_cast<int>(sy), y1 = std::min(y0 + 1, static_cast<int>(ph) - 1);
            const double fy = sy - y0;
            for (int side = 0; side < 2; ++side)
                for (int x = 0; x < gx; ++x) {
                    const int wx = side == 0 ? x : w - gx + x;
                    const double sx = std::clamp((wx + 0.5 - ox) / scale - 0.5, 0.0, static_cast<double>(pw - 1));
                    const int x0 = static_cast<int>(sx), x1 = std::min(x0 + 1, static_cast<int>(pw) - 1);
                    const double fx = sx - x0;
                    auto at = [&](int xx, int yy) { return png[static_cast<std::size_t>(yy) * pw + static_cast<std::size_t>(xx)]; };
                    const std::uint32_t q[4] = {at(x0, y0), at(x1, y0), at(x0, y1), at(x1, y1)};
                    std::uint32_t dark = 0xFF000000u;
                    for (int c = 0; c < 3; ++c) {
                        auto ch = [&](std::uint32_t v) { return static_cast<double>((v >> (8 * c)) & 0xFF); };
                        const double v = (ch(q[0]) * (1 - fx) + ch(q[1]) * fx) * (1 - fy) + (ch(q[2]) * (1 - fx) + ch(q[3]) * fx) * fy;
                        const int base = c == 2 ? 18 : 10;
                        dark |= static_cast<std::uint32_t>((static_cast<int>(std::lround(v)) * 159 + base * 96) / 255) << (8 * c);
                    }
                    out[static_cast<std::size_t>(y) * W + static_cast<std::size_t>(wx)] = dark;
                }
        }
    }
    // VIDEO > OVERLAY IMAGE: vacio = el PNG del perfil (overlays/kofxi.png); "builtin" = el arte del
    // port; otro nombre = un .png de la misma carpeta. Si un PNG no se lee, queda el arte del port.
    std::filesystem::path overlay_folder() const {
        const std::filesystem::path png(display.png);
        return png.has_parent_path() ? png.parent_path() : std::filesystem::path("overlays");
    }
    void prepare_artwork(VkCommandBuffer cmd) {
        if (!display.overlay_enabled || !overlay_fits()) return;
        const VkExtent2D e = window.extent();
        if (!e.width || !e.height) return;
        const bool builtin = settings.overlay_image == "builtin" || (settings.overlay_image.empty() && display.png.empty());
        const std::string source = builtin ? std::string() : settings.overlay_image.empty()
                                                              ? display.png.string()
                                                              : (overlay_folder() / settings.overlay_image).string();
        // Como en el PS2: se vuelve a componer solo cuando cambia el tamano de la ventana o la imagen.
        const std::string key = (builtin ? std::string("builtin") : source) + " " + std::to_string(e.width) + "x" + std::to_string(e.height);
        // Un PNG que no se pudo leer (al arrancar Windows puede tenerlo tomado un momento) se reintenta
        // cada 2 segundos, hasta 5 veces; mientras tanto queda el arte del port.
        const bool retry = !builtin && key == artwork_key && artwork_png_failed && artwork_png_tries < 5 &&
                           std::chrono::steady_clock::now() >= artwork_retry_at;
        if (key == artwork_key && (artwork_ready || artwork_tried) && !retry) return;
        artwork_key = key;
        artwork_tried = true;
        if (!builtin && (source != art_png_source || retry)) {
            if (source != art_png_source) artwork_png_tries = 0;
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(window.context().physical_device(), &props);
            unsigned pw = 0, ph = 0;
            std::vector<std::uint32_t> png;
            const bool read = kofxi::desktop::read_overlay(source, props.limits.maxImageDimension2D, pw, ph, png);
            artwork_png_failed = !read;
            ++artwork_png_tries;
            artwork_retry_at = std::chrono::steady_clock::now() + std::chrono::seconds(2);
            if (read) {
                art_png = std::move(png);
                art_png_w = pw;
                art_png_h = ph;
                art_png_source = source;
                std::printf("overlay: %s %ux%u\n", source.c_str(), pw, ph);
            } else {
                art_png.clear();
                art_png_source.clear();
                std::fprintf(stderr, "overlay: no se pudo leer %s (intento %d), queda el arte del port\n", source.c_str(), artwork_png_tries);
            }
        }
        const bool use_png = !builtin && !art_png.empty() && art_png_source == source;
        const VkExtent2D pic = dream::render::vk::Presenter::layer_extent(e, kGuestWidth, kGuestHeight);
        const unsigned width = e.width, height = e.height;
        std::vector<std::uint32_t> rgba;
        if (use_png) png_art(art_png, art_png_w, art_png_h, width, height, pic.width, rgba);
        else builtin_art(width, height, pic.width, rgba);
        if (!artwork_created) {
            artwork.artwork = true;
            artwork.smooth = true;
            if (!artwork.create(window.context(), window.render_pass())) {
                std::fprintf(stderr, "overlay Vulkan: %s\n", artwork.error().c_str());
                artwork.destroy();
                artwork_ready = false;
                return;
            }
            artwork_created = true;
        }
        if (!artwork.upload(cmd, rgba.data(), width, height)) {
            std::fprintf(stderr, "overlay Vulkan: %s\n", artwork.error().c_str());
            artwork_ready = false;
            return;
        }
        artwork_ready = true;
    }
#endif

    bool start(unsigned scale, bool validation, bool smooth_present, const std::string& title) {
#ifdef KOFXI_WINDOWS_UI
        window.start_fullscreen(display.fullscreen);
        window.start_windowed_wide(settings.window_wide);
#endif
        const std::uint32_t w = kGuestWidth * scale, h = kGuestHeight * scale;
#ifdef KOFXI_WINDOWS_UI
        const int window_w = settings.window_wide ? 1280 : 960;  // 9.9.3: 16:9 (1280x720) o 4:3 (960x720)
#else
        const int window_w = 960;
#endif
        if (!window.create(title.c_str(), window_w, 720, validation)) {
            error = window.error();
            return false;
        }
        if (!offscreen.create(window.context(), w, h)) {
            error = offscreen.error();
            return false;
        }
        // The renderer's pipelines are built against the offscreen render pass, not the window's:
        // that is where the geometry is drawn.
        // Fase 10.4: cache de pipelines del driver (una por GPU) y combinaciones ya vistas, para
        // crearlas al arrancar y no en plena pelea.
        {
            VkPhysicalDeviceProperties props{};
            vkGetPhysicalDeviceProperties(window.context().physical_device(), &props);
            char name[96];
            std::snprintf(name, sizeof name, "cache/pipelines-%04x-%04x.bin", props.vendorID, props.deviceID);
            pipeline_cache_path = name;
            std::ifstream in(pipeline_cache_path, std::ios::binary);
            std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            renderer.set_pipeline_cache_data(std::move(data));
        }
        if (!renderer.create(window.context(), offscreen.render_pass())) {
            error = renderer.error();
            return false;
        }
        {
            std::ifstream in("cache/pipelines.keys", std::ios::binary);
            std::vector<std::uint16_t> keys;
            std::uint16_t k = 0;
            while (in.read(reinterpret_cast<char*>(&k), sizeof k)) keys.push_back(k);
            if (!keys.empty()) {
                const auto t0 = std::chrono::steady_clock::now();
                renderer.warm(keys);
                std::printf("pipelines: %zu preparadas al arrancar en %.0f ms\n", keys.size(),
                            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
            }
        }
        presenter.smooth = smooth_present;
        if (!presenter.create(window.context(), window.render_pass())) {
            error = presenter.error();
            return false;
        }
        presenter.sharp_plus = settings.sharp_plus;
        presenter.crt = settings.crt;
        presenter.set_smooth(settings.smooth || settings.sharp_plus || settings.crt);
        ui_layer.layer = true;
        ui_ok = ui_layer.create(window.context(), window.render_pass());
        if (!ui_ok)
            std::fprintf(stderr, "capa de texto: %s (se dibuja sobre el cuadro, como antes)\n",
                         ui_layer.error().c_str());
#ifdef KOFXI_WINDOWS_UI
        panel_ok = ui_ok;
        for (auto& panel : panel_layer) {
            panel.layer = true;
            if (!panel.create(window.context(), window.render_pass())) {
                std::fprintf(stderr, "paneles laterales: %s (la informacion va sobre el cuadro, como antes)\n",
                             panel.error().c_str());
                panel_ok = false;
            }
        }
#endif
        // Opt-in host override. The guest's TSP FilterMode is left untouched, so gameplay logic
        // (cancels, meter, input) sees exactly the same state as the original.
        renderer.textures().set_force_point_sampling(!settings.bilinear);
        renderer.set_memory(memory_->vram(), dream::mem::DcMemory::kVramSize,
                            pvr_->reg_block() + 0x1000 / 4, palette_format());
        std::printf("window: %s, drawing at %ux%u\n", window.context().caps().device_name.c_str(),
                    w, h);
#ifdef KOFXI_WINDOWS_UI
        present_startup();
#endif
        return true;
    }
#ifdef KOFXI_WINDOWS_UI
    // 9.13: un primer cuadro con solo el arte del overlay (negro en el centro), antes de que el juego
    // arranque: la ventana se muestra ya con los laterales, sin el fondo blanco de Windows.
    void present_startup() {
        // 9.13: en pantalla completa la ventana se muestra antes del primer cuadro (al mostrarla toma el tamano de
        // la pantalla); en ventana, despues, para que no se vea el rectangulo blanco.
        if (window.hidden_fullscreen()) window.show();
        for (int attempt = 0; attempt < 3; ++attempt) {
            std::uint32_t image = 0;
            VkCommandBuffer cmd = VK_NULL_HANDLE;
            if (!window.begin_frame(image, cmd)) {
                window.recreate_swapchain();
                continue;
            }
            prepare_artwork(cmd);
            VkClearValue clears[2]{};
            clears[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
            clears[1].depthStencil = {0.0f, 0};
            VkRenderPassBeginInfo rpbi{};
            rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            rpbi.renderPass = window.render_pass();
            rpbi.framebuffer = window.framebuffer(image);
            rpbi.renderArea.extent = window.extent();
            rpbi.clearValueCount = 2;
            rpbi.pClearValues = clears;
            vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            const VkViewport viewport{0.0f, 0.0f, static_cast<float>(window.extent().width),
                                      static_cast<float>(window.extent().height), 0.0f, 1.0f};
            const VkRect2D scissor{{0, 0}, window.extent()};
            vkCmdSetViewport(cmd, 0, 1, &viewport);
            vkCmdSetScissor(cmd, 0, 1, &scissor);
            if (display.overlay_enabled && artwork_ready && overlay_fits()) artwork.draw(cmd, window.extent());
            vkCmdEndRenderPass(cmd);
            if (window.end_frame(image)) break;
            window.recreate_swapchain();
        }
        window.show();
    }
#endif

    // The guest has handed the hardware a display list. Draw it, then put the result where the
    // hardware would have put it.
    void render(const std::vector<std::uint32_t>& stream) {
        Measurement measurement{render_elapsed, render_samples};
        struct SlowRenderLog {
            Live& owner;
            std::uint64_t frame;
            std::size_t words;
            std::uint64_t decoded_before;
            std::uint32_t new_before, redec_before, hits_before, over_before, evict_before, guest_before;
            double prepare_before, wait_before, get_before, track_before;
            std::uint32_t pipelines_before;
            std::chrono::steady_clock::time_point started;
            ~SlowRenderLog() {
                if (!owner.slow_log)
                    return;
                const double ms = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - started).count();
                if (ms < owner.slow_limit_ms)
                    return;
                const auto& tex = owner.renderer.textures();
                std::printf(
                    "slow render frame %llu: %.1f ms, stream %zu words, textures +%llu "
                    "(new %u, redec %u, hits %u, overwritten %u, evicted %u)\n",
                    static_cast<unsigned long long>(frame), ms, words,
                    static_cast<unsigned long long>(tex.decoded - decoded_before),
                    tex.new_decodes - new_before, tex.redecodes - redec_before,
                    tex.hits - hits_before, tex.overwritten - over_before,
                    tex.budget_evictions - evict_before);
                std::printf("  guest_updates +%u\n", tex.guest_updates - guest_before);
                std::printf("  stages: prepare %.3f ms (texture_get %.3f, vram_track %.3f), "
                            "gpu_wait %.3f ms, pipelines +%u\n",
                            owner.offscreen.prepare_ms - prepare_before,
                            tex.texture_get_ms - get_before,
                            tex.vram_tracking_ms - track_before,
                            owner.offscreen.wait_ms - wait_before,
                            owner.renderer.pipelines - pipelines_before);
                std::fflush(stdout);
            }
        };
        SlowRenderLog slow_render_log{*this, guest_frame, stream.size(),
                                      renderer.textures().decoded,
                                      renderer.textures().new_decodes,
                                      renderer.textures().redecodes,
                                      renderer.textures().hits,
                                      renderer.textures().overwritten,
                                      renderer.textures().budget_evictions,
                                      renderer.textures().guest_updates,
                                      offscreen.prepare_ms, offscreen.wait_ms,
                                      renderer.textures().texture_get_ms,
                                      renderer.textures().vram_tracking_ms,
                                      renderer.pipelines,
                                      std::chrono::steady_clock::now()};
        last_stream = stream;  // kept so F11 can write the list that drew what is on screen
        decoder.reset();
        decoder.feed_stream(stream.data(), stream.size());
        // The plane the whole frame sits on is not in the stream: the title writes it into the
        // parameter buffer and points a register at it. Without it the screen behind the geometry
        // is whatever the renderer cleared to.
        if (dream::render::add_background(decoder.frame(), pvr_->reg_block(), memory_->vram(),
                                          dream::mem::DcMemory::kVramSize))
            ++backgrounds;
        const dream::render::Frame& frame = decoder.frame();
        // PT_ALPHA_REF: the punch-through threshold the guest chose, which changes per scene.
        geometry.alpha_ref = static_cast<float>(pvr_->reg(0x11C) & 0xFFu) / 255.0f;
        // Palette memory is re-read every render but only invalidates the cache when it has
        // actually changed, which is rare; dropping it every frame would decode every texture
        // every frame.
        if (renderer.textures().set_palette(pvr_->reg_block() + 0x1000 / 4, palette_format()))
            ++palette_changes;
        if (!offscreen.render(renderer, frame, geometry)) {
            if (!reported_error) {
                reported_error = true;
                std::fprintf(stderr, "render: %s\n", offscreen.error().c_str());
            }
            return;
        }
        write_back();
        ++rendered;
    }

    // True for a buffer the renderer has drawn into at some point. A title alternates between two
    // and does not swap the displayed one on every render, so asking whether the displayed buffer
    // is *the* most recent target is too strict; asking whether it is one of ours is the question
    // that matters. A buffer we have never rendered to holds pixels the title put there itself,
    // and those have to come out of video memory.
    bool rendered_into(std::uint32_t address) const {
        for (std::uint32_t a : targets_)
            if (a == address)
                return true;
        return false;
    }

    // Where the frame went, and optionally the frame itself. The address is always worked out,
    // because presentation needs to know which buffer holds what the renderer drew.
    void write_back() {
        dream::render::FramebufferInfo display;
        std::uint32_t w = kGuestWidth, h = kGuestHeight;
        if (dream::render::describe_framebuffer(pvr_->reg_block(), display)) {
            w = display.width;
            h = display.height;
        }
        dream::render::FramebufferInfo target;
        if (!dream::render::describe_write_framebuffer(pvr_->reg_block(), w, h, target))
            return;
        target_address = target.address;
        if (!rendered_into(target.address) && targets_.size() < 8)
            targets_.push_back(target.address);
        if (!writeback)
            return;
        if (!dream::render::encode_framebuffer(target, offscreen.pixels(), offscreen.width(),
                                               offscreen.height(), memory_->vram(),
                                               dream::mem::DcMemory::kVramSize))
            return;
        ++written_back;
        // Whatever the cache decoded from those bytes is now out of date. A title that is merely
        // double buffering has nothing cached there and loses nothing; a title rendering a texture
        // gets the frame it just drew.
        const std::uint32_t bytes =
            (target.width + target.modulus) * target.height * bytes_per_written_pixel(target);
        // DREAM_NO_WRITEBACK_INVALIDATE holds the cache across the write, to tell a texture that
        // went wrong here apart from one that was already wrong: if the picture does not change,
        // the fault is not in this step.
        if (!std::getenv("DREAM_NO_WRITEBACK_INVALIDATE"))
            renderer.textures().invalidate_range(target.address, target.address + bytes);
    }

    // Vertical blank: show what the video hardware would be scanning out, and read the keyboard.
    // Returns false when the user has closed the window.
    bool present(std::uint64_t frame, std::uint64_t guest_cycles) {
        if (!present_poll(frame, guest_cycles)) return false;
        present_draw(frame);
        return true;
    }

    // Latencia del programa (fase 9.5): desde que se leyeron los controles para un cuadro del juego hasta
    // que ese cuadro se entrego a la pantalla. No cuenta lo que tarda el juego en reaccionar ni el monitor.
    std::chrono::steady_clock::time_point pending_poll{}, frame_poll{};
    double lat_sum_ms = 0, lat_max_ms = 0, acquire_sum_ms = 0;
    double lat_show_sum = 0, lat_shown_ms = 0;  // 0.9.23: lectura de input lag en pantalla
    unsigned lat_show_n = 0;
    std::uint64_t ra_starved_seen = 0;
    bool ra_starved_known = false;
    std::uint64_t lat_n = 0;
    void mark_frame_input() noexcept { frame_poll = pending_poll; }

    // Leer la entrada (eventos, F2, pantalla completa, red y menus).
    bool present_poll(std::uint64_t frame, std::uint64_t guest_cycles) {
        g_kofxi_heartbeat.fetch_add(1, std::memory_order_relaxed);
        guest_frame = frame;
        if (slow_log)
            std::fill(frame_stage_ms, frame_stage_ms + 6, 0.0);
        { PresentStageTiming stage_timing{*this, 0};
            if (!window.poll())
                return false;
            update_counter(guest_cycles);
#ifdef KOFXI_WINDOWS_UI
            release_audio_after_mode_change();
            if (window.pressed(dream::render::vk::Control::ToggleFullscreen))
                toggle_fullscreen();
            system.set_fullscreen(window.fullscreen());
            window.apply_windowed_shape();  // 9.9.3: la forma 4:3 / 16:9 pedida, en cuanto la ventana sea ventana
            if (window.pressed(dream::render::vk::Control::ToggleOverlay)) {
                display.overlay_enabled = !display.overlay_enabled;
                if (display.overlay_enabled && !artwork_ready) artwork_tried = false;
                settings.overlay = display.overlay_enabled;  // el menu SYSTEM muestra lo mismo
                settings.overlay_set = true;
                settings_dirty = true;
            }
#endif
            net_tick();
            pump_menu();
            const bool menu_open_now = menu.is_open() || system.is_open();
            if (menu_was_open && !menu_open_now) arm_input_gate();
            menu_was_open = menu_open_now;
        }
        pending_poll = std::chrono::steady_clock::now();
        return true;
    }

    // Dibujar y presentar lo que muestra el juego (y las teclas que actuan sobre la imagen).
    void present_draw(std::uint64_t frame) {
        g_kofxi_heartbeat.fetch_add(1, std::memory_order_relaxed);
        Measurement measurement{present_elapsed, present_samples};
        {
            // Fase 10.4: tiempo desde la presentacion anterior y lo que se hizo entre medio.
            const auto now = std::chrono::steady_clock::now();
            const double pipe_ms = renderer.pipeline_ms - hitch_pipe_ms;
            const std::uint32_t pipes = renderer.pipelines_in_play - hitch_pipes;
            const double tex_ms = renderer.textures().texture_get_ms - hitch_tex_ms;
            const std::uint32_t tex_n = renderer.textures().decoded - hitch_tex_n;
            if (hitch_last != std::chrono::steady_clock::time_point{}) {
                const double dt = std::chrono::duration<double, std::milli>(now - hitch_last).count();
                // Repeticion a x2/x4 o saltando de round (fase 11): no se presentan todos los cuadros a
                // proposito; no son tirones.
                if (dt > 50.0 && dt < 5000.0 && kofxi_replay_speed_now() == 1) {
                    ++hitches;
                    hitch_worst = std::max(hitch_worst, dt);
                    const char* cause = "otra (emulacion o Windows)";
                    if (pipe_ms > 0.4 * (dt - 16.7)) { ++hitch_by_pipe; cause = "pipelines nuevas"; }
                    else if (tex_ms > 0.4 * (dt - 16.7)) { ++hitch_by_tex; cause = "texturas"; }
                    if (pipe_ms <= 0.4 * (dt - 16.7) && tex_ms <= 0.4 * (dt - 16.7) &&
                        hitch_present_ms > 0.4 * (dt - 16.7))
                        cause = "presentacion (ventana o driver)";
                    if (hitch_logged < 40) {
                        ++hitch_logged;
                        std::printf("tiron: %.0f ms antes del cuadro %llu: presentacion anterior %.0f ms, %u pipelines "
                                    "nuevas (%.0f ms), %u texturas (%.0f ms); causa probable: %s\n",
                                    dt, static_cast<unsigned long long>(frame), hitch_present_ms, pipes, pipe_ms, tex_n,
                                    tex_ms, cause);
                    }
                }
            }
            hitch_last = now;
            hitch_present_ms = 0;
            hitch_pipe_ms = renderer.pipeline_ms;
            hitch_pipes = renderer.pipelines_in_play;
            hitch_tex_ms = renderer.textures().texture_get_ms;
            hitch_tex_n = renderer.textures().decoded;
        }
        struct PresentEnd {
            Live& o;
            ~PresentEnd() {
                o.hitch_present_ms =
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - o.hitch_last).count();
            }
        } present_end{*this};
        guest_frame = frame;
        struct SlowFrameLog {
            Live& owner;
            std::uint64_t frame;
            std::chrono::steady_clock::time_point started;
            ~SlowFrameLog() {
                const auto decoded = owner.renderer.textures().decoded;
                const auto delta = decoded - owner.last_decoded;
                owner.last_decoded = decoded;
                if (!owner.slow_log)
                    return;
                const double ms = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - started).count();
                if (ms < owner.slow_limit_ms)
                    return;
                std::printf(
                    "slow frame %llu: total %.1f ms (poll %.1f decode %.1f begin %.1f "
                    "upload %.1f present %.1f) textures +%llu\n",
                    static_cast<unsigned long long>(frame), ms, owner.frame_stage_ms[0],
                    owner.frame_stage_ms[1], owner.frame_stage_ms[2], owner.frame_stage_ms[3],
                    owner.frame_stage_ms[4], static_cast<unsigned long long>(delta));
                std::fflush(stdout);
            }
        };
        SlowFrameLog slow_frame_log{*this, frame, std::chrono::steady_clock::now()};
        { PresentStageTiming stage_timing{*this, 1};
            dream::render::FramebufferInfo fb;
            const bool described = dream::render::describe_framebuffer(pvr_->reg_block(), fb);
            // The guest is displaying the buffer the renderer drew into, so show what was drawn rather
            // than a copy of it squeezed back through the guest's pixel format. This is also what makes
            // --scale visible: the window gets the full rendered resolution.
            from_renderer = described && fb.enabled && rendered_into(fb.address);
            if (from_renderer) {
                shown = fb;
                shown.width = offscreen.width();
                shown.height = offscreen.height();
                have_frame = true;
                shown_from_renderer = true;
            } else if (described && fb.enabled &&
                       dream::render::decode_framebuffer(fb, memory_->vram(),
                                                         dream::mem::DcMemory::kVramSize, pixels)) {
                shown = fb;
                have_frame = true;
                ++decoded_frames;
                shown_from_renderer = false;
            }
            if (!have_frame)
                return;  // nothing displayable yet: the window keeps its cleared background
            // Env-gated, read-only trace of what decides the frame that goes to the window. It
            // exists to catch a source that is chosen from this frame while the size still comes
            // from an earlier one, which is a wild read waiting to happen.
            static const bool present_trace = std::getenv("DREAM_PRESENT_TRACE") != nullptr;
            if (present_trace) {
                const void* src = from_renderer ? offscreen.pixels() : pixels.data();
                std::fprintf(stderr,
                             "present: frame=%llu described=%d fb=%ux%u from_renderer=%d "
                             "shown=%ux%u source=%p offscreen=%ux%u pixels=%zu\n",
                             static_cast<unsigned long long>(frame), described ? 1 : 0, fb.width,
                             fb.height, from_renderer ? 1 : 0, shown.width, shown.height, src,
                             offscreen.width(), offscreen.height(), pixels.size());
            }
        }
        std::uint32_t image = 0;
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        const auto acquire_t0 = std::chrono::steady_clock::now();
        struct AcquireWait {
            Live& owner;
            std::chrono::steady_clock::time_point t0;
            ~AcquireWait() {
                owner.acquire_sum_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            }
        };
        { PresentStageTiming stage_timing{*this, 2};
            AcquireWait acquire_wait{*this, acquire_t0};
            if (!window.begin_frame(image, cmd)) {
                window.recreate_swapchain();
                return;
            }
        }
        { PresentStageTiming stage_timing{*this, 3};
            // The size and the source have to describe the same frame. shown is only refreshed in
            // the two branches above, so a frame where neither succeeded keeps the earlier size;
            // asking the *current* from_renderer here would then pair that old size with a freshly
            // chosen buffer and read past the end of whichever is smaller. shown_from_renderer
            // travels with shown for exactly that reason.
            // (fase 9.6: se pide recien cuando la CPU va a leer los pixeles; offscreen.pixels() espera a
            // que la GPU termine el dibujo, y el camino sin overlay no lo necesita)
            auto source_px = [&]() -> const std::uint32_t* {
                return shown_from_renderer ? offscreen.pixels() : pixels.data();
            };
            // Composited into the frame as it is handed to the GPU, so it costs no extra copy of the
            // picture. Deliberately not into the buffers screenshot() and capture() read: F12 and F11
            // are meant to produce the game's own pixels, which is what makes one comparable with
            // another and usable as a reference image.
            KofxiNetStatus hud_net;
            const bool net_hud = kofxi_net_status(hud_net);
#ifdef KOFXI_WINDOWS_UI
            // 9.9.3: con WINDOW 16:9 y franjas de ancho suficiente la informacion va a los lados.
            // Con espacio a los lados (16:9, o 4:3 en pantalla completa) la informacion va en las franjas.
            layout = dream::render::compute_screen_layout(window.extent().width, window.extent().height);
            // 0.9.27.1: con WINDOW SHAPE 4:3 solo el juego, tambien en pantalla completa (las franjas negras de un
            // monitor ancho quedan vacias, igual que el arte): sin paneles; FPS y LAG van sobre el cuadro.
            panels_active = panel_ok && layout.panels && settings.window_wide;
#endif
            // Con el aviso grande el juego suele estar detenido (esperando o congelado) y el cuadro no
            // se vuelve a dibujar: dibujar encima del mismo buffer oscureceria la imagen cada vez.
            const bool net_banner = net_hud && (hud_net.remote_gone || hud_net.unstable || hud_net.recovered ||
                                                hud_net.prefix || !hud_net.started);
            // Dano del combo (fase 10.3): un paso por cuadro del juego con la RAM que se ve en pantalla.
            kofxi_combo_update(memory_->ram(), frame);
            const bool combo_vis = ui_ok &&
                                   (kofxi_combo_damage(0) >= 0 || kofxi_combo_damage(1) >= 0);
            // Medidor de cuadros: solo sin red (en red el punto de cuadro no lo alimenta) y en repeticiones.
            kofxi_framemeter_enable(settings.frame_meter && !net_hud);
            // 0.9.16: si el juego no paso por el punto de cuadro hace poco (cargando, reiniciando) lo publicado
            // es de antes y no se dibuja.
            const bool fd_current = kofxi_framedata_current(frame);
            const FdMeterView meter_view = kofxi_framemeter_view();
            const bool meter_vis = ui_ok && fd_current && settings.frame_meter && !net_hud && meter_view.visible && meter_view.count > 0;
            kofxi_hitbox_sync(settings.hitbox_sync);
            kofxi_hitbox_enable(settings.hitboxes && !net_hud);
            const FdBoxView box_view = kofxi_hitbox_view();
            const bool boxes_vis = ui_ok && fd_current && settings.hitboxes && !net_hud && box_view.visible;
            {
                DummyConfig dc;
                dc.sides = std::min(settings.dummy_side, 3u);
                dc.guard = static_cast<DummyGuard>(std::min(settings.dummy_guard, 3u));
                dc.crouch_guard = settings.dummy_guard_type == 1;
                dc.stance = std::min(settings.dummy_stance, 4u);
                dc.swap = settings.dummy_swap;
                dc.allowed = !net_hud;
                if (kofxi_replay_in_takeover()) {  // TAKE OVER: el muneco solo en el otro lado, si se pidio
                    const unsigned other = 1u - kofxi_replay_takeover_side();
                    dc.sides = kofxi_replay_takeover_other() == 1 ? (1u << other) : 0u;
                    dc.swap = false;
                }
                kofxi_dummy_configure(dc);
                static bool rec_loaded = false;
                if (!rec_loaded) {  // casillas de grabacion guardadas (saves/training/slotN.krec)
                    kofxi_dummy_rec_dir("saves/training");
                    kofxi_replay_set_load_hook(&kofxi_dummy_after_load);
                    rec_loaded = true;
                }
                RecConfig rc;
                rc.slot = std::min(settings.rec_slot, 3u);
                rc.playback = std::min(settings.rec_playback, 3u);
                rc.reversal = std::min(settings.rec_reversal, 4u);
                rc.rec_type = std::min(settings.rec_type, 1u);
                rc.countdown = std::min(settings.rec_countdown, 5u);
                rc.offset = std::clamp(settings.rec_offset, -5, 5);
                rc.align = std::min(settings.rec_align, 1u);
                // SELECT solo graba/reproduce con el muneco encendido (DUMMY != OFF): si no, es la moneda de siempre.
                rc.hotkey = true;  // boton propio de TRAINING (ya no es la moneda)
                rc.side = kofxi_replay_in_takeover() ? 1u - kofxi_replay_takeover_side()
                                                      : settings.dummy_side == 1 ? 0u : 1u;
                rc.allowed = !net_hud;
                kofxi_dummy_rec_configure(rc);
            }
            const DummyView dummy_view = kofxi_dummy_view();
            // Punto de batalla: aviso corto al guardar o volver.
            static std::uint32_t point_seen = 0;
            static std::chrono::steady_clock::time_point point_until{};
            static std::string point_text;
            {
                std::uint32_t id = 0;
                const unsigned ev = kofxi_point_event(id);
                if (id != point_seen) {
                    point_seen = id;
                    point_text = ev == 1 ? "POINT SAVED" : ev == 2 ? "POINT LOADED" : ev == 3 ? "NO POINT YET: HOLD TRAINING POINT" : "";
                    point_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(1200);
                }
            }
            const std::string point_note = std::chrono::steady_clock::now() < point_until ? point_text : std::string();
            const bool dummy_vis = ui_ok && !net_hud &&
                                   (dummy_view.gap[0] || dummy_view.gap[1] || dummy_view.cpu_side[0] || dummy_view.cpu_side[1] ||
                                    dummy_view.rec != RecState::Idle || dummy_view.rev != RevResult::None ||
                                    !point_note.empty());
            // Repeticiones (fase 11): cartel, botones y avisos (unos segundos).
            const KofxiReplayStatus replay_st = kofxi_replay_status();
            if (replay_st.message_id != replay_msg_seen) {
                replay_msg_seen = replay_st.message_id;
                replay_msg = replay_st.message;
                replay_msg_until = std::chrono::steady_clock::now() + std::chrono::seconds(5);
            }
            // 0.9.16: aviso corto al empezar a grabar una pelea (SAVE REPLAYS encendido).
            if (replay_st.rec_id != replay_rec_seen) {
                if (replay_rec_seen != ~0u) show_note("REC: RECORDING THIS FIGHT", 2500);
                replay_rec_seen = replay_st.rec_id;
            }
            const bool replay_msg_on = !replay_msg.empty() && std::chrono::steady_clock::now() < replay_msg_until;
            const bool replay_vis = ui_ok && (replay_st.playing || replay_msg_on);
            const bool quit_vis = ui_ok && window.quit_prompt();  // 9.9b: "PRESS ESC AGAIN TO EXIT"
            // 0.9.25: mandos estables: aviso cuando el mando de un jugador se desconecta o vuelve.
            if (std::string pad_note = window.take_pad_notice(); !pad_note.empty()) show_note(pad_note, 3000);
            if (!g_note_text.empty() && std::chrono::steady_clock::now() >= g_note_until) g_note_text.clear();
            const bool note_vis = ui_ok && !g_note_text.empty() && !menu.is_open() && !system.is_open();
            const bool upd_vis = ui_ok && !menu.is_open() && !system.is_open() &&
                                 (upd_open || (upd_out != std::chrono::steady_clock::time_point{} &&
                                               std::chrono::steady_clock::now() - upd_out < std::chrono::milliseconds(200)));
            ui_visible = false;
            if (ui_ok && (show_fps || net_hud || combo_vis || meter_vis || boxes_vis || dummy_vis || replay_vis || quit_vis || note_vis || upd_vis || menu.is_open() || system.is_open())) {
                // El cuadro va como sin overlay (la GPU lo copia, sin pasar por la CPU) y todo el texto
                // va en la capa, a la resolucion con que la ventana muestra el cuadro.
                if (shown_from_renderer)
                    presenter.upload_buffer(cmd, offscreen.pixel_buffer(), shown.width, shown.height);
                else
                    presenter.upload(cmd, source_px(), shown.width, shown.height);
                const std::uint32_t w = shown.width, h = shown.height;
                const VkExtent2D le = dream::render::vk::Presenter::layer_extent(window.extent(), w, h);
                // 9.13 (como el menu del port PS2): con un menu abierto la capa cubre toda la ventana, a su
                // resolucion. El menu se dibuja 1:1 (letras de pixeles enteros, nitidas) y usa tambien el ancho
                // del overlay; lo demas sigue sobre el cuadro 4:3, en el centro.
                const bool full = menu.is_open() || system.is_open();
                const VkExtent2D ext = window.extent();
                const VkExtent2D lay = full && ext.width && ext.height ? ext : le;
                const int view_x = static_cast<int>(lay.width - le.width) / 2, view_y = static_cast<int>(lay.height - le.height) / 2;
                ui_draw_w = full ? lay.width : w;  // para llevar el raton a las coordenadas del menu
                ui_draw_h = full ? lay.height : h;
                auto draw_ui = [&](std::uint32_t* px) {
                    if (full) dream::render::set_layer_view(view_x, view_y, le.width, le.height, w, h);
                    if (boxes_vis) draw_hitboxes(px, w, h, box_view);
                    if (combo_vis) draw_combo(px, w, h);
                    if (meter_vis) draw_frame_meter(px, w, h, meter_view);
                    if (dummy_vis) draw_dummy(px, w, h, dummy_view, point_note);
                    replay_meter_top = meter_vis && settings.meter_top;  // 0.9.16: el cartel baja si el medidor va arriba
                    if (replay_vis) draw_replay(px, w, h, replay_st, replay_msg_on);
                    if (show_fps) draw_counter(px, w, h);
                    if (net_hud) draw_net_hud(px, w, h);
                    if (quit_vis) draw_quit_prompt(px, w, h);
                    if (note_vis) draw_note(px, w, h, g_note_text);
                    if (upd_vis) draw_update_prompt(px, w, h);  // 0.9.26
                    if (full) dream::render::set_layer_view(0, 0, lay.width, lay.height, lay.width, lay.height);
                    if (menu.is_open())
                        menu.draw(px, lay.width, lay.width, lay.height, window.devices());
                    else if (system.is_open())
                        system.draw(px, lay.width, lay.width, lay.height);
                };
                std::uint32_t unused = 0;
                dream::render::begin_layer(nullptr, lay.width, lay.height, w, h);
                draw_ui(&unused);
                const std::uint64_t hash = dream::render::end_layer();
                ++ui_frames;
                if (lay.width && lay.height && (hash != ui_hash || !ui_uploaded)) {
                    ui_buf.assign(static_cast<std::size_t>(lay.width) * lay.height, 0u);
                    dream::render::begin_layer(ui_buf.data(), lay.width, lay.height, w, h);
                    draw_ui(ui_buf.data());
                    dream::render::end_layer();
                    ui_uploaded = ui_layer.upload(cmd, ui_buf.data(), lay.width, lay.height);
                    ui_box = layer_box(ui_buf.data(), lay.width, lay.height);
                    ui_hash = hash;
                    ++ui_uploads;
                }
                ui_visible = ui_uploaded;
            } else
            if ((show_fps || net_hud) && !net_banner && !menu.is_open() && !system.is_open() &&
                shown_from_renderer) {
                // Solo el contador: se dibuja en el buffer de lectura del renderer (memoria del
                // host, ya leida por la GPU) y la GPU copia ese buffer como en el camino sin
                // overlay. Evita copiar el cuadro entero por la CPU y leer el staging, que es
                // memoria write-combined. El cuadro siguiente sobrescribe el buffer completo.
                if (show_fps)
                    draw_counter(const_cast<std::uint32_t*>(offscreen.pixels()), shown.width,
                                 shown.height);
                if (net_hud)
                    draw_net_hud(const_cast<std::uint32_t*>(offscreen.pixels()), shown.width,
                                 shown.height);
                presenter.upload_buffer(cmd, offscreen.pixel_buffer(), shown.width, shown.height);
            } else if (show_fps || net_hud || menu.is_open() || system.is_open()) {
                // Los menus mezclan con el fondo (leen cada pixel). Dibujarlos sobre el staging, que
                // es memoria write-combined (en una GPU dedicada con ReBAR, memoria de video al otro
                // lado del PCIe), costaba varios ms por cuadro y en red frenaba tambien al rival.
                // Se dibujan en una copia en memoria normal y el staging solo recibe la escritura.
                const std::size_t count = static_cast<std::size_t>(shown.width) * shown.height;
                const std::uint32_t* source = source_px();
                overlay_scratch_.assign(source, source + count);
                std::uint32_t* px = overlay_scratch_.data();
                const std::uint32_t w = shown.width, h = shown.height;
                if (show_fps)
                    draw_counter(px, w, h);
                if (net_hud)
                    draw_net_hud(px, w, h);
                // Last, so the screen sits over the counter rather than under it.
                ui_draw_w = w;  // 9.13: el raton (sin capa, el menu va sobre el cuadro)
                ui_draw_h = h;
                if (menu.is_open())
                    menu.draw(px, w, w, h, window.devices());
                else if (system.is_open())
                    system.draw(px, w, w, h);
                presenter.upload(cmd, px, w, h);
            } else if (shown_from_renderer)
                presenter.upload_buffer(cmd, offscreen.pixel_buffer(), shown.width, shown.height);
            else
                presenter.upload(cmd, source_px(), shown.width, shown.height);
        }
#ifdef KOFXI_WINDOWS_UI
        prepare_artwork(cmd);
        update_panels(cmd);
#endif
        { PresentStageTiming stage_timing{*this, 4};
            VkClearValue clears[2]{};
            clears[0].color = {{0.0f, 0.0f, 0.0f, 1.0f}};
            clears[1].depthStencil = {0.0f, 0};
            VkRenderPassBeginInfo rpbi{};
            rpbi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            rpbi.renderPass = window.render_pass();
            rpbi.framebuffer = window.framebuffer(image);
            rpbi.renderArea.extent = window.extent();
            rpbi.clearValueCount = 2;
            rpbi.pClearValues = clears;
            vkCmdBeginRenderPass(cmd, &rpbi, VK_SUBPASS_CONTENTS_INLINE);
            const VkViewport viewport{0.0f,
                                      0.0f,
                                      static_cast<float>(window.extent().width),
                                      static_cast<float>(window.extent().height),
                                      0.0f,
                                      1.0f};
            const VkRect2D scissor{{0, 0}, window.extent()};
            vkCmdSetViewport(cmd, 0, 1, &viewport);
            vkCmdSetScissor(cmd, 0, 1, &scissor);
#ifdef KOFXI_WINDOWS_UI
            // 9.13 (como el port PS2): los laterales son el fondo; el juego se dibuja encima.
            if (display.overlay_enabled && artwork_ready && overlay_fits()) {
                // 0.9.28: no detras del cuadro del juego, que es opaco y lo tapa (misma imagen, menos pixeles).
                const VkRect2D hole = presenter.frame_rect(window.extent());
                artwork.draw(cmd, window.extent(), &hole);
            }
#endif
            presenter.draw(cmd, window.extent());
#ifdef KOFXI_WINDOWS_UI
            if (panels_active)
                for (unsigned i = 0; i < 2; ++i)
                    if (panel_visible[i])
                        panel_layer[i].draw_layer_at(cmd, window.extent(), i == 0 ? layout.left_x : layout.right_x, 0);
#endif
            if (ui_visible)
                ui_layer.draw_layer(cmd, window.extent(), &ui_box);
            vkCmdEndRenderPass(cmd);
        }
        { PresentStageTiming stage_timing{*this, 5};
            if (shot_presented &&
                (window.pressed(dream::render::vk::Control::Screenshot) ||
                 window.pressed(dream::render::vk::Control::Capture) ||
                 (screenshot_at && presented + 1 == screenshot_at) ||
                 (capture_at && presented + 1 == capture_at)))
                window.capture_pixels(cmd, image);
            if (!window.end_frame(image))
                window.recreate_swapchain();
        }
        ++presented;
        if (frame_poll != std::chrono::steady_clock::time_point{}) {
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - frame_poll).count();
            if (ms < 200) {  // (pausas del menu o de la red no cuentan)
                lat_sum_ms += ms;
                lat_max_ms = std::max(lat_max_ms, ms);
                ++lat_n;
                // 0.9.23: la lectura en pantalla (FPS + STATS): promedio del ultimo segundo.
                lat_show_sum += ms;
                if (++lat_show_n >= 60) {
                    lat_shown_ms = lat_show_sum / lat_show_n;
                    lat_show_sum = 0;
                    lat_show_n = 0;
                }
            }
            frame_poll = {};
        }
        // 0.9.23: un corte de sonido con el run-ahead andando lo baja (el PC no alcanza).
        if (g_live_sink) {
            if (ra_starved_known && g_live_sink->starved > ra_starved_seen) ra_auto::audio_short();
            ra_starved_seen = g_live_sink->starved;
            ra_starved_known = true;
        }
        // Cada 30 s en startup.log: cuanto tarda lo que se leyo del control en llegar a la pantalla.
        if (presented % 1800 == 0 && lat_n) {
            static const char* const kModes[] = {"VSYNC", "IMMEDIATE", "MAILBOX"};
            std::printf("latencia: control->pantalla prom %.1f ms, max %.1f ms (%llu cuadros); espera GPU prom %.1f ms; "
                        "INPUT LAG %s, PRESENT %s, RUN-AHEAD %u\n",
                        lat_sum_ms / static_cast<double>(lat_n), lat_max_ms, static_cast<unsigned long long>(lat_n),
                        acquire_sum_ms / 1800.0, settings.low_latency ? "LOW" : "CLASSIC",
                        kModes[std::min(settings.present, 2u)], kofxi_runahead_active() ? 1u : 0u);
            lat_sum_ms = lat_max_ms = 0;
            lat_n = 0;
        }
        if (presented % 1800 == 0) acquire_sum_ms = 0;
        if (window.pressed(dream::render::vk::Control::ToggleFps)) {
            show_fps = !show_fps;
            fps_mark = {};  // start the next average fresh rather than from whenever it last ran
            // Se guarda como la opcion FPS + STATS del menu (fase 9.4b).
            settings.show_fps = show_fps;
            settings_dirty = true;
        }
        // Diagnostico (pruebas 4f): cola de audio por segundo en los primeros 8 s de la partida en red, para
        // el sonido que se corta al llegar a la seleccion en el primer arranque.
        {
            static int audio_sec = 0;
            static std::chrono::steady_clock::time_point audio_t0{};
            KofxiNetStatus ans;
            if (g_live_sink && audio_sec < 8 && kofxi_net_status(ans) && ans.started && !ans.prefix) {
                const auto now = std::chrono::steady_clock::now();
                if (audio_t0 == std::chrono::steady_clock::time_point{}) audio_t0 = now;
                if (now - audio_t0 >= std::chrono::seconds(audio_sec + 1)) {
                    ++audio_sec;
                    std::printf("audio red: segundo %d: cola %u muestras, cortes %llu, descartadas %llu\n", audio_sec,
                                g_live_sink->queued_samples(), static_cast<unsigned long long>(g_live_sink->starved),
                                static_cast<unsigned long long>(g_live_sink->dropped));
                }
            }
        }
        if (window.pressed(dream::render::vk::Control::ToggleNames)) {
            settings.set_players_state((settings.players_state() + 1u) % 3u);  // apagado, nombre, nombre + marcador
            settings_dirty = true;
            std::printf("jugadores en pantalla: %s (F7)\n",
                        settings.players_state() == 0 ? "no" : settings.players_state() == 1 ? "nombre" : "nombre + marcador");
        }
        if (window.pressed(dream::render::vk::Control::Mute)) {
            g_host_muted = !g_host_muted;
            std::printf("audio: %s (F9)\n", g_host_muted ? "muted" : "unmuted");
        }
        training_keys();
        if (window.pressed(dream::render::vk::Control::Screenshot))
            screenshot();
        if (window.pressed(dream::render::vk::Control::Capture))
            capture();
        if (screenshot_at && presented == screenshot_at)
            screenshot();
        if (capture_at && presented == capture_at)
            capture();
    }

    // What the player is pressing, as a Maple controller sees it. The buttons are active low.
    //
    // Everything here comes through the player's bindings rather than off fixed keys, so a pad and
    // the keyboard are both live and either can be rebound. The stick and the triggers are read as
    // values rather than as flags: a real pad's travel reaches the guest, and a keyboard still
    // produces the extremes it always did, because a digital source reads a full 1.0.
    // Fase 10.5: al cerrar un menu, los botones que siguen apretados (el que cerro el menu) no llegan al
    // juego hasta soltarlos. Antes, salir del menu con un boton tambien elegia un personaje.
    mutable std::uint16_t input_gate[2] = {0, 0};
    bool endset_block = false;  // 0.9.25: SET OVER abierta
    unsigned newset_seen = 0;   // 0.9.26: sets nuevos ya anunciados
    unsigned backsel_seen = 0;  // 0.9.26: vueltas a la seleccion ya anunciadas
    bool menu_was_open = false;
    void arm_input_gate() {
        for (unsigned p = 0; p < 2; ++p) {
            input_gate[p] = 0;
            dream::maple::ControllerState now;
            read_controls_raw(now, p);
            input_gate[p] = static_cast<std::uint16_t>(~now.buttons);
        }
    }
    std::chrono::steady_clock::time_point board_test_until{};  // F2 > System > BOARD TEST (9.9.1)
    mutable dream::render::SocdState socd_state[2];
    void read_controls(dream::maple::ControllerState& pad, unsigned player = 0) const {
        read_controls_raw(pad, player);
        if (player < 2)  // 0.9.19: CONTROLS > OPPOSITE DIRECTIONS, antes de que llegue al juego, a la red o a una repeticion
            pad.buttons = static_cast<std::uint16_t>(
                ~dream::render::socd_clean(static_cast<std::uint16_t>(~pad.buttons), settings.socd, socd_state[player]));
        if (player == 0 && endset_block) pad.buttons = 0xFFFFu;  // 0.9.25: SET OVER: los botones son de la pantalla
        if (upd_open) pad.buttons = 0xFFFFu;  // 0.9.26: aviso de version nueva abierto
        if (player < 2 && input_gate[player]) {
            const auto held = static_cast<std::uint16_t>(~pad.buttons);
            input_gate[player] &= held;  // lo que se solto ya vuelve a contar
            pad.buttons = static_cast<std::uint16_t>(pad.buttons | input_gate[player]);
        }
        if (player == 0 && std::chrono::steady_clock::now() < board_test_until)
            pad.buttons = static_cast<std::uint16_t>(pad.buttons & ~(1u << 13));  // TEST (activo en bajo)
        if (player < 2 && !(pad.buttons & (1u << 13))) ra_auto::board_test();  // 0.9.26.1: sin run-ahead en el menu
    }
    void read_controls_raw(dream::maple::ControllerState& pad, unsigned player = 0) const {
        using dream::render::PadControl;
        std::uint16_t held = 0;
        if (window.pad_held(PadControl::Up, player))
            held |= dream::maple::kUp;
        if (window.pad_held(PadControl::Down, player))
            held |= dream::maple::kDown;
        if (window.pad_held(PadControl::Left, player))
            held |= dream::maple::kLeft;
        if (window.pad_held(PadControl::Right, player))
            held |= dream::maple::kRight;
        if (window.pad_held(PadControl::A, player))
            held |= dream::maple::kA;
        if (window.pad_held(PadControl::B, player))
            held |= dream::maple::kB;
        if (window.pad_held(PadControl::C, player))
            held |= dream::maple::kC;
        if (window.pad_held(PadControl::Coin, player))
            held |= dream::maple::kD;
        if (window.pad_held(PadControl::Service, player))
            held |= 1u << 12;
        if (window.pad_held(PadControl::Test, player))
            held |= 1u << 13;
        if (window.pad_held(PadControl::X, player))
            held |= dream::maple::kX;
        if (window.pad_held(PadControl::Y, player))
            held |= dream::maple::kY;
        if (window.pad_held(PadControl::Start, player))
            held |= dream::maple::kStart;
        pad.buttons = static_cast<std::uint16_t>(0xFFFFu & ~held);
        pad.joy_x = dream::maple::axis_byte(window.pad_value(PadControl::StickLeft, player),
                                            window.pad_value(PadControl::StickRight, player));
        pad.joy_y = dream::maple::axis_byte(window.pad_value(PadControl::StickUp, player),
                                            window.pad_value(PadControl::StickDown, player));
        pad.ltrigger = dream::maple::trigger_byte(window.pad_value(PadControl::LeftTrigger, player));
        pad.rtrigger = dream::maple::trigger_byte(window.pad_value(PadControl::RightTrigger, player));
    }

    // --- the binding screen --------------------------------------------------------------------

    // Its keys are the launcher's fixed ones, never the player's: rebinding the game's buttons can
    // never take away the way back out. Called once per poll, running or paused.
    void apply_display_action(dream::render::SystemMenu::Action action) {
#ifdef KOFXI_WINDOWS_UI
        if (action == dream::render::SystemMenu::Action::ToggleFullscreen)
            toggle_fullscreen();
#else
        (void)action;
#endif
    }

    std::chrono::steady_clock::time_point pad_test_back_at{};
    // Fase 10.5: version en el menu y codigo de partida copiado al portapapeles.
    bool update_started = false, update_shown = false, update_restarting = false;
    bool remap_from_controllers = false;  // para volver con el cursor en QUICK REMAP
    bool replay_was_playing = false;
    int replay_back_to_list = -1;  // repeticion elegida en la lista (se vuelve a ella al terminar)
    std::uint32_t replay_msg_seen = 0;
    std::uint32_t replay_rec_seen = ~0u;  // 0.9.16: aviso REC
    std::chrono::steady_clock::time_point replay_msg_until{};
    std::string replay_msg;
    std::string copied_code;
    // 0.9.20: chat (lineas en pantalla unos segundos) y aviso del fin de cada pelea versus en red.
    bool chat_hotkey = false;
    struct ChatShown {
        KofxiChatLine line;
        std::chrono::steady_clock::time_point until;
    };
    std::deque<ChatShown> chat_lines;
    // 0.9.24: linea de chat como en Fightcade (T o Tab, escribir, Enter). El juego sigue y el control juega; el
    // teclado escribe. Mientras esta abierta se ven las ultimas lineas de la sesion (chat_history).
    bool chat_typing = false;
    bool chat_from_pad = false;  // 0.9.25: abierta desde la rueda (A): sin teclado fisico, se cierra sola si no se usa
    std::chrono::steady_clock::time_point chat_last_key{};
    std::string chat_draft;
    std::deque<KofxiChatLine> chat_history;
    std::string chat_note;  // aviso corto debajo de la linea (chat apagado del rival, etc.)
    std::chrono::steady_clock::time_point chat_note_until{};
    void chat_open(bool from_pad = false) {
        chat_typing = true;
        chat_from_pad = from_pad;
        chat_last_key = std::chrono::steady_clock::now();
        chat_draft.clear();
        window.set_text_mode(true);
        kofxi_net_chat_state(true, !settings.net_chat);
    }
    void chat_close() {
        if (!chat_typing) return;
        chat_typing = false;
        chat_draft.clear();
        window.set_text_mode(false);
        kofxi_net_chat_state(false, !settings.net_chat);
    }
    // Lo tecleado desde el cuadro anterior. Enter manda, Esc cierra, retroceso borra.
    void chat_pump_typing() {
        KofxiNetStatus ns;
        if (!kofxi_net_status(ns) || !ns.started || ns.prefix || ns.remote_gone || system.is_open() || menu.is_open()) {
            chat_close();
            return;
        }
        if (!window.typed().empty()) chat_last_key = std::chrono::steady_clock::now();
        // 0.9.25: abierta con el mando (Steam Deck, sin teclado fisico) y sin escribir nada en 30 s: se cierra.
        if (chat_from_pad && std::chrono::steady_clock::now() - chat_last_key > std::chrono::seconds(30)) {
            chat_close();
            return;
        }
        for (const char c : window.typed()) {
            if (c == '\r') {
                if (!chat_draft.empty()) kofxi_net_chat_send(chat_draft);
                chat_close();
                return;
            }
            if (c == '\x1b') {
                chat_close();
                return;
            }
            if (c == '\b') {
                if (!chat_draft.empty()) chat_draft.pop_back();
                continue;
            }
            if (c == '\x16' || c == '|') continue;  // Ctrl+V: lo pegado sigue como texto normal
            if (chat_draft.size() < kKofxiChatMax && c >= 32 && c < 127 && !(c == ' ' && chat_draft.empty())) chat_draft += c;
        }
    }
    unsigned fight_event_seen = 0;
    std::chrono::steady_clock::time_point fight_event_until{};
    // 0.9.19: SYSTEM > COPY REPORT. Lo justo para un reporte: version, sistema, GPU, ajustes que cambian el
    // comportamiento, el ultimo cierre (logs/crash.txt) y el final de logs/startup.log, con la carpeta del usuario
    // cambiada por ~ (no se manda el nombre del usuario).
    std::string build_report() {
        std::string r = "KOF XI report\nVersion: ";
        r += kofxi::compat_id();
#if defined(_WIN32)
        r += "\nSystem: Windows";
#elif defined(__APPLE__)
        r += "\nSystem: macOS";
#else
        r += is_steam_deck() ? "\nSystem: Linux (Steam Deck)" : "\nSystem: Linux";
        if (std::getenv("APPIMAGE")) r += ", AppImage";
#endif
        r += "\nCPU: " + kofxi_cpu_name() + " (" + std::to_string(std::thread::hardware_concurrency()) + " threads)";
        if (const unsigned mb = kofxi_ram_mb()) {
            char ram[32];
            std::snprintf(ram, sizeof ram, "%.1f GB", mb / 1024.0);
            r += std::string("\nRAM: ") + ram;
        }
        r += "\nGPU: " + window.context().caps().device_name;
        // 0.9.28: lo que cuesta dibujar: tamano de la imagen, pantalla completa y los paneles de los costados.
        const VkExtent2D ext = window.extent();
        r += "\nScreen: " + std::to_string(ext.width) + "x" + std::to_string(ext.height) +
#ifdef KOFXI_WINDOWS_UI
             (window.fullscreen() ? ", full screen" : ", window") +
#endif
             ", shape " + (settings.window_wide ? "16:9" : "4:3") + ", side panels " + (panels_active ? "on" : "off") +
             ", input history " + (settings.input_history ? "on" : "off") + ", show fps " + (settings.show_fps ? "on" : "off");
        static const char* const kPresent[] = {"vsync", "immediate", "mailbox"};
        static const char* const kSocd[] = {"neutral", "up priority", "last input", "off"};
        r += std::string("\nSettings: latency mode ") + (settings.low_latency ? "low" : "classic") + ", run-ahead " +
             (settings.run_ahead == 2 ? "auto" : settings.run_ahead ? "1" : "off") + ", present " + kPresent[std::min(settings.present, 2u)] +
             ", opposite directions " + kSocd[std::min(settings.socd, 3u)];
        if (std::ifstream crash{"logs/crash.txt"}) {
            std::string line, what, version;
            while (std::getline(crash, line)) {
                if (line.rfind("what: ", 0) == 0) what = line.substr(6);
                if (line.rfind("version: ", 0) == 0) version = line.substr(9);
                if (!what.empty() && !version.empty()) break;
            }
            std::error_code ec;
            const auto when = std::filesystem::last_write_time("logs/crash.txt", ec);
            const auto age = ec ? 0 : std::chrono::duration_cast<std::chrono::minutes>(
                                          std::filesystem::file_time_type::clock::now() - when).count();
            r += "\nLast crash: " + what + " (" + version + ", " + std::to_string(age / 60) + " h " +
                 std::to_string(age % 60) + " min ago; logs/crash.txt)";
        } else {
            r += "\nLast crash: none";
        }
        r += "\n\nEnd of logs/startup.log:\n" + kofxi::log_tail("logs/startup.log", 40);
        for (const char* var : {"HOME", "USERPROFILE"}) {
            const char* home = std::getenv(var);
            if (!home || std::strlen(home) < 4) continue;
            for (std::size_t at = 0; (at = r.find(home, at)) != std::string::npos;) r.replace(at, std::strlen(home), "~");
        }
        return r;
    }
    // Remapeo rapido en CONTROLLER TEST (fase 9.4): mantener START 2 s y luego pulsar, uno por uno,
    // A B C D E START COIN. Teclas van al teclado del jugador 1 y botones o ejes a su mando.
    int remap_step = -1;
    bool remap_need_release = false;   // esperar a soltar todo antes de pedir el siguiente
    bool remap_hold_blocked = false;   // START sigue apretado desde el remapeo anterior
    std::chrono::steady_clock::time_point remap_hold_at{}, remap_next_at{};
    bool remap_changed = false;

    static constexpr dream::render::PadControl kRemapControls[7] = {
        dream::render::PadControl::A, dream::render::PadControl::X, dream::render::PadControl::B,
        dream::render::PadControl::Y, dream::render::PadControl::C, dream::render::PadControl::Start,
        dream::render::PadControl::Coin};
    static constexpr const char* kRemapNames[7] = {"A LP", "B LK", "C HP", "D HK", "E", "START", "COIN"};

    void remap_stop(const std::string& last) {
        if (remap_step >= 0) window.cancel_capture();
        remap_step = -1;
        remap_need_release = false;
        remap_hold_at = {};
        system.set_remap(-1, last);
        system.set_remap_hold(0);
        if (remap_changed) {
            remap_changed = false;
            if (bindings_path.empty()) return;
            bool ok = false;
#ifdef KOFXI_WINDOWS_UI
            if (std::filesystem::path(bindings_path).extension() == ".toml")
                ok = kofxi::desktop::store_profile(bindings_path, kofxi::desktop::ProfilePart::bindings,
                                                   window.bindings().to_text());
            else
#endif
            {
                std::ofstream out(bindings_path, std::ios::binary);
                const std::string text = window.bindings().to_text();
                out.write(text.data(), static_cast<std::streamsize>(text.size()));
                ok = static_cast<bool>(out);
            }
            std::printf(ok ? "remapeo rapido guardado en %s\n" : "no se pudo guardar el remapeo en %s\n",
                        bindings_path.c_str());
        }
    }

    // Empieza el remapeo rapido (START mantenido en TEST CONTROLLER, o QUICK REMAP en CONTROLLERS).
    void remap_begin() {
        remap_step = 0;
        remap_need_release = true;
        remap_hold_blocked = true;
        remap_changed = false;
        system.set_remap_hold(0);
        system.set_remap(0, "RELEASE ALL BUTTONS");
    }

    // Devuelve true si el remapeo se quedo con este cuadro.
    bool remap_pump(std::uint16_t buttons) {
        using dream::render::BindSource;
        const auto now = std::chrono::steady_clock::now();
        const bool start_down = (buttons & dream::maple::kStart) == 0;
        if (remap_step < 0) {
            if (!start_down) {
                remap_hold_blocked = false;
                remap_hold_at = {};
                system.set_remap_hold(0);
                return false;
            }
            if (remap_hold_blocked) return false;
            if (remap_hold_at == std::chrono::steady_clock::time_point{}) remap_hold_at = now;
            const float held = std::chrono::duration<float>(now - remap_hold_at).count();
            system.set_remap_hold(held / 2.0f);
            if (held < 2.0f) return false;
            remap_begin();
            return true;
        }
        if (remap_need_release) {
            // Todo suelto (lo que el juego ve) y un respiro, para que el boton recien asignado o un
            // gatillo que sigue moviendose no cuenten tambien para el siguiente.
            constexpr std::uint16_t kButtons = 0x0E0Fu;  // A B C E START, D (bit 9), B LK (10), COIN (11)
            const bool all_up = (buttons & kButtons) == kButtons;
            if (!all_up || now < remap_next_at) return true;
            remap_need_release = false;
            window.begin_capture(dream::render::vk::Window::CaptureFilter::Any);
            return true;
        }
        dream::render::Binding got;
        bool cancelled = false;
        if (!window.take_capture(got, cancelled)) return true;
        const std::string name = kRemapNames[remap_step];
        std::string last;
        if (got.source == BindSource::Key && got.code.size() >= 2 && got.code[0] == 'F' &&
            std::isdigit(static_cast<unsigned char>(got.code[1]))) {
            // F2, F10, F11... son teclas del programa: se ignoran y se vuelve a pedir el mismo boton.
            window.begin_capture(dream::render::vk::Window::CaptureFilter::Any);
            system.set_remap(remap_step, "F KEYS ARE RESERVED, TRY ANOTHER");
            return true;
        }
        auto b = window.bindings();
        const auto c = kRemapControls[remap_step];
        // P2 (desde CONTROLLERS, fase 10.4) usa su propio teclado y mando.
        const bool p2 = system.pad_test_player() == 1;
        auto& keys = p2 ? b.keyboard2 : b.keyboard;
        auto& pads = p2 ? b.gamepad2 : b.gamepad;
        if (cancelled) {
            last = name + ": SKIPPED";
        } else if (!got.bound()) {
            keys[c] = {};
            last = name + ": KEY CLEARED";
            remap_changed = true;
        } else {
            auto& dev = got.source == BindSource::Key ? keys : pads;
            // La misma tecla o boton no puede quedar en dos controles a la vez.
            for (auto& other : dev.b)
                if (other == got) other = {};
            // El teclado es uno solo: una tecla tomada por un jugador se libera del otro.
            if (got.source == BindSource::Key)
                for (auto& other : (p2 ? b.keyboard : b.keyboard2).b)
                    if (other == got) other = {};
            dev[c] = got;
            last = name + (got.source == BindSource::Key ? ": KEY " : ": PAD ") + got.label();
            remap_changed = true;
        }
        window.set_bindings(b);
        std::printf("remapeo rapido: %s\n", last.c_str());
        if (++remap_step >= 7) {
            remap_stop(remap_changed ? "REMAP SAVED. " + last : "NOTHING CHANGED");
            remap_hold_blocked = true;
            return true;
        }
        remap_need_release = true;
        remap_next_at = now + std::chrono::milliseconds(200);
        system.set_remap(remap_step, last);
        return true;
    }

    void pump_menu() {
        using dream::render::vk::Control;
        // Escape does two things a keystroke apart: leave the screen, then end the run. The key has
        // to be let go before it means the second one. Without this, closing the screen with escape
        // re-arms quit under a finger that is still down, and one key repeat ends the run -- which
        // from the outside is indistinguishable from a crash.
        if (rearm_escape && !window.held(Control::Back)) {
            rearm_escape = false;
            window.set_escape_quits(true);
        }
        net_records_tick();    // 0.9.26: historial por rival, resumen de la sesion y archivos para transmision
        update_prompt_tick();  // 0.9.26: aviso de version nueva
        if (update_prompt_input()) return;
        {   // 0.9.24: rueda de frases con el mando, solo en plena partida en red y con el chat encendido.
            KofxiNetStatus wn;
            const bool match = kofxi_net_status(wn) && wn.started && !wn.prefix && !wn.remote_gone;
            static const int kWheelButton[] = {SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_RIGHT_STICK,
                                               SDL_GAMEPAD_BUTTON_LEFT_STICK, -1};
            const bool on = match && settings.net_chat && !system.is_open() && !menu.is_open();
            window.set_quick_wheel(on ? kWheelButton[settings.net_wheel % 4] : -1);
            const int pick = window.take_quick_wheel();
            if (on && pick >= 0 && pick < 8) kofxi_net_chat_send(dream::render::quick_phrase(settings, static_cast<unsigned>(pick)));
            // 0.9.25: A con la rueda abierta: escribir un mensaje (en la Steam Deck abre su teclado en pantalla).
            if (window.take_quick_wheel_type() && on && !chat_typing) chat_open(true);
            window.set_screen_keyboard(chat_typing);  // solo la linea de chat: en el menu se edita con el mando
        }
        if (chat_typing) {  // 0.9.24: el teclado es del chat hasta Enter o Esc
            chat_pump_typing();
            return;
        }
        if ((window.pressed(Control::Options) || window.pressed(Control::Menu)) &&
            !(menu.is_open() && menu.awaiting())) {
            chat_hotkey = false;
            if (system.is_open()) close_system();
            else open_system();
            return;
        }
        // 0.9.24: T o Tab abren la linea de chat sobre el juego, como en Fightcade (antes abrian el menu).
        if (window.pressed(Control::Chat) && !system.is_open() && !menu.is_open()) {
            KofxiNetStatus chat_net;
            if (kofxi_net_status(chat_net) && chat_net.started && !chat_net.prefix && !chat_net.remote_gone) {
                if (!settings.net_chat) {
                    chat_note = "CHAT IS OFF: NETPLAY INFO > CHAT";
                    chat_note_until = std::chrono::steady_clock::now() + std::chrono::seconds(3);
                } else {
                    chat_open();
                }
                return;
            }
        }
        {   // 0.9.26: set nuevo en la misma sesion: cartel "SET 2 · FT3".
            KofxiNetStatus nsn;
            if (kofxi_net_status(nsn) && nsn.newset_count != newset_seen) {
                if (nsn.newset_count > newset_seen)
                    show_note("SET " + std::to_string(nsn.sets[0] + nsn.sets[1] + 1) +
                                  (nsn.ft ? "  -  FT" + std::to_string(nsn.ft) : std::string()),
                              2500);
                newset_seen = nsn.newset_count;
            }
            if (kofxi_net_status(nsn) && nsn.backselect_count != backsel_seen) {  // 0.9.26: BACK TO SELECT
                if (nsn.backselect_count > backsel_seen)
                    show_note((nsn.backselect_side == 3 || nsn.backselect_side == static_cast<unsigned>(nsn.player)
                                   ? std::string("BACK TO CHARACTER SELECT")
                                   : std::string(nsn.peer_name[0] ? nsn.peer_name : "OPPONENT") + ": BACK TO CHARACTER SELECT") +
                                  (nsn.ft ? "  -  SET " + std::to_string(nsn.score[0]) + " - " + std::to_string(nsn.score[1])
                                          : std::string()),
                              3000);
                backsel_seen = nsn.backselect_count;
            }
        }
        {   // 0.9.25: SET OVER: A / Enter NEW SET, B / Esc LEAVE. 0.9.25.1: sin cambiar el formato (el siguiente set
            // es el mismo; para otro, LEAVE y Netplay > Set del anfitrion): con propuestas cruzadas podia no haber acuerdo.
            KofxiNetStatus es;
            const bool open = kofxi_net_status(es) && es.endset_open && !es.remote_gone;
            if (open != endset_block) {
                endset_block = open;
                if (open) {
                    window.set_escape_quits(false);
                } else {
                    arm_input_gate();      // lo que quedo apretado no llega al juego
                    rearm_escape = true;   // Esc vuelve a cerrar el juego al soltarla
                }
            }
            if (open && !system.is_open() && !menu.is_open()) {
                if (es.endset_starting) return;  // 0.9.26: ya decidido; empieza el set nuevo
                if (window.pressed(Control::A) || window.pressed(Control::Start)) kofxi_net_endset_action(1);
                else if (window.pressed(Control::B) || window.pressed(Control::Back)) kofxi_net_endset_action(2);
                return;
            }
        }
        if (!system.is_open()) chat_hotkey = false;
        // Repeticion (fase 11): Enter pausa, derecha avanza un cuadro en pausa, arriba/abajo cambian la
        // velocidad, W/RT saltan al round siguiente y Esc/B vuelven al juego. Esc no cierra el juego.
        {
            int code = 0;
            if (kofxi_replay_verify_finished(code)) {
                g_verify_exit = code;
                throw StopRun{"verificacion de repeticiones terminada"};
            }
        }
        if (kofxi_replay_playing()) {
            window.set_escape_quits(false);
            replay_was_playing = true;
            if (!system.is_open() && !menu.is_open()) {
                if (!kofxi_replay_in_takeover() && (window.pressed(Control::Back) || window.pressed(Control::B))) {
                    replay_set_queue.clear();  // 0.9.25: salir de una pelea corta tambien el resto del set
                    if (kofxi_replay_verifying()) kofxi_replay_verify_abort();
                    else kofxi_replay_stop();
                    return;
                }
                if (kofxi_replay_verifying()) return;  // sin pausa ni velocidades mientras se verifica
                if (kofxi_replay_in_takeover()) return;  // TAKE OVER: el mando juega; se sale por F2 o TRAINING POINT
                if (window.pressed(Control::Start)) kofxi_replay_toggle_pause();
                // 0.9.16: en pausa, derecha/izquierda un cuadro adelante/atras; andando, 5 s adelante/atras.
                const bool rp = kofxi_replay_status().paused;
                if (window.pressed(Control::Right) || window.pressed(Control::A)) {
                    if (rp) kofxi_replay_step();
                    else kofxi_replay_seek(5 * 60);
                }
                if (window.pressed(Control::Left) || window.pressed(Control::X)) kofxi_replay_seek(rp ? -1 : -5 * 60);
                if (window.pressed(Control::Up)) kofxi_replay_change_speed(1);
                if (window.pressed(Control::Down)) kofxi_replay_change_speed(-1);
                if (window.pressed(Control::RightTrigger) || window.pressed(Control::Y)) kofxi_replay_skip_round();
                if (window.pressed(Control::LeftTrigger)) kofxi_replay_restart();
                return;
            }
        } else if (replay_was_playing && !replay_set_queue.empty()) {
            // 0.9.25: set entero: termino una pelea, va la siguiente (Esc o B durante la repeticion corta el set).
            const int next = replay_set_queue.front();
            replay_set_queue.erase(replay_set_queue.begin());
            std::string why;
            if (next >= 0 && next < static_cast<int>(replay_list.size()) &&
                kofxi_replay_play(replay_list[static_cast<std::size_t>(next)].path, why)) {
                replay_set_note(replay_list[static_cast<std::size_t>(next)]);
            } else {
                replay_set_queue.clear();
            }
        } else if (replay_was_playing) {
            replay_was_playing = false;
            // 9.9: al terminar (o al salir con Esc/B) se vuelve a la lista de REPLAYS, con el cursor en
            // la que se vio, por si se quiere ver otra. El juego queda en pausa detras del menu.
            if (replay_back_to_list >= 0 && !system.is_open() && !menu.is_open()) {
                const int pick = replay_back_to_list;
                replay_back_to_list = -1;
                open_system();
                system.open_replays(pick);
            } else if (!system.is_open() && !menu.is_open()) {
                rearm_escape = true;  // Esc vuelve a cerrar el juego al soltarla
            }
            replay_back_to_list = -1;
        }
        // El rival ya no esta: Enter o A vuelven a jugar solo (el juego quedo congelado).
        if (!system.is_open() && !menu.is_open()) {
            KofxiNetStatus ns;
            if (kofxi_net_status(ns) && ns.remote_gone &&
                (window.pressed(Control::Start) || window.pressed(Control::A))) {
                if (reconnecting) {  // 0.9.22: deja de esperar al rival
                    kofxi_net_lobby_cancel();
                    if (net_thread.joinable()) net_thread.join();
                    net_lobby = 0;
                    reconnecting = false;
                }
                net_leave();
                return;
            }
        }
        if (system.is_open() && !menu.is_open() && system.pad_test_open()) {
            // CONTROLLER TEST: todos los botones son para probar. Se sale manteniendo ESC (el boton
            // "atras" del mando tambien es un boton del juego) o con F2.
            dream::maple::ControllerState pad;
            read_controls_raw(pad, system.pad_test_player());  // la prueba muestra todo
            system.set_pad_test(pad.buttons);
            if (remap_pump(pad.buttons)) {
                pad_test_back_at = {};
                return;
            }
            if (window.held(Control::Back)) {
                if (pad_test_back_at == std::chrono::steady_clock::time_point{})
                    pad_test_back_at = std::chrono::steady_clock::now();
                else if (std::chrono::steady_clock::now() - pad_test_back_at > std::chrono::milliseconds(1200)) {
                    pad_test_back_at = {};
                    system.set_remap(-1, "");
                    const unsigned player = system.pad_test_player();
                    if (system.back() == dream::render::SystemMenu::Action::BackToControllers) {
                        open_menu();
                        menu.set_player(player);
                        menu.focus_quick_rows(remap_from_controllers);
                    }
                }
            } else {
                pad_test_back_at = {};
            }
            return;
        }
        if (system.is_open() && !menu.is_open()) {
            if (!window.typed().empty()) system.type_text(window.typed());
            // 9.13: el raton, como en el menu del port PS2: el puntero resalta, el clic izquierdo elige, el
            // derecho vuelve y la rueda mueve.
            bool mouse_choose = false, mouse_back = window.mouse_clicked(3);
            {
                int mx = 0, my = 0;
                if ((window.mouse_moved() || window.mouse_clicked(1)) && menu_point(mx, my)) {
                    const bool over = system.select_at(mx, my);
                    mouse_choose = over && window.mouse_clicked(1);
                }
                if (window.mouse_wheel()) system.move(-window.mouse_wheel());
            }
            if (window.pressed(Control::Back) || mouse_back) {
                if (system.back() == dream::render::SystemMenu::Action::Close) close_system();
                else save_settings_if_dirty();
                return;
            }
            if (window.pressed(Control::Up))
                system.move(-1);
            if (window.pressed(Control::Down))
                system.move(1);
            // Retraso propio en plena partida (fase 10.3): se aplica en el cuadro siguiente.
            // 0.9.27: CONTROLS (PLAYER, DEVICE, DEAD ZONE, TRIGGER RAMP) y lo que piden sus filas.
            {
                dream::render::CtlMenuStatus cs;
                const auto devs = window.devices();
                if (devs.size() > 1) cs.pad[0] = devs[1];
                if (devs.size() > 2) cs.pad[1] = devs[2];
                cs.deadzone = window.bindings().deadzone_percent;
                cs.ramp = window.bindings().trigger_ramp;
                system.set_ctl_status(cs);
            }
            auto ctl_action = [&](dream::render::SystemMenu::Action a) {
                using A = dream::render::SystemMenu::Action;
                if (a == A::Controllers) {
                    open_menu();
                    menu.set_player(system.ctl_player());
                    menu.set_device(system.ctl_device());
                } else if (a == A::CtlRemap) {
                    remap_from_controllers = true;
                    system.open_pad_test(system.ctl_player());
                    remap_hold_blocked = true;
                    remap_begin();
                } else if (a == A::CtlSwap) {
                    window.swap_pads();
                    show_note("CONTROLLERS SWAPPED: P1 <> P2", 2000);
                } else if (a == A::CtlBindings) {
                    auto b = window.bindings();
                    b.deadzone_percent = system.ctl_deadzone();
                    b.trigger_ramp = system.ctl_ramp();
                    window.set_bindings(b);
                    if (!bindings_path.empty() && !save_bindings())
                        std::fprintf(stderr, "cannot write the bindings to %s\n", bindings_path.c_str());
                } else if (a == A::NetCopyCode) {
                    if (!copied_code.empty()) {
                        window.set_clipboard(copied_code);
                        show_note("CODE COPIED: PASTE IT IN WHATSAPP OR DISCORD", 2500);
                    }
                }
            };
            auto adjust_system = [&](int step) {
                const auto a = system.adjust(step);
                apply_display_action(a);
                ctl_action(a);
                if (a == dream::render::SystemMenu::Action::NetDelay && system.net_session_delay() >= 0)
                    kofxi_net_set_local_delay(static_cast<unsigned>(system.net_session_delay()));
            };
            if (window.pressed(Control::Left))
                adjust_system(-1);
            if (window.pressed(Control::Right))
                adjust_system(1);
            // En la fila NAME las letras se escriben: la Z (boton A del menu) o el espacio no deben
            // ademas activar la fila.
            const bool typing = system.on_text_row() && !window.typed().empty();
            if (!typing && (window.pressed(Control::Start) || window.pressed(Control::A) || mouse_choose)) {
                const auto action = system.activate();
                apply_display_action(action);
                if (action == dream::render::SystemMenu::Action::Controllers || action == dream::render::SystemMenu::Action::CtlRemap ||
                    action == dream::render::SystemMenu::Action::CtlSwap || action == dream::render::SystemMenu::Action::CtlBindings ||
                    action == dream::render::SystemMenu::Action::NetCopyCode)
                    ctl_action(action);
                else if (action == dream::render::SystemMenu::Action::Exit)
                    exit_from_system();
                else if (action == dream::render::SystemMenu::Action::Reset)
                    restart_from_system();
                else if (action == dream::render::SystemMenu::Action::Update)
                    start_update_install();
                else if (action == dream::render::SystemMenu::Action::OpenDownloadPage) {
                    std::string page;
                    {
                        std::lock_guard<std::mutex> lock(g_update_mutex);
                        page = g_update_info.page_url;
                    }
                    kofxi_update_open_page(page);
                }
                else if (action == dream::render::SystemMenu::Action::ChatSend) {
                    kofxi_net_chat_send(system.take_chat());  // 0.9.20
                    if (chat_hotkey) {
                        chat_hotkey = false;
                        settings = system.settings();
                        close_system();
                    }
                }
                else if (action == dream::render::SystemMenu::Action::CopyReport) {
                    // 0.9.19: COPY REPORT. 0.9.28: REPORT A PROBLEM: tambien en logs/report.txt (en el modo juego de
                    // Steam Deck el portapapeles no llega al navegador) y la pagina del menu dice como mandarlo.
                    const std::string report = build_report();
                    std::error_code ec;
                    std::filesystem::create_directories("logs", ec);
                    bool saved = false;
                    {
                        std::ofstream out("logs/report.txt", std::ios::binary | std::ios::trunc);
                        saved = static_cast<bool>(out << report << "\n");
                    }
                    window.set_clipboard(report);
                    system.set_report_state(saved, true);
                    std::printf("system menu: REPORT A PROBLEM (logs/report.txt %s)\n", saved ? "guardado" : "sin guardar");
                }
                else if (action == dream::render::SystemMenu::Action::ReportIssue) {
                    std::string ver = kofxi::compat_id();
                    if (const auto plus = ver.find('+'); plus != std::string::npos) ver.resize(plus);
                    kofxi_open_issue_page("[" + ver + "] ",
                        "**What happened:**\n\n\n"
                        "**What you were doing (menu, arcade, netplay, training...):**\n\n\n"
                        "**Report** (F1 > System > Report a Problem copies it: paste it below with Ctrl+V, "
                        "or attach logs/report.txt):\n\n");
                    std::printf("system menu: OPEN ISSUE PAGE\n");
                }
                else if (action == dream::render::SystemMenu::Action::ReportFolder) {
                    kofxi_open_folder("logs");
                    std::printf("system menu: OPEN LOGS FOLDER\n");
                }
                else if (action == dream::render::SystemMenu::Action::BoardTest) {
                    // 9.9.1: TEST de P1 apretado 0,4 s, como un toque de F3 (al salir, la placa reinicia).
                    close_system();
                    board_test_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(400);
                    std::printf("system menu: BOARD TEST\n");
                }
                else if (action == dream::render::SystemMenu::Action::Pause ||
                         action == dream::render::SystemMenu::Action::FrameStep) {
                    // 9.13: TRAINING > PAUSE / ONE FRAME ON cierran el menu y paran el juego (F10 / F12).
                    settings = system.settings();
                    close_system();
                    if (action == dream::render::SystemMenu::Action::Pause) toggle_pause();
                    else frame_step();
                }
                else if (action == dream::render::SystemMenu::Action::JoinP2) {
                    // TRAINING > JOIN P2: moneda y START en el control de P2 (solo sin red; con el menu cerrado
                    // el juego sigue y la secuencia avanza en los vblank).
                    KofxiNetStatus join_net;
                    if (!kofxi_net_status(join_net)) {
                        settings = system.settings();
                        close_system();
                        kofxi_dummy_join_p2();
                        std::printf("system menu: JOIN P2\n");
                    }
                }
                else if (action == dream::render::SystemMenu::Action::RecRecord ||
                         action == dream::render::SystemMenu::Action::RecPlay) {
                    // TRAINING > RECORDING: se cierra el menu y la orden se cumple en el proximo cuadro de pelea.
                    KofxiNetStatus rec_net;
                    if (!kofxi_net_status(rec_net)) {
                        settings = system.settings();
                        close_system();
                        kofxi_dummy_rec_cmd(action == dream::render::SystemMenu::Action::RecRecord ? RecCmd::Record
                                                                                                  : RecCmd::Play);
                    }
                }
                else if (action == dream::render::SystemMenu::Action::TakeOver ||
                         action == dream::render::SystemMenu::Action::TakeRetry ||
                         action == dream::render::SystemMenu::Action::TakeResume) {
                    settings = system.settings();
                    close_system();
                    if (action == dream::render::SystemMenu::Action::TakeOver)
                        kofxi_replay_takeover(settings.take_side, settings.take_other);
                    else if (action == dream::render::SystemMenu::Action::TakeRetry)
                        kofxi_replay_takeover_retry();
                    else
                        kofxi_replay_takeover_resume();
                }
                else if (action == dream::render::SystemMenu::Action::ReplayStop) {
                    close_system();
                    kofxi_replay_stop();
                }
                else if (action == dream::render::SystemMenu::Action::RecClear) {
                    kofxi_dummy_rec_cmd(RecCmd::Clear);
                    system.set_rec_slots(kofxi_dummy_rec_lengths());
                    system.set_rec_types(kofxi_dummy_rec_types());
                }
                else if (action == dream::render::SystemMenu::Action::NetStart)
                    net_start();
                else if (action == dream::render::SystemMenu::Action::NetCancel) {
                    if (kofxi_spect_watching()) watch_stop();
                    else kofxi_net_lobby_cancel();
                }
                else if (action == dream::render::SystemMenu::Action::NetLeave)
                    net_leave();
                else if (action == dream::render::SystemMenu::Action::NetBackSelect) {
                    const bool ok = kofxi_net_back_to_select();
                    close_system();
                    if (!ok) show_note("BACK TO SELECT: ONLY BEFORE THE FIGHT STARTS", 2500);
                }
                else if (action == dream::render::SystemMenu::Action::ReplayPlay) {
                    const int pick = system.replay_pick();
                    std::string why;
                    replay_set_queue.clear();
                    int entry = -1;
                    if (pick >= 0 && pick < static_cast<int>(replay_rows.size())) {
                        const auto& ref = replay_rows[static_cast<std::size_t>(pick)];
                        if (!ref.set.empty()) {  // 0.9.25: el set entero, pelea tras pelea
                            entry = ref.set.front();
                            replay_set_queue.assign(ref.set.begin() + 1, ref.set.end());
                        } else {
                            entry = ref.entry;
                        }
                    }
                    if (entry >= 0 && entry < static_cast<int>(replay_list.size()) &&
                        kofxi_replay_play(replay_list[static_cast<std::size_t>(entry)].path, why)) {
                        replay_back_to_list = pick;
                        if (!replay_set_queue.empty()) replay_set_note(replay_list[static_cast<std::size_t>(entry)]);
                        close_system();
                    } else {
                        system.set_replay_note(why.empty() ? "THIS REPLAY IS GONE" : why);
                        refresh_replays();
                    }
                }
                else if (action == dream::render::SystemMenu::Action::Launch) {
                    settings = system.settings();
                    settings_dirty = true;
                    close_system();
                } else if (action == dream::render::SystemMenu::Action::Close)
                    close_system();
            }
            apply_system();
            return;
        }
        if (!menu.is_open())
            return;
        // A finished capture takes the frame to itself. The escape that cancelled one is also a
        // Back press, and closing the screen on it would make cancelling and leaving the same
        // keystroke.
        dream::render::Binding captured;
        bool cancelled = false;
        if (window.take_capture(captured, cancelled)) {
            menu.apply_capture(captured, cancelled);
            apply_bindings();
            return;
        }
        if (window.pressed(Control::Back)) {
            menu.back();  // one leaves a capture, a second leaves the screen
            if (!menu.awaiting())
                window.cancel_capture();  // B del mando en la pagina KEYBOARD tambien cancela
            if (!menu.is_open())
                close_menu();
            return;
        }
        if (window.pressed(Control::Up))
            menu.move(-1);
        if (window.pressed(Control::Down))
            menu.move(1);
        // The device row counts what is actually plugged in, so the selector wraps over the
        // keyboard and however many pads are connected right now.
        const unsigned devices = static_cast<unsigned>(window.devices().size());
        menu.set_devices(window.devices());  // 0.9.25: un mando que se conecta o se va con la pantalla abierta
        if (window.pressed(Control::Left))
            menu.adjust(-1, devices);
        if (window.pressed(Control::Right))
            menu.adjust(1, devices);
        if (window.pressed(Control::Start) || window.pressed(Control::A)) {
            const auto act = menu.activate();
            if (act == dream::render::InputMenu::Action::Close) {
                close_menu();
                return;
            }
            if (act == dream::render::InputMenu::Action::SwapPads) {  // 0.9.25
                window.swap_pads();
                menu.set_devices(window.devices());
                show_note("CONTROLLERS SWAPPED: P1 <> P2", 2000);
                return;
            }
            if (act == dream::render::InputMenu::Action::OpenPadTest ||
                act == dream::render::InputMenu::Action::QuickRemap) {
                // Fase 10.4: TEST CONTROLLER / QUICK REMAP desde CONTROLLERS, para P1 o P2.
                const unsigned player = menu.player();
                remap_from_controllers = act == dream::render::InputMenu::Action::QuickRemap;
                apply_bindings();
                close_menu();
                system.open_pad_test(player);
                remap_hold_blocked = true;  // el boton que abrio la pantalla no cuenta como START mantenido
                if (act == dream::render::InputMenu::Action::QuickRemap) remap_begin();
                return;
            }
            // Activating a binding row asks for an input; the window collects it for us.
            // La pagina KEYBOARD solo acepta teclas y la del mando solo botones o ejes: lo otro
            // se guardaba pero nunca se leia en el juego.
            if (menu.awaiting())
                window.begin_capture(menu.device() == 0
                                         ? dream::render::vk::Window::CaptureFilter::Keys
                                         : dream::render::vk::Window::CaptureFilter::Pad);
        }
        apply_bindings();
    }

    // Fase 11: la lista de repeticiones se lee al abrir el menu (solo las cabeceras).
    // 0.9.25: las peleas en red de un mismo set (o de una sesion casual) van juntas: primero una fila del set, que
    // reproduce todas sus peleas seguidas, y debajo cada pelea, que se puede ver sola.
    std::vector<KofxiReplayEntry> replay_list;
    struct ReplayRowRef {
        int entry = -1;             // una pelea
        std::vector<int> set;       // un set: sus peleas en orden
    };
    std::vector<ReplayRowRef> replay_rows;
    std::vector<int> replay_set_queue;  // peleas del set que faltan por ver
    void refresh_replays() {
        replay_list = kofxi_replay_list();
        replay_rows.clear();
        std::vector<dream::render::SystemMenu::ReplayRow> rows;
        auto cut = [](std::string t, std::size_t n) { return t.size() > n ? t.substr(0, n) : t; };
        auto fight_row = [&](const KofxiReplayEntry& e, const std::string& label) {
            dream::render::SystemMenu::ReplayRow r;
            r.label = label;
            // 0.9.16: con la duracion de la pelea al final ("P1 VS CPU   2:22").
            char dur[16];
            std::snprintf(dur, sizeof dur, "   %u:%02u", e.frames / 3600u, (e.frames / 60u) % 60u);
            r.value = cut(e.p1, 9) + " VS " + cut(e.p2, 9) + dur;
            r.team1 = cut(e.team1, 36);
            r.team2 = cut(e.team2, 36);
            r.winner = e.winner;
            return r;
        };
        std::vector<std::uint32_t> done_sets;
        for (int i = 0; i < static_cast<int>(replay_list.size()); ++i) {
            const auto& e = replay_list[static_cast<std::size_t>(i)];
            if (!e.set_id) {
                rows.push_back(fight_row(e, e.when + " " + e.kind));
                replay_rows.push_back({i, {}});
                continue;
            }
            if (std::find(done_sets.begin(), done_sets.end(), e.set_id) != done_sets.end()) continue;
            done_sets.push_back(e.set_id);
            std::vector<int> group;
            for (int j = 0; j < static_cast<int>(replay_list.size()); ++j)
                if (replay_list[static_cast<std::size_t>(j)].set_id == e.set_id) group.push_back(j);
            // De la primera pelea a la ultima (la lista viene de la mas nueva a la mas vieja).
            std::stable_sort(group.begin(), group.end(), [&](int x, int y) {
                const auto &ex = replay_list[static_cast<std::size_t>(x)], &ey = replay_list[static_cast<std::size_t>(y)];
                return ex.set_fight != ey.set_fight ? ex.set_fight < ey.set_fight : x > y;
            });
            const auto& first = replay_list[static_cast<std::size_t>(group.front())];
            const auto& last = replay_list[static_cast<std::size_t>(group.back())];
            unsigned score[2] = {last.set_score[0], last.set_score[1]};
            if (last.winner == 1 || last.winner == 2) ++score[last.winner - 1];
            const unsigned ft = first.set_ft;
            const bool complete = ft && std::max(score[0], score[1]) >= ft;
            dream::render::SystemMenu::ReplayRow r;
            r.label = first.when + (ft ? " SET" : " SESSION");
            r.value = (ft ? "FT" + std::to_string(ft) + " " : std::string()) + std::to_string(score[0]) + "-" +
                      std::to_string(score[1]) + " " + cut(first.p1, 8) + " VS " + cut(first.p2, 8);
            r.team1 = std::to_string(group.size()) + (group.size() == 1 ? " FIGHT" : " FIGHTS") + ". ENTER PLAYS THEM ALL";
            r.team2 = complete ? (score[0] > score[1] ? first.p1 : first.p2) + " WINS THE SET"
                               : ft ? std::string("UNFINISHED SET") : std::string("CASUAL SESSION");
            r.winner = complete ? (score[0] > score[1] ? 1 : 2) : 0;
            rows.push_back(std::move(r));
            replay_rows.push_back({-1, group});
            for (const int j : group) {
                const auto& f = replay_list[static_cast<std::size_t>(j)];
                rows.push_back(fight_row(f, "  FIGHT " + std::to_string(f.set_fight ? f.set_fight : 1)));
                replay_rows.push_back({j, {}});
            }
        }
        system.set_replays(std::move(rows));
    }
    // 0.9.25: cartel entre las peleas de un set ("FIGHT 3   2 - 0").
    void replay_set_note(const KofxiReplayEntry& e) {
        if (!e.set_id) return;
        show_note((e.set_ft ? "FT" + std::to_string(e.set_ft) + "  " : std::string()) + "FIGHT " + std::to_string(e.set_fight) +
                      "   " + std::to_string(e.set_score[0]) + " - " + std::to_string(e.set_score[1]),
                  2500);
    }
    // 9.13: el puntero del raton en las coordenadas en que se dibuja el menu (la capa de la interfaz es
    // el cuadro 4:3 centrado en la ventana).
    bool menu_point(int& x, int& y) const {
        const VkExtent2D e = window.extent();
        if (!ui_draw_w || !ui_draw_h || !e.width || !e.height || window.mouse_x() < 0) return false;
        const VkExtent2D le = dream::render::vk::Presenter::layer_extent(e, ui_draw_w, ui_draw_h);
        if (!le.width || !le.height) return false;
        const int lx = window.mouse_x() - static_cast<int>(e.width - le.width) / 2;
        const int ly = window.mouse_y() - static_cast<int>(e.height - le.height) / 2;
        x = static_cast<int>(static_cast<long long>(lx) * ui_draw_w / le.width);
        y = static_cast<int>(static_cast<long long>(ly) * ui_draw_h / le.height);
        return true;
    }
    void open_system() {
        {  // VIDEO > OVERLAY IMAGE: los .png de la carpeta del overlay
            std::vector<std::string> pngs;
            std::error_code ec;
            for (const auto& entry : std::filesystem::directory_iterator(overlay_folder(), ec)) {
                if (!entry.is_regular_file(ec)) continue;
                std::string name = entry.path().filename().string(), low = name;
                for (auto& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
                if (low.size() > 4 && low.compare(low.size() - 4, 4, ".png") == 0) pngs.push_back(name);
            }
            std::sort(pngs.begin(), pngs.end());
            system.set_overlay_images(std::move(pngs));
        }
        system.set_rec_slots(kofxi_dummy_rec_lengths());
        system.set_rec_types(kofxi_dummy_rec_types());
        system.set_replay_state(kofxi_replay_in_takeover() ? 2 : kofxi_replay_playing() ? 1 : 0);
        system.open(settings);
        system.set_paused(g_train_paused);
        refresh_replays();
        rearm_escape = false;
        // While the screen is up, escape backs out of it rather than ending the run.
        window.set_escape_quits(false);
    }

    void close_system() {
        if (remap_step >= 0) remap_stop("REMAP STOPPED");
        system.set_remap(-1, "");
        if (menu.is_open()) close_menu();
        system.close();
        // Escape is still down on the keystroke that closed the screen. Quitting is re-armed only
        // once it is released, so one press cannot both leave the screen and end the run.
        rearm_escape = true;
        save_settings_if_dirty();
    }

    // The choices that can change under a running guest change at once. Scale and mode are read
    // when the window and the devices are created, so they wait for the next launch and the screen
    // says so.
    void apply_system() {
        if (!system.dirty())
            return;
        system.mark_saved();
        settings = system.settings();
        settings_dirty = true;
        apply_cheats_from_settings(settings);
        ra_auto::apply(settings.run_ahead);
        kofxi_replay_set_record(settings.save_replays);
        presenter.sharp_plus = settings.sharp_plus;
        presenter.crt = settings.crt;
        presenter.set_smooth(settings.smooth || settings.sharp_plus || settings.crt);
#ifdef KOFXI_WINDOWS_UI
        if (display.overlay_enabled != settings.overlay) {
            display.overlay_enabled = settings.overlay;
            if (display.overlay_enabled && !artwork_ready) artwork_tried = false;
        }
        window.set_windowed_wide(settings.window_wide);  // 9.9.3
        window.set_menu_chord(settings.menu_button);      // 0.9.17
#endif
        renderer.textures().set_force_point_sampling(!settings.bilinear);
        show_fps = settings.show_fps;
        g_master_volume = std::min(settings.master_volume, 10u);
        if (settings.present != applied_present) {
            applied_present = settings.present;
            window.set_present_mode(present_mode_from(settings.present));
            window.recreate_swapchain();
        }
    }

    void save_settings_if_dirty() {
        if (!settings_dirty)
            return;
        settings_dirty = false;
        if (settings_path.empty())
            return;
        if (save_settings(settings_path, settings))
            std::printf("settings saved to %s\n", settings_path.c_str());
        else
            std::fprintf(stderr, "cannot write the settings to %s\n", settings_path.c_str());
    }

    // --- NETPLAY (fase 9.3) ----------------------------------------------------------------------
    // La sala (saludo, comparacion y partidas guardadas) corre en un hilo mientras el menu sigue
    // vivo; al terminar bien se relanza el programa en modo red con la sesion ya preparada.
    std::thread net_thread;
    std::atomic<int> net_lobby{0};  // 0 nada, 1 en curso, 2 lista, 3 fallo
    std::mutex net_mutex;
    std::string net_last, net_error;
    // Busqueda de partidas en la red local mientras NETPLAY esta abierto en JOIN (cada ~1.5 s).
    std::thread find_thread;
    std::atomic<bool> find_busy{false};
    std::chrono::steady_clock::time_point find_at{};
    std::vector<dream::render::NetFoundHost> found;
    int find_rounds = 0;
    struct FindThreadGuard {
        std::thread& t;
        ~FindThreadGuard() {
            if (t.joinable()) t.join();
        }
    } find_thread_guard{find_thread};
    // Al cerrar con la sala en curso: cortarla y esperar al hilo (un std::thread vivo al destruirse
    // termina el programa).
    struct NetThreadGuard {
        std::thread& t;
        ~NetThreadGuard() {
            if (t.joinable()) {
                kofxi_net_lobby_cancel();
                t.join();
            }
        }
    } net_thread_guard{net_thread};

    static void put_env(const char* k, const std::string& v) {
#ifdef _WIN32
        _putenv_s(k, v.c_str());
#else
        if (v.empty()) unsetenv(k);
        else setenv(k, v.c_str(), 1);
#endif
    }

    // Espectador (9.9.2): sin sala ni relanzar; la partida se ve como una repeticion en vivo.
    std::string watch_error;
    bool watch_auto_closed = false;
    void watch_start() {
        const auto& s = settings;
        watch_error.clear();
        watch_auto_closed = false;
        if (kofxi_replay_playing()) {
            watch_error = "STOP THE REPLAY FIRST";
            return;
        }
        std::string me = kofxi_net_clean_name(s.net_name);
        if (me.empty()) me = kofxi_net_default_name();
        std::string why;
        // Codigo de partida (etapa 2): por internet, a traves del servidor de partidas.
        const std::string code = match_code_of(s.net_address);
        if (!kofxi_spect_watch_start(code.empty() ? s.net_address : "code:" + code, me, why)) watch_error = why;
    }
    void watch_stop() {
        kofxi_spect_watch_stop();
        if (kofxi_replay_live_state() == 1 || kofxi_replay_live_state() == 2) kofxi_replay_stop();
    }

    void net_start() {
        if (net_lobby == 1) return;
        if (net_thread.joinable()) net_thread.join();
        settings = system.settings();
        settings_dirty = true;
        save_settings_if_dirty();
        const auto& s = settings;
        if (!s.net_host && s.net_watch) {
            watch_start();
            return;
        }
        std::string net;
        // 0.9.17: cada lado lleva su eleccion (AUTO, AUTO LOW o fijo); el invitado tambien.
        const std::string delay = s.net_delay == dream::render::kNetDelayAuto      ? std::string("auto")
                                  : s.net_delay == dream::render::kNetDelayAutoLow ? std::string("auto_low")
                                                                                   : std::to_string(s.net_delay);
        if (s.net_host) {
            net = "host,port=7000,delay=" + delay + ",window=" + std::to_string(s.net_window);
            if (s.net_set) net += ",ft=" + std::to_string(s.net_set);  // 0.9.20
        } else {
            // El retraso lo elige el anfitrion (viaja en el GO); este es solo el valor de partida.
            std::string addr = s.net_address;
            if (const std::string code = match_code_of(addr); !code.empty()) {
                net = "join=code:" + code + ",port=7000,delay=" + delay;  // por internet (fase 10.2)
            } else {
                if (addr.find(':') == std::string::npos) addr += ":7000";
                net = "join=" + addr + ",port=7000,delay=" + delay;
            }
        }
        if (!s.net_upnp) net += ",upnp=0";  // 0.9.21
        // Nombre del jugador (fase 9.4): viaja en el saludo de la sala; no toca la sincronia.
        {
            std::string me = kofxi_net_clean_name(s.net_name);
            if (me.empty()) me = kofxi_net_default_name();
            net += ",name=" + me;
        }
        put_env("KOFXI_NET", net);
        if (!g_net_server.empty()) put_env("KOFXI_MATCH_SERVER", g_net_server);
        {
            std::lock_guard<std::mutex> lock(net_mutex);
            net_last = s.net_host ? "WAITING FOR PLAYER 2" : "CONNECTING";
            net_error.clear();
        }
        kofxi_net_lobby_set_status([this](const std::string& line) {
            std::lock_guard<std::mutex> lock(net_mutex);
            net_last = line;
        });
        net_lobby = 1;
        net_thread = std::thread([this] {
            std::string why;
            const bool ok = kofxi_net_lobby("saves", "saves_red", why);
            if (!ok) {
                kofxi_portmap_close();  // 0.9.22: si la sala abrio el puerto del router, no queda abierto
                std::fprintf(stderr, "kofxi sala: ERROR %s\n", why.c_str());
                std::lock_guard<std::mutex> lock(net_mutex);
                const std::string en = kofxi_net_lobby_error_ui();
                net_error = en.empty() ? why : en;  // el menu en ingles; el log (arriba) en castellano
            }
            net_lobby = ok ? 2 : 3;
        });
    }

    // 0.9.22: reconexion. Si la conexion se corto (no si el rival salio), los dos lados vuelven a la sala en este
    // mismo proceso durante 60 s: el anfitrion espera en el mismo puerto y el invitado lo busca en la direccion que
    // tenia. La clave de la sesion cortada entra en la clave nueva, asi que solo ese rival puede volver. Si se
    // encuentran, el juego se relanza en una sesion nueva (seleccion de personajes) con el marcador, el set y la racha.
    bool reconnect_tried = false, reconnecting = false, reconnect_failed = false;
    std::chrono::steady_clock::time_point reconnect_until{};
    std::string reconnect_dir;

    // 0.9.25: NEW SET en la pantalla SET OVER: el mismo camino que la reconexion (los dos vuelven a la sala con la
    // clave de la sesion y el juego se relanza en la seleccion de personajes), sin corte y con el formato elegido.
    bool next_set = false;
    unsigned next_set_ft = 0;
    void reconnect_start(const KofxiNetStatus& ns, int new_set_ft = -1) {
        reconnect_tried = true;
        next_set = new_set_ft >= 0;
        if (next_set) next_set_ft = static_cast<unsigned>(new_set_ft);
        const unsigned ft = next_set ? next_set_ft : ns.ft;
        std::string key, peer, carry;
        unsigned short port = 7000;
        if (!kofxi_net_resume_info(key, peer, carry, port)) return;
        const bool host = ns.player == 1;
        kofxi_net_finish_for_resume();
        const auto& s = settings;
        const std::string delay = s.net_delay == dream::render::kNetDelayAuto      ? std::string("auto")
                                  : s.net_delay == dream::render::kNetDelayAutoLow ? std::string("auto_low")
                                                                                   : std::to_string(s.net_delay);
        std::string net = host ? "host,port=" + std::to_string(port) + ",delay=" + delay + ",window=" + std::to_string(ns.window) +
                                     (ft ? ",ft=" + std::to_string(ft) : std::string()) + ",rpeer=" + peer + ",carry=" + carry
                               : "join=" + peer + ",port=" + std::to_string(port) + ",delay=" + delay;
        net += ",timeout=60,resume=" + key;
        if (ns.name[0]) net += std::string(",name=") + ns.name;
        put_env("KOFXI_NET", net);
        const char* cur = std::getenv("KOFXI_NET_SESSION");
        reconnect_dir = cur && std::string(cur) == "saves_red" ? "saves_red2" : "saves_red";  // la actual sigue en uso
        {
            std::lock_guard<std::mutex> lock(net_mutex);
            net_last = next_set ? "STARTING THE NEXT SET" : "RECONNECTING";
            net_error.clear();
        }
        kofxi_net_lobby_set_status([this](const std::string& line) {
            std::lock_guard<std::mutex> lock(net_mutex);
            net_last = line;
        });
        if (next_set)
            std::fprintf(stderr, "kofxi red: NEW SET %s; volviendo a la sala como %s (%s)\n",
                         ft ? ("FT" + std::to_string(ft)).c_str() : "CASUAL", host ? "anfitrion" : "invitado", peer.c_str());
        else
            std::fprintf(stderr, "kofxi red: conexion perdida; reconectando como %s durante 60 s (%s)\n",
                         host ? "anfitrion" : "invitado", peer.c_str());
        reconnecting = true;
        reconnect_failed = false;
        reconnect_until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        net_lobby = 1;
        net_thread = std::thread([this, dir = reconnect_dir] {
            std::string why;
            const bool ok = kofxi_net_lobby("saves", dir, why);
            if (!ok) std::fprintf(stderr, "kofxi red: no se pudo reconectar: %s\n", why.c_str());
            net_lobby = ok ? 2 : 3;
        });
    }

    // Llamado en cada presentacion: estado para el menu y, si la sala termino, relanzar o avisar.
    void net_tick() {
        dream::render::NetMenuStatus st;
        KofxiNetStatus ns;
        if (reconnecting && net_lobby == 3) {  // no volvio: queda el aviso de sesion terminada
            net_lobby = 0;
            if (net_thread.joinable()) net_thread.join();
            reconnecting = false;
            reconnect_failed = true;
            kofxi_portmap_close();
        }
        if (kofxi_net_status(ns) && ns.remote_gone && ns.remote_reason == 1 && ns.started && !reconnect_tried && net_lobby == 0)
            reconnect_start(ns);
        // 0.9.25: NEW SET por una sesion nueva. 0.9.26: solo de respaldo (motivo 5); lo normal es en esta misma sesion.
        // 0.9.26.1: si el set nuevo no puede empezar en la sesion, ya no se relanza para reconectar: la sesion termina
        // y se juega offline (aviso COULD NOT START THE NEXT SET). KOFXI_NET_NEWSET_RELAUNCH=1 vuelve a relanzar.
        if (kofxi_net_status(ns) && ns.remote_gone && ns.remote_reason == 5 && ns.started && !reconnect_tried && net_lobby == 0) {
            const char* rl = std::getenv("KOFXI_NET_NEWSET_RELAUNCH");
            if (rl && *rl == '1') {
                reconnect_start(ns, static_cast<int>(ns.endset_next_ft));
            } else {
                reconnect_tried = true;
                next_set = true;
                next_set_ft = ns.endset_next_ft;
                reconnect_failed = true;
                std::fprintf(stderr, "kofxi red: el set nuevo no pudo empezar en la sesion; termina y se juega offline\n");
            }
        }
        if (kofxi_net_status(ns)) {
            st.state = 2;
            {
                const std::string me = ns.name[0] ? ns.name : "YOU", them = ns.peer_name[0] ? ns.peer_name : "RIVAL";
                st.line1 = "P" + std::to_string(ns.player) + " " + me + "  VS  P" + std::to_string(3 - ns.player) + " " +
                           them + " (" + shown_peer(ns.peer) + ")";
            }
            st.delay = static_cast<int>(ns.delay);
            st.delay_auto = ns.delay_auto;
            st.can_back_select = ns.can_back_select;
            st.line2 = "PING " + std::to_string(ns.ping) + " MS  DELAY YOU " + std::to_string(ns.delay) + " / RIVAL " +
                       std::to_string(ns.rival_delay) + "  ROLLBACK " + std::to_string(ns.window);
            st.line3 = ns.desync              ? "DESYNC DETECTED"
                       : ns.remote_gone         ? net_gone_text(ns.remote_reason, ns.peer_name)
                       : ns.unstable            ? "CONNECTION UNSTABLE, RECONNECTING " +
                                                      std::to_string(ns.unstable_left)
                       : ns.watch_code[0]       ? "CODE TO WATCH: " + std::string(ns.watch_code) +
                                                      (ns.spectators ? "  (" + std::to_string(ns.spectators) + " WATCHING)" : "")
                                                : std::string("CHEATS OFF ONLINE, BOARD TEST/SERVICE OFF");
        } else if (const KofxiSpectStatus ws = kofxi_spect_watch_status(); ws.phase >= 1 && ws.phase <= 3) {
            // Espectador (9.9.2): mientras conecta, descarga y mira.
            st.state = 1;
            st.watching = true;
            st.line1 = upper_ascii(ws.line);
            if (ws.phase == 3)
                st.line2 = kofxi_replay_live_state() == 1 ? "GETTING 2 SECONDS AHEAD..." : "ESC IN THE GAME STOPS WATCHING";
            // Con el estado recibido se cierra el menu: con el menu abierto el juego no avanza, y la partida
            // empieza en un punto de cuadro del juego (antes se esperaba a que empezara: nunca empezaba).
            if ((kofxi_replay_live_state() == 1 || kofxi_replay_live_state() == 2) && !watch_auto_closed) {
                watch_auto_closed = true;
                if (system.is_open()) close_system();
            }
        } else if (ws.phase >= 4 && (!watch_error.empty() || !ws.line.empty()) && net_lobby != 1) {
            st.line1 = ws.phase == 5 ? "COULD NOT WATCH:" : "WATCHING ENDED:";
            st.line2 = upper_ascii(ws.line);
        } else if (!watch_error.empty() && net_lobby != 1) {
            st.line1 = "COULD NOT WATCH:";
            st.line2 = watch_error;
        } else if (net_lobby == 1) {
            st.state = 1;
            std::lock_guard<std::mutex> lock(net_mutex);
            st.line1 = upper_ascii(net_last);
            st.line2 = kofxi_net_lobby_internet();  // codigo de partida por internet (anfitrion)
            st.set_text = system.settings().net_set ? "FT" + std::to_string(system.settings().net_set) : std::string("CASUAL");
            if (system.settings().net_host) st.lan = local_ips();
            // Fase 10.5: el codigo queda copiado para pegarlo en WhatsApp/Discord sin escribirlo.
            static const std::string kCodePrefix = "INTERNET CODE: ";
            if (st.line2.rfind(kCodePrefix, 0) == 0) {
                const std::string code = st.line2.substr(kCodePrefix.size());
                if (code != copied_code) {
                    window.set_clipboard(code);
                    copied_code = code;
                    std::printf("codigo de partida copiado al portapapeles\n");
                }
                st.line2 += "  (COPIED)";
                // 0.9.27: el codigo va grande en el panel de la sala de espera; abajo solo el estado.
                st.code = code;
                st.code_copied = true;
                if (system.settings().net_host) st.line2.clear();
            }
        } else if (net_lobby == 3) {
            std::lock_guard<std::mutex> lock(net_mutex);
            st.line1 = "COULD NOT CONNECT:";
            st.line2 = upper_ascii(net_error);
        } else if (net_lobby == 0 && system.is_open()) {
            st.line1 = system.settings().net_host ? "YOUR IP: " + local_ips() : "";
        }
        discover_tick(st);
        system.set_net_status(st);
        if (!update_started) {
            update_started = true;
            kofxi_replay_configure("replays", KOFXI_VERSION, !std::getenv("KOFXI_NO_REPLAYS"));
            if (const char* fl = std::getenv("KOFXI_FRAME_LOG"); fl && *fl && std::strcmp(fl, "0") != 0)
                if (!kofxi_framedata_enabled()) kofxi_framedata_enable(std::strcmp(fl, "1") == 0 ? "" : fl);
            kofxi_replay_set_record(settings.save_replays);
            {
                std::error_code ec;
                kofxi_update_cleanup(std::filesystem::current_path(ec));  // 9.9.1: *.old de la version anterior
            }
            if (g_verify_replays) kofxi_replay_verify_start(g_verify_dir);
            system.set_version(KOFXI_VERSION);
            start_update_check();
        } else if (!update_shown && g_update_done) {
            update_shown = true;
            std::lock_guard<std::mutex> lock(g_update_mutex);
            system.set_version(KOFXI_VERSION, g_update_newer);
        }
        if (update_shown) {
            bool restart_now = false;
            {
                std::lock_guard<std::mutex> lock(g_update_mutex);
                system.set_update_state(g_update_info.installable_here(), g_update_run.line, g_update_run.busy || g_update_run.done,
                                        g_update_run.failed);
                restart_now = g_update_run.done && !update_restarting;
            }
            if (restart_now) {
                update_restarting = true;
                std::fprintf(stderr, "actualizacion: relanzando con la version nueva\n");
                if (!kofxi::restart_process()) {
                    std::lock_guard<std::mutex> lock(g_update_mutex);
                    g_update_run.done = false;
                    g_update_run.failed = true;
                    g_update_run.line = "UPDATED. CLOSE AND OPEN THE GAME TO FINISH";
                }
            }
        }
        if (net_lobby == 2) {
            net_lobby = 0;
            if (net_thread.joinable()) net_thread.join();
            // Unirse funciono: esa IP queda primera en las recientes (los codigos de internet no: vencen).
            if (!reconnecting && !settings.net_host && !settings.net_address.empty() && match_code_of(settings.net_address).empty()) {
                // La sala dejo el nombre del anfitrion en KOFXI_NET ("them=").
                std::string who;
                if (const char* env = std::getenv("KOFXI_NET")) {
                    const std::string e = std::string(",") + env;
                    if (const auto at = e.find(",them="); at != std::string::npos) {
                        const auto end = e.find(',', at + 6);
                        who = kofxi_net_clean_name(e.substr(at + 6, end == std::string::npos ? std::string::npos : end - at - 6));
                    }
                }
                auto& r = settings.net_recent;
                auto& names = settings.net_recent_names;
                names.resize(r.size());
                for (std::size_t i = r.size(); i-- > 0;)
                    if (r[i] == settings.net_address) {
                        if (who.empty()) who = names[i];
                        r.erase(r.begin() + static_cast<std::ptrdiff_t>(i));
                        names.erase(names.begin() + static_cast<std::ptrdiff_t>(i));
                    }
                r.insert(r.begin(), settings.net_address);
                names.insert(names.begin(), who);
                if (r.size() > 5) r.resize(5);
                if (names.size() > 5) names.resize(5);
                settings_dirty = true;
                save_settings_if_dirty();
            }
            // La sala dejo KOFXI_NET en la forma de la sesion; el proceso nuevo usa esa carpeta.
            const std::string session_dir = reconnecting ? reconnect_dir : std::string("saves_red");  // 0.9.22
            put_env("KOFXI_NET_SESSION", session_dir);
            put_env("KOFXI_SAVE_DIR", session_dir);
            put_env("KOFXI_RESTART_COUNT", "0");
            std::fprintf(stderr, "kofxi red: sala lista, relanzando en modo red\n");
            if (!kofxi::restart_process()) {
                std::lock_guard<std::mutex> lock(net_mutex);
                net_error = "could not restart the game";
                net_lobby = 3;
            }
        }
    }

    // Mientras NETPLAY esta en JOIN: buscar partidas en segundo plano y mostrarlas como filas.
    void discover_tick(dream::render::NetMenuStatus& st) {
        if (!system.wants_discovery() || net_lobby == 1 || net_lobby == 2) {
            find_rounds = 0;
            std::lock_guard<std::mutex> lock(net_mutex);
            found.clear();
            return;
        }
        const auto now = std::chrono::steady_clock::now();
        if (!find_busy && now >= find_at) {
            if (find_thread.joinable()) find_thread.join();
            find_busy = true;
            find_thread = std::thread([this] {
                auto hosts = kofxi_net_discover(7000, 700);
                std::vector<dream::render::NetFoundHost> list;
                for (const auto& h : hosts) {
                    if (list.size() >= 4) break;
                    list.push_back({h.name, h.address, h.compatible});
                }
                {
                    std::lock_guard<std::mutex> lock(net_mutex);
                    found = std::move(list);
                    ++find_rounds;
                }
                find_busy = false;
            });
            find_at = now + std::chrono::milliseconds(1500);
        }
        std::lock_guard<std::mutex> lock(net_mutex);
        st.found = found;
        if (net_lobby == 3) return;  // se queda a la vista el motivo del fallo
        if (!found.empty())
            st.line1 = "GAMES ON YOUR NETWORK: CHOOSE ONE AND PRESS ENTER";
        else
            st.line1 = find_rounds == 0 ? "SEARCHING YOUR NETWORK..." : "NO GAMES FOUND ON YOUR NETWORK, TYPE THE HOST IP";
        st.line2 = "CTRL+V PASTES AN IP";
    }

    void net_leave() {
        settings = system.settings();
        settings_dirty = true;
        save_settings_if_dirty();
        // Cierre ordenado de la sesion (resumen y entradas en logs/red) antes de relanzar sin red.
        // Primero el aviso de despedida, para que el rival vea "salio de la partida" al instante.
        // 0.9.26: el resumen se ve tras relanzar. 0.9.26.1: solo si uno mismo dejo la sesion; si el rival ya se habia
        // ido, el resumen ya estaba en el aviso final y no se repite.
        if (KofxiNetStatus ls; kofxi_net_status(ls) && ls.started && !ls.remote_gone) {
            const std::string sum = session_summary(ls);
            if (!sum.empty()) put_env("KOFXI_SESSION_SUMMARY", sum);
        }
        kofxi_net_goodbye(1);
        kofxi_net_finish();
        kofxi_portmap_close();  // 0.9.22: por si quedo abierto tras una reconexion que no resulto
        put_env("KOFXI_NET", "");
        put_env("KOFXI_NET_SESSION", "");
        put_env("KOFXI_SAVE_DIR", "saves");
        put_env("KOFXI_RESTART_COUNT", "0");
        if (!kofxi::restart_process()) std::fprintf(stderr, "kofxi red: no se pudo relanzar sin red\n");
    }

    // Direccion del rival en pantalla: en la red local se ve la IP; por internet solo "INTERNET" (fase
    // 10.2), para no mostrar la IP publica de nadie en una transmision. El registro sigue anotandola.
    static std::string shown_peer(const std::string& peer) {
        unsigned a = 0, b = 0;
        if (std::sscanf(peer.c_str(), "%u.%u.", &a, &b) == 2 &&
            (a == 10 || a == 127 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b <= 31)))
            return peer;
        return "INTERNET";
    }

    static std::string upper_ascii(std::string t) {
        for (auto& c : t) {
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            else if (static_cast<unsigned char>(c) >= 0x80) c = ' ';
        }
        if (t.size() > 160) t = t.substr(0, 160);
        return t;
    }

    static std::string local_ips() {
        static const std::string cached = kofxi_net_local_ips();
        return cached;
    }

    // Con el nombre del rival si se conoce (fase 9.4): "JUAN LEFT THE MATCH".
    static std::string net_gone_text(int reason, const char* who = nullptr) {
        const std::string rival = who && *who ? std::string(who) : std::string("OPPONENT");
        return reason == 4   ? std::string("SET OVER")  // 0.9.25: fin de set sin revancha
               : reason == 5 ? std::string("STARTING THE NEXT SET")
               : reason == 2 ? rival + " LEFT THE MATCH"
               : reason == 3 ? rival + " CLOSED THE GAME"
                             : std::string("CONNECTION LOST");
    }

    // Aviso grande en el centro (fase 9.1): conexion inestable con cuenta regresiva, conexion
    // recuperada, o el rival ya no esta (con la forma de volver a jugar solo).
    void draw_net_banner(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const KofxiNetStatus& ns) {
        std::string title, detail, hint, report, session;  // session: 0.9.26, resumen de la sesion al terminar
        std::uint32_t band = dream::render::kUiOrange;
        if ((next_set && (reconnecting || reconnect_failed)) || (ns.remote_gone && ns.remote_reason == 5)) {  // 0.9.25: NEW SET
            if (!next_set) next_set_ft = ns.endset_next_ft;
            const auto left = std::chrono::duration_cast<std::chrono::seconds>(reconnect_until - std::chrono::steady_clock::now()).count();
            title = "NEXT SET  " + (next_set_ft ? "FT" + std::to_string(next_set_ft) : std::string("CASUAL"));
            detail = reconnect_failed ? "COULD NOT START THE NEXT SET. THE NETPLAY SESSION HAS ENDED"
                                      : "STARTING... " + std::to_string(std::max<long long>(0, left));
            hint = reconnect_failed ? "ENTER OR A: PLAY OFFLINE    F1: MENU" : "ENTER OR A: CANCEL AND PLAY OFFLINE";
            band = reconnect_failed ? dream::render::kUiOrange : 0xFF3CB43Cu;
            if (reconnect_failed) session = session_summary(ns);  // 0.9.26.1
        } else if (ns.remote_gone && ns.remote_reason == 4) {  // 0.9.25: SET OVER sin revancha
            const std::string rival = ns.peer_name[0] ? ns.peer_name : "OPPONENT";
            title = "SET OVER";
            detail = (ns.endset_why == 1   ? std::string("YOU LEFT")
                      : ns.endset_why == 2 ? rival + " LEFT"
                      : ns.endset_why == 4 ? std::string("CONNECTION LOST")
                                           : std::string("NO REMATCH")) +
                     ". THE NETPLAY SESSION HAS ENDED";
            hint = "ENTER OR A: PLAY OFFLINE    F1: MENU";
            session = session_summary(ns);
        } else if (ns.remote_gone && reconnecting) {  // 0.9.22
            const auto left = std::chrono::duration_cast<std::chrono::seconds>(reconnect_until - std::chrono::steady_clock::now()).count();
            title = "CONNECTION LOST";
            detail = "RECONNECTING... " + std::to_string(std::max<long long>(0, left));
            hint = "ENTER OR A: STOP WAITING AND PLAY OFFLINE";
            band = 0xFF2DC8EEu;
        } else if (ns.remote_gone) {
            title = net_gone_text(ns.remote_reason, ns.peer_name);
            detail = reconnect_failed ? "COULD NOT RECONNECT. THE NETPLAY SESSION HAS ENDED" : "THE NETPLAY SESSION HAS ENDED";
            hint = "ENTER OR A: PLAY OFFLINE    F1: MENU";
            report = kofxi_net_gaps_text(ns);  // 0.9.17: esperas y huecos de la conexion, si los hubo
            session = session_summary(ns);
        } else if (ns.unstable) {
            title = "CONNECTION UNSTABLE";
            detail = "RECONNECTING... " + std::to_string(ns.unstable_left);
            band = 0xFF2DC8EEu;  // amarillo (RGBA con el rojo en el byte bajo)
        } else if (ns.recovered) {
            title = "CONNECTION RESTORED";
            band = 0xFF3CB43Cu;  // verde
        } else if (ns.prefix || !ns.started) {
            // Despues de la 9.11: el comienzo de la partida en red tambien va al centro (antes era una linea
            // chica abajo a la derecha que pasaba desapercibida).
            title = ns.prefix ? "GOING TO CHARACTER SELECT" : "WAITING FOR THE OTHER PLAYER";
            const std::string rival(ns.peer_name);
            detail = rival.empty() ? std::string("NETPLAY") : "NETPLAY VS " + rival;
        } else {
            return;
        }
        unsigned s = std::max(2u, 2u * (w / kGuestWidth));
        // 0.9.26: si una linea no cabe en la pantalla del juego (resumen, informe de la conexion), todo el aviso
        // baja de tamano hasta que quepa.
        if (const auto cut = session.find("   BEST STREAK");
            cut != std::string::npos && static_cast<int>(dream::render::text_width(session, s)) + static_cast<int>(20 * s) > static_cast<int>(w))
            session.erase(cut);  // pantalla angosta: el resumen sin la racha
        while (s > 1) {
            unsigned need = 0;
            for (const std::string* t : {&detail, &hint, &report, &session}) need = std::max(need, dream::render::text_width(*t, s));
            need = std::max(need, dream::render::text_width(title, s));
            if (static_cast<int>(need) + static_cast<int>(20 * s) <= static_cast<int>(w)) break;
            --s;
        }
        const int line = static_cast<int>(dream::render::text_height(s)) + static_cast<int>(2 * s);
        const int rows = 1 + (detail.empty() ? 0 : 1) + (session.empty() ? 0 : 1) + (report.empty() ? 0 : 1) + (hint.empty() ? 0 : 1);
        // Titulo grande; si no cabe (nombre largo: "SDX | LETRAM CHI MARTEL CLOSED THE GAME") va al tamano
        // del resto del aviso, que con 24 caracteres de nombre cabe entero.
        unsigned ts = s + s / 2;
        if (static_cast<int>(dream::render::text_width(title, ts)) > static_cast<int>(w) - static_cast<int>(20 * s)) ts = s;
        unsigned tw = dream::render::text_width(title, ts);
        tw = std::max(tw, dream::render::text_width(detail, s));
        tw = std::max(tw, dream::render::text_width(hint, s));
        tw = std::max(tw, dream::render::text_width(report, s));
        tw = std::max(tw, dream::render::text_width(session, s));
        const int bw = static_cast<int>(tw) + static_cast<int>(16 * s);
        const int bh = line * (rows + 1) + static_cast<int>(dream::render::text_height(s / 2 + 1));
        const int bx = (static_cast<int>(w) - bw) / 2, by = (static_cast<int>(h) - bh) / 2;
        if (ns.remote_gone) dream::render::fill_rect(px, w, w, h, 0, 0, static_cast<int>(w), static_cast<int>(h),
                                                     dream::render::kUiShade);
        dream::render::fill_rect(px, w, w, h, bx, by, bw, bh, 0xE0141414u);
        dream::render::fill_rect(px, w, w, h, bx, by, bw, static_cast<int>(2 * s), band);
        int y = by + line / 2 + static_cast<int>(2 * s);
        auto centered = [&](const std::string& t, unsigned scale, std::uint32_t fg) {
            dream::render::TextStyle st{fg, 0, scale};
            const int x = static_cast<int>(w) / 2 - static_cast<int>(dream::render::text_width(t, scale)) / 2;
            dream::render::draw_text(px, w, w, h, x, y, t, st);
            y += static_cast<int>(dream::render::text_height(scale)) + static_cast<int>(3 * s);
        };
        centered(title, ts, band);
        if (!detail.empty()) centered(detail, s, dream::render::kUiWhite);
        if (!session.empty()) centered(session, s, dream::render::kUiGrey);
        if (!report.empty()) centered(report, s, 0xFF2DC8EEu);  // amarillo
        if (!hint.empty()) centered(hint, s, dream::render::kUiGrey);
    }

    // 0.9.20: el aviso del fin de cada pelea versus (ganador, racha y marcador; con FT, el set) y las lineas del
    // chat, abajo a la izquierda sobre el juego.
    // 0.9.26: mejoras de uso en red.
    // - Historial contra cada rival: sets y peleas ganados y perdidos, en rivals.txt junto a la configuracion; se ve
    //   al conectar ("VS TORTITA: 12 - 9 SETS ..."). La clave es el nombre del rival en mayusculas.
    // - Resumen de la sesion al terminar (en el aviso final; si salio uno mismo, tras relanzar sin red).
    // - STREAM FILES: nombres y marcador en stream/*.txt para OBS (solo se escribe lo que cambia).
    // Todo sale de lo que ya cuenta la red (wins, sets, streak): las diferencias entre una consulta y la siguiente.
    struct RivalRec {
        unsigned sets_won = 0, sets_lost = 0, fights_won = 0, fights_lost = 0;
        std::string last;
    };
    bool rec_base = false, rec_shown = false, summary_shown = false;
    unsigned rec_w[2] = {0, 0}, rec_s[2] = {0, 0}, sess_best[2] = {0, 0};
    std::string rec_rival;
    std::map<std::string, std::string> stream_last;

    static std::string rivals_path() {
        const std::string b = default_settings_path();
        const auto slash = b.find_last_of("/\\");
        return (slash == std::string::npos ? std::string() : b.substr(0, slash + 1)) + "rivals.txt";
    }
    static std::string rival_key(const char* name) {
        std::string k = upper_ascii(name ? name : "");
        for (auto& c : k)
            if (c == '|' || c == '\n' || c == '\r') c = ' ';
        while (!k.empty() && k.back() == ' ') k.pop_back();
        return k;
    }
    static std::map<std::string, RivalRec> rivals_load() {
        std::map<std::string, RivalRec> m;
        std::ifstream in(rivals_path());
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> f;
            std::size_t a = 0;
            for (std::size_t b; (b = line.find('|', a)) != std::string::npos; a = b + 1) f.push_back(line.substr(a, b - a));
            f.push_back(line.substr(a));
            if (f.size() < 5 || f[0].empty()) continue;
            RivalRec r;
            r.sets_won = static_cast<unsigned>(std::strtoul(f[1].c_str(), nullptr, 10));
            r.sets_lost = static_cast<unsigned>(std::strtoul(f[2].c_str(), nullptr, 10));
            r.fights_won = static_cast<unsigned>(std::strtoul(f[3].c_str(), nullptr, 10));
            r.fights_lost = static_cast<unsigned>(std::strtoul(f[4].c_str(), nullptr, 10));
            if (f.size() > 5) r.last = f[5];
            m[f[0]] = r;
        }
        return m;
    }
    static void rivals_save(const std::map<std::string, RivalRec>& m) {
        const std::string path = rivals_path(), tmp = path + ".tmp";
        {
            std::ofstream out(tmp, std::ios::trunc);
            if (!out) return;
            out << "# KOF XI netplay record per opponent: name|sets won|sets lost|fights won|fights lost|last played\n";
            for (const auto& [k, r] : m)
                out << k << '|' << r.sets_won << '|' << r.sets_lost << '|' << r.fights_won << '|' << r.fights_lost << '|'
                    << r.last << '\n';
        }
        std::error_code ec;
        std::filesystem::rename(tmp, path, ec);
        if (ec) std::fprintf(stderr, "historial de rivales: no se pudo guardar %s\n", path.c_str());
    }
    static std::string today_text() {
        const std::time_t t = std::time(nullptr);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        char b[16];
        std::strftime(b, sizeof b, "%Y-%m-%d", &tm);
        return b;
    }
    static std::string record_text(const std::string& rival, const RivalRec& r) {
        std::string t = "VS " + rival + ":  ";
        if (r.sets_won + r.sets_lost) t += std::to_string(r.sets_won) + " - " + std::to_string(r.sets_lost) + " SETS   ";
        return t + std::to_string(r.fights_won) + " - " + std::to_string(r.fights_lost) + " FIGHTS";
    }
    // "P1  SETS 2 - 1  FIGHTS 8 - 6  P2   BEST STREAK P1 4" (como los paneles: P1 a la izquierda); vacio si no se
    // jugo ninguna pelea. La racha va al final: el aviso la quita si no cabe.
    std::string session_summary(const KofxiNetStatus& ns) const {
        if (ns.wins[0] + ns.wins[1] == 0) return {};
        std::string t = "P1  ";
        if (ns.sets[0] + ns.sets[1]) t += "SETS " + std::to_string(ns.sets[0]) + " - " + std::to_string(ns.sets[1]) + "  ";
        t += "FIGHTS " + std::to_string(ns.wins[0]) + " - " + std::to_string(ns.wins[1]) + "  P2";
        const unsigned best = std::max(sess_best[0], sess_best[1]);
        if (best >= 2) t += std::string("   BEST STREAK ") + (sess_best[0] >= sess_best[1] ? "P1 " : "P2 ") + std::to_string(best);
        return t;
    }
    void stream_write(const std::string& file, const std::string& text) {
        auto& last = stream_last[file];
        if (last == text) return;
        std::error_code ec;
        std::filesystem::create_directories("stream", ec);
        std::ofstream out("stream/" + file, std::ios::trunc);
        if (!out) return;
        out << text;
        last = text;
    }
    void net_records_tick() {
        if (!summary_shown) {  // tras LEAVE: el resumen de la sesion que se dejo
            summary_shown = true;
            if (const char* sum = std::getenv("KOFXI_SESSION_SUMMARY"); sum && *sum) {
                show_note(sum, 8000);
                std::fprintf(stderr, "kofxi red: %s\n", sum);
                put_env("KOFXI_SESSION_SUMMARY", "");
            }
        }
        KofxiNetStatus ns;
        if (!kofxi_net_status(ns) || !ns.started || ns.player < 1 || ns.player > 2) return;
        const int me = ns.player - 1, them = 1 - me;
        sess_best[0] = std::max(sess_best[0], ns.streak[0]);
        sess_best[1] = std::max(sess_best[1], ns.streak[1]);
        if (settings.stream_files) {
            const char* p1 = ns.player == 1 ? ns.name : ns.peer_name;
            const char* p2 = ns.player == 1 ? ns.peer_name : ns.name;
            const std::string n1 = p1[0] ? p1 : "P1", n2 = p2[0] ? p2 : "P2";
            const std::string set = ns.ft ? "FT" + std::to_string(ns.ft) : std::string("CASUAL");
            stream_write("p1_name.txt", n1);
            stream_write("p2_name.txt", n2);
            stream_write("p1_score.txt", std::to_string(ns.score[0]));
            stream_write("p2_score.txt", std::to_string(ns.score[1]));
            stream_write("p1_sets.txt", std::to_string(ns.sets[0]));
            stream_write("p2_sets.txt", std::to_string(ns.sets[1]));
            stream_write("set.txt", set);
            stream_write("scoreboard.txt", n1 + "  " + std::to_string(ns.score[0]) + " - " + std::to_string(ns.score[1]) + "  " +
                                               n2 + "  (" + set + ")");
        }
        const std::string rival = rival_key(ns.peer_name);
        if (rival.empty()) return;
        const bool reset = !rec_base || rival != rec_rival || ns.wins[0] < rec_w[0] || ns.wins[1] < rec_w[1] ||
                           ns.sets[0] < rec_s[0] || ns.sets[1] < rec_s[1];
        if (reset) {  // primera consulta del proceso (tambien tras una reconexion, que trae el marcador): sin sumar
            rec_base = true;
            rec_rival = rival;
            rec_w[0] = ns.wins[0], rec_w[1] = ns.wins[1], rec_s[0] = ns.sets[0], rec_s[1] = ns.sets[1];
            if (!rec_shown) {
                rec_shown = true;
                const auto m = rivals_load();
                if (const auto it = m.find(rival); it != m.end()) {
                    show_note(record_text(ns.peer_name, it->second), 5000);
                    std::fprintf(stderr, "kofxi red: %s\n", record_text(rival, it->second).c_str());
                }
            }
            return;
        }
        const unsigned fw = ns.wins[me] - rec_w[me], fl = ns.wins[them] - rec_w[them];
        const unsigned sw = ns.sets[me] - rec_s[me], sl = ns.sets[them] - rec_s[them];
        if (fw + fl + sw + sl == 0) return;
        rec_w[0] = ns.wins[0], rec_w[1] = ns.wins[1], rec_s[0] = ns.sets[0], rec_s[1] = ns.sets[1];
        auto m = rivals_load();
        auto& r = m[rival];
        r.fights_won += fw, r.fights_lost += fl, r.sets_won += sw, r.sets_lost += sl;
        r.last = today_text();
        rivals_save(m);
    }

    // 0.9.26: aviso de version nueva al abrir el juego (solo versiones estables: la consulta usa releases/latest).
    // Sale una vez por arranque, sin red, sin repeticion y fuera de una pelea; UPDATE NOW instala (Windows) o abre la
    // pagina de descarga, SKIP THIS VERSION no vuelve a avisar de esa version y REMIND ME LATER avisa al abrir otra vez.
    bool upd_open = false, upd_offered = false, upd_installing = false;
    int upd_pick = 0;
    std::string upd_version, upd_line;
    std::chrono::steady_clock::time_point upd_in{}, upd_out{};
    void update_prompt_tick() {
        if (upd_offered || !g_update_done) return;
        std::string newer;
        {
            std::lock_guard<std::mutex> lock(g_update_mutex);
            newer = g_update_newer;
        }
        if (newer.empty() || newer == settings.update_skip) {
            if (!newer.empty()) std::fprintf(stderr, "actualizacion: %s disponible (omitida por SKIP THIS VERSION)\n", newer.c_str());
            upd_offered = true;
            return;
        }
        KofxiNetStatus ns;
        if (kofxi_net_status(ns) || kofxi_replay_status().playing || menu.is_open() || system.is_open() || chat_typing) return;
        if (kofxi_fight_view(memory_->ram()).in_fight) return;  // espera a que termine la pelea
        upd_offered = upd_open = true;
        upd_pick = 0;
        upd_version = newer;
        upd_line.clear();
        upd_in = std::chrono::steady_clock::now();
        window.set_escape_quits(false);
        std::fprintf(stderr, "actualizacion: aviso de la version %s\n", newer.c_str());
    }
    void update_prompt_close() {
        upd_open = false;
        upd_out = std::chrono::steady_clock::now();
        arm_input_gate();
        rearm_escape = true;
    }
    // Teclas del aviso (true: se usaron aqui).
    bool update_prompt_input() {
        using dream::render::vk::Control;
        if (!upd_open) return false;
        if (upd_installing) {  // Windows: la barra de la instalacion; si falla, cualquier boton cierra
            bool failed = false;
            {
                std::lock_guard<std::mutex> lock(g_update_mutex);
                upd_line = g_update_run.line;
                failed = g_update_run.failed;
            }
            if (failed && (window.pressed(Control::A) || window.pressed(Control::Start) || window.pressed(Control::B) ||
                           window.pressed(Control::Back)))
                update_prompt_close();
            return true;
        }
        if (window.pressed(Control::Down)) upd_pick = (upd_pick + 1) % 3;
        if (window.pressed(Control::Up)) upd_pick = (upd_pick + 2) % 3;
        int choose = -1;
        if (window.pressed(Control::A) || window.pressed(Control::Start)) choose = upd_pick;
        else if (window.pressed(Control::B) || window.pressed(Control::Back)) choose = 2;  // Esc: REMIND ME LATER
        if (choose == 0) {
            bool here = false;
            std::string page;
            {
                std::lock_guard<std::mutex> lock(g_update_mutex);
                here = g_update_info.installable_here();
                page = g_update_info.page_url;
            }
            if (here) {
                upd_installing = true;
                start_update_install();  // al terminar, el bucle de siempre relanza el juego
                std::fprintf(stderr, "actualizacion: UPDATE NOW (%s)\n", upd_version.c_str());
            } else {
                kofxi_update_open_page(page);
                std::fprintf(stderr, "actualizacion: UPDATE NOW: se abre la pagina de descarga\n");
                update_prompt_close();
            }
        } else if (choose == 1) {
            settings.update_skip = upd_version;
            settings_dirty = true;
            save_settings_if_dirty();
            std::fprintf(stderr, "actualizacion: SKIP THIS VERSION (%s)\n", upd_version.c_str());
            update_prompt_close();
        } else if (choose == 2) {
            std::fprintf(stderr, "actualizacion: REMIND ME LATER\n");
            update_prompt_close();
        }
        return true;
    }
    bool draw_update_prompt(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_height;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const auto now = std::chrono::steady_clock::now();
        float t;
        if (upd_open) {
            t = std::min(1.0f, std::chrono::duration<float>(now - upd_in).count() / 0.25f);
        } else {
            const float out = std::chrono::duration<float>(now - upd_out).count() / 0.2f;
            if (upd_out == std::chrono::steady_clock::time_point{} || out >= 1.0f) return false;
            t = 1.0f - out;
        }
        t = t * t * (3 - 2 * t);
        auto fade = [t](std::uint32_t c) {
            return (c & 0x00FFFFFFu) | (static_cast<std::uint32_t>(static_cast<float>(c >> 24) * t) << 24);
        };
        const unsigned s = std::max(1u, hud_scale(w)), big = 2 * s;
        const int si = static_cast<int>(s);
        fill_rect(px, w, w, h, 0, 0, static_cast<int>(w), static_cast<int>(h), fade(0x900A0A12u));
        const int bw = std::min(static_cast<int>(w) - 8 * si, gx(w, 340)), bh = gy(h, 100);
        const int bx = (static_cast<int>(w) - bw) / 2;
        const int by = (static_cast<int>(h) - bh) / 2 + static_cast<int>((1.0f - t) * static_cast<float>(gy(h, 20)));
        fill_rect(px, w, w, h, bx, by, bw, bh, fade(0xE8141418u));
        fill_rect(px, w, w, h, bx, by, bw, 3 * si, fade(dream::render::kUiOrange));
        const int lh = static_cast<int>(text_height(s)) + 4 * si;
        auto center = [&](int y, const std::string& text, std::uint32_t ink, unsigned sc) {
            draw_text(px, w, w, h, static_cast<int>(w) / 2 - static_cast<int>(text_width(text, sc)) / 2, y, text,
                      TextStyle{fade(ink), 0, sc});
        };
        int y = by + 8 * si;
        center(y, "NEW UPDATE AVAILABLE", dream::render::kUiOrange, big);
        y += static_cast<int>(text_height(big)) + 4 * si;
        center(y, std::string(KOFXI_VERSION) + "  >  " + upd_version, kHudWhite, s);
        y += lh + 2 * si;
        if (upd_installing) {
            center(y, upd_line.empty() ? "STARTING THE UPDATE..." : upd_line, kHudYellow, s);
            return true;
        }
        static const char* const kItems[] = {"UPDATE NOW", "SKIP THIS VERSION", "REMIND ME LATER"};
        const int iw = static_cast<int>(text_width("> SKIP THIS VERSION", s));
        for (int i = 0; i < 3; ++i) {
            const bool sel = i == upd_pick;
            const int x = static_cast<int>(w) / 2 - iw / 2;
            if (sel) fill_rect(px, w, w, h, x - 3 * si, y - 2 * si, iw + 6 * si, lh - si, fade(0x5028A0F0u));
            draw_text(px, w, w, h, x, y, std::string(sel ? "> " : "  ") + kItems[i], TextStyle{fade(sel ? kHudWhite : kHudGrey), 0, s});
            y += lh;
        }
        center(by + bh - lh, "UP / DOWN: CHOOSE    A / ENTER: OK", kHudGrey, s);
        return true;
    }

    // 0.9.25: pantalla SET OVER (fin de set). Fondo translucido como el de los paneles laterales; entra en 250 ms
    // (se oscurece el juego y el recuadro sube) y sale en 200 ms al decidirse. Devuelve true mientras se ve.
    KofxiNetStatus endset_last{};
    std::chrono::steady_clock::time_point endset_in{}, endset_out{};
    bool endset_shown = false;
    bool draw_endset(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const KofxiNetStatus& live) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_height;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const auto now = std::chrono::steady_clock::now();
        const bool open = live.endset_open && !live.remote_gone;
        if (open && !endset_shown) {
            endset_shown = true;
            endset_in = now;
        } else if (!open && endset_shown) {
            endset_shown = false;
            endset_out = now;
        }
        if (open) endset_last = live;
        float t = 0;
        if (open) {
            t = std::min(1.0f, std::chrono::duration<float>(now - endset_in).count() / 0.25f);
        } else {
            const float out = std::chrono::duration<float>(now - endset_out).count() / 0.2f;
            if (endset_out == std::chrono::steady_clock::time_point{} || out >= 1.0f) return false;
            t = 1.0f - out;
        }
        t = t * t * (3 - 2 * t);  // suave al empezar y al terminar
        const KofxiNetStatus& ns = endset_last;
        // 0.9.25 (animacion B): segundos desde que se abrio, para lo que se mueve.
        const float el = std::chrono::duration<float>(now - endset_in).count();
        auto fade = [t](std::uint32_t c) {
            const auto a = static_cast<std::uint32_t>(static_cast<float>(c >> 24) * t);
            return (c & 0x00FFFFFFu) | (a << 24);
        };
        const unsigned s = std::max(1u, hud_scale(w)), big = 2 * s;
        const int si = static_cast<int>(s);
        // Fondo: el juego oscurecido con el tono de los paneles (negro azulado) y franjas diagonales tenues que se
        // desplazan despacio (en escalones de 2 px de la escala, para no dibujar una linea por pixel).
        fill_rect(px, w, w, h, 0, 0, static_cast<int>(w), static_cast<int>(h), fade(0xB00A0A12u));
        {
            const int period = 48 * si, band = 14 * si, step = 2 * si;
            const int shift = static_cast<int>(std::fmod(el * 18.0f * static_cast<float>(si), static_cast<float>(period)));
            for (int yy = 0; yy < static_cast<int>(h); yy += step)
                for (int x0 = -period + ((yy + shift) % period); x0 < static_cast<int>(w); x0 += period)
                    fill_rect(px, w, w, h, x0, yy, band, step, fade(0x142D8BEEu));
        }
        const int bw = std::min(static_cast<int>(w) - 8 * si, gx(w, 460)), bh = gy(h, 160);
        const int bx = (static_cast<int>(w) - bw) / 2;
        const int by = (static_cast<int>(h) - bh) / 2 + static_cast<int>((1.0f - t) * static_cast<float>(gy(h, 24)));
        fill_rect(px, w, w, h, bx, by, bw, bh, fade(0xE0141418u));
        fill_rect(px, w, w, h, bx, by, bw, 3 * si, fade(dream::render::kUiOrange));
        {   // brillo que cruza la banda naranja cada 2,5 s
            const int seg = bw / 6;
            const int sx = bx - seg + static_cast<int>(std::fmod(el, 2.5f) / 2.5f * static_cast<float>(bw + seg));
            const int x0 = std::max(sx, bx), x1 = std::min(sx + seg, bx + bw);
            if (x1 > x0) fill_rect(px, w, w, h, x0, by, x1 - x0, 3 * si, fade(0xB0B4E6FFu));
        }
        const int lh = static_cast<int>(text_height(s)) + 3 * si, blh = static_cast<int>(text_height(big)) + 3 * si;
        auto center = [&](int y, const std::string& text, std::uint32_t ink, unsigned sc) {
            draw_text(px, w, w, h, static_cast<int>(w) / 2 - static_cast<int>(text_width(text, sc)) / 2, y, text,
                      TextStyle{fade(ink), 0, sc});
        };
        const bool me_p1 = ns.player == 1;
        const std::string n1 = (me_p1 ? ns.name : ns.peer_name)[0] ? (me_p1 ? ns.name : ns.peer_name) : "P1";
        const std::string n2 = (me_p1 ? ns.peer_name : ns.name)[0] ? (me_p1 ? ns.peer_name : ns.name) : "P2";
        const auto ft_text = [](unsigned ft) { return ft ? "FT" + std::to_string(ft) : std::string("CASUAL"); };
        int y = by + 7 * si;
        center(y, "SET OVER", dream::render::kUiOrange, big);
        y += blh + si;
        const std::string& winner = ns.endset_winner == 0 ? n1 : n2;
        {   // el nombre del ganador entra un poco mas grande y se asienta (0,2 s despues de abrirse)
            const unsigned wsc = el > 0.15f && el < 0.4f ? big + s : big;
            const int lift = wsc > big ? static_cast<int>(text_height(wsc) - text_height(big)) / 2 : 0;
            if (el > 0.15f) center(y - lift, winner + " WINS " + ft_text(ns.endset_set_ft), ns.endset_winner == 0 ? kHudRed : kHudBlue, wsc);
        }
        y += blh;
        center(y, n1 + "   " + std::to_string(ns.endset_score[0]) + " - " + std::to_string(ns.endset_score[1]) + "   " + n2,
               kHudWhite, s);
        y += lh + si;
        // Peleas del set: un cuadrado por pelea con el color del ganador (P1 rojo, P2 azul).
        if (ns.endset_hist_n) {
            const int box = 5 * si, gap = 2 * si, n = static_cast<int>(ns.endset_hist_n);
            const std::string label = "FIGHTS ";
            const int lw = static_cast<int>(text_width(label, s));
            int x = static_cast<int>(w) / 2 - (lw + n * (box + gap)) / 2;
            draw_text(px, w, w, h, x, y, label, TextStyle{fade(kHudGrey), 0, s});
            x += lw;
            for (int i = 0; i < n; ++i, x += box + gap) {  // aparecen de a uno, creciendo desde el centro
                const float k = std::clamp((el - 0.35f - 0.08f * static_cast<float>(i)) / 0.12f, 0.0f, 1.0f);
                const int bs = static_cast<int>(static_cast<float>(box) * k);
                if (bs > 0)
                    fill_rect(px, w, w, h, x + (box - bs) / 2, y - si + (box - bs) / 2, bs, bs,
                              fade(ns.endset_hist[i] == 0 ? kHudRed : kHudBlue));
            }
            y += lh + si;
        }
        {   // 0.9.26: sets de esta sesion
            center(y, "SETS   " + n1 + "  " + std::to_string(ns.sets[0]) + " - " + std::to_string(ns.sets[1]) + "  " + n2, kHudGrey, s);
            y += lh;
        }
        if (ns.streak[0] >= 2 || ns.streak[1] >= 2) {
            const int sd = ns.streak[0] >= 2 ? 0 : 1;
            center(y, (sd == 0 ? n1 : n2) + "  " + std::to_string(ns.streak[sd]) + " WIN STREAK", kHudYellow, s);
            y += lh;
        }
        y += si;
        fill_rect(px, w, w, h, bx + 6 * si, y, bw - 12 * si, si, fade(0xFF6E6450u));
        y += 3 * si;
        // 0.9.25.1: el proximo set es del mismo formato.
        center(y, "NEXT SET   " + ft_text(ns.endset_set_ft), kHudWhite, s);
        y += lh + si;
        if (ns.endset_starting) {  // 0.9.26: decidido NEW SET: empieza en un momento, en esta misma sesion
            center(y + lh / 2, "STARTING THE NEXT SET...", 0xFF50DC46u, s);
            return true;
        }
        // Lo que eligio cada uno.
        auto choice = [](unsigned c) { return c == 1 ? std::string("NEW SET") : c == 2 ? std::string("LEAVE") : std::string("CHOOSING..."); };
        auto choice_ink = [](unsigned c) { return c == 1 ? 0xFF50DC46u : c == 2 ? 0xFF5546EBu : 0xFFBEBEBEu; };
        const unsigned c1 = me_p1 ? ns.endset_mine : ns.endset_theirs, c2 = me_p1 ? ns.endset_theirs : ns.endset_mine;
        const int colx = bx + bw / 2;
        for (int side = 0; side < 2; ++side) {
            const std::string& nm = side == 0 ? n1 : n2;
            const unsigned c = side == 0 ? c1 : c2;
            draw_text(px, w, w, h, colx - static_cast<int>(text_width(nm + "  ", s)), y, nm, TextStyle{fade(side == 0 ? kHudRed : kHudBlue), 0, s});
            draw_text(px, w, w, h, colx + 2 * si, y, choice(c), TextStyle{fade(choice_ink(c)), 0, s});
            y += lh;
        }
        // Teclas y cuenta regresiva.
        const std::string keys = "A / ENTER: NEW SET    B / ESC: LEAVE";
        draw_text(px, w, w, h, bx + 6 * si, by + bh - lh - 2 * si, keys, TextStyle{fade(kHudGrey), 0, s});
        const std::string secs = std::to_string(ns.endset_left);
        // Los ultimos 3 s late: un poco mas grande al empezar cada segundo.
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
        const unsigned csc = ns.endset_left <= 3 && ms < 160 ? big + s : big;
        draw_text(px, w, w, h, bx + bw - 6 * si - static_cast<int>(text_width(secs, csc)), by + 7 * si - (csc > big ? si : 0), secs,
                  TextStyle{fade(ns.endset_left <= 3 ? kHudRed : kHudWhite), 0, csc});
        return true;
    }

    void draw_net_social(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const KofxiNetStatus& ns, unsigned s) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_height;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const auto now = std::chrono::steady_clock::now();
        // 0.9.25: SET OVER va debajo del chat (para ponerse de acuerdo) y en lugar del aviso de la pelea.
        const bool endset_on = !menu.is_open() && !system.is_open() && draw_endset(px, w, h, ns);
        kofxi_net_chat_state(chat_typing, !settings.net_chat);  // 0.9.24: solo sale algo si cambio
        for (auto& l : kofxi_net_chat_take()) {
            chat_history.push_back(l);
            while (chat_history.size() > 30) chat_history.pop_front();
            // 0.9.25: 8 s, y uno mas por cada 12 letras pasadas las 36 (un mensaje de 100 queda unos 13 s).
            const auto secs = 8 + (l.text.size() > 36 ? static_cast<int>((l.text.size() - 36) / 12) : 0);
            if (settings.net_chat || l.side < 0) chat_lines.push_back({std::move(l), now + std::chrono::seconds(secs)});
        }
        while (!chat_lines.empty() && (chat_lines.front().until < now || chat_lines.size() > 4)) chat_lines.pop_front();
        if (ns.remote_gone) chat_lines.clear();
        const int clh = static_cast<int>(text_height(s)) + static_cast<int>(2 * s);
        const int cx = gx(w, 54);
        auto chat_row = [&](int y, const std::string& who, std::uint32_t who_color, const std::string& text,
                            std::uint32_t text_color, int indent = 0) {
            const int tw = static_cast<int>(text_width(who + text, s)) + indent;
            fill_rect(px, w, w, h, cx - static_cast<int>(2 * s), y - static_cast<int>(s), tw + static_cast<int>(4 * s), clh,
                      0xC0141414u);
            if (!who.empty()) draw_text(px, w, w, h, cx, y, who, TextStyle{who_color, 0, s});
            draw_text(px, w, w, h, cx + indent + static_cast<int>(text_width(who, s)), y, text, TextStyle{text_color, 0, s});
        };
        auto who_of = [](const KofxiChatLine& l) {
            return l.side < 0 ? std::string() : (l.name.empty() ? std::string(l.side == 0 ? "P1" : "P2") : l.name) + ": ";
        };
        // 0.9.25: los mensajes largos (hasta 100) se parten en varias filas, por palabras, sin pasar de ~60% del ancho;
        // las filas siguientes van debajo del texto, no del nombre.
        const int chat_max_w = std::max(static_cast<int>(text_width("0123456789012345678901234567890", s)),
                                        static_cast<int>(w) * 6 / 10 - cx);
        auto wrap = [&](const std::string& who, const std::string& text) {
            std::vector<std::string> rows;
            const int room = std::max(static_cast<int>(text_width("0000000000", s)),
                                      chat_max_w - static_cast<int>(text_width(who, s)));
            std::string cur;
            std::size_t i = 0;
            while (i < text.size()) {
                std::size_t j = text.find(' ', i);
                if (j == std::string::npos) j = text.size();
                std::string word = text.substr(i, j - i);
                const std::string trial = cur.empty() ? word : cur + " " + word;
                if (static_cast<int>(text_width(trial, s)) <= room) {
                    cur = trial;
                } else {
                    if (!cur.empty()) rows.push_back(cur);
                    // Una palabra mas larga que la fila se corta donde no cabe.
                    while (static_cast<int>(text_width(word, s)) > room && word.size() > 1) {
                        std::size_t k = word.size();
                        while (k > 1 && static_cast<int>(text_width(word.substr(0, k), s)) > room) --k;
                        rows.push_back(word.substr(0, k));
                        word = word.substr(k);
                    }
                    cur = word;
                }
                i = j + 1;
            }
            if (!cur.empty() || rows.empty()) rows.push_back(cur);
            return rows;
        };
        // Dibuja un mensaje desde la fila `y` hacia abajo; devuelve cuantas filas uso.
        auto chat_msg = [&](int y, const std::string& who, std::uint32_t who_color, const std::string& text,
                            std::uint32_t text_color) {
            const auto rows = wrap(who, text);
            const int indent = static_cast<int>(text_width(who, s));
            for (std::size_t r = 0; r < rows.size(); ++r)
                chat_row(y + static_cast<int>(r) * clh, r == 0 ? who : std::string(), who_color, rows[r], text_color,
                         r == 0 ? 0 : indent);
            return static_cast<int>(rows.size());
        };
        if (chat_typing) {
            // 0.9.24: la linea que se escribe, y encima las ultimas 8 de la sesion (sin plazo).
            int y = gy(h, 372);
            const bool blink = (std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() / 400) % 2 == 0;
            const std::string draft_shown = chat_draft + (blink ? "_" : " ");
            const int draft_rows = static_cast<int>(wrap("SAY: ", draft_shown).size());
            y -= (draft_rows - 1) * clh;  // la linea crece hacia arriba: las ayudas quedan en su sitio
            chat_msg(y, "SAY: ", kHudYellow, draft_shown, kHudWhite);
            const int line_top = y;
            y += (draft_rows - 1) * clh;
            std::vector<std::pair<std::string, std::uint32_t>> notes;
            if (ns.peer_chat_off) notes.push_back({"THE OTHER PLAYER HAS CHAT OFF", kHudGrey});
            notes.push_back({std::to_string(chat_draft.size()) + "/" + std::to_string(kKofxiChatMax) +
                                 (chat_from_pad ? "   ENTER: SEND (EMPTY: CLOSE)" : "   ENTER: SEND   ESC: CLOSE"),
                             kHudGrey});
            for (const auto& n : notes) {
                y += clh;
                chat_row(y, "", 0, n.first, n.second);
            }
            int bottom = line_top;  // el historial termina justo arriba de la linea
            int shown_rows = 0;
            for (std::size_t i = chat_history.size(); i-- > 0 && shown_rows < 10;) {
                const auto& c = chat_history[i];
                const int rows = static_cast<int>(wrap(who_of(c), c.text).size());
                bottom -= rows * clh;
                chat_msg(bottom, who_of(c), c.side == 0 ? kHudRed : kHudBlue, c.text, c.side < 0 ? kHudGrey : kHudWhite);
                shown_rows += rows;
            }
        } else {
            std::vector<std::pair<std::string, std::uint32_t>> notes;
            if (settings.net_chat && ns.peer_typing && !ns.remote_gone)
                notes.push_back({(ns.peer_name[0] ? std::string(ns.peer_name) : std::string(ns.player == 1 ? "P2" : "P1")) +
                                     " IS TYPING...", kHudGrey});
            if (now < chat_note_until) notes.push_back({chat_note, kHudGrey});
            int y = gy(h, 372);
            for (const auto& n : notes) {
                chat_row(y, "", 0, n.first, n.second);
                y += clh;
            }
        }
        if (window.quick_wheel_open()) {
            // 0.9.24: la rueda, en el centro: 8 frases alrededor, la elegida en amarillo.
            const int cxm = static_cast<int>(w) / 2, cym = static_cast<int>(h) / 2;
            int widest = 0;
            for (unsigned i = 0; i < 8; ++i)
                widest = std::max(widest, static_cast<int>(text_width(dream::render::quick_phrase(settings, i), s)));
            const int rx = std::max(widest, static_cast<int>(text_width("ONE MORE?", s))) / 2 + static_cast<int>(40 * s);
            const int ry = clh * 4;  // las diagonales (0,7) quedan una linea y algo bajo la de arriba
            static const int kDx[8] = {0, 1, 1, 1, 0, -1, -1, -1}, kDy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
            const int sel = window.quick_wheel_dir();
            for (int i = 0; i < 8; ++i) {
                const std::string t = dream::render::quick_phrase(settings, static_cast<unsigned>(i));
                const int tw = static_cast<int>(text_width(t, s));
                const int x = cxm + kDx[i] * rx * (kDy[i] ? 7 : 10) / 10 - tw / 2;
                const int y = cym + kDy[i] * ry * (kDx[i] ? 7 : 10) / 10 - static_cast<int>(text_height(s)) / 2;
                fill_rect(px, w, w, h, x - static_cast<int>(3 * s), y - static_cast<int>(2 * s), tw + static_cast<int>(6 * s),
                          clh + static_cast<int>(2 * s), i == sel ? 0xE0205070u : 0xC0141414u);
                draw_text(px, w, w, h, x, y, t, TextStyle{i == sel ? kHudYellow : kHudWhite, 0, s});
            }
            const std::string hint = sel < 0 ? "CHOOSE" : "LET GO";
            draw_text(px, w, w, h, cxm - static_cast<int>(text_width(hint, s)) / 2, cym - static_cast<int>(text_height(s)) / 2, hint,
                      TextStyle{kHudGrey, 0, s});
        }
        if (!chat_typing && !chat_lines.empty()) {
            int total = 0;
            for (const auto& c : chat_lines) total += static_cast<int>(wrap(who_of(c.line), c.line.text).size());
            int y = gy(h, 372) - clh * total;
            for (const auto& c : chat_lines)
                y += clh * chat_msg(y, who_of(c.line), c.line.side == 0 ? kHudRed : kHudBlue, c.line.text,
                                    c.line.side < 0 ? kHudGrey : kHudWhite);
        }
        if (ns.event_id < fight_event_seen) fight_event_seen = ns.event_id;  // sesion nueva
        if (endset_on || ns.endset_open) {  // 0.9.25: la pantalla SET OVER ya dice quien gano el set
            fight_event_seen = ns.event_id;
            return;
        }
        if (ns.event_id != fight_event_seen) {
            fight_event_seen = ns.event_id;
            fight_event_until = now + std::chrono::seconds(ns.event_set_won ? 6 : 3);
        }
        if (now >= fight_event_until || ns.event_winner < 0 || ns.remote_gone || ns.unstable || menu.is_open() || system.is_open())
            return;
        const int wn = ns.event_winner;
        const char* nm = (ns.player - 1 == wn) ? ns.name : ns.peer_name;  // ns.player es 1 o 2
        const std::string who = nm[0] ? nm : (wn == 0 ? "P1" : "P2");
        const std::string score = std::to_string(ns.event_score[0]) + " - " + std::to_string(ns.event_score[1]);
        std::vector<std::pair<std::string, std::uint32_t>> lines;
        const unsigned big = std::max(2u, 2u * (w / kGuestWidth));
        if (ns.event_set_won) {
            lines.push_back({who + " WINS THE SET", dream::render::kUiOrange});
            lines.push_back({"FT" + std::to_string(ns.ft) + "  " + score, kHudWhite});
            if (ns.event_streak >= 2) lines.push_back({std::to_string(ns.event_streak) + " WIN STREAK", kHudYellow});
            lines.push_back({"NEW SET  0 - 0", kHudGrey});
        } else {
            lines.push_back({who + " WINS", dream::render::kUiOrange});
            if (ns.event_streak >= 2) lines.push_back({std::to_string(ns.event_streak) + " WIN STREAK", kHudYellow});
            lines.push_back({(ns.ft ? "FT" + std::to_string(ns.ft) + "  " : std::string()) + score, kHudGrey});
        }
        unsigned tw = 0;
        for (const auto& l : lines) tw = std::max(tw, text_width(l.first, big));
        const int line = static_cast<int>(text_height(big)) + static_cast<int>(3 * big);
        const int bw = static_cast<int>(tw) + static_cast<int>(16 * big);
        const int bh = line * static_cast<int>(lines.size()) + static_cast<int>(6 * big);
        const int bx = (static_cast<int>(w) - bw) / 2, by = gy(h, 150);
        fill_rect(px, w, w, h, bx, by, bw, bh, 0xE0141414u);
        fill_rect(px, w, w, h, bx, by, bw, static_cast<int>(2 * big), dream::render::kUiOrange);
        int y = by + static_cast<int>(5 * big);
        for (const auto& l : lines) {
            draw_text(px, w, w, h, static_cast<int>(w) / 2 - static_cast<int>(text_width(l.first, big)) / 2, y, l.first,
                      TextStyle{l.second, 0, big});
            y += line;
        }
    }

    // Coordenadas del juego (640x480) a pixeles del cuadro, que puede estar a otra resolucion interna.
    static int gx(std::uint32_t w, int x) { return static_cast<int>(static_cast<long long>(x) * w / kGuestWidth); }
    static int gy(std::uint32_t h, int y) { return static_cast<int>(static_cast<long long>(y) * h / kGuestHeight); }

    static constexpr std::uint32_t kHudRed = 0xFF5546EBu, kHudBlue = 0xFFFF8C50u;  // como los anillos P1/P2
    static constexpr std::uint32_t kHudGrey = 0xFFBEBEBEu, kHudWhite = 0xFFFFFFFFu;
    static constexpr std::uint32_t kHudYellow = 0xFF2DD7FFu;  // marcador
    static constexpr std::uint32_t kHudLeader = 0xFF50DC46u;  // verde de la barra del lider en el juego
    static constexpr std::uint32_t kHudKo = 0xFF484878u;  // 9.13: personaje derrotado (rojo oscuro, el del port PS2)
    struct HudPiece {
        std::string text;
        std::uint32_t fg;
    };
    static int hud_width(const std::vector<HudPiece>& line, unsigned s) {
        int tw = 0;
        for (const auto& p : line) tw += static_cast<int>(dream::render::text_width(p.text, s));
        return tw;
    }
    // Una linea con trozos de distinto color sobre una sola franja oscura.
    static void draw_pieces(std::uint32_t* px, std::uint32_t w, std::uint32_t h, int x, int y,
                            const std::vector<HudPiece>& line, unsigned s) {
        const int si = static_cast<int>(s);
        dream::render::fill_rect(px, w, w, h, x - si, y - si, hud_width(line, s) + si,
                                 static_cast<int>(dream::render::text_height(s)) + si, 0xC0000000u);
        for (const auto& p : line) {
            dream::render::draw_text(px, w, w, h, x, y, p.text, dream::render::TextStyle{p.fg, 0, s});
            x += static_cast<int>(dream::render::text_width(p.text, s));
        }
    }

    // Linea de abajo a la derecha (fase 9.4b): FPS y datos de red en gris, entre CREDIT(S) y el anillo de
    // poder de P2, sin tapar nada del juego. F10 la oculta; los avisos de red se ven siempre.
    void draw_info_line(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const std::string& status,
                        const std::string& short_status, bool status_is_stats = false, bool on_left = false,
                        bool raised = false, const std::string& detail = std::string()) {
        const unsigned s = hud_scale(w);
        const std::string fps = show_fps ? [&] {
            char b[32];
            std::snprintf(b, sizeof b, "%.0f FPS %.2fX", fps_shown, speed_shown);
            return std::string(b);
        }() : std::string();
        const std::string lag = show_fps ? lag_text() : std::string();  // 0.9.27.1: en su color
        // A la derecha entre CREDIT(S) y el anillo de P2; a la izquierda (cuando el nombre de P2 ocupa la
        // derecha) entre el anillo de P1 y CREDIT(S).
        const int right = on_left ? gx(w, 252) : gx(w, raised ? 634 : 590), left = on_left ? gx(w, 54) : gx(w, 356);
        auto build = [&](const std::string& st, bool with_fps) {
            std::vector<HudPiece> line;
            // Con un aviso de red (rival se fue, esperando...) los FPS sobran: el juego esta detenido.
            if (with_fps && !fps.empty() && (st.empty() || status_is_stats)) {
                line.push_back({fps, kHudGrey});
                if (!lag.empty()) line.push_back({lag, lag_ink()});
                if (!st.empty()) line.push_back({"   ", kHudGrey});
            }
            if (!st.empty()) line.push_back({st, status_is_stats ? kHudGrey : kHudWhite});
            return line;
        };
        auto line = build(status, true);
        if (right - hud_width(line, s) < left) line = build(short_status, true);
        if (right - hud_width(line, s) < left) line = build(short_status, false);
        if (line.empty()) return;
        // raised: una fila mas arriba, cuando la fila de CREDIT(S) la ocupan los nombres (fuera de la pelea).
        const int y = static_cast<int>(h) - static_cast<int>((raised ? 21 : 10) * s);
        const int x = on_left ? left : std::max(static_cast<int>(2 * s), right - hud_width(line, s));
        draw_pieces(px, w, h, x, y, line, s);
        // STATS DETAIL = FULL: una segunda linea encima, alineada igual (fase 9.4b).
        if (!detail.empty()) {
            const std::vector<HudPiece> d{{detail, kHudGrey}};
            const int dx = on_left ? left : std::max(static_cast<int>(2 * s), right - hud_width(d, s));
            draw_pieces(px, w, h, dx, y - static_cast<int>(11 * s), d, s);
        }
    }

    // Texto de estado de la partida en red: el aviso (esperando, desync, rival se fue) o, con FPS + STATS,
    // los datos de ping y rollback. `stats` es true solo para esto ultimo.
    void net_status_text(const KofxiNetStatus& ns, std::string& status, std::string& short_status, bool& stats) const {
        if (ns.prefix || !ns.started) {
            // Van en el cartel del centro (draw_net_banner).
        } else if (ns.desync) {
            status = "NETPLAY  DESYNC DETECTED (FRAME " + std::to_string(ns.desync_frame) + ")";
            short_status = "DESYNC";
        } else if (ns.remote_gone) {
            // Ya esta en el cartel del centro; abajo no se repite.
        } else if (show_fps) {
            char line[64];
            // Con retrasos distintos (fase 10.3: cada uno cambia el suyo) se ven los dos: D2/3 = el propio/el del rival.
            char dl[16];
            if (ns.rival_delay != ns.delay) std::snprintf(dl, sizeof dl, "D%u/%u", ns.delay, ns.rival_delay);
            else std::snprintf(dl, sizeof dl, "D%u", ns.delay);
            std::snprintf(line, sizeof line, "%uMS %s RB%u%s", ns.ping, dl, ns.last_rollback, ns.waiting ? " WAIT" : "");
            status = short_status = line;
            stats = true;
        }
    }

    // Partida en red: avisos grandes, nombres bajo CHALLENGER durante la pelea y la linea de abajo.
    void draw_net_hud(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        KofxiNetStatus ns;
        if (!kofxi_net_status(ns)) return;
        if (!menu.is_open() && !system.is_open()) draw_net_banner(px, w, h, ns);
        const unsigned s = hud_scale(w);
        draw_net_social(px, w, h, ns, s);
        // Nombres (fase 9.4b): P1 bajo su CHALLENGER a la izquierda, P2 bajo el suyo a la derecha, con
        // las victorias de la sesion. 9.9: siempre ahi arriba, en todas las pantallas y tambien contra la
        // CPU; no se mueven. F7 los oculta.
        const bool p1_low = false, p2_low = false, info_raised = false;
        if (!panels_active && settings.net_show_names && ns.started && !ns.prefix && !ns.remote_gone) {
            const char* n1 = ns.player == 1 ? ns.name : ns.peer_name;
            const char* n2 = ns.player == 1 ? ns.peer_name : ns.name;
            const int top = gy(h, 23);
            // Victorias en peleas versus de esta sesion, en amarillo junto al nombre (como Flycast Dojo).
            const bool sc = settings.net_show_score;
            const auto streak = [&](int side) { return ns.streak[side] >= 2 ? "STREAK " + std::to_string(ns.streak[side]) : std::string(); };
            const std::string w1 = sc ? "  " + std::to_string(ns.score[0]) + (ns.streak[0] >= 2 ? "  " + streak(0) : "") : "";
            const std::string w2 = sc ? (ns.streak[1] >= 2 ? streak(1) + "  " : "") + std::to_string(ns.score[1]) + "  " : "";
            if (sc && ns.ft) {
                const std::vector<HudPiece> ft{{"FT" + std::to_string(ns.ft), kHudGrey}};
                draw_pieces(px, w, h, gx(w, 320) - hud_width(ft, s) / 2, top, ft, s);
            }
            const std::vector<HudPiece> p1{{"P1 ", kHudRed}, {n1[0] ? n1 : "-", kHudWhite}, {w1, kHudYellow}};
            const std::vector<HudPiece> p2{{w2, kHudYellow}, {std::string(n2[0] ? n2 : "-") + " ", kHudWhite}, {"P2", kHudBlue}};
            draw_pieces(px, w, h, gx(w, 65), top, p1, s);
            draw_pieces(px, w, h, gx(w, 572) - hud_width(p2, s), top, p2, s);
        }
        // Espectadores (9.9.2): cuantos miran, arriba al centro; quien acaba de entrar, unos segundos.
        if (!panels_active && settings.show_watchers && ns.started && !ns.prefix && (ns.spectators > 0 || ns.spectator_joined[0])) {
            std::vector<HudPiece> line;
            if (ns.spectator_joined[0]) line = {{std::string(ns.spectator_joined) + " IS WATCHING", kHudYellow}};
            else line = {{std::to_string(ns.spectators) + " WATCHING", kHudGrey}};
            draw_pieces(px, w, h, gx(w, 320) - hud_width(line, s) / 2, gy(h, 6), line, s);
        }
        std::string status, short_status;
        bool stats = false;
        net_status_text(ns, status, short_status, stats);
        // STATS DETAIL = FULL. En la pelea va abajo a la izquierda, entre el anillo de P1 y CREDIT(S), para
        // no tapar la barra de poder de P2; si ahi hay un nombre (contra la CPU) no se muestra. Fuera de la
        // pelea va encima de la linea de FPS y red.
        std::string detail;
        if (stats && settings.net_full_stats) {
            char d[96];
            std::snprintf(d, sizeof d, "JITTER %uMS  RB AVG %.1f MAX %u", ns.jitter, ns.rb_avg, ns.rb_max);
            detail = d;
        }
        const bool fight_hud = ns.fighting && ns.started && !ns.prefix && !ns.remote_gone;
        if (panels_active && stats) return;  // 9.9.3: FPS + STATS van en el panel lateral
        draw_info_line(px, w, h, status, short_status, stats, p2_low, info_raised, fight_hud ? std::string() : detail);
        if (fight_hud && !detail.empty() && !p1_low && !p2_low)
            draw_pieces(px, w, h, gx(w, 54), static_cast<int>(h) - static_cast<int>(10 * s), {{detail, kHudGrey}}, s);
    }

    // Reinicia el juego desde cero dentro de esta misma ventana (RestartRequested sube hasta main, que
    // abre una sesion nueva). Los ajustes se guardan antes; si no se puede reiniciar, la partida sigue.
    void restart_from_system() {
        // Fase 11: durante una repeticion primero hay que volver al juego (la memoria es la de la pelea).
        replay_back_to_list = -1;  // al reiniciar no se vuelve a la lista
        if (kofxi_replay_playing()) {
            kofxi_replay_stop();
            close_system();
            return;
        }
        settings = system.settings();
        settings_dirty = true;
        save_settings_if_dirty();
        if (!kofxi::restart_game(guest_frame))
            std::fprintf(stderr, "reset: no se pudo reiniciar el juego\n");
    }

    void exit_from_system() {
        settings = system.settings();
        settings_dirty = true;
        save_settings_if_dirty();
        throw StopRun{"exit from the system menu"};
    }

    void open_menu() {
        menu.open(window.bindings(), window.devices());
        bindings_dirty = false;
        rearm_escape = false;
        // While the screen is up, escape backs out of it rather than ending the run.
        window.set_escape_quits(false);
    }

    void close_menu() {
        menu.close();
        window.cancel_capture();
        rearm_escape = !system.is_open();
        if (!bindings_dirty)
            return;
        bindings_dirty = false;
        if (bindings_path.empty()) {
            std::printf("bindings changed for this run only: no file to save them in\n");
            return;
        }
        if (save_bindings())
            std::printf("bindings saved to %s\n", bindings_path.c_str());
        else
            std::fprintf(stderr, "cannot write the bindings to %s\n", bindings_path.c_str());
    }

    // Applied live, so a rebound control works the moment it is bound rather than after a restart.
    // The file waits until the screen closes: a dead zone nudged five times is one save, not five.
    void apply_bindings() {
        if (!menu.dirty())
            return;
        menu.mark_saved();
        bindings_dirty = true;
        window.set_bindings(menu.bindings());
    }

    // A missing file is the ordinary first run, not a fault: the defaults are the layout the
    // launcher always had, so nothing needs to exist for the keyboard to work.
    void load_bindings() {
        dream::render::Bindings b = dream::render::Bindings::defaults();
        std::string text;
#ifdef KOFXI_WINDOWS_UI
        if (std::filesystem::path(bindings_path).extension() == ".toml") {
            text = kofxi::desktop::profile_text(bindings_path, kofxi::desktop::ProfilePart::bindings);
        } else
#endif
        if (!bindings_path.empty()) {
            std::ifstream in(bindings_path, std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(in), {});
        }
        if (!text.empty()) {
            std::string warnings;
            b = dream::render::Bindings::from_text(text, &warnings);
            if (!warnings.empty())
                std::fprintf(stderr, "%s:\n%s", bindings_path.c_str(), warnings.c_str());
            std::printf("bindings: %s\n", bindings_path.c_str());
        }
        window.set_bindings(b);
    }

    bool save_bindings() const {
#ifdef KOFXI_WINDOWS_UI
        if (std::filesystem::path(bindings_path).extension() == ".toml")
            return kofxi::desktop::store_profile(bindings_path, kofxi::desktop::ProfilePart::bindings,
                                                 menu.bindings().to_text());
#endif
        std::ofstream out(bindings_path, std::ios::binary);
        if (!out)
            return false;
        const std::string text = menu.bindings().to_text();
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        return static_cast<bool>(out);
    }

    // Averaged over a window rather than taken frame to frame: an instantaneous figure on a
    // 60 Hz display flickers between two integers and is unreadable, which is the usual reason an
    // on-screen counter gets turned off again. Half a second is long enough to settle and short
    // enough to react to a stutter.
    void update_counter(std::uint64_t guest_cycles) {
        const auto now = std::chrono::steady_clock::now();
        const double guest_s = static_cast<double>(guest_cycles) / 200e6;
        if (fps_mark == std::chrono::steady_clock::time_point{}) {
            fps_mark = now;
            fps_frames_at_mark = presented;
            fps_guest_at_mark = guest_s;
            return;
        }
        const double elapsed = std::chrono::duration<double>(now - fps_mark).count();
        if (elapsed < 0.5)
            return;
        fps_shown = static_cast<double>(presented - fps_frames_at_mark) / elapsed;
        speed_shown = (guest_s - fps_guest_at_mark) / elapsed;
        fps_mark = now;
        fps_frames_at_mark = presented;
        fps_guest_at_mark = guest_s;
    }

    // Drawn into the frame the presenter is about to upload, so its size follows --scale and it
    // stays the same size relative to the picture however the window is resized.
    // Contador de FPS: abajo a la derecha (fase 9.4b; antes arriba a la izquierda tapaba CHALLENGER). En
    // red lo dibuja draw_net_hud en la misma linea que el ping.
    // Dano del combo bajo el HIT COMBO del que ataca (fase 10.3): "18 DMG" en blanco sobre un recuadro
    // oscuro, que se lee igual sobre escenarios claros. Unidades del juego (112 = un personaje), como
    // en Mad Gear. Centrado bajo el letrero HIT COMBO (medido en 640x480: P1 65, P2 575).
    // 0.9.15: bajo el letrero HIT COMBO de quien ataca, dos cajas chicas del mismo ancho que juntas miden lo mismo
    // que el letrero (medido en 640x480: x 9..121 para P1 y 519..631 para P2): a la izquierda el dano en blanco
    // ("32DMG") y a la derecha, en amarillo, el stun que hizo el combo ("45STUN"), el numero pegado a la palabra y
    // centrado en su caja. La letra es la mas grande con la que cabe "888STUN" en media caja, asi no cambia de
    // tamano a mitad de un combo.
    void draw_combo(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        const int left[2] = {static_cast<int>(9u * w / 640u), static_cast<int>(519u * w / 640u)};
        const int right[2] = {static_cast<int>(121u * w / 640u), static_cast<int>(631u * w / 640u)};
        auto text_w = [](const char* t, int s) { return static_cast<int>(dream::render::text_width(t, static_cast<unsigned>(s))); };
        // numero, 2*s y la palabra (el ultimo pixel de separacion de la palabra no cuenta)
        auto content_w = [&](const char* num, const char* word, int s) { return text_w(num, s) + text_w(word, s); };
        auto half_w = [&](int side, int s) { return (right[side] - left[side] - 2 * s) / 2; };
        int s = static_cast<int>(std::max(1u, h / 360u));
        while (s > 1 && content_w("888", "STUN", s) + 4 * s > half_w(0, s)) --s;
        const auto us = static_cast<unsigned>(s);
        auto box = [&](int x, int bw, int y, const char* num, const char* word, std::uint32_t ink) {
            dream::render::fill_rect(px, w, w, h, x, y - 2 * s, bw,
                                     static_cast<int>(dream::render::text_height(us)) + 3 * s, 0xB0000000u);
            const int tx = x + (bw - content_w(num, word, s)) / 2;
            dream::render::draw_text(px, w, w, h, tx, y, num, dream::render::TextStyle{ink, 0, us});
            dream::render::draw_text(px, w, w, h, tx + text_w(num, s) + s, y, word, dream::render::TextStyle{ink, 0, us});
        };
        for (unsigned side = 0; side < 2; ++side) {
            const int dmg = kofxi_combo_damage(side);
            if (dmg < 0) continue;
            const int stun = kofxi_combo_stun(side);
            char a[12], b[12];
            std::snprintf(a, sizeof a, "%d", dmg);
            std::snprintf(b, sizeof b, "%d", std::max(stun, 0));
            const int half = half_w(static_cast<int>(side), s);
            const int y = static_cast<int>(244u * h / 480u);
            box(left[side], half, y, a, "DMG", 0xFFFFFFFFu);
            if (stun >= 0) box(right[side] - half, half, y, b, "STUN", 0xFF40D6FFu);
        }
    }

    // Visor de cajas (TRAINING > HITBOXES): las cajas vienen en coordenadas del juego (640x480) desde
    // kofxi_hitbox_view; aqui se escalan al cuadro. Borde nitido y relleno suave. 0.9.15: los colores del visor de
    // odabugs, los que usan HIT BOX de International y Mad Gear y conoce la comunidad de KOF XI (igual que el port
    // PS2): ataque rojo, cuerpo azul, guardia por cercania amarillo oscuro, agarre magenta y empuje verde (solo
    // borde). Los proyectiles y ayudantes tambien, y una cruz en el origen de cada uno.
    static constexpr std::uint32_t box_rgba(unsigned r, unsigned g, unsigned b, unsigned a = 0xFF) {
        return (a << 24) | (b << 16) | (g << 8) | r;
    }
    void draw_hitboxes(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const FdBoxView& v) {
        using dream::render::fill_rect;
        const int t = static_cast<int>(std::max(1u, h / 480u));
        auto X = [&](int x) { return static_cast<int>(static_cast<long long>(x) * w / 640); };
        auto Y = [&](int y) { return static_cast<int>(static_cast<long long>(y) * h / 480); };
        auto frame = [&](int x0, int y0, int x1, int y1, std::uint32_t edge, std::uint32_t fill) {
            const int ax = X(x0), ay = Y(y0), bx = X(x1), by = Y(y1);
            if (bx <= ax || by <= ay) return;
            if (fill) fill_rect(px, w, w, h, ax, ay, bx - ax, by - ay, fill);
            fill_rect(px, w, w, h, ax, ay, bx - ax, t, edge);
            fill_rect(px, w, w, h, ax, by - t, bx - ax, t, edge);
            fill_rect(px, w, w, h, ax, ay, t, by - ay, edge);
            fill_rect(px, w, w, h, bx - t, ay, t, by - ay, edge);
        };
        auto draw = [&](const FdBox& b) {
            switch (b.kind) {
                case FdBoxKind::Push: frame(b.x0, b.y0, b.x1, b.y1, box_rgba(0x00, 0xC8, 0x00), 0); break;
                case FdBoxKind::Hurt: frame(b.x0, b.y0, b.x1, b.y1, box_rgba(0x44, 0x88, 0xFF), box_rgba(0x44, 0x88, 0xFF, 0x40)); break;
                case FdBoxKind::Guard: frame(b.x0, b.y0, b.x1, b.y1, box_rgba(0xCC, 0xAA, 0x00), box_rgba(0xCC, 0xAA, 0x00, 0x28)); break;
                case FdBoxKind::Throw: frame(b.x0, b.y0, b.x1, b.y1, box_rgba(0xFF, 0x00, 0xFF), box_rgba(0xFF, 0x00, 0xFF, 0x48)); break;
                case FdBoxKind::Attack: frame(b.x0, b.y0, b.x1, b.y1, box_rgba(0xFF, 0x44, 0x44), box_rgba(0xFF, 0x44, 0x44, 0x50)); break;
            }
        };
        // Primero empuje y cuerpo, encima guardia, agarre y ataque (lo importante queda arriba).
        static const FdBoxKind order[5] = {FdBoxKind::Push, FdBoxKind::Hurt, FdBoxKind::Guard, FdBoxKind::Throw,
                                           FdBoxKind::Attack};
        for (FdBoxKind k : order) {
            for (unsigned side = 0; side < 2; ++side)
                for (unsigned i = 0; i < v.count[side]; ++i)
                    if (v.box[side][i].kind == k) draw(v.box[side][i]);
            for (unsigned i = 0; i < v.more && i < kFdMoreBoxes; ++i)
                if (v.more_box[i].kind == k) draw(v.more_box[i]);
        }
        auto cross = [&](short gx, short gy) {
            const int cx = X(gx), cy = Y(gy), r = 5 * t;
            fill_rect(px, w, w, h, cx - r, cy - t / 2, 2 * r + 1, t, 0xFFFFFFFFu);
            fill_rect(px, w, w, h, cx - t / 2, cy - r, t, 2 * r + 1, 0xFFFFFFFFu);
        };
        for (unsigned side = 0; side < 2; ++side)
            if (v.pivot[side]) cross(v.pivot_x[side], v.pivot_y[side]);
        for (unsigned i = 0; i < v.more_pivots && i < kFdMorePivots; ++i) cross(v.more_px[i], v.more_py[i]);
    }

    // Medidor de cuadros (paso 3, despues de la 9.11): dos filas de casillas abajo del juego, una por
    // jugador, con el color de la fase de cada cuadro; el largo de cada tramo dentro de el y, arriba de P1 y
    // debajo de P2, el ultimo golpe de cada uno (arranque con el primer activo incluido, como en KOF).
    // Colores en RGBA con el rojo en el byte bajo, como el resto de la interfaz.
    static constexpr std::uint32_t meter_rgb(unsigned r, unsigned g, unsigned b) {
        return 0xFF000000u | (b << 16) | (g << 8) | r;
    }
    static std::uint32_t meter_colour(char c) {
        const bool frozen = c >= 'a' && c <= 'z';
        if (frozen) c = static_cast<char>(c - 'a' + 'A');
        std::uint32_t col;
        switch (c) {
            case 'N': col = meter_rgb(52, 52, 60); break;     // neutro
            case 'M': col = meter_rgb(96, 116, 146); break;   // salto, carrera, rodada
            case 'S': col = meter_rgb(36, 196, 156); break;   // arranque
            case 'A': col = meter_rgb(232, 56, 88); break;    // activo
            case 'R': col = meter_rgb(48, 108, 228); break;   // recuperacion
            case 'H': col = meter_rgb(244, 208, 40); break;   // golpeado
            case 'G': col = meter_rgb(228, 146, 36); break;   // bloqueando
            case 'O': col = meter_rgb(128, 98, 160); break;   // otra accion
            default: return 0;
        }
        if (frozen) col = 0xFF000000u | ((col >> 1) & 0x007F7F7Fu);  // en pausa: mas oscuro
        return col;
    }

    void draw_frame_meter(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const FdMeterView& v) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const int s = static_cast<int>(std::max(1u, h / 480u));
        const int th = static_cast<int>(dream::render::text_height(static_cast<unsigned>(s)));
        const int x0 = static_cast<int>(w * 4u / 100u), x1 = static_cast<int>(w * 96u / 100u);
        const int label_w = static_cast<int>(text_width("P1", static_cast<unsigned>(s))) + 3 * s;
        const int cw = std::max(2, (x1 - x0 - label_w) / static_cast<int>(kFdMeterCells));
        const int cells_x = x0 + label_w;
        const int row_h = 12 * s, gap = 3 * s;
        const int info_h = th + 4 * s;
        // Abajo: por debajo de los personajes, encima de las barras de poder. Arriba (9.13): bajo las de vida.
        const int top = static_cast<int>(h * (settings.meter_top ? 205u : 742u) / 1000u);
        const int box_h = info_h + row_h + gap + row_h + 4 * s + info_h;
        fill_rect(px, w, w, h, x0 - 2 * s, top - s, x1 - x0 + 4 * s, box_h + 2 * s, 0x8C000000u);  // 55%
        const int row_y[2] = {top + info_h, top + info_h + row_h + gap};
        for (unsigned side = 0; side < 2; ++side) {
            draw_text(px, w, w, h, x0, row_y[side] + (row_h - th) / 2 + s, side ? "P2" : "P1",
                      TextStyle{side ? 0xFFF0A040u : 0xFF4040F0u, 0, static_cast<unsigned>(s)});
            for (unsigned i = 0; i < v.count; ++i) {
                const std::uint32_t col = meter_colour(v.cell[side][i]);
                if (col) fill_rect(px, w, w, h, cells_x + static_cast<int>(i) * cw, row_y[side], cw - (cw > 3 ? 1 : 0), row_h, col);
            }
            // Largo de cada tramo, dentro del tramo si cabe (no en neutro).
            for (unsigned i = 0; i < v.count;) {
                unsigned j = i;
                const char c = v.cell[side][i];
                const char up = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
                while (j < v.count && v.cell[side][j] == c) ++j;
                const unsigned len = j - i;
                if (up == c && up != 'N' && up != '-' && len >= 2) {  // sin numero en neutro ni en pausa
                    const std::string t = std::to_string(len);
                    const int tw = static_cast<int>(text_width(t, static_cast<unsigned>(s))) - s;
                    const int span = static_cast<int>(len) * cw;
                    if (tw + 2 * s <= span)
                        draw_text(px, w, w, h, cells_x + static_cast<int>(i) * cw + (span - tw) / 2,
                                  row_y[side] + (row_h - th) / 2 + s, t, TextStyle{0xFF101010u, 0, static_cast<unsigned>(s)});
                }
                i = j;
            }
        }
        // Regla cada 10 cuadros, entre las dos filas.
        for (unsigned i = 10; i < kFdMeterCells; i += 10)
            fill_rect(px, w, w, h, cells_x + static_cast<int>(i) * cw - (cw > 3 ? 1 : 0), row_y[0] + row_h, s, gap, 0xFF808080u);
        // Ultimo golpe de cada lado.
        for (unsigned side = 0; side < 2; ++side) {
            if (!v.has_move[side]) continue;
            std::string t;
            if (v.startup[side]) {
                t = "STARTUP " + std::to_string(v.startup[side]) + "  ACTIVE " + std::to_string(v.active[side]) +
                    "  RECOVERY " + std::to_string(v.recovery[side]);
            } else {
                t = "NO HITBOX";
            }
            std::uint32_t adv_col = 0xFFFFFFFFu;
            std::string adv;
            if (v.result[side] != '-') {
                adv = v.result[side] == 'G' ? "ON BLOCK " : "ON HIT ";
                if (v.has_adv[side]) {
                    char b[8];
                    std::snprintf(b, sizeof b, "%+d", v.adv[side]);
                    adv += b;
                    adv_col = v.adv[side] > 0 ? meter_rgb(96, 224, 96) : v.adv[side] < 0 ? meter_rgb(240, 90, 90) : 0xFFFFFFFFu;
                } else {
                    adv += "--";
                }
            }
            const int y = side == 0 ? top + 2 * s : row_y[1] + row_h + 3 * s;
            draw_text(px, w, w, h, cells_x, y, t, TextStyle{0xFFE0E0E0u, 0, static_cast<unsigned>(s)});
            if (!adv.empty()) {
                const int aw = static_cast<int>(text_width(adv, static_cast<unsigned>(s))) - s;
                draw_text(px, w, w, h, x1 - aw, y, adv, TextStyle{adv_col, 0, static_cast<unsigned>(s)});
            }
        }
    }

    // Muneco de practica: "BLOCKED  GAP N F" sobre el lado del muneco cuando bloquea en medio de un combo, y
    // aviso si DUMMY apunta a un lado que maneja la CPU (la CPU no lee el control).
    void draw_dummy(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const DummyView& v, const std::string& note) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const unsigned s = std::max(1u, h / 240u);
        const int si = static_cast<int>(s);
        const int th = static_cast<int>(dream::render::text_height(s));
        for (unsigned side = 0; side < 2; ++side) {
            std::string t;
            std::uint32_t col = 0xFFFFFFFFu;
            if (v.gap[side]) {
                t = "BLOCKED  GAP " + std::to_string(v.gap_frames[side]) + "F";
                col = meter_rgb(240, 200, 80);
            } else if (v.cpu_side[side]) {
                t = std::string(side ? "P2" : "P1") + " IS CPU: DUMMY NEEDS A PLAYER";
                col = meter_rgb(200, 200, 200);
            } else {
                continue;
            }
            const unsigned ts = v.gap[side] ? s : std::max(1u, s / 2);
            const int tw = static_cast<int>(text_width(t, ts)) - static_cast<int>(ts);
            const int tth = static_cast<int>(dream::render::text_height(ts));
            const int cx = static_cast<int>(w * (side ? 75u : 25u) / 100u);
            const int x = std::clamp(cx - tw / 2, 2 * si, static_cast<int>(w) - tw - 2 * si);
            const int y = static_cast<int>(h * 22u / 100u);
            const int pad = 3 * si;
            fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, tth + 2 * pad, 0xB0000000u);
            draw_text(px, w, w, h, x, y, t, TextStyle{col, 0, ts});
            (void)th;
        }
        // Grabacion: cartel arriba al centro; cuenta 3, 2, 1, GO grande; resultado del reversal.
        const auto banner = [&](const std::string& t, std::uint32_t col, unsigned ts, int y) {
            const int tsi = static_cast<int>(ts);
            const int tw = static_cast<int>(text_width(t, ts)) - tsi;
            const int tth = static_cast<int>(dream::render::text_height(ts));
            const int x = static_cast<int>(w / 2) - tw / 2;
            const int pad = 3 * tsi;
            fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, tth + 2 * pad, 0xB0000000u);
            draw_text(px, w, w, h, x, y, t, TextStyle{col, 0, ts});
        };
        const std::string side = v.rec_side ? "P2" : "P1";
        if (v.rec == RecState::Armed) {
            banner("REC " + side + " READY - SELECT TO START", meter_rgb(240, 200, 80), s, static_cast<int>(h * 13u / 100u));
        } else if (v.rec == RecState::Countdown) {
            const unsigned secs = (v.countdown + 59u) / 60u;
            banner("REVERSAL " + side + " SLOT " + std::to_string(v.rec_slot + 1) + " - DO THE MOVE AFTER GO",
                   meter_rgb(240, 200, 80), s, static_cast<int>(h * 13u / 100u));
            banner(std::to_string(secs), meter_rgb(255, 255, 255), s * 4u, static_cast<int>(h * 30u / 100u));
        } else if (v.rec == RecState::Recording) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "%.1fS", v.rec_frames / 60.0);
            banner("REC " + side + " SLOT " + std::to_string(v.rec_slot + 1) + (v.rec_reversal ? " REV  " : "  ") + buf +
                       "  SELECT TO STOP",
                   meter_rgb(240, 70, 70), s, static_cast<int>(h * 13u / 100u));
            if (v.rec_reversal && v.since_go < 30u)
                banner("GO", meter_rgb(90, 220, 120), s * 4u, static_cast<int>(h * 30u / 100u));
        } else if (v.rec == RecState::Playing) {
            banner("PLAY SLOT " + std::to_string(v.rec_slot + 1), meter_rgb(90, 220, 120), s, static_cast<int>(h * 13u / 100u));
        }
        if (v.rev != RevResult::None) {
            const std::string f = "REVERSAL F" + std::to_string(v.rev_late);
            std::string t;
            bool good = true;
            switch (v.rev) {
                case RevResult::Ok: t = f + "  ACT " + std::to_string(v.rev_action); break;
                case RevResult::AirReset: t = f + "  AIR RESET"; break;
                case RevResult::HitGround: t = f + "  HIT ON GROUND"; good = false; break;
                default: t = "REVERSAL MISSED"; good = false; break;
            }
            banner(t, good ? meter_rgb(90, 220, 120) : meter_rgb(240, 70, 70), s, static_cast<int>(h * 20u / 100u));
        }
        if (!note.empty()) banner(note, meter_rgb(240, 200, 80), s, static_cast<int>(h * 13u / 100u));
    }

    // Doble toque para salir (9.9b): aviso en el centro mientras el primer Esc esta armado.
    // 9.13: las teclas F del port PS2 (F2 aspecto, F3 historial, F5/F8 punto, F6 medidor, F7 cajas, F10 pausa,
    // F12 un cuadro). Con un menu abierto no hacen nada (el menu tiene las mismas opciones).
    void training_keys() {
        using dream::render::vk::Control;
        if (menu.is_open() || system.is_open()) return;
        auto onoff = [](bool on) { return on ? std::string("ON") : std::string("OFF"); };
        KofxiNetStatus ns;
        const bool online = kofxi_net_status(ns);
        if (window.pressed(Control::PictureLook)) {
            // 0.9.15: SHARP -> SHARP+ -> SMOOTH -> CRT
            const int f = ((settings.crt ? 3 : settings.sharp_plus ? 1 : settings.smooth ? 2 : 0) + 1) % 4;
            settings.sharp_plus = f == 1;
            settings.smooth = f == 2;
            settings.crt = f == 3;
            presenter.sharp_plus = settings.sharp_plus;
            presenter.crt = settings.crt;
            presenter.set_smooth(settings.smooth || settings.sharp_plus || settings.crt);
            settings_dirty = true;
            show_note(std::string("PICTURE LOOK: ") + (f == 1 ? "SHARP+" : f == 2 ? "SMOOTH" : f == 3 ? "CRT" : "SHARP"));
        }
        if (window.pressed(Control::History)) {
            settings.input_history = !settings.input_history;
            settings_dirty = true;
            show_note("INPUT HISTORY: " + onoff(settings.input_history));
        }
        if (window.pressed(Control::FrameMeter)) {
            settings.frame_meter = !settings.frame_meter;
            settings_dirty = true;
            show_note("FRAME METER: " + onoff(settings.frame_meter) + (online ? " (NOT ONLINE)" : ""));
        }
        if (window.pressed(Control::Hitboxes)) {
            settings.hitboxes = !settings.hitboxes;
            settings_dirty = true;
            show_note("HITBOXES: " + onoff(settings.hitboxes) + (online ? " (NOT ONLINE)" : ""));
        }
        if (window.pressed(Control::PointSave) || window.pressed(Control::PointLoad)) {
            if (online) show_note("TRAINING POINT: NOT ONLINE");
            else if (window.pressed(Control::PointSave)) g_point_save_req = true;
            else g_point_load_req = true;
        }
        // F12 mantenida: un cuadro tras otro (despues de un tercio de segundo).
        static std::chrono::steady_clock::time_point step_held_at{};
        const bool step_now = window.pressed(Control::FrameStep);
        bool step_repeat = false;
        if (window.held(Control::FrameStep)) {
            const auto now = std::chrono::steady_clock::now();
            if (step_now) step_held_at = now;
            else if (now - step_held_at > std::chrono::milliseconds(330)) step_repeat = true;
        }
        if (window.pressed(Control::Pause)) toggle_pause();
        if (step_now || step_repeat) frame_step();
    }

    void toggle_pause() {
        KofxiNetStatus ns;
        if (kofxi_net_status(ns)) { show_note("PAUSE: NOT ONLINE"); return; }
        if (kofxi_replay_playing() && !kofxi_replay_in_takeover()) {  // la repeticion tiene su propia pausa
            kofxi_replay_toggle_pause();
            return;
        }
        g_train_paused = !g_train_paused;
        g_train_steps = 0;
        std::printf("training: %s (F10)\n", g_train_paused ? "pausa" : "sigue");
        if (g_train_paused) show_note("PAUSED: F10 GOES ON, F12 ONE FRAME", 0x40000000);
        else show_note("GOING ON", 1000);
    }

    void frame_step() {
        KofxiNetStatus ns;
        if (kofxi_net_status(ns)) { show_note("ONE FRAME ON: NOT ONLINE"); return; }
        if (kofxi_replay_playing() && !kofxi_replay_in_takeover()) {
            kofxi_replay_step();
            return;
        }
        if (!g_train_paused) { toggle_pause(); return; }
        if (g_train_steps < 2) ++g_train_steps;  // una tecla mantenida no se adelanta a la imagen
    }

    void draw_note(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const std::string& t) {
        unsigned s = std::max(1u, h / 240u);
        // 0.9.26.1: un aviso largo baja de tamano hasta caber en la pantalla del juego.
        while (s > 1 && static_cast<int>(dream::render::text_width(t, s)) + static_cast<int>(10 * s) > static_cast<int>(w)) --s;
        const int tw = static_cast<int>(dream::render::text_width(t, s)) - static_cast<int>(s);
        const int th = static_cast<int>(dream::render::text_height(s));
        const int x = static_cast<int>(w / 2) - tw / 2, y = static_cast<int>(h / 20);
        const int pad = 4 * static_cast<int>(s);
        dream::render::fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, th + 2 * pad, 0xD0000000u);
        dream::render::fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, static_cast<int>(s), dream::render::kUiOrange);
        dream::render::draw_text(px, w, w, h, x, y, t, dream::render::TextStyle{0xFFFFFFFFu, 0, s});
    }

    void draw_quit_prompt(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        const unsigned s = std::max(1u, h / 240u);
        const std::string t = "PRESS ESC AGAIN TO EXIT";
        const int tw = static_cast<int>(dream::render::text_width(t, s)) - static_cast<int>(s);
        const int th = static_cast<int>(dream::render::text_height(s));
        const int x = static_cast<int>(w / 2) - tw / 2, y = static_cast<int>(h / 2) - th / 2;
        const int pad = 4 * static_cast<int>(s);
        dream::render::fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, th + 2 * pad, 0xD0000000u);
        dream::render::fill_rect(px, w, w, h, x - pad, y - pad, tw + 2 * pad, static_cast<int>(s), dream::render::kUiOrange);
        dream::render::draw_text(px, w, w, h, x, y, t, dream::render::TextStyle{0xFFFFFFFFu, 0, s});
    }

    // Repeticion (fase 11): cartel arriba, ayuda abajo y los botones de cada lado a los costados.
    // Direccion como en un teclado numerico (5 = neutro, 6 = derecha). Es la del control, no "adelante".
    static int history_dir(std::uint16_t held) {
        using namespace dream::maple;
        int d = 5;
        if (held & kUp) d = 8;
        if (held & kDown) d = 2;
        if (held & kLeft) d = d == 8 ? 7 : d == 2 ? 1 : 4;
        if (held & kRight) d = d == 8 ? 9 : d == 2 ? 3 : 6;
        return d;
    }

    // Una fila del historial (9.9.3): numero, flecha, casillas A-E y START / COIN, y a la derecha los cuadros
    // que duro. Las casillas se reparten el ancho `inner` (history_row_layout); alto 9 escalas. Las casillas
    // sin presionar quedan apagadas para ubicar cada boton. (x, y) es la esquina de la fila (y = tope del texto).
    static void draw_history_row(std::uint32_t* px, unsigned pitch, unsigned fw, unsigned fh, int x, int y, unsigned s,
                                 std::uint16_t held, std::uint32_t frames, int inner) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_width;
        using dream::render::TextStyle;
        using namespace dream::maple;
        static const char* const kUpArrow[7] = {"...#...", "..###..", ".#####.", "...#...", "...#...", "...#...", "...#..."};
        static const char* const kDiagArrow[7] = {".#####.", "...####", "....###", "...#.##", "..#...#", ".#.....", "#......"};
        static const char* const kDot[7] = {".......", ".......", "..###..", "..###..", "..###..", ".......", "......."};
        const int si = static_cast<int>(s);
        const dream::render::HistoryRowLayout lay = dream::render::history_row_layout(inner, si);
        const int d = history_dir(held);
        const std::uint32_t ink = d == 5 ? 0xFF847A6Eu : 0xFFFFFFFFu, dim = 0xFF342A26u, dark = 0xFF0A0A0Au;
        draw_text(px, pitch, fw, fh, x, y, std::string(1, static_cast<char>('0' + d)), TextStyle{ink, 0, s});
        // Flecha: 7x7 celdas. Arriba, abajo, izquierda y derecha salen de la misma figura girada; las diagonales
        // de la esquina, volteada.
        auto cell = [&](int dir, int r, int c) -> bool {
            switch (dir) {
                case 8: return kUpArrow[r][c] == '#';
                case 2: return kUpArrow[6 - r][c] == '#';
                case 6: return kUpArrow[6 - c][r] == '#';
                case 4: return kUpArrow[c][r] == '#';
                case 9: return kDiagArrow[r][c] == '#';
                case 7: return kDiagArrow[r][6 - c] == '#';
                case 3: return kDiagArrow[6 - r][c] == '#';
                case 1: return kDiagArrow[6 - r][6 - c] == '#';
                default: return kDot[r][c] == '#';
            }
        };
        const int ax = x + lay.arrow_x;
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 7;) {
                if (!cell(d, r, c)) { ++c; continue; }
                int run = 1;
                while (c + run < 7 && cell(d, r, c + run)) ++run;
                fill_rect(px, pitch, fw, fh, ax + c * si, y + r * si, run * si, si, ink);
                c += run;
            }
        struct Slot { std::uint16_t bit; const char* label; std::uint32_t colour; bool meta; };
        static const Slot kSlots[7] = {{kA, "A", 0xFF4646EBu, false}, {kX, "B", 0xFF3CC8F0u, false},
                                       {kB, "C", 0xFF6EC850u, false}, {kY, "D", 0xFFF09650u, false},
                                       {kC, "E", 0xFFE66EB4u, false}, {kStart, "ST", 0xFFEBEBEBu, true},
                                       {kD, "CO", 0xFF288CFFu, true}};
        int cx = x + lay.slots_x;
        for (const Slot& slot : kSlots) {
            const int sw = slot.meta ? lay.meta_w : lay.button_w;
            const bool on = (held & slot.bit) != 0;
            fill_rect(px, pitch, fw, fh, cx, y - si, sw, lay.box_h, on ? slot.colour : dim);
            if (on) {  // letra centrada en la casilla, con margen
                const unsigned ls = static_cast<unsigned>(lay.label_s);
                const int tw = static_cast<int>(text_width(slot.label, ls)) - lay.label_s;
                const int ty = y - si + (lay.box_h - 7 * lay.label_s + 1) / 2;
                draw_text(px, pitch, fw, fh, cx + (sw - tw + 1) / 2, ty, slot.label, TextStyle{dark, 0, ls});
            }
            cx += sw + lay.gap;
        }
        const std::string count = std::to_string(std::min(frames, 999u));
        const int cw = static_cast<int>(text_width(count, s)) - si;
        draw_text(px, pitch, fw, fh, x + inner - cw, y, count, TextStyle{0xFFA0A0A0u, 0, s});
    }

    // Historial sobre el juego, solo al ver una repeticion sin franjas a los lados (la pelea propia sin
    // franjas no lo muestra: no se tapa el juego ni se sube la capa entera en cada boton).
    static void draw_history_game(std::uint32_t* px, std::uint32_t w, std::uint32_t h,
                                  const std::vector<std::pair<std::uint16_t, std::uint32_t>> history[2],
                                  const bool* hide_side = nullptr) {
        const unsigned s1 = std::max(1u, h / 480u);
        const int si = static_cast<int>(s1);
        const int lh1 = static_cast<int>(dream::render::text_height(s1)) + 2 * si;
        const int col_w = 115 * si + 2 * si;
        for (unsigned side = 0; side < 2; ++side) {
            if (hide_side && hide_side[side]) continue;
            int y = static_cast<int>(272u * h / 480u);  // debajo del "DMG" del combo (y 244 en 640x480)
            const int cxs = static_cast<int>((side == 0 ? 65u : 575u) * w / 640u);  // centro de HIT COMBO
            const int x0 = std::clamp(cxs - col_w / 2, 2 * si, static_cast<int>(w) - 2 * si - col_w);
            for (const auto& [held, n] : history[side]) {
                if (y + lh1 > static_cast<int>(h) - 12 * si) break;
                dream::render::fill_rect(px, w, w, h, x0, y - si, col_w, lh1, 0x90000000u);
                draw_history_row(px, w, w, h, x0 + si, y, s1, held, n, col_w - 2 * si);
                y += lh1;
            }
        }
    }

    // 0.9.16: con el medidor de cuadros arriba (y 98..153 de 480) el cartel REPLAY y sus lineas bajan 64 de 480.
    bool replay_meter_top = false;
    void draw_replay(std::uint32_t* px, std::uint32_t w, std::uint32_t h, const KofxiReplayStatus& st, bool show_msg) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_width;
        using dream::render::TextStyle;
        const unsigned s2 = std::max(1u, h / 240u), s1 = std::max(1u, h / 480u);
        const int lh1 = static_cast<int>(dream::render::text_height(s1)) + 2 * static_cast<int>(s1);
        auto boxed = [&](int cx, int y, const std::string& t, unsigned s, std::uint32_t ink) {
            const int tw = static_cast<int>(text_width(t, s)) - static_cast<int>(s);
            const int x = cx - tw / 2;
            fill_rect(px, w, w, h, x - 3 * static_cast<int>(s), y - 2 * static_cast<int>(s), tw + 6 * static_cast<int>(s),
                      static_cast<int>(dream::render::text_height(s)) + 4 * static_cast<int>(s), 0xB0000000u);
            draw_text(px, w, w, h, x, y, t, TextStyle{ink, 0, s});
        };
        const int cx = static_cast<int>(w / 2);
        const unsigned ty = replay_meter_top ? 64u : 0u;
        const bool live = st.kind == "LIVE";  // espectador (9.9.2)
        if (st.playing && live) {
            // Una sola linea chica arriba, en la franja negra: no tapa el juego (prueba 1 de espectadores).
            const KofxiSpectStatus ws = kofxi_spect_watch_status();
            const std::uint32_t buffered = st.frames > st.frame ? st.frames - st.frame : 0u;
            char b[96];
            if (ws.phase == 4)
                std::snprintf(b, sizeof b, "MATCH OVER, %u:%02u LEFT", buffered / 3600u, (buffered / 60u) % 60u);
            else if (st.speed > 1)
                std::snprintf(b, sizeof b, "CATCHING UP X%u", st.speed);
            else if (buffered == 0)
                std::snprintf(b, sizeof b, "WAITING FOR THE HOST");
            else
                std::snprintf(b, sizeof b, "%.1f S BEHIND", ws.behind_frames / 60.0);
            // Los nombres solo los primeros 5 s: la linea larga tapaba los CHALLENGER de arriba.
            std::string line = st.frame < 300 ? "LIVE  " + st.p1 + " VS " + st.p2 + "   " + b : "LIVE  " + std::string(b);
            if (st.desync) line += "   OUT OF SYNC";
            else if (st.frame < 300) line += "   ESC STOPS";
            // Con REPLAY / LIVE INFO apagado solo queda lo que explica una imagen quieta o rara.
            if (!settings.replay_info) {
                line.clear();
                if (ws.phase != 4 && buffered == 0) line = b;
                if (st.desync) line += line.empty() ? "OUT OF SYNC" : "   OUT OF SYNC";
            }
            if (!line.empty())
                boxed(cx, static_cast<int>(3u * h / 480u), line, s1, st.desync ? 0xFF3090FFu : 0xFFFFFFFFu);
        } else if (st.playing) {
            const bool info = settings.replay_info;
            if (info) boxed(cx, static_cast<int>((98u + ty) * h / 480u), "REPLAY  " + st.p1 + " VS " + st.p2, s2, 0xFFFFFFFFu);
            auto mmss = [](std::uint32_t frames) {
                char b[16];
                std::snprintf(b, sizeof b, "%u:%02u", frames / 3600u, (frames / 60u) % 60u);
                return std::string(b);
            };
            if (st.takeover) {
                static const char* const kOther[] = {"REPLAY", "DUMMY", "2ND PAD"};
                boxed(cx, static_cast<int>(124u * h / 480u),
                      "TAKE OVER P" + std::to_string(st.takeover_side + 1) + "   OTHER: " + kOther[std::min(st.takeover_other, 2u)],
                      s1, 0xFF50DCFFu);
                boxed(cx, static_cast<int>(416u * h / 480u), "TRAINING POINT: TAP RETRY   HOLD BACK TO REPLAY   F1 MENU",
                      s1, 0xFFFFFFFFu);
                goto replay_tail;
            }
            {
            std::string line = mmss(st.frame) + " / " + mmss(st.frames);
            if (st.paused) line += "   PAUSED";
            else if (st.seeking) line += "   SEEKING...";
            else if (st.skipping) line += "   >> NEXT KO";
            else if (st.speed > 1) line += "   X" + std::to_string(st.speed);
            if (info) boxed(cx, static_cast<int>((124u + ty) * h / 480u), line, s1, 0xFFFFFFFFu);
            if (st.verify_total) {
                std::string v = "CHECKING " + std::to_string(st.verify_index) + "/" + std::to_string(st.verify_total);
                if (st.verify_bad) v += "   " + std::to_string(st.verify_bad) + " WITH PROBLEMS";
                boxed(cx, static_cast<int>((156u + ty) * h / 480u), v + "   ESC STOPS", s1, st.verify_bad ? 0xFF3090FFu : 0xFFFFFFFFu);
            }
            if (st.desync)
                boxed(cx, static_cast<int>((140u + ty) * h / 480u), "OUT OF SYNC FROM " + mmss(st.desync_frame), s1, 0xFF3090FFu);
            if (info && !st.verify_total && (st.paused || st.frame < 240))
                boxed(cx, static_cast<int>(416u * h / 480u),
                      st.paused ? "LEFT/RIGHT ONE FRAME   Q/LT RESTART   TRAINING POINT: TAKE OVER   ENTER PLAY   ESC EXIT"
                                : "LEFT/RIGHT 5 S   ENTER PAUSE   UP/DOWN SPEED   W/RT NEXT KO   Q/LT RESTART   ESC EXIT",
                      s1, 0xFFFFFFFFu);
            }
        replay_tail:;
        }
        if (st.playing && settings.input_history && !panels_active)  // tambien en vivo (con paneles va al lado)
            draw_history_game(px, w, h, st.history);
        if (show_msg && !replay_msg.empty())
            boxed(cx, static_cast<int>(210u * h / 480u), replay_msg, s2, 0xFF3090FFu);
    }

#ifdef KOFXI_WINDOWS_UI
    // ---- Paneles laterales (9.9.3) -------------------------------------------------------------------
    struct PanelData {
        unsigned side = 0;
        bool show_tag = true;
        bool any = true;  // 9.13: el panel tiene algo (con o sin P1 / P2)
        std::string tag, name;
        std::uint32_t name_ink = kHudWhite;
        bool show_wins = false;
        unsigned wins = 0;
        unsigned ft = 0, streak = 0;  // 0.9.20: set (FT3/5/10) y racha de victorias
        bool show_team = false;
        std::string team[3];
        int leader = -1;  // miembro lider: insignia L y nombre en verde (como su barra en el juego)
        bool team_ko[3] = {false, false, false};  // 9.13: derrotados
        int on_screen = -1;  // 9.13: el que esta en pantalla (-1 no se sabe)
        bool team_pending = false;  // 0.9.17: TEAM sin personajes todavia (solo el titulo)
        bool cpu = false;  // 0.9.27.1 (memo): en la ultima pelea este lado lo jugaba la CPU
        std::vector<std::pair<std::uint16_t, std::uint32_t>> history;
        std::vector<HudPiece> foot;  // lineas al pie, de abajo hacia arriba no: en el orden en que se leen
    };

    // Parte un texto en lineas de a lo mas `cpl` caracteres, cortando en el ultimo espacio si hay uno.
    static std::vector<std::string> wrap_text(const std::string& text, std::size_t cpl, std::size_t max_lines) {
        std::vector<std::string> out;
        std::string rest = text;
        while (!rest.empty() && out.size() < max_lines) {
            if (rest.size() <= cpl) { out.push_back(rest); break; }
            std::size_t cut = rest.rfind(' ', cpl);
            if (cut == std::string::npos || cut == 0) cut = cpl;
            out.push_back(rest.substr(0, cut));
            rest.erase(0, cut);
            while (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
        }
        return out;
    }

    // Dibuja un panel en una capa de pw x ph (coordenadas = pixeles de la capa). Con px == nullptr de
    // verdad no toca nada: solo sirve para la huella (ver begin_layer).
    static void draw_panel(std::uint32_t* px, unsigned pw, unsigned ph, const PanelData& d) {
        using dream::render::draw_text;
        using dream::render::fill_rect;
        using dream::render::text_height;
        using dream::render::text_width;
        using dream::render::TextStyle;
        // 9.9.3: la escala mas grande con la que cabe la fila del historial (160 px -> 1, 320 -> 3, 4K -> 4).
        const unsigned s = static_cast<unsigned>(dream::render::panel_text_scale(static_cast<int>(pw)));
        const int si = static_cast<int>(s), m = 2 * si;
        const int inner = static_cast<int>(pw) - 2 * m;
        const std::size_t cpl = static_cast<std::size_t>(std::max(6, inner / (6 * si)));
        const int lh = static_cast<int>(text_height(s)) + 2 * si;
        const std::uint32_t kBack = 0x600A0A12u;  // negro azulado translucido: deja ver el arte
        const std::uint32_t kLine = 0xFF6E6450u;
        auto text = [&](int x, int y, const std::string& t, std::uint32_t ink, unsigned sc, bool mixed = false) {
            draw_text(px, pw, pw, ph, x, y, t, TextStyle{ink, 0, sc, mixed});
        };
        auto rule = [&](int y) { fill_rect(px, pw, pw, ph, m, y, inner, si, kLine); };
        fill_rect(px, pw, pw, ph, 0, 0, static_cast<int>(pw), static_cast<int>(ph), kBack);
        int y = 2 * m;
        if (d.show_tag) {
            text(m, y, d.tag, d.side == 0 ? kHudRed : kHudBlue, 2 * s);
            y += static_cast<int>(text_height(2 * s)) + m;
        }
        if (!d.name.empty()) {
            for (const auto& line : wrap_text(d.name, cpl, 2)) {
                text(m, y, line, d.name_ink, s);
                y += lh;
            }
            y += si;
        }
        if (d.show_wins) {
            const std::string label = d.ft ? "FT" + std::to_string(d.ft) : std::string("WINS");
            text(m, y + si, label, kHudGrey, s);
            text(m + static_cast<int>(text_width(label + " ", s)) + si, y - si, std::to_string(d.wins), kHudYellow, 2 * s);
            y += static_cast<int>(text_height(2 * s)) + m;
            // 0.9.20: la racha, desde 2 seguidas; la linea queda reservada para que el panel no salte.
            if (d.streak >= 2) text(m, y, "STREAK " + std::to_string(d.streak), kHudYellow, s);
            y += lh;
        }
        if (d.show_team) {
            rule(y);
            y += m;
            text(m, y, "TEAM", kHudGrey, s);
            y += lh;
            // Columnas de la insignia y de la marca (0.9.17, como el port PS2): los tres nombres empiezan a la misma
            // altura, haya lider o no, y el que esta en pantalla lleva un > dorado delante.
            const int bw = 7 * si, bh = 9 * si, mx = m + bw + 2 * si, nx = mx + 6 * si;
            const std::size_t ncpl = cpl > 4 ? cpl - 3 : cpl;
            const std::uint32_t kMarker = 0xFF6EC8F0u;  // dorado (240, 200, 110), el de las flechas del port PS2
            // 0.9.17: sin equipo todavia, las tres filas quedan reservadas con --- en gris oscuro (INPUTS no se mueve).
            if (d.team_pending)
                for (int i = 0; i < 3; ++i) {
                    text(nx, y, "---", 0xFF645A5Au, s);
                    y += lh;
                }
            for (int i = 0; i < 3 && !d.team_pending; ++i) {
                const std::string& member = d.team[i];
                const bool leader = i == d.leader && !member.empty();
                if (leader) {  // insignia L en verde (el color de la barra del lider) y el nombre en verde
                    fill_rect(px, pw, pw, ph, m, y - si, bw, bh, kHudLeader);
                    text(m + si, y, "L", 0xFF0A0A0Au, s);
                }
                // 9.13 (como el port PS2): derrotado en rojo oscuro, lider en verde, el que esta en pantalla en blanco
                // y los que esperan en gris. Sin saber quien esta en pantalla, todos en blanco como antes.
                const std::uint32_t ink = d.team_ko[i] ? kHudKo
                                        : leader ? kHudLeader
                                        : d.on_screen < 0 || d.on_screen == i ? kHudWhite : kHudGrey;
                if (i == d.on_screen && !d.team_ko[i]) text(mx, y, ">", kMarker, s);
                // 0.9.17: nombres en mayusculas y minusculas, como en el port PS2.
                text(nx, y, member.empty() ? "-" : member.substr(0, ncpl), ink, s, true);
                y += lh;
            }
            y += si;
        }
        // Pie: de abajo hacia arriba, para que la ultima linea quede pegada al borde.
        int foot_top = static_cast<int>(ph) - m;
        if (!d.foot.empty()) {
            foot_top -= static_cast<int>(d.foot.size()) * lh;
            int fy = foot_top;
            for (const auto& piece : d.foot) {
                text(m, fy, piece.text.substr(0, cpl), piece.fg, s);
                fy += lh;
            }
            foot_top -= m;
        }
        if (!d.history.empty()) {
            rule(y);
            y += m;
            // 0.9.17: titulo como el de TEAM (en el port de SF EX2 Plus, INPUTS).
            text(m, y, "INPUTS", kHudGrey, s);
            y += lh;
            const int row_h = 10 * si;
            for (const auto& [held, n] : d.history) {
                if (y + row_h > foot_top) break;
                draw_history_row(px, pw, pw, ph, m, y, s, held, n, inner);
                y += row_h;
            }
        }
    }

    // Reune lo que va en cada panel segun lo que se esta jugando, y sube a la GPU solo lo que cambio.
    PanelData panel_memo[2];  // 0.9.17: nombre y equipo de la ultima pelea (ver update_panels)
    void update_panels(VkCommandBuffer cmd) {
        panel_visible[0] = panel_visible[1] = false;
        if (!panels_active || !memory_) return;
        const int pw = layout.panel_w, ph = static_cast<int>(window.extent().height);
        if (pw <= 0 || ph <= 0) return;
        KofxiNetStatus ns;
        const bool net = kofxi_net_status(ns);
        const KofxiReplayStatus rs = kofxi_replay_status();
        const KofxiFightView fv = kofxi_fight_view(memory_->ram());
        const bool fight_known = fv.in_fight && !ns.prefix;
        const KofxiLiveInput li = kofxi_live_input();
        const unsigned players = settings.players_state();  // 0 apagado, 1 nombre, 2 nombre + marcador
        const bool net_names = net && players > 0 && ns.started && !ns.prefix && !ns.remote_gone;
        // Pelea propia sin red (9.9.3) o partida en red (despues de la 9.11: cuadros ya confirmados).
        const bool live_hist = !rs.playing && li.active;

        PanelData data[2];
        for (unsigned side = 0; side < 2; ++side) {
            PanelData& d = data[side];
            d.side = side;
            d.tag = side == 0 ? "P1" : "P2";
            // Seccion PLAYERS: nombre (y marcador), o CPU si la juega la CPU.
            if (net_names) {
                const char* n = (ns.player == 1) == (side == 0) ? ns.name : ns.peer_name;
                d.name = n[0] ? n : "-";
                d.show_wins = players == 2;
                d.wins = ns.score[side];
                d.ft = ns.ft;
                d.streak = ns.streak[side];
            } else if (players > 0 && rs.playing && !rs.kind.empty()) {
                const std::string& n = side == 0 ? rs.p1 : rs.p2;
                if (!n.empty() && n != d.tag) d.name = n;
            }
            if (players > 0 && d.name.empty() && fight_known && fv.cpu[side]) {
                d.name = "CPU";
                d.name_ink = kHudGrey;
            } else if (players > 0 && d.name.empty() && fight_known && !net && !rs.playing) {
                // 9.9.3: pelea sin red. El NAME de NETPLAY es de quien usa este PC: contra la CPU va al lado
                // que juega la persona; entre dos personas, P1 lleva NAME y P2 el P2 NAME. Sin nombre, PLAYER 1/2.
                const bool vs_cpu = fv.cpu[side ^ 1u];
                std::string n = kofxi_net_clean_name(vs_cpu || side == 0 ? settings.net_name : settings.p2_name);
                if (n.empty()) {
                    n = side == 0 ? "PLAYER 1" : "PLAYER 2";
                    d.name_ink = kHudGrey;
                }
                d.name = n;
            }
            // Seccion TEAM.
            if (settings.team_names && fight_known) {
                d.show_team = true;
                for (unsigned i = 0; i < 3; ++i) {
                    d.team[i] = fv.team[side][i];
                    d.team_ko[i] = fv.ko[side][i];
                }
                d.leader = fv.leader[side];
                d.on_screen = fv.on_screen[side];
            }
            // 0.9.17: fuera de la pelea (seleccion de personajes, pantalla del ganador, NEXT STAGE) el nombre y el
            // equipo de la ultima pelea siguen a la vista en los dos paneles, hasta que empieza la siguiente.
            PanelData& memo = panel_memo[side];
            // 0.9.27.1: fuera de la pelea el equipo de la CPU no se guarda: no lo eligio nadie, y cuando la persona
            // pierde (continue, GAME OVER, vuelta al titulo) quedaba a la vista. Vuelve a "---"; el nombre CPU sigue.
            if (fight_known) memo.cpu = fv.cpu[side];
            if (!fight_known && memo.cpu && !net && !rs.playing) memo.show_team = false;
            if (!d.name.empty()) {
                memo.name = d.name;
                memo.name_ink = d.name_ink;
            } else if (players > 0) {
                d.name = memo.name;
                d.name_ink = memo.name_ink;
                if (d.name.empty() && !net) {  // antes de la primera pelea: NAME (P1) y P2 NAME, o PLAYER 1/2 en gris
                    d.name = kofxi_net_clean_name(side == 0 ? settings.net_name : settings.p2_name);
                    if (d.name.empty()) {
                        d.name = side == 0 ? "PLAYER 1" : "PLAYER 2";
                        d.name_ink = kHudGrey;
                    }
                }
            }
            if (d.show_team) {
                memo.show_team = true;
                for (unsigned i = 0; i < 3; ++i) {
                    memo.team[i] = d.team[i];
                    memo.team_ko[i] = d.team_ko[i];
                }
                memo.leader = d.leader;
                memo.on_screen = d.on_screen;
            } else if (settings.team_names && memo.show_team && !fight_known && memo.team_ko[0] && memo.team_ko[1] &&
                       memo.team_ko[2]) {
                // 0.9.25.1: el lado que perdio (sus tres derrotados) vuelve a elegir: su equipo se borra hasta la pelea
                // siguiente; el ganador conserva el suyo, como en arcade.
                d.show_team = true;
                d.team_pending = true;
            } else if (settings.team_names && memo.show_team && !fight_known) {
                d.show_team = true;
                for (unsigned i = 0; i < 3; ++i) {
                    d.team[i] = memo.team[i];
                    d.team_ko[i] = memo.team_ko[i];
                }
                d.leader = memo.leader;
                d.on_screen = memo.on_screen;
            } else if (settings.team_names && !fight_known) {
                // 0.9.17: antes de la primera pelea el titulo TEAM ya esta, sin personajes (aun no se eligen).
                d.show_team = true;
                d.team_pending = true;
            }
            // Seccion INPUT HISTORY: repeticion o partida en vivo, o la pelea propia sin red. 0.9.17: tambien el
            // lado de la CPU (lo que hace ese mando, en reposo si nadie lo usa), para que los dos paneles se vean igual.
            bool history_on = false;
            if (settings.input_history) {
                if (rs.playing) {
                    d.history = rs.history[side];
                    history_on = true;
                } else if (live_hist) {
                    d.history = li.history[side];
                    history_on = true;
                }
                if (d.history.size() > 40) d.history.resize(40);
            }
            // La etiqueta P1 / P2 solo aparece si queda alguna seccion encendida en ese panel.
            // 9.13: VIDEO > P1 / P2 LABELS (como en el port PS2) los quita.
            d.any = !d.name.empty() || d.show_team || history_on;
            d.show_tag = settings.overlay_labels && d.any;
        }
        // Pie izquierdo: FPS y datos de red (F10). Pie derecho: quien mira.
        if (show_fps) {
            char b[32];
            std::snprintf(b, sizeof b, "%.0f FPS %.2fX", fps_shown, speed_shown);
            data[0].foot.push_back({b, kHudGrey});
            if (const std::string lag = lag_text(); !lag.empty()) data[0].foot.push_back({lag.substr(2), lag_ink()});
        }
        if (net) {
            std::string status, short_status;
            bool stats = false;
            net_status_text(ns, status, short_status, stats);
            if (stats) {
                data[0].foot.push_back({status, kHudGrey});
                if (settings.net_full_stats) {
                    char b[48];
                    std::snprintf(b, sizeof b, "JITTER %uMS", ns.jitter);
                    data[0].foot.push_back({b, kHudGrey});
                    std::snprintf(b, sizeof b, "RB AVG %.1f MAX %u", ns.rb_avg, ns.rb_max);
                    data[0].foot.push_back({b, kHudGrey});
                }
            }
            if (settings.show_watchers && ns.started && !ns.prefix) {
                if (ns.spectator_joined[0]) {
                    data[1].foot.push_back({std::string(ns.spectator_joined) + " IS", kHudYellow});
                    data[1].foot.push_back({"WATCHING", kHudYellow});
                } else if (ns.spectators > 0) {
                    data[1].foot.push_back({std::to_string(ns.spectators) + " WATCHING", kHudGrey});
                }
            }
        }
        if (panel_buf.size() < static_cast<std::size_t>(pw) * ph) panel_buf.resize(static_cast<std::size_t>(pw) * ph);
        for (unsigned i = 0; i < 2; ++i) {
            // Sin secciones ni pie, el panel no se dibuja: queda solo el arte.
            if (!data[i].any && data[i].foot.empty()) continue;
            std::uint32_t unused = 0;
            dream::render::begin_layer(nullptr, pw, ph, pw, ph);
            draw_panel(&unused, pw, ph, data[i]);
            const std::uint64_t hash = dream::render::end_layer();
            const bool resized = panel_up_w[i] != static_cast<unsigned>(pw) || panel_up_h[i] != static_cast<unsigned>(ph);
            if (hash != panel_hash[i] || !panel_uploaded[i] || resized) {
                // Cambiar el tamano rehace la imagen de la capa: antes se espera a que la GPU suelte la anterior.
                if (resized && panel_uploaded[i] && window.context().device()) vkDeviceWaitIdle(window.context().device());
                std::fill(panel_buf.begin(), panel_buf.begin() + static_cast<std::size_t>(pw) * ph, 0u);
                dream::render::begin_layer(panel_buf.data(), pw, ph, pw, ph);
                draw_panel(panel_buf.data(), pw, ph, data[i]);
                dream::render::end_layer();
                panel_uploaded[i] = panel_layer[i].upload(cmd, panel_buf.data(), pw, ph);
                panel_hash[i] = hash;
                panel_up_w[i] = static_cast<unsigned>(pw);
                panel_up_h[i] = static_cast<unsigned>(ph);
            }
            panel_visible[i] = panel_uploaded[i];
        }
    }
#endif

    // 0.9.23: lectura de input lag junto a los FPS: lo que tarda en llegar a la pantalla lo que se leyo del control
    // (este PC; no incluye los cuadros propios del juego ni el monitor). RA1: el run-ahead esta quitando un cuadro.
    // 0.9.27.1: LATENCY (antes LAG, que sonaba a problema) y en color segun el valor: verde hasta 10 ms (excelente),
    // amarillo hasta 17 ms (menos de un cuadro), naranja sobre eso.
    std::string lag_text() const {
        if (lat_shown_ms <= 0) return {};
        char b[40];
        const unsigned ra = kofxi_runahead_active() ? 1u : 0u;
        if (ra) std::snprintf(b, sizeof b, "  LATENCY %.0fMS RA%u", lat_shown_ms, ra);
        else std::snprintf(b, sizeof b, "  LATENCY %.0fMS", lat_shown_ms);
        return b;
    }
    std::uint32_t lag_ink() const {
        return lat_shown_ms <= 10.0 ? kHudLeader : lat_shown_ms <= 17.0 ? kHudYellow : 0xFF2E8CFFu;  // naranja
    }

    void draw_counter(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        KofxiNetStatus ns;
        if (kofxi_net_status(ns)) return;
        if (panels_active) return;  // 9.9.3: el contador va en el panel lateral
        draw_info_line(px, w, h, std::string(), std::string());
    }

    // Tamano del contador y de la linea de red: un pixel de texto por pixel del juego (antes eran
    // dos y tapaban la barra de vida y el indicador de poder). La ventana escala el cuadro, asi que
    // en pantalla completa sigue leyendose bien.
    static unsigned hud_scale(std::uint32_t w) { return std::max(1u, w / kGuestWidth); }

    // Menú mínimo de revancha: una línea con las opciones, dibujada por el host sobre el frame.
    // No ocupa RAM del guest ni espacio del ejecutable; solo existe en la build con ventana.

    void screenshot() {
        char name[64];
        std::snprintf(name, sizeof name, "screenshot-%03u.ppm", screenshots++);
        screenshot_to(name);
        std::printf("wrote %s: presented frame %llu, guest frame %llu\n", name,
                    static_cast<unsigned long long>(presented),
                    static_cast<unsigned long long>(guest_frame));
    }

    void screenshot_to(const std::string& name) {
        // --screenshot-presented: what is actually on the screen, through the presenter, with the
        // overlays and the resolve. The default below is the game's own pixels instead, which is
        // what makes one screenshot comparable with another; this is for looking at the display
        // path itself, which nothing else can see.
        if (shot_presented) {
            std::vector<std::uint8_t> px;
            std::uint32_t w = 0, h = 0;
            if (window.read_pixels(px, w, h)) {
                if (FILE* pf = std::fopen(name.c_str(), "wb")) {
                    std::fprintf(pf, "P6\n%u %u\n255\n", w, h);
                    std::fwrite(px.data(), 1, px.size(), pf);
                    std::fclose(pf);
                }
                return;
            }
            std::fprintf(stderr, "could not read the presented image back\n");
            return;
        }
        FILE* f = std::fopen(name.c_str(), "wb");
        if (!f)
            return;
        std::fprintf(f, "P6\n%u %u\n255\n", shown.width, shown.height);
        const std::uint32_t* src = shown_from_renderer ? offscreen.pixels() : pixels.data();
        const std::size_t n = static_cast<std::size_t>(shown.width) * shown.height;
        for (std::size_t i = 0; i < n; ++i) {
            const std::uint32_t p = src[i];
            const unsigned char rgb[3] = {static_cast<unsigned char>(p),
                                          static_cast<unsigned char>(p >> 8),
                                          static_cast<unsigned char>(p >> 16)};
            std::fwrite(rgb, 1, 3, f);
        }
        std::fclose(f);
    }

    // Everything needed to reproduce what is on screen right now, in one keypress: the picture, the
    // display list that drew it, video memory and the PVR registers from the same instant, and the
    // numbers that say where the run had got to. A report that comes with one of these can be
    // rendered again offline with dream_render_view; a report without one is a description of a
    // picture nobody else can see.
    void capture() {
        char stem[64];
        std::snprintf(stem, sizeof stem, "capture-%03u", captures++);
        screenshot_to(std::string(stem) + ".ppm");
        if (!last_stream.empty()) {
            if (FILE* f = std::fopen((std::string(stem) + ".ta").c_str(), "wb")) {
                std::fwrite(last_stream.data(), 4, last_stream.size(), f);
                std::fclose(f);
            }
        }
        if (FILE* f = std::fopen((std::string(stem) + ".vram").c_str(), "wb")) {
            std::fwrite(memory_->vram(), 1, dream::mem::DcMemory::kVramSize, f);
            std::fclose(f);
        }
        if (FILE* f = std::fopen((std::string(stem) + ".vram.regs").c_str(), "wb")) {
            std::fwrite(pvr_->reg_block(), 4, 0x2000 / 4, f);
            std::fclose(f);
        }
        if (FILE* f = std::fopen((std::string(stem) + ".txt").c_str(), "w")) {
            std::fprintf(f, "guest frame %llu, presented frame %llu\n",
                         static_cast<unsigned long long>(guest_frame),
                         static_cast<unsigned long long>(presented));
            std::fprintf(f, "renders %llu, backgrounds %llu, written back %llu\n",
                         static_cast<unsigned long long>(rendered),
                         static_cast<unsigned long long>(backgrounds),
                         static_cast<unsigned long long>(written_back));
            std::fprintf(f, "textures: %u decoded, %u failed, %u overwritten\n",
                         renderer.textures().decoded, renderer.textures().failed,
                         renderer.textures().overwritten);
            std::fprintf(f, "textures refreshed after guest VRAM writes: %u\n",
                         renderer.textures().guest_updates);
            std::fprintf(f, "display: %s\n", shown.describe().c_str());
            std::fprintf(f, "source: %s\n",
                         shown_from_renderer ? "the renderer" : "video memory");
            std::fprintf(f, "parameter words: %zu\n", last_stream.size());
            std::fclose(f);
        }
        std::printf("captured %s.{ppm,ta,vram,vram.regs,txt} at guest frame %llu\n", stem,
                    static_cast<unsigned long long>(guest_frame));
    }

    dream::render::PaletteFormat palette_format() const {
        return static_cast<dream::render::PaletteFormat>(pvr_->reg(0x108) & 3u);
    }

    static unsigned bytes_per_written_pixel(const dream::render::FramebufferInfo& info) {
        switch (info.format) {
            case dream::render::FramebufferFormat::Rgb888:
                return 3;
            case dream::render::FramebufferFormat::Argb8888:
                return 4;
            default:
                return 2;
        }
    }

    static constexpr std::uint32_t kGuestWidth = 640, kGuestHeight = 480;

    dream::render::vk::Window window;
    dream::render::vk::Renderer renderer;
    dream::render::vk::Offscreen offscreen;
    dream::render::vk::Presenter presenter;
    // Tirones (fase 10.4): pausas de mas de 50 ms entre dos cuadros presentados y su causa probable.
    std::string pipeline_cache_path;
    std::chrono::steady_clock::time_point hitch_last{};
    double hitch_pipe_ms = 0, hitch_tex_ms = 0, hitch_present_ms = 0;
    std::uint32_t hitch_pipes = 0, hitch_tex_n = 0;
    unsigned hitches = 0, hitch_by_pipe = 0, hitch_by_tex = 0, hitch_logged = 0;
    double hitch_worst = 0;
    // Capa de texto nitido (fase 10.3): menus, contador, red y dano del combo a la resolucion de la
    // ventana, encima del cuadro. Solo se vuelve a dibujar y a subir cuando cambia lo que muestra.
    dream::render::vk::Presenter ui_layer;
    bool ui_ok = false, ui_uploaded = false, ui_visible = false;
    std::uint64_t ui_hash = 0, ui_frames = 0, ui_uploads = 0;
    std::vector<std::uint32_t> ui_buf;
    // 0.9.28: la parte de la capa con algo (lo demas es transparente): la GPU solo dibuja ese rectangulo.
    VkRect2D ui_box{{0, 0}, {0, 0}};
    // 9.9.3: paneles laterales (P1 a la izquierda, P2 a la derecha): una capa propia por franja, que se
    // sube a la GPU solo cuando cambia lo que dice (igual que la capa de texto del juego).
    bool panels_active = false;  // WINDOW 16:9 y las franjas miden lo suficiente: la info va al costado
#ifdef KOFXI_WINDOWS_UI
    dream::render::vk::Presenter panel_layer[2];
    std::uint32_t ui_draw_w = 0, ui_draw_h = 0;  // 9.13: tamano con que se dibujo el menu (raton)
    bool panel_ok = false;
    bool panel_uploaded[2] = {false, false}, panel_visible[2] = {false, false};
    std::uint64_t panel_hash[2] = {0, 0};
    unsigned panel_up_w[2] = {0, 0}, panel_up_h[2] = {0, 0};
    std::vector<std::uint32_t> panel_buf;
    dream::render::ScreenLayout layout;
#endif
#ifdef KOFXI_WINDOWS_UI
    kofxi::desktop::PlayerDisplay display;
    dream::render::vk::Presenter artwork;
    bool artwork_ready = false, artwork_tried = false, artwork_created = false;
    std::string artwork_key;  // 9.13: que arte esta subido (archivo, o el del port y su tamano)
    bool artwork_png_failed = false;
    std::vector<std::uint32_t> art_png;  // 9.13: el PNG ya leido, para volver a componer al cambiar de tamano
    unsigned art_png_w = 0, art_png_h = 0;
    std::string art_png_source;
    int artwork_png_tries = 0;
    std::chrono::steady_clock::time_point artwork_retry_at{};
#endif
    dream::render::DisplayList decoder;
    dream::render::vk::FrameGeometry geometry;
    dream::render::FramebufferInfo shown;
    std::vector<std::uint32_t> pixels;
    std::string error;
    std::uint64_t rendered = 0, written_back = 0, presented = 0, palette_changes = 0,
                  decoded_frames = 0, backgrounds = 0;
    std::uint32_t target_address = 0;
    std::uint64_t guest_frame = 0;
    std::vector<std::uint32_t> last_stream;
    unsigned screenshots = 0, captures = 0;
    // The on-screen counter. Two numbers, because they answer different questions: how smooth it
    // looks (frames actually presented per second of wall clock) and whether it is keeping up
    // (guest time elapsed per second of wall clock, where 1.00x is the console's own pace).
    bool show_fps = false;
    // The binding screen (F1, or a pad's select button). The guest is stopped while it is up, so
    // nobody rebinds a control mid-corner.
    dream::render::InputMenu menu;
    dream::render::SystemMenu system;
    // What the system screen edits and what the next launch reads back from the settings file.
    dream::render::SystemSettings settings;
    std::string settings_path;
    bool settings_dirty = false;
    unsigned applied_present = 0;
    // Where a change is written back. Empty means this run only: --bindings was pointed nowhere
    // usable, or SDL could not name a settings directory on this host.
    std::string bindings_path;
    bool bindings_dirty = false;  // changed since the screen was opened
    // Escape closes the screen and also quits: quit stays disarmed until the key comes back up.
    bool rearm_escape = false;
    // --screenshot-at N / --capture-at N: the same thing F12 and F11 do, at the Nth presented
    // frame, for a run with nobody at the keyboard. These were environment variables, which is
    // fine for a one-off and wrong for something the documentation tells people to use.
    std::uint64_t screenshot_at = 0, capture_at = 0;
    std::chrono::steady_clock::time_point fps_mark{};
    std::uint64_t fps_frames_at_mark = 0;
    double fps_guest_at_mark = 0;
    double fps_shown = 0, speed_shown = 0;
    bool profile_present = std::getenv("DREAM_PRESENT_PROFILE") != nullptr;
    // KOFXI_SLOW_FRAME_MS=N: imprime cada frame que tarde N ms o mas con el desglose de
    // etapas y las texturas decodificadas en ese frame. Sirve para separar CPU de GPU y
    // para saber si un tiron es una carga de recursos o una espera de presentacion.
    bool slow_log = std::getenv("KOFXI_SLOW_FRAME_MS") != nullptr;
    double slow_limit_ms =
        slow_log ? std::atof(std::getenv("KOFXI_SLOW_FRAME_MS")) : 0.0;
    double frame_stage_ms[6]{};
    std::uint64_t last_decoded = 0;
    std::chrono::duration<double> present_stage_elapsed[6]{};
    std::uint64_t present_stage_samples[6]{};
    std::chrono::duration<double> render_elapsed{}, present_elapsed{};
    std::uint64_t render_samples = 0, present_samples = 0;
    bool writeback = false;       // --framebuffer-writeback
    bool shot_presented = false;  // --screenshot-presented
    // from_renderer is where this frame's pixels came from; shown_from_renderer is where the frame
    // currently on screen came from, which is what the size in shown belongs to. They differ on a
    // frame that could not be described or decoded and left the previous picture up.
    bool have_frame = false, from_renderer = false, shown_from_renderer = false,
         reported_error = false;

private:
    std::vector<std::uint32_t> overlay_scratch_;  // cuadro + menus, en memoria normal (ver present)
    dream::mem::DcMemory* memory_;
    const dream::pvr::Core* pvr_;
    std::vector<std::uint32_t> targets_;  // every buffer the renderer has drawn into
};
#endif  // DREAM_WITH_RENDERER

// The serial port Katana's debug output goes to (SCIF, 0xFFE80000): transmitted bytes are kept for
// the report; status reads say the FIFO is empty so polling senders never wait.
struct SerialCapture final : dream::mem::MmioHandler {
    std::string transmitted;
    std::uint32_t read(std::uint32_t addr, unsigned) override {
        switch (addr & 0xFFu) {
            case 0x10:
                return 0x0060u;  // SCFSR2: TEND | TDFE
            default:
                return 0;
        }
    }
    void write(std::uint32_t addr, std::uint32_t value, unsigned) override {
        if ((addr & 0xFFu) == 0x0C)
            transmitted.push_back(static_cast<char>(value & 0xFFu));
    }
};

std::string report_text(dream::System& sys, dream::hle::Bios& bios, const dream::pvr::Core& pvr,
                        const char* stop, double host_seconds, const std::vector<char>& image,
                        std::uint32_t image_base, const dream::maple::Bus& maple,
                        const dream::maple::Controller* pad_ptr,
                        const dream::maple::MemoryCard* card_ptr, const dream::aica::Aica& aica,
                        const dream::holly::G2Dma& g2, const dream::holly::SysBlock& sb,
                        const dream::sh4::Dmac& dmac) {
    std::string s;
    char buf[512];
    const double guest_s = static_cast<double>(sys.ctx.cycles) / 200e6;
    std::snprintf(buf, sizeof buf,
                  "stop: %s\nguest: %.3f s (%llu cycles), %llu frames, pc 0x%08x\nhost: %.2f s "
                  "(%.1fx real time)\n",
                  stop, guest_s, static_cast<unsigned long long>(sys.ctx.cycles),
                  static_cast<unsigned long long>(sys.spg.frames()), sys.ctx.pc, host_seconds,
                  host_seconds > 0 ? guest_s / host_seconds : 0.0);
    s += buf;
    std::snprintf(buf, sizeof buf, "interrupts delivered: %llu (max nesting %u), traps: %llu\n",
                  static_cast<unsigned long long>(sys.interrupts_delivered), sys.max_nesting,
                  static_cast<unsigned long long>(sys.traps_taken));
    s += buf;
    std::snprintf(buf, sizeof buf, "task-switching RTEs: %llu\n",
                  static_cast<unsigned long long>(sys.task_switch_rtes));
    s += buf;
    for (const auto& sw : sys.first_switches) {
        std::snprintf(buf, sizeof buf, "  rte from pc 0x%08x sp 0x%08x -> pc 0x%08x sp 0x%08x\n",
                      sw[0], sw[1], sw[2], sw[3]);
        s += buf;
    }
    s += "syscalls:";
    for (const auto& [k, v] : bios.counts) {
        std::snprintf(buf, sizeof buf, " %s=%llu", k.c_str(), static_cast<unsigned long long>(v));
        s += buf;
    }
    std::snprintf(buf, sizeof buf, "\nGD-ROM sectors read: %llu\n",
                  static_cast<unsigned long long>(bios.sectors_read));
    s += buf;
    std::snprintf(
        buf, sizeof buf,
        "PVR: %llu TA chunks, %llu list inits, %llu renders (%llu done), %llu frame swaps, "
        "%llu texture words, %llu yuv words\n",
        static_cast<unsigned long long>(pvr.ta.chunks),
        static_cast<unsigned long long>(pvr.list_inits),
        static_cast<unsigned long long>(pvr.renders),
        static_cast<unsigned long long>(pvr.renders_done),
        static_cast<unsigned long long>(pvr.frame_swaps),
        static_cast<unsigned long long>(pvr.texture_words),
        static_cast<unsigned long long>(pvr.yuv_words));
    s += buf;
    static const char* names[5] = {"opaque", "opaque-mod", "translucent", "translucent-mod",
                                   "punch-through"};
    for (unsigned i = 0; i < 5; ++i) {
        const auto& l = pvr.ta.lists[i];
        if (l.chunks == 0 && l.ends == 0)
            continue;
        std::snprintf(buf, sizeof buf,
                      "  %s: %u polygons, %u sprites, %u modvols, %u vertices, %u ends\n", names[i],
                      l.polygons, l.sprites, l.modvols, l.vertices, l.ends);
        s += buf;
    }
    if (card_ptr) {
        std::snprintf(buf, sizeof buf,
                      "memory card: %llu block reads, %llu block writes, %llu media-info reads, "
                      "%llu screen writes\n",
                      static_cast<unsigned long long>(card_ptr->block_reads),
                      static_cast<unsigned long long>(card_ptr->block_writes),
                      static_cast<unsigned long long>(card_ptr->media_info_reads),
                      static_cast<unsigned long long>(card_ptr->screen_writes));
        s += buf;
    }
    {
        s += "maple frames by recipient:";
        for (unsigned i = 0; i < 256; ++i)
            if (maple.frames_by_recipient[i]) {
                std::snprintf(buf, sizeof buf, " %02x:%llu", i,
                              static_cast<unsigned long long>(maple.frames_by_recipient[i]));
                s += buf;
            }
        s += "\nmaple frames by command:";
        for (unsigned i = 0; i < 256; ++i)
            if (maple.frames_by_command[i]) {
                std::snprintf(buf, sizeof buf, " %02x:%llu", i,
                              static_cast<unsigned long long>(maple.frames_by_command[i]));
                s += buf;
            }
        s += "\n";
    }
    std::snprintf(buf, sizeof buf,
                  "maple: %llu transfers, %llu frames, %llu to empty ports, %llu pad polls\n",
                  static_cast<unsigned long long>(maple.transfers),
                  static_cast<unsigned long long>(maple.frames),
                  static_cast<unsigned long long>(maple.no_device),
                  static_cast<unsigned long long>(pad_ptr->condition_reads));
    s += buf;
    std::snprintf(buf, sizeof buf,
                  "ch2 DMA: %llu transfers (%llu TA bytes, %llu texture bytes, %llu refused), "
                  "%llu sort-DMA starts, %llu manual DMAC transfers\n",
                  static_cast<unsigned long long>(sb.ch2_transfers),
                  static_cast<unsigned long long>(sb.ch2_ta_bytes),
                  static_cast<unsigned long long>(sb.ch2_texture_bytes),
                  static_cast<unsigned long long>(sb.ch2_errors),
                  static_cast<unsigned long long>(sb.sort_dma_starts),
                  static_cast<unsigned long long>(dmac.manual_transfers));
    s += buf;
    if (sb.ch2_errors) {
        for (const auto* r : {&sb.first_refused, &sb.last_refused}) {
            std::snprintf(buf, sizeof buf,
                          "  %s refused: DMAOR 0x%08x SAR2 0x%08x C2DSTAT 0x%08x C2DLEN 0x%x\n",
                          r == &sb.first_refused ? "first" : "last", r->dmaor, r->src, r->dst,
                          r->len);
            s += buf;
        }
    }
    // Image integrity: code or data of the executable rewritten at run time. Katana patches a few
    // pool words; anything larger is a stray write worth chasing.
    {
        const std::uint8_t* ram = sys.memory.ram();
        const std::uint32_t off = image_base & (dream::mem::DcMemory::kRamSize - 1);
        std::vector<std::pair<std::uint32_t, std::uint32_t>> ranges;
        for (std::size_t i = 0; i < image.size(); ++i) {
            if (ram[off + i] == static_cast<std::uint8_t>(image[i]))
                continue;
            if (!ranges.empty() && ranges.back().second + 8 >= i)
                ranges.back().second = static_cast<std::uint32_t>(i);
            else
                ranges.push_back({static_cast<std::uint32_t>(i), static_cast<std::uint32_t>(i)});
        }
        std::snprintf(buf, sizeof buf, "image bytes changed in RAM: %zu range(s)\n", ranges.size());
        s += buf;
        for (std::size_t k = 0; k < ranges.size() && k < 24; ++k) {
            std::snprintf(buf, sizeof buf, "  0x%08x..0x%08x (%u bytes)\n",
                          image_base + ranges[k].first, image_base + ranges[k].second + 1,
                          ranges[k].second - ranges[k].first + 1);
            s += buf;
        }
    }
    std::snprintf(
        buf, sizeof buf, "G2 DMA: %llu transfers (%llu bytes, %llu to sound RAM), %llu refused\n",
        static_cast<unsigned long long>(g2.transfers), static_cast<unsigned long long>(g2.bytes),
        static_cast<unsigned long long>(g2.to_aica_ram),
        static_cast<unsigned long long>(g2.refused));
    s += buf;
    std::snprintf(
        buf, sizeof buf,
        "AICA: arm7 %s at pc 0x%08x, %llu samples, %llu ARM instructions, %llu FIQs, "
        "%llu SWIs, %llu undefined, %llu timer irqs, %llu SH-4 irq raises, %llu channel "
        "writes, %llu dsp writes; mixer: %llu key-ons, %u channels active, %llu of %llu "
        "samples non-zero, dsp %s; SCPU sh4->arm %llu, arm->sh4 %llu; reg writes sh4 %llu "
        "arm %llu\n",
        aica.arm.enabled() ? "running" : "held", aica.arm.next_pc(),
        static_cast<unsigned long long>(aica.samples),
        static_cast<unsigned long long>(aica.arm.instructions),
        static_cast<unsigned long long>(aica.arm.fiqs),
        static_cast<unsigned long long>(aica.arm.swis),
        static_cast<unsigned long long>(aica.arm.undefined_ops),
        static_cast<unsigned long long>(aica.timer_irqs),
        static_cast<unsigned long long>(aica.sh4_irq_raises),
        static_cast<unsigned long long>(aica.channel_writes),
        static_cast<unsigned long long>(aica.dsp_writes),
        static_cast<unsigned long long>(aica.mixer.key_ons), aica.mixer.active_channels(),
        static_cast<unsigned long long>(aica.mixer.nonzero_samples),
        static_cast<unsigned long long>(aica.mixer.samples),
        aica.mixer.dsp_running() ? "running" : "stopped",
        static_cast<unsigned long long>(aica.scpu_to_arm),
        static_cast<unsigned long long>(aica.scpu_to_sh4),
        static_cast<unsigned long long>(aica.sh4_side_reg_writes),
        static_cast<unsigned long long>(aica.arm_side_reg_writes));
    s += buf;
    std::snprintf(
        buf, sizeof buf,
        "holly: ISTNRM %08x ISTEXT %08x IML2NRM %08x IML4NRM %08x IML6NRM %08x IML2EXT %08x "
        "IML4EXT %08x IML6EXT %08x; GD-ROM DMA irq %s\n",
        sys.memory.read32(0xA05F6900u), sys.memory.read32(0xA05F6904u),
        sys.memory.read32(0xA05F6910u), sys.memory.read32(0xA05F6920u),
        sys.memory.read32(0xA05F6930u), sys.memory.read32(0xA05F6914u),
        sys.memory.read32(0xA05F6924u), sys.memory.read32(0xA05F6934u),
        sys.holly.raised(dream::holly::Irq::GdromDma) ? "raised" : "clear");
    s += buf;
    std::snprintf(buf, sizeof buf, "untranslated call targets: %llu\n",
                  static_cast<unsigned long long>(sys.untranslated.total()));
    s += buf;
    s += sys.untranslated.format();
    for (const auto& [target, from] : sys.untranslated_sites) {
        std::snprintf(buf, sizeof buf, "  0x%08x called from 0x%08x\n", target, from);
        s += buf;
    }
    // For each untranslated target, look for the code the game placed there inside the executable
    // image: a match means a run-time copy the TOML's [[relocations]] should describe.
    for (const auto& rec : sys.untranslated.records()) {
        const std::uint32_t phys = rec.addr & 0x1FFFFFFFu;
        if ((phys & 0x1C000000u) != 0x0C000000u)
            continue;
        const std::uint8_t* ram = sys.memory.ram() + (phys & (dream::mem::DcMemory::kRamSize - 1));
        std::size_t best_len = 0, best_off = 0;
        for (std::size_t off = 0; off + 32 <= image.size(); off += 2) {
            if (std::memcmp(image.data() + off, ram, 32) != 0)
                continue;
            std::size_t len = 32;
            while (off + len < image.size() &&
                   ram + len < sys.memory.ram() + dream::mem::DcMemory::kRamSize &&
                   image[off + len] == static_cast<char>(ram[len]))
                ++len;
            if (len > best_len) {
                best_len = len;
                best_off = off;
            }
        }
        if (best_len) {
            // Matching the image at the address it already lives at is the code matching itself,
            // not a copy of it. Saying "relocation source = X, dest = X" invites an entry that
            // describes a move that never happened; what this address actually wants is a
            // [functions] extra seed, which suggest_entries writes.
            const auto found_at = static_cast<std::uint32_t>(image_base + best_off);
            if (found_at == rec.addr)
                std::snprintf(buf, sizeof buf,
                              "  0x%08x: in the image, %zu bytes of it, but discovery never "
                              "reached it (add to [functions] extra)\n",
                              rec.addr, best_len);
            else
                std::snprintf(buf, sizeof buf,
                              "  0x%08x: bytes match the image at 0x%08x for %zu bytes (relocation "
                              "source = 0x%08x, dest = 0x%08x)\n",
                              rec.addr, found_at, best_len, found_at, rec.addr);
            s += buf;
        }
    }
    std::snprintf(buf, sizeof buf, "unmapped memory accesses: %llu\n",
                  static_cast<unsigned long long>(sys.memory.faults().total()));
    s += buf;
    s += sys.memory.faults().format();
    return s;
}

// The config lines this run earned: every call target that had no translation and lies inside the
// executable's own range. Those are not relocations and not run-time-generated code; they are
// addresses discovery simply did not reach, and the TOML's [functions] extra list is how you tell
// it to start there.
//
// This closes the loop the tool otherwise leaves open. Everything needed was already in the report
// and the only way to act on it was to read an address off the screen, hand-edit the TOML and
// rebuild, once per address, which is most of what bringing a new title up consists of.
//
// A target whose bytes appear elsewhere in the image is a copy and belongs in [[relocations]], so
// it is left to suggest_relocations. A target at the same address it was copied from is not a copy
// at all, however much it looks like one: the match is the code matching itself.
std::string suggest_entries(dream::System& sys, std::uint32_t image_base, std::size_t image_size,
                            const std::vector<std::uint32_t>& known) {
    std::vector<std::pair<std::uint32_t, std::uint64_t>> misses;
    for (const auto& rec : sys.untranslated.records()) {
        const std::uint32_t link = (rec.addr & 0x1FFFFFFFu) | 0x0C000000u;
        if (link < image_base || link >= image_base + image_size)
            continue;
        // Already a seed and still untranslated means something else is wrong, and repeating it
        // here would send the reader round the same loop a second time.
        bool already = false;
        for (std::uint32_t e : known)
            already = already || ((e & 0x1FFFFFFFu) | 0x0C000000u) == link;
        if (!already)
            misses.push_back({link, rec.count});
    }
    if (misses.empty())
        return {};
    std::sort(misses.begin(), misses.end());
    std::string s =
        "# Call targets this run reached that the translator had not found. Paste into the game's\n"
        "# TOML, rebuild, and run again: each one seeds discovery, which usually finds more than\n"
        "# the one function. Addresses are in link space, which is what [functions] expects.\n"
        "[functions]\n";
    char buf[160];
    for (std::size_t i = 0; i < misses.size(); ++i) {
        const char* lead = i == 0 ? "extra = [" : "         ";
        const char* tail = i + 1 == misses.size() ? "]" : ",";
        std::snprintf(buf, sizeof buf, "%s0x%08X%s  # called %llu time%s\n", lead, misses[i].first,
                      tail, static_cast<unsigned long long>(misses[i].second),
                      misses[i].second == 1 ? "" : "s");
        s += buf;
    }
    return s;
}

// Runs of RAM below the load address that reproduce image bytes are code the program copied at run
// time (Katana's stub moves its interrupt trampoline and vector handlers there). Each run is a
// [[relocations]] entry for the TOML; the translator then emits a unit for it.
std::string suggest_relocations(dream::System& sys, const std::vector<char>& image,
                                std::uint32_t image_base, std::uint32_t load_address,
                                const std::vector<std::uint8_t>& ipbin,
                                const std::vector<dream::translator::Relocation>& known) {
    std::string s;
    const std::uint8_t* ram = sys.memory.ram();
    std::unordered_map<std::uint64_t, std::vector<std::uint32_t>>
        index;  // 16-byte window -> image offsets
    auto key = [](const void* p) {
        std::uint64_t a, b;
        std::memcpy(&a, p, 8);
        std::memcpy(&b, static_cast<const char*>(p) + 8, 8);
        return a * 0x9E3779B97F4A7C15ull ^ (b + 0x632BE59BD9B4E019ull);
    };
    for (std::size_t off = 0; off + 16 <= image.size(); off += 4) {
        // Skip uniform windows (zero fill, 0xFF fill, repeated words): they match everywhere.
        bool uniform = true;
        for (std::size_t k = 4; k < 16 && uniform; k += 4)
            uniform = std::memcmp(image.data() + off, image.data() + off + k, 4) == 0;
        if (uniform)
            continue;
        index[key(image.data() + off)].push_back(static_cast<std::uint32_t>(off));
    }
    const std::uint32_t lo = 0, hi = std::min<std::uint32_t>(load_address & 0xFFFFFFu, 0x10000u);
    std::uint32_t a = lo;
    char buf[512];
    while (a + 16 <= hi) {
        auto it = index.find(key(ram + a));
        std::size_t best_len = 0, best_off = 0;
        if (it != index.end()) {
            for (std::uint32_t off : it->second) {
                std::size_t len = 0;
                while (a + len < hi && off + len < image.size() &&
                       ram[a + len] == static_cast<std::uint8_t>(image[off + len]))
                    ++len;
                if (len > best_len) {
                    best_len = len;
                    best_off = off;
                }
            }
        }
        // IP.BIN was loaded from the disc into 0x8C008000..; bytes still equal to that load are not
        // copies the program made.
        const bool still_ipbin = a >= 0x8000 && a + best_len <= 0x8000 + ipbin.size() && best_len &&
                                 std::memcmp(ram + a, ipbin.data() + (a - 0x8000), best_len) == 0;
        // A region the config already describes is one the translator already handled: repeating
        // it would have the reader paste a duplicate entry, which is worse than saying nothing.
        // Containment rather than equality, because the run sees the copy's real extent while the
        // config may describe a larger region it sits inside.
        const std::uint32_t dest_addr = 0x8C000000u + a;
        bool described = false;
        for (const auto& k : known)
            described = described || (dest_addr >= k.dest && dest_addr < k.dest + k.size);
        if (best_len >= 48 && !still_ipbin && !described) {
            std::snprintf(buf, sizeof buf,
                          "  [[relocations]]  # RAM 0x%08x reproduces image 0x%08x for %zu bytes\n "
                          " source = 0x%08X\n  size = 0x%zX\n  dest = 0x%08X\n",
                          0x8C000000u + a, static_cast<std::uint32_t>(image_base + best_off),
                          best_len, static_cast<std::uint32_t>(image_base + best_off),
                          (best_len + 3) & ~std::size_t{3}, 0x8C000000u + a);
            s += buf;
            a += static_cast<std::uint32_t>(best_len & ~std::size_t{3});
        } else {
            a += 4;
        }
    }
    return s;
}

}  // namespace

// Every flag, grouped by what someone is trying to do. The old usage line named eight of them and
// the other twenty were findable only by reading this file, which is how a capture flag that
// already existed went unused for a week.
void usage(const char* argv0, std::FILE* out) {
    std::fprintf(
        out,
        "usage: %s [--config GAME.toml] [options]\n"
#if defined(KOFXI_WINDOWS_UI)
        "  No arguments: play using config/kofxi.toml next to the portable kit.\n"
        "  --console | --no-console   show or hide the game console for this run\n"
#endif
        "\n"
        "Runs a recompiled title. Without --window it runs headless and prints a report, which is\n"
        "usually the faster way to find out what happened.\n"
        "\n"
        "Required:\n"
        "  --config FILE          the game's TOML (games/<id>/<id>.toml)\n"
        "\n"
        "Playing:\n"
        "  --window               open a window and play; implies sound\n"
        "  --scale N              draw at N times the guest's 640x480 (1 to 4, default 1)\n"
        "  --smooth-present       linear filtering when magnifying the final window image\n"
        "  --fps                  start with the on-screen frame-rate counter showing\n"
        "  --present-mode M       vsync (default), mailbox or immediate. The default paces the\n"
        "                         whole run to the panel, so --unthrottled with a window measures\n"
        "                         the refresh rate rather than the emulator.\n"
        "  --bindings FILE        controller bindings; the default is one file per user, shared\n"
        "                         by every title. Open Controllers from the F1 menu.\n"
        "  --launch-menu          open the main menu before playing (--window)\n"
        "  --registrar-cuadros [DIR]  log both fighters frame by frame and a summary of every attack\n"
        "                         (startup, active, recovery, advantage) to DIR (default: logs/cuadros); offline only\n"
        "  --verificar-replays [DIR]  play every replay in DIR (default: replays) at full speed and exit;\n"
        "                         the result goes to logs/verificacion-replays.txt (exit code 1 if one drifts)\n"
        "  --settings FILE        video, audio and cheats for the player menu\n"
#ifdef KOFXI_WINDOWS_UI
        "                         the game TOML stores the portable profile. F1 opens the menu.\n"
#else
        "                         the default is settings.txt next to the bindings. F1 opens it.\n"
#endif
        "  --vmu FILE             a 128 KB memory-card image; writes are saved back to it.\n"
        "  --flash-persist        write the console flash back to the --flash file at the stop and\n"
        "                         before a restart, so the test menu's SAVE&EXIT survives\n"
        "  --flash FILE           a 128 KB console flash image; without it one is synthesised\n"
        "                         Created, blank and formatted, if the path does not exist. A "
        "file\n"
        "                         that is not a card is refused, never overwritten.\n"
        "  --no-create-vmu        fail instead of creating a missing card\n"
        "  --unthrottled          run as fast as the host can rather than at the guest's clock\n"
        "  --no-audio / --audio   force sound off, or on for a headless run\n"
        "  --aica-profile         sample ARM7 PC histogram (adds per-sample profiling work)\n"
        "\n"
        "In the window: arrow keys are the d-pad, Z X A S are A B X Y, return is start, Q and W\n"
        #ifdef KOFXI_WINDOWS_UI
        "are the triggers, F10 pauses, F12 one frame, F11/Alt+Enter fullscreen, Ctrl+F11 captures,\n"
        "Print Screen writes a screenshot, F1 opens the menu, escape quits.\n"
        "F2 picture look, F3 input history, F5/F8 save/load the training point, F6 frame meter, F7 hitboxes,\n"
        "F9 mute.\n"
#else
        "are the triggers, F10 toggles the frame-rate counter, F11 captures the frame, F12 writes\n"
        "a screenshot, F2 opens mode and video settings, escape quits.\n"
#endif
        "\n"
        "How long to run:\n"
        "  --max-frames N         stop after N guest frames. Without it, and without\n"
        "                         --max-seconds or --stop-on-ta, the run continues until you quit\n"
        "                         or it faults.\n"
        "  --max-seconds S        stop after S seconds of guest time\n"
        "  --stop-on-ta           stop at the first display-list write\n"
        "\n"
        "Reproducing a run:\n"
        "  --rtc-seed N           fix the console clock so two runs do the same thing\n"
        "  --press B@F[,B@F...]   hold a button for 8 frames from frame F (lp hp blowback lk hk\n"
        "                         coin start up down left right), to get past screens that wait for input\n"
        "\n"
        "Reporting what happened:\n"
        "  --report FILE          write the end-of-run report to a file as well as stdout\n"
        "  --suggest-config FILE  write the TOML this run earned: the call targets discovery\n"
        "                         never reached, and the regions the program copied and ran\n"
        "                         elsewhere. Paste into the game's config and rebuild.\n"
        "  --dump-ta FILE         capture a render's display list; without --dump-ta-frame or\n"
        "                         --dump-ta-at-frame it writes the first 64 as FILE.000, .001, "
        "...\n"
        "  --dump-ta-frame N      capture the Nth render only\n"
        "  --dump-ta-at-frame N   capture the first render at or after guest frame N\n"
        "  --dump-vram FILE       video memory and the PVR registers from the same instant\n"
        "  --dump-aram FILE       the 2 MB of sound RAM at the stop\n"
        "  --dump FILE            a memory range at the stop\n"
        "  --screenshot-at N      write a screenshot at the Nth presented frame (F12 by hand)\n"
        #ifdef KOFXI_WINDOWS_UI
        "  --capture-at N         write a full frame capture at the Nth (Ctrl+F11 by hand)\n"
#else
        "  --capture-at N         write a full frame capture at the Nth (F11 by hand)\n"
#endif
        "  --wav FILE             record the audio as 16-bit stereo 44.1 kHz\n"
        "  --sample N             sample the CPU every N cycles (--sample-file FILE)\n"
        "\n"
        "Finding where two runs diverged (docs/differential-harness.md):\n"
        "  --write-hash FILE      a rolling hash of every guest write, one line per frame\n"
        "  --write-log FILE       every store in a window of the write sequence, with call sites\n"
        "  --write-log-range F:N  which window: N stores from the Fth\n"
        "  --mask-segment         ignore pointer segment bits when hashing and logging\n"
        "\n"
        "Development build only:\n"
        "  --interpret            run everything through the interpreter\n"
        "  --replay               check each translated call against the interpreter\n"
        "  --replay-self-check    check the replay harness against itself\n"
        "  --replay-only ADDR     restrict the replay check to one function\n"
        "  --validation           turn on Vulkan validation layers\n"
        "  --framebuffer-writeback  write rendered frames back into video memory\n",
        argv0);
}

// Lo que sobrevive a un reinicio del juego: la ventana y su renderizador. Todo lo demas (sistema, dispositivos,
// audio, disco) se crea de nuevo en cada sesion.
struct SessionKeep {
#ifdef DREAM_WITH_RENDERER
    std::unique_ptr<Live> live;
#endif
};

void kofxi_state_new_session();  // kofxi_state.cpp

static int run_session(int argc, char** argv, SessionKeep& keep) {
    {   // 0.9.24: funciones del juego con nombre (SDK de Atomiswave) para crash.txt y los logs. Una vez por proceso.
        static bool names_ready = false;
        if (!names_ready) {
            names_ready = true;
            const auto t0 = std::chrono::steady_clock::now();
            const void* const fences[] = {reinterpret_cast<const void*>(&run_session),
                                          reinterpret_cast<const void*>(&print_guest_backtrace),
                                          reinterpret_cast<const void*>(&kofxi_state_new_session)};
            kofxi::guest_frames_init(fences, sizeof fences / sizeof fences[0]);
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - t0).count();
            std::fprintf(stderr, "names: %zu game functions mapped, %s (%lld ms)\n", kofxi::guest_frames_count(),
                         kofxi::sdk_names_info(), static_cast<long long>(ms));
            // Prueba del informe de cierre (CI y a mano): KOFXI_CRASH_TEST=8c0fc8a0[,N] cae a proposito en la llamada
            // numero N (1 si no se dice) del juego a esa direccion, con funciones del juego en la pila.
            if (const char* at = std::getenv("KOFXI_CRASH_TEST"); at && *at) {
                char* rest = nullptr;
                const auto target = static_cast<std::uint32_t>(std::strtoul(at, &rest, 16)) & 0x1FFFFFFFu;
                unsigned long nth = (rest && *rest == ',') ? std::strtoul(rest + 1, nullptr, 10) : 1;
                auto previous = std::move(dream::sh4::guest_call_hook);
                dream::sh4::guest_call_hook = [target, nth, previous](dream::sh4::Ctx& c, dream::Memory& m,
                                                                      std::uint32_t to) mutable {
                    if (previous) previous(c, m, to);
                    if ((to & 0x1FFFFFFFu) == target && --nth == 0) {
                        std::fprintf(stderr, "KOFXI_CRASH_TEST: falla a proposito en la llamada a 0x%08x\n", to);
                        std::fflush(stderr);
                        *static_cast<volatile int*>(nullptr) = 0;
                    }
                };
            }
        }
    }
#ifdef _WIN32
    // Turn on the native crash reporter only when asked, so ordinary runs keep the exact default
    // behaviour (no handler installed, nothing printed). See kofxi_crash_filter.
    if (std::getenv("DREAM_CRASH_REPORT"))
        ::SetUnhandledExceptionFilter(kofxi_crash_filter);
    kofxi_start_hang_watchdog();
#endif
    (void)keep;  // solo se usa en la build con ventana
    bool launch_menu = false;
    std::string config, report, sample_file, dump;
    bool stop_on_ta = false;
    // No limit unless one is asked for. A run that stops on its own after a number of frames
    // nobody chose is indistinguishable from a crash, and the flag is right there for the runs
    // that do want bounding: every headless check in this repository passes it explicitly.
    std::uint64_t max_frames = 0, max_seconds = 0, sample_every = 0;
    bool interpret_all = false;  // dev builds: run everything through the interpreter
    bool aica_profile = false;
    std::string wav;             // --wav FILE: record the AICA output (16-bit stereo 44.1 kHz)
    std::string dump_aram;       // --dump-aram FILE: write the 2 MB of sound RAM at the stop
    std::string dump_ta;         // --dump-ta FILE: write one render's TA parameter stream
    // --no-create-vmu: fail rather than make a card when --vmu names nothing. For a scripted run
    // that should not be quietly writing files.
    bool no_create_vmu = false;
    // --screenshot-presented: capture what reached the screen rather than the game's own
    // pixels. For looking at the display path -- overlays, letterboxing, the resolve.
    bool shot_presented = false;
#ifdef DREAM_WITH_RENDERER
    // --present-mode: vsync paces the run to the panel, which is right for playing and wrong for
    // measuring. Nothing about the guest changes either way.
    auto present_mode = dream::render::vk::Window::PresentMode::Fifo;
    bool present_mode_set = false;
#endif
    // --bindings FILE: where the controller layout is read from and written back to. Unset means
    // the host's per-user settings directory, so one layout follows the player across every title.
    std::string bindings_file;
    bool bindings_file_set = false;
    std::string flash_dump;           // --dump-flash FILE: write the flash out at the stop, so a
                                      // synthesised one can be compared against a reference.
    bool flash_persist = std::getenv("KOFXI_FLASH_PERSIST") != nullptr;  // --flash-persist: write the
                                      // flash back to the --flash file at the stop and before a restart
    std::function<void()> save_flash;  // set once the system exists; writes the flash as asked above
    std::string flash_image;          // --flash FILE: a 128 KB console flash image. The runtime
                                      // synthesises one when this is absent, which is enough for
                                      // some titles and not others: a title that reads the user's
                                      // settings out of the flash user partition may refuse to
                                      // start on a synthetic one.
    std::string vmu;                  // --vmu FILE: a 128 KB memory-card image in the standard
                                      // layout, as any Dreamcast tool or emulator writes. Writes
                                      // go back to the file. Never committed: owner data.
    std::string dump_vram;            // --dump-vram FILE: video memory and the PVR registers, so
                                      // the renderer's tools can decode a capture's textures
    std::uint64_t dump_ta_frame = 0;  // --dump-ta-frame N: which render to capture (default: the
                                      // first with more than a token amount of geometry)
    // --dump-ta-at-frame N: the first render at or after guest frame N. A visual fault is noticed
    // at a moment in the run, and the render index for that moment is not stable between runs.
    std::uint64_t dump_ta_at_frame = 0;
    // --press BUTTON@FRAME[,BUTTON@FRAME...]: hold a controller button for 8 frames from that
    // frame, so a headless run can get past "press start" screens. Names: a b c x y z start up
    // down left right.
    std::string presses;
    // --window: open a window and play. Without it the run is headless exactly as before.
    // --scale N draws the geometry at N times the guest's resolution; the frame is resampled back
    // into the guest's framebuffer, so the guest never learns its screen changed size.
    bool window_mode = false, validation = false, unthrottled = false, writeback = false;
    bool smooth_present = false;
    // --fps: start with the on-screen counter showing. F10 toggles it either way; this only
    // decides where it starts, so a run nobody is sitting at still records the figure.
    bool start_with_fps = false;
    // --settings FILE: where the system screen stores its choices. Unset means the per-user
    // directory the bindings already use.
    std::string settings_file;
    bool settings_file_set = false;
    // --suggest-config FILE: the TOML this run earned, ready to paste into the game's config.
    std::string suggest_config;
    std::uint64_t screenshot_at = 0, capture_at = 0;
    unsigned scale = 1;
    bool scale_set = false;
    // --rtc-seed N: a fixed console clock, so two runs of the same build do the same thing and can
    // be compared. Any non-zero value will do; the number itself only changes the date a title
    // shows.
    std::uint64_t rtc_seed = 0;
    // --write-hash FILE: one line per frame with a rolling hash of every guest memory write. Two
    // runs that agree line for line did the same thing; the first line that differs is the frame
    // the divergence began (docs/differential-harness.md).
    std::string write_hash;
    // --write-log FILE and --write-log-range FROM:COUNT: every guest store in that window of the
    // write sequence, with the call site. Diff two runs' logs to name the store that differs.
    std::string write_log;
    std::uint64_t log_from = 0, log_count = 0;
    // --mask-segment: ignore the segment bits of stored pointers when hashing and logging, so a
    // return address pushed from P1 in one run and P2 in the other does not read as a divergence.
    bool mask_segment = false;
    // --audio plays the AICA's output through the host's sound device. On by default with a window,
    // since a player expects sound; --no-audio turns it off for a run that is only being measured,
    // where a device that consumes at its own rate would pace the guest.
    bool audio = false, no_audio = false;
    // --replay compares each guest function against the interpreter with the same inputs: the
    // function runs, memory is put back, the interpreter runs it again, and the two exits are
    // compared. Needs a build translated with --replay-hooks. --replay-only limits it to named
    // functions, because comparing every call is slow.
    bool replay_all = false, replay_self_check = false;
    std::string replay_only;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--config") && i + 1 < argc)
            config = argv[++i];
        else if (!std::strcmp(argv[i], "--report") && i + 1 < argc)
            report = argv[++i];
        else if (!std::strcmp(argv[i], "--stop-on-ta"))
            stop_on_ta = true;
        else if (!std::strcmp(argv[i], "--max-frames") && i + 1 < argc)
            max_frames = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--dump") && i + 1 < argc)
            dump = argv[++i];
        else if (!std::strcmp(argv[i], "--sample-file") && i + 1 < argc)
            sample_file = argv[++i];
        else if (!std::strcmp(argv[i], "--sample") && i + 1 < argc)
            sample_every = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--interpret"))
            interpret_all = true;
        else if (!std::strcmp(argv[i], "--wav") && i + 1 < argc)
            wav = argv[++i];
        else if (!std::strcmp(argv[i], "--dump-aram") && i + 1 < argc)
            dump_aram = argv[++i];
        else if (!std::strcmp(argv[i], "--dump-ta") && i + 1 < argc)
            dump_ta = argv[++i];
        else if (!std::strcmp(argv[i], "--dump-vram") && i + 1 < argc)
            dump_vram = argv[++i];
        else if (!std::strcmp(argv[i], "--no-create-vmu"))
            no_create_vmu = true;
        else if (!std::strcmp(argv[i], "--screenshot-presented"))
            shot_presented = true;
        else if (!std::strcmp(argv[i], "--present-mode") && i + 1 < argc) {
            const char* m = argv[++i];
#ifndef DREAM_WITH_RENDERER
            (void)m;  // spike patch: no renderer in this build, so --present-mode is accepted and ignored
#else
            using PM = dream::render::vk::Window::PresentMode;
            present_mode_set = true;
            if (!std::strcmp(m, "mailbox"))
                present_mode = PM::Mailbox;
            else if (!std::strcmp(m, "immediate"))
                present_mode = PM::Immediate;
            else if (!std::strcmp(m, "vsync") || !std::strcmp(m, "fifo"))
                present_mode = PM::Fifo;
            else {
                std::fprintf(stderr, "unknown present mode %s: vsync, mailbox or immediate\n", m);
                return 2;
            }
#endif
        } else if (!std::strcmp(argv[i], "--mode") && i + 1 < argc) {
            if (std::strcmp(argv[++i], "arcade") != 0) {
                std::fprintf(stderr, "Only the original arcade game is available.\n");
                return 2;
            }
        } else if (!std::strcmp(argv[i], "--launch-menu")) {
            launch_menu = true;
        } else if (!std::strcmp(argv[i], "--registrar-cuadros")) {
            // Investigacion del medidor de cuadros: CSV y resumen de golpes en logs/cuadros (sin red).
            kofxi_framedata_enable(i + 1 < argc && std::strncmp(argv[i + 1], "--", 2) != 0 ? argv[++i] : "");
        } else if (!std::strcmp(argv[i], "--verificar-replays")) {
            g_verify_replays = true;
            if (i + 1 < argc && std::strncmp(argv[i + 1], "--", 2) != 0) g_verify_dir = argv[++i];
        } else if (!std::strcmp(argv[i], "--settings") && i + 1 < argc) {
            settings_file = argv[++i];
            settings_file_set = true;
        } else if (!std::strcmp(argv[i], "--bindings") && i + 1 < argc) {
            bindings_file = argv[++i];
            bindings_file_set = true;
        } else if (!std::strcmp(argv[i], "--flash") && i + 1 < argc) {
            flash_image = argv[++i];
        } else if (!std::strcmp(argv[i], "--dump-flash") && i + 1 < argc) {
            flash_dump = argv[++i];
        } else if (!std::strcmp(argv[i], "--flash-persist")) {
            flash_persist = true;
        } else if (!std::strcmp(argv[i], "--vmu") && i + 1 < argc)
            vmu = argv[++i];
        else if (!std::strcmp(argv[i], "--dump-ta-frame") && i + 1 < argc)
            dump_ta_frame = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--dump-ta-at-frame") && i + 1 < argc)
            dump_ta_at_frame = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--press") && i + 1 < argc)
            presses = argv[++i];
        else if (!std::strcmp(argv[i], "--max-seconds") && i + 1 < argc)
            max_seconds = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--smooth-present"))
            smooth_present = true;
        else if (!std::strcmp(argv[i], "--window"))
            window_mode = true;
        else if (!std::strcmp(argv[i], "--validation"))
            validation = true;
        else if (!std::strcmp(argv[i], "--unthrottled"))
            unthrottled = true;
        else if (!std::strcmp(argv[i], "--framebuffer-writeback"))
            writeback = true;
        else if (!std::strcmp(argv[i], "--fps"))
            start_with_fps = true;
        else if (!std::strcmp(argv[i], "--suggest-config") && i + 1 < argc)
            suggest_config = argv[++i];
        else if (!std::strcmp(argv[i], "--screenshot-at") && i + 1 < argc)
            screenshot_at = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--capture-at") && i + 1 < argc)
            capture_at = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--rtc-seed") && i + 1 < argc)
            rtc_seed = std::strtoull(argv[++i], nullptr, 0);
        else if (!std::strcmp(argv[i], "--write-hash") && i + 1 < argc)
            write_hash = argv[++i];
        else if (!std::strcmp(argv[i], "--write-log") && i + 1 < argc)
            write_log = argv[++i];
        else if (!std::strcmp(argv[i], "--mask-segment"))
            mask_segment = true;
        else if (!std::strcmp(argv[i], "--audio"))
            audio = true;
        else if (!std::strcmp(argv[i], "--no-audio"))
            no_audio = true;
        else if (!std::strcmp(argv[i], "--aica-profile"))
            aica_profile = true;
        else if (!std::strcmp(argv[i], "--replay"))
            replay_all = true;
        else if (!std::strcmp(argv[i], "--replay-self-check"))
            replay_self_check = true;
        else if (!std::strcmp(argv[i], "--replay-only") && i + 1 < argc)
            replay_only = argv[++i];
        else if (!std::strcmp(argv[i], "--write-log-range") && i + 1 < argc) {
            const char* spec = argv[++i];
            log_from = std::strtoull(spec, nullptr, 0);
            if (const char* colon = std::strchr(spec, ':'))
                log_count = std::strtoull(colon + 1, nullptr, 0);
        } else if (!std::strcmp(argv[i], "--scale") && i + 1 < argc) {
            scale = static_cast<unsigned>(std::strtoul(argv[++i], nullptr, 0));
            scale_set = true;
        }
        else if (!std::strcmp(argv[i], "--help") || !std::strcmp(argv[i], "-h")) {
            usage(argv[0], stdout);
            return 0;
        } else {
            std::fprintf(stderr, "unknown option: %s\n\n", argv[i]);
            usage(argv[0], stderr);
            return 2;
        }
    }
#ifdef DREAM_WITH_RENDERER
#ifdef KOFXI_WINDOWS_UI
    if (!settings_file_set && !config.empty()) settings_file = config;
    else
#endif
    if (!settings_file_set) settings_file = default_settings_path();
    dream::render::SystemSettings boot_settings = load_settings(settings_file);
    // A/B switch for captures and one-off runs. The settings file keeps the persistent choice;
    // these only override this launch. Both force nearest-neighbour in the host sampler, never a
    // guest-code change.
    if (const char* textures = std::getenv("KOFXI_TEXTURES")) {
        if (std::strcmp(textures, "point") == 0) boot_settings.bilinear = false;
        else if (std::strcmp(textures, "bilinear") == 0) boot_settings.bilinear = true;
    }
    if (std::getenv("KOFXI_POINT_TEXTURES")) boot_settings.bilinear = false;
    apply_cheats_from_settings(boot_settings);
    ra_auto::new_session(boot_settings.run_ahead);
    // GPU elegida en SYSTEM (equipos con dos GPU). La variable KOFXI_GPU, si existe, gana.
    if (boot_settings.gpu != 0 && !std::getenv("KOFXI_GPU")) {
        const char* gpu = boot_settings.gpu == 1 ? "integrada" : "dedicada";
#ifdef _WIN32
        _putenv_s("KOFXI_GPU", gpu);
#else
        setenv("KOFXI_GPU", gpu, 1);
#endif
    }
    g_master_volume = std::min(boot_settings.master_volume, 10u);
    // An explicit flag wins over the file: the file is for a player, the flag for a measurement.
    if (!scale_set)
        scale = boot_settings.scale;
    if (!present_mode_set)
        present_mode = present_mode_from(boot_settings.present);
    if (!start_with_fps)
        start_with_fps = boot_settings.show_fps;
#else
    (void)settings_file;
    (void)settings_file_set;
    (void)scale_set;
    if (launch_menu) {
        std::fprintf(stderr, "--launch-menu requires a renderer build and --window\n");
        return 2;
    }
#endif
    if (launch_menu && !window_mode) {
        std::fprintf(stderr, "--launch-menu requires --window\n");
        return 2;
    }
    const bool diagnostic_mode = std::getenv("KOFXI_VERSUS_SPEC") ||
        std::getenv("KOFXI_ARCADE_CAPTURE_DIR") || std::getenv("KOFXI_ARCADE_REPLAY_INPUTS");
    if (diagnostic_mode && launch_menu) {
        std::fprintf(stderr, "--launch-menu cannot override a diagnostic scenario\n");
        return 2;
    }
    if (config.empty()) {
        std::fprintf(stderr, "--config is required\n");
        return 2;
    }
    if (scale < 1 || scale > 4) {
        std::fprintf(stderr, "--scale must be 1 to 4\n");
        return 2;
    }
#ifndef DREAM_WITH_RENDERER
    if (window_mode) {
        std::fprintf(stderr,
                     "this build has no renderer: configure with -DDREAM_RENDERER=ON and make sure "
                     "Vulkan, SDL3 and glslc are found\n");
        return 2;
    }
    (void)validation;
    (void)unthrottled;
    (void)writeback;
#endif
    dream::translator::GameConfig cfg;
    std::string err;
    if (!dream::translator::load_game_config(config, cfg, err)) {
        std::fprintf(stderr, "%s\n", err.c_str());
        return 2;
    }
    std::unique_ptr<dream::gdrom::Disc> disc;
    if (cfg.disc_image) {
        disc = dream::gdrom::open_disc(*cfg.disc_image, err);
        if (!disc) {
            std::fprintf(stderr, "disc: %s\n", err.c_str());
            return 2;
        }
    }
    std::ifstream in(cfg.binary_path, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "cannot read %s\n", cfg.binary_path.string().c_str());
        return 2;
    }
    std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    dream::System sys;
    dream::hle::Bios bios(sys);
    bios.attach_disc(disc.get());
    // Keep an explicit Atomiswave SRAM image across Dreamcast BIOS initialisation.
    // Flycast SRAM can lack a Dreamcast factory header while holding valid KOF XI records.
    std::vector<char> supplied_flash;
    // En red los dos lados tienen que arrancar con la misma flash de consola: la de la carpeta de la
    // sesion (KOFXI_SAVE_DIR, la copia del anfitrion), sin importar que --flash traiga la linea de
    // ordenes, y nunca se escribe de vuelta (ni --flash-persist ni --dump-flash).
    if (const char* net = std::getenv("KOFXI_NET"); net && *net) {
        flash_persist = false;
        flash_dump.clear();
        if (const char* dir = std::getenv("KOFXI_SAVE_DIR"); dir && *dir) {
            const std::string session_flash = std::string(dir) + "/console.bin";
            std::error_code ec;
            if (std::filesystem::is_regular_file(session_flash, ec)) flash_image = session_flash;
        }
        std::fprintf(stderr, "kofxi red: flash de consola %s\n",
                     flash_image.empty() ? "(ninguna)" : flash_image.c_str());
#ifdef _WIN32
        _putenv_s("KOFXI_NET_FLASH", flash_image.empty() ? "(ninguna)" : flash_image.c_str());
#else
        setenv("KOFXI_NET_FLASH", flash_image.empty() ? "(ninguna)" : flash_image.c_str(), 1);
#endif
    }
    if (!flash_image.empty()) {
        std::ifstream f(flash_image, std::ios::binary);
        supplied_flash.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        if (f.bad() || supplied_flash.size() != dream::hle::Flash::kSize) {
            std::fprintf(stderr, "--flash %s: expected %u bytes, got %zu\n", flash_image.c_str(),
                         dream::hle::Flash::kSize, supplied_flash.size());
            return 2;
        }
        std::memcpy(sys.memory.flash(), supplied_flash.data(), supplied_flash.size());
        std::printf("flash: loaded %s\n", flash_image.c_str());
    }
    // The console's locale, before setup_boot() installs and may synthesise a flash. The disc's
    // region is the only evidence here of which console the title was sold for, and a title that
    // reads the factory partition should not be told it is running on a Japanese machine because
    // that happened to be the hardcoded default.
    const auto region = dream::hle::region_from_name(cfg.region);
    bios.set_locale(dream::hle::Language::English, region, dream::hle::broadcast_for(region));
    sys.install();
    bios.setup_boot(cfg.entry);
    if (!supplied_flash.empty())
        std::memcpy(sys.memory.flash(), supplied_flash.data(), supplied_flash.size());
    const std::vector<std::uint8_t> ipbin(sys.memory.ram() + 0x8000, sys.memory.ram() + 0x10000);
    std::memcpy(sys.memory.ram() + (cfg.load_address & (dream::mem::DcMemory::kRamSize - 1)),
                bytes.data(), bytes.size());
    // PowerVR core: register block and TA FIFO (headless: lists are parsed and counted, nothing
    // drawn).
    dream::pvr::Core pvr(sys.sched, sys.holly, sys.spg, sys.memory);
    sys.memory.map_mmio(dream::pvr::Core::kRegBase, dream::pvr::Core::kRegEnd, &pvr);
    sys.memory.map_mmio(dream::pvr::Core::kFifoBase, dream::pvr::Core::kFifoEnd, &pvr);
    // The hook fires before the chunk is parsed, so `ta.chunks` is still zero when the stop
    // throws; the success check below has to read this flag rather than the counter.
    bool reached_ta = false;
    if (stop_on_ta)
        pvr.on_first_ta_data = [&] {
            reached_ta = true;
            throw StopRun{"first TA FIFO data"};
        };
    // --dump-ta: capture one render's parameter stream for the renderer's tests. By default the
    // first substantial one is taken, since the earliest renders are often near-empty.
    if (!dump_ta.empty() || dump_ta_at_frame) {
        std::uint64_t seen = 0;
        bool vram_written = false;
        // A one-shot capture has to stop capturing, not merely forget where to write. Clearing
        // dump_ta alone left every later render falling through to the numbered branch below with
        // an empty stem, which writes ".000", ".001" and so on into the working directory: 64
        // hidden files for asking for one.
        bool one_shot_done = false;
        pvr.on_render = [&, seen, vram_written,
                         one_shot_done](const std::vector<std::uint32_t>& stream) mutable {
            if (one_shot_done)
                return;
            ++seen;
            // The "substantial" filter skips the near-empty renders a boot starts with, but a
            // caller who names a render by number means that one: a simple screen can be small,
            // and silently declining to capture it looks like the render never happened.
            const bool substantial = stream.size() > 8 * 64;
            if (!substantial && !dump_ta_frame && !dump_ta_at_frame)
                return;
            if (dump_ta_at_frame && sys.spg.frames() < dump_ta_at_frame)
                return;
            // --dump-ta-frame N captures that render alone; without it the first sixteen
            // substantial renders are written as FILE.000, FILE.001 and so on, so a bring-up can
            // look for the one that holds the scene.
            char name[512];
            if (dump_ta_at_frame) {
                std::snprintf(name, sizeof name, "%s", dump_ta.c_str());
            } else if (dump_ta_frame) {
                if (seen != dump_ta_frame)
                    return;
                std::snprintf(name, sizeof name, "%s", dump_ta.c_str());
            } else {
                static unsigned written = 0;
                if (written >= 64)
                    return;
                std::snprintf(name, sizeof name, "%s.%03u", dump_ta.c_str(), written++);
            }
            if (FILE* f = std::fopen(name, "wb")) {
                std::fwrite(stream.data(), 4, stream.size(), f);
                std::fclose(f);
                // The frame number as well as the render index: a visual fault is noticed at a
                // moment in the run, and without it there is no way to say which capture is the
                // screen being looked at.
                std::printf(
                    "wrote %s: render %llu at frame %llu, %zu parameter words (%zu chunks)\n", name,
                    static_cast<unsigned long long>(seen),
                    static_cast<unsigned long long>(sys.spg.frames()), stream.size(),
                    stream.size() / 8);
            }
            // Video memory belongs to the same moment as the display list: a texture a capture
            // refers to may be overwritten seconds later, and a dump taken at the end of the run
            // then decodes as noise. Written beside the first capture.
            if (!dump_vram.empty() && !vram_written) {
                vram_written = true;
                const std::string vpath = std::string(name) + ".vram";
                if (FILE* f = std::fopen(vpath.c_str(), "wb")) {
                    std::fwrite(sys.memory.vram(), 1, dream::mem::DcMemory::kVramSize, f);
                    std::fclose(f);
                }
                if (FILE* f = std::fopen((vpath + ".regs").c_str(), "wb")) {
                    for (std::uint32_t off = 0; off < 0x2000; off += 4) {
                        const std::uint32_t word = pvr.reg(off);
                        std::fwrite(&word, 4, 1, f);
                    }
                    std::fclose(f);
                }
                std::printf("wrote %s: video memory as it was for that render\n", vpath.c_str());
            }
            if (dump_ta_frame || dump_ta_at_frame)
                one_shot_done = true;
        };
    }
    // SH-4 DMAC and the Holly system block: channel-2 DMA is how Kamui submits display lists and
    // textures. The other system-bus DMA blocks (G1 at 0x005F7400, G2 at 0x005F7800, PVR DMA at
    // 0x005F7C00) are stored registers until WP2.5 (AICA DMA) needs them.
    dream::sh4::Dmac dmac(sys.memory);
    dream::holly::SysBlock sysblock(dmac, sys.holly, sys.memory, pvr);
    sys.memory.map_p4(dream::sh4::Dmac::kBase, dream::sh4::Dmac::kEnd, &dmac);
    sys.memory.map_mmio(dream::holly::SysBlock::kBase, dream::holly::SysBlock::kEnd, &sysblock);
    // Guardar la flash: --dump-flash manda; si no, --flash-persist la devuelve al archivo cargado.
    save_flash = [&] {
        const std::string target = !flash_dump.empty() ? flash_dump : (flash_persist ? flash_image : std::string());
        if (target.empty()) return;
        std::ofstream o(target, std::ios::binary);
        // Durante una repeticion (fase 11) la memoria es la de la pelea grabada: se guarda la propia.
        const auto& backup = kofxi_replay_flash_backup();
        if (backup.size() == dream::hle::Flash::kSize)
            o.write(reinterpret_cast<const char*>(backup.data()), static_cast<std::streamsize>(backup.size()));
        else
            o.write(reinterpret_cast<const char*>(sys.memory.flash()), dream::hle::Flash::kSize);
        std::fprintf(stderr, "kofxi flash: guardada en %s\n", target.c_str());
    };
    kofxi::set_before_restart(save_flash);
    // El juego pide un reinicio del sistema escribiendo la clave en SB_SFRES (sale del test menu, BACKUP
    // CLEAR...). Sin este gancho se ignoraba y la pantalla se quedaba colgada esperando.
    sysblock.on_soft_reset = [&sys] {
        std::fprintf(stderr, "kofxi: el juego pidio un reinicio del sistema (SB_SFRES); reiniciando\n");
        if (!kofxi::restart_game(sys.spg.frames()))
            std::fprintf(stderr, "kofxi: no se pudo reiniciar; el juego sigue en espera\n");
    };
    dream::holly::G2Dma g2(sys.sched, sys.holly, sys.memory);
    kofxi_register_devices(sys);  // KOF XI: AW cartridge + G1 GD-DMA, mapped before the G1 stub
    dream::mem::RegisterFile g1(0x005F7400u, 0x100 / 4), pvrdma(0x005F7C00u, 0x100 / 4),
        dma_triggers(0x005F6940u, 0x20 / 4);
    sys.memory.map_mmio(0x005F6940u, 0x005F6960u, &dma_triggers);  // SB_PDTNRM .. SB_G2DTEXT
    if (!std::getenv("DREAM_NO_G1_STUB"))  // unset the stub to see the G1 registers a title touches
        sys.memory.map_mmio(0x005F7400u, 0x005F7500u, &g1);
    sys.memory.map_mmio(dream::holly::G2Dma::kBase, dream::holly::G2Dma::kEnd, &g2);
    sys.memory.map_mmio(0x005F7C00u, 0x005F7D00u, &pvrdma);
    // On-chip modules the startup code programs but the runtime does not model yet: stored so the
    // writes neither fault nor abort (BSC, UBC, CPG/WDT, on-chip RTC), plus the serial port and
    // the cache address/data arrays, which cache-maintenance loops write.
    dream::mem::RegisterFile bsc(0xFF800000u, 0x50 / 4), ubc(0xFF200000u, 0x24 / 4),
        cpg(0xFFC00000u, 0x10 / 4), rtc(0xFFC80000u, 0x40 / 4);
    dream::mem::NullRegion cache_arrays;
    SerialCapture scif;
    sys.memory.map_p4(0xF0000000u, 0xF8000000u, &cache_arrays);
    sys.memory.map_p4(0xFF800000u, 0xFF800050u, &bsc);
    sys.memory.map_p4(0xFF200000u, 0xFF200024u, &ubc);
    sys.memory.map_p4(0xFFC00000u, 0xFFC00010u, &cpg);
    sys.memory.map_p4(0xFFC80000u, 0xFFC80040u, &rtc);
    sys.memory.map_p4(0xFFE80000u, 0xFFE80028u, &scif);
    // Maple bus with a standard controller in port A (no buttons pressed); VBlank-triggered
    // transfers come from the SPG.
    dream::maple::Bus maple(sys.sched, sys.holly, sys.memory);
    auto pad = std::make_unique<dream::maple::Controller>();
    dream::maple::Controller* pad_ptr = pad.get();
    // A memory card in the controller's first expansion slot, where the hardware puts one.
    dream::maple::MemoryCard* card_ptr = nullptr;
    if (!vmu.empty()) {
        auto card = std::make_unique<dream::maple::MemoryCard>();
        switch (card->load(vmu)) {
            case dream::maple::CardStatus::Ok:
                std::printf("memory card %s: %s\n", vmu.c_str(),
                            card->formatted() ? "formatted" : "present but not formatted");
                break;
            case dream::maple::CardStatus::Missing:
                // Made only when nothing is there. Titles do not all offer to format a blank card
                // -- Crazy Taxi reads the system block, finds no marker and simply refuses to save
                // -- so an empty file would be no better than none.
                if (no_create_vmu) {
                    std::fprintf(stderr,
                                 "no memory card at %s (drop --no-create-vmu to make one)\n",
                                 vmu.c_str());
                    return 2;
                }
                card->format();
                if (!card->save_as(vmu)) {
                    std::fprintf(stderr, "cannot create a memory card at %s\n", vmu.c_str());
                    return 2;
                }
                std::printf("memory card %s: created, formatted and empty\n", vmu.c_str());
                break;
            case dream::maple::CardStatus::WrongSize:
                // Never overwritten. save() rewrites the whole 128 KB after every block write, so
                // adopting a file that is not a card destroys it the moment the title saves.
                std::fprintf(stderr,
                             "%s is not a memory card image: a card is exactly %zu bytes.\n"
                             "Refusing to touch it. Point --vmu at a card, or at a path that does "
                             "not exist yet and one will be made.\n",
                             vmu.c_str(), dream::maple::MemoryCard::kImageSize);
                return 2;
            case dream::maple::CardStatus::Unreadable:
                std::fprintf(stderr, "cannot read the memory card image %s\n", vmu.c_str());
                return 2;
        }
        card_ptr = card.get();
        maple.attach_expansion(0, 0, std::move(card));
    }
    kofxi_attach_input(sys, maple, std::move(pad));  // KOF XI: AW pads + board registers
    sys.memory.map_mmio(dream::maple::Bus::kBase, dream::maple::Bus::kEnd, &maple);
    // Scripted controller presses (--press start@120,a@300): each is held for 8 frames.
    std::vector<std::pair<std::uint64_t, std::uint16_t>> scripted;
    {
        static const struct {
            const char* name;
            std::uint16_t bit;
        } kNames[] = {{"c", dream::maple::kC},       {"b", dream::maple::kB},
                      {"a", dream::maple::kA},       {"start", dream::maple::kStart},
                      {"up", dream::maple::kUp},     {"down", dream::maple::kDown},
                      {"left", dream::maple::kLeft}, {"right", dream::maple::kRight},
                      {"z", dream::maple::kZ},       {"y", dream::maple::kY},
                      {"x", dream::maple::kX},       {"lp", dream::maple::kA},
                      {"hp", dream::maple::kB},      {"blowback", dream::maple::kC},
                      {"lk", dream::maple::kX},      {"hk", dream::maple::kY},
                      {"coin", dream::maple::kD},
                      {"service", 1u << 12},         {"test", 1u << 13}};  // KOF XI: nombres canonicos
        std::string rest = presses;
        while (!rest.empty()) {
            const std::size_t comma = rest.find(',');
            std::string one = rest.substr(0, comma);
            rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
            const std::size_t at = one.find('@');
            if (at == std::string::npos)
                continue;
            const std::string name = one.substr(0, at);
            const std::uint64_t frame = std::strtoull(one.c_str() + at + 1, nullptr, 0);
            for (const auto& n : kNames)
                if (name == n.name)
                    scripted.push_back({frame, n.bit});
        }
    }
    if (kofxi_versus_active()) {
        auto previous = std::move(pvr.on_render);
        pvr.on_render = [&, previous](const std::vector<std::uint32_t>& stream) {
            if (previous) previous(stream);
            kofxi_versus_capture(sys, stream, pvr.reg_block());
        };
    }
    sys.spg.on_vblank_out = [&] {
        const bool resim = kofxi_rollback_resimulating();
        if (!resim) {  // el CSV de tiempos muestra cuadros reales, con el costo del rollback incluido
            kofxi_host_sample_frame(sys.spg.frames());
            kofxi_host_frame_time(sys.spg.frames(), sys.ctx.cycles);
        }
        kofxi_state_hash_vblank(sys);
        kofxi_direct_entry_vblank(sys);
        // La página CHEATS escribe aquí, al final del frame, sin añadir eventos al scheduler.
        kofxi::apply_cheats(sys);
        if (kofxi_versus_active()) {
            bool stop = kofxi_versus_tick(sys, pad_ptr->state);
            if (stop) throw StopRun{"versus scenario ended"};
        }
        if (!kofxi_versus_active() && !scripted.empty()) {
            const std::uint64_t f = sys.spg.frames();
            std::uint16_t held = 0;
            for (const auto& [start, bit] : scripted)
                if (f >= start && f < start + 8)
                    held |= bit;
            pad_ptr->state.buttons = static_cast<std::uint16_t>(0xFFFFu & ~held);
        }
        maple.vblank();
    };
#ifdef DREAM_WITH_RENDERER
    // --window: the renderer, the offscreen target and the window, hung off the same two hooks the
    // headless run uses. Both hooks may already be taken (--dump-ta captures renders, the scripted
    // presses run at vblank), so each is chained rather than replaced.
    std::unique_ptr<Live>& live = keep.live;
    struct LiveDetach {
        std::unique_ptr<Live>& l;
        ~LiveDetach() { if (l) l->detach(); }
    } live_detach{live};
    const bool reuse_window = window_mode && live != nullptr;
    if (reuse_window) {
        live->rebind(sys.memory, pvr);
        live->settings_dirty = false;
        live->system.close(false);  // el menu que pidio el reinicio no debe quedar abierto sobre el juego nuevo
        std::printf("window: reiniciando el juego en la misma ventana\n");
    }
    if (window_mode) {
      if (!reuse_window) {  // primera sesion: se crea la ventana; al reiniciar el juego se reutiliza
        live = std::make_unique<Live>(sys.memory, pvr);
#ifdef KOFXI_WINDOWS_UI
        live->display_profile = std::filesystem::u8path(config);
        live->display = kofxi::desktop::read_display(live->display_profile);
        // OVERLAY del menu SYSTEM: si ya se guardo, manda sobre mostrar_overlay del perfil.
        if (boot_settings.overlay_set) live->display.overlay_enabled = boot_settings.overlay;
        boot_settings.overlay = live->display.overlay_enabled;
#endif
        live->writeback = writeback;
        live->show_fps = start_with_fps;
#ifdef DREAM_WITH_RENDERER
        live->settings = boot_settings;
        live->settings_path = settings_file;
        live->applied_present = boot_settings.present;
#endif
        live->shot_presented = shot_presented;
        live->window.set_present_mode(present_mode);
        live->screenshot_at = screenshot_at;
        live->capture_at = capture_at;
        // The window names the title being run. The config is the only place that name is written
        // down for a human, and a config without one still gets a window with a name on it.
        if (!live->start(
                scale, validation, smooth_present,
                cfg.title.empty() ? std::string("KOF XI") : cfg.title)) {  // 9.13: solo el juego, como en el port PS2
            std::fprintf(stderr, "window: %s\n", live->error.c_str());
            return 2;
        }
        // After the window, because resolving a binding's name to a code needs SDL initialised.
        live->bindings_path =
            bindings_file_set ? bindings_file :
#ifdef KOFXI_WINDOWS_UI
            config;
#else
            dream::render::vk::default_bindings_path();
#endif
        live->load_bindings();
        // Stop before the first guest instruction. A launcher is not a savestate and does not
        // write a guessed scene PC. Timed diagnostic runs never open it implicitly.
        if (launch_menu) {
            live->pixels.assign(640 * 480, 0xFF202020u);
            live->shown.width = 640;
            live->shown.height = 480;
            live->have_frame = true;
            live->system.open(live->settings, true);
            live->window.set_escape_quits(false);
            // Test hook: a scripted walk over the launcher, so the menu can be exercised without a
            // physical keyboard. Syntax: "down@1,right@2,enter@4", one step per presented frame.
            struct MenuStep { unsigned at; std::string action; };
            std::vector<MenuStep> menu_script;
            if (const char* script = std::getenv("KOFXI_MENU_SCRIPT")) {
                std::string rest = script;
                while (!rest.empty()) {
                    const auto comma = rest.find(',');
                    const std::string one = rest.substr(0, comma);
                    rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
                    const auto at = one.find('@');
                    if (at == std::string::npos)
                        continue;
                    const std::string action = one.substr(0, at);
                    const auto step = static_cast<unsigned>(
                        std::strtoul(one.c_str() + at + 1, nullptr, 0));
                    menu_script.push_back({step, action});
                }
            }
            try {
                unsigned step = 0;
                while (live->system.is_open()) {
                    for (const auto& entry : menu_script) {
                        if (entry.at != step)
                            continue;
                        const std::string& action = entry.action;
                        if (action == "up") live->system.move(-1);
                        else if (action == "down") live->system.move(1);
                        else if (action == "left") live->apply_display_action(live->system.adjust(-1));
                        else if (action == "right") live->apply_display_action(live->system.adjust(1));
                        else if (action == "enter" || action == "start") {
                            const auto result = live->system.activate();
                            live->apply_display_action(result);
                            if (result == dream::render::SystemMenu::Action::Controllers) {
                                live->open_menu();
                            } else if (result == dream::render::SystemMenu::Action::Launch) {
                                live->settings = live->system.settings();
                                live->settings_dirty = true;
                                live->save_settings_if_dirty();
                                live->system.close();
                            } else if (result == dream::render::SystemMenu::Action::Close) {
                                live->system.close();
                            } else if (result == dream::render::SystemMenu::Action::Exit) {
                                return 0;
                            }
                        }
                    }
                    if (!live->present(0, 0)) return 0;
                    std::this_thread::sleep_for(std::chrono::milliseconds(8));
                    ++step;
                }
            } catch (const StopRun&) { return 0; }
        }
      }  // !reuse_window
#ifdef KOFXI_WINDOWS_UI
        std::printf("F1 / Select+RB: menu. Select: ficha. F11 / Alt+Enter: pantalla completa. F2 aspecto, F3 historial, "
                    "F5/F8 punto, F6 medidor, F7 cajas, F10 pausa, F12 un cuadro, Impr Pant: captura.\n");
#else
        std::printf("F2 opens the main menu: Controllers, System, Cheats\n");
#endif
        auto previous_render = std::move(pvr.on_render);
        pvr.on_render = [&live, &pvr, previous_render](const std::vector<std::uint32_t>& stream) {
            if (previous_render)
                previous_render(stream);
            kofxi_lagtest_render(stream, pvr.reg_block());
            const int ra = kofxi_runahead_render_mode();
            if (ra < 0 ? !kofxi_rollback_resimulating() : ra > 0) {
                const auto t0 = std::chrono::steady_clock::now();
                live->render(stream);
                kofxi_prof_add(kProfRender, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count());
            }
        };
        // Real time, so the title runs at the speed it was written for. The guest clock is the
        // reference: sleep only while ahead of it, never speed anything up to catch up, because a
        // frame that took too long is gone and pretending otherwise makes the audio stutter.
        const auto started = std::chrono::steady_clock::now();
        // Wall-clock time the guest was stopped for, which the pacing below owes back. Without it
        // the run would sprint to catch up the moment the binding screen closed.
        // Va DENTRO de la lambda (captura por valor, mutable): antes se capturaba por referencia una
        // variable de este bloque, que termina antes de que el juego corra. La lambda leia y escribia
        // un hueco de la pila que despues ocupa el audio (Sink): escribia sobre su primer campo y, al
        // cambiar ese campo en la base 9, leia un valor enorme y dejaba de esperar entre cuadros
        // (2.7x en una pantalla de 165 Hz).
        auto paused_for = std::chrono::steady_clock::duration::zero();
        // Mientras la red espera (conectando o al rival), la ventana sigue presentando y atendiendo
        // eventos; cerrarla termina la corrida como siempre.
        kofxi_net_set_host_wait([&live, &sys]() {
            if (!live->present(sys.spg.frames(), sys.ctx.cycles))
                throw StopRun{"the window was closed"};
        });
        auto previous_vblank = std::move(sys.spg.on_vblank_out);
        sys.spg.on_vblank_out = [&, previous_vblank, started, paused_for]() mutable {
            // Re-simulacion del rollback: solo lo que afecta al juego (guion de botones, trucos,
            // maple), sin esperar, presentar ni leer los controles en vivo.
            if (kofxi_rollback_resimulating()) {
                if (previous_vblank) previous_vblank();
                // Run-ahead: el ultimo cuadro adelantado se presenta aqui (es lo que se ve).
                if (kofxi_runahead_take_present()) live->present_draw(sys.spg.frames());
                return;
            }
            // Run-ahead: el cuadro real no se presenta (la imagen sale de la rafaga adelantada, despues de
            // leer los controles); se espera el ritmo y se leen los controles igual que en LOW.
            const bool run_ahead = kofxi_runahead_active() && !unthrottled;
            // Baja latencia (fase 9.5): el cuadro que el juego acaba de terminar se muestra ya, no despues
            // de la espera del ritmo; asi la imagen sale unos 10 ms antes. Los controles se leen despues
            // de la espera, justo antes del cuadro siguiente, como antes.
            const bool low_latency = (live->settings.low_latency || run_ahead) && !unthrottled;
            // Fase 10.5: si el juego no llego a su cuadro (sin rafaga), este vblank se muestra como sin
            // run-ahead; si no, la pantalla se congelaba en cargas y transiciones.
            const bool ra_fallback = run_ahead && kofxi_runahead_real_vblank();
            // Repeticion a x2/x4 o saltando al round siguiente (fase 11): no se presentan todos los cuadros.
            const bool draw_now = kofxi_replay_should_present(sys.spg.frames());
            if (low_latency && (!run_ahead || ra_fallback) && draw_now) {
                const auto t0 = std::chrono::steady_clock::now();
                live->present_draw(sys.spg.frames());
                kofxi_prof_add(kProfPresent, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count());
            }
            // Red: si vamos adelantados al rival, GekkoNet pide cuadros algo mas largos.
            if (const long long debt = kofxi_net_take_pace_debt_ns(); debt > 0)
                paused_for += std::chrono::nanoseconds(debt);
            // Repeticion a x2/x4 (fase 11): cada cuadro del juego cuenta la mitad o un cuarto del tiempo;
            // saltando al round siguiente, nada (sin freno).
            {
                static std::uint64_t replay_prev_cycles = 0;
                const unsigned rs = kofxi_replay_speed_now();
                if (rs != 1 && replay_prev_cycles && sys.ctx.cycles > replay_prev_cycles) {
                    const double dt = static_cast<double>(sys.ctx.cycles - replay_prev_cycles) / 200e6;
                    const double cut = rs == 0 ? dt : dt * (1.0 - 1.0 / rs);
                    paused_for -= std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                        std::chrono::duration<double>(cut));
                }
                replay_prev_cycles = sys.ctx.cycles;
            }
            // 9.13: TRAINING > SPEED (75/50/25 %), sin red y fuera de las repeticiones: cada cuadro dura mas.
            {
                static std::uint64_t speed_prev_cycles = 0;
                KofxiNetStatus speed_net;
                const unsigned pct = (kofxi_net_status(speed_net) || kofxi_replay_playing())
                                         ? 100u : std::clamp(live->settings.speed, 25u, 100u);
                if (pct < 100 && speed_prev_cycles && sys.ctx.cycles > speed_prev_cycles) {
                    const double dt = static_cast<double>(sys.ctx.cycles - speed_prev_cycles) / 200e6;
                    paused_for += std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                        std::chrono::duration<double>(dt * (100.0 / pct - 1.0)));
                }
                speed_prev_cycles = sys.ctx.cycles;
#ifdef DREAM_WITH_AUDIO
                static unsigned speed_applied = 100;
                if (g_live_sink && pct != speed_applied) {
                    g_live_sink->set_speed(pct / 100.0);
                    speed_applied = pct;
                    std::printf("training: velocidad %u%%\n", pct);
                }
#endif
            }
            // Wait before polling SDL, so the next guest frame receives fresh input.
            if (!unthrottled) {
                const auto guest =
                    std::chrono::duration<double>(static_cast<double>(sys.ctx.cycles) / 200e6);
                const auto target =
                    started + paused_for +
                    std::chrono::duration_cast<std::chrono::steady_clock::duration>(guest);
                const auto now = std::chrono::steady_clock::now();
                // Red: el arranque hasta la seleccion va a toda velocidad; el ritmo se rehace en cada
                // cuadro para que, al terminar, no quede adelantado y se ponga a esperar.
                if (kofxi_net_fast_forward()) {
                    paused_for += now - target;
                } else
                // A long host stall (first shader creation, a debugger, a blocking read) leaves the
                // guest behind its own clock. Sleeping cannot fix that, and running flat out to
                // catch up produces frames and audio samples in a burst the device cannot consume:
                // measured, a 1 s startup stall led to 38 400 dropped audio samples. Accept the
                // lost time and rebase the pace from now instead. Short overshoots still sleep.
                if (now > target + std::chrono::milliseconds(100)) {
                    paused_for += now - target;
                } else if (target > now && target - now < std::chrono::seconds(1)) {
                    const auto want = target - now;
                    std::this_thread::sleep_for(want);
                    if (!kofxi_net_fast_forward())
                        kofxi_prof_sleep(std::chrono::duration<double, std::milli>(want).count(),
                                         std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - now).count());
                } else if (target > now) {
                    // El reloj del juego salto hacia adelante (se cargo el estado de arranque de la
                    // red: ~50 s de juego en un instante). Antes no se esperaba nunca y el juego
                    // corria sin freno; el anfitrion quedaba 8 cuadros adelantado y esperando al
                    // rival todo el rato (etapa 3h). Se rehace el ritmo desde ahora.
                    paused_for -= target - now;
                }
                // Run-ahead: trabajo de este cuadro (rafaga + cuadro real + ventana), desde que termino la
                // espera anterior hasta antes de esta. Mide si el PC alcanza sin confundir un tiron
                // suelto con falta de potencia (6d: un solo tiron bajaba el nivel).
                // (sin run-ahead tambien se mide: queda como referencia en el resumen final)
                static std::chrono::steady_clock::time_point ra_wake{};
                // El arranque de la red a toda velocidad no cuenta (antes inflaba "sobre 16 ms" con ~150 cuadros).
                if (ra_wake != std::chrono::steady_clock::time_point{} && !kofxi_net_fast_forward()) {
                    kofxi_runahead_tick(std::chrono::duration<double, std::milli>(now - ra_wake).count());
                    ra_auto::tick(std::chrono::duration<double, std::milli>(now - ra_wake).count());  // 0.9.23
                    kofxi_prof_frame(sys.spg.frames(), std::chrono::duration<double, std::milli>(now - ra_wake).count());
                }
                ra_wake = std::chrono::steady_clock::now();
            }
            {
                const auto t0 = std::chrono::steady_clock::now();
                if (!(low_latency || !draw_now ? live->present_poll(sys.spg.frames(), sys.ctx.cycles)
                                               : live->present(sys.spg.frames(), sys.ctx.cycles)))
                    throw StopRun{"the window was closed"};
                kofxi_prof_add(kProfPresent, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count());
            }
            // The binding screen stops the guest rather than drawing over a running one: nobody
            // rebinds a control mid-corner, and a control being captured cannot also be played.
            // The window keeps presenting, so the screen still draws and still answers the player.
            // En red el juego no se pausa (el otro lado quedaria esperando): el menu se dibuja
            // encima y la entrada local queda suelta mientras esta abierto (mas abajo).
            KofxiNetStatus net_now;
            const bool net_running = kofxi_net_status(net_now);
            if (net_running) kofxi_net_host_flags((live->menu.is_open() || live->system.is_open()) ? 4u : 0u);
            if (!net_running && (live->menu.is_open() || live->system.is_open())) {
                const auto paused_at = std::chrono::steady_clock::now();
                while (live->menu.is_open() || live->system.is_open()) {
                    if (!live->present(sys.spg.frames(), sys.ctx.cycles))
                        throw StopRun{"the window was closed"};
                    // Enough to keep the screen responsive without spinning a core on a still
                    // picture; the guest clock is not advancing, so there is nothing to keep up
                    // with.
                    std::this_thread::sleep_for(std::chrono::milliseconds(8));
                }
                paused_for += std::chrono::steady_clock::now() - paused_at;
            }
            // Repeticion en pausa (fase 11): el juego no avanza; la ventana sigue respondiendo. Un paso
            // deja pasar un cuadro.
            if (!net_running && kofxi_replay_playing()) {
                const auto paused_at = std::chrono::steady_clock::now();
                bool waited = false;
                while (kofxi_replay_hold_vblank()) {
                    waited = true;
                    if (!live->present(sys.spg.frames(), sys.ctx.cycles))
                        throw StopRun{"the window was closed"};
                    std::this_thread::sleep_for(std::chrono::milliseconds(8));
                }
                if (waited) paused_for += std::chrono::steady_clock::now() - paused_at;
            }
            // 9.13: TRAINING > PAUSE (F10) / ONE FRAME ON (F12), sin red: el juego espera; cada paso deja pasar uno.
            if (g_train_paused && (net_running || (kofxi_replay_playing() && !kofxi_replay_in_takeover()))) {
                g_train_paused = false;  // empezo una partida en red o una repeticion
                g_note_text.clear();
            }
            if (g_train_paused && !net_running) {
                const auto paused_at = std::chrono::steady_clock::now();
                while (g_train_paused && g_train_steps == 0) {
                    if (!live->present(sys.spg.frames(), sys.ctx.cycles))
                        throw StopRun{"the window was closed"};
                    std::this_thread::sleep_for(std::chrono::milliseconds(8));
                }
                if (g_train_steps > 0) --g_train_steps;
                paused_for += std::chrono::steady_clock::now() - paused_at;
            }
            // Scripted presses win while they are held, so --press still works with a window open.
            dream::maple::ControllerState player2;
            live->read_controls(player2, 1);
            // Muneco de practica (TRAINING > DUMMY / RECORDING): sin red, sin repeticion (salvo TAKE OVER) y fuera
            // del modo VS de diagnostico. Va antes de la grabacion de repeticiones, asi la repeticion y el historial
            // guardan lo que hizo el muneco.
            const bool takeover = kofxi_replay_in_takeover();
            const bool dummy_ok = !net_running && (!kofxi_replay_playing() || takeover) && !kofxi_versus_active();
            const unsigned char* dummy_ram = dummy_ok ? sys.memory.ram() : nullptr;
            // Botones de TRAINING (Controllers; R3/F5 y L3/F6 de fabrica): no son botones del juego.
            {
                using dream::render::PadControl;
                const bool rec_btn = live->window.pad_held(PadControl::TrainRec, 0) && !live->system.is_open();
                const bool pt_btn = live->window.pad_held(PadControl::TrainPoint, 0) && !live->system.is_open();
                kofxi_dummy_hotkey(dummy_ram, rec_btn);
                // TRAINING POINT: toque = volver al punto (en TAKE OVER: volver a intentar; en una repeticion:
                // TAKE OVER); mantener medio segundo = guardar el punto (en TAKE OVER: seguir la repeticion).
                static unsigned pt_frames = 0;
                static bool pt_long = false;
                const bool replay_free = kofxi_replay_playing() && !takeover;
                // 9.13: F5 = mantener (guardar el punto / seguir la repeticion), F8 = tocar (volver / reintentar).
                if (!net_running && g_point_save_req && !replay_free) {
                    if (takeover) kofxi_replay_takeover_resume();
                    else if (dummy_ok) kofxi_point_request(KofxiPoint::Save);
                }
                if (!net_running && g_point_load_req) {
                    if (takeover) kofxi_replay_takeover_retry();
                    else if (replay_free) kofxi_replay_takeover(live->settings.take_side, live->settings.take_other);
                    else if (dummy_ok) kofxi_point_request(KofxiPoint::Load);
                }
                g_point_save_req = g_point_load_req = false;
                if (!net_running && pt_btn) {
                    if (++pt_frames == 30u && !replay_free) {
                        pt_long = true;
                        if (takeover) kofxi_replay_takeover_resume();
                        else if (dummy_ok) kofxi_point_request(KofxiPoint::Save);
                    }
                } else {
                    if (pt_frames > 0 && !pt_long && !net_running) {
                        if (takeover) kofxi_replay_takeover_retry();
                        else if (replay_free) kofxi_replay_takeover(live->settings.take_side, live->settings.take_other);
                        else if (dummy_ok) kofxi_point_request(KofxiPoint::Load);
                    }
                    pt_frames = 0;
                    pt_long = false;
                }
            }
            std::uint16_t mine_pad = 0xFFFFu;
            if (dummy_ok) {
                dream::maple::ControllerState mine;
                live->read_controls(mine);
                mine_pad = mine.buttons;
            }
            // TRAINING > CONTROL SWAP, grabando el lado de P2 o TAKE OVER de P2: tu mando va a P2 y el segundo a P1.
            const bool dummy_swap =
                dummy_ok && (takeover ? kofxi_replay_takeover_side() == 1 : kofxi_dummy_swap());
            const std::uint16_t second_pad = player2.buttons;
            if (dummy_swap) player2.buttons = mine_pad;
            kofxi_dummy_frame(dummy_ram, dummy_swap ? second_pad : mine_pad, player2.buttons);
            player2.buttons = kofxi_dummy_apply(1, player2.buttons);
            if (!net_running) kofxi_replay_vblank_p2(sys.spg.frames(), player2.buttons);
            kofxi_set_p2_live_input(player2.buttons);
            if (kofxi_versus_active() && kofxi_versus_interactive()) {
                dream::maple::ControllerState manual;
                live->read_controls(manual);
                kofxi_versus_manual(manual.buttons, player2.buttons);
                if (kofxi_versus_arcade_capture())
                    kofxi_versus_arcade_controls(manual, player2.buttons);
            }
            // Capture/tick after collecting manual controls: recordings must consume this
            // frame's input rather than retaining the preceding frame's controls.
            if (previous_vblank)
                previous_vblank();
            if (!kofxi_versus_active() &&
                (scripted.empty() || pad_ptr->state.buttons == 0xFFFFu))
                live->read_controls(pad_ptr->state);
            if (dummy_swap) pad_ptr->state.buttons = second_pad;
            pad_ptr->state.buttons = kofxi_dummy_apply(0, pad_ptr->state.buttons);
            if (!net_running) kofxi_replay_vblank_p1(sys.spg.frames(), pad_ptr->state.buttons);
            if (net_running && (live->menu.is_open() || live->system.is_open()))
                pad_ptr->state.buttons = 0xFFFFu;
            // 0.9.25 (S1 del plan de servicios nativos): GAME > ARCADE BOARD, sin red y fuera de las repeticiones.
            // Free Play, sonido de la demo y estereo viven en la placa: SX_SYSTEM_SETTING (0x8C38C5B0) y
            // SX_SYSTEM_CONFIG (0x8C38C6D4) en la RAM, y sus registros SXA_CREDIT_CONF / SXA_SYSTEM_SETTING en la
            // SRAM de respaldo (kofxi_sdk, verificado contra la ROM con kofxi_verify_sdk_backup). Un cambio en el
            // menu se escribe en los dos lados, como lo haria el menu de TEST; un cambio hecho en el menu de TEST se
            // adopta en el menu del port. A los 5 s (el juego ya cargo su respaldo) se aplica el Free Play guardado
            // en kofxi.toml si la placa no lo tiene (lo que dejaba la 0.9.24).
            if (!net_running && !kofxi_replay_status().playing) {
                struct BoardView {
                    bool free_play, attract, stereo;
                    bool operator==(const BoardView&) const = default;
                };
                static bool known = false;
                static BoardView applied{};
                unsigned char* ram = sys.memory.ram();
                unsigned char* sram = sys.memory.flash();
                auto& st = live->settings;
                auto from_board = [&] {
                    const auto set = kofxi::sdk::read_setting(ram);
                    const auto cfg = kofxi::sdk::read_config(ram);
                    return BoardView{set.type == 1, cfg.advertise == 0, cfg.audio == 1};
                };
                if (sys.spg.frames() < 300) known = false;  // sesion nueva o reinicio: el juego vuelve a cargar su respaldo
                if (!known && sys.spg.frames() >= 300) {
                    known = true;
                    applied = from_board();
                    st.board_attract_sound = applied.attract;
                    st.board_stereo = applied.stereo;
                    st.board_known = true;
                    std::printf("arcade board: free play %s, attract sound %s, %s\n", applied.free_play ? "on" : "off",
                                applied.attract ? "on" : "off", applied.stereo ? "stereo" : "mono");
                    if (!st.free_play) st.free_play = applied.free_play;  // el de la placa manda si el toml no lo pide
                }
                if (known) {
                    // 0.9.25 (S3): contadores para GAME > ARCADE BOARD (solo lectura).
                    const auto credit = kofxi::sdk::read_credit(ram);
                    const auto book = kofxi::sdk::read_book(ram);
                    st.board_credits = kofxi::sdk::credits_of(credit, 0);
                    st.board_coins = book.coin_total;
                    // Partidas: gameCount[] (sxBookGame, desde sxCreditUse); coinGame/serviceGame no suben por esa via
                    // (sxCreditUse marca sxCreditBusy antes de cobrar).
                    st.board_games = book.game_count[0] + book.game_count[1] + book.game_count[2] + book.game_count[3];
                    const BoardView want{st.free_play, st.board_attract_sound, st.board_stereo};
                    if (!(want == applied)) {
                        // Cambio desde el menu del port: a la RAM y al respaldo de la placa.
                        if (want.free_play != applied.free_play) {
                            auto set = kofxi::sdk::read_setting(ram);
                            set.type = want.free_play ? 1 : 0;
                            kofxi::sdk::write_setting(ram, set);
                            kofxi::sdk::save_setting(sram, set);
                            std::printf("arcade board: free play %s (saved)\n", want.free_play ? "on" : "off");
                        }
                        if (want.attract != applied.attract || want.stereo != applied.stereo) {
                            auto cfg = kofxi::sdk::read_config(ram);
                            cfg.advertise = want.attract ? 0 : 1;
                            cfg.audio = want.stereo ? 1 : 0;
                            kofxi::sdk::write_config(ram, cfg);
                            kofxi::sdk::save_config(sram, cfg);
                            std::printf("arcade board: attract sound %s, %s (saved)\n", want.attract ? "on" : "off",
                                        want.stereo ? "stereo" : "mono");
                        }
                        applied = want;
                    } else if (const BoardView now = from_board(); !(now == applied)) {
                        // Cambio desde el menu de TEST de la placa: el menu del port lo muestra.
                        applied = now;
                        st.free_play = now.free_play;
                        st.board_attract_sound = now.attract;
                        st.board_stereo = now.stereo;
                    }
                }
            }
            // 0.9.25 (S2, medicion): KOFXI_LOAD_LOG=1 anota las lecturas del cartucho (logs/load_log.txt). Solo lee.
            if (kofxi_load_log_enabled())
                kofxi_load_log_frame(sys.memory.ram(), sys.spg.frames(), kofxi_fd_read_actor(sys.memory.ram(), 0).valid);
            // 0.9.24 (fase 3): KOFXI_INPUT_AUDIT=1 mide en cuantos cuadros el juego ve cada golpe. Sin red ni
            // run-ahead (sus cuadros adelantados confundirian la cuenta). Solo lee la RAM.
            if (!net_running && !kofxi_runahead_active() && kofxi_input_audit_enabled())
                kofxi_input_audit_frame(sys.memory.ram(), sys.spg.frames(),
                                        static_cast<std::uint16_t>(~pad_ptr->state.buttons & 0xFFFFu));
            live->mark_frame_input();

        };
    }
#endif
    // Real-time clock: the host date at start, then one tick per guest second.
    if (!diagnostic_mode) std::puts("launch: original arcade game");
    // 0.9.28: el procesador y la RAM, para leer el rendimiento de un log ajeno (issue #7).
    std::printf("sistema: CPU %s, %u nucleos, RAM %.1f GB\n", kofxi_cpu_name().c_str(),
                std::thread::hardware_concurrency(), kofxi_ram_mb() / 1024.0);
    // AICA control block with the ARM7 that runs the title's sound driver from sound RAM
    // (WP2.5; no sound generation yet).
    dream::aica::Aica aica(sys.sched, sys.holly, sys.memory);
    aica.host_timing_enabled = std::getenv("DREAM_HOST_PROFILE") != nullptr;
    sys.memory.map_mmio(dream::aica::Aica::kRegBase, dream::aica::Aica::kRegEnd, &aica);
#ifdef DREAM_WITH_AUDIO
    const bool want_audio = !no_audio && (audio || window_mode);
#else
    const bool want_audio = false;
#endif
    // ARM7 program-counter profiling is opt-in: updating a hash table on every 44.1 kHz tick
    // adds measurable host work to every normal run.
    std::unordered_map<std::uint32_t, std::uint64_t> arm_pcs;
    std::vector<std::int16_t> pcm;  // interleaved L/R
#ifdef DREAM_WITH_AUDIO
    // Playback follows the window by default: a run with a picture should have sound, and a
    // headless run is usually being measured, where a device consuming at its own rate would pace
    // the guest rather than the other way round.
    dream::audio::Sink sink;
    if (want_audio) {
        if (sink.open()) {
            std::printf("audio: playing through the default device\n");
            g_live_sink = &sink;
            kofxi_watch_start(&sink.guard, "guarda del audio");
        }
        else
            std::fprintf(stderr, "audio: %s\n", sink.error().c_str());
    }
#else
    // Asking for sound from a build that cannot make any should say so, but it is not worth
    // refusing the run over: --window implies audio, and a build without SDL3 should still show a
    // picture. --wav still records what the mixer produced.
    if (audio && !no_audio)
        std::fprintf(stderr,
                     "audio: this build has no playback (SDL3 was not found); --wav still records "
                     "the mixer's output\n");
    (void)no_audio;
#endif
    if (aica_profile || want_audio || !wav.empty())
        aica.on_sample = [&](std::int16_t l, std::int16_t r) {
            if (kofxi_rollback_resimulating())
                return;  // el audio de los cuadros re-simulados ya sono la primera vez
            // Red: el arranque hasta la seleccion va a toda velocidad y solo dibuja 1 de cada 20 cuadros;
            // el audio de esos cuadros sueltos llegaba a pedazos (unos 25 cortes al llegar a la
            // seleccion en el primer arranque, pruebas 4h). Mudo hasta que empieza la partida.
            // (fase 9.5: tambien hasta que la sesion queda alineada al inicio)
            if (kofxi_net_audio_muted())
                return;
            if (aica_profile)
                ++arm_pcs[aica.arm.next_pc()];
#ifdef DREAM_WITH_AUDIO
            if (want_audio) {
                // Volumen general del host (menu SYSTEM): curva cuadratica, 10 = sin cambio, 0 = mudo.
                const int gain = g_host_muted || kofxi_replay_quiet() ? 0 : static_cast<int>(g_master_volume * g_master_volume);
                sink.push(static_cast<std::int16_t>(l * gain / 100),
                          static_cast<std::int16_t>(r * gain / 100));
            }
#endif
            if (!wav.empty() && pcm.size() < 44100u * 2u * 600u) {  // cap at ten minutes
                pcm.push_back(l);
                pcm.push_back(r);
            }
        };
    // The console's clock. Seeded from the host clock so a title shows the right date, but that
    // makes two runs of the same build diverge, and a run that cannot be repeated cannot be
    // compared against another. --rtc-seed fixes it.
    dream::aica::Rtc aica_rtc((rtc_seed ? static_cast<std::uint32_t>(rtc_seed)
                                        : static_cast<std::uint32_t>(std::time(nullptr))) +
                              dream::aica::Rtc::kUnixEpochOffset);
    sys.memory.map_mmio(dream::aica::Rtc::kBase, dream::aica::Rtc::kEnd, &aica_rtc);
    int rtc_tick = -1;
    rtc_tick = sys.sched.add("rtc", [&](std::uint64_t, std::uint64_t) {
        aica_rtc.tick();
        sys.sched.request(rtc_tick, 200'000'000ull);
    });
    sys.sched.request(rtc_tick, 200'000'000ull);
    // Frame and time limits, checked once per scanline.
    int tick = -1;
    const std::uint64_t period = sys.spg.line_cycles();
    // The first access to an address that is not in the memory map is the moment a run started
    // going wrong: everything after it is the guest following garbage. The fault log counts them
    // but records neither when nor from where, so the watchdog catches the transition and reports
    // the frame and the call site. DREAM_STOP_ON_UNMAPPED=1 stops there instead of carrying on,
    // which is what makes the cause reachable rather than the 220-millionth symptom.
    const bool stop_on_unmapped = std::getenv("DREAM_STOP_ON_UNMAPPED") != nullptr;
    bool unmapped_reported = false;
    if (stop_on_unmapped) {
        sys.memory.on_unmapped = [&](std::uint32_t addr, unsigned size, bool write) {
            if (unmapped_reported)
                return;
            unmapped_reported = true;
            std::fprintf(stderr,
                         "unmapped %s%u of 0x%08x at frame %llu: pc 0x%08x pr 0x%08x r15 0x%08x\n",
                         write ? "write" : "read", size * 8, addr,
                         static_cast<unsigned long long>(sys.spg.frames()), sys.ctx.pc, sys.ctx.pr,
                         sys.ctx.r[15]);
            for (unsigned i = 0; i < 16; i += 4)
                std::fprintf(stderr, "  r%-2u %08x  r%-2u %08x  r%-2u %08x  r%-2u %08x\n", i,
                             sys.ctx.r[i], i + 1, sys.ctx.r[i + 1], i + 2, sys.ctx.r[i + 2], i + 3,
                             sys.ctx.r[i + 3]);
            print_guest_backtrace();
            throw StopRun{"first unmapped memory access"};
        };
    }
    // --write-hash: one line per frame, so two runs can be lined up against each other. The first
    // line that differs is the frame a divergence began, which is usually long before the run
    // visibly fails.
    FILE* hash_file = nullptr;
    std::uint64_t hashed_frame = ~0ull;
    if (!write_hash.empty()) {
        hash_file = std::fopen(write_hash.c_str(), "w");
        if (!hash_file) {
            std::fprintf(stderr, "cannot write %s\n", write_hash.c_str());
            return 2;
        }
        sys.memory.hash_writes = true;
        sys.memory.hash_mask_segment = mask_segment;
        std::fprintf(hash_file, "# frame cycles hash writes\n");
    }
    FILE* log_file = nullptr;
    if (!write_log.empty()) {
        log_file = std::fopen(write_log.c_str(), "w");
        if (!log_file) {
            std::fprintf(stderr, "cannot write %s\n", write_log.c_str());
            return 2;
        }
        sys.memory.hash_writes = true;
        sys.memory.hash_mask_segment = mask_segment;
        sys.memory.log_from = log_from;
        sys.memory.log_to = log_from + (log_count ? log_count : 1000000ull);
        sys.memory.on_hashed_write = [&](std::uint64_t index, std::uint32_t addr,
                                         std::uint64_t value, unsigned size) {
            std::fprintf(log_file, "%llu %08x %u %016llx pc %08x pr %08x\n",
                         static_cast<unsigned long long>(index), addr, size,
                         static_cast<unsigned long long>(value), sys.ctx.pc, sys.ctx.pr);
        };
    }
    tick = sys.sched.add("watchdog", [&](std::uint64_t now, std::uint64_t) {
        if (hash_file && sys.spg.frames() != hashed_frame) {
            hashed_frame = sys.spg.frames();
            std::fprintf(hash_file, "%llu %llu %016llx %llu\n",
                         static_cast<unsigned long long>(hashed_frame),
                         static_cast<unsigned long long>(now),
                         static_cast<unsigned long long>(sys.memory.write_hash),
                         static_cast<unsigned long long>(sys.memory.writes_hashed));
        }
        if (!unmapped_reported && sys.memory.faults().total() != 0) {
            unmapped_reported = true;
            std::fprintf(stderr,
                         "first unmapped access by frame %llu (%.3f guest s): pc 0x%08x pr 0x%08x "
                         "r15 0x%08x\n",
                         static_cast<unsigned long long>(sys.spg.frames()),
                         static_cast<double>(now) / 200e6, sys.ctx.pc, sys.ctx.pr, sys.ctx.r[15]);
            for (unsigned i = 0; i < 16; i += 4)
                std::fprintf(stderr, "  r%-2u %08x  r%-2u %08x  r%-2u %08x  r%-2u %08x\n", i,
                             sys.ctx.r[i], i + 1, sys.ctx.r[i + 1], i + 2, sys.ctx.r[i + 2], i + 3,
                             sys.ctx.r[i + 3]);
            unsigned shown = 0;
            for (const auto& r : sys.memory.faults().records()) {
                if (shown++ >= 8)
                    break;
                std::fprintf(stderr, "  %s%u 0x%08x x%llu\n", r.write ? "write" : "read", r.size,
                             r.addr, static_cast<unsigned long long>(r.count));
            }
            if (stop_on_unmapped)
                throw StopRun{"first unmapped memory access"};
        }
        if (max_frames && sys.spg.frames() >= max_frames)
            throw StopRun{"frame limit"};
        if (max_seconds && now >= max_seconds * 200'000'000ull)
            throw StopRun{"time limit"};
        sys.sched.request(tick, period);
    });
    sys.sched.request(tick, period);
    // Optional register sampler: every N cycles record pc (last call site), r15, r0, sr.
    struct Sample {
        std::uint64_t cycles;
        std::uint32_t pc, r15, r10, sr, pr;
    };
    std::vector<Sample> samples;
    int sampler = -1;
    if (sample_every) {
        sampler = sys.sched.add("sampler", [&](std::uint64_t now, std::uint64_t) {
            samples.push_back({now, sys.ctx.pc, sys.ctx.r[15], sys.ctx.r[10],
                               dream::sh4::read_sr(sys.ctx), sys.ctx.pr});
            sys.sched.request(sampler, sample_every);
        });
        sys.sched.request(sampler, sample_every);
    }

#ifdef DREAM_DEV_INTERPRETER
    // DREAM_INTERP_RANGE=lo:hi hides the translations in that range so the interpreter runs them
    // (bisection aid for translated-code bugs; see docs/runtime-devinterp.md).
    if (const char* range = std::getenv("DREAM_INTERP_RANGE")) {
        const char* colon = std::strchr(range, ':');
        if (colon)
            dream::sh4::set_interpret_range(
                static_cast<std::uint32_t>(std::strtoul(range, nullptr, 0)),
                static_cast<std::uint32_t>(std::strtoul(colon + 1, nullptr, 0)));
    }
    // DREAM_INTERP_FUNCS=addr,addr,... hides those individual functions, so a set can be shrunk
    // until putting any member back brings a fault return. A range finds the neighbourhood; this
    // finds the function.
    // DREAM_INTERP_FUNCS=lo:hi,lo:hi,... hides those whole functions, so a set can be shrunk until
    // putting any member back brings a fault return. A range finds the neighbourhood; this finds
    // the function.
    if (const char* list = std::getenv("DREAM_INTERP_FUNCS")) {
        std::vector<std::pair<std::uint32_t, std::uint32_t>> fns;
        for (const char* p = list; *p;) {
            char* end = nullptr;
            const unsigned long lo = std::strtoul(p, &end, 0);
            if (end == p)
                break;
            unsigned long hi = lo;
            if (*end == ':')
                hi = std::strtoul(end + 1, &end, 0);
            fns.push_back({static_cast<std::uint32_t>(lo), static_cast<std::uint32_t>(hi)});
            p = (*end == ',') ? end + 1 : end;
        }
        dream::sh4::set_interpret_functions(fns);
        std::printf("interpreting %zu named functions\n", fns.size());
    }
#endif
    // DREAM_WATCH_WRITE=addr[:len]: log every guest store into that range with the last call
    // site, PR and r15 (development aid).
    if (const char* wv = std::getenv("DREAM_WATCH_WRITE")) {
        const std::uint32_t lo =
            static_cast<std::uint32_t>(std::strtoul(wv, nullptr, 0)) & 0x1FFFFFFFu;
        const char* colon = std::strchr(wv, ':');
        const std::uint32_t len =
            colon ? static_cast<std::uint32_t>(std::strtoul(colon + 1, nullptr, 0)) : 4u;
        sys.memory.watch_lo = lo;
        sys.memory.watch_hi = lo + len;
        sys.memory.on_watch_write = [&](std::uint32_t a, std::uint32_t v, unsigned size) {
            std::fprintf(
                stderr,
                "watch: write%u 0x%08x = 0x%08x at pc 0x%08x pr 0x%08x r15 0x%08x frame %llu\n",
                size * 8, a, v, sys.ctx.pc, sys.ctx.pr, sys.ctx.r[15],
                static_cast<unsigned long long>(sys.spg.frames()));
        };
    }
#ifdef DREAM_DEV_INTERPRETER
    dream::devinterp::Replay replay(sys.ctx, sys.memory);
    if (replay_all || replay_self_check || !replay_only.empty()) {
        for (const char* p = replay_only.c_str(); *p;) {
            char* end = nullptr;
            const unsigned long v = std::strtoul(p, &end, 0);
            if (end == p)
                break;
            replay.only.push_back(static_cast<std::uint32_t>(v));
            p = (*end == ',') ? end + 1 : end;
        }
        replay.interrupts = &sys.interrupts_delivered;
        replay.self_check = replay_self_check;
        dream::devinterp::set_replay(&replay);
        std::printf(
            "replay: comparing %s against %s\n",
            replay.only.empty() ? "every function" : "the named functions",
            replay_self_check ? "the translated code again (self-check)" : "the interpreter");
    }
#else
    (void)replay_all;
    (void)replay_self_check;
    (void)replay_only;
#endif
    dream::sh4::GuestFn entry = dream::sh4::find_function(cfg.entry);
    if (!entry) {
        std::fprintf(stderr, "no translated function at entry 0x%08x\n", cfg.entry);
        return 2;
    }
    // Arm the direct main-RAM store now that every observer is configured. It stays off when
    // --write-hash, --write-log or DREAM_WATCH_WRITE armed one, so those runs are unchanged.
    sys.memory.enable_fast_writes();
    const char* stop = "returned from the entry function";
    int rc = 0;
    kofxi_host_sample_start();
    const auto t0 = std::chrono::steady_clock::now();
    try {
#ifdef DREAM_DEV_INTERPRETER
        if (interpret_all) {
            // Everything interpreted: the translated code is never entered, so a divergence
            // between this run and the translated one points at the emitter.
            dream::devinterp::Options iopt;
            iopt.call_translated = false;
            iopt.native_lo = dream::hle::Bios::kHookSystem;
            iopt.native_hi = dream::hle::Bios::kHookGd2 + 2;
            sys.interpret_all = true;
            sys.ctx.pc = cfg.entry;
            // A cooperative task switch abandons the guest context it was running in: rte()
            // throws NonLocalReturn past every host frame between there and here. run_guest()
            // drives that loop for translated code, and this path does not go through it, so
            // until now the first task switch under --interpret reached terminate -- and the
            // handler below could not have caught it either, NonLocalReturn being a plain struct
            // rather than a std::exception. Resuming an interpreted context needs nothing more
            // than interpreting from the new PC; there is no entry point to re-enter.
            for (;;) {
                try {
                    dream::devinterp::run(sys.ctx, sys.memory, 0, iopt, nullptr);
                    break;
                } catch (const dream::sh4::NonLocalReturn& n) {
                    if (n.pc == 0)
                        break;  // the return_to this run was started with
                    sys.ctx.pc = n.pc;
                }
            }
        } else
#endif
        {
            (void)interpret_all;
            (void)entry;
            dream::sh4::run_guest(sys.ctx, sys.memory, cfg.entry);
        }
    } catch (const StopRun& s) {
        stop = s.why;
    } catch (const kofxi::RestartRequested&) {
        stop = "game restart requested";
    } catch (const std::exception& e) {
        stop = "fault";
        std::fprintf(stderr, "fault: %s (hooks at fault: %p, system: %p)\n", e.what(),
                     static_cast<void*>(dream::sh4::hooks()), static_cast<void*>(&sys));
        rc = 1;
    }
    kofxi_spect_watch_stop();     // 9.9.2: el hilo del espectador termina antes de cerrar
    kofxi_replay_shutdown(5000);  // fase 11: termina de escribir la ultima repeticion
#ifdef DREAM_WITH_RENDERER
    if (live) live->save_settings_if_dirty();  // 0.9.14: lo cambiado con las teclas F justo antes de cerrar
#endif
    const double host_s =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    kofxi_host_sample_stop();
#ifdef DREAM_DEV_INTERPRETER
    if (dream::devinterp::replay()) {
        dream::devinterp::set_replay(nullptr);
        std::printf(
            "replay: %llu calls compared, %llu skipped (device writes %llu, interrupts %llu, "
            "non-local returns %llu, too long %llu), %zu disagreements\n",
            static_cast<unsigned long long>(replay.compared),
            static_cast<unsigned long long>(replay.skipped_device + replay.skipped_interrupt +
                                            replay.skipped_nonlocal + replay.skipped_too_long),
            static_cast<unsigned long long>(replay.skipped_device),
            static_cast<unsigned long long>(replay.skipped_interrupt),
            static_cast<unsigned long long>(replay.skipped_nonlocal),
            static_cast<unsigned long long>(replay.skipped_too_long), replay.divergences().size());
        std::printf(
            "replay: %llu calls entered in a floating-point mode the emitter did not "
            "compile for, in %zu functions\n",
            static_cast<unsigned long long>(replay.mode_mismatches),
            replay.mode_mismatch_functions.size());
        for (std::uint32_t f : replay.mode_mismatch_functions) std::printf("  fn_%08x\n", f);
        for (const auto& d : replay.divergences())
            std::printf("  fn_%08x: %s\n", d.function, d.what.c_str());
    }
#endif
#ifdef DREAM_WITH_AUDIO
    g_live_sink = nullptr;
    if (sink.is_open()) {
        sink.flush();
        kofxi_watch_report();
        if (sink.guard == dream::audio::Sink::kGuard && sink.guard_bad_at == 0)
            std::printf("audio guarda: intacta\n");
        else if (sink.guard_bad_at == 0)
            std::printf("audio guarda: ALTERADA solo al final (valor 0x%016llx)\n",
                        static_cast<unsigned long long>(sink.guard));
        else
            std::printf("audio guarda: ALTERADA (primera vez cerca del cuadro %llu, valor 0x%016llx; al "
                        "final 0x%016llx)\n",
                        static_cast<unsigned long long>(sink.guard_bad_at * 59.94 / 44100.0),
                        static_cast<unsigned long long>(sink.guard_bad_value),
                        static_cast<unsigned long long>(sink.guard));
        if (sink.holds)
            std::printf("audio pausas por cambio de modo: %llu, %llu muestras descartadas\n",
                        static_cast<unsigned long long>(sink.holds),
                        static_cast<unsigned long long>(sink.held_dropped));
        std::printf("audio: %llu samples played in %llu blocks, %llu dropped, %u still queued\n",
                    static_cast<unsigned long long>(sink.pushed),
                    static_cast<unsigned long long>(sink.blocks),
                    static_cast<unsigned long long>(sink.dropped), sink.queued_samples());
        {
            const double steady = sink.drc_steady_blocks ? static_cast<double>(sink.drc_steady_blocks) : 1.0;
            std::printf("audio ajuste de ritmo: %.2f%% a %+.2f%% (con el sonido en marcha: minimo %.2f%%; "
                        "mas de 0.1%%: %.1f%% del tiempo, mas de 0.5%%: %.1f%%); cola minima en marcha %u muestras\n",
                        (sink.drc_min - 1.0) * 100.0, (sink.drc_max - 1.0) * 100.0, (sink.drc_steady_min - 1.0) * 100.0,
                        100.0 * static_cast<double>(sink.drc_slow_blocks) / steady,
                        100.0 * static_cast<double>(sink.drc_big_blocks) / steady,
                        sink.steady_min_queued == ~0u ? 0u : sink.steady_min_queued);
        }
        std::printf("audio cortes: %llu veces sin muestras, cola minima %u muestras (%.1f ms), colchon %u muestras (%.1f ms)\n",
                    static_cast<unsigned long long>(sink.starved),
                    sink.min_queued == ~0u ? 0u : sink.min_queued,
                    sink.min_queued == ~0u ? 0.0 : sink.min_queued * 1000.0 / 44100.0,
                    sink.target_queued, sink.target_queued * 1000.0 / 44100.0);
        if (!sink.starve_at.empty()) {
            std::string at;
            for (const auto pushed : sink.starve_at)
                at += " " + std::to_string(static_cast<unsigned long long>(pushed * 59.94 / 44100.0));
            std::printf("audio cortes en los cuadros:%s\n", at.c_str());
        }
    }
#endif
    if (hash_file) {
        std::fprintf(hash_file, "%llu %llu %016llx %llu\n",
                     static_cast<unsigned long long>(sys.spg.frames()),
                     static_cast<unsigned long long>(sys.ctx.cycles),
                     static_cast<unsigned long long>(sys.memory.write_hash),
                     static_cast<unsigned long long>(sys.memory.writes_hashed));
        std::fclose(hash_file);
        std::printf("wrote %s: %llu writes hashed\n", write_hash.c_str(),
                    static_cast<unsigned long long>(sys.memory.writes_hashed));
    }
    if (log_file) {
        std::fclose(log_file);
        std::printf("wrote %s\n", write_log.c_str());
    }
#ifdef DREAM_WITH_RENDERER
    if (live) {
        std::printf(
            "window: %llu frames drawn (%llu with a background plane), %llu presented (%llu "
            "decoded from video memory), %llu written back; textures %u decoded, %u failed, %u "
            "overwritten by a render, %llu palette changes\n",
            static_cast<unsigned long long>(live->rendered),
            static_cast<unsigned long long>(live->backgrounds),
            static_cast<unsigned long long>(live->presented),
            static_cast<unsigned long long>(live->decoded_frames),
            static_cast<unsigned long long>(live->written_back), live->renderer.textures().decoded,
            live->renderer.textures().failed, live->renderer.textures().overwritten,
            static_cast<unsigned long long>(live->palette_changes));
        const double render_ms = live->render_samples
                                    ? 1000.0 * live->render_elapsed.count() /
                                          static_cast<double>(live->render_samples)
                                    : 0.0;
        const double prepare_ms = live->offscreen.frames
                                      ? live->offscreen.prepare_ms / static_cast<double>(live->offscreen.frames)
                                      : 0.0;
        const double gpu_wait_ms = live->offscreen.frames
                                       ? live->offscreen.wait_ms / static_cast<double>(live->offscreen.frames)
                                       : 0.0;
        const double present_ms = live->present_samples
                                     ? 1000.0 * live->present_elapsed.count() /
                                           static_cast<double>(live->present_samples)
                                     : 0.0;
        std::printf("window timing: render %.2f ms (prepare %.2f, GPU wait %.2f), "
                    "present %.2f ms per call\n",
                    render_ms, prepare_ms, gpu_wait_ms, present_ms);
        std::printf("capa de texto: %llu cuadros con texto, %llu subidas a la GPU\n",
                    static_cast<unsigned long long>(live->ui_frames),
                    static_cast<unsigned long long>(live->ui_uploads));
        std::printf("tirones de mas de 50 ms: %u (peor %.0f ms; por pipelines nuevas %u, por texturas %u, otros %u)\n",
                    live->hitches, live->hitch_worst, live->hitch_by_pipe, live->hitch_by_tex,
                    live->hitches - live->hitch_by_pipe - live->hitch_by_tex);
        std::printf("pipelines: %u creadas jugando (peor %.0f ms, total %.0f ms)\n", live->renderer.pipelines_in_play,
                    live->renderer.pipeline_worst_ms, live->renderer.pipeline_ms);
        {
            // Fase 10.4: se guardan para la proxima vez (cache del driver y combinaciones vistas).
            std::error_code ec;
            std::filesystem::create_directories("cache", ec);
            const auto data = live->renderer.pipeline_cache_data();
            if (!data.empty() && !live->pipeline_cache_path.empty()) {
                std::ofstream out(live->pipeline_cache_path, std::ios::binary | std::ios::trunc);
                out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
            }
            const auto keys = live->renderer.pipeline_keys();
            if (!keys.empty()) {
                // Las de sesiones anteriores tambien (se suman, no se reemplazan).
                std::vector<std::uint16_t> all;
                std::ifstream in("cache/pipelines.keys", std::ios::binary);
                std::uint16_t k = 0;
                while (in.read(reinterpret_cast<char*>(&k), sizeof k)) all.push_back(k);
                in.close();
                for (auto x : keys)
                    if (std::find(all.begin(), all.end(), x) == all.end()) all.push_back(x);
                std::ofstream out("cache/pipelines.keys", std::ios::binary | std::ios::trunc);
                out.write(reinterpret_cast<const char*>(all.data()), static_cast<std::streamsize>(all.size() * 2));
            }
        }
        const double cache_get_ms = live->offscreen.frames
                                        ? live->renderer.textures().texture_get_ms /
                                              static_cast<double>(live->offscreen.frames)
                                        : 0.0;
        const double vram_track_ms = live->offscreen.frames
                                         ? live->renderer.textures().vram_tracking_ms /
                                               static_cast<double>(live->offscreen.frames)
                                         : 0.0;
        std::printf("texture timing: get/decode %.2f ms, VRAM scan/invalidate %.2f ms "
                    "per frame; %u refreshes\n",
                    cache_get_ms, vram_track_ms,
                    live->renderer.textures().guest_updates);
        std::printf("texturas en paralelo: %llu decodificadas antes en los dos nucleos (%llu cuadros)%s\n",
                    static_cast<unsigned long long>(live->renderer.textures().predecoded_used),
                    static_cast<unsigned long long>(live->renderer.textures().predecode_batches),
                    std::thread::hardware_concurrency() < 2 ? ", un solo nucleo" : "");
        std::printf("texture resources: %u allocations, %u reused uploads\n",
                    live->renderer.textures().resource_allocations,
                    live->renderer.textures().reused_uploads);
        std::printf("texture pool: %u recycled keys, %u budget evictions, %llu live / %llu peak image bytes\n",
                    live->renderer.textures().recycled_keys,
                    live->renderer.textures().budget_evictions,
                    static_cast<unsigned long long>(live->renderer.textures().live_image_bytes),
                    static_cast<unsigned long long>(live->renderer.textures().peak_image_bytes));
        if (live->profile_present) {
            const char* names[] = {"poll", "framebuffer", "acquire", "upload", "draw", "submit_present"};
            for (unsigned stage = 0; stage < 6; ++stage) {
                const auto calls = live->present_stage_samples[stage];
                const double total_ms = live->present_stage_elapsed[stage].count() * 1000.0;
                std::printf("present stage %s: %llu calls, %.3f ms total, %.6f ms/call\n",
                            names[stage], static_cast<unsigned long long>(calls), total_ms,
                            calls ? total_ms / static_cast<double>(calls) : 0.0);
            }
        }
        if (live->have_frame)
            std::printf("window: last shown %s\n", live->shown.describe().c_str());
        // Vulkan objects are destroyed now rather than at scope exit, while everything they were
        // created from is still alive.
        live.reset();
    }
#endif
    if (!dump_vram.empty()) {
        if (FILE* f = std::fopen(dump_vram.c_str(), "wb")) {
            std::fwrite(sys.memory.vram(), 1, dream::mem::DcMemory::kVramSize, f);
            std::fclose(f);
            std::printf("wrote %s: %u bytes of video memory\n", dump_vram.c_str(),
                        dream::mem::DcMemory::kVramSize);
        }
        // The PVR register block carries palette memory (at +0x1000) and its format.
        const std::string regs_path = dump_vram + ".regs";
        if (FILE* f = std::fopen(regs_path.c_str(), "wb")) {
            for (std::uint32_t off = 0; off < 0x2000; off += 4) {
                const std::uint32_t w = pvr.reg(off);
                std::fwrite(&w, 4, 1, f);
            }
            std::fclose(f);
        }
    }
    if (!dump_aram.empty()) {
        if (FILE* f = std::fopen(dump_aram.c_str(), "wb")) {
            std::fwrite(sys.memory.aram(), 1, dream::mem::DcMemory::kAramSize, f);
            std::fclose(f);
        }
    }
    if (aica.host_timing_enabled) {
        std::printf("host AICA timing: samples=%llu arm_ms=%.3f mixer_ms=%.3f other_ms=%.3f\n",
                    static_cast<unsigned long long>(aica.host_timed_samples),
                    static_cast<double>(aica.host_arm_ns) / 1e6,
                    static_cast<double>(aica.host_mixer_ns) / 1e6,
                    static_cast<double>(aica.host_other_ns) / 1e6);
    }
    if (aica_profile) {
        std::vector<std::pair<std::uint64_t, std::uint32_t>> top;
        for (const auto& [pc, n] : arm_pcs) top.push_back({n, pc});
        std::sort(top.rbegin(), top.rend());
        std::printf("ARM7 pc histogram (per sample tick):");
        for (std::size_t i = 0; i < top.size() && i < 12; ++i)
            std::printf(" %08x:%llu", top[i].second, static_cast<unsigned long long>(top[i].first));
        std::printf("\n");
    }
    if (!wav.empty()) {
        if (FILE* f = std::fopen(wav.c_str(), "wb")) {
            const std::uint32_t data_bytes = static_cast<std::uint32_t>(pcm.size() * 2);
            auto put32 = [&](std::uint32_t v) {
                const unsigned char b[4] = {
                    static_cast<unsigned char>(v), static_cast<unsigned char>(v >> 8),
                    static_cast<unsigned char>(v >> 16), static_cast<unsigned char>(v >> 24)};
                std::fwrite(b, 1, 4, f);
            };
            auto put16 = [&](std::uint32_t v) {
                const unsigned char b[2] = {static_cast<unsigned char>(v),
                                            static_cast<unsigned char>(v >> 8)};
                std::fwrite(b, 1, 2, f);
            };
            std::fwrite("RIFF", 1, 4, f);
            put32(36 + data_bytes);
            std::fwrite("WAVEfmt ", 1, 8, f);
            put32(16);
            put16(1);      // PCM
            put16(2);      // stereo
            put32(44100);  // rate
            put32(44100 * 4);
            put16(4);
            put16(16);
            std::fwrite("data", 1, 4, f);
            put32(data_bytes);
            for (std::int16_t v : pcm) put16(static_cast<std::uint16_t>(v));
            std::fclose(f);
            std::printf("wrote %s: %zu frames (%.1f s)\n", wav.c_str(), pcm.size() / 2,
                        static_cast<double>(pcm.size() / 2) / 44100.0);
        }
    }
    const std::string text = report_text(sys, bios, pvr, stop, host_s, bytes, cfg.link_address,
                                         maple, pad_ptr, card_ptr, aica, g2, sysblock, dmac);
    std::fputs(text.c_str(), stdout);
    {
        const std::string rel = suggest_relocations(sys, bytes, cfg.link_address, cfg.load_address,
                                                    ipbin, cfg.relocations);
        if (!rel.empty())
            std::printf(
                "run-time copies of image code below the load address (candidate relocations):\n%s",
                rel.c_str());
        const std::string entries =
            suggest_entries(sys, cfg.link_address, bytes.size(), cfg.extra_functions);
        if (!suggest_config.empty()) {
            // One file, both halves, in the order they go into the TOML. Written even when empty
            // apart from a note, because "the run found nothing to add" is an answer and an
            // absent file is not.
            if (FILE* f = std::fopen(suggest_config.c_str(), "wb")) {
                std::fprintf(f, "# Suggested by %s from a run that stopped: %s.\n", argv[0], stop);
                if (entries.empty() && rel.empty())
                    std::fprintf(f,
                                 "# Nothing to add: every call target this run reached was "
                                 "already translated.\n");
                if (!entries.empty())
                    std::fputs(entries.c_str(), f);
                if (!rel.empty()) {
                    std::fprintf(f,
                                 "\n# Regions the program copied out of the image and ran from "
                                 "somewhere else.\n");
                    std::fputs(rel.c_str(), f);
                }
                std::fclose(f);
                std::printf("wrote %s: %s\n", suggest_config.c_str(),
                            entries.empty() && rel.empty()
                                ? "nothing to add"
                                : "config to paste into the game's TOML, then rebuild");
            } else {
                std::fprintf(stderr, "cannot write %s\n", suggest_config.c_str());
            }
        } else if (!entries.empty()) {
            std::printf(
                "call targets discovery never reached (--suggest-config FILE writes this "
                "as TOML):\n%s",
                entries.c_str());
        }
    }
    if (save_flash) save_flash();
    if (!dump.empty()) {  // --dump ADDR:LEN: hex dump of guest memory at stop
        const auto colon = dump.find(':');
        const std::uint32_t da =
            static_cast<std::uint32_t>(std::strtoul(dump.substr(0, colon).c_str(), nullptr, 0));
        const std::uint32_t dl =
            static_cast<std::uint32_t>(std::strtoul(dump.substr(colon + 1).c_str(), nullptr, 0));
        for (std::uint32_t i = 0; i < dl; i += 16) {
            std::printf("%08x:", da + i);
            for (std::uint32_t j = 0; j < 16 && i + j < dl; j += 4)
                std::printf(" %08x", sys.memory.read32(da + i + j));
            std::printf("\n");
        }
    }
    if (!scif.transmitted.empty())
        std::printf("serial output (%zu bytes):\n%s\n", scif.transmitted.size(),
                    scif.transmitted.c_str());
    if (!sample_file.empty()) {
        std::ofstream o(sample_file);
        for (const auto& smp : samples) {
            char line[128];
            std::snprintf(line, sizeof line, "%llu %08x %08x %08x %08x %08x\n",
                          static_cast<unsigned long long>(smp.cycles), smp.pc, smp.r15, smp.r10,
                          smp.sr, smp.pr);
            o << line;
        }
    }
    if (!samples.empty() && sample_file.empty()) {
        std::printf("samples (first 40):\n");
        for (std::size_t i = 0; i < std::min<std::size_t>(samples.size(), 40); ++i)
            std::printf("  %12llu pc %08x r15 %08x r10 %08x sr %08x pr %08x\n",
                        static_cast<unsigned long long>(samples[i].cycles), samples[i].pc,
                        samples[i].r15, samples[i].r10, samples[i].sr, samples[i].pr);
        std::printf("samples (last %zu):\n", std::min<std::size_t>(samples.size(), 24));
        for (std::size_t i = samples.size() > 24 ? samples.size() - 24 : 0; i < samples.size(); ++i)
            std::printf("  %12llu pc %08x r15 %08x r10 %08x sr %08x pr %08x\n",
                        static_cast<unsigned long long>(samples[i].cycles), samples[i].pc,
                        samples[i].r15, samples[i].r10, samples[i].sr, samples[i].pr);
    }
    if (!report.empty()) {
        std::ofstream o(report);
        o << text;
    }
    if (stop_on_ta && !reached_ta && rc == 0)
        rc = 1;
    if (!kofxi_versus_error().empty()) rc = 2;
    return rc;
}

int main(int argc, char** argv) {
    // Para relanzar se guarda la linea de ordenes tal como llego, antes de que el arranque de Windows
    // le agregue --config/--flash/...: asi el proceso nuevo pasa por el mismo arranque que uno abierto
    // a mano (y la sesion en red elige sus partidas guardadas), en vez de heredar las del anterior.
    kofxi::remember_command_line(argc, argv);
#if defined(_WIN32) && defined(KOFXI_WINDOWS_UI)
    kofxi::hand_over_to_kofxi_exe();  // 0.9.15: la copia vieja kofxi_boot.exe abre KOFXI.exe y se retira
    // 9.9.3: si el juego se cierra solo, que quede escrito el motivo. Sin esto Windows lo termina sin dejar
    // nada en startup.log. Con una falla del programa se anota la direccion y se guarda logs\crash.dmp; con
    // una excepcion C++ sin atrapar, su texto. No hace nada mientras todo anda bien.
    if (!std::getenv("DREAM_CRASH_REPORT")) _putenv_s("DREAM_CRASH_REPORT", "logs\\crash.dmp");
#endif
#if defined(KOFXI_WINDOWS_UI)
    // 0.9.19: tambien en Linux y macOS, el texto de una excepcion sin atrapar queda en el log (luego abort deja
    // logs/crash.txt).
    std::set_terminate([] {
        try {
            if (const auto e = std::current_exception()) std::rethrow_exception(e);
            std::fprintf(stderr, "terminate: sin excepcion activa\n");
        } catch (const std::exception& e) {
            std::fprintf(stderr, "terminate: excepcion sin atrapar: %s\n", e.what());
        } catch (...) {
            std::fprintf(stderr, "terminate: excepcion sin atrapar de tipo desconocido\n");
        }
        std::fflush(stderr);
        std::abort();
    });
#endif
#if defined(_WIN32) && defined(KOFXI_WINDOWS_UI)
    std::signal(SIGABRT, [](int) {
        std::fprintf(stderr, "abort: el programa se cerro con abort()\n");
        if (std::FILE* f = std::fopen("logs\\crash.txt", "wb")) {  // 0.9.19
            kofxi::crash_write_report(
                [](const char* t, std::size_t n, void* c) { std::fwrite(t, 1, n, static_cast<std::FILE*>(c)); }, f,
                "abort() (the program stopped itself; see logs\\startup.log)");
            std::fclose(f);
        }
        std::fflush(stderr);
        std::_Exit(3);
    });
#endif
#if defined(KOFXI_WINDOWS_UI)
    std::vector<std::string> launch_args(argv, argv + argc);
    try {
        if (!kofxi::desktop::prepare_windows_launch(launch_args)) return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Error de arranque: %s\n", error.what());
        return 2;
    }
    std::vector<char*> launch_argv;
    for (auto& arg : launch_args) launch_argv.push_back(arg.data());
    argc = static_cast<int>(launch_argv.size());
    launch_argv.push_back(nullptr);
    argv = launch_argv.data();
#endif
    auto keep = std::make_unique<SessionKeep>();  // 0.9.24: se libera a mano al final (ver abajo)
    int rc = 0;
    // Cada vuelta es una maquina nueva (RAM, CPU, dispositivos y audio desde cero); la ventana se conserva.
    for (;;) {
        kofxi_state_new_session();  // nada del anillo de estados ni del historial apunta a la maquina anterior
        kofxi_live_input_reset();
        rc = run_session(argc, argv, *keep);
        if (g_verify_exit >= 0) return g_verify_exit;
        if (!kofxi::take_restart_request()) break;
        std::fflush(stdout);
        std::fprintf(stderr, "kofxi: reiniciando el juego dentro del mismo proceso\n");
    }
    // 0.9.14 (issue #5): el juego se cierra de verdad (no es RESTART GAME). Solo queda liberar la ventana, la
    // GPU y el sonido (al destruir `keep`). Si el driver no responde (en AMD/Windows el proceso se quedaba
    // colgado en vkDeviceWaitIdle y no se podia volver a abrir el juego hasta reiniciar el PC), el proceso se
    // cierra a la fuerza y el sistema libera lo que tenia en la GPU.
    kofxi_arm_exit_watchdog(rc);
    keep.reset();
    // 0.9.24: si se cierra el juego mientras la consulta de version a GitHub sigue en su hilo (los primeros
    // segundos), la limpieza de OpenSSL al salir corre al mismo tiempo que curl y podia caerse (SIGSEGV en
    // libcrypto, con un crash.txt falso). En ese caso se sale sin la limpieza de salida: la ventana, la GPU y el
    // sonido ya se liberaron (keep.reset).
#ifdef DREAM_WITH_RENDERER
    if (g_update_started && !g_update_done) {
        std::fprintf(stderr, "salida: la consulta de version seguia en curso; salida directa\n");
        std::fflush(stdout);
        std::fflush(stderr);
        kofxi::log_finish();
        std::_Exit(rc);
    }
#endif
    return rc;
}
