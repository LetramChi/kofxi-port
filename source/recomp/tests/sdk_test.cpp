// 0.9.25 (S0/S1): kofxi::sdk sin la ROM. La referencia son los registros que escribe el codigo original de la placa
// (sxBackupSaveSetting / sxBackupSaveConfig), sacados con `kofxi_verify_sdk_backup <imagen> --dump`; ese verificador
// (con la ROM) compara ademas ida y vuelta con las rutinas originales.
#include "kofxi_sdk.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace sdk = kofxi::sdk;

static int fails = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++fails;                                                     \
        }                                                                \
    } while (0)

// Free play: type 1, chute_type 0, unk_10 3 (escrito por la ROM).
static const std::uint8_t kRomSettingFreePlay[sdk::kSettingRecord] = {
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0xcf, 0xb5, 0x2a, 0xcc,
    0x53, 0x58, 0x41, 0x5f, 0x43, 0x52, 0x45, 0x44,
    0x49, 0x54, 0x5f, 0x43, 0x4f, 0x4e, 0x46, 0x00};
// Configuracion {advertise 1, area 1, language 2, audio 1, volume 8} (escrita por la ROM).
static const std::uint8_t kRomConfig[sdk::kConfigRecord] = {
    0x01, 0x01, 0x02, 0x01, 0x08, 0x00, 0x00, 0x00,
    0x22, 0x07, 0x92, 0x43, 0x53, 0x58, 0x41, 0x5f,
    0x53, 0x59, 0x53, 0x54, 0x45, 0x4d, 0x5f, 0x53,
    0x45, 0x54, 0x54, 0x49, 0x4e, 0x47, 0x00, 0x00};

int main() {
    // CRC-32 estandar: "123456789" -> 0xCBF43926.
    CHECK(sdk::sram_crc(reinterpret_cast<const std::uint8_t*>("123456789"), 9) == 0xCBF43926u);

    const sdk::SystemSetting fp{1, 0, 0, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, 0, 3};
    const sdk::SystemConfig cfg{1, 1, 2, 1, 8};

    // Registros nativos iguales a los de la ROM.
    std::uint8_t rec[sdk::kSettingRecord];
    sdk::setting_record(fp, rec);
    CHECK(std::memcmp(rec, kRomSettingFreePlay, sizeof rec) == 0);
    std::uint8_t crec[sdk::kConfigRecord];
    sdk::config_record(cfg, crec);
    CHECK(std::memcmp(crec, kRomConfig, sizeof crec) == 0);

    // Los registros de la ROM se leen.
    sdk::SystemSetting s{};
    CHECK(sdk::parse_setting_record(kRomSettingFreePlay, s) && std::memcmp(&s, &fp, sizeof s) == 0);
    sdk::SystemConfig c{};
    CHECK(sdk::parse_config_record(kRomConfig, c) && std::memcmp(&c, &cfg, sizeof c) == 0);

    // Un bit cambiado (datos, suma o nombre) se rechaza.
    for (std::size_t i : {std::size_t{0}, std::size_t{21}, std::size_t{26}}) {
        std::uint8_t bad[sdk::kSettingRecord];
        std::memcpy(bad, kRomSettingFreePlay, sizeof bad);
        bad[i] ^= 0x10;
        CHECK(!sdk::parse_setting_record(bad, s));
    }

    // SRAM: dos copias. La configuracion se recupera de la segunda; el setting no, porque la placa la busca 88 bytes
    // despues aunque la escribe a 40 (error del SDK original que kofxi_sdk respeta, igual que la ROM).
    static std::uint8_t sram[0x400];
    std::memset(sram, 0xAA, sizeof sram);
    sdk::save_setting(sram, fp);
    sdk::save_config(sram, cfg);
    CHECK(std::memcmp(sram + sdk::kSramSetting, kRomSettingFreePlay, sdk::kSettingRecord) == 0);
    CHECK(sdk::load_setting(sram, s) && s.type == 1);
    CHECK(sdk::load_config(sram, c) && c.audio == 1 && c.volume == 8);
    sram[sdk::kSramSetting + 1] ^= 1;
    sram[sdk::kSramConfig + 1] ^= 1;
    s = {};
    c = {};
    CHECK(!sdk::load_setting(sram, s));
    CHECK(sdk::load_config(sram, c) && c.language == 2);
    std::memcpy(sram + sdk::kSramSetting + 88, kRomSettingFreePlay, sdk::kSettingRecord);
    CHECK(sdk::load_setting(sram, s) && s.type == 1);
    std::memset(sram, 0, sizeof sram);
    CHECK(!sdk::load_setting(sram, s));
    CHECK(!sdk::load_config(sram, c));

    // RAM del juego: write_setting tambien deja el tipo en SX_CREDIT (lo que mira la pantalla de titulo).
    static std::uint8_t ram[0x400000];
    sdk::write_setting(ram, fp);
    sdk::write_config(ram, cfg);
    CHECK(ram[sdk::kSxCredit] == 1);
    CHECK(sdk::read_setting(ram).type == 1 && sdk::read_config(ram).audio == 1);

    // S3: creditos (la ROM confirma este comportamiento en kofxi_verify_sdk_credit).
    std::memset(ram + sdk::kSxCredit, 0, 0xA8);
    ram[sdk::kSxCredit + 7] = 2;  // rate: 2 monedas por credito
    CHECK(sdk::give_credits(ram, 1, 2));
    sdk::Credit cr = sdk::read_credit(ram);
    CHECK(cr.credit == 2 && cr.total == 4 && cr.ready == 1 && ram[sdk::kSxCreditSaveCredit] == 2);
    CHECK(sdk::credits_of(cr, 0) == 2 && sdk::credits_of(cr, 1) == 2);
    std::memset(ram + sdk::kSxCredit, 0, 0xA8);
    ram[sdk::kSxCredit + 6] = 1;          // modo 1: creditos por ranura
    ram[sdk::kSxCredit + 0x10] = 3;       // ranura 0: tarifa 3 (3 monedas por credito)
    ram[sdk::kSxCredit + 0x18] = 1;       // ranura 1: tarifa 1 (2 monedas por credito)
    CHECK(sdk::give_credits(ram, 1, 2));
    cr = sdk::read_credit(ram);
    CHECK(cr.chute[0].fraction == 1 && cr.chute[0].coins == 3 && cr.chute[0].ready == 1);
    CHECK(cr.chute[1].fraction == 1 && cr.chute[1].coins == 2 && cr.chute[1].ready == 1);
    CHECK(sdk::credits_of(cr, 0) == 1 && sdk::credits_of(cr, 1) == 1 && cr.chute[2].fraction == 0);
    ram[sdk::kSxCredit] = 1;  // free play
    CHECK(!sdk::give_credits(ram, 1, 2));
    // Contabilidad: monedas en +16, partidas en gameCount (+40).
    std::memset(ram + sdk::kSxBook, 0, 72);
    ram[sdk::kSxBook + 16] = 7;
    ram[sdk::kSxBook + 40] = 3;
    ram[sdk::kSxBook + 44] = 1;
    const sdk::Book bk = sdk::read_book(ram);
    CHECK(bk.coin_total == 7 && bk.game_count[0] == 3 && bk.game_count[1] == 1);

    if (fails) return EXIT_FAILURE;
    std::printf("sdk-test: PASS (registros iguales a la ROM, copia de respaldo, RAM, creditos)\n");
    return 0;
}
