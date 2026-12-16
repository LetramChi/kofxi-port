#include "versus.h"
#include "versus_resource_control.h"
#include "aw_input.h"
#include "dream/runtime/system.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <queue>
#include <sstream>
#include <stdexcept>

#ifndef KOFXI_DEFAULT_SAVE_DIR
#define KOFXI_DEFAULT_SAVE_DIR "recomp/saves"
#endif

namespace {
// Host diagnostics only: scopes include file I/O and OS scheduling, never guest cycles.
struct HostCaptureTiming {
    bool enabled = std::getenv("DREAM_HOST_PROFILE") != nullptr;
    std::uint64_t calls = 0, nanoseconds = 0;
    const char* label;
    explicit HostCaptureTiming(const char* name) : label(name) {}
    ~HostCaptureTiming() {
        if (enabled)
            std::printf("host capture timing: %s calls=%llu ms=%.3f\n", label,
                static_cast<unsigned long long>(calls), nanoseconds / 1e6);
    }
};
HostCaptureTiming host_arcade_timing("arcade_frame_inclusive");
HostCaptureTiming host_keyframe_timing("keyframe_nested");
struct HostCaptureScope {
    HostCaptureTiming& timing;
    std::chrono::steady_clock::time_point start;
    explicit HostCaptureScope(HostCaptureTiming& value) : timing(value) {
        if (timing.enabled) start = std::chrono::steady_clock::now();
    }
    ~HostCaptureScope() {
        if (timing.enabled) {
            timing.nanoseconds += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now() - start).count());
            ++timing.calls;
        }
    }
};
constexpr unsigned kTeam = 0x27CB54, kStride = 0x1F8;
// Byte del miembro activo ("point") dentro del bloque de equipo: 0x8C27CBA4 + 3 = kTeam + 0x53.
// El propio juego lo lee ahi para colocar a los luchadores (fn_8c074824: 0x8C07485A y 0x8C074A52)
// y la preparacion de la escena lo escribe desde el orden confirmado (0x8C075778). El antiguo
// kTeam+3 no es un campo del juego: el programa traducido no tiene ningun literal de
// 0x8C27CB54..0x8C27CB5B, por lo que se quedaba en 0 y todo orden no por defecto parecia un
// arranque colgado (docs/research/runtime/estudio-orden-readiness-2026-10-18.md).
constexpr unsigned kPoint = 0x53;
// La barra de super (skill bar) vive en el bloque de equipo: 0x8C27CBA4 + 0x38
// (la base que usa la sonda de recursos), que es kTeam + 0x88.  Se midio que
// un normal que conecta da al atacante el dano base del golpe, el defensor
// gana 1 y el taunt (accion 270) da 16 al oponente.
// Ver docs/research/runtime/super-meter-2026-10-22.md.
constexpr unsigned kMeter = 0x88;
constexpr std::uint32_t kCharTask = 0x8C067C98, kOrderTask = 0x8C06D89C;
unsigned read(const unsigned char* ram, unsigned off, unsigned size = 4) {
    unsigned v = 0;
    std::memcpy(&v, ram + off, size);
    return v;
}

unsigned float_bits(float value) {
    unsigned bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}
bool pointer(unsigned p, unsigned size) {
    return p >= 0x8C000000 && p <= 0x8D000000 - size;
}
struct Action { unsigned side; std::uint64_t at, frames; unsigned buttons; };
struct Capture { std::uint64_t at; std::string label; bool written = false; };
struct Pulse { std::uint64_t start = 0; unsigned held = 0; };
struct ReplayInput {
    std::uint16_t p1_buttons = 0;
    std::uint8_t rtrigger = 0, ltrigger = 0;
    std::uint8_t joy_x = 0x80, joy_y = 0x80, joy2_x = 0x80, joy2_y = 0x80;
    std::uint16_t p2_buttons = 0;
};
struct Driver {
    std::array<std::array<unsigned, 3>, 2> teams{}, order{};
    std::array<unsigned, 2> leader{};
    std::array<bool, 2> order_verified{};
    std::array<unsigned, 2> order_task{}, order_count{255, 255};
    std::array<std::uint64_t, 2> order_changed{};
    std::array<std::array<unsigned, 3>, 2> final_chars{}, final_order{}, final_assignment{};
    std::array<Pulse, 2> pulses{};
    std::array<std::uint16_t, 2> buttons{0xFFFF, 0xFFFF}, manual{0xFFFF, 0xFFFF};
    dream::maple::ControllerState manual_pad{};
    std::uint64_t duration = 600, timeout = 12000, origin = 0, frame = 0;
    unsigned stable = 0;
    bool interactive = false, ready = false, seen_select = false, done = false;
    // Versus de producto: el driver solo mete credito y Start hasta llegar a la seleccion; los dos
    // jugadores eligen personajes, orden y lider con sus mandos. Sin verificacion ni timeout de arranque.
    bool free_select = false;
    bool launch_trace = std::getenv("KOFXI_LAUNCH_TRACE") != nullptr;
    unsigned launch_trace_remaining = 32;
    std::array<bool, 7> launch_entry_seen{};
    bool capture_sample_ram = false;
    bool capture_sample_objects = false;
    bool capture_selector_flags = false;
    bool arcade_capture = false;
    bool replay = false;
    std::uint64_t keyframe_every = 600;
    std::uint32_t last_scene = 0xFFFFFFFFu;
    std::vector<ReplayInput> replay_inputs;
    std::filesystem::path output;
    std::vector<Action> actions;
    std::vector<Capture> captures;
    std::vector<kofxi::VersusResourceControl> resource_controls;
    std::vector<kofxi::VersusPointHealth> point_health_controls;
    std::vector<kofxi::VersusCpuControl> cpu_controls;
    std::vector<kofxi::VersusClockControl> clock_controls;
    std::vector<kofxi::VersusFlagControl> flag_controls;
    std::string error;
    std::FILE* events = nullptr;
    std::FILE* inputs = nullptr;
    ~Driver() {
        if (events) std::fclose(events);
        if (inputs) std::fclose(inputs);
    }
    void fail(const char* why) {
        if (!error.empty()) return;
        error = why;
        std::fprintf(stderr, "versus: %s (guest frame %llu)\n", why,
                     static_cast<unsigned long long>(frame));
        // Error strings are fixed literals; no user text is interpolated into JSON.
        std::fprintf(events, "{\"kind\":\"error\",\"frame\":%llu,\"message\":\"%s\"}\n",
                     static_cast<unsigned long long>(frame), why);
        std::fflush(events);
    }
    void pulse(unsigned side, unsigned held) {
        pulses[side] = {frame, held};
        std::fprintf(events, "{\"kind\":\"input\",\"frame\":%llu,\"player\":%u,\"held\":%u}\n",
                     static_cast<unsigned long long>(frame), side + 1, held);
    }
};
std::unique_ptr<Driver> driver;

// Registered guest tasks: priority lists at 18F444, callback +8, data +10,
// next +14. Traversal is bounded and validates every guest pointer.
std::array<unsigned, 2> task_data(const unsigned char* ram, unsigned callback) {
    std::array<unsigned, 2> result{};
    for (unsigned priority = 0; priority < 16; ++priority) {
        auto task = read(ram, 0x18F444 + priority * 8);
        for (unsigned n = 0; n < 256 && pointer(task, 0x34); ++n) {
            auto off = task & 0xFFFFFF;
            auto data = read(ram, off + 0x10);
            if (read(ram, off + 8) == callback && pointer(data, 28)) {
                auto side = read(ram, data & 0xFFFFFF, callback == kCharTask ? 4 : 1);
                if (side < 2) result[side] = data & 0xFFFFFF;
            }
            auto next = read(ram, off + 0x14);
            if (next == task) break;
            task = next;
        }
    }
    return result;
}

