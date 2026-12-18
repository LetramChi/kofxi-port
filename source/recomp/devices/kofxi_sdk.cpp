// 0.9.25 (S0): datos y rutinas de la placa en nativo. Ver kofxi_sdk.h.
#include "kofxi_sdk.h"

#include <algorithm>

#include <cstring>

namespace kofxi::sdk {
namespace {

constexpr char kNameSetting[] = "SXA_CREDIT_CONF";     // sxBackupNameSetting, en un campo de 16
constexpr char kNameConfig[] = "SXA_SYSTEM_SETTING";   // sxBackupNameConfig, en un campo de 20
// SX_BACKUP_SETTING: datos (17) + relleno (3) + suma (4, en +20) + nombre (16, en +24) = 40.
constexpr std::size_t kSettingSum = 20, kSettingName = 24, kSettingNameSize = 16;
// SX_BACKUP_CONFIG: datos (5) + relleno (3) + suma (4, en +8) + nombre (20, en +12) = 32.
constexpr std::size_t kConfigSum = 8, kConfigName = 12, kConfigNameSize = 20;

void put32(std::uint8_t* p, std::uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = static_cast<std::uint8_t>(v >> (8 * i));  // SH-4 en little endian
}
std::uint32_t get32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) | static_cast<std::uint32_t>(p[1]) << 8 |
           static_cast<std::uint32_t>(p[2]) << 16 | static_cast<std::uint32_t>(p[3]) << 24;
}

void build(const void* data, std::size_t data_size, const char* name, std::size_t name_at, std::size_t name_size,
           std::size_t sum_at, std::uint8_t* out, std::size_t size) {
    std::memset(out, 0, size);
    std::memcpy(out, data, data_size);
    std::memcpy(out + name_at, name, std::strlen(name) + 1);
    (void)name_size;
    put32(out + sum_at, 0);
    put32(out + sum_at, sram_crc(out, size));
}

bool parse(const std::uint8_t* in, std::size_t size, std::size_t sum_at, const char* name, std::size_t name_at,
           std::size_t name_size, void* data, std::size_t data_size) {
    std::uint8_t tmp[64];
    std::memcpy(tmp, in, size);
    const std::uint32_t sum = get32(tmp + sum_at);
    put32(tmp + sum_at, 0);
    if (sram_crc(tmp, size) != sum) return false;
    // strcmp del nombre guardado (el campo tiene que terminar en 0 dentro de su tamano para compararlo bien).
    if (std::strncmp(reinterpret_cast<const char*>(tmp + name_at), name, name_size) != 0) return false;
    std::memcpy(data, tmp, data_size);
    return true;
}

}  // namespace

std::uint32_t sram_crc(const std::uint8_t* data, std::size_t size) {
    static std::uint32_t table[256];
    static bool ready = false;
    if (!ready) {  // sxSramMakeCrcTable
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int j = 0; j < 8; ++j) c = (c & 1) ? (c >> 1) ^ 0xEDB88320u : c >> 1;
            table[i] = c;
        }
        ready = true;
    }
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) c = table[(data[i] ^ c) & 0xFF] ^ (c >> 8);
    return ~c;
}

void setting_record(const SystemSetting& s, std::uint8_t out[kSettingRecord]) {
    build(&s, sizeof s, kNameSetting, kSettingName, kSettingNameSize, kSettingSum, out, kSettingRecord);
}
void config_record(const SystemConfig& c, std::uint8_t out[kConfigRecord]) {
    build(&c, sizeof c, kNameConfig, kConfigName, kConfigNameSize, kConfigSum, out, kConfigRecord);
}
bool parse_setting_record(const std::uint8_t in[kSettingRecord], SystemSetting& out) {
    return parse(in, kSettingRecord, kSettingSum, kNameSetting, kSettingName, kSettingNameSize, &out, sizeof out);
}
bool parse_config_record(const std::uint8_t in[kConfigRecord], SystemConfig& out) {
    return parse(in, kConfigRecord, kConfigSum, kNameConfig, kConfigName, kConfigNameSize, &out, sizeof out);
}

SystemSetting read_setting(const std::uint8_t* ram) {
    SystemSetting s;
    std::memcpy(&s, ram + kSxSetting, sizeof s);
    return s;
}
void write_setting(std::uint8_t* ram, const SystemSetting& s) {
    std::memcpy(ram + kSxSetting, &s, sizeof s);
    ram[kSxCredit] = s.type;  // sxCreditSetType: el tipo vive en los dos (SX_CREDIT.type y el setting)
}
SystemConfig read_config(const std::uint8_t* ram) {
    SystemConfig c;
    std::memcpy(&c, ram + kSxConfig, sizeof c);
    return c;
}
void write_config(std::uint8_t* ram, const SystemConfig& c) { std::memcpy(ram + kSxConfig, &c, sizeof c); }

void save_setting(std::uint8_t* sram, const SystemSetting& s) {
    std::uint8_t r[kSettingRecord];
    setting_record(s, r);
    std::memcpy(sram + kSramSetting, r, sizeof r);
    std::memcpy(sram + kSramSetting + kSettingRecord, r, sizeof r);
}
void save_config(std::uint8_t* sram, const SystemConfig& c) {
    std::uint8_t r[kConfigRecord];
    config_record(c, r);
    std::memcpy(sram + kSramConfig, r, sizeof r);
    std::memcpy(sram + kSramConfig + kConfigRecord, r, sizeof r);
}
bool load_setting(const std::uint8_t* sram, SystemSetting& out) {
    // sxBackupRestoreSetting busca la segunda copia 88 bytes despues (aunque se escribe a 40): se respeta.
    return parse_setting_record(sram + kSramSetting, out) || parse_setting_record(sram + kSramSetting + 88, out);
}
bool load_config(const std::uint8_t* sram, SystemConfig& out) {
    return parse_config_record(sram + kSramConfig, out) || parse_config_record(sram + kSramConfig + kConfigRecord, out);
}

