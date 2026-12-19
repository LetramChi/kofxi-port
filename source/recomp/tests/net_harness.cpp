// Banco de prueba nativo de kofxi_net.cpp (fase 9.1), sin el juego: un "juego" minimo con la misma
// forma que el real (el punto de cuadro atiende la cola de GekkoNet; cargar un estado re-entra al
// punto con una excepcion, como kofxi_state_resume). Dos procesos se conectan por UDP local con red
// simulada; al final cada uno escribe la huella corregida de cada cuadro y la compara con la que
// resulta de aplicar las entradas sin red.
//
//   net_harness <jugador 0|1> <cuadros> <archivo>   con KOFXI_NET / KOFXI_NET_SIM definidas
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <thread>
#include <vector>

#include "kofxi_net.h"
#include "dream/runtime/sh4/ctx.h"

namespace dream { class System {}; }
namespace dream::aica { bool g_mixer_skip_dsp = false, g_mixer_quiet = false; }

namespace {
struct Game {
    std::int64_t frame = 0;
    std::uint64_t h = 0x9E3779B97F4A7C15ull;
    void step(std::uint16_t a, std::uint16_t b) {
        h ^= (std::uint64_t(a) << 16 | b) + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
        h *= 0xFF51AFD7ED558CCDull;
        ++frame;
    }
} G;
struct Resume {};
std::vector<Game> slots(64);
std::map<std::int64_t, std::uint64_t> hashes;
int g_player = 0;
std::uint64_t loads = 0;

// Entrada local de prueba: cambia a menudo para provocar errores de prediccion.
std::uint16_t pattern(int player, std::int64_t f) {
    const std::uint32_t x = static_cast<std::uint32_t>(f / (player ? 7 : 5)) * 2654435761u;
    return static_cast<std::uint16_t>(~((x >> 13) & 0x0FF0u));  // activo bajo
}
}  // namespace

