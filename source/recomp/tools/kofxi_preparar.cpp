// Preparador de la ROM sin el juego: escribe data/*.dec y config/extracted/kofxi_payload.bin.
// Lo usa el kit que se compila en el PC del jugador (Preparar.ps1), antes de que exista kofxi_boot.
//   kofxi_preparar [kofxi.zip | carpeta de chips]   (sin argumento: lo busca en roms/ y aqui)
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "kofxi_prepare.h"

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    const fs::path root = fs::current_path();
    const fs::path source = argc > 1 ? fs::path(argv[1]) : kofxi_prepare_find_rom(root);
    if (source.empty() && !kofxi_prepare_needed(root)) return 0;
    if (source.empty()) {
        std::fprintf(stderr, "kofxi.zip was not found. Copy it into the roms folder.\n");
        return 2;
    }
    std::string error;
    std::vector<std::string> log;
    const bool ok = kofxi_prepare(source, root, error, &log, [](int step, int total, const std::string& line) {
        std::printf("[%d/%d] %s\n", step, total, line.c_str());
    });
    for (const auto& line : log) std::printf("%s\n", line.c_str());
    if (!ok) std::fprintf(stderr, "ERROR: %s\n", error.c_str());
    return ok ? 0 : 1;
}