// Same four directional edges and locked/selected skips as 0679F0/06779C.
bool unavailable(const unsigned char* ram, unsigned side, unsigned id) {
    if (id >= 40) return true; // Atomiswave roster, not the PS2 additions.
    if (id >= 33 && !(read(ram, 0x18F09A, 1) & (1u << (id - 33))) &&
        !(read(ram, 0x35AB40) & (1u << (id - 33)))) return true;
    for (unsigned slot = 0; slot < 3; ++slot)
        if (read(ram, kTeam + side * kStride + 0x150 + slot * 0x20, 1) == id)
            return true;
    return false;
}
unsigned edge(const unsigned char* ram, unsigned side, unsigned from, unsigned dir) {
    unsigned current = from, sentinel = from;
    for (unsigned n = 0; n < 80; ++n) {
        current = read(ram, 0x128198 + current * 10 + 6 + dir, 1);
        if (current >= 40) return from;
        if (current == sentinel) {
            current = read(ram, 0x128198 + current * 10 + 6 + dir, 1);
            if (current >= 40) return from;
            auto fallback = dir < 2 ? 3u : 1u;
            current = read(ram, 0x128198 + current * 10 + 6 + fallback, 1);
            if (current >= 40) return from;
            sentinel = current;
        }
        if (!unavailable(ram, side, current)) return current;
    }
    return from;
}
unsigned navigate(const unsigned char* ram, unsigned side, unsigned from, unsigned to) {
    if (from >= 40 || to >= 40) return 0;
    const unsigned bits[]{1u << 4, 1u << 5, 1u << 6, 1u << 7};
    std::array<int, 40> first;
    first.fill(-1);
    std::queue<unsigned> q;
    first[from] = 0;
    q.push(from);
    while (!q.empty()) {
        unsigned at = q.front(); q.pop();
        for (unsigned dir = 0; dir < 4; ++dir) {
            auto next = edge(ram, side, at, dir);
            if (next >= 40 || first[next] >= 0) continue;
            first[next] = at == from ? static_cast<int>(bits[dir]) : first[at];
            if (next == to) return static_cast<unsigned>(first[next]);
            q.push(next);
        }
    }
    return 0;
}
unsigned active_object(const unsigned char* ram, unsigned side) {
    // Descriptor low two bits select the side; inspect the table rather than
    // relying on object addresses from another boot/save.
    //
    // El actor se elige comparando los bits 4..5 del descriptor con el byte de miembro activo
    // (kPoint, team+0x53). Ese byte puede quedarse en el miembro anterior mientras la retirada
    // (arcade_actors() mas abajo documenta el caso de equipo) todavia corre; para atribuir
    // acciones usa la tabla de objetos viva (los eventos con objects[] de la muestra), no solo
    // este campo: en la sesion del 11 de octubre de 2026 eso produjo una conclusion falsa sobre
    // combinaciones de botones (f4-input-priority-2026-10-11.md).
    for (unsigned i = 0; i < 12; ++i) {
        auto p = read(ram, 0x217FD0 + 4 * i);
        if (!pointer(p, 0x500)) continue;
        auto off = p & 0xFFFFFF;
        const auto descriptor = read(ram, off + 0xDC);
        const auto point = read(ram, kTeam + side*kStride + kPoint, 1);
        // Animation pointer can be NULL during a hit reaction. Match the
        // primary fighter and active team slot rather than animation state.
        if ((descriptor & 0x100u) && (descriptor & 3u) == side &&
            ((descriptor >> 4) & 3u) == point) return off;
    }
    return 0;
}
void arcade_actors(const unsigned char* ram, std::FILE* out) {
    // Arcade teams can switch to slot 1/2 while the active-member byte still points at slot 0.
    // Capture every live character object, not only the current versus sample.
    std::array<unsigned, 12> seen{};
    unsigned count = 0;
    bool first = true;
    std::fputc('[', out);
    for (unsigned i = 0; i < 12; ++i) {
        const auto p = read(ram, 0x217FD0 + 4 * i);
        if (!pointer(p, 0x35A)) continue;
        const auto off = p & 0xFFFFFF;
        if (std::find(seen.begin(), seen.begin() + count, off) != seen.begin() + count) continue;
        const auto descriptor = read(ram, off + 0xDC);
        const auto side = descriptor & 3u;
        const auto slot = (descriptor >> 4) & 3u;
        // The player-controlled team uses descriptor bit 0x100; arcade CPU
        // fighters use 0x200. Both occupy slots 0..5 in the same table.
        if (!(descriptor & 0x300u) || side >= 2 || slot >= 3) continue;
        seen[count++] = off;
        const auto team = kTeam + side * kStride;
        const auto state = team + 0x150 + slot * 0x20;
        const auto mask = read(ram, off + 0x39E, 1);
        if (!first) std::fputc(',', out);
        first = false;
        std::fprintf(out,
            "{\"table\":%u,\"object\":%u,\"descriptor\":%u,\"side\":%u,\"slot\":%u,\"char_id\":%u,"
            "\"action\":%u,\"facing\":%u,\"state_timer\":%u,\"anim_frame\":%u,\"anim_play\":%u,"
            "\"signal_f2\":%u,\"signal_f6\":%u,"
            "\"action_category\":%u,\"x\":%d,\"y\":%d,\"health\":%u,\"stun\":%u,\"guard\":%u,"
            "\"active_mask\":%u,\"contact\":%u,\"collision_active\":%u,\"hitboxes\":[",
            i, off + 0x8C000000u, descriptor, side + 1, slot, read(ram, off + 0xEA, 1),
            read(ram, off + 0xEC, 2), read(ram, off + 0x8C, 2), read(ram, off + 0x29C, 2),
            read(ram, off + 0x2A4, 2) & 0xFFF,
            read(ram, off + 0x2A5, 1), read(ram, off + 0xF2, 1), read(ram, off + 0xF6, 1),
            read(ram, off + 0x204, 1),
            static_cast<std::int16_t>(read(ram, off, 2)),
            static_cast<std::int16_t>(read(ram, off + 2, 2)),
            read(ram, state + 4, 2), read(ram, state + 8, 2), read(ram, state + 10, 2),
            mask, read(ram, off + 0x2B0, 1), (read(ram, off + 0x283, 1) >> 4) & 1u);
        for (unsigned hb = 0; hb < 7; ++hb) {
            const auto h = off + 0x314 + hb * 10;
            std::fprintf(out, "%s[%u,[", hb ? "," : "",
                hb < 6 ? ((mask >> hb) & 1u) : ((read(ram, off + 0x283, 1) >> 4) & 1u));
            for (unsigned byte = 0; byte < 10; ++byte)
                std::fprintf(out, "%s%u", byte ? "," : "", read(ram, h + byte, 1));
            std::fputs("]]", out);
        }
        std::fputs("]}", out);
    }
    std::fputc(']', out);
}
// Per-side team snapshot in the same shape scripts/flycast_ref_log.py reads from the original
// (its parse_block): point/leader/leader_byte/size/human/order/chars/counters. EQ-01 needs the
// recomp side to publish exactly these observables so an arcade capture can be compared field by
// field against a dump of the original ROM; the compact `fighters` block above is left untouched.
void arcade_teams(const unsigned char* ram, std::FILE* out) {
    std::fputc('[', out);
    for (unsigned side = 0; side < 2; ++side) {
        const auto team = kTeam + side * kStride;
        const auto counters = 0x27CBA4u + side * kStride;
        unsigned leader = 255;
        for (unsigned slot = 0; slot < 3; ++slot)
            if (read(ram, team + 0x15C + slot * 0x20, 1) & 0x80) { leader = slot; break; }
        std::fprintf(out, "%s{\"player\":%u,\"point\":%u,\"leader\":%u,\"leader_byte\":%u,"
                     "\"size\":%u,\"human\":%u,\"order\":[",
                     side ? "," : "", side + 1, read(ram, team + kPoint, 1), leader,
                     read(ram, team + 1, 1), read(ram, team + 0x55, 1), read(ram, team + 0x5A, 1));
        for (unsigned slot = 0; slot < 3; ++slot)
            std::fprintf(out, "%s%u", slot ? "," : "", read(ram, team + 0x78 + slot, 1));
        std::fputs("],\"chars\":[", out);
        for (unsigned slot = 0; slot < 3; ++slot) {
            const auto state = team + 0x150 + slot * 0x20;
            std::fprintf(out, "%s{\"char_id\":%u,\"health\":%u,\"stun\":%u,\"guard\":%u,\"flags\":%u}",
                         slot ? "," : "", read(ram, state, 1), read(ram, state + 4, 2),
                         read(ram, state + 8, 2), read(ram, state + 10, 2),
                         read(ram, team + 0x15C + slot * 0x20, 1));
        }
        std::fprintf(out, "],\"counters\":{\"p20\":%u,\"p22\":%u,\"p24\":%u,\"p26\":%u,"
                     "\"b1\":%u,\"b2b\":%u}}",
                     read(ram, counters + 0x20, 2), read(ram, counters + 0x22, 2),
                     read(ram, counters + 0x24, 2), read(ram, counters + 0x26, 2),
                     read(ram, counters + 1, 1), read(ram, counters + 0x2B, 1));
    }
    std::fputc(']', out);
}
void sample_objects(std::FILE* out, const unsigned char* ram) {
    std::array<unsigned, 12> seen{};
    unsigned count = 0;
    std::fputc('[', out);
    for (unsigned index = 0; index < 12; ++index) {
        const auto base = read(ram, 0x217FD0 + index * 4);
        if (!pointer(base, 0x600) ||
            std::find(seen.begin(), seen.begin() + count, base) != seen.begin() + count) continue;
        seen[count++] = base;
        const auto off = base & 0xFFFFFF;
        std::fprintf(out, "%s{\"table_index\":%u,\"object\":%u,\"descriptor\":%u,"
            "\"char_id\":%u,\"actionID\":%u,\"x\":%d,\"y\":%d,"
            "\"facing\":%u,\"active_box_mask\":%u,"
            "\"anim_ptr\":%u,\"frame_word\":%u,\"cursor\":%u,\"ram_hex\":\"",
            count > 1 ? "," : "", index, base, read(ram, off + 0xDC),
            read(ram, off + 0xEA, 1), read(ram, off + 0xEC, 2),
            static_cast<std::int16_t>(read(ram, off, 2)),
            static_cast<std::int16_t>(read(ram, off + 2, 2)),
            read(ram, off + 0x8C, 2), read(ram, off + 0x39E, 1) & 0x3F,
            read(ram, off + 0x200, 4), read(ram, off + 0x2A4, 2),
            read(ram, off + 0x3F8, 4));
        for (unsigned byte = 0; byte < 0x600; ++byte)
            std::fprintf(out, "%02x", ram[off + byte]);
        std::fputs("\"}", out);
    }
    std::fputc(']', out);
}
void sample(Driver& d, const unsigned char* ram, const std::array<unsigned, 2>& actors,
            const dream::sh4::Ctx& cpu, std::uint64_t interrupts) {
    const auto fight_frame = d.frame - d.origin;
    // `interrupts` is a running count, not a per-frame one: two runs that end a frame with
    // different counts delivered a different number of interrupts, which is what a missing or
    // extra polling site looks like from the outside (see the timing notes).
    // `clock` is the value the HUD shows at 0x8C131E2C, which is a COPY of the real round counter.
    // `clock_real` is the counter the round actually runs on (0x8C27CB78, u16 seconds) and
    // `timeover` is the bit the generated code sets when that counter underflows (0x8C35BF24 bit
    // 0x00040000), which is the flag that closes a round by time.
    // `scene` is the long at 0x27CB64 the arcade probe also records (its low half is what the
    // scene index calls the scene word): it is the observable that shows a round actually closing,
    // because neither the point nor the health changes on a time-out.
    // `result` mirrors the arcade frame event: the side bits at 0x27CA8A (tested with `& 3`),
    // the rank byte at 0x27CA9C (winning branches write 1..5) and the gate at 0x369E19 (bit 2).
    // They are what the result router reads; exposing them in versus makes the scene choice
    // auditable without re-deriving it from the scene word alone.
    std::fprintf(d.events, "{\"kind\":\"sample\",\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"interrupts\":%llu,\"clock\":%u,\"clock_real\":%u,\"timeover\":%u,\"scene\":%u,\"result\":{\"side_bits\":%u,\"rank\":%u,\"gate\":%u},\"players\":[",
                 static_cast<unsigned long long>(d.frame),
                 static_cast<unsigned long long>(fight_frame),
                 static_cast<unsigned long long>(cpu.cycles),
                 static_cast<unsigned long long>(interrupts),
                 static_cast<unsigned>(read(ram, 0x131E2Cu, 1)),
                 static_cast<unsigned>(read(ram, 0x27CB78u, 2)),
                 static_cast<unsigned>((read(ram, 0x35BF24u, 4) >> 18) & 1u),
                 static_cast<unsigned>(read(ram, 0x27CB64u, 4)),
                 static_cast<unsigned>(read(ram, 0x27CA8Au, 2)),
                 static_cast<unsigned>(read(ram, 0x27CA9Cu, 1)),
                 static_cast<unsigned>(read(ram, 0x369E19u, 1)));
    for (unsigned side = 0; side < 2; ++side) {
        auto a = actors[side], team = kTeam + side * kStride;
        auto point = read(ram, team + kPoint, 1);
        std::fprintf(d.events, "%s{\"player\":%u,\"object\":%u,\"char_id\":%u,\"point\":%u,"
                     "\"leader\":%u,\"actionID\":%u,\"x\":%d,\"y\":%d,\"health\":%u,\"stun\":%u,\"guard\":%u,"
                     "\"meter\":%u,\"held\":%u",
                     side ? "," : "", side + 1, a ? a + 0x8C000000 : 0,
                     a ? read(ram, a + 0xEA, 1) : 255, point, read(ram, team + 1, 1),
                     a ? read(ram, a + 0xEC, 2) : 65535,
                     a ? static_cast<std::int16_t>(read(ram, a, 2)) : 0,
                     a ? static_cast<std::int16_t>(read(ram, a + 2, 2)) : 0,
                     point < 3 ? read(ram, team + 0x150 + point * 0x20 + 4, 2) : 0,
                     point < 3 ? read(ram, team + 0x150 + point * 0x20 + 8, 2) : 0,
                     point < 3 ? read(ram, team + 0x150 + point * 0x20 + 10, 2) : 0,
                     read(ram, team + kMeter, 2),
                     static_cast<unsigned>(0xFFFF & ~d.buttons[side]));
        if (d.capture_selector_flags && a) {
            const auto action_flags = read(ram, a + 0x494u);
            const auto state_offset = read(ram, 0x0A449Au, 2);
            const auto state_flags = read(ram, a + 0x48Cu);
            const auto state_mask = read(ram, 0x0A449Cu);
            const unsigned table_size = (action_flags & 1u) ? 6u :
                ((read(ram, a + state_offset) & state_mask) ? 8u : 21u);
            std::fprintf(d.events, ",\"action_flags_494\":%u,\"state_flags_48c\":%u,"
                         "\"state_mask_449c\":%u,\"candidate_table_size\":%u",
                         action_flags, state_flags, state_mask, table_size);
        }
        std::fputc('}', d.events);
    }
    std::fputc(']', d.events);
    // The four 16-bit counters fn_8c0cef3c reads at 0x27CBA4 + side*0x1F8 + 0x20..0x26.
    // They are exposed with their offsets, not names, because their semantics are still open.
    std::fputs(",\"counters\":[", d.events);
    for (unsigned side = 0; side < 2; ++side) {
        const auto base = 0x27CBA4u + side * 0x1F8u;
        std::fprintf(d.events, "%s{\"side\":%u,\"p20\":%u,\"p22\":%u,\"p24\":%u,\"p26\":%u}",
                     side ? "," : "", side + 1,
                     static_cast<unsigned>(read(ram, base + 0x20u, 2)),
                     static_cast<unsigned>(read(ram, base + 0x22u, 2)),
                     static_cast<unsigned>(read(ram, base + 0x24u, 2)),
                     static_cast<unsigned>(read(ram, base + 0x26u, 2)));
    }
    std::fputc(']', d.events);
    if (d.capture_sample_objects) {
        std::fputs(",\"objects\":", d.events);
        sample_objects(d.events, ram);
    }
    std::fputs("}\n", d.events);
    if (d.capture_sample_ram) {
        const auto cycle_path = d.output / ("sample-" + std::to_string(fight_frame) + ".cycles");
        std::ofstream cycle_file(cycle_path, std::ios::binary);
        cycle_file.write(reinterpret_cast<const char*>(&cpu.cycles), sizeof(cpu.cycles));
        if (!cycle_file) throw std::runtime_error("versus: cannot write sample cycle count");
        const auto cpu_path = d.output / ("sample-" + std::to_string(fight_frame) + ".cpu.bin");
        std::ofstream cpu_file(cpu_path, std::ios::binary);
        const std::uint32_t cpu_words[19] = {
            cpu.pc, cpu.pr, cpu.sr,
            cpu.r[0], cpu.r[1], cpu.r[2], cpu.r[3],
            cpu.r[4], cpu.r[5], cpu.r[6], cpu.r[7],
            cpu.r[8], cpu.r[9], cpu.r[10], cpu.r[11],
            cpu.r[12], cpu.r[13], cpu.r[14], cpu.r[15],
        };
        cpu_file.write(reinterpret_cast<const char*>(cpu_words), sizeof(cpu_words));
        cpu_file.write(reinterpret_cast<const char*>(&cpu.cycles), sizeof(cpu.cycles));
        cpu_file.write(reinterpret_cast<const char*>(&cpu.next_event), sizeof(cpu.next_event));
        if (!cpu_file) throw std::runtime_error("versus: cannot write sample CPU context");
        for (unsigned side = 0; side != actors.size(); ++side) {
            if (!actors[side]) continue;
            const auto filename = "sample-" + std::to_string(fight_frame) +
                "-p" + std::to_string(side + 1) + ".ram";
            std::ofstream object(d.output / filename, std::ios::binary);
            object.write(reinterpret_cast<const char*>(ram + actors[side]), 0x600);
            if (!object) throw std::runtime_error("versus: cannot write sample RAM");
        }
    }
}
void dump(const std::filesystem::path& path, const void* bytes, std::size_t size) {
    std::ofstream f(path, std::ios::binary);
    f.write(static_cast<const char*>(bytes), static_cast<std::streamsize>(size));
    if (!f) throw std::runtime_error("versus: cannot write capture");
}

