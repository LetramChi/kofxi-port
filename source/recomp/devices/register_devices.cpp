// Gancho que boot_main.cpp (parcheado, patches/0002) llama antes de mapear el stub G1: mapea el
// cartucho Atomiswave y el GD-DMA G1 respaldado por el. Las rutas de la ROM NO estan embebidas:
//   KOFXI_DECRYPTED_DIR   directorio con las .dec (defecto: <repo>/decrypted, fijado por CMake)
//   KOFXI_CART_TRACE      fichero de traza del cartucho ("-" = stderr); resumen al salir
//   KOFXI_NO_CART=1       no registrar el cartucho (comportamiento anterior: el DMA G1 nunca completa)
//   KOFXI_SAVE_DIR        directorio de persistencia (defecto: <repo>/recomp/saves, fijado por CMake)
//   KOFXI_AW_BIOS         (opcional) volcado de la BIOS AW (>=128 KB) que siembra la flash la primera vez
//   KOFXI_FLASH_TRACE     archivo (o "-") con la traza de comandos de la flash AMD
//   KOFXI_PRESS_P2        guion "boton@frame,..." del jugador 2 (sintaxis de --press; 8 frames cada uno)
//   KOFXI_NO_INPUT=1      pad DC estandar en el puerto A y sin registros de placa (comportamiento anterior)
//   KOFXI_NO_PAD=1        solo registros de placa: el mando DC estandar queda en el puerto A
//   KOFXI_NO_FLASH=1      no registrar la flash AMD (la ROM de area 0 vuelve a ser bytes planos)
//   KOFXI_POINT_HEALTH    "lado:frame:valor[:pin|cap];..." fija la salud del punto activo en el modo
//                         arcade (frame de invitado): `pin` escribe el valor cada frame, `cap` solo
//                         mientras la salud este por encima del objetivo (defecto: pin)
#include "kofxi_net.h"
#include "kofxi_input_snap.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
#include <map>
#include <cstring>
#include <filesystem>
#include <system_error>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include "aw_cart.h"
#include "aw_board.h"
#include "aw_flash.h"
#include "aw_input.h"
#include "aw_pad.h"
#include "direct_selection.h"
#include "g1_dma.h"
#include "kofxi_cheats.h"
#include "state_hash_sampling.h"
#include "uni_probe.h"
#include "uni_manual.h"
#include "versus.h"
#include "versus_resource_control.h"
#include "dream/runtime/maple/maple.h"
#include "dream/runtime/system.h"
#include "dream/runtime/sh4/ctx.h"
#include "dream/runtime/sh4/abi.h"

// Generated entry for the fight-scene transition observed at 0x8C0CA038. Declared here for the
// direct-entry experiment: the host calls the guest function with the live context instead of
// rebuilding its effects.
namespace dream::gen {
void fn_8c0ca038(dream::sh4::Ctx&, dream::Memory&);
void fn_8c079b32(dream::sh4::Ctx&, dream::Memory&);
void fn_8c0950cc(dream::sh4::Ctx&, dream::Memory&);
void fn_8c079918(dream::sh4::Ctx&, dream::Memory&);
void fn_8c081ce0(dream::sh4::Ctx&, dream::Memory&);
void fn_8c0668e4(dream::sh4::Ctx&, dream::Memory&);
void fn_8c0242c4(dream::sh4::Ctx&, dream::Memory&);
void fn_8c0e9028(dream::sh4::Ctx&, dream::Memory&);
void fn_8c0d6666(dream::sh4::Ctx&, dream::Memory&);
}

#ifndef KOFXI_DEFAULT_SAVE_DIR
#define KOFXI_DEFAULT_SAVE_DIR "recomp/saves"
#endif
#ifndef KOFXI_DEFAULT_DECRYPTED_DIR
#define KOFXI_DEFAULT_DECRYPTED_DIR "decrypted"
#endif

namespace {

// Mapa de ficheros en el espacio RomPtr de Flycast (naomi_roms.cpp, entrada "kofxi").
struct RomFile {
    const char* name;
    std::uint32_t offset;
};
constexpr RomFile kFiles[] = {
    {"ax3201p01.fmem1.dec", 0x00000000u}, {"ax3201m01.mrom1.dec", 0x02000000u},
    {"ax3202m01.mrom2.dec", 0x04000000u}, {"ax3203m01.mrom3.dec", 0x06000000u},
    {"ax3204m01.mrom4.dec", 0x0A000000u}, {"ax3205m01.mrom5.dec", 0x0C000000u},
    {"ax3206m01.mrom6.dec", 0x0E000000u}, {"ax3207m01.mrom7.dec", 0x12000000u},
};
constexpr std::uint32_t kRomSize = 0x14000000u;  // naomi_roms.cpp: size de kofxi

struct State {
    std::unique_ptr<kofxi::FileRomImage> rom;
    std::FILE* trace = nullptr;
    bool own_trace = false;
    std::unique_ptr<kofxi::AwCart> cart;
    std::unique_ptr<kofxi::G1Dma> g1;
    std::unique_ptr<kofxi::AmdFlash> flash;
    std::unique_ptr<kofxi::AwFlashDevice> flash_dev;
    std::unique_ptr<kofxi::AwBoard> board;
    dream::mem::NullRegion g2ext;
    kofxi::ButtonScript p2_script;
    std::FILE* flash_trace = nullptr;
    bool own_flash_trace = false;
    ~State() {
        cart.reset();  // imprime el resumen antes de cerrar la traza
        if (flash) {
            flash->flush();
            const auto& s = flash->stats;
            std::fprintf(stderr,
                         "kofxi flash: programs=%llu sector_erases=%llu chip_erases=%llu "
                         "autoselect=%llu resets=%llu bad_seq=%llu protected=%llu status_reads=%llu "
                         "wide_writes=%llu flushes=%llu\n",
                         (unsigned long long)s.programs, (unsigned long long)s.sector_erases,
                         (unsigned long long)s.chip_erases, (unsigned long long)s.autoselects,
                         (unsigned long long)s.resets, (unsigned long long)s.bad_sequences,
                         (unsigned long long)s.protected_ops, (unsigned long long)s.status_reads,
                         (unsigned long long)s.wide_writes, (unsigned long long)s.flushes);
        }
        if (board)
            std::fprintf(stderr,
                         "kofxi board: coin_reads=%llu coin_pulses=%llu unhandled_reads=%llu "
                         "unhandled_writes=%llu output=%02x maple_devs=%02x\n",
                         (unsigned long long)board->coin_reads, (unsigned long long)board->coin_pulses,
                         (unsigned long long)board->unhandled_reads,
                         (unsigned long long)board->unhandled_writes, board->digital_output(),
                         board->maple_devs());
        if (flash_trace && own_flash_trace)
            std::fclose(flash_trace);
        if (trace && own_trace)
            std::fclose(trace);
    }
};

State& state() {
    static State s;  // vive hasta el final del proceso: los dispositivos MMIO lo usan
    return s;
}

}  // namespace

namespace {
void register_flash(State& st, dream::System& sys) {
    if (const char* off = std::getenv("KOFXI_NO_FLASH"); off && *off && *off != '0')
        return;
    const char* senv = std::getenv("KOFXI_SAVE_DIR");
    const std::string dir = senv && *senv ? senv : KOFXI_DEFAULT_SAVE_DIR;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    st.flash = std::make_unique<kofxi::AmdFlash>();
    st.flash->set_path(dir + "/aw_bios_flash.bin");
    const char* how = "erased (0xFF)";
    if (st.flash->load()) {
        how = "loaded from save";

    } else if (const char* bios = std::getenv("KOFXI_AW_BIOS"); bios && *bios) {
        if (std::FILE* f = std::fopen(bios, "rb")) {
            if (std::fread(st.flash->data(), 1, kofxi::AmdFlash::kSize, f) == kofxi::AmdFlash::kSize) {
                st.flash->mark_dirty();
                how = "seeded from KOFXI_AW_BIOS";
            }
            std::fclose(f);
        }
    }
    // En red se juega con una copia de las partidas guardadas que no se escribe: la del anfitrion,
    // igual en los dos lados, y que la prueba sin red puede volver a usar tal cual.
    if (const char* net = std::getenv("KOFXI_NET"); net && *net) st.flash->set_path(std::string());
    if (const char* t = std::getenv("KOFXI_FLASH_TRACE"); t && *t) {
        if (std::string(t) == "-")
            st.flash_trace = stderr;
        else if ((st.flash_trace = std::fopen(t, "w")))
            st.own_flash_trace = true;
        st.flash->set_trace(st.flash_trace);
        st.flash->set_pc_source([&sys] { return sys.ctx.pc; });
    }
    st.flash_dev = std::make_unique<kofxi::AwFlashDevice>(*st.flash);
    sys.memory.map_mmio(kofxi::AwFlashDevice::kBase, kofxi::AwFlashDevice::kEnd, st.flash_dev.get());
    std::printf("kofxi flash: AMD BIOS flash at 0xA0000000 (%s/aw_bios_flash.bin, %s)\n",
                dir.c_str(), how);
}
}  // namespace

namespace {
void kofxi_direct_entry_vblank(dream::System& sys);
void task_trace_tick(dream::System& sys);
void kofxi_install_entry_trace(dream::System& sys);
void kofxi_install_read_watch(dream::System& sys);
void kofxi_install_mmio_watch(dream::System& sys);
void kofxi_install_ta_list_trace(dream::System& sys);
std::FILE* g_task_trace = nullptr;
int g_task_timer = -1;
std::uint64_t g_task_from = 0, g_task_to = 0;
unsigned g_task_every = 60;
std::FILE* g_entry_trace = nullptr;
std::string g_entry_dump_dir;
bool g_scene_dumped = false;
std::uint32_t g_scene_dump_value = 0, g_scene_dump_mask = 0xFFFFFFFFu;
std::string g_scene_dump_dir;
std::uint64_t g_frame_dump_value = ~0ull;
std::string g_frame_dump_dir;
bool g_frame_dumped = false;
bool g_scene_value_dumped = false;
std::uint64_t g_direct_entry_at = 0;
bool g_direct_entry_seeded = false, g_direct_entry_fired = false;
bool g_fight_entry_done = false;
}

