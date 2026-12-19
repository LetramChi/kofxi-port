// Juego en red con rollback (fase 9.1): GekkoNet sobre el anillo de estados de kofxi_state.cpp.
//
// El juego no tiene un "avanzar un cuadro" que se pueda llamar: corre solo y pasa por el punto de
// cuadro (kofxi_idle.cpp) una vez por cuadro. Aqui ese punto atiende la cola de eventos de GekkoNet:
//   Guardar(f)  -> guarda el estado actual (el que queda tras simular f) en el anillo.
//   Cargar(f)   -> carga ese estado y re-entra al punto de cuadro (kofxi_state_resume, no vuelve).
//   Avanzar(f)  -> fija las entradas de los dos jugadores y deja correr el cuadro; en el siguiente
//                  paso por el punto se sigue con la cola.
// Cuando la cola se vacia se entrega la entrada local y se pide la siguiente tanda. Si la sesion no
// puede avanzar (conectando, o el rival va muy atrasado) se espera aqui, presentando la ventana.
//
// Configuracion de prueba (la pantalla NETPLAY llega en 9.2), en la variable KOFXI_NET:
//   port=7000,peer=127.0.0.1:7001,player=0,delay=2,window=6,timeout=60
//   solo        : sin red, misma forma de aplicar las entradas (referencia para la huella)
//   prefix      : antes de la sesion, cada lado corre el arranque a toda velocidad con monedas y
//                 START automaticos hasta la seleccion de personajes (versus.cpp); ahi empieza
//   test        : entradas de prueba que cambian seguido en los dos jugadores (solo pruebas)
// La pantalla de conexion previa (kofxi_net_lobby.cpp) escribe esta variable antes del arranque.
// Red simulada (solo para pruebas), KOFXI_NET_SIM: lat=50,jitter=10,loss=2  (ms, ms, %)
#include "kofxi_net.h"
#include "kofxi_sdk.h"
#include "kofxi_portmap.h"
#include "kofxi_crypt.h"
#include "kofxi_replay.h"
#include "kofxi_net_lobby.h"
#include "kofxi_udp.h"
#include "kofxi_spectate.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <ctime>
#include <deque>
#include <filesystem>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include <gekkonet.h>

#include "dream/runtime/sh4/ctx.h"
#include "dream/runtime/system.h"
#include "dream/runtime/maple/maple.h"

bool g_kofxi_net_inputs_on = false;
std::uint16_t g_kofxi_net_inputs[2] = {0xFFFFu, 0xFFFFu};

// kofxi_state.cpp / kofxi_idle.cpp / register_devices.cpp
bool kofxi_ring_save(dream::System& sys, unsigned slot, unsigned count);
bool kofxi_ring_load(dream::System& sys, unsigned slot);
[[noreturn]] void kofxi_state_resume(dream::System& sys, std::uint32_t pc);
bool kofxi_state_save(dream::System& sys, std::vector<std::uint8_t>& out);
void kofxi_state_load(dream::System& sys, const std::vector<std::uint8_t>& in);
bool kofxi_state_safe_point(dream::System& sys);
bool kofxi_state_save_portable(dream::System& sys, std::vector<std::uint8_t>& out);
void kofxi_state_load_portable(dream::System& sys, const std::vector<std::uint8_t>& in);
std::string kofxi_state_section_hashes(const std::vector<std::uint8_t>& data);
std::uint64_t kofxi_state_agree_hash(const std::vector<std::uint8_t>& data);
void kofxi_dsp_keep_capture(dream::System& sys);
void kofxi_dsp_keep_restore(dream::System& sys);
void kofxi_hash_record(dream::sh4::Ctx& c, std::int64_t frame);
std::uint16_t kofxi_net_local_buttons();
bool kofxi_autojoin_step(const unsigned char* ram, std::uint64_t frame, std::uint16_t out[2], char* note,
                         std::size_t note_n);
std::uint32_t kofxi_match_signature(const unsigned char* ram);
std::uint32_t kofxi_scene_word(const unsigned char* ram);
void kofxi_team_ids(const unsigned char* ram, unsigned side, unsigned out[3]);
const char* kofxi_char_name(unsigned id);
namespace dream::aica {
extern bool g_mixer_skip_dsp, g_mixer_quiet;
}

namespace {

constexpr std::uint32_t kFramePointEntry = 0x8C023128u;
constexpr long long kNoFrame = -1000000;
using Clock = std::chrono::steady_clock;

double now_us() {
    return std::chrono::duration<double, std::micro>(Clock::now().time_since_epoch()).count();
}

// 9.9.1: logs/red guarda solo las ultimas `keep` sesiones (cada una deja .log, .inputs y .trace,
// hasta ~1 MB); antes crecia sin limite. El nombre empieza por sesion-<fecha>-<hora>, que ordena.
void prune_session_logs(std::size_t keep) {
    namespace fs = std::filesystem;
    std::error_code ec;
    std::map<std::string, std::vector<fs::path>> by_session;
    for (const auto& e : fs::directory_iterator("logs/red", ec)) {
        if (!e.is_regular_file(ec)) continue;
        const std::string name = e.path().filename().string();
        if (name.rfind("sesion-", 0) != 0 || name.size() < 22) continue;
        by_session[name.substr(0, 22)].push_back(e.path());  // "sesion-YYYYMMDD-HHMMSS"
    }
    if (by_session.size() <= keep) return;
    std::size_t drop = by_session.size() - keep;
    for (auto& [id, files] : by_session) {
        if (drop == 0) break;
        for (const auto& f : files) fs::remove(f, ec);
        --drop;
    }
}

// Registro propio de la sesion (fase 9.3c): logs/red/sesion-<fecha>-j<n>.log, se escribe al momento
// y no depende de como se lanzo el juego (F2 o script). Cada linea va tambien a stderr.
std::FILE* g_netlog = nullptr;
std::string g_stamp;

void netlog(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void netlog(const char* fmt, ...) {
    char line[768];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    std::fputs(line, stderr);
    if (g_netlog) {
        std::fputs(line, g_netlog);
        std::fflush(g_netlog);
    }
}

std::string stamp_now() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char b[32];
    std::strftime(b, sizeof b, "%Y%m%d-%H%M%S", &tm);
    return b;
}

struct Packet {
    std::string addr;
    std::vector<char> data;
};

struct Net {
    bool replay_wait = false;  // 0.9.16: la pelea empezo y la repeticion espera a que aparezcan los personajes
    bool init = false, on = false, solo = false;
    int player = 0;
    unsigned delay = 2, window = 6, ring = 0, timeout_s = 60;
    unsigned rival_delay = 2;  // retraso que usa el rival para su control (fase 10.3: cada uno cambia el suyo)
    unsigned short port = 7000;
    std::string peer = "127.0.0.1:7001";
    std::string my_name, peer_name;  // nombres de los jugadores (fase 9.4), los pone la sala
    std::string match_code, match_token;  // codigo de internet (9.9.2): espectadores por codigo
    std::string fingerprint;         // huella de ejecutable y datos (9.9.2, "fp="): la comparan los espectadores
    // 0.9.17: lo que va entre los dos jugadores viaja cifrado con la clave que acordo la sala ("key=").
    KofxiChannel chan;
    std::vector<std::uint8_t> seal_buf, open_buf;
    std::uint64_t rejected_logged = 0;
    // 0.9.17: retraso automatico. adapt_max 0: fijo. Ping del rival cada 250 ms durante los ultimos 16 s;
    // al empezar cada pelea y en cada KO se recalcula el retraso del control propio.
    unsigned adapt_max = 0;
    bool adapt_on = false;
    std::deque<std::pair<double, double>> pings;  // (cuando, ping)
    unsigned lower_votes = 0;
    unsigned kos_seen = 0xFFFFFFFFu;
    std::uint64_t adapt_next_test = 600;  // banco de prueba: cada 600 cuadros
    // 0.9.17: cortes durante las peleas (con los personajes en escena).
    bool live_fight = false;
    double stall_run_t0 = 0;
    std::uint64_t long_waits = 0, input_gaps = 0;
    double longest_wait_us = 0, longest_gap_us = 0;
    double last_poll_us = 0, prev_peer_rx_us = 0;
    // Red simulada.
    bool sim = false;
    unsigned lat_ms = 0, jitter_ms = 0;
    double loss = 0;
    std::multimap<Clock::time_point, Packet> queue;
    std::mt19937 rng{20261126u};
    std::uint64_t sim_sent = 0, sim_dropped = 0, bytes_sent = 0, bytes_received = 0;

    GekkoSession* sess = nullptr;
    GekkoNetAdapter* base = nullptr;
    GekkoNetAdapter sim_adapter{};
    GekkoGameEvent** ev = nullptr;
    int count = 0, idx = 0;
    bool started = false, resim = false, skip_once = false;
    std::vector<long long> slot_frame;
    std::function<void()> host_wait;
    double last_present_us = 0;
    long long pace_debt_ns = 0;
    double wait_t0 = 0;
    // Alineacion al inicio (fase 9.5): la sesion suele partir con un PC unos 6 cuadros adelantado y antes
    // se corregia alargando cuadros un 1.6% durante 8 s (el audio de ese PC se quedaba sin muestras). Al
    // cuadro 30 de la sesion, el PC adelantado espera de una vez lo que le sobra, con el sonido aun mudo.
    bool align_done = false;
    long long align_left_ns = 0;
    unsigned align_frames = 0;
    float align_ahead = 0;
    std::uint64_t align_mute_until = 30;  // proxima medicion de la alineacion (cuadro de la sesion)
    unsigned align_round = 0;

