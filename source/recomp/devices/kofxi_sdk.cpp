// 0.9.25 (S0): datos y rutinas de la placa en nativo. Ver kofxi_sdk.h.
#include "kofxi_sdk.h"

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

}  // namespace kofxi::sdk