void kofxi_register_devices(dream::System& sys) {
    State& st = state();
    kofxi_configure_manual_functions();
    kofxi_versus_init();
    kofxi_install_uni_probe(sys);
    kofxi_install_launch_trace(sys);
    kofxi_install_entry_trace(sys);
    kofxi_install_read_watch(sys);
    kofxi_install_mmio_watch(sys);
    kofxi_install_ta_list_trace(sys);
    if (const char* direct = std::getenv("KOFXI_DIRECT_ENTRY"); direct && *direct)
        g_direct_entry_at = std::strtoull(direct, nullptr, 0);
    if (const char* window = std::getenv("KOFXI_TASK_TRACE_FRAMES"); window && *window) {
        const char* colon = std::strchr(window, ':');
        if (colon) {
            g_task_from = std::strtoull(window, nullptr, 0);
            g_task_to = std::strtoull(colon + 1, nullptr, 0);
        }
    }
    if (const char* value = std::getenv("KOFXI_SCENE_DUMP_VALUE"); value && *value)
        g_scene_dump_value = static_cast<std::uint32_t>(std::strtoul(value, nullptr, 0));
    if (const char* mask = std::getenv("KOFXI_SCENE_DUMP_MASK"); mask && *mask)
        g_scene_dump_mask = static_cast<std::uint32_t>(std::strtoul(mask, nullptr, 0));
    if (const char* dir = std::getenv("KOFXI_SCENE_DUMP_DIR"); dir && *dir)
        g_scene_dump_dir = dir;
    if (const char* value = std::getenv("KOFXI_FRAME_DUMP_VALUE"); value && *value)
        g_frame_dump_value = std::strtoull(value, nullptr, 0);
    if (const char* dir = std::getenv("KOFXI_FRAME_DUMP_DIR"); dir && *dir)
        g_frame_dump_dir = dir;
    if (const char* every = std::getenv("KOFXI_TASK_TRACE_EVERY"); every && *every)
        g_task_every = static_cast<unsigned>(std::strtoul(every, nullptr, 0));
    if (const char* trace = std::getenv("KOFXI_TASK_TRACE"); trace && *trace) {
        g_task_trace = std::fopen(trace, "wb");
        if (!g_task_trace)
            std::fprintf(stderr, "kofxi tasks: cannot open %s\n", trace);
        else {
            g_task_timer = sys.sched.add("kofxi-task-trace", [&sys](std::uint64_t, std::uint64_t) {
                task_trace_tick(sys);
                sys.sched.request(g_task_timer, 200000);
            });
            sys.sched.request(g_task_timer, 200000);
        }
    }
    kofxi_install_text_probe(sys);
    register_flash(st, sys);
    if (const char* off = std::getenv("KOFXI_NO_CART"); off && *off && *off != '0')
        return;
    const char* env = std::getenv("KOFXI_DECRYPTED_DIR");
    const std::string dir = env && *env ? env : KOFXI_DEFAULT_DECRYPTED_DIR;

    st.rom = std::make_unique<kofxi::FileRomImage>(kRomSize);
    std::string err;
    if (!st.rom->map_file(dir + "/" + kFiles[0].name, kFiles[0].offset, &err)) {
        std::fprintf(stderr, "kofxi cart: %s (KOFXI_DECRYPTED_DIR=%s); sin cartucho\n", err.c_str(),
                     dir.c_str());
        st.rom.reset();
        return;
    }
    for (std::size_t i = 1; i < sizeof kFiles / sizeof kFiles[0]; ++i)
        if (!st.rom->map_file(dir + "/" + kFiles[i].name, kFiles[i].offset, &err))
            std::fprintf(stderr, "kofxi cart: aviso, %s (esa mask ROM leera ceros)\n", err.c_str());

    if (const char* t = std::getenv("KOFXI_CART_TRACE"); t && *t) {
        if (std::string(t) == "-")
            st.trace = stderr;
        else if ((st.trace = std::fopen(t, "w")))
            st.own_trace = true;
    }
    st.cart = std::make_unique<kofxi::AwCart>(*st.rom, st.trace);
    st.g1 = std::make_unique<kofxi::G1Dma>(sys.sched, sys.holly, sys.memory, st.cart.get());
    sys.memory.map_mmio(kofxi::AwCart::kBase, kofxi::AwCart::kEnd, st.cart.get());
    sys.memory.map_mmio(kofxi::G1Dma::kBase, kofxi::G1Dma::kEnd, st.g1.get());
    std::printf("kofxi cart: Atomiswave cart mapped (%s, mpr_offset=%08x)\n", dir.c_str(),
                st.cart->mpr_offset());
}

// Segundo gancho (patches/0004): sustituye "maple.attach(0, pad)". Mandos Atomiswave en los puertos
// A y B (Flycast: "two controllers needs to be on bus 0 and 1"), registros de placa (monedas por
// 0x600280; la ficha es el boton de moneda: `--press coin@60` mete una moneda de 1P) y el vacio
// G2-ext (0x01000000..0x01FFFFFF lee 0 como Flycast). El Controller de dream-recomp sigue vivo
// dentro del AwPad del puerto A: --press mueve su estado, y el AwPad lo traduce.
namespace {
// Forzado de salud del punto activo para el modo arcade, donde no corre el dispositivo de versus.
// El helper de versus solo necesita la imagen de memoria, asi que se reutiliza tal cual; lo que
// faltaba era un punto de llamada por frame en el camino de arcade, y el callback del mando de 2P
// se invoca en cada frame del bucle de maple.
struct ArcadePointHealth {
    unsigned side = 0;
    std::uint64_t at = 0;
    std::uint32_t value = 0;
    // A dense pin writes the value every frame, which replaces whatever the damage path wrote in
    // that same frame. A cap only writes while the active point's health is above the target, so the
    // damage and the KO bookkeeping that reads it keep their own value.
    bool cap = false;
    bool applied = false;
};
std::vector<ArcadePointHealth> g_arcade_point_health;
bool g_arcade_point_health_parsed = false;
std::uint64_t g_arcade_health_frame = ~0ull;
int g_arcade_health_timer = -1;

// Traza genérica de un rango de RAM guest, una muestra por frame. Se usa para
// localizar contadores de HUD (reloj, judgement) sin escribir nada. Formato
// KOFXI_RAM_TRACE="lo:hi:archivo" con direcciones guest en hex.
std::FILE* g_ram_trace = nullptr;
std::uint32_t g_ram_trace_lo = 0, g_ram_trace_hi = 0;
std::uint64_t g_ram_trace_frame = ~0ull;
std::uint64_t g_ram_trace_samples = 0;
int g_ram_trace_timer = -1;

// Hash de estado por frame para R04/F1: RAM principal, VRAM y Ctx. Una línea
// por muestra; opt-in y sin escrituras al guest.
std::FILE* g_state_hash = nullptr;
std::uint64_t g_state_hash_frame = ~0ull;
std::uint64_t g_state_hash_every = 1;
std::uint64_t g_state_hash_from = 0;
std::uint64_t g_state_hash_to = ~0ull;
std::uint64_t state_hash_bytes(std::uint64_t h, const void* data, std::size_t size) {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < size; ++i) {
        h ^= bytes[i];
        h *= 1099511628211ull;
    }
    return h;
}

// Escrituras de diagnóstico: KOFXI_RAM_POKE="addr:value[:size][@frame];..." con
// direcciones/valores en hex. Sin @frame se escribe cada frame; con @frame, una
// vez al llegar a ese frame. PC 0 para distinguirlo de un store del guest.
struct RamPoke {
    std::uint32_t address = 0;
    std::uint32_t value = 0;
    unsigned size = 16;
    std::uint64_t at = 0;
    bool sustained = false;
    bool done = false;
};
std::vector<RamPoke> g_ram_pokes;
std::uint64_t g_ram_poke_frame = ~0ull;
int g_ram_poke_timer = -1;

void parse_arcade_point_health() {
    g_arcade_point_health_parsed = true;
    const char* env = std::getenv("KOFXI_POINT_HEALTH");
    if (!env || !*env) return;
    // "lado:frame:valor[:pin|cap]" separados por ';' (lado 1 o 2, valor 0..0xFFFF). Sin modo, pin.
    std::string spec(env);
    std::size_t pos = 0;
    while (pos <= spec.size()) {
        const auto end = spec.find(';', pos);
        const std::string item = spec.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        pos = end == std::string::npos ? spec.size() + 1 : end + 1;
        if (item.empty()) continue;
        unsigned side = 0, value = 0;
        unsigned long long at = 0;
        char mode[8] = {0};
        const int fields = std::sscanf(item.c_str(), "%u:%llu:%u:%7s", &side, &at, &value, mode);
        const bool cap = fields == 4 && std::strcmp(mode, "cap") == 0;
        const bool pin = fields == 4 && std::strcmp(mode, "pin") == 0;
        if (fields >= 3 && (fields == 3 || cap || pin) && side >= 1u && side <= 2u && value <= 0xFFFFu) {
            g_arcade_point_health.push_back({side - 1u, at, value, cap});
            std::fprintf(stderr, "kofxi arcade health: lado %u frame %llu valor %u modo %s\n", side, at,
                         value, cap ? "cap" : "pin");
        } else {
            std::fprintf(stderr, "kofxi arcade health: control invalido '%s'\n", item.c_str());
        }
    }
}

void apply_arcade_point_health(dream::System& sys) {
    if (!g_arcade_point_health_parsed) parse_arcade_point_health();
    if (g_arcade_point_health.empty()) return;
    const auto frame = sys.spg.frames();
    // Una vez por frame de invitado, como el timer del sondeo de UNI: el callback del pad no se
    // invoca en cada frame, y con dos aplicaciones en 20000 frames el juego reescribia el valor.
    if (frame == g_arcade_health_frame) return;
    g_arcade_health_frame = frame;
    for (auto& control : g_arcade_point_health) {
        if (frame < control.at) continue;
        const auto team = 0x8C27CB54u + control.side * 0x1F8u;
        const auto point = sys.memory.read8(team + 0x53u);
        if (control.cap) {
            // Only lower the active point's health while it is above the target: the damage write
            // and the KO bookkeeping that reads it stay untouched, which is exactly what a dense pin
            // replaces (measured in f4-arcade-defeat-branch-2026-10-15.md §8.2).
            if (point >= 3u) continue;
            const auto address = team + 0x150u + point * 0x20u + 4u;
            const auto current = static_cast<std::int16_t>(sys.memory.read16(address));
            if (current <= static_cast<std::int16_t>(control.value)) continue;
        }
        // `apply_versus_point_health` rechaza `fight_frame != control.at`, asi que se le pasa el frame
        // actual: de lo contrario solo escribiria en el frame original y no seria un fijado.
        kofxi::VersusPointHealth request{control.side, frame, control.value, false};
        if (kofxi::apply_versus_point_health(sys.memory, request, frame, frame, 0u, stderr))
            kofxi::damage_boost_note_external_health_write(control.side, point,
                                                            static_cast<std::uint16_t>(control.value));
    }
}
}  // namespace

void kofxi_state_hash_vblank(dream::System& sys) {
    if (!g_state_hash) return;
    const auto frame = sys.spg.frames();
    if (frame == g_state_hash_frame) return;
    g_state_hash_frame = frame;
    if (!kofxi::state_hash_selected_frame(frame, g_state_hash_every, g_state_hash_from,
                                          g_state_hash_to))
        return;

    const std::uint64_t ram = state_hash_bytes(
        14695981039346656037ull, sys.memory.ram(), dream::mem::DcMemory::kRamSize);
    const std::uint64_t vram = state_hash_bytes(
        14695981039346656037ull, sys.memory.vram(), dream::mem::DcMemory::kVramSize);
    const std::uint64_t cpu = state_hash_bytes(
        14695981039346656037ull, &sys.ctx, sizeof sys.ctx);
    const std::uint64_t aram = state_hash_bytes(
        14695981039346656037ull, sys.memory.aram(), dream::mem::DcMemory::kAramSize);
    std::fprintf(g_state_hash, "%llu %016llx %016llx %016llx %016llx\n",
                 static_cast<unsigned long long>(frame),
                 static_cast<unsigned long long>(ram),
                 static_cast<unsigned long long>(vram),
                 static_cast<unsigned long long>(cpu),
                 static_cast<unsigned long long>(aram));
    if (frame % (g_state_hash_every * 60) == 0) std::fflush(g_state_hash);
}