void arcade_frame(Driver& d, dream::System& sys, dream::maple::ControllerState& pad) {
    HostCaptureScope host_scope(host_arcade_timing);
    const auto frame = sys.spg.frames();
    const auto* ram = sys.memory.ram();
    if (d.replay) {
        if (frame >= d.replay_inputs.size()) {
            d.fail("replay input file ended before the emulator run");
            return;
        }
        const auto& input = d.replay_inputs[frame];
        pad.buttons = static_cast<std::uint16_t>(~input.p1_buttons);
        pad.rtrigger = input.rtrigger; pad.ltrigger = input.ltrigger;
        pad.joy_x = input.joy_x; pad.joy_y = input.joy_y;
        pad.joy2_x = input.joy2_x; pad.joy2_y = input.joy2_y;
        d.buttons = {pad.buttons, static_cast<std::uint16_t>(~input.p2_buttons)};
    } else {
        pad = d.manual_pad;
        d.buttons = {pad.buttons, d.manual[1]};
    }
    const auto p1 = static_cast<std::uint16_t>(~d.buttons[0]);
    const auto p2 = static_cast<std::uint16_t>(~d.buttons[1]);
    const auto scene = read(ram, 0x27CB64u);
    const auto scene_counter = read(ram, 0x27CB90u);
    // The round clock and its time-out flag, the same pair the versus sample publishes: 0x27CB78 is
    // the counter the round actually runs on (0x8C0A7C50-64 decrements it and 0x8C0A7C9A copies it
    // into the visible 0x8C131E2C), and bit 0x00040000 of 0x8C35BF24 is the flag 0x8C0CB596 consumes
    // when it underflows. Without them an arcade capture cannot tell a round ended on the clock from
    // one that ended on a KO.
    const auto clock_real = read(ram, 0x27CB78u, 2);
    const auto timeover = (read(ram, 0x35BF24u) >> 18) & 1u;
    // The three bytes the end-of-combat router (fn_8c0cdb98, 0x8C0CE5B6) reads before registering
    // the screen the game will run next: the side bits at 0x8C27CA8A (tested with `& 3`), the rank
    // byte at 0x8C27CA9C (the winning branches write 1..5) and the byte gate at 0x8C369E19 (bit 2).
    // Sampling them is what lets a capture show *why* a combat took the win harness instead of the
    // defeat one; without them the outcome chain is observable but not attributable.
    const auto side_bits = read(ram, 0x27CA8Au, 2);
    const auto result_rank = read(ram, 0x27CA9Cu, 1);
    const auto result_gate = read(ram, 0x369E19u, 1);
    // Credits, so a capture can prove the coin was accepted instead of inferring it from a scene
    // change (P1 anchor `credit_accepted`). fn_8c0d4784 -> fn_8c0f6f24 copies the source block at
    // 0x8C38C538 into 0x8C369656 every frame: the u16 sources at 0x8C38C542/544/546 are the
    // authoritative counters, 0x8C369660/662 are the per-side copies and 0x8C369664 is 0x0300 | credits.
    // Measured in docs/research/runtime/rematch-menu-observaciones-2026-11-13.md. Read-only.
    const auto credit_p1 = read(ram, 0x369660u, 2);
    const auto credit_p2 = read(ram, 0x369662u, 2);
    const auto credit_slot3 = read(ram, 0x369664u, 2);
    const auto credit_src_p1 = read(ram, 0x38C542u, 2);
    const auto credit_src_p2 = read(ram, 0x38C544u, 2);
    const auto credit_src_slot3 = read(ram, 0x38C546u, 2);
    const auto counter = [&](unsigned side, unsigned offset) {
        return static_cast<unsigned>(read(ram, 0x27CBA4u + side * 0x1F8u + offset, 2));
    };
    const auto counter_byte = [&](unsigned side, unsigned offset) {
        return static_cast<unsigned>(read(ram, 0x27CBA4u + side * 0x1F8u + offset, 1));
    };
    const std::array<unsigned, 2> actors{active_object(ram, 0), active_object(ram, 1)};
    std::fprintf(d.events, "{\"kind\":\"frame\",\"frame\":%llu,\"input_p1\":%u,\"input_p2\":%u,\"pad1\":[%u,%u,%u,%u,%u,%u,%u],\"scene\":%u,\"scene_counter\":%u,\"clock_real\":%u,\"timeover\":%u,\"sel_phase\":%u,\"order_phase\":%u,\"result\":{\"side_bits\":%u,\"rank\":%u,\"gate\":%u},\"credits\":{\"p1\":%u,\"p2\":%u,\"slot3\":%u,\"source\":[%u,%u,%u]},\"counters\":[{\"side\":1,\"p20\":%u,\"p22\":%u,\"p24\":%u,\"p26\":%u,\"b1\":%u,\"b2b\":%u},{\"side\":2,\"p20\":%u,\"p22\":%u,\"p24\":%u,\"p26\":%u,\"b1\":%u,\"b2b\":%u}],\"pc\":%u,\"pr\":%u,\"sr\":%u,\"cycles\":%llu,\"r\":[",
        static_cast<unsigned long long>(frame), p1, p2, pad.rtrigger, pad.ltrigger,
        pad.joy_x, pad.joy_y, pad.joy2_x, pad.joy2_y, pad.buttons,
        scene, scene_counter, clock_real, timeover,
        read(ram, 0x18F184u, 1), read(ram, 0x18F1FEu, 1),
        side_bits, result_rank, result_gate,
        credit_p1, credit_p2, credit_slot3, credit_src_p1, credit_src_p2, credit_src_slot3,
        counter(0, 0x20), counter(0, 0x22), counter(0, 0x24), counter(0, 0x26), counter_byte(0, 1), counter_byte(0, 43),
        counter(1, 0x20), counter(1, 0x22), counter(1, 0x24), counter(1, 0x26), counter_byte(1, 1), counter_byte(1, 43),
        sys.ctx.pc,
        sys.ctx.pr, sys.ctx.sr, static_cast<unsigned long long>(sys.ctx.cycles));
    for (unsigned i = 0; i != 16; ++i)
        std::fprintf(d.events, "%s%u", i ? "," : "", sys.ctx.r[i]);
    std::fprintf(d.events, "],\"r_bank\":[");
    for (unsigned i = 0; i != 8; ++i)
        std::fprintf(d.events, "%s%u", i ? "," : "", sys.ctx.r_bank[i]);
    std::fprintf(d.events, "],\"special\":[%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u],\"fr_bits\":[",
        sys.ctx.gbr, sys.ctx.vbr, sys.ctx.sr, sys.ctx.ssr, sys.ctx.spc, sys.ctx.sgr,
        sys.ctx.dbr, sys.ctx.mach, sys.ctx.macl, sys.ctx.fpul, sys.ctx.fpscr, sys.ctx.t);
    for (unsigned i = 0; i != 16; ++i)
        std::fprintf(d.events, "%s%u", i ? "," : "", float_bits(sys.ctx.fr[i]));
    std::fprintf(d.events, "],\"xf_bits\":[");
    for (unsigned i = 0; i != 16; ++i)
        std::fprintf(d.events, "%s%u", i ? "," : "", float_bits(sys.ctx.xf[i]));
    std::fprintf(d.events, "],\"fighters\":[");
    for (unsigned side = 0; side != 2; ++side) {
        const auto a = actors[side], team = kTeam + side * kStride;
        const auto slot = read(ram, team + kPoint, 1);
        std::fprintf(d.events, "%s{\"player\":%u,\"object\":%u,\"char_id\":%u,\"action\":%u,\"x\":%d,\"y\":%d,\"health\":%u,\"stun\":%u,\"guard\":%u}",
            side ? "," : "", side + 1, a ? a + 0x8C000000u : 0,
            a ? read(ram, a + 0xEA, 1) : 255,
            a ? read(ram, a + 0xEC, 2) : 65535,
            a ? static_cast<std::int16_t>(read(ram, a, 2)) : 0,
            a ? static_cast<std::int16_t>(read(ram, a + 2, 2)) : 0,
            slot < 3 ? read(ram, team + 0x150 + slot * 0x20 + 4, 2) : 0,
            slot < 3 ? read(ram, team + 0x150 + slot * 0x20 + 8, 2) : 0,
            slot < 3 ? read(ram, team + 0x150 + slot * 0x20 + 10, 2) : 0);
    }
    std::fputs("],\"teams\":", d.events);
    arcade_teams(ram, d.events);
    std::fputs(",\"actors\":", d.events);
    arcade_actors(ram, d.events);
    std::fputs("}\n", d.events);
    if (d.inputs) std::fprintf(d.inputs, "%llu,%u,%u,%u,%u,%u,%u,%u,%u\n",
        static_cast<unsigned long long>(frame), p1, pad.rtrigger, pad.ltrigger,
        pad.joy_x, pad.joy_y, pad.joy2_x, pad.joy2_y, p2);

    const bool state_edge = scene != d.last_scene;
    if (frame == 0 || state_edge || (d.keyframe_every && frame % d.keyframe_every == 0)) {
        HostCaptureScope host_keyframe_scope(host_keyframe_timing);
        char name[64];
        std::snprintf(name, sizeof(name), "keyframe-%010llu.ram",
                      static_cast<unsigned long long>(frame));
        dump(d.output / name, ram, dream::mem::DcMemory::kRamSize);
        std::string cpu_name = name;
        cpu_name.replace(cpu_name.size() - 4, 4, ".cpu.bin");
        dump(d.output / cpu_name, &sys.ctx, sizeof(sys.ctx));
        std::fprintf(d.events, "{\"kind\":\"keyframe\",\"frame\":%llu,\"ram\":\"%s\",\"cpu\":\"%s\",\"scene\":%u,\"pc\":%u,\"pr\":%u,\"sr\":%u,\"sp\":%u}\n",
            static_cast<unsigned long long>(frame), name, cpu_name.c_str(), scene, sys.ctx.pc, sys.ctx.pr,
            sys.ctx.sr, sys.ctx.r[15]);
    }
    d.last_scene = scene;
    if (frame % 60 == 0) {
        std::fflush(d.events);
        if (d.inputs) std::fflush(d.inputs);
    }
}
} // namespace

