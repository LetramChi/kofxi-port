// Prueba del transporte de espectadores (9.9.2) sin el juego: dos procesos por UDP local.
//   test_spectate host PUERTO PERDIDA%   juego falso de 60 cuadros por segundo con espectadores
//   test_spectate watch PUERTO           espectador: comprueba el estado y cada cuadro
// El estado falso son 26 MB que se comprimen como el real; las entradas y huellas siguen una formula.
#include "kofxi_replay.h"
#include "kofxi_spectate.h"
#include "kofxi_udp.h"

#include <gekkonet.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace dream { class System {}; }

static std::uint32_t input_of(int f) { return static_cast<std::uint32_t>(f) * 2654435761u; }
static std::uint32_t hash_of(int f) { return (static_cast<std::uint32_t>(f) ^ 0xABCDEFu) | 1u; }
static void fake_state(std::vector<std::uint8_t>& out, int frame) {
    out.resize(26u << 20);
    std::uint32_t x = 0x12345678u ^ static_cast<std::uint32_t>(frame);
    for (std::size_t i = 0; i < out.size(); i += 64) {  // comprimible pero no trivial
        x = x * 1664525u + 1013904223u;
        std::memset(out.data() + i, static_cast<int>(x >> 24), 64);
        out[i] = static_cast<std::uint8_t>(x);
    }
}

// ---- lo que el modulo usa del resto del juego ----
int g_frame_now = 0;
bool kofxi_state_save_portable(dream::System&, std::vector<std::uint8_t>& out) {
    fake_state(out, g_frame_now);
    return true;
}
std::vector<std::uint8_t> kofxi_replay_state_buffer() { return {}; }
void kofxi_replay_state_buffer_return(std::vector<std::uint8_t>&&) {}
#ifndef SPECT_REAL_LOBBY  // con la sala de verdad (prueba por codigo contra el servidor local)
std::string kofxi_net_clean_name(const std::string& n) { return n; }
std::string kofxi_net_fingerprint() { return "prueba"; }
bool kofxi_net_watch_beacon_take(std::vector<std::string>&, std::string&) { return false; }
bool kofxi_net_watch_lookup(const std::string&, const std::string&, unsigned short&, std::vector<std::string>&,
                            std::string&, std::string& e) { e = "SIN SERVIDOR EN LA PRUEBA"; return false; }
bool kofxi_net_watch_repeat() { return false; }
#else
#include "kofxi_net_lobby.h"
#endif

static int g_live = 0;
static std::int64_t g_f0 = -1;
static std::uint64_t g_frames = 0, g_bad = 0;
static bool g_state_ok = false;
bool kofxi_replay_live_begin(KofxiReplayFile&& f) {
    std::vector<std::uint8_t> want;
    fake_state(want, static_cast<int>(f.f0));
    g_state_ok = f.state == want;
    g_f0 = f.f0;
    g_live = 2;
    std::printf("espectador: estado del cuadro %lld %s (%zu bytes)\n", static_cast<long long>(f.f0),
                g_state_ok ? "IGUAL" : "DISTINTO", f.state.size());
    return true;
}
void kofxi_replay_live_feed(const std::vector<std::uint32_t>& in, const std::vector<std::uint32_t>& h) {
    for (std::size_t i = 0; i < in.size(); ++i) {
        const int f = static_cast<int>(g_f0 + static_cast<std::int64_t>(g_frames));
        if (in[i] != input_of(f) || h[i] != hash_of(f)) ++g_bad;
        ++g_frames;
    }
}
void kofxi_replay_live_end() {}
int kofxi_replay_live_state() { return g_live; }
std::uint32_t kofxi_replay_live_buffered() { return 0; }
bool kofxi_replay_write_file(const std::string&, const KofxiReplayFile&, std::string&) { return false; }
bool kofxi_replay_live_desync() { return false; }