// Read-only arcade flow trace: scene changes and per-second status. It exists to measure whether a
// match advances (round end, next stage) without interpreting screenshots, and it never writes RAM.
namespace {
std::FILE* g_flow = nullptr;
std::uint32_t g_flow_scene = 0xFFFFFFFFu;
std::uint32_t g_flow_result = 0xFFFFFFFFu;
int g_flow_timer = -1;

std::uint64_t g_flow_frame = ~0ull;

unsigned flow_read(const unsigned char* ram, unsigned offset, unsigned size = 4) {
    unsigned value = 0;
    std::memcpy(&value, ram + offset, size);
    return value;
}

unsigned flow_health(const unsigned char* ram, unsigned side) {
    const auto team = 0x27CB54u + side * 0x1F8u;
    const auto point = flow_read(ram, team + 0x53u, 1);
    if (point >= 3u) return 0xFFFFu;
    return flow_read(ram, team + 0x150u + point * 0x20u + 4u, 2);
}

void flow_tick(dream::System& sys) {
    const auto frame = sys.spg.frames();
    if (frame == g_flow_frame) return;  // the scheduler fires more than once per guest frame
    g_flow_frame = frame;
    const auto* ram = sys.memory.ram();
    const auto scene = flow_read(ram, 0x27CB64u);
    const auto result = flow_read(ram, 0x27CA8Au, 2);
    const bool changed = scene != g_flow_scene || result != g_flow_result;
    if (!changed && frame % 60 != 0) return;
    g_flow_scene = scene;
    g_flow_result = result;
    std::fprintf(g_flow,
        "{\"kind\":\"arcade_flow\",\"frame\":%llu,\"scene\":%u,\"changed\":%s,"
        "\"clock\":%u,\"timeover\":%u,\"result\":%u,\"gate\":%u,"
        "\"p1\":{\"point\":%u,\"health\":%u,\"team\":[%u,%u,%u]},"
        "\"p2\":{\"point\":%u,\"health\":%u,\"team\":[%u,%u,%u]}}\n",
        static_cast<unsigned long long>(frame), scene, changed ? "true" : "false",
        flow_read(ram, 0x27CB78u, 2),
        static_cast<unsigned>((flow_read(ram, 0x35BF24u) >> 18) & 1u), result,
        flow_read(ram, 0x369E19u, 1),
        flow_read(ram, 0x27CB54u + 0x53u, 1), flow_health(ram, 0),
        flow_read(ram, 0x27CB54u + 0x150u, 1), flow_read(ram, 0x27CB54u + 0x170u, 1),
        flow_read(ram, 0x27CB54u + 0x190u, 1),
        flow_read(ram, 0x27CB54u + 0x1F8u + 0x53u, 1), flow_health(ram, 1),
        flow_read(ram, 0x27CB54u + 0x1F8u + 0x150u, 1),
        flow_read(ram, 0x27CB54u + 0x1F8u + 0x170u, 1),
        flow_read(ram, 0x27CB54u + 0x1F8u + 0x190u, 1));
    std::fflush(g_flow);
}
}  // namespace

namespace {
// Read-only task-list trace for the direct-entry comparison: walks the scheduler's priority lists
// and prints the callbacks that are actually registered.
std::uint64_t g_task_frame = ~0ull;

void task_trace_tick(dream::System& sys) {
    if (g_frame_dump_value != ~0ull && !g_frame_dumped && !g_frame_dump_dir.empty() &&
        sys.spg.frames() == g_frame_dump_value) {
        g_frame_dumped = true;
        std::FILE* f = std::fopen((g_frame_dump_dir + "/frame.ram").c_str(), "wb");
        if (f) { std::fwrite(sys.memory.ram(), 1, dream::mem::DcMemory::kRamSize, f); std::fclose(f); }
        f = std::fopen((g_frame_dump_dir + "/frame.cpu.bin").c_str(), "wb");
        if (f) { std::fwrite(&sys.ctx, 1, sizeof(sys.ctx), f); std::fclose(f); }
        std::fprintf(stderr, "frame dump: %llu\n",
                     static_cast<unsigned long long>(sys.spg.frames()));
    }
    if (g_scene_dump_value && !g_scene_value_dumped && !g_scene_dump_dir.empty() &&
        (flow_read(sys.memory.ram(), 0x27CB64u) & g_scene_dump_mask) ==
            (g_scene_dump_value & g_scene_dump_mask)) {
        g_scene_value_dumped = true;
        std::FILE* f = std::fopen((g_scene_dump_dir + "/scene-target.ram").c_str(), "wb");
        if (f) {
            std::fwrite(sys.memory.ram(), 1, dream::mem::DcMemory::kRamSize, f);
            std::fclose(f);
        }
        f = std::fopen((g_scene_dump_dir + "/scene-target.cpu.bin").c_str(), "wb");
        if (f) { std::fwrite(&sys.ctx, 1, sizeof(sys.ctx), f); std::fclose(f); }
        std::fprintf(stderr, "scene dump: %08x at frame %llu\n", g_scene_dump_value,
                     static_cast<unsigned long long>(sys.spg.frames()));
    }
    if (!g_task_trace) return;
    const auto frame = sys.spg.frames();
    if (frame == g_task_frame) return;
    const bool windowed = g_task_to > g_task_from;
    if (windowed) {
        if (frame < g_task_from || frame > g_task_to) return;
    } else if (frame % g_task_every != 0) {
        return;
    }
    g_task_frame = frame;
    const auto* ram = sys.memory.ram();
    std::fprintf(g_task_trace,
                 "{\"kind\":\"tasks\",\"frame\":%llu,\"scene\":%u,\"selector\":%u,"
                 "\"resource\":%u,\"lists\":[",
                 static_cast<unsigned long long>(frame), flow_read(ram, 0x27CB64u),
                 flow_read(ram, 0x369956u, 1), flow_read(ram, 0x217544u, 1));
    bool first = true;
    for (unsigned priority = 0; priority < 16; ++priority) {
        auto task = flow_read(ram, 0x18F444u + priority * 8);
        for (unsigned n = 0; n < 64 && task >= 0x8C000000u && task < 0x8D000000u; ++n) {
            const auto off = task & 0xFFFFFFu;
            const auto data = flow_read(ram, off + 0x10);
            std::fprintf(g_task_trace,
                         "%s{\"priority\":%u,\"task\":%u,\"callback\":%u,\"data\":%u,"
                         "\"data0\":%u,\"data4\":%u}",
                         first ? "" : ",", priority, task, flow_read(ram, off + 8), data,
                         data >= 0x8C000000u && data < 0x8D000000u
                             ? flow_read(ram, (data & 0xFFFFFFu))
                             : 0u,
                         data >= 0x8C000000u && data < 0x8D000000u
                             ? flow_read(ram, (data & 0xFFFFFFu) + 4)
                             : 0u);
            first = false;
            const auto next = flow_read(ram, off + 0x14);
            if (next == task || next < 0x8C000000u || next >= 0x8D000000u) break;
            task = next;
        }
    }
    std::fputs("]}\n", g_task_trace);
    std::fflush(g_task_trace);
}
}  // namespace