void kofxi_versus_init() {
    const char* path = std::getenv("KOFXI_VERSUS_SPEC");
    const char* arcade_dir = std::getenv("KOFXI_ARCADE_CAPTURE_DIR");
    const char* replay_file = std::getenv("KOFXI_ARCADE_REPLAY_INPUTS");
    if ((!path || !*path) && (!arcade_dir || !*arcade_dir) && (!replay_file || !*replay_file)) return;
    auto d = std::make_unique<Driver>();
    if ((!path || !*path) && ((arcade_dir && *arcade_dir) || (replay_file && *replay_file))) {
        d->arcade_capture = true;
        d->replay = replay_file && *replay_file;
        const char* out = arcade_dir && *arcade_dir ? arcade_dir : std::getenv("KOFXI_ARCADE_REPLAY_OUT");
        if (!out || !*out) throw std::runtime_error("arcade capture: missing output directory");
        d->output = out;
        if (const char* every = std::getenv("KOFXI_ARCADE_KEYFRAME_EVERY"); every && *every)
            d->keyframe_every = std::strtoull(every, nullptr, 10);
        if (d->replay) {
            std::ifstream in(replay_file);
            std::string row;
            std::uint64_t expected = 0;
            while (std::getline(in, row)) {
                if (row.empty() || row[0] == '#') continue;
                std::istringstream fields(row);
                std::string cell;
                std::array<unsigned, 9> values{};
                for (auto& value : values) {
                    if (!std::getline(fields, cell, ','))
                        throw std::runtime_error("arcade replay: malformed input row");
                    std::size_t used = 0;
                    try { value = static_cast<unsigned>(std::stoul(cell, &used, 10)); }
                    catch (...) { throw std::runtime_error("arcade replay: non-numeric input row"); }
                    if (used != cell.size()) throw std::runtime_error("arcade replay: malformed input value");
                }
                if (std::getline(fields, cell, ',') || values[0] != expected ||
                    values[1] > 0xFFFF || values[2] > 0xFF || values[3] > 0xFF ||
                    values[4] > 0xFF || values[5] > 0xFF || values[6] > 0xFF ||
                    values[7] > 0xFF || values[8] > 0xFFFF)
                    throw std::runtime_error("arcade replay: malformed/non-contiguous input log");
                ReplayInput input{};
                input.p1_buttons = static_cast<std::uint16_t>(values[1]);
                input.rtrigger = static_cast<std::uint8_t>(values[2]);
                input.ltrigger = static_cast<std::uint8_t>(values[3]);
                input.joy_x = static_cast<std::uint8_t>(values[4]);
                input.joy_y = static_cast<std::uint8_t>(values[5]);
                input.joy2_x = static_cast<std::uint8_t>(values[6]);
                input.joy2_y = static_cast<std::uint8_t>(values[7]);
                input.p2_buttons = static_cast<std::uint16_t>(values[8]);
                d->replay_inputs.push_back(input);
                ++expected;
            }
            if (d->replay_inputs.empty()) throw std::runtime_error("arcade replay: no input frames");
        }
        d->events = std::fopen((d->output / "events.ndjson").string().c_str(), "w");
        d->inputs = d->replay ? nullptr : std::fopen((d->output / "inputs.csv").string().c_str(), "w");
        if (!d->events || (!d->replay && !d->inputs))
            throw std::runtime_error("arcade capture: cannot open output files");
        d->duration = d->replay ? d->replay_inputs.size() : 0;
        d->ready = true;
        d->interactive = !d->replay;
        std::fprintf(d->events, "{\"kind\":\"header\",\"version\":1,\"mode\":\"arcade-%s\",\"sampling\":\"guest-vblank-out\"}\n", d->replay ? "replay" : "recording");
        if (!d->replay) std::fprintf(d->inputs, "# frame,p1_buttons_active_high,rtrigger,ltrigger,joy_x,joy_y,joy2_x,joy2_y,p2_buttons_active_high\n");
        driver = std::move(d);
        return;
    }
    std::ifstream input(path);
    std::string line;
    if (!std::getline(input, line) || line != "KOFXI_VERSUS_1")
        throw std::runtime_error("versus: invalid native spec");
    const char* out = std::getenv("KOFXI_VERSUS_OUT");
    if (!out || !*out) throw std::runtime_error("versus: missing output directory");
    d->output = out;
    d->capture_sample_ram = std::getenv("KOFXI_VERSUS_SAMPLE_RAM") != nullptr;
    d->capture_sample_objects = std::getenv("KOFXI_VERSUS_SAMPLE_OBJECTS") != nullptr;
    d->capture_selector_flags = std::getenv("KOFXI_VERSUS_SELECTOR_FLAGS") != nullptr;
    unsigned sides = 0;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string key;
        row >> key;
        if (key == "limits") {
            unsigned interactive = 0;
            row >> d->duration >> d->timeout >> interactive;
            d->interactive = interactive != 0;
        } else if (key == "free") {
            unsigned on = 0;
            row >> on;
            d->free_select = on != 0;
        } else if (key == "team") {
            unsigned side = 0;
            row >> side;
            if (side > 1) throw std::runtime_error("versus: invalid player");
            for (auto& id : d->teams[side]) row >> id;
            for (auto& id : d->order[side]) row >> id;
            row >> d->leader[side];
            sides |= 1u << side;
            auto sorted = d->order[side];
            std::sort(sorted.begin(), sorted.end());
            if (sorted != std::array<unsigned, 3>{0, 1, 2} || d->leader[side] > 2 ||
                std::any_of(d->teams[side].begin(), d->teams[side].end(), [](unsigned id) { return id >= 40; }))
                throw std::runtime_error("versus: invalid team/order/leader");
        } else if (key == "action") {
            Action a{}; row >> a.side >> a.at >> a.frames >> a.buttons;
            if (a.side > 1 || !a.frames || a.at >= d->duration || a.frames > d->duration - a.at || a.buttons > 0xFFFF)
                throw std::runtime_error("versus: invalid action");
            d->actions.push_back(a);
        } else if (key == "resources") {
            kofxi::VersusResourceControl c{};
            row >> c.side >> c.at >> c.first >> c.second >> c.address;
            if (c.side > 1u || c.at >= d->duration || c.address < 0x8C000000u ||
                c.address + 4u > 0x8E000000u ||
                std::any_of(d->resource_controls.begin(), d->resource_controls.end(),
                    [&](const auto& previous) { return previous.side == c.side && previous.at == c.at; }))
                throw std::runtime_error("versus: invalid or duplicate resource control");
            d->resource_controls.push_back(c);
        } else if (key == "health") {
            kofxi::VersusPointHealth c{};
            row >> c.side >> c.at >> c.value;
            if (c.side > 1u || c.at >= d->duration || c.value > 0xFFFFu ||
                std::any_of(d->point_health_controls.begin(), d->point_health_controls.end(),
                    [&](const auto& previous) { return previous.side == c.side && previous.at == c.at; }))
                throw std::runtime_error("versus: invalid or duplicate point health control");
            d->point_health_controls.push_back(c);
        } else if (key == "cpu") {
            kofxi::VersusCpuControl c{};
            row >> c.side >> c.at;
            if (c.side > 1u || c.at >= d->duration ||
                std::any_of(d->cpu_controls.begin(), d->cpu_controls.end(),
                    [&](const auto& previous) { return previous.side == c.side; }))
                throw std::runtime_error("versus: invalid or duplicate cpu control");
            d->cpu_controls.push_back(c);
        } else if (key == "clock") {
            kofxi::VersusClockControl c{};
            row >> c.at >> c.value;
            unsigned hold = 0;
            if (row >> hold) c.hold = hold != 0u; else row.clear();
            unsigned boot_at = 0;
            if (row >> boot_at) { c.has_boot_at = true; c.boot_at = boot_at; } else row.clear();
            unsigned rearm = 0;
            if (row >> rearm) c.rearm = rearm != 0u; else row.clear();
            if (c.at >= d->duration || c.value > 0xFFu ||
                std::any_of(d->clock_controls.begin(), d->clock_controls.end(),
                    [&](const auto& previous) { return previous.at == c.at; }))
                throw std::runtime_error("versus: invalid or duplicate clock control");
            d->clock_controls.push_back(c);
        } else if (key == "flags") {
            kofxi::VersusFlagControl c{};
            row >> c.at >> c.clear_mask;
            if (c.at >= d->duration)
                throw std::runtime_error("versus: invalid flags control");
            d->flag_controls.push_back(c);
        } else if (key == "capture") {
            Capture c{}; row >> c.at >> c.label;
            if (c.at >= d->duration || c.label.empty() || c.label.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos)
                throw std::runtime_error("versus: invalid capture");
            d->captures.push_back(c);
        } else throw std::runtime_error("versus: unknown native spec field");
        std::string extra;
        if (!row || (row >> extra)) throw std::runtime_error("versus: malformed native spec row");
    }
    if (sides != 3 || !d->duration || d->duration > 1000000 || !d->timeout || d->timeout > 1000000)
        throw std::runtime_error("versus: incomplete native spec");
    d->events = std::fopen((d->output / "events.ndjson").string().c_str(), "w");
    if (!d->events) throw std::runtime_error("versus: cannot open event log");
    std::fprintf(d->events, "{\"kind\":\"header\",\"version\":1,\"mode\":\"versus\",\"sampling\":\"vblank-out\"}\n");
    driver = std::move(d);
}
void kofxi_install_launch_trace(dream::System& sys) {
    if (!std::getenv("KOFXI_LAUNCH_TRACE")) return;
    auto previous = std::move(dream::sh4::guest_call_hook);
    dream::sh4::guest_call_hook = [&sys, previous](dream::sh4::Ctx& ctx,
                                                  dream::Memory& memory, std::uint32_t target) {
        if (previous) previous(ctx, memory, target);
        if (!driver || !driver->launch_trace) return;
        constexpr std::array<std::uint32_t, 7> entries{
            0x8C0EA218u, 0x8C0EA3ACu, 0x8C0EA44Cu, 0x8C0EA498u,
            0x8C0EAB7Cu, 0x8C0A5EC8u, 0x8C0CA038u};
        auto& d = *driver;
        for (unsigned i = 0; i < entries.size(); ++i) {
            if (target != entries[i] || d.launch_entry_seen[i]) continue;
            d.launch_entry_seen[i] = true;
            const auto stem = "entry-" + std::to_string(target);
            dump(d.output / (stem + ".ram"), sys.memory.ram(), dream::mem::DcMemory::kRamSize);
            dump(d.output / (stem + ".cpu.bin"), &ctx, sizeof(ctx));
            std::fprintf(d.events, "{\"kind\":\"launch_entry\",\"source\":\"guest_entry\","
                "\"frame\":%llu,\"target\":%u,\"pc\":%u,\"pr\":%u,\"r4\":%u,"
                "\"scene\":%u,\"resource_ready\":%u,\"selector\":%u,\"snapshot\":\"%s\"}\n",
                static_cast<unsigned long long>(sys.spg.frames()), target, ctx.pc, ctx.pr, ctx.r[4],
                read(sys.memory.ram(), 0x27CB64), read(sys.memory.ram(), 0x217544, 1),
                read(sys.memory.ram(), 0x369956, 1), stem.c_str());
            std::fflush(d.events);
        }
    };
}
// Read-only probe for the attract text handler that reads p[-1] of obj+0x208. Gated and capped:
// it observes the guest's own null-initialised field, it does not seed or repair guest state.
void kofxi_install_text_probe(dream::System& sys) {
    if (!std::getenv("KOFXI_TEXT_PROBE")) return;
    auto previous = std::move(dream::sh4::guest_call_hook);
    auto remaining = std::make_shared<unsigned>(16);
    dream::sh4::guest_call_hook = [&sys, previous, remaining](dream::sh4::Ctx& ctx,
                                                  dream::Memory& memory, std::uint32_t target) {
        if (previous) previous(ctx, memory, target);
        if (target != 0x8C0E8B8Cu || *remaining == 0) return;
        --*remaining;
        const auto object = ctx.r[6];
        if (object < 0x8C000000u || object > 0x8D000000u) return;
        const auto* ram = sys.memory.ram();
        const auto offset = object & 0xFFFFFFu;
        std::printf("text handler: frame %llu index %u object %08x text %08x length %u marker %u\n",
                    static_cast<unsigned long long>(sys.spg.frames()), ctx.r[5], object,
                    read(ram, offset + 0x208u), read(ram, offset + 0x208u, 1),
                    read(ram, offset + 0x21Cu, 1));
        std::fflush(stdout);
    };
}
bool kofxi_versus_active() { return bool(driver); }
bool kofxi_versus_arcade_capture() { return driver && driver->arcade_capture; }
std::uint64_t kofxi_versus_origin() { return driver ? driver->origin : 0; }
bool kofxi_versus_ready() { return driver && driver->ready; }
bool kofxi_versus_interactive() { return driver && driver->interactive && driver->ready; }
std::uint16_t kofxi_versus_p2() { return driver ? driver->buttons[1] : 0xFFFF; }
void kofxi_versus_manual(std::uint16_t p1, std::uint16_t p2) {
    if (driver) driver->manual = {p1, p2};
}
void kofxi_versus_arcade_controls(const dream::maple::ControllerState& p1, std::uint16_t p2) {
    if (!driver || !driver->arcade_capture) return;
    driver->manual_pad = p1;
    driver->manual[1] = p2;
}
std::string kofxi_versus_error() { return driver ? driver->error : ""; }