bool kofxi_ring_save(dream::System&, unsigned slot, unsigned) { slots.at(slot) = G; return true; }
bool kofxi_ring_load(dream::System&, unsigned slot) { G = slots.at(slot); ++loads; return true; }
[[noreturn]] void kofxi_state_resume(dream::System&, std::uint32_t) { throw Resume{}; }
void kofxi_dsp_keep_capture(dream::System&) {}
void kofxi_dsp_keep_restore(dream::System&) {}
void kofxi_hash_record(dream::sh4::Ctx&, std::int64_t frame) { hashes[frame] = G.h; }
std::uint16_t kofxi_net_local_buttons() { return pattern(g_player, G.frame); }
bool kofxi_autojoin_step(const unsigned char*, std::uint64_t, std::uint16_t out[2], char* note, std::size_t) {
    out[0] = out[1] = 0xFFFF;
    if (note) note[0] = 0;
    return true;
}
std::uint32_t kofxi_match_signature(const unsigned char*) { return 0; }
std::uint32_t kofxi_scene_word(const unsigned char*) { return 0; }
void kofxi_team_ids(const unsigned char*, unsigned, unsigned out[3]) { out[0] = out[1] = out[2] = 0; }
const char* kofxi_char_name(unsigned) { return nullptr; }
// Estado de arranque (9.3): el "juego" entero cabe en G.
bool kofxi_state_save(dream::System&, std::vector<std::uint8_t>& out) {
    out.resize(sizeof G);
    std::memcpy(out.data(), &G, sizeof G);
    return true;
}
void kofxi_state_load(dream::System&, const std::vector<std::uint8_t>& in) {
    if (in.size() == sizeof G) std::memcpy(&G, in.data(), sizeof G);
}
bool kofxi_state_safe_point(dream::System&) { return true; }
bool kofxi_state_save_portable(dream::System& s, std::vector<std::uint8_t>& out) { return kofxi_state_save(s, out); }
void kofxi_state_load_portable(dream::System& s, const std::vector<std::uint8_t>& in) { kofxi_state_load(s, in); }
std::string kofxi_state_section_hashes(const std::vector<std::uint8_t>&) { return "harness"; }
std::uint64_t kofxi_state_agree_hash(const std::vector<std::uint8_t>& d) {
    std::uint64_t h = 0xCBF29CE484222325ull;
    for (auto b : d) h = (h ^ b) * 0x100000001B3ull;
    return h ? h : 1;
}

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    g_player = std::atoi(argv[1]);
    const std::int64_t frames = std::atoll(argv[2]);
    int delay = 2;
    if (const char* e = std::getenv("KOFXI_NET"); e && std::strstr(e, "delay=")) delay = std::atoi(std::strstr(e, "delay=") + 6);
    dream::System sys;
    dream::sh4::Ctx c{};
    auto next = std::chrono::steady_clock::now();
    // 0.9.21: con KOFXI_HARNESS_CHECKSUM el resumen que se compara con el rival es el del juego simulado, y
    // KOFXI_HARNESS_CORRUPT=<cuadro> altera el estado de este lado en ese cuadro (una desincronizacion provocada).
    if (std::getenv("KOFXI_HARNESS_CHECKSUM"))
        g_kofxi_net_checksum_hook = [](int) { const auto r = static_cast<std::uint32_t>(G.h ^ (G.h >> 32)); return r ? r : 1u; };
    static const long long corrupt_at = std::getenv("KOFXI_HARNESS_CORRUPT") ? std::atoll(std::getenv("KOFXI_HARNESS_CORRUPT")) : -1;
    static const bool expect_desync = std::getenv("KOFXI_HARNESS_EXPECT_DESYNC") != nullptr;
    if (!kofxi_net_on()) return 2;
    // 0.9.17: con retrasos distintos (automatico) un lado termina antes y el otro queda congelado esperando:
    // al irse el rival se pasa directo a la comprobacion.
    struct Gone {};
    kofxi_net_set_host_wait([] {
        KofxiNetStatus st;
        if (kofxi_net_status(st) && st.remote_gone) throw Gone{};
    });
    for (;;) {
        try {
            for (;;) {
                kofxi_net_frame_point(c, sys);
                if (G.frame >= frames) goto done;
                // Prueba de despedida (fase 9.1): KOFXI_HARNESS_QUIT=<cuadro> sale antes, como al cerrar
                // el juego; KOFXI_HARNESS_DIE=<cuadro> termina sin despedirse (como un corte).
                static const long long quit_at = std::getenv("KOFXI_HARNESS_QUIT") ? std::atoll(std::getenv("KOFXI_HARNESS_QUIT")) : -1;
                static const long long die_at = std::getenv("KOFXI_HARNESS_DIE") ? std::atoll(std::getenv("KOFXI_HARNESS_DIE")) : -1;
                if (quit_at >= 0 && G.frame == quit_at && !kofxi_net_resim()) {
                    kofxi_net_goodbye(1);
                    kofxi_net_finish();
                    std::printf("jugador %d: salio en el cuadro %lld\n", g_player, (long long)G.frame);
                    std::fflush(stdout);
                    std::_Exit(0);
                }
                if (die_at >= 0 && G.frame == die_at && !kofxi_net_resim()) std::_Exit(0);
                // KOFXI_HARNESS_PAUSE=<cuadro>: se detiene 2 s sin atender la red (como un corte breve).
                static const long long pause_at = std::getenv("KOFXI_HARNESS_PAUSE") ? std::atoll(std::getenv("KOFXI_HARNESS_PAUSE")) : -1;
                if (pause_at >= 0 && G.frame == pause_at && !kofxi_net_resim()) {
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                    next = std::chrono::steady_clock::now();
                }
                // 0.9.20: chat. Cada lado manda tres lineas seguidas; las del otro tienen que llegar una vez y en orden.
                static bool chat_sent = false;
                if (!chat_sent && G.frame >= 300 && !kofxi_net_resim()) {
                    chat_sent = true;
                    for (int i = 1; i <= 3; ++i) kofxi_net_chat_send("hello " + std::to_string(i) + " from p" + std::to_string(g_player + 1) + "?");
                    // 0.9.25: una linea larga (100 caracteres) tiene que llegar entera.
                    std::string longline = "long p" + std::to_string(g_player + 1) + " ";
                    while (longline.size() < 100) longline += static_cast<char>('a' + longline.size() % 26);
                    kofxi_net_chat_send(longline);
                }
                for (const auto& l : kofxi_net_chat_take()) {
                    std::printf("chat: P%d %s: %s\n", l.side + 1, l.name.c_str(), l.text.c_str());
                    std::fflush(stdout);
                }
                // 0.9.24: estado del chat. P1 "escribe" entre los cuadros 600 y 900; P2 apaga su chat desde el 600.
                // Cada lado anota una vez lo que ve del otro.
                if (!kofxi_net_resim()) {
                    if (g_player == 0) kofxi_net_chat_state(G.frame >= 600 && G.frame < 900, false);
                    else kofxi_net_chat_state(false, G.frame >= 600);
                    static bool saw_typing = false, saw_stop = false, saw_off = false;
                    KofxiNetStatus cs;
                    if (kofxi_net_status(cs)) {
                        if (cs.peer_typing && !saw_typing) { saw_typing = true; std::printf("chat-state: peer typing\n"); }
                        if (saw_typing && !cs.peer_typing && !saw_stop) { saw_stop = true; std::printf("chat-state: peer stopped\n"); }
                        if (cs.peer_chat_off && !saw_off) { saw_off = true; std::printf("chat-state: peer chat off\n"); }
                        std::fflush(stdout);
                    }
                }
                // 0.9.25: fin de set. KOFXI_HARNESS_ENDSET=<cuadro> abre la votacion en los dos lados;
                // KOFXI_HARNESS_ENDSET_DO="cuadro:accion,..." (new, leave, next, prev) es lo que hace este lado. Al
                // decidirse se anota el resultado y el proceso termina (la votacion no toca la simulacion).
                if (const char* eo = std::getenv("KOFXI_HARNESS_ENDSET"); eo && !kofxi_net_resim()) {
                    static bool opened = false;
                    if (!opened && G.frame >= std::atoll(eo)) {
                        opened = true;
                        kofxi_net_endset_test_open();
                    }
                    if (const char* ed = std::getenv("KOFXI_HARNESS_ENDSET_DO")) {
                        std::string list = std::string(ed) + ",";
                        for (std::size_t at = 0, comma; (comma = list.find(',', at)) != std::string::npos; at = comma + 1) {
                            const std::string item = list.substr(at, comma - at);
                            const auto colon = item.find(':');
                            if (colon == std::string::npos || std::atoll(item.c_str()) != G.frame) continue;
                            const std::string a = item.substr(colon + 1);
                            kofxi_net_endset_action(a == "new" ? 1 : a == "leave" ? 2 : a == "next" ? 3 : a == "prev" ? 4 : 0);
                        }
                    }
                    KofxiNetStatus es;
                    static bool said_new = false, said_done = false;
                    // 0.9.26: NEW SET en la misma sesion: se sigue jugando; al final se comparan los dos lados.
                    if (opened && kofxi_net_status(es) && es.endset_result == 1 && !es.remote_gone) {
                        if (!said_new) {
                            said_new = true;
                            std::printf("endset: NEW %s\n", es.endset_next_ft ? ("FT" + std::to_string(es.endset_next_ft)).c_str() : "CASUAL");
                            std::fflush(stdout);
                        }
                    } else if (!said_done && kofxi_net_status(es) && es.newset_count > 0) {
                        said_done = true;
                        std::printf("newset: set nuevo en la misma sesion\n");
                        std::fflush(stdout);
                    } else if (opened && kofxi_net_status(es) && es.endset_result) {
                        if (es.endset_result == 1)
                            std::printf("endset: NEW %s\n", es.endset_next_ft ? ("FT" + std::to_string(es.endset_next_ft)).c_str() : "CASUAL");
                        else
                            std::printf("endset: END why %d\n", es.endset_why);
                        std::fflush(stdout);
                        kofxi_net_finish();
                        std::_Exit(0);
                    }
                }
                // 0.9.26: BACK TO SELECT. KOFXI_HARNESS_BACKSEL=<cuadro>: el anfitrion lo pide en ese cuadro; los dos
                // lados anotan cuando vuelven y al final se comparan las huellas.
                if (const char* bs = std::getenv("KOFXI_HARNESS_BACKSEL"); bs && !kofxi_net_resim()) {
                    static bool asked = false, said = false;
                    if (!asked && *bs && G.frame >= std::atoll(bs)) {
                        asked = true;
                        std::printf("backsel: pedido %s\n", kofxi_net_back_to_select() ? "OK" : "rechazado");
                        std::fflush(stdout);
                    }
                    KofxiNetStatus bst;
                    if (!said && kofxi_net_status(bst) && bst.backselect_count > 0) {
                        said = true;
                        std::printf("backsel: vuelta a la seleccion\n");
                        std::fflush(stdout);
                    }
                }
                if (expect_desync) {  // tras detectarla sigue 90 cuadros: el otro lado tambien tiene que verla
                    static long long seen_at = -1;
                    KofxiNetStatus st;
                    if (seen_at < 0 && kofxi_net_status(st) && st.desync) seen_at = G.frame;
                    if (seen_at >= 0 && G.frame >= seen_at + 90) goto done;
                }
                if (G.frame == corrupt_at) G.h ^= 0xDEADull;  // tambien al re-simular: la diferencia es de este lado
                G.step(g_kofxi_net_inputs[0], g_kofxi_net_inputs[1]);
                if (!kofxi_net_resim()) {
                    next += std::chrono::microseconds(16667) +
                            std::chrono::nanoseconds(kofxi_net_take_pace_debt_ns());
                    std::this_thread::sleep_until(next);
                }
            }
        } catch (const Resume&) {
        } catch (const Gone&) {
            goto done;
        }
    }