    // Medicion.
    std::uint64_t new_frames = 0, resim_frames = 0, loads = 0, saves = 0, save_fail = 0, stalls = 0;
    double stall_us = 0, load_us = 0, episode_t0 = 0, episode_us = 0, episode_max_us = 0;
    double frozen_us = 0;  // congelado tras irse el rival
    double save_us = 0;  // guardados fuera de un rollback (los de dentro cuentan en episode_us)
    std::uint64_t episodes = 0;
    bool in_episode = false;
    double ahead_sum = 0;
    int diag_sec = 0;
    std::uint64_t diag_frames = 0, diag_stalls = 0, diag_paced = 0;
    double diag_stall_us = 0;
    std::uint64_t ahead_n = 0, paced = 0;
    double started_at_us = 0;
    std::deque<std::uint16_t> solo_hist[2];
    // Arranque hasta la seleccion (prefix) y entradas de prueba.
    bool prefix = false, prefix_active = false, test = false, session_ready = false;
    unsigned prefix_stable = 0;
    bool prefix_credits_set = false;  // creditos fijados en 2 al arrancar (etapa 3j)
    std::uint64_t fp_index = 0;  // pasos por el punto de cuadro fuera de rollbacks (indice absoluto)
    std::uint64_t base_frame = 0;  // indice absoluto del cuadro 0 de la sesion
    std::uint64_t spg_frame = 0;
    double prefix_t0 = 0;
    // Estado de arranque (fase 9.3, saves/netplay.state): clave de la sesion, huella acordada en la
    // sala (si los dos PCs tienen el mismo) y si se cargo.
    std::uint64_t state_key = 0, state_want = 0;
    // Ultimas estadisticas de red con el rival presente: si se va, el informe usa estas (en la 3e el
    // Acer informo ping de 2 s porque se median los 20 s que espero tras la salida del LC).
    GekkoNetworkStats last_ns{};
    bool have_ns = false;
    double last_ns_us = 0;
    std::string state_file;
    bool state_tried = false, state_loaded = false;
    double hash_us = 0;          // tiempo de la huella (solo pruebas), fuera del costo del rollback
    // Estado para la pantalla.
    double last_stall_us = 0;
    bool remote_gone = false, desync = false;
    // Estado del enlace (fase 9.1): cuando llego el ultimo paquete del rival, aviso de conexion
    // inestable con cuenta regresiva hasta la desconexion automatica, y aviso de despedida.
    double last_rx_us = 0, unstable_since_us = 0, recovered_at_us = 0;
    bool unstable = false, bye_sent = false;
    int remote_reason = 0;
    unsigned disconnect_ms = 12000;
    std::uint64_t unstable_events = 0;
    std::uint32_t match_sig = 0xFFFFFFFFu;
    // Marcador de la sesion (fase 9.4b): victorias por lado (P1, P2), solo en peleas versus (los dos
    // lados humanos). Una victoria se anota 20 cuadros despues del KO si sigue en pie: un cuadro adelantado
    // con entradas supuestas puede mostrar un KO que el rollback despues deshace.
    unsigned wins[2] = {0, 0};
    int win_pending_side = -1, win_pending_frame = 0;
    // 0.9.20: sets (ft = 0 casual, 3, 5 o 10; lo trae la sala del anfitrion), racha y la ultima pelea terminada.
    unsigned ft = 0, set_wins[2] = {0, 0}, sets[2] = {0, 0}, streak[2] = {0, 0};
    bool keep_portmap = false;
    std::string key_hex;  // 0.9.22: la clave de esta sesion, para que solo este rival pueda reconectar
    unsigned event_id = 0, event_streak = 0, event_score[2] = {0, 0};
    int event_winner = -1;
    bool event_set_won = false;
    // 0.9.25: fin de set (SET OVER). Al ganarse un set los dos eligen NEW SET o LEAVE y, si quieren, otro formato
    // para el siguiente; decide el anfitrion (paquete 'V' con la decision final) y el invitado la sigue, asi los dos
    // terminan igual. 10 s sin que los dos confirmen el mismo formato: se termina.
    std::vector<int> set_hist;  // ganador de cada pelea del set en curso (0 = P1, 1 = P2)
    // 0.9.25: identificador del set en curso para las repeticiones (igual en los dos PCs). Sale de la clave de la
    // sesion y de los sets jugados; la reconexion lo trae en carry (el mismo set sigue en otra sesion). 0 = por armar.
    std::uint32_t set_id = 0;
    bool es_open = false;
    unsigned char es_round = 0;  // sets jugados al abrirse: identifica la votacion
    unsigned char es_choice = 0, es_ft = 0, es_seq = 0;            // propio: 0 nada, 1 NEW SET, 2 LEAVE
    unsigned char es_peer_choice = 0, es_peer_ft = 0, es_peer_seq = 0, es_peer_round = 0;
    bool es_peer_seen = false;
    int es_proposer = 0;   // quien cambio el formato por ultima vez: 0 nadie, 1 yo, 2 el rival
    double es_deadline_us = 0, es_sent_us = 0, es_final_until_us = 0;
    unsigned char es_final = 0, es_final_ft = 0, es_why = 0;  // final: 1 NEW SET, 2 se termina; why: 1 sali, 2 salio, 3 tiempo, 4 conexion
    int es_result = 0;  // 0 eligiendo, 1 NEW SET (es_final_ft), 2 terminado
    std::vector<int> es_hist;
    unsigned es_score[2] = {0, 0}, es_set_ft = 0;
    int es_winner = -1;
    // 0.9.26: NEW SET dentro de la misma sesion (sin relanzar). Foto del cuadro 0 de la sesion (los dos en la
    // seleccion de personajes, con los creditos dados): en el cuadro ns_frame que fija el anfitrion, los dos la
    // cargan (tambien al re-simular por rollback: depende solo del numero de cuadro). Sin foto o si el invitado se
    // entera tarde, se usa el camino anterior (relanzar, motivo 5).
    std::vector<std::uint8_t> ns_payload;
    std::int32_t ns_frame = -1, last_adv_frame = 0;
    bool ns_reset_pass = false, ns_done = false;
    unsigned ns_count = 0;
    // 0.9.26: BACK TO SELECT (0.9.26.1: cualquiera de los dos). Va como un bit de la entrada de quien lo pide (kBackSelectBit), asi
    // los dos lados lo ven en el mismo cuadro, tambien con rollback; en ese cuadro se carga la misma foto que en
    // NEW SET pero el marcador del set sigue. bs_bits: el bit de cada cuadro (se dispara al pasar de 0 a 1).
    std::atomic<bool> bs_request{false};
    std::vector<unsigned char> bs_bits;
    std::int32_t bs_done_frame = -1;
    unsigned bs_count = 0;
    unsigned bs_last_side = 0;  // 1 P1, 2 P2, 3 los dos (el ultimo BACK TO SELECT)
    // 0.9.20: chat. Cada linea propia se reenvia hasta que el rival la confirma; las recibidas se cuentan una vez.
    std::deque<std::string> chat_out;
    unsigned char chat_seq = 0, chat_seen = 0;
    bool chat_seen_any = false;
    double chat_sent_us = 0;
    unsigned chat_tries = 0;
    std::vector<KofxiChatLine> chat_new;
    // 0.9.24: estado del chat de cada lado (bit 1 escribiendo, bit 2 chat apagado), paquete 'S'.
    unsigned char chat_state = 0, peer_chat_state = 0;
    double chat_state_sent_us = 0, peer_chat_state_us = 0;
    unsigned long long desync_frame = 0, desyncs = 0;
    unsigned last_rollback = 0, episode_frames = 0;
    std::uint64_t checksums = 0;
    // Entradas confirmadas de la sesion (p1 | p2 << 16 por cuadro de la sesion) y repeticion.
    std::vector<std::uint32_t> rec;
    std::vector<bool> rec_set;
    int hist_fed = -1;  // ultimo cuadro confirmado que ya paso al historial de botones
    std::vector<std::uint32_t> replay;
    std::string replay_path;
    bool finished = false;
    std::vector<std::uint32_t> trace;
    std::vector<std::uint32_t> trace_flags;
    std::vector<bool> trace_set;
    std::uint32_t pending_flags = 0, cur_flags = 0, host_flags = 0;
} N;

// Retraso del control propio pedido desde el menu (fase 10.3); se aplica en el cuadro siguiente.
std::atomic<int> g_pending_delay{-1};

void write_inputs(const char* why);
void write_trace(const char* why);

[[noreturn]] void fatal(const char* why) {
    netlog("kofxi red: ERROR %s\n", why);
    std::fflush(stderr);
    std::exit(3);
}

// ---- red simulada: envuelve el adaptador UDP de GekkoNet con retraso, variacion y perdida ----
void sim_flush() {
    const auto now = Clock::now();
    while (!N.queue.empty() && N.queue.begin()->first <= now) {
        Packet& p = N.queue.begin()->second;
        GekkoNetAddress a{p.addr.data(), static_cast<unsigned>(p.addr.size())};
        N.base->send_data(&a, p.data.data(), static_cast<int>(p.data.size()));
        N.queue.erase(N.queue.begin());
    }
}

bool is_peer(const void* addr, unsigned size) {
    return size == N.peer.size() && std::memcmp(addr, N.peer.data(), size) == 0;
}

// Envio directo al rival, cifrado si la sesion tiene clave (avisos propios y el arranque).
void base_send_peer(const char* data, int length) {
    GekkoNetAddress a{N.peer.data(), static_cast<unsigned>(N.peer.size())};
    if (!N.chan.on()) {
        N.base->send_data(&a, data, length);
        return;
    }
    std::vector<std::uint8_t> out;  // puede llamarse desde otro hilo (la despedida): buffer propio
    N.chan.seal(data, static_cast<std::size_t>(length), out);
    N.base->send_data(&a, reinterpret_cast<const char*>(out.data()), static_cast<int>(out.size()));
}

void sim_send(GekkoNetAddress* addr, const char* data, int length) {
    if (N.chan.on() && is_peer(addr->data, addr->size)) {
        N.chan.seal(data, static_cast<std::size_t>(length), N.seal_buf);
        data = reinterpret_cast<const char*>(N.seal_buf.data());
        length = static_cast<int>(N.seal_buf.size());
    }
    N.bytes_sent += static_cast<std::uint64_t>(length);
    if (!N.sim) {
        N.base->send_data(addr, data, length);
        return;
    }
    ++N.sim_sent;
    if (N.loss > 0 && std::uniform_real_distribution<double>(0, 100)(N.rng) < N.loss) {
        ++N.sim_dropped;
        return;
    }
    unsigned ms = N.lat_ms;
    if (N.jitter_ms) ms += std::uniform_int_distribution<unsigned>(0, N.jitter_ms)(N.rng);
    Packet p;
    p.addr.assign(static_cast<const char*>(addr->data), addr->size);
    p.data.assign(data, data + length);
    N.queue.emplace(Clock::now() + std::chrono::milliseconds(ms), std::move(p));
    sim_flush();
}

// Paquetes propios por el mismo puerto (fase 9.1): "KXC1" + tipo + dato. GekkoNet no los ve.
constexpr char kControlMagic[4] = {'K', 'X', 'C', '1'};
constexpr char kControlBye = 'B';

void send_control(char type, unsigned char value);

std::string chat_clean(const unsigned char* t, std::size_t n) {
    std::string out;
    for (std::size_t i = 0; i < n && out.size() < kKofxiChatMax; ++i) {
        unsigned char c = t[i];
        if (c >= 'a' && c <= 'z') c = static_cast<unsigned char>(c - 'a' + 'A');
        if (c >= 32 && c < 127 && !(c == ' ' && out.empty())) out += static_cast<char>(c);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// 0.9.24: logs/red/chat_history.txt, como el de Fightcade: todas las lineas de todas las sesiones, con fecha. Pasado
// 256 KB el archivo pasa a chat_history-anterior.txt y empieza otro.
void chat_log(const std::string& name, const std::string& text) {
    std::error_code ec;
    std::filesystem::create_directories("logs/red", ec);
    const char* path = "logs/red/chat_history.txt";
    if (std::filesystem::exists(path, ec) && std::filesystem::file_size(path, ec) > 256 * 1024) {
        std::filesystem::rename(path, "logs/red/chat_history-anterior.txt", ec);
    }
    if (std::FILE* f = std::fopen(path, "ab")) {
        const std::time_t t = std::time(nullptr);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &t);
#else
        localtime_r(&t, &tm);
#endif
        char when[32];
        std::strftime(when, sizeof when, "%Y-%m-%d %H:%M:%S", &tm);
        std::fprintf(f, "%s  %s: %s\n", when, name.c_str(), text.c_str());
        std::fclose(f);
    }
}

// ---- 0.9.25: fin de set ----
constexpr double kEndsetSeconds = 10.0;

unsigned char endset_next_ft(unsigned char ft, int dir) {
    static const unsigned char order[] = {3, 5, 10, 0};
    int i = 0;
    while (i < 4 && order[i] != ft) ++i;
    if (i == 4) i = 1;
    return order[(i + (dir > 0 ? 1 : 3)) % 4];
}

void endset_restart_clock() {
    // El invitado espera la decision del anfitrion un poco mas: si no llega, se termina igual.
    N.es_deadline_us = now_us() + (kEndsetSeconds + (N.player == 1 ? 4.0 : 0.0)) * 1e6;
}

// El rival cambio de formato (otra propuesta): se adopta y cada uno vuelve a confirmar.
void endset_peer(unsigned char ft, unsigned char seq) {
    const bool fresh = !N.es_peer_seen || seq != N.es_peer_seq;
    N.es_peer_seen = true;
    N.es_peer_seq = seq;
    N.es_peer_ft = ft;
    if (!fresh || N.es_final || ft == N.es_ft || seq == 0) return;
    N.es_ft = ft;
    if (N.es_choice == 1) N.es_choice = 0;
    N.es_proposer = 2;
    endset_restart_clock();
    netlog("kofxi red: fin de set: el rival propone %s\n", ft ? ("FT" + std::to_string(ft)).c_str() : "CASUAL");
}

void endset_send() {
    if (!N.base || N.solo) return;
    const std::uint32_t f = static_cast<std::uint32_t>(N.ns_frame);  // 0.9.26: cuadro del set nuevo (-1: relanzar)
    const unsigned char pkt[15] = {static_cast<unsigned char>(kControlMagic[0]), static_cast<unsigned char>(kControlMagic[1]),
                                   static_cast<unsigned char>(kControlMagic[2]), static_cast<unsigned char>(kControlMagic[3]),
                                   'V', N.es_round, N.es_choice, N.es_ft, N.es_seq,
                                   static_cast<unsigned char>(N.player == 0 ? N.es_final : 0), N.es_final_ft,
                                   static_cast<unsigned char>(f), static_cast<unsigned char>(f >> 8),
                                   static_cast<unsigned char>(f >> 16), static_cast<unsigned char>(f >> 24)};
    for (int i = 0; i < (pkt[9] ? 3 : 1); ++i) base_send_peer(reinterpret_cast<const char*>(pkt), sizeof pkt);
    N.es_sent_us = now_us();
}

// Decision tomada (anfitrion) o recibida (invitado): queda el resultado para el juego.
void endset_conclude() {
    if (N.es_result) return;
    N.es_result = N.es_final == 1 ? 1 : 2;
    if (N.es_result == 1) {
        netlog("kofxi red: fin de set: NEW SET %s\n", N.es_final_ft ? ("FT" + std::to_string(N.es_final_ft)).c_str() : "CASUAL");
        if (N.ns_frame >= 0) {  // 0.9.26: en esta misma sesion, en el cuadro ns_frame
            netlog("kofxi red: fin de set: el set nuevo empieza en el cuadro %d, en esta sesion\n", N.ns_frame);
        } else {
            // Camino anterior: el juego se detiene (motivo 5) y el set nuevo empieza en una sesion nueva desde la
            // seleccion de personajes (vuelve a la sala con la clave de esta sesion, como la reconexion).
            netlog("kofxi red: fin de set: el set nuevo va por una sesion nueva (relanzar)\n");
            N.remote_gone = true;
            N.remote_reason = 5;
            N.unstable = false;
        }
    } else {
        static const char* const why[] = {"", "salio este jugador", "salio el rival", "sin confirmar a tiempo", "se corto la conexion"};
        netlog("kofxi red: fin de set: se termina la sesion (%s)\n", why[std::min<unsigned>(N.es_why, 4)]);
        // Como si el rival se hubiera ido, pero con su propio motivo: sin reconexion y con el aviso de SET OVER.
        N.remote_gone = true;
        N.remote_reason = 4;
        N.unstable = false;
    }
}

void endset_open(int winner, const unsigned score[2], unsigned ft) {
    N.es_open = true;
    N.ns_frame = -1;  // 0.9.26
    N.ns_done = false;
    N.es_round = static_cast<unsigned char>(N.sets[0] + N.sets[1]);
    N.es_choice = 0;
    N.es_ft = static_cast<unsigned char>(ft);
    N.es_seq = 0;
    N.es_proposer = 0;
    N.es_final = N.es_final_ft = N.es_why = 0;
    N.es_result = 0;
    N.es_winner = winner;
    N.es_score[0] = score[0];
    N.es_score[1] = score[1];
    N.es_set_ft = ft;
    N.es_hist = N.set_hist;
    N.set_hist.clear();
    endset_restart_clock();
    // Lo que el rival ya mando para esta ronda (se abrio antes de su lado).
    if (N.es_peer_round == N.es_round) {
        N.es_peer_seen = false;
        endset_peer(N.es_peer_ft, N.es_peer_seq);
    } else {
        N.es_peer_choice = 0;
        N.es_peer_seen = false;
    }
    netlog("kofxi red: fin de set: FT%u %u - %u, NEW SET o LEAVE (%.0f s)\n", ft, score[0], score[1], kEndsetSeconds);
}

void endset_pump() {
    if (!N.es_open || N.es_result) {
        // El anfitrion sigue mandando la decision un momento, por si se pierde.
        if (N.es_open && N.player == 0 && N.es_final && now_us() < N.es_final_until_us && now_us() - N.es_sent_us > 100000.0)
            endset_send();
        return;
    }
    const double now = now_us();
    if (N.remote_gone && !N.es_final) {  // se corto mientras se elegia: no hay revancha posible
        N.es_final = 2;
        N.es_why = 4;
        endset_conclude();
        return;
    }
    if (N.player == 0 && !N.es_final) {  // decide el anfitrion
        const bool peer_here = N.es_peer_round == N.es_round;
        const unsigned char peer_choice = peer_here ? N.es_peer_choice : 0;
        if (N.es_choice == 2 || peer_choice == 2) {
            N.es_final = 2;
            N.es_why = N.es_choice == 2 ? 1 : 2;
        } else if (N.es_choice == 1 && peer_choice == 1 && peer_here && N.es_peer_ft == N.es_ft) {
            N.es_final = 1;
            N.es_final_ft = N.es_ft;
            // 0.9.26: unos 2 s por delante: le da tiempo al invitado de saberlo antes de simular ese cuadro.
            N.ns_frame = N.ns_payload.empty() || std::getenv("KOFXI_NET_NEWSET_RELAUNCH") ? -1 : N.last_adv_frame + 120;
        } else if (now > N.es_deadline_us) {
            N.es_final = 2;
            N.es_why = 3;
        }
        if (N.es_final) {
            N.es_final_until_us = now + 1500000.0;
            endset_send();
            endset_conclude();
            return;
        }
    } else if (N.player == 1 && !N.es_final && now > N.es_deadline_us) {  // el anfitrion no contesto
        N.es_final = 2;
        N.es_why = N.es_choice == 2 ? 1 : 3;
        endset_conclude();
        return;
    }
    if (now - N.es_sent_us > 200000.0) endset_send();
}

void handle_control(const unsigned char* d, unsigned len) {
    if (len < 6) return;
    if (d[4] == 'T') {  // 0.9.20: linea de chat: KXC1 'T' seq len texto
        if (len < 7 || len < 7u + d[6]) return;
        send_control('A', d[5]);  // siempre se confirma: la confirmacion anterior pudo perderse
        if (N.chat_seen_any && N.chat_seen == d[5]) return;
        N.chat_seen_any = true;
        N.chat_seen = d[5];
        const std::string text = chat_clean(d + 7, d[6]);
        if (!text.empty()) {
            N.chat_new.push_back({1 - N.player, N.peer_name, text});
            chat_log(!N.peer_name.empty() ? N.peer_name : (N.player == 0 ? "P2" : "P1"), text);
        }
        N.peer_chat_state &= ~1u;  // el que manda ya no esta escribiendo
        return;
    }
    if (d[4] == 'L') {  // 0.9.26: el invitado no alcanzo el cuadro del set nuevo: los dos por el camino anterior
        if (N.es_result == 1 && !N.remote_gone) {
            netlog("kofxi red: fin de set: el rival no alcanzo el cuadro %d: se relanza\n", N.ns_frame);
            N.ns_frame = -1;
            N.remote_gone = true;
            N.remote_reason = 5;
            N.unstable = false;
        }
        return;
    }
    if (d[4] == 'V') {  // 0.9.25: fin de set: KXC1 'V' ronda eleccion formato seq final formato_final
        if (len < 11) return;
        N.es_peer_round = d[5];
        N.es_peer_choice = d[6];
        if (!N.es_open || d[5] != N.es_round) {  // todavia no se abrio de este lado: se guarda para cuando se abra
            N.es_peer_ft = d[7];
            N.es_peer_seq = d[8];
            N.es_peer_seen = false;
            return;
        }
        endset_peer(d[7], d[8]);
        if (N.player == 1 && d[9] && !N.es_final) {  // el invitado sigue la decision del anfitrion
            N.es_final = d[9];
            N.es_final_ft = d[10];
            if (N.es_final == 1) {  // 0.9.26: el cuadro del set nuevo; tarde o sin foto: los dos relanzan
                std::int32_t f = -1;
                if (len >= 15) f = static_cast<std::int32_t>(d[11] | d[12] << 8 | d[13] << 16 | static_cast<std::uint32_t>(d[14]) << 24);
                if (f >= 0 && (N.ns_payload.empty() || N.last_adv_frame + 10 >= f)) {
                    netlog("kofxi red: fin de set: el cuadro %d llego tarde (aqui %d) o falta la foto: se relanza\n", f,
                           N.last_adv_frame);
                    for (int i = 0; i < 3; ++i) send_control('L', 0);
                    f = -1;
                }
                N.ns_frame = f;
            }
            if (N.es_final == 2 && !N.es_why) N.es_why = N.es_choice == 2 ? 1 : N.es_peer_choice == 2 ? 2 : 3;
            endset_conclude();
        }
        return;
    }
    if (d[4] == 'S') {  // 0.9.24: estado del chat del rival
        N.peer_chat_state = d[5];
        N.peer_chat_state_us = now_us();
        return;
    }
    if (d[4] == 'A') {
        if (!N.chat_out.empty() && d[5] == N.chat_seq) {
            N.chat_out.pop_front();
            ++N.chat_seq;
            N.chat_tries = 0;
            N.chat_sent_us = 0;
        }
        return;
    }
    if (d[4] == 'D') {
        // El rival cambio el retraso de su control (fase 10.3). Solo informativo: GekkoNet ya recibe sus
        // entradas marcadas con el cuadro en que se aplican.
        if (N.rival_delay != d[5]) {
            N.rival_delay = d[5];
            netlog("kofxi red: cuadro %llu: el rival cambio su retraso a %u\n", (unsigned long long)N.new_frames,
                   N.rival_delay);
        }
        return;
    }
    if (d[4] != static_cast<unsigned char>(kControlBye)) return;
    if (N.remote_gone) return;
    N.remote_reason = d[5] == 1 ? 2 : 3;
    N.remote_gone = true;
    N.unstable = false;
    netlog("kofxi red: el rival %s (aviso de despedida, cuadro %llu)\n",
           N.remote_reason == 2 ? "salio de la partida" : "cerro el juego", (unsigned long long)N.new_frames);
}

GekkoNetResult** sim_receive(int* length) {
    if (N.sim) sim_flush();
    GekkoNetResult** r = N.base->receive_data(length);
    int kept = 0;
    for (int i = 0; r && i < *length; ++i) {
        GekkoNetResult* res = r[i];
        const auto* d = static_cast<const unsigned char*>(res->data);
        if (N.chan.on() && is_peer(res->addr.data, res->addr.size)) {
            // Del rival solo vale lo cifrado con la clave de la sesion: lo demas se descarta.
            const unsigned raw_len = res->data_len;
            if (N.chan.open(d, raw_len, N.open_buf)) {
                std::memcpy(res->data, N.open_buf.data(), N.open_buf.size());
                res->data_len = static_cast<unsigned>(N.open_buf.size());
                N.bytes_received += raw_len - res->data_len;  // el resto se cuenta abajo
            } else {
                const std::uint64_t bad = N.chan.rejected() + N.chan.replayed();
                if (bad == 1 || bad == 100 || bad == 10000)
                    netlog("kofxi red: %llu paquetes de la direccion del rival descartados (no son de la sesion: "
                           "%llu sin la clave o danados, %llu repetidos)\n",
                           (unsigned long long)bad, (unsigned long long)N.chan.rejected(),
                           (unsigned long long)N.chan.replayed());
                N.base->free_data(res->addr.data);
                N.base->free_data(res->data);
                N.base->free_data(res);
                continue;
            }
        }
        const bool spectator = kofxi_spect_host_packet(res->addr.data, res->addr.size, d, res->data_len);
        if (spectator || (res->data_len >= 6 && std::memcmp(d, kControlMagic, 4) == 0)) {
            if (!spectator) handle_control(d, res->data_len);
            N.base->free_data(res->addr.data);
            N.base->free_data(res->data);
            N.base->free_data(res);
            continue;
        }
        N.bytes_received += res->data_len;
        r[kept++] = res;
    }
    if (r && *length > 0) N.last_rx_us = now_us();
    if (r) *length = kept;
    // 0.9.17: hueco entre paquetes del rival. Solo cuenta si este PC estuvo escuchando todo ese rato (si un
    // cuadro largo de este PC lo tuvo ocupado, el silencio no es del rival) y en plena pelea.
    const double now = now_us();
    if (r && kept > 0) {
        if (N.started && !N.remote_gone && N.live_fight && N.prev_peer_rx_us > 0 && now - N.last_poll_us < 25000.0) {
            const double gap = now - N.prev_peer_rx_us;
            if (gap >= 3 * 16667.0) {
                ++N.input_gaps;
                N.longest_gap_us = std::max(N.longest_gap_us, gap);
            }
        }
        N.prev_peer_rx_us = now;
    }
    N.last_poll_us = now;
    return r;
}

void send_control(char type, unsigned char value) {
    if (!N.base || N.solo) return;
    const char pkt[6] = {kControlMagic[0], kControlMagic[1], kControlMagic[2], kControlMagic[3], type,
                         static_cast<char>(value)};
    for (int i = 0; i < (type == 'A' ? 1 : 3); ++i) base_send_peer(pkt, sizeof pkt);  // UDP: tres veces por si se pierde uno
}

// Chat: la primera linea de la cola sale cada 0,2 s hasta que el rival la confirma (o 50 intentos: 10 s).
void chat_pump() {
    if (N.chat_out.empty() || !N.base || N.solo || N.remote_gone) return;
    const double now = now_us();
    if (N.chat_sent_us > 0 && now - N.chat_sent_us < 200000.0) return;
    if (N.chat_tries >= 50) {
        N.chat_new.push_back({-1, "", "NOT DELIVERED: " + N.chat_out.front()});  // 0.9.24
        netlog("kofxi red: chat: no llego \"%s\" tras 50 intentos\n", N.chat_out.front().c_str());
        N.chat_out.pop_front();
        ++N.chat_seq;
        N.chat_tries = 0;
        N.chat_sent_us = 0;
        return;
    }
    const std::string& t = N.chat_out.front();
    char pkt[7 + kKofxiChatMax];
    std::memcpy(pkt, kControlMagic, 4);
    pkt[4] = 'T';
    pkt[5] = static_cast<char>(N.chat_seq);
    pkt[6] = static_cast<char>(t.size());
    std::memcpy(pkt + 7, t.data(), t.size());
    base_send_peer(pkt, 7 + t.size());
    N.chat_sent_us = now;
    ++N.chat_tries;
}

// Cuadros sin datos del rival: aviso a los 0,75 s, cuenta regresiva hasta la desconexion automatica
// de GekkoNet, y aviso de recuperacion si vuelven a llegar.
void update_link() {
    endset_pump();  // 0.9.25: tambien con el rival ido (cierra la votacion)
    if (!N.started || N.remote_gone || N.last_rx_us <= 0) return;
    chat_pump();
    {   // 0.9.24: estado del chat, al cambiar y cada segundo; el del rival vence a los 3 s sin noticias.
        const double t = now_us();
        if (N.chat_state_sent_us <= 0 || t - N.chat_state_sent_us > 1000000.0) {
            send_control('S', N.chat_state);
            N.chat_state_sent_us = t;
        }
        if (N.peer_chat_state_us > 0 && t - N.peer_chat_state_us > 3000000.0) N.peer_chat_state &= ~1u;
    }
    const double now = now_us();
    if (now - N.last_ns_us > 250000.0) {
        gekko_network_stats(N.sess, 1 - N.player, &N.last_ns);
        N.have_ns = true;
        N.last_ns_us = now;
        if (N.last_ns.last_ping > 0) {
            N.pings.emplace_back(now, static_cast<double>(N.last_ns.last_ping));
            while (!N.pings.empty() && now - N.pings.front().first > 16e6) N.pings.pop_front();
        }
    }
    // Si ESTE PC estuvo ocupado (un cuadro largo al cargar la seleccion o una pelea), no estuvo
    // escuchando: ese rato no cuenta como silencio del rival. Antes salia "inestable/recuperada"
    // al meter moneda y pulsar START (etapa 3c).
    static double last_check = 0;
    if (last_check > 0 && now - last_check > 200000.0) N.last_rx_us = std::max(N.last_rx_us, now - 100000.0);
    last_check = now;
    const double silent = now - N.last_rx_us;
    // 1.2 s: un tiron de carga del otro PC no alcanza a mostrar el aviso; una caida real si.
    if (!N.unstable && silent > 1200000.0) {
        N.unstable = true;
        N.unstable_since_us = N.last_rx_us;
        ++N.unstable_events;
        netlog("kofxi red: conexion inestable: sin datos del rival desde hace %.1f s (cuadro %llu)\n", silent / 1e6,
               (unsigned long long)N.new_frames);
    } else if (N.unstable && silent < 250000.0) {
        N.unstable = false;
        N.recovered_at_us = now;
        netlog("kofxi red: conexion recuperada tras %.1f s sin datos\n", (now - N.unstable_since_us) / 1e6);
    }
}

void sim_free(void* p) { N.base->free_data(p); }

// Durante el arranque hasta la seleccion (fase 10.2): el puerto ya queda abierto y cada medio segundo
// sale un aviso al rival. Por internet, los routers olvidan en 20-60 s el camino que abrio la sala si
// no pasa nada por el; asi sigue abierto hasta que empieza la sesion. Lo que llegue mientras tanto se
// descarta (GekkoNet repite sus mensajes de conexion cuando empieza).
void keepalive_tick() {
    if (N.solo || N.sim) return;
    if (!N.base) {
        N.base = kofxi_udp_adapter(N.port);
        if (!N.base) return;
    }
    static double last_us = 0;
    const double now = now_us();
    if (now - last_us < 500000.0) return;
    last_us = now;
    const char pkt[6] = {kControlMagic[0], kControlMagic[1], kControlMagic[2], kControlMagic[3], 'K', 0};
    base_send_peer(pkt, sizeof pkt);
    int n = 0;
    GekkoNetResult** r = N.base->receive_data(&n);
    for (int i = 0; r && i < n; ++i) {
        N.base->free_data(r[i]->addr.data);
        N.base->free_data(r[i]->data);
        N.base->free_data(r[i]);
    }
}

void parse_kv(const char* s, const std::function<void(const std::string&, const std::string&)>& fn) {
    std::string all = s;
    std::size_t at = 0;
    while (at <= all.size()) {
        std::size_t comma = all.find(',', at);
        if (comma == std::string::npos) comma = all.size();
        const std::string one = all.substr(at, comma - at);
        const std::size_t eq = one.find('=');
        if (!one.empty()) fn(eq == std::string::npos ? one : one.substr(0, eq),
                             eq == std::string::npos ? std::string() : one.substr(eq + 1));
        at = comma + 1;
    }
}

void init() {
    N.init = true;
    const char* e = std::getenv("KOFXI_NET");
    if (!e || !*e) return;
    N.on = true;
    g_kofxi_net_inputs_on = true;
    std::string key_hex;
    parse_kv(e, [&key_hex](const std::string& k, const std::string& v) {
        if (k == "solo") N.solo = true;
        else if (k == "prefix") N.prefix = v.empty() || v != "0";
        else if (k == "test") N.test = true;
        else if (k == "replay") N.replay_path = v;
        else if (k == "port") N.port = static_cast<unsigned short>(std::atoi(v.c_str()));
        else if (k == "peer") N.peer = v;
        else if (k == "me") N.my_name = v.substr(0, 24);
        else if (k == "them") N.peer_name = v.substr(0, 24);
        else if (k == "player") N.player = std::atoi(v.c_str()) ? 1 : 0;
        else if (k == "delay") {
            N.delay = static_cast<unsigned>(std::clamp(std::atoi(v.c_str()), 0, 10));
            N.rival_delay = N.delay;  // los dos empiezan con el que eligio el anfitrion
        }
        else if (k == "window") N.window = static_cast<unsigned>(std::clamp(std::atoi(v.c_str()), 1, 12));
        else if (k == "timeout") N.timeout_s = static_cast<unsigned>(std::max(1, std::atoi(v.c_str())));
        else if (k == "skey") N.state_key = std::strtoull(v.c_str(), nullptr, 16);
        else if (k == "state") N.state_want = std::strtoull(v.c_str(), nullptr, 16);
        else if (k == "sfile") N.state_file = v;
        else if (k == "fp") N.fingerprint = v;
        else if (k == "mcode") N.match_code = v;
        else if (k == "mtok") N.match_token = v;
        else if (k == "key") { key_hex = v; N.key_hex = v; }  // N.key_hex: para la reconexion (0.9.22)
        else if (k == "carry") {  // 0.9.22: wins0.wins1.set0.set1.sets0.sets1.racha0.racha1 de la sesion cortada
            unsigned n[9] = {};
            const int got = std::sscanf(v.c_str(), "%u.%u.%u.%u.%u.%u.%u.%u.%u", &n[0], &n[1], &n[2], &n[3], &n[4], &n[5],
                                        &n[6], &n[7], &n[8]);
            if (got == 9) N.set_id = n[8];  // 0.9.25: el set que seguia (0: uno nuevo)
            if (got >= 8)
                for (int i = 0; i < 2; ++i) {
                    N.wins[i] = std::min(n[i], 9999u);
                    N.set_wins[i] = std::min(n[2 + i], 99u);
                    N.sets[i] = std::min(n[4 + i], 999u);
                    N.streak[i] = std::min(n[6 + i], 9999u);
                }
        }
        else if (k == "ft") { const int n = std::atoi(v.c_str()); N.ft = n == 3 || n == 5 || n == 10 ? static_cast<unsigned>(n) : 0u; }
        else if (k == "adapt") N.adapt_max = static_cast<unsigned>(std::clamp(std::atoi(v.c_str()), 0, 6));
    });
    N.adapt_on = N.adapt_max > 0;
    if (!key_hex.empty()) {
        std::uint8_t key[32];
        if (kofxi_crypt_unhex(key_hex, key, sizeof key)) N.chan.set(key, N.player == 0);
        kofxi_crypt_wipe(key, sizeof key);
        kofxi_crypt_wipe(key_hex.data(), key_hex.size());
    }
    N.prefix_active = N.prefix;
    g_stamp = stamp_now();
    if (!N.solo) {
        std::error_code ec;
        std::filesystem::create_directories("logs/red", ec);
        prune_session_logs(20);
        const std::string path = "logs/red/sesion-" + g_stamp + "-j" + std::to_string(N.player + 1) + ".log";
        g_netlog = std::fopen(path.c_str(), "w");
    }
    if (!N.replay_path.empty()) {
        if (std::FILE* f = std::fopen(N.replay_path.c_str(), "r")) {
            char line[256];
            while (std::fgets(line, sizeof line, f)) {
                unsigned long long fr = 0;
                unsigned a = 0, b = 0;
                if (line[0] == '#' || std::sscanf(line, "%llu %x %x", &fr, &a, &b) != 3) continue;
                if (N.replay.size() <= fr) N.replay.resize(fr + 1, 0xFFFFFFFFu);
                N.replay[fr] = (a & 0xFFFFu) | (b & 0xFFFFu) << 16;
            }
            std::fclose(f);
            netlog("kofxi red: repeticion de %s: %zu cuadros\n", N.replay_path.c_str(), N.replay.size());
        } else {
            netlog("kofxi red: ERROR no se pudo abrir la repeticion %s\n", N.replay_path.c_str());
        }
    }
    if (N.solo)
        netlog("kofxi red: modo solo (entradas en el punto de cuadro, retraso %u, sin red)%s%s\n",
                     N.delay, N.prefix ? ", arranque hasta la seleccion" : "", N.test ? ", entradas de prueba" : "");
    else
    {
        // La clave del servidor de partidas (mtok) y la de la partida (key) no van al registro.
        std::string shown = e;
        for (const char* hide : {",mtok=", ",key="}) {
            const std::size_t at = shown.find(hide);
            if (at == std::string::npos) continue;
            const std::size_t end = shown.find(',', at + 1);
            shown.erase(at, end == std::string::npos ? std::string::npos : end - at);
        }
        netlog("kofxi red: configuracion: %s\n", shown.c_str());
        netlog("kofxi red: %s\n", N.chan.on() ? "partida cifrada (X25519 + XChaCha20-Poly1305, clave nueva en cada sesion)"
                                            : "partida SIN cifrar (no hay clave: prueba sin sala)");
    }
    {
        const char* fl = std::getenv("KOFXI_NET_FLASH");
        const char* sd = std::getenv("KOFXI_SAVE_DIR");
        netlog("kofxi red: partidas guardadas: carpeta %s, flash de consola %s\n",
               sd && *sd ? sd : "(defecto)", fl && *fl ? fl : "(desconocida)");
    }
    N.prefix_t0 = now_us();
}

// Crea la sesion de GekkoNet (al empezar, o al terminar el arranque hasta la seleccion).
void start_session() {
    N.session_ready = true;
    if (N.solo) return;
    if (const char* s = std::getenv("KOFXI_NET_SIM"); s && *s) {
        N.sim = true;
        parse_kv(s, [](const std::string& k, const std::string& v) {
            if (k == "lat") N.lat_ms = static_cast<unsigned>(std::atoi(v.c_str()));
            else if (k == "jitter") N.jitter_ms = static_cast<unsigned>(std::atoi(v.c_str()));
            else if (k == "loss") N.loss = std::atof(v.c_str());
        });
    }
    N.ring = N.window + 3;
    N.slot_frame.assign(N.ring, kNoFrame);
    if (!gekko_create(&N.sess, GekkoGameSession)) fatal("no se pudo crear la sesion");
    GekkoConfig cfg{};
    cfg.num_players = 2;
    cfg.max_spectators = 0;
    cfg.max_input_prediction_window = static_cast<unsigned char>(N.window);
    cfg.input_size = sizeof(std::uint16_t);
    cfg.state_size = 16;
    cfg.limited_saving = false;
    // Deteccion de desincronizacion: cada 2 segundos se compara un resumen de la memoria principal
    // (un dieciseisavo distinto cada vez, ver state_checksum).
    cfg.desync_detection = true;
    gekko_start(N.sess, &cfg);
    if (!N.base) N.base = kofxi_udp_adapter(N.port);  // IPv4 e IPv6 (fase 10.2)
    if (!N.base) fatal("no se pudo abrir el puerto UDP");
    // Siempre con el envoltorio: cuenta los bytes y, si se pide, simula la red.
    N.sim_adapter.send_data = sim_send;
    N.sim_adapter.receive_data = sim_receive;
    N.sim_adapter.free_data = sim_free;
    gekko_net_adapter_set(N.sess, &N.sim_adapter);
    for (int i = 0; i < 2; ++i) {
        if (i == N.player) {
            gekko_add_actor(N.sess, GekkoLocalPlayer, nullptr);
        } else {
            GekkoNetAddress a{N.peer.data(), static_cast<unsigned>(N.peer.size())};
            gekko_add_actor(N.sess, GekkoRemotePlayer, &a);
        }
    }
    gekko_set_local_delay(N.sess, N.player, static_cast<unsigned char>(N.delay));
    gekko_set_input_prediction_window(N.sess, static_cast<unsigned char>(N.window));
    // Espectadores (9.9.2): se conectan al anfitrion por este mismo puerto.
    if (N.player == 0 && !N.solo) {
        KofxiSpectHostSource src;
        // Un cuadro ya no cambia cuando quedo atras de lo que puede corregir un rollback (ventana mas los
        // retrasos de los dos controles), con margen.
        src.confirmed = [] {
            const long long tail = static_cast<long long>(N.window) + std::max(N.delay, N.rival_delay) + 6;
            return static_cast<int>(static_cast<long long>(N.new_frames) - 1 - tail);
        };
        src.frame = [](int f, std::uint32_t& in, std::uint32_t& hash) {
            const auto i = static_cast<std::size_t>(f);
            if (f < 0 || i >= N.rec_set.size() || !N.rec_set[i]) return false;
            in = N.rec[i];
            hash = i < N.trace_set.size() && N.trace_set[i] ? N.trace[i] : 0u;
            return true;
        };
        src.trace_now = [](int f) -> std::uint32_t {
            const auto i = static_cast<std::size_t>(f);
            return f >= 0 && i < N.trace_set.size() && N.trace_set[i] ? N.trace[i] : 0u;
        };
        src.link = [](double& ping_ms, double& silent_s) {
            ping_ms = 0;
            silent_s = N.last_rx_us > 0 ? (now_us() - N.last_rx_us) / 1e6 : 0.0;
            if (!N.sess || !N.started) return;
            GekkoNetworkStats ns{};
            gekko_network_stats(N.sess, 1 - N.player, &ns);
            ping_ms = ns.last_ping;
        };
        kofxi_spect_host_init(N.base, N.fingerprint, N.my_name, N.peer_name, std::move(src));
        // Por internet (etapa 2): el codigo de la sala sigue abierto para que entren por codigo.
        if (!N.match_code.empty()) kofxi_net_watch_beacon_start(N.match_code, N.match_token);
    }
    // Desconexion automatica a los 12 s (9.9.2; antes 6) sin datos (el aviso de conexion inestable sale a los 0,75 s).
    gekko_set_disconnect_timeout(N.sess, N.disconnect_ms);
    netlog(
                 "kofxi red: jugador %d (%s), puerto %u, rival %s (%s), retraso %u, rollback hasta %u cuadros%s\n",
                 N.player + 1, N.my_name.empty() ? "sin nombre" : N.my_name.c_str(), N.port,
                 N.peer_name.empty() ? "sin nombre" : N.peer_name.c_str(), N.peer.c_str(), N.delay, N.window,
                 N.sim ? "" : "");
    if (N.sim)
        netlog("kofxi red: red simulada: %u ms (+0..%u), perdida %.1f%%\n", N.lat_ms,
                     N.jitter_ms, N.loss);
    N.wait_t0 = now_us();
}

void session_events() {
    int n = 0;
    GekkoSessionEvent** evs = gekko_session_events(N.sess, &n);
    for (int i = 0; i < n; ++i) {
        const GekkoSessionEvent* e = evs[i];
        switch (e->type) {
            case GekkoPlayerConnected:
                netlog("kofxi red: jugador %d conectado\n", e->data.connected.handle + 1);
                break;
            case GekkoPlayerDisconnected:
                netlog("kofxi red: jugador %d desconectado (cuadro %llu)\n",
                             e->data.disconnected.handle + 1, (unsigned long long)N.new_frames);
                if (e->data.disconnected.handle != N.player) {
                    if (!N.remote_gone && N.remote_reason == 0) N.remote_reason = 1;  // sin despedida: se corto
                    N.remote_gone = true;
                    N.unstable = false;
                }
                break;
            case GekkoSessionStarted:
                N.started = true;
                N.started_at_us = now_us();
                N.last_rx_us = N.started_at_us;
                // 0.9.17: cada lado puede partir con otro retraso (fijo propio o automatico): se avisa al rival.
                send_control('D', static_cast<unsigned char>(N.delay));
                netlog("kofxi red: sesion iniciada tras %.1f s de espera\n",
                             (N.started_at_us - N.wait_t0) / 1e6);
                break;
            case GekkoDesyncDetected:
                if (!N.desync)
                    netlog("kofxi red: DESINCRONIZACION en el cuadro %d (resumen local %08x, rival %08x)\n",
                                 e->data.desynced.frame, e->data.desynced.local_checksum,
                                 e->data.desynced.remote_checksum);
                if (!N.desync) {
                    write_inputs("al detectar la desincronizacion");
                    write_trace("al detectar la desincronizacion");
                }
                N.desync = true;
                N.desync_frame = static_cast<unsigned long long>(e->data.desynced.frame);
                ++N.desyncs;
                break;
            default:
                break;
        }
    }
}

void stall() {
    const double t0 = now_us();
    update_link();
    ++N.stalls;
    N.last_stall_us = t0;
    if (N.started && N.stall_run_t0 <= 0) N.stall_run_t0 = t0;
    N.pending_flags |= 1u;  // espero a la red antes de este cuadro
    if (!N.started && t0 - N.wait_t0 > N.timeout_s * 1e6) fatal("el rival no se conecto a tiempo");
    // La ventana sigue viva: se presenta unas 60 veces por segundo mientras se espera.
    if (N.host_wait && t0 - N.last_present_us > 15000) {
        N.last_present_us = t0;
        N.host_wait();
    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    N.stall_us += now_us() - t0;
}

// El rival ya no esta: el juego queda congelado (la ventana, el menu F2 y el aviso siguen vivos)
// hasta que el jugador vuelve a jugar solo, sale o cierra la ventana.
void frozen_wait() {
    const double t0 = now_us();
    endset_pump();  // 0.9.25: el anfitrion repite la decision del fin de set aunque el juego este detenido
    if (N.host_wait && t0 - N.last_present_us > 15000) {
        N.last_present_us = t0;
        N.host_wait();
    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    N.frozen_us += now_us() - t0;
}

unsigned slot_of(int frame) { return static_cast<unsigned>((static_cast<long long>(frame) + 1) % N.ring); }

// 0.9.26: bit 15 de la entrada en la red (como viaja: 1 = pulsado): BACK TO SELECT del anfitrion. El juego no lo ve.
constexpr std::uint16_t kBackSelectBit = 0x8000u;

void apply_inputs(const unsigned char* in, unsigned len) {
    // En la red viajan invertidas (1 = pulsado): la prediccion inicial de GekkoNet es todo cero.
    for (int p = 0; p < 2; ++p) {
        std::uint16_t v = 0;
        if (len >= static_cast<unsigned>(2 * (p + 1))) std::memcpy(&v, in + 2 * p, 2);
        v = static_cast<std::uint16_t>(v & ~kBackSelectBit);
        g_kofxi_net_inputs[p] = static_cast<std::uint16_t>(~v);
    }
}

// Resumen para la deteccion de desincronizacion: cada 120 cuadros, 1 MB de los 16 MB de la memoria
// principal (las paginas de 4 KB cuyo numero cae en el dieciseisavo que toca), asi cuesta poco y en
// 32 segundos se recorre todo. El resto de los cuadros devuelve 0 (los dos lados igual).
std::uint32_t ram_set_hash(dream::System& sys, int frame, unsigned k);
}  // namespace
std::uint32_t (*g_kofxi_net_checksum_hook)(int frame) = nullptr;
namespace {

std::uint32_t state_checksum(dream::System& sys, int frame) {
    if (frame < 0 || frame % 120 != 0) return 0;
    if (g_kofxi_net_checksum_hook) return g_kofxi_net_checksum_hook(frame);
    static const bool off = std::getenv("KOFXI_NET_NO_CHECKSUM") != nullptr;  // banco de prueba sin juego
    if (off) return 0;
    ++N.checksums;
    return ram_set_hash(sys, frame, static_cast<unsigned>(frame / 120) % 16u);
}

// Un dieciseisavo de la memoria principal (paginas de 4 KB numero k, k+16, ...), 32 bits.
std::uint32_t ram_set_hash(dream::System& sys, int frame, unsigned k) {
    const unsigned char* ram = sys.memory.ram();
    std::uint64_t h = 0x9E3779B97F4A7C15ull ^ static_cast<std::uint64_t>(frame);
    constexpr std::size_t kPage = 4096, kPages = 16u * 1024u * 1024u / kPage;
    for (std::size_t p = k; p < kPages; p += 16) {
        const unsigned char* q = ram + p * kPage;
        for (std::size_t i = 0; i < kPage; i += 8) {
            std::uint64_t v;
            std::memcpy(&v, q + i, 8);
            h = (h ^ v) * 0x100000001B3ull;
        }
        h ^= h >> 31;
    }
    const auto r = static_cast<std::uint32_t>(h ^ (h >> 32));
    return r ? r : 1u;
}

// Rastro de diagnostico (fase 9.3d): por cada cuadro de la sesion, el resumen de un dieciseisavo
// de la memoria (el que toca a ese cuadro) y marcas de lo que paso en este PC antes de simularlo.
// La repeticion sin red escribe el mismo rastro: comparando se ve en que cuadro y en que PC se
// separo el juego, y que estaba pasando ahi.
void trace_put(dream::System& sys, int frame) {
    static const bool off = std::getenv("KOFXI_NET_NO_CHECKSUM") != nullptr;
    if (off || frame < 0) return;
    const auto i = static_cast<std::size_t>(frame);
    if (N.trace.size() <= i) {
        N.trace.resize(i + 1 + 4096, 0);
        N.trace_flags.resize(N.trace.size(), 0);
        N.trace_set.resize(N.trace.size(), false);
    }
    N.trace[i] = ram_set_hash(sys, frame, static_cast<unsigned>(frame) % 16u);
    N.trace_flags[i] = N.cur_flags;
    N.trace_set[i] = true;
}

// Repeticiones (fase 11): entrega las entradas confirmadas y las huellas de [from, to] de la pelea
// que se grabo.
void replay_finish(int from, int to) {
    if (from < 0 || to < from) {
        kofxi_replay_net_finish({}, {});
        return;
    }
    std::vector<std::uint32_t> inputs, traces;
    inputs.reserve(static_cast<std::size_t>(to - from + 1));
    traces.reserve(inputs.capacity());
    for (int f = from; f <= to; ++f) {
        const auto i = static_cast<std::size_t>(f);
        inputs.push_back(i < N.rec_set.size() && N.rec_set[i] ? N.rec[i] : 0xFFFFFFFFu);
        traces.push_back(i < N.trace_set.size() && N.trace_set[i] ? N.trace[i] : 0u);
    }
    const auto b = static_cast<std::size_t>(from > 0 ? from - 1 : 0);
    const std::uint32_t start = from > 0 && b < N.trace_set.size() && N.trace_set[b] ? N.trace[b] : 0u;
    kofxi_replay_net_finish(inputs, traces, start);
}

}  // namespace

// 0.9.17: retraso del control propio segun el ping de los ultimos 16 s: la mitad del ping del medio mas lo que
// suele apartarse de el (desviacion mediana) y 4 ms de margen, en cuadros, entre 1 y el tope (6 con AUTO, 2 con
// AUTO LOW). Sube de inmediato; baja solo si dos ajustes seguidos lo piden (cada cambio repite o descarta
// algunas entradas propias, por eso solo se hace al empezar la pelea y en los KO).
static unsigned adapt_want() {
    std::vector<double> v;
    for (const auto& p : N.pings) v.push_back(p.second);
    if (v.size() < 8) return N.delay;
    std::sort(v.begin(), v.end());
    const double med = v[v.size() / 2];
    std::vector<double> dev;
    for (double x : v) dev.push_back(std::fabs(x - med));
    std::sort(dev.begin(), dev.end());
    const double spread = dev[dev.size() / 2];
    const double ms = (med + spread) / 2.0 + 4.0;
    const int frames = static_cast<int>(std::ceil(ms / (1000.0 / 60.0)));
    return static_cast<unsigned>(std::clamp(frames, 1, static_cast<int>(N.adapt_max)));
}

static void adapt_check(const char* why, int frame) {
    if (!N.adapt_on || !N.started || N.remote_gone) return;
    const unsigned want = adapt_want();
    if (want > N.delay || (want < N.delay && N.lower_votes >= 1)) {
        netlog("kofxi red: cuadro %d (%s): retraso automatico %u -> %u (ping de los ultimos 16 s, %zu medidas)\n",
               frame, why, N.delay, want, N.pings.size());
        g_pending_delay = static_cast<int>(want);
        N.lower_votes = 0;
    } else if (want < N.delay) {
        ++N.lower_votes;
    } else {
        N.lower_votes = 0;
    }
}

// Miembros derrotados de los dos equipos (vida 0xFFFF): cambia en cada KO.
static unsigned kos_now(const unsigned char* ram) {
    unsigned n = 0;
    for (unsigned side = 0; side < 2; ++side)
        for (unsigned i = 0; i < 3; ++i) {
            const std::uint32_t at = 0x27CB54u + side * 0x1F8u + 0x154u + i * 0x20u;
            if ((ram[at] | ram[at + 1] << 8) == 0xFFFF) ++n;
        }
    return n;
}

bool kofxi_net_status(KofxiNetStatus& out) {
    out = KofxiNetStatus{};
    if (!N.init || !N.on || N.solo) return false;
    out.active = true;
    out.prefix = N.prefix_active;
    out.started = N.started;
    out.waiting = N.started && now_us() - N.last_stall_us < 300000.0;
    out.remote_gone = N.remote_gone;
    out.remote_reason = N.remote_reason;
    out.unstable = N.unstable && !N.remote_gone;
    if (out.unstable) {
        const double left = N.disconnect_ms / 1000.0 - (now_us() - N.last_rx_us) / 1e6;
        out.unstable_left = left > 0 ? static_cast<unsigned>(left + 0.999) : 0u;
    }
    out.recovered = !N.unstable && N.recovered_at_us > 0 && now_us() - N.recovered_at_us < 2500000.0;
    out.desync = N.desync;
    out.desync_frame = N.desync_frame;
    out.player = N.player + 1;
    out.delay = N.delay;
    out.rival_delay = N.rival_delay;
    out.delay_auto = N.adapt_on;
    out.long_waits = N.long_waits;
    out.input_gaps = N.input_gaps;
    out.longest_wait_ms = static_cast<unsigned>(N.longest_wait_us / 1000.0);
    out.longest_gap_frames = static_cast<unsigned>(N.longest_gap_us / 16667.0);
    out.window = N.window;
    out.last_rollback = N.last_rollback;
    out.rollbacks = N.episodes;
    std::snprintf(out.peer, sizeof out.peer, "%s", N.peer.c_str());
    std::snprintf(out.name, sizeof out.name, "%s", N.my_name.c_str());
    std::snprintf(out.peer_name, sizeof out.peer_name, "%s", N.peer_name.c_str());
    // En plena pelea (escena 0x0303): los nombres se dibujan bajo CHALLENGER (fase 9.4b).
    out.fighting = N.started && !N.prefix_active && (N.match_sig & 0xFFFFu) == 0x0303u;
    // Estado de cada lado (1 = humano). Contra la CPU el lado humano muestra puntaje y "BEAT BY" bajo
    // CHALLENGER, asi que su nombre se dibuja abajo (pruebas 4b).
    out.side_mode[0] = static_cast<unsigned char>((N.match_sig >> 16) & 0xFu);
    out.side_mode[1] = static_cast<unsigned char>((N.match_sig >> 20) & 0xFu);
    out.wins[0] = N.wins[0];
    out.wins[1] = N.wins[1];
    out.ft = N.ft;
    for (int i = 0; i < 2; ++i) {
        out.score[i] = N.ft ? N.set_wins[i] : N.wins[i];
        out.sets[i] = N.sets[i];
        out.streak[i] = N.streak[i];
        out.event_score[i] = N.event_score[i];
    }
    out.event_id = N.event_id;
    out.event_streak = N.event_streak;
    out.event_winner = N.event_winner;
    out.event_set_won = N.event_set_won;
    if (N.es_open) {  // 0.9.25: fin de set
        // 0.9.26: con NEW SET la pantalla sigue (STARTING...) hasta el cuadro del set nuevo.
        out.endset_open = N.es_result == 0 || (N.es_result == 1 && N.ns_frame >= 0 && !N.ns_done);
        out.endset_starting = N.es_result == 1 && N.ns_frame >= 0 && !N.ns_done;
        out.endset_result = N.es_result;
        out.endset_why = N.es_why;
        out.endset_proposer = N.es_proposer;
        out.endset_winner = N.es_winner;
        const double left = (N.es_deadline_us - now_us()) / 1e6 - (N.player == 1 ? 4.0 : 0.0);
        out.endset_left = left > 0 ? static_cast<unsigned>(left + 0.999) : 0u;
        out.endset_ft = N.es_ft;
        out.endset_next_ft = N.es_final_ft;
        out.endset_set_ft = N.es_set_ft;
        out.endset_mine = N.es_choice;
        out.endset_theirs = N.es_peer_round == N.es_round ? N.es_peer_choice : 0;
        out.endset_score[0] = N.es_score[0];
        out.endset_score[1] = N.es_score[1];
        out.endset_hist_n = static_cast<unsigned>(std::min<std::size_t>(N.es_hist.size(), 64));
        for (unsigned i = 0; i < out.endset_hist_n; ++i) out.endset_hist[i] = static_cast<unsigned char>(N.es_hist[i]);
    }
    out.newset_count = N.ns_count;  // 0.9.26
    out.backselect_count = N.bs_count;
    out.backselect_side = N.bs_last_side;
    out.can_back_select = !out.fighting && N.started && !N.solo && !N.ns_payload.empty() && !N.es_open && !N.remote_gone;
    out.peer_typing = (N.peer_chat_state & 1u) != 0;
    out.peer_chat_off = (N.peer_chat_state & 2u) != 0;
    out.spectators = kofxi_spect_host_count();
    std::snprintf(out.watch_code, sizeof out.watch_code, "%s", kofxi_net_watch_code().c_str());
    {
        double ago = 0;
        const std::string who = kofxi_spect_host_last_join(ago);
        if (!who.empty() && ago < 4.0) std::snprintf(out.spectator_joined, sizeof out.spectator_joined, "%s", who.c_str());
    }
    if (N.sess && N.started) {
        GekkoNetworkStats ns{};
        gekko_network_stats(N.sess, 1 - N.player, &ns);
        out.ping = static_cast<unsigned>(ns.avg_ping + 0.5f);
        out.jitter = static_cast<unsigned>(ns.jitter + 0.5f);
        out.kb_up = ns.kb_sent;
        GekkoRollbackStats rs{};
        gekko_rollback_stats(N.sess, &rs);
        out.rb_max = rs.max_frames;
        out.rb_avg = rs.avg_frames;
    }
    return true;
}

bool kofxi_net_on() {
    if (!N.init) init();
    return N.on;
}

void kofxi_net_host_flags(unsigned flags) { N.host_flags = flags; }

void kofxi_net_prof_totals(double& stall_us, double& rollback_us, double& save_us) {
    stall_us = N.stall_us + N.frozen_us;
    rollback_us = N.episode_us;
    save_us = N.save_us;
}

bool kofxi_net_resim() {
    // Durante el arranque a toda velocidad se dibuja uno de cada 20 cuadros (la ventana sigue viva).
    if (N.prefix_active) return (N.spg_frame % 20) != 0;
    return N.resim;
}

void kofxi_net_set_host_wait(std::function<void()> fn) { N.host_wait = std::move(fn); }

long long kofxi_net_take_pace_debt_ns() {
    const long long d = N.pace_debt_ns;
    N.pace_debt_ns = 0;
    return d;
}

namespace {
// Entradas de prueba: cambian cada pocos cuadros, solo direcciones y los cinco botones de pelea
// (nunca moneda, START, servicio ni test). Activo bajo, como los mandos.
std::uint16_t test_pattern(int side, std::uint64_t i) {
    const std::uint64_t seg = i / (side ? 7u : 5u);
    std::uint32_t x = static_cast<std::uint32_t>(seg * 2654435761u) ^ (side ? 0x9E3779B9u : 0x85EBCA6Bu);
    x ^= x >> 15;
    x *= 0x2C1B3C6Du;
    x ^= x >> 12;
    static const std::uint16_t dirs[9] = {0,
                                          dream::maple::kUp,
                                          dream::maple::kDown,
                                          dream::maple::kLeft,
                                          dream::maple::kRight,
                                          dream::maple::kDown | dream::maple::kLeft,
                                          dream::maple::kDown | dream::maple::kRight,
                                          dream::maple::kUp | dream::maple::kLeft,
                                          dream::maple::kUp | dream::maple::kRight};
    std::uint16_t held = dirs[x % 9];
    static const std::uint16_t buttons[5] = {dream::maple::kA, dream::maple::kB, dream::maple::kC,
                                             dream::maple::kX, dream::maple::kY};
    if (((x >> 8) & 3) == 0) held |= buttons[(x >> 10) % 5];
    return static_cast<std::uint16_t>(~held);
}

// En red no viajan SERVICE ni TEST de la placa (bits 12 y 13, activos en bajo): abrir el menu de la
// placa en medio de una partida reinicia el juego en los dos PCs.
std::uint16_t local_input(int side, std::uint64_t index) {
    return N.test ? test_pattern(side, index) : static_cast<std::uint16_t>(kofxi_net_local_buttons() | 0x3000u);
}

void record_hash(dream::sh4::Ctx& c, std::uint64_t index) {
    const double t0 = now_us();
    kofxi_hash_record(c, static_cast<std::int64_t>(index));
    N.hash_us += now_us() - t0;
}

// Estado de arranque (fase 9.3). Se guarda al llegar a la seleccion, en el mismo punto en que
// empieza la sesion, y la proxima vez se carga en el primer paso por el punto de cuadro. El arranque
// rapido no depende de la red ni del lado (monedas y START automaticos), asi que los dos PCs guardan
// el mismo estado; la sala solo lo usa si las huellas de los dos coinciden.
void save_boot_state(dream::System& sys) {
    if (N.solo || !N.state_key || N.state_file.empty()) return;
    const double t0 = now_us();
    std::vector<std::uint8_t> payload;
    if (!kofxi_state_save_portable(sys, payload)) {
        netlog("kofxi red: estado de arranque: no se pudo tomar (punto no seguro)\n");
        return;
    }
    std::uint64_t full = 0;
    const std::uint64_t hash = kofxi_state_agree_hash(payload);
    const bool ok = kofxi_state_file_write(N.state_file, N.state_key, N.base_frame, payload, hash, full);
    netlog("kofxi red: estado de arranque %s %s: formato %u, clave %016llx, cuadro %llu, %.1f MB, huella "
           "%016llx (%.0f ms)\n",
           N.state_file.c_str(), ok ? "guardado" : "NO se pudo guardar", kKofxiStateFormat,
           (unsigned long long)N.state_key, (unsigned long long)N.base_frame, payload.size() / 1048576.0,
           (unsigned long long)hash, (now_us() - t0) / 1000.0);
    // Por seccion: si el estado del otro PC sale distinto, esto dice en que parte.
    netlog("kofxi red: estado de arranque, secciones: %s\n", kofxi_state_section_hashes(payload).c_str());
}

// true: el estado quedo cargado y hay que re-entrar al punto de cuadro (kofxi_state_resume).
bool load_boot_state(dream::System& sys) {
    if (N.state_tried || !N.state_want || N.solo) return false;
    if (!kofxi_state_safe_point(sys)) return false;  // no es un punto seguro: se intenta en el proximo cuadro
    N.state_tried = true;
    const double t0 = now_us();
    std::vector<std::uint8_t> payload;
    KofxiStateInfo info;
    std::string why;
    if (!kofxi_state_file_read(N.state_file, N.state_key, info, &payload, why) || info.hash != N.state_want) {
        if (why.empty()) why = "la huella cambio desde la sala";
        netlog("kofxi red: ERROR estado de arranque %s: %s; se arranca normal (el otro PC lo cargo: puede "
               "haber desincronizacion)\n", N.state_file.c_str(), why.c_str());
        return false;
    }
    kofxi_state_load_portable(sys, payload);
    N.state_loaded = true;
    N.prefix_active = false;
    N.fp_index = info.frame;
    N.base_frame = info.frame;
    netlog("kofxi red: estado de arranque %s cargado: formato %u, clave %016llx, cuadro %llu, %.1f MB, huella "
           "%016llx (%.0f ms en vez del arranque)\n",
           N.state_file.c_str(), info.format, (unsigned long long)info.key, (unsigned long long)info.frame,
           info.size / 1048576.0, (unsigned long long)info.hash, (now_us() - t0) / 1000.0);
    return true;
}

// Arranque hasta la seleccion: true mientras dura (las entradas ya quedan fijadas).
bool prefix_step(dream::sh4::Ctx& c, dream::System& sys) {
    if (!N.prefix_active) return false;
    keepalive_tick();
    N.spg_frame = sys.spg.frames();
    // Creditos de la partida en red: siempre 2 al empezar, sin importar lo que quedo en la flash de
    // juegos offline (en la 3h el estado partia con 7 sobrantes). Se fija antes de la primera moneda
    // (cuadro 600), cuando el juego ya leyo sus creditos guardados; los dos PCs corren este mismo
    // arranque con la misma flash, asi que llegan al mismo valor. Los dos START los gastan: despues,
    // el que pierde mete su moneda como en el arcade.
    if (!N.prefix_credits_set && N.spg_frame >= 600) {
        N.prefix_credits_set = true;
        std::uint8_t* ram = sys.memory.ram();
        // 0.9.25 (S3): con sx_Credit del aw-sdk (kofxi::sdk::give_credits): un credito por jugador en la estructura de
        // la placa (SX_CREDIT en 0x8C38C538), con la tarifa de verdad y la bandera de listo que mira sxCreditIsReady,
        // tambien con creditos por ranura y en free play. Probado contra las rutinas de la ROM
        // (kofxi_verify_sdk_credit). Antes se escribian a mano total, credit, la bandera y sxCreditSaveCredit, con la
        // tarifa adivinada dividiendo (la 3j y la 3l fallaron asi: creditos a la vista pero START sin responder).
        // La red se juega con monedas aunque la placa del anfitrion tenga Free Play guardado (Game > Arcade Board,
        // que desde la 0.9.25 queda en su respaldo, la console.bin que cargan los dos): solo en la RAM, la flash de
        // la sesion no se escribe.
        if (kofxi::sdk::SystemSetting set = kofxi::sdk::read_setting(ram); set.type == 1) {
            set.type = 0;
            kofxi::sdk::write_setting(ram, set);
            netlog("kofxi red: arranque: la placa tenia Free Play; la partida en red va con monedas\n");
        }
        const kofxi::sdk::Credit was = kofxi::sdk::read_credit(ram);
        const bool given = kofxi::sdk::give_credits(ram, 1, 2);
        const kofxi::sdk::Credit now = kofxi::sdk::read_credit(ram);
        // 0x8C369660.. son copias del juego que fn_8c0f6f24 rehace cada cuadro (creditos comunes); se dejan iguales
        // para que el primer cuadro ya muestre 2.
        if (given && now.mode == 0) {
            std::memcpy(ram + 0x369660u, &now.total, 2);
            std::memcpy(ram + 0x369662u, &now.credit, 2);
            ram[0x369664u] = now.ready;
        }
        netlog("kofxi red: arranque, pantalla %llu: creditos de arranque %s (modo %u, tarifa %u; habia %u / %u, ahora "
               "%u / %u)\n",
               (unsigned long long)N.spg_frame, given ? "1 por jugador" : "no hacen falta (free play)", (unsigned)now.mode,
               (unsigned)now.rate, kofxi::sdk::credits_of(was, 0), kofxi::sdk::credits_of(was, 1),
               kofxi::sdk::credits_of(now, 0), kofxi::sdk::credits_of(now, 1));
    }
    std::uint16_t in[2];
    char note[160];
    const bool done = kofxi_autojoin_step(sys.memory.ram(), N.spg_frame, in, note, sizeof note);
    if (note[0]) netlog("kofxi red: arranque, pantalla %llu: %s\n", (unsigned long long)N.spg_frame, note);
    // Cuadros de calma tras llegar, para que no quede ningun boton a medias al empezar.
    N.prefix_stable = done ? N.prefix_stable + 1 : 0;
    const bool timeout = N.spg_frame > 7200;
    if (N.prefix_stable >= 30 || timeout) {
        N.prefix_active = false;
        N.base_frame = N.fp_index;
        netlog("kofxi red: %s en el cuadro %llu (pantalla %llu), %.1f s de arranque\n",
                     timeout ? "SIN llegar a la seleccion (se empieza igual)" : "seleccion de personajes alcanzada",
                     (unsigned long long)N.base_frame, (unsigned long long)N.spg_frame,
                     (now_us() - N.prefix_t0) / 1e6);
        if (!timeout) save_boot_state(sys);
        return false;
    }
    g_kofxi_net_inputs[0] = in[0];
    g_kofxi_net_inputs[1] = in[1];
    record_hash(c, N.fp_index++);
    return true;
}
}  // namespace

bool kofxi_net_fast_forward() { return N.on && N.prefix_active; }

// Audio mudo en red: durante el arranque rapido y hasta que la sesion queda alineada (fase 9.5).
bool kofxi_net_audio_muted() {
    if (!N.on) return false;
    if (N.prefix_active) return true;
    if (N.solo || N.remote_gone) return false;
    return !N.align_done || N.align_left_ns > 0;
}

void kofxi_net_frame_point(dream::sh4::Ctx& c, dream::System& sys) {
    if (!N.init) init();
    c.pc = kFramePointEntry;  // igual en todas las pasadas (huella)
    if (N.prefix_active && load_boot_state(sys)) kofxi_state_resume(sys, kFramePointEntry);
    if (!N.skip_once && prefix_step(c, sys)) return;
    if (!N.session_ready) start_session();
    if (N.solo) {
        // Mismo retraso que la sesion: el cuadro f usa la entrada leida en f - delay.
        if (!N.replay.empty()) {
            // Repeticion: las entradas ya traen el retraso (son las que aplico la sesion).
            const std::uint64_t g = N.fp_index - N.base_frame;
            if (g >= 1) trace_put(sys, static_cast<int>(g - 1));  // estado tras el cuadro g-1
            const std::uint32_t v = g < N.replay.size() ? N.replay[g] : 0xFFFFFFFFu;
            g_kofxi_net_inputs[0] = static_cast<std::uint16_t>(v);
            g_kofxi_net_inputs[1] = static_cast<std::uint16_t>(v >> 16);
            ++N.new_frames;
            record_hash(c, N.fp_index++);
            return;
        }
        for (int p = 0; p < 2; ++p) {
            const std::uint16_t now =
                p == 0 ? local_input(0, N.fp_index) : (N.test ? test_pattern(1, N.fp_index) : 0xFFFFu);
            N.solo_hist[p].push_back(now);
            std::uint16_t v = 0xFFFFu;
            if (N.solo_hist[p].size() > N.delay) {
                v = N.solo_hist[p].front();
                N.solo_hist[p].pop_front();
            }
            g_kofxi_net_inputs[p] = v;
        }
        ++N.new_frames;
        record_hash(c, N.fp_index++);
        return;
    }
    N.skip_once = false;  // re-entrada tras una carga: se sigue con la cola
    for (;;) {
        if (N.remote_gone && N.started) {
            frozen_wait();
            continue;
        }
        if (N.idx >= N.count) {
            update_link();
            // El cuadro nuevo que sigue es el new_frames de la sesion (indice absoluto base + eso).
            // Retraso pedido desde el menu durante la partida (fase 10.3): solo el del control propio.
            // Al subirlo GekkoNet repite la ultima entrada esos cuadros; al bajarlo descarta unas pocas
            // entradas propias hasta ponerse al dia. Los dos juegos siguen iguales en ambos casos.
            if (const int pd = g_pending_delay.exchange(-1); pd >= 0 && static_cast<unsigned>(pd) != N.delay) {
                gekko_set_local_delay(N.sess, N.player, static_cast<unsigned char>(pd));
                netlog("kofxi red: cuadro %llu: retraso propio %u -> %d\n", (unsigned long long)N.new_frames, N.delay, pd);
                N.delay = static_cast<unsigned>(pd);
                send_control('D', static_cast<unsigned char>(pd));
            }
            std::uint16_t local = static_cast<std::uint16_t>(~local_input(N.player, N.base_frame + N.new_frames));
            local = static_cast<std::uint16_t>(local & ~kBackSelectBit);
            // 0.9.26: BACK TO SELECT: un cuadro con el bit. Espera si hay una victoria por confirmar; con SET OVER
            // abierto o sin foto no se hace.
            if (N.bs_request.load()) {
                if (N.ns_payload.empty() || N.es_open || N.remote_gone || (N.match_sig & 0xFFFFu) == 0x0303u) {
                    N.bs_request = false;
                } else if (N.win_pending_side < 0) {
                    N.bs_request = false;
                    local = static_cast<std::uint16_t>(local | kBackSelectBit);
                    netlog("kofxi red: BACK TO SELECT pedido (entrada %llu)\n", (unsigned long long)N.new_frames);
                }
            }
            gekko_add_local_input(N.sess, N.player, &local);
            N.ev = gekko_update_session(N.sess, &N.count);
            N.idx = 0;
            session_events();
            if (N.count <= 0) {
                N.count = 0;
                const double t0 = now_us();
                stall();
                if (N.in_episode) N.episode_t0 += now_us() - t0;  // la espera no es costo del rollback
                continue;
            }
        }
        GekkoGameEvent* e = N.ev[N.idx++];
        switch (e->type) {
            case GekkoSaveEvent: {
                auto& s = e->data.save;
                const double save_t0 = now_us();
                const unsigned slot = slot_of(s.frame);
                const bool ok = kofxi_ring_save(sys, slot, N.ring);
                N.slot_frame[slot] = ok ? s.frame : kNoFrame;
                if (!ok) ++N.save_fail;
                const std::int32_t hdr[4] = {s.frame, static_cast<std::int32_t>(slot), 0x4B4F4658, 0};
                std::memcpy(s.state, hdr, sizeof hdr);
                *s.state_len = sizeof hdr;
                *s.checksum = state_checksum(sys, s.frame);
                trace_put(sys, s.frame);
                // 0.9.26: foto del cuadro 0 (seleccion de personajes, igual en los dos lados) para NEW SET.
                if (s.frame == 0 && N.ns_payload.empty() && !kofxi_state_save_portable(sys, N.ns_payload)) N.ns_payload.clear();
                ++N.saves;
                if (!N.in_episode) N.save_us += now_us() - save_t0;
                break;
            }
            case GekkoLoadEvent: {
                auto& l = e->data.load;
                std::int32_t hdr[4] = {};
                if (l.state_len < sizeof hdr || !l.state) fatal("carga sin estado");
                std::memcpy(hdr, l.state, sizeof hdr);
                const unsigned slot = static_cast<unsigned>(hdr[1]);
                if (slot >= N.ring || N.slot_frame[slot] != l.frame) fatal("el estado pedido ya no esta en el anillo");
                const double t0 = now_us();
                kofxi_dsp_keep_capture(sys);
                if (!kofxi_ring_load(sys, slot)) fatal("no se pudo cargar el estado");
                kofxi_dsp_keep_restore(sys);
                for (auto& f : N.slot_frame)
                    if (f != kNoFrame && f > l.frame) f = kNoFrame;
                ++N.loads;
                N.load_us += now_us() - t0;
                if (!N.in_episode) {
                    N.in_episode = true;
                    N.episode_t0 = t0;
                }
                N.skip_once = true;
                kofxi_state_resume(sys, kFramePointEntry);
            }
            case GekkoAdvanceEvent: {
                auto& a = e->data.adv;
                if (a.frame > N.last_adv_frame) N.last_adv_frame = a.frame;
                // 0.9.26: NEW SET en esta sesion. En el cuadro ns_frame se carga la foto del cuadro 0 y se vuelve a
                // entrar al punto de cuadro para este mismo avance (ns_reset_pass evita cargarla otra vez).
                // 0.9.26: BACK TO SELECT de cualquiera de los dos en este cuadro (0.9.26.1: tambien el invitado). bs_bits
                // guarda un bit por lado; se dispara cuando el de alguno pasa de 0 a 1. bs_side: 1 P1, 2 P2, 3 los dos.
                bool back_select = false;
                unsigned bs_side = 0;
                if (a.frame >= 0) {
                    unsigned char mask = 0;
                    for (int p = 0; p < 2; ++p) {
                        std::uint16_t v = 0;
                        if (a.input_len >= static_cast<unsigned>(2 * (p + 1))) std::memcpy(&v, a.inputs + 2 * p, 2);
                        if (v & kBackSelectBit) mask |= static_cast<unsigned char>(1u << p);
                    }
                    const auto fi = static_cast<std::size_t>(a.frame);
                    if (N.bs_bits.size() <= fi) N.bs_bits.resize(fi + 1 + 4096, 0);
                    if (!N.ns_reset_pass) N.bs_bits[fi] = mask;
                    bs_side = mask & ~(fi == 0 ? 0u : static_cast<unsigned>(N.bs_bits[fi - 1]));
                    back_select = bs_side != 0 && !N.ns_payload.empty();
                    // 0.9.26.1: solo antes de que empiece la pelea (escena 0x0303): seguir es aceptar el lider y el
                    // orden. Se mira la memoria de este cuadro, igual en los dos lados.
                    static const bool bs_no_game = std::getenv("KOFXI_NET_NO_CHECKSUM") != nullptr;  // banco de prueba
                    if (back_select && !bs_no_game && (kofxi_match_signature(sys.memory.ram()) & 0xFFFFu) == 0x0303u) {
                        back_select = false;
                        if (!a.rolling_back) netlog("kofxi red: cuadro %d: BACK TO SELECT ignorado (la pelea ya empezo)\n", a.frame);
                    }
                }
                if (back_select && !N.ns_reset_pass) {
                    N.ns_reset_pass = true;
                    --N.idx;
                    if (a.frame > N.bs_done_frame) {  // una vez por pedido, aunque llegue en un re-simulado
                        N.bs_done_frame = a.frame;
                        ++N.bs_count;
                        N.bs_last_side = bs_side;
                        N.match_sig = 0xFFFFFFFFu;  // el set y el marcador siguen; la pelea cortada no cuenta
                        N.win_pending_side = -1;
                        N.kos_seen = 0xFFFFFFFFu;
                        N.replay_wait = false;
                        N.live_fight = false;
                        int rf = 0, rt = 0;
                        if (kofxi_replay_net_pending(rf, rt)) replay_finish(rf, rt);  // la pelea anterior, terminada
                        else kofxi_replay_net_finish({}, {});                         // la cortada no se guarda
                        netlog("kofxi red: cuadro %d: BACK TO SELECT de %s (%u); el set sigue %u - %u\n", a.frame,
                               bs_side == 3 ? "los dos" : bs_side == 1 ? "P1" : "P2", N.bs_count, N.set_wins[0], N.set_wins[1]);
                        if (N.player == 0) kofxi_spect_host_newset(1);
                    }
                    kofxi_dsp_keep_capture(sys);
                    kofxi_state_load_portable(sys, N.ns_payload);
                    kofxi_dsp_keep_restore(sys);
                    N.skip_once = true;
                    kofxi_state_resume(sys, kFramePointEntry);
                }
                if (N.ns_frame >= 0 && a.frame == N.ns_frame && !N.ns_reset_pass && !N.ns_payload.empty()) {
                    N.ns_reset_pass = true;
                    --N.idx;
                    if (!a.rolling_back && !N.ns_done) {
                        N.ns_done = true;
                        ++N.ns_count;
                        N.es_open = false;          // la pantalla SET OVER se va
                        N.set_id = 0;               // otro grupo en las repeticiones
                        N.match_sig = 0xFFFFFFFFu;  // el seguimiento de la pelea empieza de nuevo
                        N.win_pending_side = -1;
                        N.kos_seen = 0xFFFFFFFFu;
                        netlog("kofxi red: cuadro %d: set nuevo (%u en esta sesion), desde la seleccion de personajes\n",
                               a.frame, N.ns_count);
                        if (N.player == 0) kofxi_spect_host_newset();  // los espectadores vuelven a entrar
                    }
                    kofxi_dsp_keep_capture(sys);
                    kofxi_state_load_portable(sys, N.ns_payload);
                    kofxi_dsp_keep_restore(sys);
                    N.skip_once = true;
                    kofxi_state_resume(sys, kFramePointEntry);
                }
                N.ns_reset_pass = false;
                apply_inputs(a.inputs, a.input_len);
                if (!a.rolling_back && N.player == 0 && !N.solo) kofxi_spect_host_frame(sys, a.frame, N.started);
                // Modo arcade, como Fightcade (etapa 3c): el ganador sigue contra la CPU y el perdedor
                // vuelve solo si mete su moneda y pulsa START. Ya no hay revancha automatica
                //. El registro de escenas sigue para diagnostico.
                static const bool no_game = std::getenv("KOFXI_NET_NO_CHECKSUM") != nullptr;  // banco de prueba
                if (!no_game && !a.rolling_back) {
                    const std::uint32_t sig = kofxi_match_signature(sys.memory.ram());
                    const auto side_of = [](std::uint32_t v, int side) { return (v >> (16 + side * 4)) & 0xFu; };
                    // Victoria pendiente: se confirma si el ganador sigue humano y el perdedor ya no.
                    if (N.win_pending_side >= 0 && a.frame >= N.win_pending_frame + 20) {
                        const int w = N.win_pending_side;
                        if (side_of(sig, w) == 1u && side_of(sig, 1 - w) != 1u) {
                            ++N.wins[w];
                            const std::string& who = w == N.player ? N.my_name : N.peer_name;
                            netlog("kofxi red: cuadro %d: gana P%d%s%s (marcador P1 %u - %u P2)\n", N.win_pending_frame,
                                   w + 1, who.empty() ? "" : " ", who.c_str(), N.wins[0], N.wins[1]);
                            // 0.9.20: set y racha. Sale igual en los dos lados: viene de cuadros confirmados.
                            ++N.set_wins[w];
                            if (N.ft && N.set_hist.size() < 64) N.set_hist.push_back(w);  // 0.9.25: peleas del set
                            ++N.streak[w];
                            N.streak[1 - w] = 0;
                            N.event_winner = w;
                            N.event_streak = N.streak[w];
                            N.event_score[0] = N.ft ? N.set_wins[0] : N.wins[0];
                            N.event_score[1] = N.ft ? N.set_wins[1] : N.wins[1];
                            N.event_set_won = N.ft && N.set_wins[w] >= N.ft;
                            if (N.event_set_won) {
                                ++N.sets[w];
                                netlog("kofxi red: P%d gana el set FT%u por %u - %u (sets P1 %u - %u P2)\n", w + 1, N.ft,
                                       N.set_wins[0], N.set_wins[1], N.sets[0], N.sets[1]);
                                N.set_wins[0] = N.set_wins[1] = 0;
                                endset_open(w, N.event_score, N.ft);  // 0.9.25: SET OVER: NEW SET o LEAVE
                                N.set_id = 0;  // el proximo set es otro grupo en las repeticiones
                            }
                            ++N.event_id;
                        }
                        N.win_pending_side = -1;
                    }
                    if (sig != N.match_sig) {
                        // Fin de una pelea versus: en la escena 0x0303 los lados pasan de 1/1 a 1/0 o 0/1.
                        if ((sig & 0xFFFFu) == 0x0303u && (N.match_sig & 0xFFFFu) == 0x0303u &&
                            side_of(N.match_sig, 0) == 1u && side_of(N.match_sig, 1) == 1u) {
                            const unsigned l0 = side_of(sig, 0), l1 = side_of(sig, 1);
                            if (l0 == 1u && l1 == 0u) N.win_pending_side = 0;
                            else if (l0 == 0u && l1 == 1u) N.win_pending_side = 1;
                            if (N.win_pending_side >= 0) N.win_pending_frame = a.frame;
                            else if (l0 != 1u && l1 != 1u)
                                netlog("kofxi red: cuadro %d: pelea sin ganador (lados %u/%u), no suma\n", a.frame, l0, l1);
                        }
                        // Solo al ENTRAR en la pelea: al final del round cambian los lados pero la escena
                        // sigue en 0x0303 y no hay que repetir los equipos.
                        const bool fight_starts = (sig & 0xFFFFu) == 0x0303u && (N.match_sig & 0xFFFFu) != 0x0303u;
                        // Repeticiones (fase 11): la pelea termina al salir de la escena 0x0303.
                        if (!N.solo && (sig & 0xFFFFu) != 0x0303u && (N.match_sig & 0xFFFFu) == 0x0303u)
                            kofxi_replay_net_end(a.frame);
                        N.match_sig = sig;
                        netlog("kofxi red: cuadro %d: escena %08x, lados %u/%u, creditos %u/%u\n", a.frame,
                               kofxi_scene_word(sys.memory.ram()), (sig >> 16) & 0xFu, (sig >> 20) & 0xFu,
                               (sig >> 24) & 0xFu, (sig >> 28) & 0xFu);
                        // Empieza una pelea (escena 0x0303): los equipos de los dos lados (fase 9.4).
                        if (fight_starts) {
                            std::string teams;
                            for (unsigned side = 0; side < 2; ++side) {
                                unsigned ids[3];
                                kofxi_team_ids(sys.memory.ram(), side, ids);
                                const std::string& who = side == static_cast<unsigned>(N.player) ? N.my_name : N.peer_name;
                                teams += side ? "  vs  P2" : "P1";
                                if (!who.empty()) teams += " " + who;
                                teams += ((sig >> (16 + side * 4)) & 0xFu) == 2 ? " (CPU):" : ":";
                                for (unsigned i = 0; i < 3; ++i) {
                                    const char* n = kofxi_char_name(ids[i]);
                                    char one[24];
                                    if (n) std::snprintf(one, sizeof one, "%s%s", i ? ", " : " ", n);
                                    else std::snprintf(one, sizeof one, "%s#%u", i ? ", " : " ", ids[i]);
                                    teams += one;
                                }
                            }
                            netlog("kofxi red: cuadro %d: pelea  %s\n", a.frame, teams.c_str());
                            if (!N.solo) {
                                int rf = 0, rt = 0;
                                if (kofxi_replay_net_pending(rf, rt)) replay_finish(rf, rt);
                                // GekkoNet guarda el cuadro F despues de avanzarlo: el estado de ahora
                                // (inicio de a.frame) es el rastro de a.frame - 1.
                                // 0.9.16: la grabacion empieza cuando aparecen los personajes (ver abajo), no
                                // con la presentacion del escenario.
                                N.replay_wait = true;
                            }
                        }
                    }
                }
                // 0.9.16: fotos de la memoria para la repeticion (cada 5 s, solo en el primer paso por el cuadro).
                if (!no_game && !a.rolling_back && !N.solo && a.frame > 0) {
                    const auto fb = static_cast<std::size_t>(a.frame - 1);
                    const std::uint32_t t_before = fb < N.trace_set.size() && N.trace_set[fb] ? N.trace[fb] : 0u;
                    // 0.9.16: la repeticion empieza en el primer cuadro con los personajes en la escena: el estado de
                    // ahora (inicio de a.frame) es el rastro de a.frame - 1.
                    if (N.replay_wait && (N.match_sig & 0xFFFFu) != 0x0303u) N.replay_wait = false;
                    if (N.replay_wait && kofxi_replay_fighters_present(sys.memory.ram())) {
                        N.replay_wait = false;
                        const std::string& n1 = N.player == 0 ? N.my_name : N.peer_name;
                        const std::string& n2 = N.player == 0 ? N.peer_name : N.my_name;
                        if (!N.set_id) {  // 0.9.25: el set de esta pelea (o la sesion, en casual)
                            std::uint32_t h = 2166136261u;
                            for (char ch : N.key_hex) h = (h ^ static_cast<unsigned char>(ch)) * 16777619u;
                            h ^= (N.sets[0] + N.sets[1] + 1u) * 2654435761u;
                            N.set_id = h ? h : 1u;
                        }
                        kofxi_replay_net_set_tag(N.set_id, N.ft, N.set_wins[0] + N.set_wins[1] + 1u, N.ft ? N.set_wins[0] : N.wins[0],
                                                 N.ft ? N.set_wins[1] : N.wins[1]);
                        kofxi_replay_net_begin(sys, a.frame, t_before, static_cast<unsigned>(N.player), n1, n2);
                    }
                    kofxi_replay_net_key(sys, a.frame, t_before);
                }
                // 0.9.17: esperas largas al rival, pelea en curso (para los cortes) y momentos del retraso automatico.
                if (!a.rolling_back && !N.solo) {
                    if (N.stall_run_t0 > 0) {
                        const double waited = now_us() - N.stall_run_t0;
                        if (waited >= 100000.0 && N.live_fight) {
                            ++N.long_waits;
                            N.longest_wait_us = std::max(N.longest_wait_us, waited);
                        }
                        N.stall_run_t0 = 0;
                    }
                    if (no_game) {
                        N.live_fight = N.started;
                        if (static_cast<std::uint64_t>(a.frame) >= N.adapt_next_test) {
                            adapt_check("prueba", a.frame);
                            N.adapt_next_test += 600;
                        }
                    } else {
                        const unsigned char* ram = sys.memory.ram();
                        const bool fight = (N.match_sig & 0xFFFFu) == 0x0303u && kofxi_replay_fighters_present(ram);
                        if (fight) {
                            const unsigned k = kos_now(ram);
                            if (!N.live_fight) {
                                N.kos_seen = k;
                                adapt_check("empieza la pelea", a.frame);
                            } else if (k != N.kos_seen) {
                                N.kos_seen = k;
                                adapt_check("KO", a.frame);
                            }
                        }
                        N.live_fight = fight;
                    }
                }
                if (a.frame >= 0) {
                    const auto fi = static_cast<std::size_t>(a.frame);
                    if (N.rec.size() <= fi) {
                        N.rec.resize(fi + 1 + 4096, 0xFFFFFFFFu);
                        N.rec_set.resize(N.rec.size(), false);
                    }
                    N.rec[fi] = g_kofxi_net_inputs[0] | static_cast<std::uint32_t>(g_kofxi_net_inputs[1]) << 16;
                    N.rec_set[fi] = true;
                }
                // Historial de botones en red (despues de la 9.11): solo cuadros ya confirmados, los que
                // quedaron mas atras que la ventana de rollback y el retraso (la misma regla que las
                // repeticiones). Solo lee entradas: no toca la partida ni corre en los re-simulados.
                if (!a.rolling_back && !N.solo && a.frame >= 0) {
                    const int upto = a.frame - static_cast<int>(kofxi_net_unconfirmed_tail());
                    const bool fight = (N.match_sig & 0xFFFFu) == 0x0303u;
                    const bool cpu1 = ((N.match_sig >> 16) & 0xFu) == 2u, cpu2 = ((N.match_sig >> 20) & 0xFu) == 2u;
                    if (N.hist_fed < upto - 120) N.hist_fed = upto - 120;  // tras un salto, solo lo reciente
                    while (N.hist_fed < upto) {
                        const auto ci = static_cast<std::size_t>(++N.hist_fed);
                        if (N.hist_fed < 0 || ci >= N.rec_set.size() || !N.rec_set[ci]) continue;
                        kofxi_live_input_net(static_cast<std::uint16_t>(N.rec[ci] & 0xFFFFu),
                                             static_cast<std::uint16_t>(N.rec[ci] >> 16), fight, cpu1, cpu2);
                    }
                }
                // Repeticiones (fase 11): un segundo despues del final ya estan confirmadas las entradas.
                if (!a.rolling_back && !N.solo) {
                    int rf = 0, rt = 0;
                    if (kofxi_replay_net_pending(rf, rt) && a.frame >= rt + 60) replay_finish(rf, rt);
                }
                N.resim = a.rolling_back;
                dream::aica::g_mixer_skip_dsp = a.rolling_back;
                dream::aica::g_mixer_quiet = a.rolling_back;
                if (a.rolling_back) {
                    ++N.resim_frames;
                    ++N.episode_frames;
                    N.cur_flags |= 2u;  // re-simulado
                } else {
                    N.cur_flags = N.pending_flags | N.host_flags;
                    N.pending_flags = 0;
                    if (N.in_episode) {
                        N.last_rollback = N.episode_frames;
                        N.episode_frames = 0;
                        const double dt = now_us() - N.episode_t0;
                        N.in_episode = false;
                        ++N.episodes;
                        N.episode_us += dt;
                        N.episode_max_us = std::max(N.episode_max_us, dt);
                    }
                    ++N.new_frames;
                    ++N.fp_index;
                    const float ahead = gekko_frames_ahead(N.sess);
                    N.ahead_sum += ahead;
                    ++N.ahead_n;
                    // Mismo criterio que los ejemplos de GekkoNet: si vamos adelantados, cuadros
                    // un 1.6% mas largos hasta que el rival nos alcance.
                    // Alineacion por rondas (5e). Una sola espera calculada no sirvio: con el mismo metodo el
                    // desfase se corrigio la mitad (5b), de mas (5c, 5d). Ahora cada ronda espera el adelanto
                    // medido (factor 1), deja 30 cuadros para que el promedio de GekkoNet (26 cuadros) se
                    // ponga al dia y vuelve a medir; los dos PCs hacen lo mismo, asi que si uno se pasa, el
                    // otro corrige en la ronda siguiente. Hasta 4 rondas; se da por alineado con menos de 1.5.
                    if (!N.align_done && N.align_left_ns <= 0 && N.new_frames >= N.align_mute_until) {
                        const unsigned hold = ahead > 1.5f ? static_cast<unsigned>(std::min(std::lround(ahead), 24L)) : 0u;
                        const unsigned other = ahead < -1.5f ? static_cast<unsigned>(std::min(std::lround(-ahead), 24L)) : 0u;
                        ++N.align_round;
                        if ((hold == 0 && other == 0) || N.align_round > 4) {
                            N.align_done = true;
                            netlog("kofxi red: alineacion al inicio: lista en el cuadro %llu (ronda %u, adelanto %.2f, espera total %u cuadros)\n",
                                   (unsigned long long)N.new_frames, N.align_round, ahead, N.align_frames);
                        } else {
                            N.align_frames += hold;
                            N.align_left_ns = static_cast<long long>(hold) * 16683333LL;
                            N.align_mute_until = N.new_frames + hold + other + 30u;
                            netlog("kofxi red: alineacion ronda %u (cuadro %llu): adelanto %.2f, %s %u cuadros\n",
                                   N.align_round, (unsigned long long)N.new_frames, ahead,
                                   hold ? "espero" : "espera el rival", hold ? hold : other);
                        }
                    }
                    if (N.align_left_ns > 0) {
                        // Hasta un cuadro de espera por cuadro: unos 6 cuadros a medio ritmo, invisible en la
                        // seleccion. El promedio de GekkoNet (26 cuadros) tarda en enterarse, asi que el
                        // alargado normal no corre mientras tanto.
                        const long long take = std::min<long long>(N.align_left_ns, 16683333LL);
                        N.pace_debt_ns += take;
                        N.align_left_ns -= take;
                    } else if (!N.align_done) {
                        // (el promedio todavia refleja el desfase ya corregido)
                    } else if (ahead > 0.5f) {
                        N.pace_debt_ns += 266667;
                        ++N.paced;
                    }
                    // Diagnostico de los primeros 8 s de la sesion (sonido que se corta al llegar a la
                    // seleccion en el primer arranque, pruebas 4f): cuadros, esperas y alargados por segundo.
                    if (N.started_at_us > 0 && N.diag_sec < 8) {
                        const double t = (now_us() - N.started_at_us) / 1e6;
                        if (t >= N.diag_sec + 1) {
                            ++N.diag_sec;
                            netlog("kofxi red: segundo %d: %llu cuadros, esperas %llu (%.0f ms), alargados %llu, adelanto %.2f\n",
                                   N.diag_sec, (unsigned long long)(N.new_frames - N.diag_frames),
                                   (unsigned long long)(N.stalls - N.diag_stalls), (N.stall_us - N.diag_stall_us) / 1000.0,
                                   (unsigned long long)(N.paced - N.diag_paced), ahead);
                            N.diag_frames = N.new_frames;
                            N.diag_stalls = N.stalls;
                            N.diag_stall_us = N.stall_us;
                            N.diag_paced = N.paced;
                        }
                    }
                }
                const double t0 = now_us();
                kofxi_hash_record(c, static_cast<std::int64_t>(N.base_frame) + a.frame);
                const double dt = now_us() - t0;
                N.hash_us += dt;
                if (N.in_episode) N.episode_t0 += dt;  // la huella de prueba no es costo del rollback
                return;
            }
            default:
                break;
        }
    }
}

namespace {
// Escribe las entradas confirmadas: logs/red/sesion-<fecha>-j<n>.inputs ("cuadro p1 p2" en hex).
// Con KOFXI_NET="solo,prefix,replay=<archivo>" la partida se repite sin red en cualquier PC.
void write_inputs(const char* why) {
    if (N.solo || N.rec.empty()) return;
    std::size_t last = N.rec_set.size();
    while (last > 0 && !N.rec_set[last - 1]) --last;
    const std::size_t tail = N.window + N.delay + 2;
    last = last > tail ? last - tail : 0;
    const std::string path = "logs/red/sesion-" + g_stamp + "-j" + std::to_string(N.player + 1) + ".inputs";
    std::FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return;
    std::fprintf(f, "# kofxi entradas de la sesion %s (%s): jugador %d, retraso %u, rollback %u, base %llu, peer %s\n",
                 g_stamp.c_str(), why, N.player + 1, N.delay, N.window, (unsigned long long)N.base_frame,
                 N.peer.c_str());
    for (std::size_t i = 0; i < last; ++i)
        if (N.rec_set[i]) std::fprintf(f, "%zu %04x %04x\n", i, N.rec[i] & 0xFFFFu, N.rec[i] >> 16);
    std::fclose(f);
    netlog("kofxi red: entradas guardadas en %s (%zu cuadros)\n", path.c_str(), last);
}

// Rastro: "cuadro resumen marcas" (marcas: 1 espero a la red, 2 re-simulado, 4 menu abierto,
// 8 ventana sin foco o cambiando de modo).
void write_trace(const char* why) {
    if (N.trace.empty()) return;
    std::size_t last = N.trace_set.size();
    while (last > 0 && !N.trace_set[last - 1]) --last;
    const std::string path = N.replay_path.empty()
        ? "logs/red/sesion-" + g_stamp + "-j" + std::to_string(N.player + 1) + ".trace"
        : N.replay_path.substr(0, N.replay_path.rfind('.')) + "-repeticion.trace";
    std::FILE* f = std::fopen(path.c_str(), "w");
    if (!f) return;
    std::fprintf(f, "# kofxi rastro (%s): cuadro resumen marcas\n", why);
    for (std::size_t i = 0; i < last; ++i)
        if (N.trace_set[i]) std::fprintf(f, "%zu %08x %x\n", i, N.trace[i], N.trace_flags[i]);
    std::fclose(f);
    netlog("kofxi red: rastro guardado en %s (%zu cuadros)\n", path.c_str(), last);
}
}  // namespace

// Sigue atendiendo la red un rato (al terminar), para que el rival reciba las ultimas entradas.
void kofxi_net_linger(int ms) {
    if (!N.on || N.solo || !N.sess) return;
    const auto end = Clock::now() + std::chrono::milliseconds(ms);
    while (Clock::now() < end) {
        gekko_network_poll(N.sess);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

// Cuadros finales cuya entrada del rival puede no haber llegado al salir (se quedan con la prediccion).
unsigned kofxi_net_unconfirmed_tail() { return (N.on && !N.solo) ? N.window + N.delay + 2 : 0; }

void kofxi_net_set_local_delay(unsigned delay) {
    N.adapt_on = false;  // 0.9.17: elegido a mano: el automatico no lo vuelve a cambiar en esta partida
    g_pending_delay = static_cast<int>(std::min(delay, 6u));
}

bool kofxi_net_resume_info(std::string& key_hex, std::string& peer, std::string& carry, unsigned short& port) {
    port = N.port;
    if (!N.on || N.solo || !N.started || N.key_hex.size() != 64 || N.peer.empty()) return false;
    key_hex = N.key_hex;
    peer = N.peer;
    char t[96];
    std::snprintf(t, sizeof t, "%u.%u.%u.%u.%u.%u.%u.%u.%u", N.wins[0], N.wins[1], N.set_wins[0], N.set_wins[1], N.sets[0],
                  N.sets[1], N.streak[0], N.streak[1], static_cast<unsigned>(N.set_id));
    carry = t;
    return true;
}

void kofxi_net_finish_for_resume() {
    N.keep_portmap = true;
    kofxi_net_finish();
    kofxi_udp_close();
}

void kofxi_net_chat_send(const std::string& text) {
    if (!N.on || N.solo || !N.started || N.remote_gone) return;
    const std::string t = chat_clean(reinterpret_cast<const unsigned char*>(text.data()), text.size());
    if (t.empty() || N.chat_out.size() >= 8) return;
    N.chat_out.push_back(t);
    N.chat_new.push_back({N.player, N.my_name, t});
    chat_log(!N.my_name.empty() ? N.my_name : (N.player == 0 ? "P1" : "P2"), t);
}

void kofxi_net_chat_state(bool typing, bool chat_off) {
    const unsigned char st = static_cast<unsigned char>((typing ? 1u : 0u) | (chat_off ? 2u : 0u));
    if (st == N.chat_state) return;
    N.chat_state = st;
    N.chat_state_sent_us = 0;  // sale en el proximo cuadro
}

std::vector<KofxiChatLine> kofxi_net_chat_take() {
    std::vector<KofxiChatLine> out;
    out.swap(N.chat_new);
    return out;
}

bool kofxi_net_back_to_select() {
    if (!N.base || N.solo || !N.started || N.ns_payload.empty() || N.es_open || N.remote_gone) return false;
    N.bs_request = true;
    return true;
}

void kofxi_net_endset_action(int action) {
    if (!N.es_open || N.es_result || N.es_final) return;
    if (action == 1) {
        N.es_choice = N.es_choice == 1 ? 0 : 1;
    } else if (action == 2) {
        N.es_choice = 2;
    } else if (action == 3 || action == 4) {
        if (N.es_choice == 2) return;
        N.es_ft = endset_next_ft(N.es_ft, action == 3 ? 1 : -1);
        if (++N.es_seq == 0) N.es_seq = 1;  // 0 = sin propuesta
        N.es_choice = 0;
        N.es_proposer = 1;
        endset_restart_clock();
    } else {
        return;
    }
    endset_send();  // sale ya; el bombeo la repite
}

void kofxi_net_endset_test_open() {
    const unsigned score[2] = {5, 3};
    N.set_hist = {0, 1, 0, 0, 1, 1, 0, 0};
    ++N.sets[0];
    endset_open(0, score, N.ft ? N.ft : 5);
}

void kofxi_net_goodbye(int reason) {
    if (!N.on || N.solo || N.bye_sent || !N.base) return;
    N.bye_sent = true;
    send_control(kControlBye, static_cast<unsigned char>(reason == 1 ? 1 : 2));
    netlog("kofxi red: aviso de despedida enviado (%s)\n", reason == 1 ? "sale de la partida" : "cierra el juego");
}

// Cierre ordenado (al salir, o antes de relanzar con LEAVE NETPLAY): una sola vez.
void kofxi_net_finish() {
    if (!N.on || N.finished) return;
    N.finished = true;
    if (!N.remote_gone) kofxi_net_goodbye(2);
    kofxi_spect_host_shutdown();
    kofxi_net_watch_beacon_stop();
    kofxi_net_linger(1500);
    if (!N.keep_portmap) kofxi_portmap_close();  // 0.9.21: el puerto que se pidio al router para esta partida
    kofxi_net_report();
    // Repeticiones (fase 11): la pelea que quedo a medias se guarda hasta el ultimo cuadro confirmado.
    if (!N.solo) {
        int last = -1;
        for (std::size_t i = N.rec_set.size(); i-- > 0;)
            if (N.rec_set[i]) {
                last = static_cast<int>(i);
                break;
            }
        kofxi_replay_net_session_end(last);
        int rf = 0, rt = 0;
        if (kofxi_replay_net_pending(rf, rt)) replay_finish(rf, rt);
    }
    write_inputs("al terminar");
    write_trace("al terminar");
}

void kofxi_net_report() {
    if (!N.on) return;
    if (N.solo) {
        netlog("kofxi red: modo solo, %llu cuadros tras el arranque (base %llu)\n",
                     (unsigned long long)N.new_frames, (unsigned long long)N.base_frame);
        return;
    }
    if (!N.sess) {
        netlog("kofxi red: la sesion no llego a empezar\n");
        return;
    }
    GekkoRollbackStats rs{};
    gekko_rollback_stats(N.sess, &rs);
    GekkoNetworkStats ns{};
    if (N.remote_gone && N.have_ns) ns = N.last_ns;
    else gekko_network_stats(N.sess, 1 - N.player, &ns);
    const double secs = N.started_at_us > 0 ? (now_us() - N.started_at_us) / 1e6 : 0.0;
    netlog(
                 "kofxi red: %llu cuadros nuevos, %llu re-simulados en %llu rollbacks (promedio %.2f, max %u "
                 "cuadros); esperas %llu (%.2f s); guardados %llu (fallidos %llu), cargas %llu (%.0f us)\n",
                 (unsigned long long)N.new_frames, (unsigned long long)N.resim_frames,
                 (unsigned long long)rs.total_count, rs.avg_frames, rs.max_frames,
                 (unsigned long long)N.stalls, N.stall_us / 1e6, (unsigned long long)N.saves,
                 (unsigned long long)N.save_fail, (unsigned long long)N.loads,
                 N.loads ? N.load_us / N.loads : 0.0);
    netlog(
                 "kofxi red: rollback: re-simular un cuadro %.2f ms, episodio promedio %.2f ms, peor %.2f ms\n",
                 N.resim_frames ? N.episode_us / N.resim_frames / 1000.0 : 0.0,
                 N.episodes ? N.episode_us / N.episodes / 1000.0 : 0.0, N.episode_max_us / 1000.0);
    netlog(
                 "kofxi red: ping promedio %.1f ms (ultimo %u, variacion %.1f), %.2f kB/s enviados, %.2f kB/s "
                 "recibidos; adelanto promedio %.2f cuadros, cuadros alargados %llu\n",
                 ns.avg_ping, ns.last_ping, ns.jitter, secs > 0 ? N.bytes_sent / 1024.0 / secs : 0.0,
                 secs > 0 ? N.bytes_received / 1024.0 / secs : 0.0,
                 N.ahead_n ? N.ahead_sum / N.ahead_n : 0.0, (unsigned long long)N.paced);
    netlog("kofxi red: enlace: %llu avisos de conexion inestable%s\n", (unsigned long long)N.unstable_events,
           N.remote_reason == 1   ? ", el rival se desconecto"
           : N.remote_reason == 2 ? ", el rival salio de la partida"
           : N.remote_reason == 3 ? ", el rival cerro el juego"
                                  : "");
    netlog("kofxi red: arranque: %s\n", N.state_loaded ? "desde el estado guardado (netplay.state)"
                                         : N.state_want  ? "normal (no se pudo cargar el estado acordado)"
                                                         : "normal");
    netlog("kofxi red: marcador final (solo peleas versus): P1 %u - %u P2\n", N.wins[0], N.wins[1]);
    netlog("kofxi red: cortes en las peleas: %llu esperas de 0,1 s o mas (la mayor %.2f s), %llu huecos de 3 cuadros o "
           "mas entre paquetes del rival (el mayor %.0f cuadros)\n",
           (unsigned long long)N.long_waits, N.longest_wait_us / 1e6, (unsigned long long)N.input_gaps,
           N.longest_gap_us / 16667.0);
    if (N.chan.on())
        netlog("kofxi red: cifrado: %llu paquetes descartados de la direccion del rival (%llu sin la clave o danados, "
               "%llu repetidos)\n",
               (unsigned long long)(N.chan.rejected() + N.chan.replayed()), (unsigned long long)N.chan.rejected(),
               (unsigned long long)N.chan.replayed());
    kofxi_spect_host_report();
    netlog("kofxi red: comprobacion de sincronia: %llu resumenes, %s\n",
                 (unsigned long long)N.checksums,
                 N.desyncs ? "HUBO DESINCRONIZACION" : "sin diferencias");
    if (N.sim)
        netlog("kofxi red: red simulada: %llu paquetes, %llu perdidos a proposito\n",
                     (unsigned long long)N.sim_sent, (unsigned long long)N.sim_dropped);
}

std::string kofxi_net_gaps_text(const KofxiNetStatus& s) {
    // Como cvs2: una red normal deja algunos huecos por partida; se muestran desde 10.
    std::string t;
    if (s.long_waits) {
        char b[64];
        std::snprintf(b, sizeof b, "%llu WAIT%s OVER 0.1 S (LONGEST %.1f S)", s.long_waits, s.long_waits == 1 ? "" : "S",
                      s.longest_wait_ms / 1000.0);
        t = b;
    }
    if (s.input_gaps >= 10) {
        char b[64];
        std::snprintf(b, sizeof b, "%llu INPUT GAPS (LONGEST %u FRAMES)", s.input_gaps, s.longest_gap_frames);
        t += (t.empty() ? "" : ", ") + std::string(b);
    }
    return t.empty() ? std::string() : "CONNECTION: " + t;
}
