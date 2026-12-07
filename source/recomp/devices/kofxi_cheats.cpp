// Implementación de los cheats de entrenamiento del host. Vive aparte de
// register_devices.cpp para que los tests unitarios puedan enlazarla sin
// arrastrar los símbolos generados del guest.
#include "kofxi_cheats.h"
#include "kofxi_restart.h"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include <cstdlib>
#include <cstring>
#include <string>

#include "dream/runtime/system.h"

namespace kofxi {
namespace {

// Direcciones medidas en docs/research/runtime/judgement-score-2026-11-09.md y
// judgement-timer-2026-11-08.md.
constexpr std::uint32_t kJudgementScore = 0x8C27D392u;  // s16, +P1 / -P2, clamp +-90
constexpr std::uint32_t kRoundClock = 0x8C27CB78u;      // u16 segundos, 99 al empezar la ronda
constexpr std::uint32_t kTimeoverFlags = 0x8C35BF24u;   // bit 0x00040000 = timeover
constexpr std::uint32_t kVsLimitCode = 0x8C369E13u;     // byte 0..4, código de límite de victorias
constexpr std::uint32_t kStageId = 0x8C2179A0u;         // byte 0..8, etapa activa (0x8C0857F4)

constexpr std::uint32_t kTeam0 = 0x8C27CB54u;
constexpr std::uint32_t kTeamStride = 0x1F8u;
// Palabras de estado del menú de debug retail (BSS a cero en cada arranque; nada las limpia).
constexpr std::uint32_t kDbgFlags0 = 0x8C35AB38u;  // grupo 0: Time Stop = 0x10
constexpr std::uint32_t kDbgFlags1 = 0x8C35AB3Cu;  // grupo 1: L CMD FREE = 0x20000000
constexpr std::uint32_t kDbgLdmAny = 0x20000000u;
constexpr std::uint32_t kDbgFlags2 = 0x8C35AB40u;  // grupo 2: PS GAI..MAGAKI = 0x01..0x40, PS SAME = 0x80
constexpr std::uint32_t kDbgTimeStop = 0x10u;
constexpr std::uint32_t kDbgSeqStop = 0x8000u;  // grupo 0: CPU STOP
constexpr std::uint32_t kDbgPsAll = 0x7Fu;
constexpr std::uint32_t kDbgPsSame = 0x80u;
std::uint32_t g_dbg_owned0 = 0;  // bits que puso el host y debe limpiar al apagar
std::uint32_t g_dbg_owned1 = 0;
std::uint32_t g_dbg_owned2 = 0;

// Vida por lado: 1 = infinita (el punto activo se rellena al máximo, 112, en cada vblank), 2 = un
// golpe (1 de vida). No se usa 0xFFFF: leído con signo es -1, y al apagar el cheat dejaba la barra
// rota y al personaje a un golpe de morir. Al apagar se devuelve la vida del punto activo al máximo.
constexpr std::uint16_t kMaxHealth = 112;
std::uint8_t g_life_prev[2] = {0, 0};
int g_damage1_point = -1;
std::uint16_t g_damage1_health = 0;
bool g_damage1_armed = false;

CheatOptions g_cheats;
std::uint64_t g_cheat_frame = ~0ull;
std::FILE* g_cheat_trace = nullptr;
unsigned g_cheat_trace_lines = 0;

// Interpreta una lista de tokens (coma, punto y coma, espacio o salto de linea) sobre `o`.
void apply_spec(CheatOptions& o, std::string spec) {
    // Comentarios: de '#' al final de la línea (el archivo de KOFXI_CHEATS_FILE los usa como ayuda).
    for (std::size_t hash = spec.find('#'); hash != std::string::npos; hash = spec.find('#', hash)) {
        const auto eol = spec.find('\n', hash);
        spec.erase(hash, eol == std::string::npos ? std::string::npos : eol - hash);
    }
    for (auto& ch : spec)
        if (ch == ';' || ch == '\n' || ch == '\r' || ch == '\t') ch = ',';
    std::size_t pos = 0;
    while (pos <= spec.size()) {
        const auto end = spec.find(',', pos);
        std::string item = spec.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
        while (!item.empty() && item.front() == ' ') item.erase(item.begin());
        while (!item.empty() && item.back() == ' ') item.pop_back();
        pos = end == std::string::npos ? spec.size() + 1 : end + 1;
        if (item.empty()) continue;
        if (item == "health1") o.health[0] = true;
        else if (item == "health2") o.health[1] = true;
        else if (item == "super1") o.super[0] = true;
        else if (item == "super2") o.super[1] = true;
        else if (item == "tag1") o.tag[0] = true;
        else if (item == "tag2") o.tag[1] = true;
        else if (item == "ko1") o.p1_ko = true;
        else if (item == "ko2") o.p2_ko = true;
        else if (item == "ko") o.p1_ko = o.p2_ko = true;
        else if (item == "damage1") o.damage1_multiplier = 8u;
        else if (item.size() > 8 && item.compare(0, 8, "damage1x") == 0 &&
                 item.find_first_not_of("0123456789", 8) == std::string::npos) {
            const auto multiplier = std::strtoul(item.c_str() + 8, nullptr, 10);
            if (multiplier >= 2u && multiplier <= 32u)
                o.damage1_multiplier = static_cast<unsigned>(multiplier);
            else
                std::fprintf(stderr, "kofxi cheats: multiplicador damage1 fuera de 2..32 '%s'\n",
                             item.c_str());
        }
        else if (item == "unlock") o.unlock_bosses = true;
        else if (item == "judge1") o.judge = 1;
        else if (item == "draw") o.judge = 2;
        else if (item == "p2win") o.judge = 3;
        else if (item == "same") o.same_chars = true;
        else if (item == "timestop") o.time_stop = true;
        else if (item == "selectfree") o.select_free = true;
        else if (item == "ldm") o.ldm_any = true;
        else if (item == "cpustop") o.cpu_stop = true;
        else if (item == "vsmode") o.vs_limit = 5;
        else if (item.size() == 8 && item.compare(0, 7, "vslimit") == 0 && item[7] >= '0' && item[7] <= '3')
            o.vs_limit = static_cast<unsigned>(item[7] - '0') + 1u;
        else if (item.size() == 6 && item.compare(0, 5, "stage") == 0 && item[5] >= '0' && item[5] <= '8')
            o.stage = static_cast<unsigned>(item[5] - '0') + 1u;
        else if (item.size() > 5 && item.compare(0, 3, "dbg") == 0 && item[3] >= '0' && item[3] <= '2' &&
                 item[4] == '=') {
            o.dbg[item[3] - '0'] =
                static_cast<std::uint32_t>(std::strtoul(item.c_str() + 5, nullptr, 0));
        }
        else if (item.size() > 4 && item.compare(0, 4, "time") == 0 &&
                 item.find_first_not_of("0123456789", 4) == std::string::npos) {
            const auto seconds = std::strtoul(item.c_str() + 4, nullptr, 10);
            if (seconds >= 1 && seconds <= 98) o.round_time = static_cast<unsigned>(seconds);
            else std::fprintf(stderr, "kofxi cheats: tiempo fuera de 1..98 '%s'\n", item.c_str());
        }
        else if (item == "all") {
            o.health[0] = o.health[1] = true;
            o.super[0] = o.super[1] = true;
            o.tag[0] = o.tag[1] = true;
        } else if (item != "none") {
            std::fprintf(stderr, "kofxi cheats: token desconocido '%s'\n", item.c_str());
        }
    }
}

std::string describe(const CheatOptions& o) {
    char buf[320];
    std::snprintf(buf, sizeof buf,
                  "health=%d/%d super=%d/%d tag=%d/%d ko=%d/%d unlock=%d judge=%u time=%u same=%d "
                  "timestop=%d selectfree=%d ldm=%d cpustop=%d damage1x%u stage=%u vslimit=%u dbg=%X/%X/%X",
                  o.health[0], o.health[1], o.super[0], o.super[1], o.tag[0], o.tag[1], o.p1_ko,
                  o.p2_ko, o.unlock_bosses, o.judge, o.round_time, o.same_chars, o.time_stop, o.select_free,
                  o.ldm_any, o.cpu_stop, o.damage1_multiplier, o.stage, o.vs_limit,
                  static_cast<unsigned>(o.dbg[0]), static_cast<unsigned>(o.dbg[1]),
                  static_cast<unsigned>(o.dbg[2]));
    return buf;
}

bool same_options(const CheatOptions& x, const CheatOptions& y) {
    return x == y;
}

// Recarga en caliente: KOFXI_CHEATS_FILE apunta a un texto con los mismos tokens que KOFXI_CHEATS.
// Se mira su fecha cada 20 frames de guest y, si cambió, sustituye las opciones por las del
// archivo (un token que se quita se apaga). Sirve para probar sin cerrar el juego, con o sin menú.
std::string g_cheats_file;
std::filesystem::file_time_type g_cheats_file_mtime{};
bool g_cheats_file_seen = false;
std::uint64_t g_cheats_file_poll = ~0ull;

void poll_cheats_file(std::uint64_t frame) {
    if (g_cheats_file.empty()) return;
    if (g_cheats_file_poll != ~0ull && frame - g_cheats_file_poll < 20u) return;
    g_cheats_file_poll = frame;
    std::error_code ec;
    const auto mtime = std::filesystem::last_write_time(g_cheats_file, ec);
    if (ec || (g_cheats_file_seen && mtime == g_cheats_file_mtime)) return;
    g_cheats_file_seen = true;
    g_cheats_file_mtime = mtime;
    std::ifstream in(g_cheats_file);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CheatOptions next;
    apply_spec(next, text);
    if (!same_options(next, g_cheats)) {
        g_cheats = next;
        std::fprintf(stderr, "kofxi cheats: recargado de %s (frame %llu): %s\n",
                     g_cheats_file.c_str(), static_cast<unsigned long long>(frame),
                     describe(g_cheats).c_str());
    }
}

void unsetenv_portable(const char* name) {
#ifdef _WIN32
    _putenv_s(name, "");
#else
    ::unsetenv(name);
#endif
}

// Prueba sin ventana del reinicio: KOFXI_RESTART_AT=N relanza el programa al llegar al frame N de guest
// (la variable se quita antes de relanzar, así que ocurre una sola vez).
void check_restart_request(dream::System& sys, std::uint64_t frame) {
    // Prueba sin ventana del reinicio que pide el propio juego: KOFXI_SFRES_AT=N escribe la clave de reset
    // en SB_SFRES (0xA05F6890) en el frame N, como hace el juego al salir del test menu.
    if (const char* sf = std::getenv("KOFXI_SFRES_AT"); sf && *sf && frame >= std::strtoull(sf, nullptr, 10)) {
        unsetenv_portable("KOFXI_SFRES_AT");
        std::fprintf(stderr, "kofxi restart: escribiendo la clave de reset en SB_SFRES (frame %llu)\n",
                     static_cast<unsigned long long>(frame));
        sys.memory.write32(0xA05F6890u, 0x7611u);
    }
    const char* at = std::getenv("KOFXI_RESTART_AT");
    if (!at || !*at) return;
    if (frame < std::strtoull(at, nullptr, 10)) return;
    unsetenv_portable("KOFXI_RESTART_AT");
    std::fprintf(stderr, "kofxi restart: relanzando en el frame %llu\n", static_cast<unsigned long long>(frame));
    if (!restart_game(frame)) std::fprintf(stderr, "kofxi restart: no se pudo reiniciar\n");
}

namespace {
// Tiempo de seleccion infinito. Va antes del filtro de un cuadro por numero: con run-ahead el cuadro adelantado
// (que luego se descarta) y el real llevan el mismo numero, y si solo actuara en el primero sus escrituras se perderian.
// Las escrituras son idempotentes, asi que repetirlas en el mismo cuadro no cambia nada.
void apply_select_free(dream::System& sys) {
    if (g_cheats.select_free) {
        // Fuera de la pelea. Personajes: segundo 0x8C18EF28, subcontador 0x8C18EF2A (90 cuadros). Lider y orden:
        // segundo 0x8C18EF2C (encontrado en el juego el 5-dic-2026), subcontador 0x8C18EF2E (60). Se reponen los
        // subcontadores para que el segundo no llegue a bajar (sin parpadeo) y, por si otro camino lo baja igual,
        // cada segundo se mantiene en el valor mas alto visto en esta seleccion (cada pantalla lo recarga hacia arriba;
        // si lo recarga mas bajo queda el anterior, que solo da mas tiempo). En la pelea se olvida.
        static std::int16_t top[2] = {-1, -1};
        static unsigned last_scene = 0xFFFFFFFFu;
        const auto scene = sys.memory.read16(0x8C27CB64u);
        if (scene != 0x0303u) {
            bool touched = false;
            const std::uint32_t secs[2] = {0x8C18EF28u, 0x8C18EF2Cu};
            const std::uint32_t subs[2] = {0x8C18EF2Au, 0x8C18EF2Eu};
            const std::int16_t reload[2] = {90, 60}, max_sec[2] = {20, 20};
            for (unsigned i = 0; i < 2; ++i) {
                const auto cur = static_cast<std::int16_t>(sys.memory.read16(secs[i]));
                if (cur < -1 || cur > max_sec[i]) {
                    top[i] = -1;
                    continue;
                }
                const auto sub = static_cast<std::int16_t>(sys.memory.read16(subs[i]));
                if (sub >= 0 && sub < reload[i]) sys.memory.write16_at(0u, subs[i], static_cast<std::uint16_t>(reload[i]));
                if (cur > top[i]) top[i] = cur;
                if (top[i] >= 1 && cur < top[i]) {
                    sys.memory.write16_at(0u, secs[i], static_cast<std::uint16_t>(top[i]));
                    touched = true;
                }
                if (sub >= 0 && sub < reload[i]) touched = true;
            }
            if (touched && scene != last_scene)
                std::printf("kofxi cheats: tiempo de seleccion detenido (escena 0x%04X)\n", static_cast<unsigned>(scene));
            if (touched) last_scene = scene;
        } else {
            top[0] = top[1] = -1;
        }
    }
}
}  // namespace

void apply_cheats_impl(dream::System& sys) {
    check_restart_request(sys, sys.spg.frames());
    poll_cheats_file(sys.spg.frames());
    // Con todo apagado solo se entra si quedan bits propios por limpiar.
    if (!cheats_active() && g_dbg_owned0 == 0u && g_dbg_owned1 == 0u && g_dbg_owned2 == 0u &&
        g_life_prev[0] == 0u && g_life_prev[1] == 0u && !g_damage1_armed)
        return;
    apply_select_free(sys);
    const auto frame = sys.spg.frames();
    if (frame == g_cheat_frame) return;
    g_cheat_frame = frame;
    {
        const std::uint32_t want0 = (g_cheats.time_stop ? kDbgTimeStop : 0u) |
                                   (g_cheats.cpu_stop ? kDbgSeqStop : 0u) | g_cheats.dbg[0];
        const std::uint32_t want2 =
            (g_cheats.unlock_bosses ? kDbgPsAll : 0u) | (g_cheats.same_chars ? kDbgPsSame : 0u) |
            g_cheats.dbg[2];
        const auto word0 = sys.memory.read32(kDbgFlags0);
        const auto next0 = (word0 & ~g_dbg_owned0) | want0;
        if (next0 != word0) sys.memory.write32_at(0u, kDbgFlags0, next0);
        g_dbg_owned0 = want0;
        const std::uint32_t want1 = (g_cheats.ldm_any ? kDbgLdmAny : 0u) | g_cheats.dbg[1];
        const auto word1 = sys.memory.read32(kDbgFlags1);
        const auto next1 = (word1 & ~g_dbg_owned1) | want1;
        if (next1 != word1) sys.memory.write32_at(0u, kDbgFlags1, next1);
        g_dbg_owned1 = want1;
        const auto word2 = sys.memory.read32(kDbgFlags2);
        const auto next2 = (word2 & ~g_dbg_owned2) | want2;
        if (next2 != word2) sys.memory.write32_at(0u, kDbgFlags2, next2);
        g_dbg_owned2 = want2;
    }
    // Quedan por restaurar vidas aunque ya no haya ningún cheat activo.
    if (!cheats_active() && g_life_prev[0] == 0u && g_life_prev[1] == 0u &&
        !g_damage1_armed)
        return;
    // La rutina 0x8C066646 recalcula la máscara (empieza en 0 y suma una etapa por umbral de
    // SXA_TOTAL_TIME); reescribirla cada vblank deja todos los bits activos para los lectores.
    if (g_cheats.unlock_bosses)
        sys.memory.write8_at(0u, 0x8C18F09Au, 0xFFu);
    if (g_cheats.judge != 0u) {
        const std::int16_t score = g_cheats.judge == 1u ? 90 : g_cheats.judge == 3u ? -90 : 0;  // 2 = empate
        sys.memory.write16_at(0u, kJudgementScore, static_cast<std::uint16_t>(score));
    }
    if (g_cheats.vs_limit != 0u)
        sys.memory.write8_at(0u, kVsLimitCode, static_cast<std::uint8_t>(g_cheats.vs_limit - 1u));
    if (g_cheats.stage != 0u)
        sys.memory.write8_at(0u, kStageId, static_cast<std::uint8_t>(g_cheats.stage - 1u));
    if (g_cheats.round_time != 0u) {
        // Valor con signo: el timeover llega cuando el contador baja de cero (0xFFFF), y eso no se
        // debe reponer. Los valores fuera de 0..99 (arranque, basura) tampoco se tocan.
        const auto clock = static_cast<std::int16_t>(sys.memory.read16(kRoundClock));
        if (clock > static_cast<std::int16_t>(g_cheats.round_time) && clock <= 99)
            sys.memory.write16_at(0u, kRoundClock, static_cast<std::uint16_t>(g_cheats.round_time));
    }
    for (unsigned side = 0; side < 2; ++side) {
        const auto team = 0x8C27CB54u + side * 0x1F8u;
        const auto point = sys.memory.read8(team + 0x53u);
        const std::uint8_t life =
            (side == 0 ? g_cheats.p1_ko : g_cheats.p2_ko) ? 2u : g_cheats.health[side] ? 1u : 0u;
        if (point < 3u) {
            const auto address = team + 0x150u + point * 0x20u + 4u;
            if (life == 1u) sys.memory.write16_at(0u, address, kMaxHealth);
            else if (life == 2u) sys.memory.write16_at(0u, address, 1u);
            else if (g_life_prev[side] != 0u) sys.memory.write16_at(0u, address, kMaxHealth);
        }
        g_life_prev[side] = life;
        if (g_cheats.super[side])
            sys.memory.write32_at(0u, team + 0x88u, 0xE0u);
        if (g_cheats.tag[side])
            sys.memory.write32_at(0u, team + 0x8Cu, 0xE0u);
    }
    // Host training boost: after the guest has resolved this frame's combat, amplify only
    // observed health losses on P2's active point. Keeping the previous value at the adjusted
    // health makes this a multiplicative hit adjustment, not a sustained health pin.
    if (g_cheats.damage1_multiplier > 1u) {
        constexpr std::uint32_t kP2Team = kTeam0 + kTeamStride;
        const auto point = sys.memory.read8(kP2Team + 0x53u);
        if (point >= 3u) {
            g_damage1_point = -1;
            g_damage1_armed = false;
        } else {
            const auto address = kP2Team + 0x150u + point * 0x20u + 4u;
            const auto current = sys.memory.read16(address);
            if (current > kMaxHealth) {
                g_damage1_point = -1;
                g_damage1_armed = false;
            } else if (!g_damage1_armed || g_damage1_point != point) {
                g_damage1_point = point;
                g_damage1_health = current;
                g_damage1_armed = true;
            } else {
                const auto boosted =
                    damage_boost_health(g_damage1_health, current, g_cheats.damage1_multiplier);
                if (boosted != current) {
                    sys.memory.write16_at(0u, address, boosted);
                    std::fprintf(stderr,
                                 "kofxi damage boost: frame=%llu p2_point=%u hp=%u->%u "
                                 "multiplier=x%u\n",
                                 static_cast<unsigned long long>(frame), point, current, boosted,
                                 g_cheats.damage1_multiplier);
                }
                g_damage1_health = boosted;
            }
        }
    } else {
        g_damage1_point = -1;
        g_damage1_armed = false;
    }
    // Traza acotada para aceptar el efecto sin depender de que el muestreo de versus
    // publique el tag. Columnas: frame,h1,super1,tag1,h2,super2,tag2.
    if (g_cheat_trace && g_cheat_trace_lines < 20000) {
        unsigned values[6] = {};
        for (unsigned side = 0; side < 2; ++side) {
            const auto team = 0x8C27CB54u + side * 0x1F8u;
            const auto point = sys.memory.read8(team + 0x53u);
            if (point < 3u)
                values[side * 3] = sys.memory.read16(team + 0x150u + point * 0x20u + 4u);
            values[side * 3 + 1] = sys.memory.read32(team + 0x88u);
            values[side * 3 + 2] = sys.memory.read32(team + 0x8Cu);
        }
        // Columnas 8-10 (añadidas con judge1/timeN): reloj real, judgement (s16) y flag timeover.
        std::fprintf(g_cheat_trace, "%llu,%u,%u,%u,%u,%u,%u,%u,%d,%u\n",
                     static_cast<unsigned long long>(frame), values[0], values[1], values[2],
                     values[3], values[4], values[5], sys.memory.read16(kRoundClock),
                     static_cast<int>(static_cast<std::int16_t>(sys.memory.read16(kJudgementScore))),
                     (sys.memory.read32(kTimeoverFlags) & 0x00040000u) != 0u ? 1u : 0u);
        if (++g_cheat_trace_lines % 60 == 0) std::fflush(g_cheat_trace);
    }
}

}  // namespace

std::uint16_t damage_boost_health(std::uint16_t previous, std::uint16_t current,
                                  unsigned multiplier) noexcept {
    if (multiplier <= 1u || current >= previous || current > kMaxHealth ||
        previous > kMaxHealth)
        return current;
    const auto lost = static_cast<unsigned>(previous - current);
    const auto extra = static_cast<std::uint64_t>(lost) * (multiplier - 1u);
    return extra >= current ? 0u : static_cast<std::uint16_t>(current - extra);
}

void damage_boost_note_external_health_write(unsigned side, unsigned point,
                                             std::uint16_t health) noexcept {
    if (side != 1u) return;
    g_damage1_point = point < 3u ? static_cast<int>(point) : -1;
    g_damage1_health = health;
    g_damage1_armed = point < 3u && health <= kMaxHealth;
}

// En red los trucos quedan en OFF/AUTO (los valores por defecto) sin tocar lo guardado en el
// perfil: al volver a jugar solo vuelven los del jugador.
static bool net_mode() {
    static const bool net = [] {
        const char* v = std::getenv("KOFXI_NET");
        return v && *v;
    }();
    return net;
}

static void note_net_lock() {
    static bool said = false;
    if (said) return;
    said = true;
    std::fprintf(stderr, "kofxi red: trucos en OFF/AUTO durante la partida en red\n");
}

void parse_cheats_env() {
    // Sesion nueva (arranque o reinicio dentro del proceso): la RAM es nueva, no hay bits propios ni vidas que restaurar.
    g_dbg_owned0 = g_dbg_owned1 = g_dbg_owned2 = 0;
    g_life_prev[0] = g_life_prev[1] = 0;
    g_damage1_point = -1;
    g_damage1_armed = false;
    g_cheat_frame = ~0ull;
    if (const char* trace = std::getenv("KOFXI_CHEAT_TRACE"); trace && *trace) {
        g_cheat_trace = std::fopen(trace, "w");
        if (!g_cheat_trace)
            std::fprintf(stderr, "kofxi cheats: no se puede abrir la traza %s\n", trace);
    }
    if (const char* file = std::getenv("KOFXI_CHEATS_FILE"); file && *file) {
        g_cheats_file = file;
        g_cheats_file_seen = false;
        g_cheats_file_poll = ~0ull;
        std::fprintf(stderr, "kofxi cheats: vigilando %s (se recarga al cambiar)\n", file);
    }
    if (net_mode()) {
        g_cheats = CheatOptions{};
        g_cheats_file.clear();
        note_net_lock();
        return;
    }
    const char* env = std::getenv("KOFXI_CHEATS");
    if (!env || !*env) return;
    apply_spec(g_cheats, env);
    if (cheats_active())
        std::fprintf(stderr, "kofxi cheats: %s\n", describe(g_cheats).c_str());
}

namespace {
bool g_replay_lock = false, g_deferred_set = false;
CheatOptions g_deferred;
}

void set_cheats(const CheatOptions& options_in) {
    if (g_replay_lock) {  // fase 11: durante una repeticion
        g_deferred = options_in;
        g_deferred_set = true;
        return;
    }
    const CheatOptions options = net_mode() ? CheatOptions{} : options_in;
    if (net_mode()) note_net_lock();
    const bool changed = !same_options(g_cheats, options);
    g_cheats = options;
    // Una línea por cambio (menú, archivo o arranque) para ver en consola que llegó al juego.
    if (changed && !std::getenv("KOFXI_CHEATS_QUIET"))
        std::fprintf(stderr, "kofxi cheats: cambio aplicado: %s\n", describe(g_cheats).c_str());
}

const CheatOptions& cheats() noexcept { return g_cheats; }

namespace {
bool g_replay_net_rules = false;
}
void set_replay_net_rules(bool on) noexcept { g_replay_net_rules = on; }

void set_replay_cheat_lock(bool on) {
    g_replay_lock = on;
    if (!on && g_deferred_set) {
        g_deferred_set = false;
        set_cheats(g_deferred);
    }
}

CheatRuntime cheat_runtime() noexcept {
    CheatRuntime r;
    r.options = g_cheats;
    r.owned[0] = g_dbg_owned0;
    r.owned[1] = g_dbg_owned1;
    r.owned[2] = g_dbg_owned2;
    r.life_prev[0] = g_life_prev[0];
    r.life_prev[1] = g_life_prev[1];
    r.damage1_point = g_damage1_point;
    r.damage1_health = g_damage1_health;
    r.damage1_armed = g_damage1_armed;
    r.frame = g_cheat_frame;
    return r;
}

void set_cheat_runtime(const CheatRuntime& r) noexcept {
    g_cheats = r.options;
    g_dbg_owned0 = r.owned[0];
    g_dbg_owned1 = r.owned[1];
    g_dbg_owned2 = r.owned[2];
    g_life_prev[0] = r.life_prev[0];
    g_life_prev[1] = r.life_prev[1];
    g_damage1_point = r.damage1_point;
    g_damage1_health = r.damage1_health;
    g_damage1_armed = r.damage1_armed;
    g_cheat_frame = r.frame;
}

bool cheats_active() noexcept {
    return g_cheats.health[0] || g_cheats.health[1] || g_cheats.super[0] ||
           g_cheats.super[1] || g_cheats.tag[0] || g_cheats.tag[1] || g_cheats.p2_ko ||
           g_cheats.p1_ko || g_cheats.unlock_bosses || g_cheats.judge != 0u ||
           g_cheats.round_time != 0u || g_cheats.same_chars || g_cheats.time_stop || g_cheats.select_free || g_cheats.ldm_any || g_cheats.cpu_stop || g_cheats.stage != 0u || g_cheats.vs_limit != 0u ||
            g_cheats.damage1_multiplier > 1u ||
           g_cheats.dbg[0] != 0u || g_cheats.dbg[1] != 0u || g_cheats.dbg[2] != 0u;
}

void apply_cheats(dream::System& sys) {
    // En red los trucos quedan fuera: escriben en la memoria del juego y desincronizarian a los
    // dos lados si no son identicos (tampoco se atiende el reinicio desde F2).
    if (net_mode() || g_replay_net_rules) {
        // 9.9: en red todos los personajes que el juego desbloquea por tiempo de juego quedan
        // disponibles, aunque el anfitrion no los tenga (su memoria es la que usan los dos). La rutina
        // 0x8C066646 recalcula la mascara cada cuadro desde SXA_TOTAL_TIME; se escribe 0xFF en cada
        // vblank, en los dos PCs y tambien al re-simular, asi que no desincroniza. Los jefes (flags de
        // depuracion de ALL BOSSES) no se tocan.
        sys.memory.write8_at(0u, 0x8C18F09Au, 0xFFu);
        return;
    }
    apply_cheats_impl(sys);
}

}  // namespace kofxi
