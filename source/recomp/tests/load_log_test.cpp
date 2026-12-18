// 0.9.25 (S2, medicion): KOFXI_LOAD_LOG con RAM sintetica (tabla de sxFs y directorio de gdFsDmy), sin la ROM.
#include "kofxi_sdk_loads.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static void w32(std::vector<unsigned char>& ram, std::uint32_t addr, std::uint32_t v) {
    std::memcpy(ram.data() + (addr & 0x00FFFFFFu), &v, 4);
}

int main() {
#ifdef _WIN32
    _putenv_s("KOFXI_LOAD_LOG", "1");
#else
    setenv("KOFXI_LOAD_LOG", "1", 1);
#endif
    std::vector<unsigned char> ram(0x1000000);
    // sxFs: sxFsMaxOpen = 1 (dos archivos), tabla en 0x8C200000.
    w32(ram, 0x8C148138u, 1);
    w32(ram, 0x8C148148u, 0x8C200000u);
    // gdFsDmy: obra en 0x8C300000, directorio en 0x8C310000 con dos archivos.
    w32(ram, 0x8C134ADCu, 0x8C300000u);
    w32(ram, 0x8C300000u + 0x1044u, 0x8C310000u);
    w32(ram, 0x8C310000u, 2);
    const std::uint32_t e0 = 0x8C310000u + 8 + 256, e1 = e0 + 56;
    w32(ram, e0, 0x1000);
    w32(ram, e0 + 4, 0x8000);
    std::memcpy(ram.data() + (e0 & 0xFFFFFF) + 8, "KYO.BIN", 8);
    w32(ram, e1, 0x2000);
    w32(ram, e1 + 4, 0x100000);
    std::memcpy(ram.data() + (e1 & 0xFFFFFF) + 8, "STAGE01.BIN", 12);

    const std::uint32_t f0 = 0x8C200000u, f1 = f0 + 64;
    auto file = [&](std::uint32_t f, std::uint32_t used, std::int32_t stat, std::uint32_t fad, std::uint32_t size,
                    std::uint32_t pos) {
        w32(ram, f, used);
        w32(ram, f + 12, static_cast<std::uint32_t>(stat));
        w32(ram, f + 20, fad);
        w32(ram, f + 24, size);
        w32(ram, f + 28, pos);
    };
    for (std::uint64_t frame = 0; frame < 40; ++frame) {
        if (frame == 10) file(f0, 1, -1, 0x1000, 0x8000, 0);       // lectura entera de KYO.BIN, fuera de pelea
        if (frame == 14) file(f0, 1, 0, 0x1000, 0x8000, 0x8000);
        if (frame == 20) file(f1, 1, -1, 0x2010, 0x10000, 0);      // a mitad de STAGE01.BIN, en pelea
        if (frame == 30) file(f1, 1, 0, 0x2010, 0x10000, 0x10000);
        kofxi_load_log_frame(ram.data(), frame, frame >= 18);
    }
    kofxi_load_log_close();

    std::ifstream in("logs/load_log.txt");
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string log = ss.str();
    const char* want[] = {"10 4 0 00001000 32768 32768 - KYO.BIN\n", "20 10 1 00002010 65536 65536 fight STAGE01.BIN (+16)\n",
                          "reads: 2, during a fight: 1, frames in total: 14, longest: 10"};
    int fails = 0;
    for (const char* w : want)
        if (log.find(w) == std::string::npos) {
            std::fprintf(stderr, "FAIL: falta \"%s\"\n", w);
            ++fails;
        }
    if (fails) {
        std::fprintf(stderr, "%s", log.c_str());
        return EXIT_FAILURE;
    }
    std::printf("load-log-test: PASS (lecturas, cuadros, pelea y nombres de archivo)\n");
    return 0;
}