bool kofxi_versus_tick(dream::System& sys, dream::maple::ControllerState& pad) {
    if (!driver) return false;
    auto& d = *driver;
    if (d.arcade_capture) {
        arcade_frame(d, sys, pad);
        return false;
    }
    d.frame = sys.spg.frames();
    const auto* ram = sys.memory.ram();
    // Read-only discovery for direct entry/rematch. Local snapshots, NOT savestates.
    if (d.launch_trace && d.launch_trace_remaining) {
        const auto scene = read(ram, 0x27CB64);
        if (scene != d.last_scene) {
            const auto stem = "launch-" + std::to_string(d.frame);
            dump(d.output / (stem + ".ram"), ram, dream::mem::DcMemory::kRamSize);
            dump(d.output / (stem + ".cpu.bin"), &sys.ctx, sizeof(sys.ctx));
            std::fprintf(d.events, "{\"kind\":\"launch_transition\",\"frame\":%llu,"
                "\"scene\":%u,\"previous_scene\":%u,\"resource_ready\":%u,\"selector\":%u,"
                "\"pc\":%u,\"pr\":%u,\"sp\":%u,\"snapshot\":\"%s\"}\n",
                static_cast<unsigned long long>(d.frame), scene, d.last_scene,
                read(ram, 0x217544, 1), read(ram, 0x369956, 1),
                sys.ctx.pc, sys.ctx.pr, sys.ctx.r[15], stem.c_str());
            std::fflush(d.events);
            d.last_scene = scene;
            --d.launch_trace_remaining;
        }
    }
    d.buttons = {0xFFFF, 0xFFFF};
    std::array<unsigned, 2> actors{active_object(ram, 0), active_object(ram, 1)};
    if (!d.ready) {
        if (d.frame >= d.timeout && !d.free_select) d.fail("boot timeout before requested versus became ready");
        auto cursors = task_data(ram, kCharTask), orders = task_data(ram, kOrderTask);
        for (unsigned side = 0; side < 2; ++side) {
            // The task exists during menu animations. Release all buttons and
            // let each new selection stage settle before sending another edge.
            if (orders[side]) {
                auto count = read(ram, orders[side] + 1, 1);
                if (orders[side] != d.order_task[side] || count != d.order_count[side]) {
                    d.order_task[side] = orders[side];
                    d.order_count[side] = count;
                    d.order_changed[side] = d.frame;
                    d.pulses[side] = {};
                    if (count == 3) {
                        auto team = kTeam + side * kStride;
                        for (unsigned slot = 0; slot < 3; ++slot) {
                            d.final_chars[side][slot] = read(ram, team + 0x150 + slot * 0x20, 1);
                            d.final_order[side][slot] = read(ram, team + 0x78 + slot, 1);
                            d.final_assignment[side][slot] = read(ram, team + 0x15C + slot * 0x20, 1);
                        }
                    }
                    std::fprintf(d.events, "{\"kind\":\"order_transition\",\"frame\":%llu,\"player\":%u,\"count\":%u}\n",
                                 static_cast<unsigned long long>(d.frame), side + 1, count);
                }
            }
            const bool order_settled = orders[side] && d.frame - d.order_changed[side] >= 90;
            // Keep the final observation if the guest removes the task during
            // the transition; later scene setup can reorder the team records.
            if (!d.free_select && d.order_count[side] == 3 && d.frame - d.order_changed[side] >= 90 &&
                !d.order_verified[side]) {
                bool matches = true;
                for (unsigned slot = 0; slot < 3; ++slot) {
                    matches &= d.final_chars[side][slot] == d.teams[side][slot];
                    matches &= d.final_order[side][slot] == d.order[side][slot];
                    auto assignment = d.final_assignment[side][slot];
                    matches &= bool(assignment & 0x80) == (slot == d.leader[side]);
                }
                if (!matches) {
                    for (unsigned slot = 0; slot < 3; ++slot)
                        std::fprintf(d.events, "{\"kind\":\"order_mismatch\",\"player\":%u,\"slot\":%u,\"char_id\":%u,\"order\":%u,\"assignment\":%u,\"expected_char\":%u,\"expected_order\":%u,\"expected_leader\":%s}\n",
                                     side + 1, slot, d.final_chars[side][slot],
                                     d.final_order[side][slot], d.final_assignment[side][slot],
                                     d.teams[side][slot], d.order[side][slot], slot == d.leader[side] ? "true" : "false");
                    d.fail("selected team/order/leader differs from requested scenario");
                }
                else d.order_verified[side] = true;
            }
            auto& pulse = d.pulses[side];
            if (pulse.held && d.frame < pulse.start + 8) {
                d.buttons[side] = static_cast<std::uint16_t>(~pulse.held);
                continue;
            }
            if (pulse.held && d.frame < pulse.start + 24) continue;
            pulse.held = 0;
            if (cursors[side] && read(ram, 0x18F184) == 17) {
                d.seen_select = true;
                if (d.free_select) continue;  // eligen los jugadores
                auto team = kTeam + side * kStride;
                // 0686BE increments the task's selected-member counter.
                // team+55 is the team size, not a remaining-picks counter.
                auto picked = read(ram, cursors[side] + 6, 2);
                if (picked > 3) { d.fail("invalid selection count"); continue; }
                for (unsigned slot = 0; slot < picked; ++slot)
                    if (read(ram, team + 0x150 + slot * 0x20, 1) != d.teams[side][slot])
                        d.fail("character selection differs from requested team");
                if (picked < 3) {
                    auto current = read(ram, cursors[side] + 4, 2), wanted = d.teams[side][picked];
                    auto held = current == wanted ? kofxi::ButtonScript::bit_for("lp") : navigate(ram, side, current, wanted);
                    if (!held) { d.fail("requested character has no available selection path"); continue; }
                    d.pulse(side, held);
                }
            } else if (orders[side] && read(ram, 0x18F1FE, 1) == 4 && !d.free_select) {
                auto picked = read(ram, orders[side] + 1, 1);
                if (!order_settled) continue;
                if (picked < 3) {
                    // AW packet / BIOS ordering differs from the game's ABCDE:
                    // game A/B/C = lp/lk/hp (botones 1/4/2) and E = blowback.
                    const unsigned bits[]{kofxi::ButtonScript::bit_for("lp"), kofxi::ButtonScript::bit_for("lk"), kofxi::ButtonScript::bit_for("hp")};
                    auto slot = d.order[side][picked];
                    auto held = bits[slot];
                    // Order Select records bit 0x80 in member+0x10 when E is held.
                    if (slot == d.leader[side]) held |= kofxi::ButtonScript::bit_for("blowback");
                    d.pulse(side, held);
                }
            } else if ((!d.seen_select ||
                        (!d.free_select && read(ram, kTeam + side * kStride + 0x5A, 1) != 1)) &&
                       d.frame >= 600) {
                // Credits once, then START pulses to enter and skip HOW TO PLAY.
                if (d.frame == 600) d.pulse(side, kofxi::ButtonScript::bit_for("coin"));
                else if (d.frame >= 660 && (d.frame - 660) % 90 == side * 24)
                    d.pulse(side, kofxi::ButtonScript::bit_for("start"));
            }
            if (pulse.held) d.buttons[side] = static_cast<std::uint16_t>(~pulse.held);
        }
        // Seleccion libre: la pelea esta lista en cuanto la escena de combate (0x303) tiene los dos actores.
        bool neutral = d.free_select
            ? d.seen_select && actors[0] && actors[1] && read(ram, 0x27CB64, 2) == 0x303
            : d.order_verified[0] && d.order_verified[1] && actors[0] && actors[1];
        for (unsigned side = 0; side < 2 && neutral && !d.free_select; ++side) {
            auto team = kTeam + side * kStride;
            neutral = read(ram, team + 0x5A, 1) == 1 && // human, as consumed by 067C98/06D89C
                      read(ram, actors[side] + 0xEA, 1) == d.teams[side][d.order[side][0]] &&
                      read(ram, actors[side] + 0xEC, 2) == 0;
        }
        d.stable = neutral ? d.stable + 1 : 0;
        // Opt-in diagnosis: a boot timeout does not distinguish a stalled guest
        // from the driver's actor/neutral-state assumptions. Observe both.
        const char* readiness_trace = std::getenv("KOFXI_VERSUS_READINESS_TRACE");
        if (readiness_trace && std::strcmp(readiness_trace, "1") == 0 &&
            (d.frame % 60 == 0 || d.frame >= d.timeout)) {
            std::fprintf(d.events,
                "{\"kind\":\"readiness\",\"frame\":%llu,\"stable\":%u,\"neutral\":%s,\"players\":[",
                static_cast<unsigned long long>(d.frame), static_cast<unsigned>(d.stable),
                neutral ? "true" : "false");
            for (unsigned side = 0; side < 2; ++side) {
                const auto team = kTeam + side * kStride;
                std::fprintf(d.events,
                    "%s{\"player\":%u,\"order_verified\":%s,\"point\":%u,\"human\":%u,"
                    "\"expected_char\":%u,\"selected_object\":%u,\"selected_char\":%u,\"selected_action\":%u}",
                    side ? "," : "", side + 1, d.order_verified[side] ? "true" : "false",
                    read(ram, team + kPoint, 1), read(ram, team + 0x5A, 1),
                    d.teams[side][d.order[side][0]], actors[side] ? actors[side] + 0x8C000000u : 0,
                    actors[side] ? read(ram, actors[side] + 0xEA, 1) : 255,
                    actors[side] ? read(ram, actors[side] + 0xEC, 2) : 65535);
            }
            std::fputs("],\"actors\":", d.events);
            arcade_actors(ram, d.events);
            std::fputs("}\n", d.events);
            std::fflush(d.events);
        }
        // Both actors can be neutral while the round announcement still blocks
        // input. In the observed boot it lasts >60 frames after actor creation.
        // Leave three seconds of neutral frames before starting user actions.
        if (d.stable >= (d.free_select ? 1u : 180u)) {
            d.ready = true; d.origin = d.frame;
            d.buttons = {0xFFFF, 0xFFFF};
            std::fprintf(d.events, "{\"kind\":\"ready\",\"frame\":%llu}\n", static_cast<unsigned long long>(d.frame));
            std::printf("versus: requested match ready at guest frame %llu\n", static_cast<unsigned long long>(d.frame));
        }
        if (d.frame % 60 == 0) {
            auto visuals = task_data(ram, 0x8C06D068);
            for (unsigned side = 0; side < 2; ++side) {
                if (!orders[side]) continue;
                auto input = 0x21408Cu + (side ? 5u : 0u) * 0x22E;
                std::fprintf(d.events, "{\"kind\":\"order_state\",\"frame\":%llu,\"player\":%u,\"count\":%u,\"used\":%u,\"visual_phase\":%u,\"held\":%u,\"pressed\":%u}\n",
                             static_cast<unsigned long long>(d.frame), side + 1,
                             read(ram, orders[side] + 1, 1), read(ram, orders[side] + 2, 1),
                             visuals[side] ? read(ram, visuals[side] + 1, 1) : 255,
                             read(ram, input + 2, 2), read(ram, input + 4, 2));
            }
            std::fprintf(d.events, "{\"kind\":\"boot\",\"frame\":%llu,\"scene\":%u,\"select_phase\":%u,\"order_phase\":%u,\"cursor_data\":[%u,%u],\"team_size\":[%u,%u],\"order_data\":[%u,%u]}\n",
                         static_cast<unsigned long long>(d.frame), read(ram, kTeam + 0x10, 2), read(ram, 0x18F184), read(ram, 0x18F1FE, 1),
                         cursors[0], cursors[1], read(ram, kTeam + 0x55, 1), read(ram, kTeam + kStride + 0x55, 1), orders[0], orders[1]);
            std::fflush(d.events);
        }
    }
    // Un control de reloj con `boot_at` se aplica tambien antes de la pelea: el
    // arranque de ronda ocurre en la fase de seleccion y un personaje cuya entrada
    // tarda mas que los 99 segundos del reloj agota la ronda antes de empezar.
    if (!d.ready) {
        for (auto& control : d.clock_controls)
            if (control.has_boot_at)
                kofxi::apply_versus_clock_control(sys.memory, control, 0, d.frame, sys.ctx.cycles, d.events, false);
        for (auto& control : d.flag_controls)
            kofxi::apply_versus_flag_control(sys.memory, control, 0, d.frame, sys.ctx.cycles, d.events, false);
    }
    if (d.ready) {
        auto f = d.frame - d.origin;
        if (d.duration && f >= d.duration) {
            d.done = true;
            for (const auto& control : d.resource_controls)
                if (!control.applied) d.fail("requested resource control was not applied");
            for (const auto& control : d.point_health_controls)
                if (!control.applied) d.fail("requested point health control was not applied");
            for (const auto& control : d.cpu_controls)
                if (!control.applied) d.fail("requested cpu control was not applied");
            for (const auto& control : d.clock_controls)
                if (!control.applied) d.fail("requested clock control was not applied");
            for (const auto& capture : d.captures)
                if (!capture.written) d.fail("requested capture was not written");
            if (d.error.empty()) std::fprintf(d.events, "{\"kind\":\"complete\",\"frame\":%llu,\"fight_frames\":%llu}\n",
                         static_cast<unsigned long long>(d.frame), static_cast<unsigned long long>(f));
            std::fflush(d.events);
        } else {
            for (auto& control : d.resource_controls)
                kofxi::apply_versus_resource_control(sys.memory, control, f, d.frame, sys.ctx.cycles, d.events);
            for (auto& control : d.point_health_controls)
                kofxi::apply_versus_point_health(sys.memory, control, f, d.frame, sys.ctx.cycles, d.events);
            for (auto& control : d.cpu_controls)
                kofxi::apply_versus_cpu_control(sys.memory, control, f, d.frame, sys.ctx.cycles, d.events);
            for (auto& control : d.clock_controls)
                kofxi::apply_versus_clock_control(sys.memory, control, f, d.frame, sys.ctx.cycles, d.events, true);
            for (auto& control : d.flag_controls)
                kofxi::apply_versus_flag_control(sys.memory, control, f, d.frame, sys.ctx.cycles, d.events, true);
            for (const auto& a : d.actions)
                if (f >= a.at && f - a.at < a.frames)
                    d.buttons[a.side] &= static_cast<std::uint16_t>(~a.buttons);
            if (d.interactive)
                for (unsigned side = 0; side < 2; ++side) d.buttons[side] &= d.manual[side];
            sample(d, ram, actors, sys.ctx, sys.interrupts_delivered);
        }
    }
    if (!d.error.empty()) dump(d.output / "failure.ram", ram, dream::mem::DcMemory::kRamSize);
    pad.buttons = d.buttons[0];
    return d.done || !d.error.empty();
}

