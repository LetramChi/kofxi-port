#pragma once
#include "dream/runtime/mem/dc_memory.h"
#include <cstdint>
#include <cstdio>

namespace kofxi {
// Explicit diagnostic intervention, not a guest write or natural gameplay.
struct VersusResourceControl {
    unsigned side = 0;
    std::uint64_t at = 0;
    std::uint32_t first = 0, second = 0;
    // Por defecto el meter de DM/LDM del lado (`0x8C27CBDC + lado*0x1F8`, con su vecino en +4).
    // `address` permite apuntar a cualquier otra palabra del estado de equipo, que es lo que hace
    // falta para preparar medidores que no son ese (skill bar, tag meter) sin inventar constantes.
    std::uint32_t address = 0x8C27CBDCu;
    bool applied = false;
};
inline bool apply_versus_resource_control(dream::mem::DcMemory& memory,
    VersusResourceControl& control, std::uint64_t fight_frame,
    std::uint64_t guest_frame, std::uint64_t cycles, std::FILE* events) {
    if (control.applied || fight_frame != control.at) return false;
    if (control.side > 1u) return false;
    const auto address = control.address + control.side * 0x1F8u;
    const auto before_first = memory.read32(address);
    const auto before_second = memory.read32(address + 4u);
    // PC zero distinguishes the host intervention from original SH-4 stores.
    memory.write32_at(0u, address, control.first);
    memory.write32_at(0u, address + 4u, control.second);
    control.applied = true;
    std::fprintf(events,
        "{\"kind\":\"resource_override\",\"source\":\"host_diagnostic\","
        "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"player\":%u,"
        "\"addresses\":[%u,%u],\"before\":[%u,%u],\"after\":[%u,%u]}\n",
        static_cast<unsigned long long>(guest_frame),
        static_cast<unsigned long long>(fight_frame),
        static_cast<unsigned long long>(cycles), control.side + 1u,
        address, address + 4u, before_first, before_second, control.first, control.second);
    return true;
}
// Explicit diagnostic intervention, not a guest write or natural gameplay: forces the health of the
// point that is currently fighting, which is the word the versus sampler reports as `health`. It
// exists so the KO path (a round ending by a fighter going down, and the team bringing in the next
// member) can be reached without having to play a full round down; the arcade captures recorded so
// far end their rounds on the clock and never cross health zero.
struct VersusPointHealth {
    unsigned side = 0;
    std::uint64_t at = 0;
    std::uint32_t value = 0;
    bool applied = false;
};
inline bool apply_versus_point_health(dream::mem::DcMemory& memory, VersusPointHealth& control,
    std::uint64_t fight_frame, std::uint64_t guest_frame, std::uint64_t cycles, std::FILE* events) {
    if (control.applied || fight_frame != control.at) return false;
    if (control.side > 1u || control.value > 0xFFFFu) return false;
    // Guest addresses: DcMemory reads and writes live in the 0x8C000000 space, the same
    // convention the resource control next to this one uses.
    const auto team = 0x8C27CB54u + control.side * 0x1F8u;
    // kTeam+0x53 (= 0x8C27CBA4+3), the field the engine actually writes and follows; kTeam+3 is
    // not a game field (see kPoint in versus.cpp).
    const auto point = memory.read8(team + 0x53u);
    if (point >= 3u) return false;                        // only the three team slots exist
    const auto address = team + 0x150u + point * 0x20u + 4u;
    const auto before = memory.read16(address);
    memory.write16_at(0u, address, static_cast<std::uint16_t>(control.value));
    control.applied = true;
    std::fprintf(events,
        "{\"kind\":\"point_health_override\",\"source\":\"host_diagnostic\","
        "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"player\":%u,\"point\":%u,"
        "\"address\":%u,\"before\":%u,\"after\":%u}\n",
        static_cast<unsigned long long>(guest_frame),
        static_cast<unsigned long long>(fight_frame),
        static_cast<unsigned long long>(cycles), control.side + 1u, point,
        address, before, control.value);
    return true;
}
// Explicit diagnostic intervention, not a guest write or natural gameplay: marks a side's live
// fighters as CPU-controlled using the descriptor bits the arcade mode uses (bit 0x200 means
// arcade CPU, bit 0x100 player-controlled; see arcade_actors()). Without it a versus scenario
// leaves player 2 idle, and none of the CPU decision code ever runs, which is why the arcade
// replay was the only route that exercised it.
struct VersusCpuControl {
    unsigned side = 0;
    std::uint64_t at = 0;
    bool applied = false;
};
inline bool apply_versus_cpu_control(dream::mem::DcMemory& memory, VersusCpuControl& control,
    std::uint64_t fight_frame, std::uint64_t guest_frame, std::uint64_t cycles, std::FILE* events) {
    if (control.applied || fight_frame != control.at) return false;
    if (control.side > 1u) return false;
    unsigned marked = 0;
    for (unsigned i = 0; i < 12u; ++i) {           // the same live-character table arcade_actors reads
        const auto p = memory.read32(0x8C217FD0u + 4u * i);
        if (!p) continue;
        const auto off = p & 0xFFFFFFu;
        const auto where = 0x8C000000u + off + 0xDCu;
        const auto descriptor = memory.read32(where);
        if ((descriptor & 3u) != control.side) continue;
        if (!(descriptor & 0x300u)) continue;     // only live fighters carry either bit
        memory.write32_at(0u, where, (descriptor & ~0x100u) | 0x200u);
        ++marked;
    }
    control.applied = marked != 0;
    if (!control.applied) return false;
    std::fprintf(events,
        "{\"kind\":\"cpu_side_override\",\"source\":\"host_diagnostic\","
        "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"player\":%u,\"fighters\":%u}\n",
        static_cast<unsigned long long>(guest_frame),
        static_cast<unsigned long long>(fight_frame),
        static_cast<unsigned long long>(cycles), control.side + 1u, marked);
    return true;
}
// Explicit diagnostic intervention: forces the REAL round clock at 0x8C27CB78, the u16 second
// counter the round actually runs on. 0x8C131E2C, the address the training cheat tables use, is a
// derived copy rewritten from this one every frame (generated code 0x8C0A7C2C copies +0x27CB78 to
// +0x27CB7E and 0x8C0A7C9A copies it to 0x8C131E2C), which is why forcing the copy does nothing:
// measured, forcing it to 0 left 98 on the next frame and the round never ended.
// The time-out trigger is this counter underflowing: the generated code sets bit 0x00040000 of
// 0x8C35BF24 when 0x8C27CB78 goes below zero, and that flag is what closes the round.
struct VersusClockControl {
    std::uint64_t at = 0;
    std::uint32_t value = 0;
    // Holding it every frame keeps the counter from being refilled; a single write is enough if the
    // caller wants to watch it tick, but draining needs the hold.
    bool hold = false;
    bool applied = false;
    // Un control con `boot_at` distinto de "sin valor" se aplica tambien ANTES de
    // que exista pelea, en frames absolutos de invitado.  Hace falta porque el
    // arranque de ronda (fn_8c0ca158, que pone el reloj a 99) ocurre en la fase
    // de seleccion, y un personaje cuya entrada tarda mas que los 99 segundos del
    // reloj agota la ronda antes de que empiece la pelea.
    bool has_boot_at = false;
    std::uint64_t boot_at = 0;
    // Modo `rearm`: NO sostiene el reloj; lo deja correr hasta que se agota
    // (llega a 0) y entonces lo repone a `value`.  Hace falta porque el script
    // de entrada de K' (Sec4 141) usa el opcode A075, que compara el reloj de
    // ronda con 0 y encola el estado siguiente SOLO cuando el reloj se agota:
    // sostener el reloj a 99 deja al luchador clavado en su entrada.
    bool rearm = false;
    // El control se arma cuando ve el reloj con el valor que la ronda le dio
    // (99); antes de eso el reloj vale 0 y escribirlo impediria el arranque.
    bool armed = false;
};
inline bool apply_versus_clock_control(dream::mem::DcMemory& memory, VersusClockControl& control,
    std::uint64_t fight_frame, std::uint64_t guest_frame, std::uint64_t cycles, std::FILE* events,
    bool in_fight = true) {
    // En fase de arranque el disparador es el frame absoluto de invitado; en la
    // pelea es el frame de pelea.
    if (control.has_boot_at && !in_fight) {
        if (guest_frame < control.boot_at) return false;
    } else if (fight_frame < control.at) {
        return false;
    }
    if (control.rearm) {
        // El reloj se deja correr; solo se repone cuando llega a 0.  Antes de
        // armarse (reloj con el valor que la ronda le dio) no se toca nada: el
        // arranque de ronda pone el reloj a 99 y escribirlo antes impediria
        // ese arranque.
        const auto current = memory.read16(0x8C27CB78u);
        if (current == control.value) control.armed = true;
        if (!control.armed) return false;
        if (current > 0u) return false;
        const auto before = current;
        memory.write16_at(0u, 0x8C27CB78u, static_cast<std::uint16_t>(control.value));
        std::fprintf(events,
            "{\"kind\":\"clock_override\",\"source\":\"host_diagnostic\","
            "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"address\":%u,"
            "\"before\":%u,\"after\":%u,\"hold\":%d,\"phase\":\"%s\",\"mode\":\"rearm\"}\n",
            static_cast<unsigned long long>(guest_frame),
            static_cast<unsigned long long>(fight_frame),
            static_cast<unsigned long long>(cycles), 0x8C27CB78u, before, control.value,
            control.hold ? 1 : 0, in_fight ? "fight" : "boot");
        control.applied = true;
        return true;
    }
    if (control.has_boot_at && !in_fight) {
        // Solo se repone cuando el reloj ya vale lo que se quiere sostener: antes
        // del arranque de ronda (fn_8c0ca158) el contador vale 0 y escribirlo
        // impediria que la ronda lo pusiera a 99.
        if (memory.read16(0x8C27CB78u) != control.value) return false;
    }
    if (control.applied && !control.hold) return false;
    if (control.value > 0xFFFFu) return false;   // the counter is a halfword
    const auto before = memory.read16(0x8C27CB78u);
    memory.write16_at(0u, 0x8C27CB78u, static_cast<std::uint16_t>(control.value));
    if (!control.applied)
        std::fprintf(events,
            "{\"kind\":\"clock_override\",\"source\":\"host_diagnostic\","
            "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"address\":%u,"
            "\"before\":%u,\"after\":%u,\"hold\":%d,\"phase\":\"%s\"}\n",
            static_cast<unsigned long long>(guest_frame),
            static_cast<unsigned long long>(fight_frame),
            static_cast<unsigned long long>(cycles), 0x8C27CB78u, before, control.value,
            control.hold ? 1 : 0, in_fight ? "fight" : "boot");
    control.applied = true;
    return true;
}
// Un control de banderas limpia bits de la palabra de banderas del juego
// (0x8C35BF24).  El bit 0x00040000 es el de fin por tiempo: lo pone
// 0x8C0A7C7C cuando el reloj de ronda desborda, y lo consume la tarea TimeOver
// (0x8C0CB596) para cerrar la ronda. .Clear permite quitarlo, que es lo que
// hace falta cuando el reloj se repone (personajes cuya entrada tarda mas que
// los 99 segundos del reloj).
struct VersusFlagControl {
    std::uint64_t at = 0;
    std::uint32_t clear_mask = 0;
    bool applied = false;
};
inline bool apply_versus_flag_control(dream::mem::DcMemory& memory, VersusFlagControl& control,
    std::uint64_t fight_frame, std::uint64_t guest_frame, std::uint64_t cycles, std::FILE* events,
    bool in_fight = true) {
    if (control.at > (in_fight ? fight_frame : guest_frame)) return false;
    const auto before = memory.read32(0x8C35BF24u);
    const auto after = before & ~control.clear_mask;
    if (after == before) return false;
    memory.write32_at(0u, 0x8C35BF24u, after);
    std::fprintf(events,
        "{\"kind\":\"flag_override\",\"source\":\"host_diagnostic\","
        "\"frame\":%llu,\"fight_frame\":%llu,\"cycles\":%llu,\"address\":%u,"
        "\"before\":%u,\"after\":%u,\"clear_mask\":%u,\"phase\":\"%s\"}\n",
        static_cast<unsigned long long>(guest_frame),
        static_cast<unsigned long long>(fight_frame),
        static_cast<unsigned long long>(cycles), 0x8C35BF24u, before, after,
        control.clear_mask, in_fight ? "fight" : "boot");
    control.applied = true;
    return true;
}
} // namespace kofxi