// Experimental direct entry: seed the team/order state the captured 0x8C0CA038 entry expects and
// call that guest function, instead of driving the selection screens. This is an explicit product
// override, not natural gameplay; it never fabricates R01 fixtures.
// Runs at the vblank boundary, outside guest execution. run_guest gives the transition a real
// guest frame; calling it from a scheduler callback does not and aborts.
void kofxi_direct_entry_vblank(dream::System& sys) {
    const auto frame = sys.spg.frames();
    // Palette RAM lives in the PVR block at 0xA05F9000 (1024 ARGB entries). Dumping it at chosen
    // frames shows whether the character palettes were uploaded at all.
    if (const char* dir = std::getenv("KOFXI_PALETTE_DUMP_DIR"); dir && *dir) {
        static const char* frames_env = std::getenv("KOFXI_PALETTE_DUMP_FRAMES");
        static std::set<std::uint64_t> frames = [] {
            std::set<std::uint64_t> out;
            if (const char* list = std::getenv("KOFXI_PALETTE_DUMP_FRAMES"); list && *list) {
                std::string rest = list;
                while (!rest.empty()) {
                    const auto comma = rest.find(',');
                    out.insert(std::strtoull(rest.substr(0, comma).c_str(), nullptr, 0));
                    rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
                }
            }
            return out;
        }();
        (void)frames_env;
        if (frames.count(frame)) {
            char name[512];
            std::snprintf(name, sizeof name, "%s/palette-%llu.bin", dir,
                          static_cast<unsigned long long>(frame));
            if (std::FILE* f = std::fopen(name, "wb")) {
                for (unsigned i = 0; i < 1024; ++i) {
                    const std::uint32_t v = sys.memory.read32(0xA05F9000u + i * 4u);
                    std::fwrite(&v, 4, 1, f);
                }
                std::fclose(f);
                std::fprintf(stderr, "palette dump: %s\n", name);
            }
        }
    }
    // Diagnostic: copy a palette RAM dump (natural run) into the PVR block, to test whether the
    // green character is a palette upload problem. Host intervention, not natural gameplay.
    if (const char* path = std::getenv("KOFXI_PALETTE_LOAD"); path && *path) {
        static const std::uint64_t at = [] {
            const char* v = std::getenv("KOFXI_PALETTE_LOAD_FRAME");
            return v ? std::strtoull(v, nullptr, 0) : 0ull;
        }();
        if (at && frame == at) {
            if (std::FILE* f = std::fopen(path, "rb")) {
                std::uint32_t v = 0;
                for (unsigned i = 0; i < 1024; ++i) {
                    if (std::fread(&v, 4, 1, f) != 1) break;
                    sys.memory.write32(0xA05F9000u + i * 4u, v);
                }
                std::fclose(f);
                std::fprintf(stderr, "palette load: %s at frame %llu\n", path,
                             static_cast<unsigned long long>(frame));
            }
        }
    }
    // VRAM dump for the Sec22 -> VRAM mapping: writes the full 8 MiB at chosen frames.
    if (const char* dir = std::getenv("KOFXI_VRAM_DUMP_DIR"); dir && *dir) {
        static std::set<std::uint64_t> vram_frames = [] {
            std::set<std::uint64_t> out;
            if (const char* list = std::getenv("KOFXI_VRAM_DUMP_FRAMES"); list && *list) {
                std::string rest = list;
                while (!rest.empty()) {
                    const auto comma = rest.find(',');
                    out.insert(std::strtoull(rest.substr(0, comma).c_str(), nullptr, 0));
                    rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
                }
            }
            return out;
        }();
        if (vram_frames.count(frame)) {
            char name[512];
            std::snprintf(name, sizeof name, "%s/vram-%llu.bin", dir,
                          static_cast<unsigned long long>(frame));
            if (std::FILE* f = std::fopen(name, "wb")) {
                std::fwrite(sys.memory.vram(), 1, dream::mem::DcMemory::kVramSize, f);
                std::fclose(f);
                std::fprintf(stderr, "vram dump: %s\n", name);
            }
        }
    }
    // C.2 preload prototype: replay the captured upload records into VRAM ahead of the frames in
    // which the guest performs them. The payload is byte-identical, so parity must hold; the pass
    // has a byte budget and measures its own host time.
    if (const char* path = std::getenv("KOFXI_PRELOAD_UPLOADS"); path && *path) {
        static const std::uint64_t at = [] {
            const char* v = std::getenv("KOFXI_PRELOAD_AT");
            return v ? std::strtoull(v, nullptr, 0) : 0ull;
        }();
        if (at && frame == at) {
            const char* budget_env = std::getenv("KOFXI_PRELOAD_BUDGET");
            const std::uint64_t budget = budget_env ? std::strtoull(budget_env, nullptr, 0) : (1u << 20);
            const char* window_env = std::getenv("KOFXI_PRELOAD_WINDOW");
            const std::uint64_t window = window_env ? std::strtoull(window_env, nullptr, 0) : 600;
            const auto started = std::chrono::steady_clock::now();
            std::FILE* f = std::fopen(path, "rb");
            std::uint64_t records = 0, bytes = 0;
            if (f) {
                for (;;) {
                    std::uint64_t when = 0;
                    std::uint32_t dst = 0, src = 0, len = 0;
                    if (std::fread(&when, 8, 1, f) != 1) break;
                    if (std::fread(&dst, 4, 1, f) != 1) break;
                    if (std::fread(&src, 4, 1, f) != 1) break;
                    if (std::fread(&len, 4, 1, f) != 1) break;
                    const std::uint32_t keep = std::min(len, 0x1000u);
                    if (bytes + keep > budget) {
                        std::fseek(f, static_cast<long>(keep), SEEK_CUR);
                        continue;
                    }
                    const char* from_env = std::getenv("KOFXI_PRELOAD_FROM");
                    const std::uint64_t from = from_env ? std::strtoull(from_env, nullptr, 0) : at;
                    if (when < from || when >= at + window) {
                        std::fseek(f, static_cast<long>(keep), SEEK_CUR);
                        continue;
                    }
                    std::uint8_t* vram = sys.memory.vram();
                    if (dst + keep > dream::mem::DcMemory::kVramSize) {
                        std::fseek(f, static_cast<long>(keep), SEEK_CUR);
                        continue;
                    }
                    if (std::fread(vram + dst, 1, keep, f) != keep) break;
                    ++records;
                    bytes += keep;
                }
                std::fclose(f);
            }
            const double ms = std::chrono::duration<double, std::milli>(
                                  std::chrono::steady_clock::now() - started)
                                  .count();
            std::fprintf(stderr, "preload: %llu records, %llu bytes, %.2f ms at frame %llu\n",
                         static_cast<unsigned long long>(records),
                         static_cast<unsigned long long>(bytes), ms,
                         static_cast<unsigned long long>(frame));
            std::fflush(stderr);
        }
    }
    // Seed just the resource table region from a natural dump, without re-running the scene entry
    // (which fills it but also resets the TA/render state).
    if (const char* path = std::getenv("KOFXI_RESOURCE_SEED"); path && *path) {
        static const std::uint64_t at = [] {
            const char* v = std::getenv("KOFXI_RESOURCE_SEED_AT");
            return v ? std::strtoull(v, nullptr, 0) : 0ull;
        }();
        if (at && frame == at) {
            if (std::FILE* f = std::fopen(path, "rb")) {
                std::uint8_t* ram = sys.memory.ram();
                const char* offset_env = std::getenv("KOFXI_RESOURCE_SEED_OFFSET");
                const char* size_env = std::getenv("KOFXI_RESOURCE_SEED_SIZE");
                const std::uint32_t offset = offset_env ? static_cast<std::uint32_t>(std::strtoul(offset_env, nullptr, 0)) : 0x217000u;
                const std::size_t want = size_env ? static_cast<std::size_t>(std::strtoul(size_env, nullptr, 0)) : 0x1000u;
                const std::size_t got = std::fread(ram + offset, 1, want, f);
                std::fclose(f);
                std::fprintf(stderr, "resource seed: %zu bytes at frame %llu\n", got,
                             static_cast<unsigned long long>(frame));
            }
        }
    }
    const char* mode_early = std::getenv("KOFXI_MODE_SEED_EARLY");
    const std::uint64_t mode_when =
        (mode_early && *mode_early) ? (g_direct_entry_at > 10 ? g_direct_entry_at - 10 : 0)
                                    : g_direct_entry_at + 100;
    if (std::getenv("KOFXI_MODE_SEED") && g_direct_entry_at && frame == mode_when) {
        sys.memory.write32(0x8C27CB5Cu, 0x100u);
        sys.memory.write32(0x8C27CB68u, 1u);
        sys.memory.write32(0x8C27CB6Cu, 1u);
        sys.memory.write32(0x8C27CB84u, 0x1A0Eu);
        std::fprintf(stderr, "mode seed at frame %llu\n",
                     static_cast<unsigned long long>(frame));
    }
    if (!g_direct_entry_at) return;
    // Register the scene task through the game's own scheduler: 0x079918 stores the pushed stack
    // argument in node+0x10, which is the data block 0x8C081CE0 expects. Letting the dispatcher call
    // it (instead of a host loop) keeps the per-frame timing and does not double-run the task.
    if (std::getenv("KOFXI_DIRECT_TASK_REG") && !kofxi_versus_active() && g_direct_entry_at > 1350 &&
        frame + 1350 == g_direct_entry_at) {
        constexpr std::uint32_t data = 0x8C18F4A0u;
        for (unsigned i = 0; i < 0x40; i += 4) sys.memory.write32(data + i, 0);
        sys.memory.write32(data + 0x08, 0x807FCu);
        const auto saved = sys.ctx;
        sys.ctx.r[15] -= 4;
        sys.memory.write32_at(0, sys.ctx.r[15], data);
        sys.ctx.r[7] = 4;
        sys.ctx.r[6] = 9;
        sys.ctx.r[5] = 0x8C111004u;
        sys.ctx.r[4] = 0x8C081CE0u;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c079918);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: scene task registered at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }

    // The natural scene manager replaces its tasks when the scene changes. Our forced scene steps do
    // not, so the selection task would keep running into the fight and reset the round. Drop the
    // lists once the palette upload has happened, before stepping the scenes.
    if (std::getenv("KOFXI_DIRECT_TASK_REG") && !kofxi_versus_active() && g_direct_entry_at > 1290 &&
        frame + 1290 == g_direct_entry_at) {
        for (unsigned priority = 0; priority < 16; ++priority) {
            sys.memory.write32(0x8C18F444u + priority * 8u, 0u);
            sys.memory.write32(0x8C18F448u + priority * 8u, 0u);
        }
        std::fprintf(stderr, "direct entry: task lists cleared at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }

    // Diagnostic: drive the scene task 0x8C081CE0 the way the dispatcher does (callback receives
    // the task node in r4), so its per-frame branch can upload palettes.
    const char* task_mode = std::getenv("KOFXI_DIRECT_TASK");
    const bool task_selection_window = task_mode && task_mode[0] != '2' &&
                                       g_direct_entry_at > 1400 && frame + 1400 >= g_direct_entry_at &&
                                       frame + 1200 <= g_direct_entry_at;
    const bool task_fight_window = task_mode && task_mode[0] == '2' && g_direct_entry_fired &&
                                   frame <= g_direct_entry_at + 300;
    if (task_selection_window || task_fight_window) {
        const auto saved = sys.ctx;
        constexpr std::uint32_t node = 0x8C18F460u;
        constexpr std::uint32_t data = 0x8C18F4A0u;
        static bool initialised = false;
        if (!initialised) {
            initialised = true;
            sys.memory.write32(node + 0x00, 0);
            sys.memory.write32(node + 0x04, 9);
            sys.memory.write32(node + 0x08, 0x8C081CE0u);
            sys.memory.write32(node + 0x0C, 0);
            sys.memory.write32(node + 0x10, data);
            sys.memory.write32(node + 0x14, 0);
            sys.memory.write32(node + 0x20, 0x6F480000u);
            sys.memory.write32(node + 0x38, 0xFEu);
            sys.memory.write32(node + 0x3C, 0x8C0D8084u);
            sys.memory.write32(data + 0x08, 0x807FCu);
        }
        sys.ctx.r[4] = node;
        sys.ctx.r[5] = 0x8C213C54u;
        sys.ctx.r[15] -= 256;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c081ce0);
        sys.ctx = saved;
        if (frame % 60 == 0)
            std::fprintf(stderr, "direct task: tick at frame %llu\n",
                         static_cast<unsigned long long>(frame));
    }

    // A versus profile drives selection; an Arcade capture/replay only observes or feeds inputs.
    // Do not mistake the latter for a completed selection when diagnosing direct entry.
    const bool selection_done = kofxi_versus_active() && !kofxi_versus_arcade_capture();
    const auto run_scene_entry = [&sys]() {
        const auto saved = sys.ctx;
        sys.ctx.r[4] = 0x8C18F444u;
        sys.ctx.r[5] = 0x8C213C54u;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c081ce0);
        sys.ctx = saved;
    };
    const auto run_scene_step = [&sys, &run_scene_entry](std::uint32_t scene) {
        const auto saved = sys.ctx;
        sys.ctx.r[4] = scene;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c0950cc);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: scene step %04x at frame %llu\n", scene,
                     static_cast<unsigned long long>(sys.spg.frames()));
        std::fflush(stderr);
    };
    // The selection scene constructor: resets the scene, sets 0x0300 and enqueues the selection
    // callback 0x8C066974, which registers the scene's tasks (including 0x8C081CE0).
    // Opt-in experiment: use the natural cancellation entry, which retires scene tasks and
    // registers 0D9134 through 0D8B84. Let its multi-frame cleanup run under the guest scheduler;
    // do not call the destructor body or free the arena backing directly from the host.
    const bool scene_cleanup = std::getenv("KOFXI_DIRECT_SCENE_CLEANUP") != nullptr;
    if (scene_cleanup && !selection_done && frame == 800) {
        const auto saved = sys.ctx;
        sys.ctx.r[15] -= 256;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c0d6666);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: guest scene cancellation requested at frame %llu\n",
                     static_cast<unsigned long long>(frame));
    }
    const bool cleanup_pending = scene_cleanup && !selection_done && frame >= 1000 &&
        (sys.memory.read32(0x8C131A30u) != 0 || sys.memory.read32(0x8C131E60u) != 0 ||
         // This state byte is reused by subsequent selection activity. Check completion when
         // handing off to selection, not again thousands of frames later.
         (frame == 1000 && !kofxi::direct_scene_cleanup_complete(
             sys.memory.read32(0x8C131A30u), sys.memory.read32(0x8C131E60u),
             sys.memory.read8(0x8C369956u))));
    if (cleanup_pending && (frame == 1000 || frame == g_direct_entry_at)) {
        std::fprintf(stderr, "direct entry: cleanup gate blocked at frame %llu: backing=%08x "
                     "arena=%08x state=%u; refusing next entry\n",
                     static_cast<unsigned long long>(frame), sys.memory.read32(0x8C131A30u),
                     sys.memory.read32(0x8C131E60u), sys.memory.read8(0x8C369956u));
        g_direct_entry_fired = true;
        return;
    }
    if (std::getenv("KOFXI_DIRECT_SELECT") && !selection_done && frame == 1000) {
        const auto saved = sys.ctx;
        sys.ctx.r[4] = 0;
        sys.ctx.r[15] -= 256;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c0668e4);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: selection constructor at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }

    // 0x8C081CE0 is the scene entry (it copies constants and fills the resource table), not a task
    // callback: the natural path calls it with r4 = task-list base and r5 = scene context. Call it
    // that way before the scene progression, instead of registering it as a task.
    if (std::getenv("KOFXI_DIRECT_SCENE_ENTRY") && !selection_done && g_direct_entry_at > 1400 &&
        frame + 1400 == g_direct_entry_at) {
        const auto saved = sys.ctx;
        sys.memory.write32(0x8C27CB64u, 0x02010300u);
        sys.ctx.r[4] = 0x8C18F444u;
        sys.ctx.r[5] = 0x8C213C54u;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c081ce0);
        if (const char* mode = std::getenv("KOFXI_DIRECT_SCENE_ENTRY"); mode && mode[0] == '3') {
            // Fill the resource table with a valid own frame, but in the same tick as the scene
            // entry so the game's render tasks are registered afterwards, not before.
            sys.ctx.r[4] = 0x8C18F444u;
            sys.ctx.r[15] -= 256;
            sys.ctx.r[5] = sys.ctx.r[15] + 8;
            dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c081ce0);
        }
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: scene entry 0x02010300 at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }
    // Natural second call: 29 frames later the game calls the same entry again with a stack-like
    // r5, and that is the call that fills the character resource table (0x8C21768C).
    const char* scene_entry_mode = std::getenv("KOFXI_DIRECT_SCENE_ENTRY");
    if (scene_entry_mode && scene_entry_mode[0] == '2' && !selection_done &&
        g_direct_entry_at > 1371 && frame + 1371 == g_direct_entry_at) {
        const auto saved = sys.ctx;
        sys.memory.write32(0x8C27CB64u, 0x02010300u);
        sys.ctx.r[4] = 0x8C18F444u;
        // Passing the raw 0x8C00EF07 from the natural trace wrote over the live guest stack and
        // corrupted the frame. Give the call its own frame instead and point r5 inside it.
        sys.ctx.r[15] -= 256;
        sys.ctx.r[5] = sys.ctx.r[15] + 8;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c081ce0);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: scene entry 2nd call at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }
    // Register the resource loader 0x8C081CE0 exactly as the selection does (079918 with priority
    // 9, context 0x8C111004 and a zero stack argument), so the scheduler runs it in guest context.
    if (std::getenv("KOFXI_DIRECT_LOADER") && !selection_done && g_direct_entry_at > 1100 &&
        frame + 1100 == g_direct_entry_at) {
        const auto saved = sys.ctx;
        sys.ctx.r[15] -= 4;
        sys.memory.write32_at(0, sys.ctx.r[15], 0);
        sys.ctx.r[7] = 4;
        sys.ctx.r[6] = 9;
        sys.ctx.r[5] = 0x8C111004u;
        sys.ctx.r[4] = 0x8C081CE0u;
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c079918);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: resource loader registered at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
    }
    // Reproduce the natural progression 0x0300 -> 0x0301 -> 0x0302 so the scene loaders run before
    // the fight transition; jumping straight to 0x0302 leaves the resource table empty.
    if (!selection_done && !std::getenv("KOFXI_DIRECT_NO_STEPS")) {
        if (g_direct_entry_at > 1200 && frame + 1200 == g_direct_entry_at)
            run_scene_step(0x0300u);
        if (g_direct_entry_at > 900 && frame + 900 == g_direct_entry_at)
            run_scene_step(0x0301u);
        if (g_direct_entry_at > 600 && frame + 600 == g_direct_entry_at)
            run_scene_step(0x0302u);
    } else if (!selection_done && frame + 601 == g_direct_entry_at) {
        // Without the forced steps the previous scene must still be 0x0302 so 0x0950CC produces
        // 0x03020303 when the transition runs.
        sys.memory.write16(0x8C27CB64u, 0x0302u);
    }
    // Seed the confirmed selection (selector 5, human P1) *before* the scene entry: the natural
    // path reaches 0x02010300 with the team already chosen, and the scene entry reads that state.
    const bool direct_select = std::getenv("KOFXI_DIRECT_SELECT") != nullptr;
    if (!selection_done && !g_direct_entry_seeded &&
        ((direct_select && frame == 900) || (!direct_select && frame + 1600 == g_direct_entry_at))) {
        g_direct_entry_seeded = true;
        const unsigned teams[2][3] = {{0, 1, 2}, {7, 6, 9}};
        for (unsigned side = 0; side < 2; ++side) {
            const auto team = 0x8C27CB54u + side * 0x1F8u;
            sys.memory.write8(team + 0x5A, static_cast<std::uint8_t>(side + 1));
            sys.memory.write8(team + 0x55, 3);
            sys.memory.write8(team + 0x53, 0);
            sys.memory.write8(team + 1, 0);
            for (unsigned slot = 0; slot < 3; ++slot) {
                sys.memory.write8(team + 0x150 + slot * 0x20, teams[side][slot]);
                sys.memory.write8(team + 0x78 + slot, slot);
                sys.memory.write8(team + 0x15C + slot * 0x20,
                                  static_cast<std::uint8_t>(slot == 0 ? 0x80 : slot));
            }
        }
        sys.memory.write8(0x8C369956u, 5);
        sys.memory.write8(0x8C18F1FEu, 10);
        // Stage/mode header words that the selection leaves set and the direct path lacked
        // (diff of scene-target.ram against scene-02010303.ram).
        sys.memory.write32(0x8C27CB5Cu, 0x300u);
        sys.memory.write32(0x8C27CA88u, 0x300u);
        sys.memory.write32(0x8C27CB68u, 0x101u);
        sys.memory.write32(0x8C27CB6Cu, 0x101u);
        sys.memory.write32(0x8C27CB84u, 0x129Du);
        sys.memory.write32(0x8C27CA7Cu, 0x520000u);
        std::fprintf(stderr, "direct entry: teams seeded at frame %llu\n",
                     static_cast<unsigned long long>(frame));
    }
    if (g_direct_entry_fired && !g_scene_dumped && !g_entry_dump_dir.empty() &&
        flow_read(sys.memory.ram(), 0x27CB64u) == 0x02010303u) {
        g_scene_dumped = true;
        std::FILE* f = std::fopen((g_entry_dump_dir + "/scene-02010303.ram").c_str(), "wb");
        if (f) {
            std::fwrite(sys.memory.ram(), 1, dream::mem::DcMemory::kRamSize, f);
            std::fclose(f);
        }
        f = std::fopen((g_entry_dump_dir + "/scene-02010303.cpu.bin").c_str(), "wb");
        if (f) { std::fwrite(&sys.ctx, 1, sizeof(sys.ctx), f); std::fclose(f); }
        std::fprintf(stderr, "direct entry: dumped scene 0x02010303 at frame %llu\n",
                     static_cast<unsigned long long>(frame));
    }
    if (!g_direct_entry_fired && frame == g_direct_entry_at) {
        if (!selection_done && std::getenv("KOFXI_DIRECT_PREPARE_TEAMS")) {
            kofxi::DirectTeams teams{};
            for (unsigned side = 0; side < 2; ++side)
                for (unsigned slot = 0; slot < 3; ++slot)
                    teams[side][slot] = sys.memory.read8(
                        0x8C27CB54u + side * 0x1F8u + 0x150u + slot * 0x20u);
            if (!kofxi::prepare_direct_team_records(sys.memory, teams)) {
                std::fprintf(stderr, "direct entry: invalid teams; transition not scheduled\n");
                g_direct_entry_fired = true;
                return;
            }
            std::fprintf(stderr, "direct entry: team ID/color/variant committed at frame %llu\n",
                         static_cast<unsigned long long>(frame));
        }
        g_direct_entry_fired = true;
        std::fprintf(stderr, "direct entry: run_guest 0x8C0CA038 at frame %llu\n",
                     static_cast<unsigned long long>(frame));
        std::fflush(stderr);
        // Without selection (Arcade from title) the natural path drains the previous scene's tasks
        // before changing scene; reproduce that. With the versus driver the scene manager does it.
        if (!selection_done) {
            for (unsigned priority = 0; priority < 16; ++priority)
                sys.memory.write32(0x8C18F444u + priority * 8u, 0u);
        }
        // Diagnostic only: the forced transition skips scene destructors, retaining old guest
        // texture allocations. Exercise the guest's own pool teardown after retiring those tasks,
        // before the fight installs its resources. Never change headers or suppress failed draws.
        if (!selection_done && std::getenv("KOFXI_DIRECT_TEXTURE_RESET")) {
            const auto saved = sys.ctx;
            sys.ctx.r[15] -= 256;
            dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c0242c4);
            sys.ctx = saved;
            std::fprintf(stderr, "direct entry: guest texture pool released at frame %llu\n",
                         static_cast<unsigned long long>(frame));
        }
        // Diagnostic only: natural scene exit clears the file loader's arena override via
        // 0E9028. This does not free that arena or prove that its old owners are retired.
        if (!selection_done && std::getenv("KOFXI_DIRECT_FILE_ARENA_RESET")) {
            const auto saved = sys.ctx;
            sys.ctx.r[15] -= 256;
            dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c0e9028);
            sys.ctx = saved;
            std::fprintf(stderr, "direct entry: guest file arena override cleared at frame %llu\n",
                         static_cast<unsigned long long>(frame));
        }
        // Install the transition callback in the persistent scene context (079B32 writes +8).
        // The guest scene scheduler, not this vblank hook, executes the transition body.
        const auto saved = sys.ctx;
        sys.ctx.r[4] = 0x8C0CA038u;   // callback
        sys.ctx.r[5] = 0x8C213C54u;   // context captured with the natural entry
        dream::sh4::run_guest(sys.ctx, sys.memory, dream::gen::fn_8c079b32);
        sys.ctx = saved;
        std::fprintf(stderr, "direct entry: returned, scene %08x\n",
                     sys.memory.read32(0x8C27CB64u));
        std::fflush(stderr);
    }
}