void kofxi_versus_record_manual_contact(const unsigned char* ram,
                                       std::uint32_t box1, std::uint32_t box2) {
    if (!driver || !driver->ready || !driver->capture_sample_objects ||
        !pointer(box1, 10) || !pointer(box2, 10)) return;
    auto& d = *driver;
    std::fprintf(d.events, "{\"kind\":\"manual_c_contact_pair\",\"frame\":%llu,"
        "\"fight_frame\":%llu,\"box1\":%u,\"box2\":%u,\"box1_bytes\":\"",
        static_cast<unsigned long long>(d.frame),
        static_cast<unsigned long long>(d.frame - d.origin), box1, box2);
    for (unsigned byte = 0; byte < 10; ++byte)
        std::fprintf(d.events, "%02x", ram[(box1 & 0xFFFFFF) + byte]);
    std::fputs("\",\"box2_bytes\":\"", d.events);
    for (unsigned byte = 0; byte < 10; ++byte)
        std::fprintf(d.events, "%02x", ram[(box2 & 0xFFFFFF) + byte]);
    std::fputs("\"}\n", d.events);
}

void kofxi_versus_capture(dream::System& sys, const std::vector<std::uint32_t>& stream,
                          const std::uint32_t* regs) {
    if (!driver || !driver->ready) return;
    auto& d = *driver;
    for (auto& c : d.captures) {
        if (c.written || d.frame - d.origin < c.at || stream.empty()) continue;
        auto stem = d.output / ("capture-" + std::to_string(c.at) + "-" + c.label);
        dump(stem.string() + ".bin", stream.data(), stream.size() * 4);
        dump(stem.string() + ".bin.vram", sys.memory.vram(), dream::mem::DcMemory::kVramSize);
        dump(stem.string() + ".bin.vram.regs", regs, 0x2000);
        dump(stem.string() + ".ram", sys.memory.ram(), dream::mem::DcMemory::kRamSize);
        c.written = true;
        std::fprintf(d.events, "{\"kind\":\"capture\",\"requested\":%llu,\"fight_frame\":%llu,\"frame\":%llu,\"label\":\"%s\"}\n",
                     static_cast<unsigned long long>(c.at), static_cast<unsigned long long>(d.frame - d.origin),
                     static_cast<unsigned long long>(d.frame), c.label.c_str());
    }
}

