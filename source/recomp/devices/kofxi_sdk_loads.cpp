// 0.9.25 (S2, medicion): registro de las lecturas del cartucho. Ver kofxi_sdk_loads.h.
#include "kofxi_sdk_loads.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

namespace {

constexpr std::uint32_t kMaxOpenVar = 0x148138u;  // sxFsMaxOpen (desplazamiento desde 0x8C000000)
constexpr std::uint32_t kFileVar = 0x148148u;     // sxFsFile: puntero a la tabla
constexpr unsigned kEntry = 64, kMaxFiles = 16;

struct Slot {
    bool busy = false;
    std::uint64_t since = 0;
    std::uint32_t fad = 0, size = 0, pos0 = 0;
    bool fight = false;
};
struct Done {
    std::uint64_t frame;
    unsigned frames;
    std::uint32_t fad, size, bytes;
    int slot;
    bool fight;
};

struct State {
    bool checked = false, on = false, registered = false;
    Slot slots[kMaxFiles];
    std::vector<Done> done;
} L;

std::uint32_t rd32(const unsigned char* ram, std::uint32_t off) {
    std::uint32_t v;
    std::memcpy(&v, ram + off, 4);
    return v;
}

}  // namespace

bool kofxi_load_log_enabled() {
    if (!L.checked) {
        L.checked = true;
        const char* e = std::getenv("KOFXI_LOAD_LOG");
        L.on = e && *e && std::strcmp(e, "0") != 0;
        if (L.on) std::fprintf(stderr, "load log: on (logs/load_log.txt al salir)\n");
    }
    return L.on;
}

void kofxi_load_log_frame(const unsigned char* ram, std::uint64_t frame, bool in_fight) {
    if (!kofxi_load_log_enabled() || !ram) return;
    if (!L.registered) {
        L.registered = true;
        std::atexit(kofxi_load_log_close);
    }
    const std::uint32_t table = rd32(ram, kFileVar);
    const std::uint32_t max_open = rd32(ram, kMaxOpenVar);
    if ((table & 0xFF000000u) != 0x8C000000u || max_open > kMaxFiles - 1) return;  // sxFs aun sin iniciar
    for (unsigned i = 0; i <= max_open; ++i) {
        const std::uint32_t e = (table & 0x00FFFFFFu) + i * kEntry;
        if (e + kEntry > 0x01000000u) break;
        const bool used = rd32(ram, e) != 0;
        const auto stat = static_cast<std::int32_t>(rd32(ram, e + 12));
        const bool busy = used && stat == -1;
        Slot& s = L.slots[i];
        if (busy && !s.busy) {
            s = Slot{true, frame, rd32(ram, e + 20), rd32(ram, e + 24), rd32(ram, e + 28), in_fight};
        } else if (!busy && s.busy) {
            const std::uint32_t pos = used ? rd32(ram, e + 28) : s.pos0;
            L.done.push_back({s.since, static_cast<unsigned>(frame - s.since), s.fad, s.size, pos - s.pos0,
                              static_cast<int>(i), s.fight || in_fight});
            s.busy = false;
        }
    }
}

void kofxi_load_log_close() {
    if (!L.on || L.done.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories("logs", ec);
    std::FILE* f = std::fopen("logs/load_log.txt", "wb");
    if (!f) return;
    std::fprintf(f, "KOF XI cartridge reads (KOFXI_LOAD_LOG=1)\n");
    std::fprintf(f, "frame, frames taken, slot, fad, file size, bytes read, during a fight\n");
    unsigned in_fight = 0, total = 0, longest = 0;
    for (const Done& d : L.done) {
        std::fprintf(f, "%llu %u %d %08x %u %u %s\n", static_cast<unsigned long long>(d.frame), d.frames, d.slot,
                     d.fad, d.size, d.bytes, d.fight ? "fight" : "-");
        total += d.frames;
        longest = std::max(longest, d.frames);
        if (d.fight) ++in_fight;
    }
    std::fprintf(f, "\nreads: %zu, during a fight: %u, frames in total: %u, longest: %u\n", L.done.size(), in_fight,
                 total, longest);
    std::fclose(f);
    std::fprintf(stderr, "load log: %zu lecturas, %u en pelea (logs/load_log.txt)\n", L.done.size(), in_fight);
    L.done.clear();
}
