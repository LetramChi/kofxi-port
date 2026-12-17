// 0.9.19: el informe de cierre en Linux y macOS. `crash_test <modo>` en una carpeta vacia:
//   segv   anota inputs, escribe en el log y se cae (SIGSEGV): tienen que quedar logs/crash.txt y la linea en el log
//   abort  igual con std::abort()
//   exit   sale normal: todo lo escrito queda en logs/startup.log
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "kofxi_crash.h"

int main(int argc, char** argv) {
    const char* mode = argc > 1 ? argv[1] : "exit";
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // como el juego (configure_console)
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    kofxi::log_start(false);
    kofxi::crash_install("logs");
    std::printf("hola desde stdout\n");
    std::fprintf(stderr, "hola desde stderr\n");
    for (unsigned f = 0; f < 100; ++f) {
        kofxi::crash_note_input(0, f >= 50 ? 0x0040 : 0);
        kofxi::crash_note_input(1, f >= 70 ? 0x0004 : 0);
        kofxi::crash_note_frame(f < 60 ? 0x0102u : 0x0303u);
    }
    if (!std::strcmp(mode, "segv")) {
        volatile int* p = nullptr;
        *p = 1;
    }
    if (!std::strcmp(mode, "abort")) std::abort();
    return 0;
}
