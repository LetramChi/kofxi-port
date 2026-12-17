// 0.9.24: nombres del SDK (kofxi_names) y paso de una vuelta de la pila nativa a la funcion del juego.
// Sin el juego: la tabla de funciones del runtime se reemplaza por tres funciones de prueba.
#include <cstdio>
#include <cstring>
#include <string>

#include "kofxi_names.h"
#include "dream/runtime/sh4/abi.h"

namespace dream::sh4 {
// Lo que kofxi_names usa del runtime, de mentira.
void f_coin(Ctx&, ::dream::Memory&) { std::puts("coin"); }
void f_start(Ctx&, ::dream::Memory&) { std::puts("start"); }
void f_game(Ctx&, ::dream::Memory&) { std::puts("game"); }
GuestFn find_function(std::uint32_t address, ::dream::Memory*) noexcept {
    switch (address & 0x1FFFFFFFu) {
        case 0x0C0F4B24u: return &f_coin;
        case 0x0C010000u: return &f_start;
        case 0x0C0A0000u: return &f_game;
        default: return nullptr;
    }
}
void register_functions(const FunctionEntry*, std::size_t) noexcept {}
void call_direct(Ctx&, ::dream::Memory&, std::uint32_t, GuestFn) {}
void call_indirect(Ctx&, ::dream::Memory&, std::uint32_t) {}
void call_guest_direct(Ctx&, ::dream::Memory&, std::uint32_t, GuestFn) {}
void call_guest_indirect(Ctx&, ::dream::Memory&, std::uint32_t) {}
}  // namespace dream::sh4

namespace {
int failures = 0;
void expect(const char* what, const std::string& got, const char* want) {
    const bool ok = got.find(want) != std::string::npos;
    std::printf("%s %-28s %s\n", ok ? "ok  " : "FAIL", what, got.c_str());
    if (!ok) ++failures;
}
std::string name_of(std::uint32_t a) {
    char buf[192];
    kofxi::format_guest_name(a, buf, sizeof buf);
    return buf;
}
}  // namespace

int main() {
    std::printf("tabla: %s\n", kofxi::sdk_names_info());
    // Rutinas del SDK, por su direccion y por sus alias de memoria.
    expect("sx_Coin (orden del fuente)", name_of(0x8C0F4B24u), "sxCoinInit  [sx_Coin, sx (board library)]");
    expect("alias P0", name_of(0x0C0F4B24u), "fn_8c0f4b24  sxCoinInit");
    expect("Shinobi/Sega", name_of(0x8C0FC8A0u), "[");
    expect("dentro de una rutina", name_of(0x8C0F4B28u), "sxCoinInit+0x4");
    expect("sx_Input, solo el modulo", name_of(0x8C0F5266u), "[");
    expect("direccion suelta del .c", name_of(0x8C0F6184u), "sxSysGetDevice");
    expect("codigo del juego", name_of(0x8C0A0000u), "fn_8c0a0000  (game code)");
    expect("zona de la placa", name_of(0x8C0F3E50u), "board library");
    expect("zona, sin nombre vecino", name_of(0x8C0F1000u), "fn_8c0f1000  [in SNK common code (shared with NGBC)]");
    expect("sx_Credit (sx_symbols.tsv)", name_of(0x8C0F8258u), "sxBookkeepCoinIn  [sx_Credit");

    kofxi::GuestName n;
    if (!kofxi::guest_name(0x8C0F4B24u, n) || !n.code || std::strcmp(n.module, "sx_Coin") != 0) {
        std::puts("FAIL guest_name sx_Coin");
        ++failures;
    }

    // De la pila nativa a la funcion del juego.
    kofxi::guest_frames_init();
    if (kofxi::guest_frames_count() != 3) {
        std::printf("FAIL guest_frames_count = %zu\n", kofxi::guest_frames_count());
        ++failures;
    }
    auto inside = [](void (*f)(dream::sh4::Ctx&, dream::Memory&)) {
        return reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(f) + 4);
    };
    void* frames[] = {inside(&dream::sh4::f_coin), reinterpret_cast<void*>(&std::puts),
                      inside(&dream::sh4::f_game), inside(&dream::sh4::f_start), nullptr};
    std::string out;
    const unsigned shown = kofxi::write_guest_frames(
        [](const char* t, std::size_t len, void* c) { static_cast<std::string*>(c)->append(t, len); }, &out, frames,
        5);
    std::printf("%s", out.c_str());
    if (kofxi::guest_from_host(inside(&dream::sh4::f_coin)) != 0x8C0F4B24u) {
        std::puts("FAIL guest_from_host f_coin");
        ++failures;
    }
    if (shown < 2 || out.find("sxCoinInit") == std::string::npos) {
        std::puts("FAIL write_guest_frames");
        ++failures;
    }
    std::printf(failures ? "nombres: %d fallas\n" : "nombres: ok\n", failures);
    return failures ? 1 : 0;
}