// ---- Juego en red (fase 9.2): llegar los dos a la seleccion de personajes ----
// Antes de empezar la sesion, cada lado corre el arranque por su cuenta con estas entradas, que
// dependen solo de la memoria del juego y del cuadro: los dos llegan al mismo estado sin enviar nada.
// Mismo camino que el escenario versus de arriba: una moneda por lado y START cada 90 cuadros hasta
// que el lado esta en la seleccion como jugador humano (equipo + 0x5A == 1).
namespace {
struct AutoJoin {
    std::uint64_t pulse_start[2] = {0, 0};
    std::uint16_t pulse_held[2] = {0, 0};
    std::uint64_t next_coin = 600, next_start = 0;
    unsigned coins = 0, chute = 0, credits_before = 0;
    unsigned starts_unanswered = 0;  // START enviados sin que entre nadie (creditos que el juego no acepta)
    bool waiting_coin = false;
    unsigned last_picked[2] = {0, 0}, last_credits = 0;
    bool last_human[2] = {false, false};
} g_join;
}  // namespace

// Arranque de la partida en red hasta la seleccion de personajes (etapa 3d).
// En KOF XI los creditos son COMUNES: una moneda sube a 1 los dos contadores (0x369660 y 0x369662
// son copias del mismo valor; docs/research/runtime/rematch-menu-observaciones-2026-11-13.md) y
// cada START gasta una. Antes se metia una moneda "por lado" y el lado 2 se daba por pagado al ver
// el contador en 1: el lado 1 gastaba ese credito, el 2 se quedaba sin entrar y el reloj le elegia
// el equipo al 1, que terminaba jugando contra la CPU (etapas 3a-3c).
// Ahora: monedas de a una (comprobando que cada una suba el contador) hasta tener 2 creditos, START
// por los dos en el mismo cuadro, y si falta alguno, otra moneda y START solo por ese. Se termina
// con los dos humanos en la seleccion y sin ningun personaje elegido.
// Solo depende de la memoria del juego y del cuadro: da lo mismo en los dos PCs.
bool kofxi_autojoin_step(const unsigned char* ram, std::uint64_t frame, std::uint16_t out[2], char* note,
                         std::size_t note_n) {
    if (note && note_n) note[0] = 0;
    auto say = [&](const char* fmt, auto... args) {
        if (note && note_n && !note[0]) std::snprintf(note, note_n, fmt, args...);
    };
    const auto cursors = task_data(ram, kCharTask);
    const bool select = read(ram, 0x18F184) == 17;
    const unsigned credits = read(ram, 0x369660u, 2);
    bool human[2], ready[2];
    unsigned picked[2];
    for (unsigned side = 0; side < 2; ++side) {
        out[side] = 0xFFFFu;
        human[side] = read(ram, kTeam + side * kStride + 0x5A, 1) == 1;
        picked[side] = cursors[side] ? read(ram, cursors[side] + 6, 2) : 0;
        ready[side] = cursors[side] && select && human[side];
    }
    const bool done = ready[0] && ready[1] && picked[0] == 0 && picked[1] == 0;
    if (picked[0] != g_join.last_picked[0] || picked[1] != g_join.last_picked[1])
        say("AVISO elegidos %u/%u antes de empezar (humanos %d/%d)", picked[0], picked[1], human[0], human[1]);
    if (human[0] != g_join.last_human[0] || human[1] != g_join.last_human[1]) g_join.starts_unanswered = 0;
    if (human[0] != g_join.last_human[0] || human[1] != g_join.last_human[1])
        say("humanos %d/%d, creditos %u, seleccion %d", human[0], human[1], credits, select);
    if (credits != g_join.last_credits) say("creditos %u -> %u", g_join.last_credits, credits);
    g_join.last_picked[0] = picked[0];
    g_join.last_picked[1] = picked[1];
    g_join.last_human[0] = human[0];
    g_join.last_human[1] = human[1];
    g_join.last_credits = credits;
    if (done || frame < 600) return done;

    // Pulso en curso: 8 cuadros apretado y 16 suelto.
    bool busy = false;
    for (unsigned side = 0; side < 2; ++side) {
        auto& held = g_join.pulse_held[side];
        if (held && frame < g_join.pulse_start[side] + 8) out[side] = static_cast<std::uint16_t>(~held);
        if (held && frame < g_join.pulse_start[side] + 24) busy = true;
        else held = 0;
    }
    if (busy) return false;
    auto pulse = [&](unsigned side, std::uint16_t bit) {
        g_join.pulse_held[side] = bit;
        g_join.pulse_start[side] = frame;
        out[side] = static_cast<std::uint16_t>(~bit);
    };

    const unsigned missing = (human[0] ? 0u : 1u) + (human[1] ? 0u : 1u);
    if (missing == 0) {
        // Los dos entraron: START solo por el que aun no esta en la seleccion (salta HOW TO PLAY).
        if (frame >= g_join.next_start && (!ready[0] || !ready[1])) {
            for (unsigned side = 0; side < 2; ++side)
                if (!ready[side]) pulse(side, kofxi::ButtonScript::bit_for("start"));
            g_join.next_start = frame + 90;
        }
        return false;
    }

    // Si la moneda anterior no subio el contador, la proxima va por la otra ranura.
    if (g_join.waiting_coin && frame >= g_join.next_coin) {
        if (credits <= g_join.credits_before) g_join.chute ^= 1u;
        g_join.waiting_coin = false;
    }
    // Respaldo: si tres START seguidos no hacen entrar a nadie, el juego no acepta esos creditos
    // (etapa 3l: el contador mostraba 2 y START no respondia). Se mete una moneda de verdad.
    const bool stuck = g_join.starts_unanswered >= 3;
    // 1) Monedas de a una hasta tener un credito por cada lado que falta.
    if (credits < missing || stuck) {
        if (stuck && !g_join.waiting_coin && frame >= g_join.next_coin)
            say("AVISO START sin respuesta con %u creditos: se mete una moneda", credits), g_join.starts_unanswered = 0;
        if (!g_join.waiting_coin && frame >= g_join.next_coin && g_join.coins < 40) {
            pulse(g_join.chute, kofxi::ButtonScript::bit_for("coin"));
            ++g_join.coins;
            g_join.credits_before = credits;
            g_join.waiting_coin = true;
            g_join.next_coin = frame + 60;
            say("moneda %u por la ranura %u (creditos %u, faltan %u)", g_join.coins, g_join.chute + 1, credits, missing);
        }
        return false;
    }
    // 2) START por todos los que faltan, en el mismo cuadro, cada 90 cuadros.
    if (frame >= g_join.next_start) {
        for (unsigned side = 0; side < 2; ++side)
            if (!human[side]) pulse(side, kofxi::ButtonScript::bit_for("start"));
        g_join.next_start = frame + 90;
        ++g_join.starts_unanswered;
        say("START %s%s (creditos %u)", human[0] ? "" : "1", human[1] ? "" : "2", credits);
    }
    return false;
}

