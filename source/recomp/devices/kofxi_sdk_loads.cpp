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
// gdFsDmy (gdFsDmy.c del aw-sdk): gdFsDmyWork en 0x8C134ADC (literal de gdFsInit2); en la obra, dirrec en +0x1044;
// la tabla: dir_num, max_ent, path[256] y entradas de 56 bytes {fad, fsize, fname[48]}.
constexpr std::uint32_t kGdFsWorkVar = 0x134ADCu;
constexpr std::uint32_t kWorkDirrec = 0x1044u, kDirTable = 8u + 256u, kDirEntry = 56u, kMaxDir = 4096u;

struct Slot {
    bool busy = false;
    std::uint64_t since = 0;
    std::uint32_t fad = 0, size = 0, pos0 = 0;
    bool fight = false;
    std::string name;
};
struct Done {
    std::uint64_t frame;
    unsigned frames;
    std::uint32_t fad, size, bytes;
    int slot;
    bool fight;
    std::string name;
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

bool in_ram(std::uint32_t addr, std::uint32_t len) {
    return (addr & 0xFF000000u) == 0x8C000000u && (addr & 0x00FFFFFFu) + len <= 0x01000000u;
}

// Nombre del archivo del cartucho que empieza en fad (o que lo contiene), segun el directorio que cargo gdFsInit2.
std::string file_name(const unsigned char* ram, std::uint32_t fad) {
    const std::uint32_t work = rd32(ram, kGdFsWorkVar);
    if (!in_ram(work, kWorkDirrec + 4)) return {};
    const std::uint32_t dir = rd32(ram, (work & 0x00FFFFFFu) + kWorkDirrec);
    if (!in_ram(dir, kDirTable)) return {};
    const std::uint32_t num = rd32(ram, dir & 0x00FFFFFFu);
    if (num == 0 || num > kMaxDir || !in_ram(dir, kDirTable + num * kDirEntry)) return {};
    std::string inside;
    for (std::uint32_t i = 0; i < num; ++i) {
        const std::uint32_t e = (dir & 0x00FFFFFFu) + kDirTable + i * kDirEntry;
        const std::uint32_t efad = rd32(ram, e), esize = rd32(ram, e + 4);
        const char* n = reinterpret_cast<const char*>(ram + e + 8);
        const void* z = std::memchr(n, 0, 48);
        const std::string nm(n, z ? static_cast<const char*>(z) - n : 48);
        if (efad == fad) return nm;
        if (inside.empty() && fad > efad && fad < efad + (esize + 2047) / 2048) inside = nm + " (+" + std::to_string(fad - efad) + ")";
    }
    return inside;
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
            s = Slot{true, frame, rd32(ram, e + 20), rd32(ram, e + 24), rd32(ram, e + 28), in_fight, {}};
            s.name = file_name(ram, s.fad);
        } else if (!busy && s.busy) {
            const std::uint32_t pos = used ? rd32(ram, e + 28) : s.pos0;
            L.done.push_back({s.since, static_cast<unsigned>(frame - s.since), s.fad, s.size, pos - s.pos0,
                              static_cast<int>(i), s.fight || in_fight, s.name});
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
    std::fprintf(f, "frame, frames taken, slot, fad, file size, bytes read, during a fight, file\n");
    unsigned in_fight = 0, total = 0, longest = 0;
    for (const Done& d : L.done) {
        std::fprintf(f, "%llu %u %d %08x %u %u %s %s\n", static_cast<unsigned long long>(d.frame), d.frames, d.slot,
                     d.fad, d.size, d.bytes, d.fight ? "fight" : "-", d.name.empty() ? "?" : d.name.c_str());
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