// ---- red con perdida (solo del anfitrion al espectador) ----
static GekkoNetAdapter* g_udp = nullptr;
static double g_loss = 0;
static std::mt19937 g_rng(7);
static std::uint64_t g_sent = 0, g_dropped = 0;
static void lossy_send(GekkoNetAddress* a, const char* d, int n) {
    ++g_sent;
    if (std::uniform_real_distribution<double>(0, 100)(g_rng) < g_loss) {
        ++g_dropped;
        return;
    }
    g_udp->send_data(a, d, n);
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[1];
#ifdef SPECT_REAL_LOBBY
    if (mode == "fp") {  // huella, para crear la sala con la misma version
        std::printf("%s\n", kofxi_net_fingerprint().c_str());
        return 0;
    }
#endif
    const auto port = static_cast<unsigned short>(std::atoi(argv[2]));
    if (mode == "host") {
        g_loss = argc > 3 ? std::atof(argv[3]) : 0.0;
        g_udp = kofxi_udp_adapter(port);
        if (!g_udp) return 3;
        static GekkoNetAdapter lossy{lossy_send, g_udp->receive_data, g_udp->free_data};
        KofxiSpectHostSource src;
        src.confirmed = [] { return g_frame_now - 14; };
        src.frame = [](int f, std::uint32_t& in, std::uint32_t& h) {
            if (f < 0 || f > g_frame_now - 14) return false;
            in = input_of(f);
            h = hash_of(f);
            return true;
        };
        src.trace_now = [](int f) { return hash_of(f); };
#ifdef SPECT_REAL_LOBBY
        kofxi_spect_host_init(&lossy, kofxi_net_fingerprint(), "UNO", "DOS", src);
#else
        kofxi_spect_host_init(&lossy, "prueba", "UNO", "DOS", src);
#endif
#ifdef SPECT_REAL_LOBBY
        if (argc > 5) kofxi_net_watch_beacon_start(argv[4], argv[5]);  // codigo y clave de la sala
#endif
        dream::System sys;
        const auto t0 = std::chrono::steady_clock::now();
        for (g_frame_now = 0; std::chrono::steady_clock::now() - t0 < std::chrono::seconds(40); ++g_frame_now) {
            int n = 0;
            GekkoNetResult** r = g_udp->receive_data(&n);
            for (int i = 0; i < n; ++i) {
                kofxi_spect_host_packet(r[i]->addr.data, r[i]->addr.size, static_cast<const unsigned char*>(r[i]->data),
                                        r[i]->data_len);
                g_udp->free_data(r[i]->addr.data);
                g_udp->free_data(r[i]->data);
                g_udp->free_data(r[i]);
            }
            kofxi_spect_host_frame(sys, g_frame_now, true);
            std::this_thread::sleep_until(t0 + std::chrono::microseconds(16683) * (g_frame_now + 1));
        }
        kofxi_spect_host_report();
        kofxi_spect_host_shutdown();
#ifdef SPECT_REAL_LOBBY
        kofxi_net_watch_beacon_stop();
#endif
        std::printf("anfitrion: %d cuadros, %llu paquetes, %llu perdidos a proposito\n", g_frame_now,
                    static_cast<unsigned long long>(g_sent), static_cast<unsigned long long>(g_dropped));
        return 0;
    }
    std::string err;
    const std::string target = argc > 3 ? "code:" + std::string(argv[3]) : "127.0.0.1:" + std::to_string(port);
    if (!kofxi_spect_watch_start(target, "MIRON", err)) {
        std::printf("no empezo: %s\n", err.c_str());
        return 3;
    }
    const auto t0 = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - t0 < std::chrono::seconds(argc > 3 ? 40 : 30)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        const KofxiSpectStatus st = kofxi_spect_watch_status();
        std::printf("  %.1f s: fase %d, %s, cuadros %llu\n",
                    std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), st.phase,
                    st.line.c_str(), static_cast<unsigned long long>(g_frames));
        if (st.phase >= 4) break;
    }
    g_live = 3;  // como si saliera con Esc
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    kofxi_spect_watch_stop();
    const bool ok = g_state_ok && g_frames > 600 && g_bad == 0;
    std::printf("resultado: estado %s, %llu cuadros, %llu distintos -> %s\n", g_state_ok ? "igual" : "DISTINTO",
                static_cast<unsigned long long>(g_frames), static_cast<unsigned long long>(g_bad), ok ? "ok" : "FALLA");
    return ok ? 0 : 1;
}
