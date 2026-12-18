// 0.9.25 (plan de servicios nativos, S0): datos y rutinas de la biblioteca de la placa Atomiswave (sx_) que el port
// usa en nativo, con las direcciones y formatos del SDK (aw-sdk: src/lib/sx/sx_Credit.c, sx_SystemSetting.c,
// sx_SystemBackup.c, sx_Sram.c). Las verifica contra el codigo original kofxi_verify_sdk_backup
// (recomp/tools/verify_sdk_backup.cpp), que corre las rutinas de la ROM en el interprete y compara.
//
// Solo lee y escribe memoria (la RAM del juego y la SRAM de respaldo de la placa); no corre codigo del juego. Fuera de
// KOFXI_SIM_ID: quien lo llama decide cuando (sin red, fuera de las repeticiones).
#pragma once

#include <cstddef>
#include <cstdint>

namespace kofxi::sdk {

// --- RAM del juego (desplazamientos desde 0x8C000000) ---
constexpr std::uint32_t kSxCredit = 0x38C538u;   // SX_CREDIT (sx_Credit): type en +0
constexpr std::uint32_t kSxSetting = 0x38C5B0u;  // SX_SYSTEM_SETTING, 17 bytes (sxSystemSettingGet)
constexpr std::uint32_t kSxConfig = 0x38C6D4u;   // SX_SYSTEM_CONFIG, 5 bytes (sxConfigGetPtr)

// --- SRAM de respaldo de la placa (0xA0200000; en el port, Memory::flash()) ---
constexpr std::uint32_t kSramSetting = 0x120u;  // "SXA_CREDIT_CONF", 40 bytes, dos copias seguidas
constexpr std::uint32_t kSramConfig = 0x240u;   // "SXA_SYSTEM_SETTING", 32 bytes, dos copias seguidas
constexpr std::size_t kSettingRecord = 40, kConfigRecord = 32;

// SX_SYSTEM_SETTING: la configuracion de monedas del operador. type 1 = free play.
struct SystemSetting {
    std::uint8_t type, mode, unk_02, chute[4], rate[4], bonus[4], chute_type, unk_10;
};
static_assert(sizeof(SystemSetting) == 17);
// SX_SYSTEM_CONFIG: SYSTEM SETTINGS del menu de servicio.
struct SystemConfig {
    std::uint8_t advertise;  // 0 sonido en la demo, 1 sin sonido
    std::uint8_t area;       // 0 Japon, 1 Norteamerica, 2 Europa, 3 otra
    std::uint8_t language;   // 0 a 6
    std::uint8_t audio;      // 0 mono, 1 estereo
    std::uint8_t volume;     // 0 a 15
};
static_assert(sizeof(SystemConfig) == 5);

// sxSramCrc: CRC-32 (polinomio 0xEDB88320, inicio y final invertidos).
std::uint32_t sram_crc(const std::uint8_t* data, std::size_t size);

// El registro de respaldo tal como lo arma sxBackupSaveSetting / sxBackupSaveConfig (nombre, datos, suma).
void setting_record(const SystemSetting& s, std::uint8_t out[kSettingRecord]);
void config_record(const SystemConfig& c, std::uint8_t out[kConfigRecord]);
// Lee un registro como sxBackupLoadSetting / sxBackupLoadConfig: false si la suma o el nombre no coinciden.
bool parse_setting_record(const std::uint8_t in[kSettingRecord], SystemSetting& out);
bool parse_config_record(const std::uint8_t in[kConfigRecord], SystemConfig& out);

// RAM del juego (ram apunta a 0x8C000000).
SystemSetting read_setting(const std::uint8_t* ram);
void write_setting(std::uint8_t* ram, const SystemSetting& s);
SystemConfig read_config(const std::uint8_t* ram);
void write_config(std::uint8_t* ram, const SystemConfig& c);

// SRAM de respaldo (sram apunta a 0xA0200000): las dos copias, como sxBackupSaveSetting / sxBackupSaveConfig.
void save_setting(std::uint8_t* sram, const SystemSetting& s);
void save_config(std::uint8_t* sram, const SystemConfig& c);
// Como sxBackupRestore*: la primera copia valida (la segunda la busca 88 bytes despues para el setting y 32 para la
// configuracion, igual que la placa). false si ninguna vale.
bool load_setting(const std::uint8_t* sram, SystemSetting& out);
bool load_config(const std::uint8_t* sram, SystemConfig& out);

// ---- S3 (0.9.25): creditos y contabilidad (sx_Credit del aw-sdk) ----
// Areas de trabajo de sx_Credit en su orden: SX_CREDIT (48 bytes), SX_BOOKKEEP (72) y SX_SYSTEM_SETTING; despues,
// lo que se guarda en el respaldo (sxCreditSaveUnk00.., sxCreditSaveFraction[4] en +3, sxCreditSaveCredit en +7).
constexpr std::uint32_t kSxBook = 0x38C568u;
constexpr std::uint32_t kSxCreditSaveFraction = 0x38C5C3u, kSxCreditSaveCredit = 0x38C5C7u;

// Una ranura de monedas (SX_CREDIT_CHUTE, 8 bytes).
struct CreditChute {
    std::uint8_t setting = 0;    // linea de la tabla de tarifas (sxCreditRate)
    std::uint16_t fraction = 0;  // creditos de la ranura (modo 1)
    std::uint16_t coins = 0;     // monedas de la ranura
    std::uint8_t ready = 0;      // modo 1: hay al menos un credito
};
// SX_CREDIT. mode 0: creditos comunes (total en unidades de moneda, credit = total / rate); mode 1: cada ranura los
// suyos. type 1 = free play.
struct Credit {
    std::uint8_t type = 0, flag[4]{}, mode = 0, rate = 0, bonus = 0;
    std::uint16_t total = 0, credit = 0;
    std::uint8_t ready = 0, event = 0;
    CreditChute chute[4];
};
// SX_BOOKKEEP: los contadores que muestra la contabilidad del TEST menu.
struct Book {
    std::uint32_t coins[4] = {}, coin_total = 0, coin_credit = 0, service_credit = 0, total_credit = 0;
    std::uint32_t coin_games = 0, service_games = 0, game_count[4] = {}, game_credit[4] = {};
};

Credit read_credit(const std::uint8_t* ram);
Book read_book(const std::uint8_t* ram);
// Tarifa de una linea (sxCreditRate): monedas por credito, creditos por moneda, monedas para continuar.
const std::uint8_t* credit_rate(unsigned setting);
// Creditos con que cuenta un jugador (ranura 0 = P1, 1 = P2), como sxCreditHas.
unsigned credits_of(const Credit& c, unsigned chute);
// Creditos de arranque de la partida en red: `each` para cada uno de los `players` jugadores. En modo 0 deja
// credit = each * players con su total (each * players * rate) y la bandera de listo; en modo 1, `each` en cada
// ranura. Marca esos creditos como ya contados (sxCreditSaveCredit / sxCreditSaveFraction) para que la contabilidad
// no los cuente como monedas. Devuelve false en free play (no hace falta nada).
bool give_credits(std::uint8_t* ram, unsigned each, unsigned players);

}  // namespace kofxi::sdk