// Resumen para el registro de la sesion: escena actual (16 bits bajos de la palabra de escena),
// tipo de cada lado (equipo + 0x5A: 1 humano, 2 CPU) y creditos de cada lado (hasta 15).
std::uint32_t kofxi_match_signature(const unsigned char* ram) {
    const unsigned scene = read(ram, 0x27CB64u, 4) & 0xFFFFu;
    const unsigned t0 = read(ram, kTeam + 0x5A, 1) & 0xFu, t1 = read(ram, kTeam + kStride + 0x5A, 1) & 0xFu;
    const unsigned c0 = std::min(read(ram, 0x369660u, 2), 15u), c1 = std::min(read(ram, 0x369662u, 2), 15u);
    return scene | t0 << 16 | t1 << 20 | c0 << 24 | c1 << 28;
}

std::uint32_t kofxi_scene_word(const unsigned char* ram) { return read(ram, 0x27CB64u, 4); }

// Equipo de un lado para el registro de la sesion en red (fase 9.4): ids de personaje de los tres
// miembros en el orden en que se eligieron (kTeam + 0x150 + 0x20 * miembro, el mismo campo que
// usa unavailable()). Nombres segun docs/research/f4-roster-inventory-2026-10-11.md.
void kofxi_team_ids(const unsigned char* ram, unsigned side, unsigned out[3]) {
    for (unsigned slot = 0; slot < 3; ++slot) out[slot] = read(ram, kTeam + side * kStride + 0x150 + slot * 0x20, 1);
}
// Lider del equipo (9.9.3): miembro 0..2, o -1 si no se sabe. Primero el bit 7 del byte de posicion de cada
// miembro (kTeam + 0x15C + 0x20 * miembro, el que escriben los equipos directos de prueba), luego team+0x51.
int kofxi_team_leader(const unsigned char* ram, unsigned side) {
    const unsigned team = kTeam + side * kStride;
    for (unsigned slot = 0; slot < 3; ++slot)
        if (read(ram, team + 0x15C + slot * 0x20, 1) & 0x80) return static_cast<int>(slot);
    // 9.9.3: en el juego real el bit anterior no aparece. El indice del lider (0..2, en el orden en que se
    // eligieron los personajes) esta en team+0x51: comprobado en peleas con el lider en las tres posiciones
    // contra el anillo verde de la pantalla de orden, y sigue igual despues de un KO.
    const unsigned slot = read(ram, team + 0x51, 1);
    return slot < 3 ? static_cast<int>(slot) : -1;
}
// 9.13 (como el panel TEAM del port PS2): de cada miembro (en el orden en que se eligieron), si esta derrotado
// (vida 0xFFFF, el mismo dato que usa el dano del combo) y su lugar en el orden de pelea (byte de posicion
// team + 0x15C + 0x20 * miembro, sin el bit 7). place[] queda {0,1,2} si los tres lugares no son 0, 1 y 2.
// on_screen: el miembro que esta en pantalla, por los personajes vivos de la tabla de objetos (el byte team+0x53
// puede quedarse en el anterior durante un cambio); -1 si no se sabe.
void kofxi_team_state(const unsigned char* ram, unsigned side, bool ko[3], unsigned place[3], int& on_screen) {
    const unsigned team = kTeam + side * kStride;
    bool seen[3] = {false, false, false};
    bool ok = true;
    for (unsigned slot = 0; slot < 3; ++slot) {
        ko[slot] = read(ram, team + 0x154 + slot * 0x20, 2) > 0x7FFFu;
        place[slot] = read(ram, team + 0x15C + slot * 0x20, 1) & 0x7Fu;
        if (place[slot] > 2 || seen[place[slot]]) ok = false;
        else seen[place[slot]] = true;
    }
    if (!ok)
        for (unsigned slot = 0; slot < 3; ++slot) place[slot] = slot;
    const unsigned point = read(ram, team + kPoint, 1);
    bool live[3] = {false, false, false};
    unsigned count = 0;
    for (unsigned i = 0; i < 12; ++i) {
        const auto p = read(ram, 0x217FD0 + 4 * i);
        if (!pointer(p, 0x35A)) continue;
        const auto descriptor = read(ram, (p & 0xFFFFFF) + 0xDC);
        const auto slot = (descriptor >> 4) & 3u;
        if (!(descriptor & 0x300u) || (descriptor & 3u) != side || slot >= 3 || ko[slot]) continue;
        if (!live[slot]) ++count;
        live[slot] = true;
    }
    on_screen = -1;
    if (count == 1) {
        for (unsigned slot = 0; slot < 3; ++slot)
            if (live[slot]) on_screen = static_cast<int>(slot);
    } else if (point < 3 && (count == 0 || live[point]) && !ko[point]) {
        on_screen = static_cast<int>(point);
    }
}
// 0.9.17: los nombres del panel TEAM en mayusculas y minusculas, los mismos del port PS2 (la lista de
// odabugs, formas cortas). kofxi_char_name sigue en mayusculas para los registros.
const char* kofxi_char_display_name(unsigned id) {
    static const char* const kNames[] = {
        "Ash", "Oswald", "Shen Woo", "Elisabeth", "Duo Lon", "Benimaru", "Terry", "Kim",
        "Duck King", "Ryo", "Yuri", "King", "B. Jenet", "Gato", "Tizoc", "Ralf",
        "Clark", "Whip", "Athena", "Kensou", "Momoko", "Vanessa", "Mary", "Ramon",
        "Malin", "Kasumi", "Eiji", "K'", "Kula", "Maxima", "Kyo", "Iori",
        "Shingo", "Gai", "Hayate", "Adelheid", "Silber", "Jyazu", "Shion", "Magaki"};
    return id < sizeof kNames / sizeof kNames[0] ? kNames[id] : nullptr;
}

const char* kofxi_char_name(unsigned id) {
    static const char* const kNames[] = {
        "ASH", "OSWALD", "SHEN WOO", "ELISABETH", "DUO LON", "BENIMARU", "TERRY", "KIM",
        "DUCK KING", "RYO", "YURI", "KING", "B. JENET", "GATO", "TIZOC", "RALF",
        "CLARK", "WHIP", "ATHENA", "KENSOU", "MOMOKO", "VANESSA", "BLUE MARY", "RAMON",
        "MALIN", "KASUMI", "EIJI", "K'", "KULA", "MAXIMA", "KYO", "IORI",
        "SHINGO", "GAI", "HAYATE", "ADEL", "SILBER", "JYAZU", "SHION", "MAGAKI"};
    return id < sizeof kNames / sizeof kNames[0] ? kNames[id] : nullptr;
}