namespace {
// Read-only, bounded trace of list registration and sentinel-producing RAM stores. Exact store
// PCs come from the emitter, not ctx.pc (which can still identify an earlier basic block).
void kofxi_install_ta_list_trace(dream::System& sys) {
    const char* path = std::getenv("KOFXI_TA_LIST_TRACE");
    if (!path || !*path) return;
    const char* window = std::getenv("KOFXI_TA_LIST_FRAMES");
    unsigned long long first = 0, last = 0;
    char extra = 0;
    if (!window || std::sscanf(window, "%llu:%llu%c", &first, &last, &extra) != 2 ||
        last < first) {
        std::fprintf(stderr, "ta list trace: requires KOFXI_TA_LIST_FRAMES=first:last\n");
        return;
    }
    auto file = std::shared_ptr<std::FILE>(std::fopen(path, "wb"), [](std::FILE* f) {
        if (f) std::fclose(f);
    });
    if (!file) {
        std::fprintf(stderr, "ta list trace: cannot open %s\n", path);
        return;
    }
    const char* watch_env = std::getenv("KOFXI_TA_LIST_WATCH");
    const auto watch = watch_env ? static_cast<std::uint32_t>(std::strtoul(watch_env, nullptr, 0)) : 0u;
    const bool trace_resolve = std::getenv("KOFXI_TA_LIST_RESOLVE") != nullptr;
    using ResolveKey = std::pair<std::uint32_t, std::uint32_t>;  // PR, entry SP
    using ResolveInput = std::pair<std::uint32_t, std::uint32_t>;  // resource, index
    auto pending = std::make_shared<std::map<ResolveKey, ResolveInput>>();
    if (trace_resolve) {
        auto previous_return = std::move(dream::sh4::guest_call_return_hook);
        dream::sh4::guest_call_return_hook = [&sys, previous_return, file, pending, first, last,
                                            step_count = 0u, allocation_count = 0u](
                dream::sh4::Ctx& ctx, dream::Memory& memory, std::uint32_t target,
                std::uint32_t caller, std::uint32_t return_pc) mutable {
            if (previous_return) previous_return(ctx, memory, target, caller, return_pc);
            // RAM-backed asynchronous file loads can fail before texture resolution begins.
            // Observe the allocator return independently of pending texture requests.
            if (target == 0x8C02364Eu && sys.spg.frames() >= first &&
                sys.spg.frames() <= last && allocation_count <= 20000u) {
                if (allocation_count++ == 20000u)
                    std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"ram_alloc\"}\n");
                else
                    std::fprintf(file.get(), "{\"kind\":\"ram_alloc_return\",\"frame\":%llu,"
                                 "\"caller\":%u,\"result\":%u}\n",
                                 static_cast<unsigned long long>(sys.spg.frames()), caller, ctx.r[0]);
            }
            if (!pending->empty() && sys.spg.frames() >= first && sys.spg.frames() <= last &&
                (target == 0x8C012D12u || target == 0x8C012E30u || target == 0x8C024600u ||
                 target == 0x8C0249E0u || target == 0x8C03FC10u || target == 0x8C011AF0u ||
                 target == 0x8C040960u || target == 0x8C040AA0u) &&
                step_count <= 20000u) {
                if (step_count++ == 20000u)
                    std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"resolve_steps\"}\n");
                else
                    std::fprintf(file.get(), "{\"kind\":\"resolve_step_return\",\"frame\":%llu,"
                                 "\"target\":%u,\"caller\":%u,\"result\":%u}\n",
                                 static_cast<unsigned long long>(sys.spg.frames()), target,
                                 caller, ctx.r[0]);
            }
            if (target != 0x8C012FA2u) return;
            const auto found = pending->find({return_pc, ctx.r[15]});
            if (found == pending->end()) return;
            const auto [resource, index] = found->second;
            pending->erase(found);
            std::fprintf(file.get(), "{\"kind\":\"resolve_return\",\"frame\":%llu,"
                         "\"caller\":%u,\"resource\":%u,\"index\":%u,\"result\":%u}\n",
                         static_cast<unsigned long long>(sys.spg.frames()), caller,
                         resource, index, ctx.r[0]);
        };
    }
    auto previous_call = std::move(dream::sh4::guest_call_hook);
    dream::sh4::guest_call_hook = [&sys, previous_call, file, first, last, trace_resolve, pending,
                                 count = 0u, resolve_count = 0u, lifecycle_count = 0u,
                                 allocation_count = 0u](
                                    dream::sh4::Ctx& ctx, dream::Memory& memory,
                                    std::uint32_t target) mutable {
        if (previous_call) previous_call(ctx, memory, target);
        const auto raw = [&sys](std::uint32_t ptr) -> std::uint32_t {
            if ((ptr & 0xE0000000u) == 0xE0000000u ||
                (ptr & 0x1C000000u) != 0x0C000000u ||
                (ptr & 0xFFFFFFu) > dream::mem::DcMemory::kRamSize - 4) return 0;
            std::uint32_t word = 0;
            std::memcpy(&word, sys.memory.ram() + (ptr & 0xFFFFFFu), 4);
            return word;
        };
        if (trace_resolve && target == 0x8C02364Eu && sys.spg.frames() >= first &&
            sys.spg.frames() <= last && allocation_count <= 20000u) {
            if (allocation_count++ == 20000u) {
                std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"ram_alloc_entry\"}\n");
            } else {
                const auto arena = ctx.r[4];
                std::fprintf(file.get(), "{\"kind\":\"ram_alloc_entry\",\"frame\":%llu,"
                             "\"caller\":%u,\"arena\":%u,\"bytes\":%u,\"vtable\":%u,"
                             "\"cursor\":%u,\"nodes\":[",
                             static_cast<unsigned long long>(sys.spg.frames()), ctx.pc,
                             arena, ctx.r[5], raw(arena + 44u), raw(arena + 32u));
                // Decode only the verified 02365C arena implementation. Bounded, RAM-only reads;
                // retain malformed links instead of following them into BIOS/MMIO.
                auto ptr = raw(arena + 32u);
                std::vector<std::uint32_t> seen;
                const auto is_ram = [](std::uint32_t p) {
                    return p >= 0x8C000000u && p <= 0x8CFFFFF8u && (p & 3u) == 0;
                };
                const bool supported = is_ram(arena) && raw(raw(arena + 44u)) == 0x8C02365Cu;
                while (supported && is_ram(ptr) && seen.size() < 256u &&
                       std::find(seen.begin(), seen.end(), ptr) == seen.end()) {
                    std::fprintf(file.get(), "%s[%u,%u,%u]", seen.empty() ? "" : ",",
                                 ptr, raw(ptr), raw(ptr + 4u));
                    seen.push_back(ptr);
                    ptr = raw(ptr);
                }
                std::fprintf(file.get(), "],\"stop\":%u,\"supported\":%s}\n",
                             ptr, supported ? "true" : "false");
            }
        }
        if (trace_resolve && sys.spg.frames() >= first && sys.spg.frames() <= last &&
            (target == 0x8C0242C4u || target == 0x8C012928u || target == 0x8C053C80u) &&
            lifecycle_count <= 20000u) {
            if (lifecycle_count++ == 20000u)
                std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"lifecycle\"}\n");
            else
                std::fprintf(file.get(), "{\"kind\":\"lifecycle_entry\",\"frame\":%llu,"
                             "\"target\":%u,\"pr\":%u,\"r4\":%u,\"r5\":%u,\"r6\":%u,\"r7\":%u}\n",
                             static_cast<unsigned long long>(sys.spg.frames()), target,
                             ctx.pr, ctx.r[4], ctx.r[5], ctx.r[6], ctx.r[7]);
        }
        if (trace_resolve && target == 0x8C012FA2u && sys.spg.frames() >= first &&
            sys.spg.frames() <= last && resolve_count <= 20000u) {
            if (resolve_count++ == 20000u) {
                std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"resolve\"}\n");
            } else {
                (*pending)[{ctx.pr, ctx.r[15]}] = {ctx.r[4], ctx.r[5]};
                std::fprintf(file.get(), "{\"kind\":\"resolve_entry\",\"frame\":%llu,"
                             "\"caller\":%u,\"pr\":%u,\"resource\":%u,\"index\":%u,"
                             "\"source\":%u,\"flags\":%u,\"metadata_ptr\":%u,\"metadata\":[",
                             static_cast<unsigned long long>(sys.spg.frames()), ctx.pc, ctx.pr,
                             ctx.r[4], ctx.r[5], ctx.r[6], ctx.r[7], raw(ctx.r[15]));
                for (unsigned i = 0; i < 8; ++i)
                    std::fprintf(file.get(), "%s%u", i ? "," : "", raw(raw(ctx.r[15]) + i * 4));
                std::fprintf(file.get(), "]}\n");
            }
        }
        if (target != 0x8C01307Cu || sys.spg.frames() < first ||
            sys.spg.frames() > last || count > 20000u) return;
        if (count++ == 20000u) {
            std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"bind\"}\n");
            return;
        }
        const auto material = raw(0x8C13D7CCu), resource = raw(material + 40u);
        const auto table = raw(resource), record = table + ctx.r[4] * 12u;
        const auto header = raw(record + 8u);
        std::fprintf(file.get(), "{\"kind\":\"bind_texture\",\"frame\":%llu,\"pr\":%u,"
                     "\"index\":%u,\"material\":%u,\"resource\":%u,\"table\":%u,"
                     "\"record\":%u,\"header\":%u,\"count\":%u,"
                     "\"loaded_stage\":%u,\"requested_stage\":%u}\n",
                     static_cast<unsigned long long>(sys.spg.frames()), ctx.pr, ctx.r[4],
                     material, resource, table, record, header, raw(resource + 4u),
                     raw(0x8C2179A0u) & 255u, (raw(0x8C2179A0u) >> 8) & 255u);
    };
    auto previous_sq = std::move(sys.memory.on_sq_flush);
    sys.memory.on_sq_flush = [&sys, previous_sq, file, first, last, watch, count = 0u](
                                  std::uint32_t addr, std::uint32_t dest,
                                  const std::uint32_t* words) mutable {
        if (previous_sq) previous_sq(addr, dest, words);
        const auto frame = sys.spg.frames();
        if (watch || frame < first || frame > last ||
            (words[0] >> 29) != 4 || !(words[0] & 8u) || count > 20000u) return;
        if (count++ == 20000u) {
            std::fprintf(file.get(), "{\"kind\":\"truncated\",\"source\":\"sq\"}\n");
            return;
        }
        std::fprintf(file.get(), "{\"kind\":\"sq_header\",\"frame\":%llu,\"pc_context\":%u,"
                     "\"pr\":%u,\"address\":%u,\"dest\":%u,\"words\":[",
                     static_cast<unsigned long long>(frame), sys.ctx.pc, sys.ctx.pr, addr, dest);
        for (unsigned i = 0; i < 8; ++i)
            std::fprintf(file.get(), "%s%u", i ? "," : "", words[i]);
        std::fprintf(file.get(), "],\"regs\":[");
        for (unsigned i = 0; i < 16; ++i)
            std::fprintf(file.get(), "%s%u", i ? "," : "", sys.ctx.r[i]);
        std::fprintf(file.get(), "],\"sources\":[");
        bool comma = false;
        for (unsigned reg = 0; reg < 16; ++reg) {
            const auto ptr = sys.ctx.r[reg];
            if ((ptr & 0xE0000000u) == 0xE0000000u ||
                (ptr & 0x1C000000u) != 0x0C000000u ||
                (ptr & 0xFFFFFFu) > dream::mem::DcMemory::kRamSize - 64) continue;
            std::fprintf(file.get(), "%s{\"reg\":%u,\"address\":%u,\"words\":[",
                         comma ? "," : "", reg, ptr);
            comma = true;
            for (unsigned i = 0; i < 16; ++i) {
                std::uint32_t word = 0;
                std::memcpy(&word, sys.memory.ram() + (ptr & 0xFFFFFFu) + i * 4, 4);
                std::fprintf(file.get(), "%s%u", i ? "," : "", word);
            }
            std::fprintf(file.get(), "]}");
        }
        std::fprintf(file.get(), "]}\n");
    };
    auto previous = std::move(sys.memory.on_ram_write);
    sys.memory.on_ram_write = [&sys, previous, file, first, last, watch, count = 0u](
                                  std::uint32_t addr, std::uint64_t value,
                                  unsigned size) mutable {
        if (previous) previous(addr, value, size);
        const auto frame = sys.spg.frames();
        if (frame < first || frame > last || count > 20000u) return;
        const auto pc = sys.memory.write_instruction_pc;
        const bool list = pc == 0x8C043EA2u && size == 4;
        const bool sentinel = size == 4 && value == 0xFFFFFFFFu;
        if (watch ? ((addr & 0xFFFFFFu) >= (watch & 0xFFFFFFu) + 4u ||
                     (addr & 0xFFFFFFu) + size <= (watch & 0xFFFFFFu)) : (!list && !sentinel)) return;
        if (count++ == 20000u) {
            std::fprintf(file.get(), "{\"kind\":\"truncated\",\"limit\":20000}\n");
            return;
        }
        std::fprintf(file.get(),
                     "{\"kind\":\"%s\",\"frame\":%llu,\"pc\":%u,\"pr\":%u,"
                     "\"address\":%u,\"value\":%llu,\"regs\":[",
                     watch ? "material" : list ? "list" : "sentinel", static_cast<unsigned long long>(frame),
                     pc, sys.ctx.pr, addr, static_cast<unsigned long long>(value));
        for (unsigned i = 0; i < 16; ++i)
            std::fprintf(file.get(), "%s%u", i ? "," : "", sys.ctx.r[i]);
        std::fprintf(file.get(), "]");
        if (list && !watch) {
            const auto ptr = static_cast<std::uint32_t>(value);
            std::fprintf(file.get(), ",\"descriptor\":%u,\"list\":%u,\"words\":[",
                         addr - 44u, ptr);
            // Raw RAM reads avoid recursively invoking observers or reading MMIO on bad pointers.
            if ((ptr & 0xE0000000u) != 0xE0000000u &&
                (ptr & 0x1C000000u) == 0x0C000000u &&
                (ptr & 0xFFFFFFu) <= dream::mem::DcMemory::kRamSize - 64) {
                for (unsigned i = 0; i < 16; ++i) {
                    std::uint32_t word = 0;
                    std::memcpy(&word, sys.memory.ram() + (ptr & 0xFFFFFFu) + i * 4, 4);
                    std::fprintf(file.get(), "%s%u", i ? "," : "", word);
                }
            }
            std::fprintf(file.get(), "]");
        }
        std::fprintf(file.get(), "}\n");
    };
}

