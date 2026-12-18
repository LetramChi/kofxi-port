// Simulacion de las repeticiones (fase 11): un sistema falso (recomp/tests/replay_sim/dream/runtime/system.h)
// y un juego falso cuya memoria depende de los botones. Graba una pelea sin red y otra en red, las
// reproduce y comprueba que llegan al mismo estado, que se vuelve al juego y que se detecta una
// repeticion alterada. Se compila nativo: make replay-sim-test
#include "kofxi_replay.h"
#include "kofxi_cheats.h"
#include "kofxi_input_snap.h"
#include "dream/runtime/system.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <stdexcept>
// ---- stubs del resto del juego ----
struct Resume {};
bool kofxi_state_save_portable(dream::System& s, std::vector<std::uint8_t>& out) { out.assign(s.memory.r.begin(), s.memory.r.end()); return true; }
void kofxi_state_load_portable(dream::System& s, const std::vector<std::uint8_t>& in) { if (in.size() != s.memory.r.size()) throw std::runtime_error("x"); std::memcpy(s.memory.r.data(), in.data(), in.size()); }
[[noreturn]] void kofxi_state_resume(dream::System&, std::uint32_t) { throw Resume{}; }
static unsigned rd(const unsigned char* r, unsigned a, unsigned n) { unsigned v=0; for (unsigned i=0;i<n;i++) v|=r[a+i]<<(8*i); return v; }
std::uint32_t kofxi_match_signature(const unsigned char* ram) { return rd(ram, 0x27CB64, 2) | 1u << 16 | 2u << 20; }
void kofxi_team_ids(const unsigned char*, unsigned side, unsigned out[3]) { out[0]=side; out[1]=30; out[2]=31; }
const char* kofxi_char_name(unsigned id) { static const char* n[] = {"ASH","OSWALD"}; return id < 2 ? n[id] : id==30 ? "KYO" : "IORI"; }
static int g_stub_leader[2] = {0, 2};  // P1: primer miembro, P2: el tercero (como Tizoc en el ejemplo)
int kofxi_team_leader(const unsigned char*, unsigned side) { return g_stub_leader[side]; }
void kofxi_team_state(const unsigned char*, unsigned, bool ko[3], unsigned place[3], int& on_screen) {
    for (unsigned i = 0; i < 3; ++i) { ko[i] = false; place[i] = i; }
    on_screen = -1;
}
bool kofxi_versus_active() { return false; }
bool g_kofxi_net_inputs_on = false; std::uint16_t g_kofxi_net_inputs[2] = {0xFFFF, 0xFFFF};
bool kofxi_net_on() { return false; }
static KofxiInputSnap g_snap;
KofxiInputSnap kofxi_input_capture() { return g_snap; }
void kofxi_input_apply(const KofxiInputSnap& s) { g_snap = s; }
namespace kofxi {
static CheatOptions g_c; static CheatRuntime g_rt; static bool g_netrules = false;
const CheatOptions& cheats() noexcept { return g_c; }
CheatRuntime cheat_runtime() noexcept { g_rt.options = g_c; return g_rt; }
void set_cheat_runtime(const CheatRuntime& r) noexcept { g_rt = r; g_c = r.options; }
void set_replay_net_rules(bool on) noexcept { g_netrules = on; }
void set_replay_cheat_lock(bool) {}
}
// ---- juego falso ----
// 0.9.16: "otra version" que simula distinto entre estos cuadros de la repeticion (fotos de la memoria)
static std::uint32_t g_variant_from = 0xFFFFFFFFu, g_variant_to = 0;
static bool variant_now() {
    const auto st = kofxi_replay_status();
    return st.playing && st.frame >= g_variant_from && st.frame < g_variant_to;
}
dream::System S;
std::uint64_t vblank = 1000;
void set_scene(unsigned v) {
    S.memory.r[0x27CB64] = v & 0xFF; S.memory.r[0x27CB65] = v >> 8;
    // 0.9.16: la grabacion empieza cuando hay un luchador en la tabla de objetos (aqui, con la pelea).
    const std::uint32_t obj = v == 0x0303 ? 0x8C400000u : 0u;
    std::memcpy(&S.memory.r[0x217FD0], &obj, 4);
    S.memory.r[0x4000DD] = 0x01;
}
// un cuadro: punto de cuadro (puede "reanudar"), vblank con botones, logica que depende de los botones
int frame(std::uint16_t p1, std::uint16_t p2) {
    for (;;) { try { kofxi_replay_frame_point(S); break; } catch (Resume&) { continue; } }
    // el contador de vblank vive en el estado (como sys.spg.frames()): se restaura al cargar
    std::uint64_t vb = 0; std::memcpy(&vb, &S.memory.r[0x300000], 8); vb = vb ? vb + 1 : 1000; std::memcpy(&S.memory.r[0x300000], &vb, 8);
    vblank = vb;
    kofxi_replay_vblank_p2(vblank, p2);
    kofxi_replay_vblank_p1(vblank, p1);
    // "juego": la posicion de cada lado depende de los botones; un contador de cuadros
    unsigned x = rd(S.memory.r.data(), 0x100000, 4);
    x = x * 31 + p1 * 7 + p2 * 13 + 1 + (variant_now() ? 5u : 0u);
    std::memcpy(&S.memory.r[0x100000], &x, 4);
    S.memory.r[0x200000 + (x % 4096)] ^= static_cast<unsigned char>(p1);
    return 0;
}
// ---- pelea en red simulada: la entrada la fija la sesion por cuadro del juego ----
int net_game_frame(std::uint16_t a, std::uint16_t b) {
    unsigned x = rd(S.memory.r.data(), 0x100000, 4);
    x = x * 31 + a * 7 + b * 13 + 1 + (variant_now() ? 5u : 0u);
    std::memcpy(&S.memory.r[0x100000], &x, 4);
    return 0;
}
int net_test(bool corrupt_start) {
    namespace fs = std::filesystem;
    fs::remove_all("replays");
    kofxi_replay_configure("replays", "9.9", true);
    std::vector<std::uint32_t> rec, trace;
    std::memset(&S.memory.r[0x100000], 0, 4);
    set_scene(0x0100);
    int f = 0;
    int start = -1, end = -1;
    for (; f < 1200; ++f) {
        if (f == 100) set_scene(0x0303);
        if (f == 800) set_scene(0x0500);
        const std::uint32_t in = static_cast<std::uint32_t>(0xFFFF ^ (f % 13)) | static_cast<std::uint32_t>(0xFFFF ^ (f % 5)) << 16;
        rec.push_back(in);
        const unsigned scene = rd(S.memory.r.data(), 0x27CB64, 2);
        static unsigned prev = 0;
        if (scene == 0x0303 && prev != 0x0303) {
            start = f;
            kofxi_replay_net_set_tag(12345u, 5, 3, 2, 0);  // 0.9.25: tercera pelea de un FT5 que va 2 - 0
            kofxi_replay_net_begin(S, f, trace[f - 1], 0, "PABLO", "TORTITA");
        }
        if (scene != 0x0303 && prev == 0x0303) { end = f; kofxi_replay_net_end(f); }
        prev = scene;
        int rf, rt;
        if (kofxi_replay_net_pending(rf, rt) && f >= rt + 60) {
            std::vector<std::uint32_t> i2(rec.begin() + rf, rec.begin() + rt + 1), t2(trace.begin() + rf, trace.begin() + rt + 1);
            std::uint32_t st = trace[rf - 1];
            if (corrupt_start) st ^= 1;  // un rollback corrigio el inicio despues
            kofxi_replay_net_finish(i2, t2, st);
        }
        if (f > 0) kofxi_replay_net_key(S, f, trace[f - 1]);
        net_game_frame(static_cast<std::uint16_t>(in), static_cast<std::uint16_t>(in >> 16));
        // GekkoNet: AdvanceEvent(f) y despues SaveEvent(f): el rastro f es el final del cuadro f.
        trace.push_back(kofxi_replay_ram_hash(S.memory.r.data(), f, static_cast<unsigned>(f % 16)));
    }
    kofxi_replay_shutdown(5000);
    auto list = kofxi_replay_list();
    std::printf("red%s: inicio %d fin %d, repeticiones %zu", corrupt_start ? " (inicio corregido)" : "", start, end, list.size());
    if (list.empty()) { std::printf("\n"); return corrupt_start ? 0 : 1; }
    std::printf("  %s %s VS %s %u cuadros, set %u FT%u pelea %u %u-%u\n", list[0].kind.c_str(), list[0].p1.c_str(),
                list[0].p2.c_str(), list[0].frames, list[0].set_id, list[0].set_ft, list[0].set_fight, list[0].set_score[0],
                list[0].set_score[1]);
    if (!corrupt_start && (list[0].set_id != 12345u || list[0].set_ft != 5 || list[0].set_fight != 3 ||
                           list[0].set_score[0] != 2 || list[0].set_score[1] != 0)) {
        std::printf("FALLA: la repeticion no guardo su set\n");
        return 1;
    }
    // reproducir sin red: el juego lee g_kofxi_net_inputs (los pone la repeticion en el punto de cuadro)
    std::string err;
    kofxi_replay_play(list[0].path, err);
    int n = 0; bool desync = false; unsigned x_last = 0;
    while (kofxi_replay_playing() && n < 3000) {
        for (;;) { try { kofxi_replay_frame_point(S); break; } catch (Resume&) { continue; } }
        if (!kofxi_replay_playing()) break;
        net_game_frame(g_kofxi_net_inputs[0], g_kofxi_net_inputs[1]);
        if (kofxi_replay_status().desync) desync = true;
        x_last = rd(S.memory.r.data(), 0x100000, 4);
        ++n;
    }
    std::printf("  reproducida: %d cuadros, desincronizada=%d, entradas de red al volver=%d\n", n, desync, g_kofxi_net_inputs_on);
    if (desync || g_kofxi_net_inputs_on || corrupt_start) return 1;
    // 0.9.16: otra simulacion entre los cuadros 100 y 150: se separa y la foto del cuadro 300 la corrige.
    g_variant_from = 100; g_variant_to = 150;
    kofxi_replay_play(list[0].path, err);
    n = 0; bool sep = false, back = false; unsigned x_end = 0;
    while (kofxi_replay_playing() && n < 3000) {
        for (;;) { try { kofxi_replay_frame_point(S); break; } catch (Resume&) { continue; } }
        if (!kofxi_replay_playing()) break;
        const auto st = kofxi_replay_status();
        if (st.desync) sep = true;
        if (sep && !st.desync && st.frame > 300) back = true;
        net_game_frame(g_kofxi_net_inputs[0], g_kofxi_net_inputs[1]);
        x_end = rd(S.memory.r.data(), 0x100000, 4);
        ++n;
    }
    g_variant_from = 0xFFFFFFFFu; g_variant_to = 0;
    std::printf("  con otra simulacion: se separo=%d, la foto la corrigio=%d, mismo final=%d\n", sep, back, x_end == x_last);
    return sep && back && x_end == x_last ? 0 : 1;
}
int main() {
    namespace fs = std::filesystem;
    fs::remove_all("replays");
    kofxi_replay_configure("replays", "9.9", true);
    // menu, luego pelea de 600 cuadros con botones variados, luego fin
    set_scene(0x0100);
    for (int i = 0; i < 30; ++i) frame(0xFFFF, 0xFFFF);
    set_scene(0x0303);
    for (int i = 0; i < 600; ++i) frame(static_cast<std::uint16_t>(0xFFFF ^ ((i / 7) & 0xFF)), static_cast<std::uint16_t>(0xFFFF ^ ((i / 11) & 0xF0)));
    {   // 9.9.3: historial de botones en vivo, sin red (el stub marca P2 como CPU)
        const auto li = kofxi_live_input();
        const bool ok_live = li.active && !li.history[0].empty() && !li.history[1].empty() &&
                             li.history[0].size() <= 28 && li.cpu[1] && !li.cpu[0];
        std::printf("historial en vivo: activo=%d filas=%zu/%zu cpu=%d/%d -> %s\n", li.active, li.history[0].size(),
                    li.history[1].size(), li.cpu[0], li.cpu[1], ok_live ? "ok" : "MAL");
        if (!ok_live) return 1;
        // Lider: se lee del juego; si el juego borra la marca tras un KO, se recuerda; fuera de la pelea se olvida.
        auto fv = kofxi_fight_view(S.memory.r.data());
        bool ok_leader = fv.leader[0] == 0 && fv.leader[1] == 2;
        g_stub_leader[1] = -1;
        fv = kofxi_fight_view(S.memory.r.data());
        ok_leader = ok_leader && fv.leader[1] == 2;
        g_stub_leader[1] = 2;
        std::printf("lider: P1 %d P2 %d (recordado tras borrarse) -> %s\n", fv.leader[0], fv.leader[1], ok_leader ? "ok" : "MAL");
        if (!ok_leader) return 1;
    }
    const std::vector<unsigned char> end_rec(S.memory.r.begin() + 0x100000, S.memory.r.begin() + 0x101000);
    const unsigned x_end = rd(S.memory.r.data(), 0x100000, 4);
    set_scene(0x0500);
    for (int i = 0; i < 10; ++i) frame(0xFFFF, 0xFFFF);
    {   // Despues de la 9.11: el historial sigue visible fuera de la pelea (sin el lado de la CPU) y se
        // limpia al empezar la pelea siguiente.
        const auto out = kofxi_live_input();
        if (!out.active || out.cpu[0] || out.cpu[1] || out.history[0].empty()) {
            std::printf("historial en vivo: deberia seguir visible fuera de la pelea -> MAL\n");
            return 1;
        }
    }
    {   // Despues de la 9.11: historial en red (cuadros confirmados que entrega kofxi_net).
        for (int i = 0; i < 4; ++i) kofxi_live_input_net(0xFFFE, 0xFFFF, false, false, false);  // seleccion: se anota
        bool ok_net = kofxi_live_input().active && kofxi_live_input().history[0].front().first == 0x0001;
        for (int i = 0; i < 10; ++i) kofxi_live_input_net(0xFFFF, 0xFFFF, true, false, false);    // neutro
        for (int i = 0; i < 5; ++i) kofxi_live_input_net(0xFFFE, 0xFFFF, true, false, false);     // P1 un boton
        for (int i = 0; i < 3; ++i) kofxi_live_input_net(0xFFFF, 0xFFFD, true, false, false);     // P2 otro
        const auto li = kofxi_live_input();
        ok_net = ok_net && li.active && li.history[0].size() == 3 && li.history[1].size() == 2 &&
                 li.history[0][0].first == 0x0000 && li.history[0][0].second == 3 &&   // lo mas nuevo primero
                 li.history[0][1].first == 0x0001 && li.history[0][1].second == 5 &&
                 li.history[1][0].first == 0x0002 && li.history[1][0].second == 3 && !li.cpu[0] && !li.cpu[1];
        kofxi_live_input_net(0xFFFF, 0xFFFF, false, false, false);  // fuera de la pelea: sigue visible
        ok_net = ok_net && kofxi_live_input().active && kofxi_live_input().history[0].size() == 3 &&
                 kofxi_live_input().history[0].front().second == 4;  // el neutro final se suma a la fila neutra
        std::printf("historial en red: filas %zu/%zu -> %s\n", li.history[0].size(), li.history[1].size(), ok_net ? "ok" : "MAL");
        if (!ok_net) return 1;
    }
    {
        g_stub_leader[0] = g_stub_leader[1] = -1;
        const auto fv = kofxi_fight_view(S.memory.r.data());
        if (fv.leader[0] != -1 || fv.leader[1] != -1) { std::printf("lider: sigue fuera de la pelea -> MAL\n"); return 1; }
        g_stub_leader[0] = 0; g_stub_leader[1] = 2;
    }
    kofxi_replay_shutdown(5000);
    auto list = kofxi_replay_list();
    std::printf("lista: %zu  %s | %s | %s VS %s | %s / %s | %u cuadros | v%s\n", list.size(),
        list.empty() ? "" : list[0].when.c_str(), list.empty() ? "" : list[0].kind.c_str(), list.empty() ? "" : list[0].p1.c_str(),
        list.empty() ? "" : list[0].p2.c_str(), list.empty() ? "" : list[0].team1.c_str(), list.empty() ? "" : list[0].team2.c_str(),
        list.empty() ? 0 : list[0].frames, list.empty() ? "" : list[0].version.c_str());
    if (list.empty()) return 1;
    std::printf("tamano del archivo: %ju bytes\n", (std::uintmax_t)fs::file_size(list[0].path));
    // la partida sigue en otro estado; se reproduce y se compara
    const unsigned x_before = rd(S.memory.r.data(), 0x100000, 4);
    std::string err;
    if (!kofxi_replay_play(list[0].path, err)) { std::printf("play: %s\n", err.c_str()); return 1; }
    bool reached_end_state = false;
    int n = 0;
    while (kofxi_replay_playing() && n < 2000) {
        // botones en vivo distintos: deben ser reemplazados por los grabados
        frame(0x1234, 0x4321);
        ++n;
        auto st = kofxi_replay_status();
        if (st.playing && st.frame == st.frames) {
            std::printf("  ultimo cuadro: x=%08x esperado %08x\n", rd(S.memory.r.data(), 0x100000, 4), x_end);
            if (rd(S.memory.r.data(), 0x100000, 4) == x_end) reached_end_state = true;
        }
        if (st.desync) { std::printf("DESYNC en %u\n", st.desync_frame); return 1; }
    }
    // tras volver, el bucle ya corrio un cuadro de logica con los botones en vivo
    const unsigned x_after = rd(S.memory.r.data(), 0x100000, 4);
    const unsigned x_expected = x_before * 31 + 0x1234 * 7 + 0x4321 * 13 + 1;
    std::printf("reproduccion: %d cuadros, estado final de la pelea igual=%d, volvio al juego=%d (antes %08x despues %08x)\n",
        n, reached_end_state, x_after == x_expected, x_expected, x_after);
    // archivo alterado: debe detectar desincronizacion (cambiar un boton grabado)
    KofxiReplayFile f; std::string e2;
    kofxi_replay_read_file(list[0].path, f, false, e2);
    f.inputs[100] ^= 0x1;
    kofxi_replay_write_file("replays/alterada.kxr", f, e2);
    kofxi_replay_play("replays/alterada.kxr", err);
    bool desync = false; n = 0;
    while (kofxi_replay_playing() && n < 2000) { frame(0x1234, 0x4321); ++n; if (kofxi_replay_status().desync) desync = true; }
    std::printf("alterada: desincronizacion detectada=%d (cuadro %u)\n", desync, kofxi_replay_status().desync_frame);
    // 0.9.16: la misma pelea con otra simulacion entre los cuadros 100 y 150: se separa y la foto del cuadro
    // 300 la devuelve a lo grabado (el final es el mismo de la grabacion).
    int r_key = 0;
    {
        KofxiReplayFile kf; std::string ek;
        kofxi_replay_read_file(list[0].path, kf, false, ek);
        g_variant_from = 100; g_variant_to = 150;
        kofxi_replay_play(list[0].path, err);
        bool sep = false, back = false, end_same = false; n = 0;
        while (kofxi_replay_playing() && n < 2000) {
            frame(0x1234, 0x4321); ++n;
            const auto st = kofxi_replay_status();
            if (st.desync) sep = true;
            if (sep && !st.desync && st.frame > 300) back = true;
            if (st.playing && st.frame == st.frames) end_same = rd(S.memory.r.data(), 0x100000, 4) == x_end;
        }
        g_variant_from = 0xFFFFFFFFu; g_variant_to = 0;
        std::printf("fotos: %zu en el archivo (cuadros%s%u), otra simulacion: se separo=%d, corregida=%d, mismo final=%d\n",
                    kf.keys.size(), kf.keys.empty() ? " -" : " ", kf.keys.empty() ? 0u : kf.keys[0].k, sep, back, end_same);
        r_key = kf.keys.size() == 1 && kf.keys[0].k == 300 && sep && back && end_same ? 0 : 1;
    }
    // 0.9.16: ir atras. En el cuadro 450 se pide volver 250 cuadros: carga el estado del 0 (se guarda uno cada 300)
    // y avanza rapido hasta el 200, que debe ser igual al de la primera pasada; despues reiniciar vuelve al 0.
    int r_seek = 1;
    {
        kofxi_replay_play(list[0].path, err);
        unsigned x200 = 0, x_back = 0, x0 = 0, x_restart = 0; bool asked = false, back_ok = false, restarted = false, restart_ok = false;
        n = 0;
        while (kofxi_replay_playing() && n < 3000) {
            const auto st = kofxi_replay_status();
            const unsigned x = rd(S.memory.r.data(), 0x100000, 4);
            if (st.playing && st.frame == 1 && !asked) x0 = x;
            if (st.playing && st.frame == 201 && !asked) x200 = x;  // el cuadro 200 ya jugado
            if (st.playing && st.frame == 450 && !asked) { kofxi_replay_seek(-250); asked = true; }
            else if (asked && !back_ok && !st.seeking && st.frame == 201) { x_back = x; back_ok = true; kofxi_replay_restart(); restarted = true; }
            else if (restarted && !restart_ok && !st.seeking && st.frame == 1) { x_restart = x; restart_ok = true; }
            if (restart_ok && st.frame > 10) { kofxi_replay_stop(); }
            frame(0x1234, 0x4321); ++n;
        }
        std::printf("ir atras: al 200 igual=%d (%08x %08x), reiniciar al 0 igual=%d\n", back_ok && x_back == x200, x200, x_back,
                    restart_ok && x_restart == x0);
        r_seek = back_ok && x_back == x200 && restart_ok && x_restart == x0 ? 0 : 1;
    }
    // para la verificacion (9.9b): una buena y la alterada en otra carpeta
    std::filesystem::remove_all("verif");
    std::filesystem::create_directories("verif");
    std::filesystem::copy_file(list[0].path, "verif/a_buena.kxr");
    std::filesystem::copy_file("replays/alterada.kxr", "verif/b_alterada.kxr");
    // Despues de la 9.11: TAKE OVER y punto de batalla.
    int r5 = 0;
    {
        kofxi_replay_play(list[0].path, err);
        for (int i = 0; i < 200 && kofxi_replay_playing(); ++i) frame(0x1234, 0x4321);
        kofxi_replay_takeover(0, 0);  // P1, el otro lado sigue la repeticion
        frame(0x1234, 0x4321);
        const bool in_tk = kofxi_replay_in_takeover();
        const unsigned x_point = rd(S.memory.r.data(), 0x100000, 4);
        for (int i = 0; i < 50; ++i) frame(0xAAAA, 0x0000);  // P2 deberia seguir lo grabado, no 0x0000
        const auto st = kofxi_replay_status();
        const bool p2_replay = !st.history[1].empty() && st.history[1].front().first != 0xFFFF;
        const unsigned x_diverged = rd(S.memory.r.data(), 0x100000, 4);
        kofxi_replay_takeover_retry();
        frame(0xAAAA, 0x0000);
        const unsigned x_retry = rd(S.memory.r.data(), 0x100000, 4);
        kofxi_replay_takeover_resume();
        int n2 = 0;
        while (kofxi_replay_playing() && n2 < 3000) { frame(0x1234, 0x4321); ++n2; }
        const bool resumed_ok = !kofxi_replay_status().desync;
        // tras RETRY el estado es el del punto mas un cuadro jugado con otros botones: distinto de seguir divergiendo
        const bool ok = in_tk && p2_replay && x_diverged != x_point && x_retry != x_diverged && resumed_ok &&
                        !kofxi_replay_in_takeover();
        std::printf("take over: activo=%d p2 sigue la repeticion=%d volver=%d seguir sin separarse=%d -> %s\n", in_tk, p2_replay,
                    x_retry != x_diverged, resumed_ok, ok ? "ok" : "MAL");
        r5 |= ok ? 0 : 1;
        // punto de batalla en una pelea propia
        set_scene(0x0303);
        frame(0xFFFF, 0xFFFF);
        kofxi_point_request(KofxiPoint::Save);
        const unsigned x_saved = rd(S.memory.r.data(), 0x100000, 4);  // se guarda al empezar el cuadro
        frame(0xFFFF, 0xFFFF);
        for (int i = 0; i < 30; ++i) frame(0x0F0F, 0xF0F0);
        kofxi_point_request(KofxiPoint::Load);
        for (;;) { try { kofxi_replay_frame_point(S); break; } catch (Resume&) { continue; } }
        const unsigned x_loaded = rd(S.memory.r.data(), 0x100000, 4);
        std::uint32_t id = 0;
        const unsigned ev = kofxi_point_event(id);
        const bool okp = kofxi_point_has() && x_loaded == x_saved && ev == 2 && kofxi_point_busy();
        std::printf("punto de batalla: guardado=%d vuelve=%d -> %s\n", kofxi_point_has(), x_loaded == x_saved, okp ? "ok" : "MAL");
        r5 |= okp ? 0 : 1;
    }
    const int r1 = reached_end_state && x_after == x_expected && desync ? 0 : 1;
    const int r2 = net_test(false);
    const int r3 = net_test(true);
    // verificacion: las reproduce solas, sigue tras la que se separa y termina con codigo 1
    kofxi_replay_verify_start("verif");
    int code = -1; n = 0;
    while (!kofxi_replay_verify_finished(code) && n < 20000) { frame(0x1234, 0x4321); ++n; }
    std::string rep;
    if (std::FILE* fr = std::fopen("logs/verificacion-replays.txt", "r")) { char b[512]; while (std::fgets(b, sizeof b, fr)) rep += b; std::fclose(fr); }
    const bool good_ok = rep.find("IGUAL     a_buena.kxr") != std::string::npos;
    const bool bad_ok = rep.find("PROBLEMA  b_alterada.kxr") != std::string::npos;
    std::printf("verificacion: %d cuadros, codigo %d, buena igual=%d, alterada con problema=%d\n", n, code, good_ok, bad_ok);
    const int r4 = code == 1 && good_ok && bad_ok ? 0 : 1;
    // controles
    kofxi_replay_change_speed(1); kofxi_replay_change_speed(1); kofxi_replay_change_speed(1);
    std::printf("resultado: sin red %s, en red %s, inicio corregido descartado %s, verificacion %s, take over %s, fotos %s, ir atras %s\n",
                r1 ? "FALLA" : "ok", r2 ? "FALLA" : "ok", r3 ? "FALLA" : "ok", r4 ? "FALLA" : "ok", r5 ? "FALLA" : "ok",
                r_key ? "FALLA" : "ok", r_seek ? "FALLA" : "ok");
    return r1 | r2 | r3 | r4 | r5 | r_key | r_seek;
}
