// 0.9.26.1: respaldos de la placa del port (ver kofxi_net_saves.h). Solo datos: fuera de KOFXI_SIM_ID.
#include "kofxi_net_saves.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace {
struct SaveRun {
    unsigned offset, size;
};
#include "kofxi_net_saves_data.inc"

template <std::size_t N>
std::vector<unsigned char> build(const SaveRun (&runs)[N], const unsigned char* bytes) {
    std::vector<unsigned char> d(131072, 0xFF);
    std::size_t at = 0;
    for (const auto& r : runs) {
        for (unsigned i = 0; i < r.size; ++i) d[r.offset + i] = bytes[at + i];
        at += r.size;
    }
    return d;
}
}  // namespace

std::vector<unsigned char> kofxi_standard_save(unsigned which) {
    return which == 0 ? build(kAwFlashRuns, kAwFlashBytes) : build(kConsoleRuns, kConsoleBytes);
}

unsigned kofxi_install_standard_saves(const std::string& dir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    unsigned n = 0;
    const char* const names[2] = {"aw_bios_flash.bin", "console.bin"};
    for (unsigned i = 0; i < 2; ++i) {
        const fs::path p = fs::path(dir) / names[i];
        if (fs::exists(p, ec)) continue;
        fs::create_directories(dir, ec);
        const auto d = kofxi_standard_save(i);
        std::ofstream f(p, std::ios::binary);
        f.write(reinterpret_cast<const char*>(d.data()), static_cast<std::streamsize>(d.size()));
        if (f) {
            ++n;
            std::fprintf(stderr, "respaldos: %s del port (AREA OTHER, ENGLISH, DIFFICULTY 6, BLOOD ON)\n", p.string().c_str());
        }
    }
    return n;
}