// Entry tracing independent of the versus driver: logs the two functions involved in the direct
// entry and dumps the guest state when the stalled 0x02010303 scene appears.
// Read watch for palette/resource research: logs the first read of each (pc, address) inside the
// ranges below, so the code that actually consumes a field can be identified. Opt-in only.
void kofxi_install_mmio_watch(dream::System& sys) {
    if (!std::getenv("KOFXI_MMIO_WRITE_WATCH")) return;
    struct State {
        unsigned logged = 0;
        std::map<std::uint32_t, unsigned> counts;
        ~State() {
            for (const auto& [pc, count] : counts)
                std::fprintf(stderr, "mmiowatch summary: pc 0x%08x writes %u\n", pc, count);
        }
    };
    auto state = std::make_shared<State>();
    sys.memory.on_mmio_write = [&sys, state](std::uint32_t addr, std::uint32_t value,
                                             unsigned size) {
        if (addr < 0xA05F9000u || addr >= 0xA05F9800u) return;
        ++state->counts[sys.ctx.pc];
        if (state->logged++ < 240)
            std::fprintf(stderr,
                         "mmiowatch: write%u 0x%08x = 0x%08x at pc 0x%08x pr 0x%08x frame %llu\n",
                         size * 8, addr, value, sys.ctx.pc, sys.ctx.pr,
                         static_cast<unsigned long long>(sys.spg.frames()));
    };
}