// ---- S3: creditos y contabilidad ----
namespace {
// sxCreditRate de sx_Credit: {monedas por credito, creditos, monedas para continuar}, 53 lineas.
const std::uint8_t kRate[53][3] = {
    {1, 1, 1}, {2, 1, 1}, {2, 1, 2}, {3, 1, 1}, {3, 1, 2}, {3, 1, 3},
    {4, 1, 1}, {4, 1, 2}, {4, 1, 3}, {4, 1, 4}, {5, 1, 1}, {5, 1, 2},
    {5, 1, 3}, {5, 1, 4}, {5, 1, 5}, {6, 1, 1}, {6, 1, 2}, {6, 1, 3},
    {6, 1, 4}, {6, 1, 5}, {6, 1, 6}, {7, 1, 1}, {7, 1, 2}, {7, 1, 3},
    {7, 1, 4}, {7, 1, 5}, {7, 1, 6}, {7, 1, 7}, {8, 1, 1}, {8, 1, 2},
    {8, 1, 3}, {8, 1, 4}, {8, 1, 5}, {8, 1, 6}, {8, 1, 7}, {8, 1, 8},
    {9, 1, 1}, {9, 1, 2}, {9, 1, 3}, {9, 1, 4}, {9, 1, 5}, {9, 1, 6},
    {9, 1, 7}, {9, 1, 8}, {9, 1, 9}, {1, 2, 1}, {1, 3, 1}, {1, 4, 1},
    {1, 5, 1}, {1, 6, 1}, {1, 7, 1}, {1, 8, 1}, {1, 9, 1},
};
std::uint16_t rd16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | p[1] << 8); }
std::uint32_t rd32le(const std::uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<std::uint32_t>(p[3]) << 24; }
void wr16(std::uint8_t* p, unsigned v) {
    p[0] = static_cast<std::uint8_t>(v);
    p[1] = static_cast<std::uint8_t>(v >> 8);
}
}  // namespace

const std::uint8_t* credit_rate(unsigned setting) { return kRate[setting < 53 ? setting : 0]; }

Credit read_credit(const std::uint8_t* ram) {
    const std::uint8_t* p = ram + kSxCredit;
    Credit c;
    c.type = p[0];
    for (int i = 0; i < 4; ++i) c.flag[i] = p[1 + i];
    c.mode = p[6];
    c.rate = p[7];
    c.bonus = p[8];
    c.total = rd16(p + 0xA);
    c.credit = rd16(p + 0xC);
    c.ready = p[0xE];
    c.event = p[0xF];
    for (int i = 0; i < 4; ++i) {
        const std::uint8_t* q = p + 0x10 + 8 * i;
        c.chute[i] = {q[0], rd16(q + 2), rd16(q + 4), q[6]};
    }
    return c;
}

Book read_book(const std::uint8_t* ram) {
    const std::uint8_t* p = ram + kSxBook;
    Book b;
    for (int i = 0; i < 4; ++i) b.coins[i] = rd32le(p + 4 * i);
    b.coin_total = rd32le(p + 16);
    b.coin_credit = rd32le(p + 20);
    b.service_credit = rd32le(p + 24);
    b.total_credit = rd32le(p + 28);
    b.coin_games = rd32le(p + 32);
    b.service_games = rd32le(p + 36);
    for (int i = 0; i < 4; ++i) {
        b.game_count[i] = rd32le(p + 40 + 4 * i);
        b.game_credit[i] = rd32le(p + 56 + 4 * i);
    }
    return b;
}

unsigned credits_of(const Credit& c, unsigned chute) {
    if (c.type == 1) return 99;
    if (c.mode == 1) return chute < 4 ? c.chute[chute].fraction : 0;
    return c.credit;
}

bool give_credits(std::uint8_t* ram, unsigned each, unsigned players) {
    const Credit c = read_credit(ram);
    if (c.type == 1) return false;
    std::uint8_t* p = ram + kSxCredit;
    if (c.mode == 1) {
        // Cada ranura con sus creditos: fraction = creditos, coins = creditos * monedas por credito (de su tarifa;
        // la de continuar si la ranura usa esa), como los deja sxCreditUpdate.
        for (unsigned i = 0; i < players && i < 4; ++i) {
            const std::uint8_t* r = credit_rate(c.chute[i].setting);
            const unsigned per = c.flag[i] ? r[2] : r[0];
            std::uint8_t* q = p + 0x10 + 8 * i;
            wr16(q + 2, each);
            wr16(q + 4, each * per);
            q[6] = each ? 1 : 0;
            ram[kSxCreditSaveFraction + i] = static_cast<std::uint8_t>(each);
        }
        return true;
    }
    // Creditos comunes: total en unidades de moneda (rate por credito), credit = total / rate, y la bandera de
    // listo que mira sxCreditIsReady (sin ella el juego muestra los creditos pero START no responde).
    const unsigned n = std::min(99u, each * players);
    const unsigned rate = c.rate ? c.rate : 1u;
    wr16(p + 0xA, n * rate);
    wr16(p + 0xC, n);
    p[0xE] = n ? 1 : 0;
    ram[kSxCreditSaveCredit] = static_cast<std::uint8_t>(n);
    return true;
}

}  // namespace kofxi::sdk
