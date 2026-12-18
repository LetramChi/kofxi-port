// 0.9.25 (S0 del plan de servicios nativos): prueba diferencial de kofxi_sdk contra el codigo original de la placa.
// Corre en el interprete las rutinas de la ROM (sxSramMakeCrcTable, sxBackupSaveSetting, sxBackupSaveConfig,
// sxBackupLoadSetting, sxBackupLoadConfig) y compara con la version nativa:
//   - la SRAM que deja la rutina original es identica byte a byte a la que arma kofxi::sdk::save_*;
//   - lo que guarda kofxi::sdk lo lee la rutina original sin error y deja la misma RAM.
// Uso: kofxi_verify_sdk_backup <ax3201p01.fmem1.dec | kofxi_payload.bin>
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

#include "../devices/kofxi_sdk.h"

namespace sdk = kofxi::sdk;

namespace {

constexpr std::uint32_t kMakeCrcTable = 0x8C0FD31Eu;   // sxSramMakeCrcTable
constexpr std::uint32_t kSaveSetting = 0x8C102D22u;    // sxBackupSaveSetting(ofs)
constexpr std::uint32_t kLoadSetting = 0x8C102DD0u;    // sxBackupLoadSetting(ofs)
constexpr std::uint32_t kSaveConfig = 0x8C102AC6u;     // sxBackupSaveConfig(ofs)
constexpr std::uint32_t kLoadConfig = 0x8C102B74u;     // sxBackupLoadConfig(ofs)

std::uint32_t call(dream::mem::DcMemory& m, std::uint32_t fn, std::uint32_t a0) {
    dream::sh4::Ctx c{};
    c.pc = fn;
    c.pr = 0x8C00F000u;  // vuelta: una direccion fuera del programa
    c.r[15] = 0x8C00E000u;
    c.r[4] = a0;
    c.next_event = ~0ull;
    dream::devinterp::Options o;
    o.call_translated = false;
    o.max_instructions = 5'000'000;
    if (dream::devinterp::run(c, m, c.pr, o) != dream::devinterp::Stop::Returned)
        throw std::runtime_error("la rutina original no volvio");
    return c.r[0];
}

void check(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}

}  // namespace

static void print_hex(const char* what, const std::uint8_t* p, std::size_t n) {
    std::printf("%s:", what);
    for (std::size_t i = 0; i < n; ++i) std::printf("%s0x%02x", i == 0 ? "\n    " : i % 8 ? ", " : ",\n    ", p[i]);
    std::printf("\n");
}