void kofxi_install_read_watch(dream::System& sys) {
    if (!std::getenv("KOFXI_READ_WATCH")) return;
    auto seen = std::make_shared<std::set<std::pair<std::uint32_t, std::uint32_t>>>();
    sys.memory.on_ram_read = [&sys, seen](std::uint32_t addr, std::uint64_t value, unsigned size) {
        const bool resource = addr >= 0x8C217680u && addr < 0x8C217700u;
        const bool palette = addr >= 0x8C27CC80u && addr < 0x8C27CD00u;
        if (!resource && !palette) return;
        const auto key = std::make_pair(sys.ctx.pc, addr);
        if (!seen->insert(key).second) return;
        std::fprintf(stderr,
                     "readwatch: read%u 0x%08x = 0x%08llx at pc 0x%08x pr 0x%08x frame %llu\n",
                     size * 8, addr, static_cast<unsigned long long>(value), sys.ctx.pc, sys.ctx.pr,
                     static_cast<unsigned long long>(sys.spg.frames()));
    };
}

void kofxi_install_entry_trace(dream::System& sys) {
    const char* path = std::getenv("KOFXI_ENTRY_TRACE");
    if (!path || !*path) return;
    g_entry_trace = std::fopen(path, "wb");
    if (!g_entry_trace) {
        std::fprintf(stderr, "kofxi entry: cannot open %s\n", path);
        return;
    }
    if (const char* dir = std::getenv("KOFXI_ENTRY_DUMP_DIR"); dir && *dir)
        g_entry_dump_dir = dir;
    std::uint64_t all_from = 0, all_to = 0;
    if (const char* window = std::getenv("KOFXI_ENTRY_TRACE_ALL_FRAMES"); window && *window) {
        const char* colon = std::strchr(window, ':');
        if (colon) {
            all_from = std::strtoull(window, nullptr, 0);
            all_to = std::strtoull(colon + 1, nullptr, 0);
        }
    }
    auto previous = std::move(dream::sh4::guest_call_hook);
    dream::sh4::guest_call_hook = [&sys, previous, all_from, all_to](dream::sh4::Ctx& ctx,
                                                                   dream::Memory& memory,
                                                                   std::uint32_t target) {
        if (previous) previous(ctx, memory, target);
        if (!g_entry_trace) return;
        const bool in_all = all_to > all_from && sys.spg.frames() >= all_from &&
                            sys.spg.frames() <= all_to;
        if (!in_all && target != 0x8C0CA038u && target != 0x8C079B32u &&
            target != 0x8C081CE0u && target != 0x8C040EC0u)
            return;
        const auto* ram = sys.memory.ram();
        std::fprintf(g_entry_trace,
                     "{\"kind\":\"entry\",\"frame\":%llu,\"target\":%u,\"r4\":%u,"
                     "\"r5\":%u,\"r6\":%u,\"pr\":%u,\"scene\":%u,\"selector\":%u}\n",
                     static_cast<unsigned long long>(sys.spg.frames()), target, ctx.r[4], ctx.r[5],
                     ctx.r[6], ctx.pr,
                     flow_read(ram, 0x27CB64u), flow_read(ram, 0x369956u, 1));
        std::fflush(g_entry_trace);
        // Capture the upload source at the call instant: the staging buffer is transient, so a
        // later RAM dump no longer has it. One record per 0x8C040EC0 call: frame, dst, src, len,
        // then min(len, 0x1000) bytes.
        if (target == 0x8C040EC0u) {
            static std::FILE* uploads = nullptr;
            static bool uploads_tried = false;
            if (!uploads_tried) {
                uploads_tried = true;
                if (const char* path = std::getenv("KOFXI_UPLOAD_DUMP"))
                    uploads = std::fopen(path, "wb");
            }
            if (uploads) {
                const std::uint32_t dst = ctx.r[4], src = ctx.r[5];
                const std::uint32_t len = ctx.r[6];
                const std::uint32_t keep = std::min(len, 0x1000u);
                const std::uint64_t frame = sys.spg.frames();
                std::fwrite(&frame, 8, 1, uploads);
                std::fwrite(&dst, 4, 1, uploads);
                std::fwrite(&src, 4, 1, uploads);
                std::fwrite(&len, 4, 1, uploads);
                for (std::uint32_t i = 0; i < keep; ++i) {
                    const std::uint8_t byte = sys.memory.read8(src + i);
                    std::fwrite(&byte, 1, 1, uploads);
                }
            }
        }
        if (!g_entry_dump_dir.empty()) {
            char stem[96];
            std::snprintf(stem, sizeof stem, "%s/entry-%08x", g_entry_dump_dir.c_str(), target);
            std::FILE* f = std::fopen((std::string(stem) + ".ram").c_str(), "wb");
            if (f) { std::fwrite(ram, 1, dream::mem::DcMemory::kRamSize, f); std::fclose(f); }
            f = std::fopen((std::string(stem) + ".cpu.bin").c_str(), "wb");
            if (f) { std::fwrite(&ctx, 1, sizeof(ctx), f); std::fclose(f); }
        }
    };
}
}  // namespace

namespace {
dream::maple::ControllerState* g_p1_state = nullptr;  // mando de P1 (lo escribe el host)
}
void kofxi_p2_live_restore(std::uint16_t buttons, bool sampled);

// Juego en red (kofxi_net.cpp): la entrada local es la del mando de P1 del anfitrion.
std::uint16_t kofxi_net_local_buttons() { return g_p1_state ? g_p1_state->buttons : 0xFFFFu; }

KofxiInputSnap kofxi_input_capture() {
    KofxiInputSnap s;
    if (g_p1_state) s.p1 = *g_p1_state;
    s.p2 = kofxi_p2_live_input();
    s.p2_sampled = kofxi_has_p2_live_input();
    return s;
}

void kofxi_input_apply(const KofxiInputSnap& s) {
    if (g_p1_state) *g_p1_state = s.p1;
    kofxi_p2_live_restore(s.p2, s.p2_sampled);
}

