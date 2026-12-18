// 0.9.25 (S3 del plan de servicios nativos): kofxi::sdk (creditos) contra el codigo original de la placa.
// Corre en el interprete las rutinas de sx_Credit de la ROM y comprueba:
//   - con monedas metidas por la ROM (sxCreditCoinIn + sxCreditNotify), read_credit / credits_of dan los mismos
//     creditos que sxCreditGetInfo y que acepta sxCreditHas;
//   - con los creditos de arranque de give_credits, la ROM los ve listos (sxCreditIsReady), deja gastar uno por
//     jugador (sxCreditUse) y ninguno mas;
//   - en free play give_credits no toca nada y la ROM deja jugar igual (sxCreditIsReady / sxCreditHas).
// Para los dos modos (creditos comunes y por ranura) y varias tarifas.
// Uso: kofxi_verify_sdk_credit <ax3201p01.fmem1.dec | kofxi_payload.bin>
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "../devices/kofxi_sdk.h"

namespace sdk = kofxi::sdk;

namespace {

constexpr std::uint32_t kMakeCrcTable = 0x8C0FD31Eu;  // sxSramMakeCrcTable
constexpr std::uint32_t kGetInfo = 0x8C0F6D14u;       // sxCreditGetInfo(chute, info*)
constexpr std::uint32_t kNotify = 0x8C0F6E3Cu;        // sxCreditNotify(chute, kind)
constexpr std::uint32_t kCoinIn = 0x8C0F77D4u;        // sxCreditCoinIn(chute)
constexpr std::uint32_t kUse = 0x8C0F78D4u;           // sxCreditUse(chute, count, game)
constexpr std::uint32_t kIsReady = 0x8C0F7C2Cu;       // sxCreditIsReady(chute)
constexpr std::uint32_t kHas = 0x8C0F7CE4u;           // sxCreditHas(chute, count)
constexpr std::uint32_t kSetType = 0x8C0F7D5Eu;       // sxCreditSetType(type)
constexpr std::uint32_t kSetMode = 0x8C0F7D84u;       // sxCreditSetMode(mode)
constexpr std::uint32_t kApply = 0x8C0F7EE4u;         // sxCreditApply(chute, setting)
constexpr std::uint32_t kClear = 0x8C0F811Eu;         // sxCreditClear()
constexpr std::uint32_t kInfoAt = 0x8C00D000u;        // SX_CREDIT_INFO de prueba

dream::mem::DcMemory* M = nullptr;

std::uint32_t call(std::uint32_t fn, std::uint32_t a0 = 0, std::uint32_t a1 = 0, std::uint32_t a2 = 0) {
    dream::sh4::Ctx c{};
    c.pc = fn;
    c.pr = 0x8C00F000u;
    c.r[15] = 0x8C00E000u;
    c.r[4] = a0;
    c.r[5] = a1;
    c.r[6] = a2;
    c.next_event = ~0ull;
    dream::devinterp::Options o;
    o.call_translated = false;
    o.max_instructions = 5'000'000;
    if (dream::devinterp::run(c, *M, c.pr, o) != dream::devinterp::Stop::Returned)
        throw std::runtime_error("la rutina original no volvio");
    return c.r[0];
}

unsigned failures = 0, checks = 0;
void expect(bool ok, const std::string& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}

void reset_board(std::uint8_t* ram, unsigned type, unsigned mode, unsigned setting) {
    std::memset(ram + sdk::kSxCredit, 0, 0x38C5E0u - sdk::kSxCredit);  // SX_CREDIT, SX_BOOKKEEP, ajustes y respaldo
    call(kSetType, type);
    call(kSetMode, mode);
    call(kApply, 0, setting);
    if (mode == 0) call(kApply, 1, setting);
}

}  // namespace