done:
    if (KofxiNetStatus ns; (std::getenv("KOFXI_HARNESS_ENDSET") || std::getenv("KOFXI_HARNESS_BACKSEL")) &&
                           kofxi_net_status(ns) && (ns.newset_count > 0 || ns.backselect_count > 0)) {
        // 0.9.26: hubo set nuevo en la sesion: se escriben las huellas para comparar con el otro lado.
        kofxi_net_finish();
        if (FILE* o = std::fopen(argv[3], "w")) {
            for (auto& [f, h] : hashes) std::fprintf(o, "%lld %016llx\n", (long long)f, (unsigned long long)h);
            std::fclose(o);
        }
        std::printf("newset: huellas en %s\n", argv[3]);
        std::fflush(stdout);
        std::_Exit(0);
    }
    if (std::getenv("KOFXI_HARNESS_ENDSET")) {
        KofxiNetStatus es;
        for (int i = 0; i < 200 && kofxi_net_status(es) && !es.endset_result; ++i)  // el anfitrion espera medio segundo
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if (kofxi_net_status(es) && es.endset_result == 2) std::printf("endset: END why %d\n", es.endset_why);
        else if (kofxi_net_status(es) && es.endset_result == 1) std::printf("endset: NEW FT%u\n", es.endset_next_ft);
        else std::printf("endset: sin decision\n");
        std::fflush(stdout);
        kofxi_net_finish();
        std::_Exit(0);
    }
    if (expect_desync) {
        KofxiNetStatus st;
        const bool got = kofxi_net_status(st) && st.desync;
        std::printf("jugador %d: sigue FT%u %u-%u, racha %u-%u, sets %u-%u\n", g_player, st.ft, st.score[0], st.score[1],
                    st.streak[0], st.streak[1], st.sets[0], st.sets[1]);  // 0.9.22: lo que trae carry=
        if (got) std::printf("jugador %d: desincronizacion detectada en el cuadro %llu\n", g_player, st.desync_frame);
        else std::printf("jugador %d: NO se detecto la desincronizacion\n", g_player);
        std::fflush(stdout);
        kofxi_net_finish();
        std::_Exit(got ? 0 : 1);
    }
    kofxi_net_finish();
    // Huella esperada: cada jugador aplica en f la entrada que muestreo en f - delay.
    Game ref;
    std::uint64_t bad = 0, checked = 0;
    std::int64_t first_bad = -1;
    const std::int64_t checked_to = frames - static_cast<std::int64_t>(kofxi_net_unconfirmed_tail());
    for (std::int64_t f = 0; f < frames; ++f) {
        auto it = hashes.find(f);
        if (it != hashes.end() && f < checked_to) {
            ++checked;
            if (it->second != ref.h) {
                if (first_bad < 0) first_bad = f;
                ++bad;
            }
        }
        const std::uint16_t a = f >= delay ? pattern(0, f - delay) : 0xFFFFu;
        const std::uint16_t b = f >= delay ? pattern(1, f - delay) : 0xFFFFu;
        ref.step(a, b);
    }
    if (FILE* o = std::fopen(argv[3], "w")) {
        for (auto& [f, h] : hashes) std::fprintf(o, "%lld %016llx\n", (long long)f, (unsigned long long)h);
        std::fclose(o);
    }
    std::printf("jugador %d: %llu cuadros revisados, %llu distintos de la referencia (primero %lld), %llu cargas\n",
                g_player, (unsigned long long)checked, (unsigned long long)bad, (long long)first_bad,
                (unsigned long long)loads);
    std::fflush(stdout);
    // Con retraso automatico (adapt=) la referencia de retraso fijo no aplica: se comparan los archivos de los dos lados.
    const char* e = std::getenv("KOFXI_NET");
    if (e && std::strstr(e, "adapt=")) {
        std::printf("jugador %d: retraso automatico: comparar %s con el del rival\n", g_player, argv[3]);
        std::fflush(stdout);
        std::_Exit(0);
    }
    std::_Exit(bad ? 1 : 0);
}