void kofxi_attach_input(dream::System& sys, dream::maple::Bus& maple,
                        std::unique_ptr<dream::maple::Controller> pad) {
    State& st = state();
    if (const char* off = std::getenv("KOFXI_NO_INPUT"); off && *off && *off != '0') {
        maple.attach(0, std::move(pad));
        return;
    }
    dream::maple::ControllerState* p1 = &pad->state;
    g_p1_state = p1;
    if (const char* p2 = std::getenv("KOFXI_PRESS_P2"); p2 && *p2)
        st.p2_script.parse(p2);
    // En red las entradas de los dos jugadores las decide la sesion (desde el arranque, para que
    // ambos lados vean lo mismo aunque alguien toque un boton antes del primer cuadro).
    if (const char* net = std::getenv("KOFXI_NET"); net && *net) g_kofxi_net_inputs_on = true;
    auto p1_fn = [p1] { return g_kofxi_net_inputs_on ? g_kofxi_net_inputs[0] : p1->buttons; };
    auto p2_fn = [&sys, &st] {
        if (g_kofxi_net_inputs_on) return g_kofxi_net_inputs[1];
        if (kofxi_versus_active()) return kofxi_versus_p2();
        if (kofxi_has_p2_live_input()) {
            const std::uint16_t live = kofxi_p2_live_input();
            if (live != 0xFFFFu) return live;
        }
        return st.p2_script.buttons_at(sys.spg.frames());
    };
    if (const char* np = std::getenv("KOFXI_NO_PAD"); np && *np && *np != '0') {
        maple.attach(0, std::move(pad));  // solo registros de placa (medicion por piezas)
    } else {
        maple.attach(0, std::make_unique<kofxi::AwPad>(p1_fn, std::move(pad)));
        maple.attach(1, std::make_unique<kofxi::AwPad>(p2_fn));
    }
    st.board = std::make_unique<kofxi::AwBoard>(
        [p1_fn, p2_fn]() -> std::uint8_t {
            return static_cast<std::uint8_t>((kofxi::dc_coin_pressed(p1_fn()) ? 1 : 0) |
                                             (kofxi::dc_coin_pressed(p2_fn()) ? 2 : 0));
        },
        [&sys] { return sys.sched.now(); });
    sys.memory.map_mmio(kofxi::AwBoard::kBase, kofxi::AwBoard::kEnd, st.board.get());
    sys.memory.map_mmio(0x01000000u, 0x02000000u, &st.g2ext);
    // Punto de llamada por frame para KOFXI_POINT_HEALTH, en el camino de arcade. `sched.add` no
    // arma el timer: hay que pedirlo con `sched.request`, y reprogramarlo desde dentro para que siga
    // disparando (mismo patron que el sondeo de UNI, que guarda su handle como int).
    kofxi::parse_cheats_env();
    g_arcade_health_timer = sys.sched.add("kofxi-arcade-health", [&sys](std::uint64_t, std::uint64_t) {
        apply_arcade_point_health(sys);
        if (!g_arcade_point_health.empty()) sys.sched.request(g_arcade_health_timer, 200000);
    });
    sys.sched.request(g_arcade_health_timer, 200000);
    if (const char* spec = std::getenv("KOFXI_RAM_TRACE"); spec && *spec) {
        std::string text(spec);
        const auto first = text.find(':');
        const auto second = first == std::string::npos ? std::string::npos : text.find(':', first + 1);
        if (first != std::string::npos && second != std::string::npos) {
            const std::string lo_text = text.substr(0, first);
            const std::string hi_text = text.substr(first + 1, second - first - 1);
            const std::string path = text.substr(second + 1);
            char* end = nullptr;
            g_ram_trace_lo = static_cast<std::uint32_t>(std::strtoul(lo_text.c_str(), &end, 16));
            const bool lo_ok = end && *end == '\0';
            g_ram_trace_hi = static_cast<std::uint32_t>(std::strtoul(hi_text.c_str(), &end, 16));
            const bool hi_ok = end && *end == '\0';
            if (lo_ok && hi_ok && g_ram_trace_hi > g_ram_trace_lo && !path.empty()) {
                g_ram_trace = std::fopen(path.c_str(), "wb");
                if (!g_ram_trace)
                    std::fprintf(stderr, "kofxi ram trace: no se puede abrir %s\n", path.c_str());
            }
        }
        if (!g_ram_trace) {
            std::fprintf(stderr, "kofxi ram trace: formato esperado lo:hi:archivo (hex)\n");
        } else {
            g_ram_trace_timer = sys.sched.add("kofxi-ram-trace", [&sys](std::uint64_t, std::uint64_t) {
                const auto frame = sys.spg.frames();
                if (frame != g_ram_trace_frame) {
                    g_ram_trace_frame = frame;
                    const std::uint32_t lo = g_ram_trace_lo & 0xFFFFFFu;
                    const std::uint32_t hi = g_ram_trace_hi & 0xFFFFFFu;
                    if (hi > lo) {
                        const std::uint64_t stamp = frame;
                        const std::uint32_t length = hi - lo;
                        std::fwrite(&stamp, sizeof stamp, 1, g_ram_trace);
                        std::fwrite(&lo, sizeof lo, 1, g_ram_trace);
                        std::fwrite(&length, sizeof length, 1, g_ram_trace);
                        std::fwrite(sys.memory.ram() + lo, 1, length, g_ram_trace);
                        if (++g_ram_trace_samples % 60 == 0) std::fflush(g_ram_trace);
                    }
                }
                sys.sched.request(g_ram_trace_timer, 200000);
            });
            sys.sched.request(g_ram_trace_timer, 200000);
            std::fprintf(stderr, "kofxi ram trace: %08X..%08X -> %s\n", g_ram_trace_lo,
                         g_ram_trace_hi, text.substr(second + 1).c_str());
        }
    }
    if (const char* spec = std::getenv("KOFXI_RAM_WATCH"); spec && *spec) {
        std::string text(spec);
        const auto colon = text.find(':');
        char* end = nullptr;
        const std::string address_text = text.substr(0, colon);
        const std::uint32_t address =
            static_cast<std::uint32_t>(std::strtoul(address_text.c_str(), &end, 16));
        unsigned size = 2;
        if (colon != std::string::npos)
            size = static_cast<unsigned>(std::strtoul(text.substr(colon + 1).c_str(), nullptr, 0));
        if (!end || *end || (size != 1 && size != 2 && size != 4)) {
            std::fprintf(stderr, "kofxi ram watch: formato addr[:1|2|4]\n");
        } else {
            std::uint64_t from_frame = 0;
            if (const char* from = std::getenv("KOFXI_RAM_WATCH_FROM"); from && *from)
                from_frame = std::strtoull(from, nullptr, 0);
            sys.memory.watch_lo = address & 0x1FFFFFFFu;
            sys.memory.watch_hi = (address + size) & 0x1FFFFFFFu;
            sys.memory.on_watch_write = [&sys, address, size, from_frame](std::uint32_t a,
                                                                         std::uint32_t v,
                                                                         unsigned width) {
                static unsigned lines = 0;
                if (sys.spg.frames() >= from_frame && lines++ < 2000)
                    std::fprintf(stderr,
                                 "ram watch frame=%llu pc=%08X addr=%08X width=%u value=%u\n",
                                 static_cast<unsigned long long>(sys.spg.frames()),
                                 sys.memory.write_instruction_pc, a, width, v);
            };
            std::fprintf(stderr, "kofxi ram watch: %08X (%u bytes)\n", address, size);
        }
    }
    if (const char* spec = std::getenv("KOFXI_RAM_POKE"); spec && *spec) {
        std::string text(spec);
        std::size_t pos = 0;
        while (pos <= text.size()) {
            const auto end = text.find(';', pos);
            std::string item = text.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
            pos = end == std::string::npos ? text.size() + 1 : end + 1;
            if (item.empty()) continue;
            RamPoke poke;
            const auto at = item.find('@');
            if (at != std::string::npos) {
                std::string frame_text = item.substr(at + 1);
                if (!frame_text.empty() && frame_text.back() == '+') {
                    poke.sustained = true;
                    frame_text.pop_back();
                }
                poke.at = std::strtoull(frame_text.c_str(), nullptr, 0);
                item.resize(at);
            }
            const auto c1 = item.find(':');
            const auto c2 = c1 == std::string::npos ? std::string::npos : item.find(':', c1 + 1);
            if (c1 == std::string::npos) continue;
            poke.address = static_cast<std::uint32_t>(
                std::strtoul(item.substr(0, c1).c_str(), nullptr, 16));
            poke.value = static_cast<std::uint32_t>(std::strtoul(
                item.substr(c1 + 1, c2 == std::string::npos ? std::string::npos : c2 - c1 - 1).c_str(),
                nullptr, 0));
            if (c2 != std::string::npos) {
                poke.size = static_cast<unsigned>(std::strtoul(item.substr(c2 + 1).c_str(), nullptr, 0));
                if (poke.size != 8 && poke.size != 16 && poke.size != 32) poke.size = 16;
            }
            if (poke.address >= 0x8C000000u) g_ram_pokes.push_back(poke);
        }
        if (g_ram_pokes.empty()) {
            std::fprintf(stderr, "kofxi ram poke: formato esperado addr:value[:8|16|32][@frame]\n");
        } else {
            for (const auto& poke : g_ram_pokes)
                std::fprintf(stderr, "kofxi ram poke: %08X <- %u (%u bits)%s%llu\n", poke.address,
                             poke.value, poke.size, poke.at ? " at frame " : "",
                             static_cast<unsigned long long>(poke.at));
            g_ram_poke_timer = sys.sched.add("kofxi-ram-poke", [&sys](std::uint64_t, std::uint64_t) {
                const auto frame = sys.spg.frames();
                if (frame == g_ram_poke_frame) {
                    sys.sched.request(g_ram_poke_timer, 200000);
                    return;
                }
                g_ram_poke_frame = frame;
                bool active = false;
                for (auto& poke : g_ram_pokes) {
                    if (poke.done) continue;
                    if (frame < poke.at) {
                        active = true;
                        continue;
                    }
                    if (poke.size == 8)
                        sys.memory.write8_at(0u, poke.address, static_cast<std::uint8_t>(poke.value));
                    else if (poke.size == 32)
                        sys.memory.write32_at(0u, poke.address, poke.value);
                    else
                        sys.memory.write16_at(0u, poke.address, static_cast<std::uint16_t>(poke.value));
                    if (poke.at && !poke.sustained)
                        poke.done = true;
                    else
                        active = true;
                }
                if (active) sys.sched.request(g_ram_poke_timer, 200000);
            });
            sys.sched.request(g_ram_poke_timer, 200000);
        }
    }
    if (const char* path = std::getenv("KOFXI_STATE_HASH"); path && *path) {
        g_state_hash = std::fopen(path, "w");
        if (!g_state_hash) {
            std::fprintf(stderr, "kofxi state hash: no se puede abrir %s\n", path);
        } else {
            if (const char* every = std::getenv("KOFXI_STATE_HASH_EVERY"); every && *every) {
                const auto value = std::strtoull(every, nullptr, 0);
                if (value) g_state_hash_every = value;
            }
            if (const char* from = std::getenv("KOFXI_STATE_HASH_FROM"); from && *from)
                g_state_hash_from = std::strtoull(from, nullptr, 0);
            if (const char* to = std::getenv("KOFXI_STATE_HASH_TO"); to && *to)
                g_state_hash_to = std::strtoull(to, nullptr, 0);
            std::fprintf(g_state_hash, "# frame ram vram cpu aram\n");
            std::fprintf(stderr, "kofxi state hash: %s every %llu frames window %llu..%llu\n", path,
                         static_cast<unsigned long long>(g_state_hash_every),
                         static_cast<unsigned long long>(g_state_hash_from),
                         static_cast<unsigned long long>(g_state_hash_to));
        }
    }
    if (const char* trace = std::getenv("KOFXI_ARCADE_FLOW_TRACE"); trace && *trace) {
        g_flow = std::fopen(trace, "wb");
        if (!g_flow)
            std::fprintf(stderr, "kofxi flow: cannot open %s\n", trace);
        else {
            g_flow_timer = sys.sched.add("kofxi-arcade-flow", [&sys](std::uint64_t, std::uint64_t) {
                flow_tick(sys);
                sys.sched.request(g_flow_timer, 200000);
            });
            sys.sched.request(g_flow_timer, 200000);
        }
    }
    std::printf("kofxi input: AW pads on maple ports A/B, board regs at 0x600000\n");
}