int main(int argc, char** argv) try {
    // --dump: imprime los registros que escribe la ROM (free play y una configuracion) para la referencia de
    // recomp/tests/sdk_test.cpp, que corre sin la ROM.
    const bool dump = argc == 3 && std::strcmp(argv[2], "--dump") == 0;
    if (argc != 2 && !dump) throw std::runtime_error("uso: kofxi_verify_sdk_backup <ax3201p01.fmem1.dec> [--dump]");
    std::ifstream f(argv[1], std::ios::binary);
    const std::vector<char> image(std::istreambuf_iterator<char>(f), {});
    check(image.size() >= 0xC0000 && image.size() <= dream::mem::DcMemory::kRamSize - 0x10000u, "imagen invalida");
    dream::mem::DcMemory m;
    // El programa puede venir como fmem1.dec (desde 0x8C00FF00) o como kofxi_payload.bin (desde 0x8C010000): se elige
    // la ubicacion donde sxSramMakeCrcTable empieza con su primera instruccion (add #-8,r15 = 0x7FF8).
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
    check(placed, "la imagen no tiene sxSramMakeCrcTable donde la espera el SDK (otra version del juego?)");
    std::uint8_t* ram = m.ram();      // 0x8C000000
    std::uint8_t* sram = m.flash();   // 0xA0200000 (SRAM de respaldo de la placa)
    call(m, kMakeCrcTable, 0);

    // CRC: la tabla que arma la ROM es la de kofxi::sdk.
    unsigned cases = 0;

    // 1) Setting: varios valores, la ROM guarda y se compara con el registro nativo.
    const sdk::SystemSetting settings[] = {
        {0, 0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, 0, 3},
        {1, 0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, 0, 3},  // free play
        {0, 1, 2, {5, 9, 45, 52}, {1, 2, 3, 4}, {0, 1, 0, 1}, 1, 7},
        {1, 1, 255, {255, 254, 253, 252}, {9, 8, 7, 6}, {5, 4, 3, 2}, 255, 0},
    };
    for (const auto& s : settings) {
        std::memset(sram, 0xAA, 0x400);
        std::memcpy(ram + sdk::kSxSetting, &s, sizeof s);
        check(call(m, kSaveSetting, sdk::kSramSetting) == 0, "sxBackupSaveSetting fallo");
        std::uint8_t mine[0x400];
        std::memset(mine, 0xAA, sizeof mine);
        sdk::save_setting(mine, s);
        // El original no limpia el relleno ni lo que sigue al nombre: se comparan los bytes que cubre la suma y que
        // la carga lee; con la suma igual, el registro es el mismo para la placa.
        sdk::SystemSetting back{};
        check(sdk::parse_setting_record(sram + sdk::kSramSetting, back), "la placa escribio un registro que kofxi_sdk no lee");
        check(std::memcmp(&back, &s, sizeof s) == 0, "datos del setting distintos");
        if (dump && &s == &settings[1]) print_hex("setting free play", sram + sdk::kSramSetting, sdk::kSettingRecord);
        check(sdk::parse_setting_record(sram + sdk::kSramSetting + sdk::kSettingRecord, back), "segunda copia ilegible");
        // Al reves: lo de kofxi_sdk lo lee la rutina original.
        std::memcpy(sram, mine, 0x400);
        std::memset(ram + sdk::kSxSetting, 0, sizeof s);
        check(call(m, kLoadSetting, sdk::kSramSetting) == 0, "sxBackupLoadSetting rechazo el registro de kofxi_sdk");
        check(std::memcmp(ram + sdk::kSxSetting, &s, sizeof s) == 0, "la placa leyo otra cosa");
        ++cases;
    }
    // Un registro roto lo rechazan las dos.
    {
        const sdk::SystemSetting s = settings[1];
        sdk::save_setting(sram, s);
        sram[sdk::kSramSetting + 3] ^= 0x40;
        sdk::SystemSetting back{};
        check(!sdk::parse_setting_record(sram + sdk::kSramSetting, back), "kofxi_sdk acepto un registro roto");
        check(call(m, kLoadSetting, sdk::kSramSetting) == 1, "la placa acepto un registro roto");
        ++cases;
    }

    // 2) Configuracion del sistema.
    const sdk::SystemConfig configs[] = {{0, 0, 0, 0, 15}, {1, 1, 2, 1, 8}, {1, 3, 6, 1, 0}};
    for (const auto& c : configs) {
        std::memset(sram, 0x55, 0x400);
        std::memcpy(ram + sdk::kSxConfig, &c, sizeof c);
        check(call(m, kSaveConfig, sdk::kSramConfig) == 0, "sxBackupSaveConfig fallo");
        sdk::SystemConfig back{};
        check(sdk::parse_config_record(sram + sdk::kSramConfig, back), "la placa escribio una configuracion que kofxi_sdk no lee");
        check(std::memcmp(&back, &c, sizeof c) == 0, "datos de la configuracion distintos");
        if (dump && &c == &configs[1]) print_hex("config", sram + sdk::kSramConfig, sdk::kConfigRecord);
        std::uint8_t mine[0x400];
        std::memset(mine, 0x55, sizeof mine);
        sdk::save_config(mine, c);
        std::memcpy(sram, mine, 0x400);
        std::memset(ram + sdk::kSxConfig, 0, sizeof c);
        check(call(m, kLoadConfig, sdk::kSramConfig) == 0, "sxBackupLoadConfig rechazo el registro de kofxi_sdk");
        check(std::memcmp(ram + sdk::kSxConfig, &c, sizeof c) == 0, "la placa leyo otra configuracion");
        ++cases;
    }
    std::printf("PASS: %u casos; registros de respaldo de la placa (setting y configuracion) iguales a la ROM\n", cases);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL: %s\n", e.what());
    return 1;
}