int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("uso: kofxi_verify_sdk_credit <ax3201p01.fmem1.dec>");
    std::ifstream f(argv[1], std::ios::binary);
    const std::vector<char> image(std::istreambuf_iterator<char>(f), {});
    if (image.size() < 0xC0000 || image.size() > dream::mem::DcMemory::kRamSize - 0x10000u)
        throw std::runtime_error("imagen invalida");
    static dream::mem::DcMemory m;
    M = &m;
    bool placed = false;
    for (const std::uint32_t at : {0xFF00u, 0x10000u}) {
        const std::size_t probe = kMakeCrcTable - 0x8C000000u - at;
        if (probe + 1 < image.size() && static_cast<std::uint8_t>(image[probe]) == 0xF8 &&
            static_cast<std::uint8_t>(image[probe + 1]) == 0x7F) {
            std::memcpy(m.ram() + at, image.data(), image.size());
            placed = true;
            break;
        }
    }
    if (!placed) throw std::runtime_error("la imagen no tiene sx_Credit donde la espera el SDK");
    std::uint8_t* ram = m.ram();
    call(kMakeCrcTable);

    // Tarifas: 1 moneda 1 credito, 2 monedas 1 credito, 3 monedas 1 credito, 1 moneda 2 creditos.
    for (const unsigned mode : {0u, 1u})
        for (const unsigned setting : {0u, 1u, 3u, 45u}) {
            const std::string tag = "modo " + std::to_string(mode) + " tarifa " + std::to_string(setting);
            // 1) Monedas por la ROM, lectura nativa.
            reset_board(ram, 0, mode, setting);
            for (int k = 1; k <= 7; ++k) {
                call(kCoinIn, 0);
                call(kNotify, 0, 0);
                const sdk::Credit c = sdk::read_credit(ram);
                call(kGetInfo, 0, kInfoAt);
                const unsigned mine = sdk::credits_of(c, 0);
                expect(mine == ram[kInfoAt - 0x8C000000u],
                       tag + ", moneda " + std::to_string(k) + ": creditos " + std::to_string(mine) + " / ROM " +
                           std::to_string(ram[kInfoAt - 0x8C000000u]));
                expect(call(kHas, 0, mine) == 1 && (mine >= 99 || call(kHas, 0, mine + 1) == 0),
                       tag + ", moneda " + std::to_string(k) + ": sxCreditHas no esta de acuerdo");
            }
            // 2) Creditos de arranque: uno por jugador, listos, se gastan dos y no hay tercero.
            reset_board(ram, 0, mode, setting);
            call(kClear);
            expect(sdk::give_credits(ram, 1, 2), tag + ": give_credits");
            const sdk::Credit g = sdk::read_credit(ram);
            expect(sdk::credits_of(g, 0) == (mode == 1 ? 1u : 2u) && sdk::credits_of(g, 1) == (mode == 1 ? 1u : 2u),
                   tag + ": credits_of tras give_credits");
            expect(call(kIsReady, 0) == 1 && call(kIsReady, 1) == 1, tag + ": la ROM no ve los creditos listos");
            expect(call(kUse, 0, 1, 0) == 1, tag + ": START de P1 no gasta su credito");
            expect(call(kIsReady, 1) == 1, tag + ": a P2 no le queda credito");
            expect(call(kUse, 1, 1, 0) == 1, tag + ": START de P2 no gasta su credito");
            expect(call(kIsReady, 0) == 0 && call(kIsReady, 1) == 0, tag + ": quedan creditos de mas");
            expect(call(kUse, 0, 1, 0) == 0, tag + ": la ROM deja gastar un tercer credito");
            const sdk::Credit e = sdk::read_credit(ram);
            expect(sdk::credits_of(e, 0) == 0 && sdk::credits_of(e, 1) == 0, tag + ": credits_of al final");
        }
    // 3) Free play: give_credits no hace nada y la ROM deja jugar.
    reset_board(ram, 1, 0, 0);
    expect(!sdk::give_credits(ram, 1, 2), "free play: give_credits deberia devolver false");
    // (sxCreditUse mira el total antes que el tipo y en free play devuelve 0 sin monedas: el juego pregunta con
    // sxCreditIsReady / sxCreditHas, que si dicen que se puede.)
    expect(call(kIsReady, 0) == 1 && call(kIsReady, 1) == 1 && call(kHas, 0, 1) == 1, "free play: la ROM no deja jugar");

    // 4) Red con la placa en Free Play: kofxi_net la pasa a monedas (write_setting con type 0) y da los creditos.
    reset_board(ram, 1, 0, 0);
    sdk::SystemSetting set = sdk::read_setting(ram);
    set.type = 0;
    sdk::write_setting(ram, set);
    expect(sdk::give_credits(ram, 1, 2), "red sobre Free Play: give_credits");
    expect(call(kIsReady, 0) == 1 && call(kUse, 0, 1, 0) == 1 && call(kUse, 1, 1, 0) == 1 && call(kUse, 0, 1, 0) == 0,
           "red sobre Free Play: no quedan exactamente dos creditos con monedas");

    if (failures) {
        std::fprintf(stderr, "FALLA: %u de %u comprobaciones\n", failures, checks);
        return 1;
    }
    std::printf("PASS: %u comprobaciones (2 modos x 4 tarifas + free play)\n", checks);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "error: %s\n", e.what());
    return 2;
}
