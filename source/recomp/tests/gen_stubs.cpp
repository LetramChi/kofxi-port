// Relleno para compilar las pruebas sin datos del juego (GitHub Actions o una copia sin ROM).
// register_devices.cpp nombra estas funciones del codigo traducido; ninguna prueba las ejecuta.
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/ctx.h"

#include <cstdio>
#include <cstdlib>

namespace {
[[noreturn]] void no_game(const char* name) {
    std::fprintf(stderr, "%s: no hay codigo traducido del juego en esta compilacion\n", name);
    std::abort();
}
}  // namespace

namespace dream::gen {
#define KOFXI_GEN_STUB(fn) \
    void fn(dream::sh4::Ctx&, dream::Memory&) { no_game(#fn); }
KOFXI_GEN_STUB(fn_8c0ca038)
KOFXI_GEN_STUB(fn_8c079b32)
KOFXI_GEN_STUB(fn_8c0950cc)
KOFXI_GEN_STUB(fn_8c079918)
KOFXI_GEN_STUB(fn_8c081ce0)
KOFXI_GEN_STUB(fn_8c0668e4)
KOFXI_GEN_STUB(fn_8c0242c4)
KOFXI_GEN_STUB(fn_8c0e9028)
KOFXI_GEN_STUB(fn_8c0d6666)
#undef KOFXI_GEN_STUB
}  // namespace dream::gen
