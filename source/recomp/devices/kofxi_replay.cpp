// Repeticiones de peleas (fase 11). Ver kofxi_replay.h.
#include "kofxi_replay.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <deque>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

#include "kofxi_cheats.h"
#include "kofxi_deflate.h"
#include "kofxi_input_snap.h"
#include "kofxi_crash.h"
#include "kofxi_net.h"
#include "dream/runtime/system.h"
#if __has_include("kofxi_compat_id.h")
#include "kofxi_compat_id.h"
#endif
#ifndef KOFXI_SIM_ID
#define KOFXI_SIM_ID "test"
#endif

namespace fs = std::filesystem;

bool kofxi_state_save_portable(dream::System& sys, std::vector<std::uint8_t>& out);
void kofxi_state_load_portable(dream::System& sys, const std::vector<std::uint8_t>& in);
[[noreturn]] void kofxi_state_resume(dream::System& sys, std::uint32_t pc);
std::uint32_t kofxi_match_signature(const unsigned char* ram);
void kofxi_team_ids(const unsigned char* ram, unsigned side, unsigned out[3]);
int kofxi_team_leader(const unsigned char* ram, unsigned side);
void kofxi_team_state(const unsigned char* ram, unsigned side, bool ko[3], unsigned place[3], int& on_screen);
const char* kofxi_char_name(unsigned id);
const char* kofxi_char_display_name(unsigned id);
bool kofxi_versus_active();

namespace {

constexpr std::uint32_t kFramePointEntry = 0x8C023128u;
constexpr std::uint32_t kMagic = 0x5052584Bu;  // "KXRP"
constexpr std::uint32_t kFormat = 2;  // 0.9.16: + fotos de la memoria (se leen tambien las de formato 1)
constexpr std::size_t kRamSize = 16u << 20;
constexpr std::uint32_t kMarkEvery = 300;      // 0.9.16: un estado en memoria cada 5 s para ir atras
constexpr std::uint32_t kNoSeek = 0xFFFFFFFFu;
// 0.9.25: set de la pelea en red que va a empezar (kofxi_replay_net_set_tag).
struct SetTag {
    std::uint32_t id = 0;
    unsigned ft = 0, fight = 0, s0 = 0, s1 = 0;
} g_set_tag;
// 0.9.25: se conservan las ultimas 100 peleas o 20 sets (lo que se alcance primero), sin cortar nunca un set.
constexpr std::size_t kKeepFights = 100, kKeepSets = 20;
constexpr std::uint32_t kMaxFrames = 60u * 60u * 20u;  // una pelea de mas de 20 minutos no se graba
constexpr std::uint32_t kSceneFight = 0x0303u;
constexpr std::size_t kRoundClock = 0x27CB78u;  // u16, 99 al empezar cada round
constexpr std::size_t kFlashSize = 128u << 10;
constexpr std::size_t kHistory = 28;

struct Config {
    std::string dir = "replays";
    std::string version = "dev";
    bool record = true;  // KOFXI_NO_REPLAYS lo apaga del todo
} C;
// SAVE REPLAYS del menu (9.9): se cambia desde la ventana mientras corre el juego.
std::atomic<bool> g_user_record{true};
bool recording_on() { return C.record && g_user_record.load(std::memory_order_relaxed); }

// Bufers para el estado completo (~27 MB) ya reservados y tocados (9.9b). Guardar el estado en un
// bufer nuevo obligaba a Windows a entregar y poner en cero 32 MB en ese mismo cuadro: era casi todo
// el tiron de unos 50 ms al empezar cada pelea. Se preparan dos en otro hilo al arrancar y se
// reciclan (el hilo que escribe el archivo devuelve el suyo al terminar).
constexpr std::size_t kStateCap = 32u << 20;
constexpr std::size_t kPoolMax = 3;
std::mutex g_pool_m;
std::vector<std::vector<std::uint8_t>> g_pool;
std::vector<std::uint8_t> take_buffer() {
    std::lock_guard<std::mutex> lock(g_pool_m);
    if (g_pool.empty()) return {};
    std::vector<std::uint8_t> b = std::move(g_pool.back());
    g_pool.pop_back();
    b.clear();
    return b;
}
void give_buffer(std::vector<std::uint8_t>&& b) {
    if (b.capacity() < kStateCap) {
        std::vector<std::uint8_t>().swap(b);
        return;
    }
    b.clear();
    std::lock_guard<std::mutex> lock(g_pool_m);
    if (g_pool.size() < kPoolMax) g_pool.push_back(std::move(b));
    else std::vector<std::uint8_t>().swap(b);
}
void prewarm_pool(std::size_t n) {
    std::thread([n] {
        for (std::size_t i = 0; i < n; ++i) {
            std::vector<std::uint8_t> b;
            b.resize(kStateCap);  // toca cada pagina
            give_buffer(std::move(b));
        }
    }).detach();
}
double ms_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

std::atomic<int> g_writing{0};
std::uint32_t g_message_id = 0;
std::uint32_t g_rec_id = 0;  // 0.9.16: sube cada vez que empieza a grabarse una pelea
std::string g_message;

void say(const std::string& text) {
    g_message = text;
    ++g_message_id;
}

// 0.9.16: el ganador de la pelea para la lista: el lado al que no le derrotaron a los tres (vida 0xFFFF en
// equipo + 0x154 + n * 0x20). 0 mientras no se sabe (o si cayeron los dos).
}  // namespace

// 0.9.16: los personajes ya estan en la escena (algun objeto de la tabla 0x217FD0 es un luchador: descriptor +0xDC
// con 0x100 o 0x200). En la presentacion del escenario todavia no hay ninguno.
bool kofxi_replay_fighters_present(const unsigned char* ram) {
    for (unsigned i = 0; i < 12; ++i) {
        const std::uint32_t p = static_cast<std::uint32_t>(ram[0x217FD0u + 4 * i]) | (ram[0x217FD1u + 4 * i] << 8) |
                                (ram[0x217FD2u + 4 * i] << 16) | (static_cast<std::uint32_t>(ram[0x217FD3u + 4 * i]) << 24);
        if ((p >> 24) != 0x8Cu || (p & 0xFFFFFFu) + 0xE0u > kRamSize) continue;
        const std::uint32_t off = p & 0xFFFFFFu;
        if (ram[off + 0xDD] & 0x03u) return true;  // bits 0x100/0x200 del descriptor
    }
    return false;
}

namespace {
int winner_now(const unsigned char* ram) {
    bool out[2];
    for (unsigned side = 0; side < 2; ++side) {
        out[side] = true;
        for (unsigned i = 0; i < 3; ++i) {
            const std::uint32_t a = 0x27CB54u + side * 0x1F8u + 0x154u + i * 0x20u;
            if ((ram[a] | (ram[a + 1] << 8)) != 0xFFFF) out[side] = false;
        }
    }
    return out[0] == out[1] ? 0 : out[0] ? 2 : 1;
}

// ---------------------------------------------------------------- huella de la memoria
std::uint32_t ram_hash(const unsigned char* ram, std::int64_t frame, unsigned k) {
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

std::uint16_t read16(const unsigned char* ram, std::size_t at) {
    return static_cast<std::uint16_t>(ram[at] | (ram[at + 1] << 8));
}

std::string now_text(const char* fmt) {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char b[64];
    std::strftime(b, sizeof b, fmt, &tm);
    return b;
}

std::string team_text(const unsigned char* ram, unsigned side) {
    unsigned ids[3];
    kofxi_team_ids(ram, side, ids);
    std::string out;
    for (unsigned i = 0; i < 3; ++i) {
        if (i) out += ", ";
        const char* n = kofxi_char_name(ids[i]);
        out += n ? n : "?";
    }
    return out;
}

// ---------------------------------------------------------------- archivo
struct Out {
    std::vector<std::uint8_t> b;
    void u8(std::uint8_t v) { b.push_back(v); }
    void u32(std::uint32_t v) { for (int i = 0; i < 4; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i))); }
    void u64(std::uint64_t v) { for (int i = 0; i < 8; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i))); }
    void bytes(const void* p, std::size_t n) {
        const auto* c = static_cast<const std::uint8_t*>(p);
        b.insert(b.end(), c, c + n);
    }
    void blob(const std::vector<std::uint8_t>& v) {
        u32(static_cast<std::uint32_t>(v.size()));
        bytes(v.data(), v.size());
    }
    void words(const std::vector<std::uint32_t>& v) {
        u32(static_cast<std::uint32_t>(v.size()));
        for (std::uint32_t w : v) u32(w);
    }
};

struct In {
    const std::uint8_t* p;
    const std::uint8_t* end;
    bool ok = true;
    bool need(std::size_t n) {
        if (static_cast<std::size_t>(end - p) < n) ok = false;
        return ok;
    }
    std::uint8_t u8() { return need(1) ? *p++ : 0; }
    std::uint32_t u32() {
        if (!need(4)) return 0;
        std::uint32_t v = 0;
        for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(*p++) << (8 * i);
        return v;
    }
    std::uint64_t u64() {
        if (!need(8)) return 0;
        std::uint64_t v = 0;
        for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(*p++) << (8 * i);
        return v;
    }
    std::vector<std::uint8_t> blob() {
        const std::uint32_t n = u32();
        std::vector<std::uint8_t> v;
        if (!need(n)) return v;
        v.assign(p, p + n);
        p += n;
        return v;
    }
    std::vector<std::uint32_t> words() {
        const std::uint32_t n = u32();
        std::vector<std::uint32_t> v;
        if (!need(static_cast<std::size_t>(n) * 4)) return v;
        v.resize(n);
        for (auto& w : v) w = u32();
        return v;
    }
};

}  // namespace

bool kofxi_replay_write_file(const std::string& path, const KofxiReplayFile& f, std::string& error) {
    Out o;
    o.u32(kMagic);
    o.u32(kFormat);
    std::string meta;
    for (const auto& [k, v] : f.meta) meta += k + "=" + v + "\n";
    o.u32(static_cast<std::uint32_t>(meta.size()));
    o.bytes(meta.data(), meta.size());
    o.u8(f.kind);
    o.u64(f.vbase);
    o.u64(static_cast<std::uint64_t>(f.f0));
    o.blob(f.snap);
    o.blob(f.cheats);
    std::vector<std::uint8_t> packed(kofxi_deflate_bound(f.state.size()));
    const std::size_t n = f.state.empty() ? 0 : kofxi_deflate(f.state.data(), f.state.size(), packed.data(), packed.size());
    if (!f.state.empty() && n == 0) {
        error = "no se pudo comprimir el estado";
        return false;
    }
    o.u32(static_cast<std::uint32_t>(f.state.size()));
    packed.resize(n);
    o.blob(packed);
    o.words(f.inputs);
    o.words(f.hashes);
    o.u32(static_cast<std::uint32_t>(f.keys.size()));
    for (const auto& key : f.keys) {
        o.u32(key.k);
        o.blob(key.packed);
    }
    std::error_code ec;
    fs::create_directories(fs::path(path).parent_path(), ec);
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(o.b.data()), static_cast<std::streamsize>(o.b.size()));
        if (!out) {
            error = "no se pudo escribir " + tmp;
            return false;
        }
    }
    fs::remove(path, ec);
    fs::rename(tmp, path, ec);
    if (ec) {
        error = "no se pudo renombrar " + tmp;
        return false;
    }
    return true;
}

bool kofxi_replay_read_file(const std::string& path, KofxiReplayFile& f, bool header_only, std::string& error) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        error = "no se pudo abrir";
        return false;
    }
    std::vector<std::uint8_t> data;
    if (header_only) {
        data.resize(4096);
        in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
        data.resize(static_cast<std::size_t>(in.gcount()));
    } else {
        in.seekg(0, std::ios::end);
        data.resize(static_cast<std::size_t>(in.tellg()));
        in.seekg(0);
        in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
    In r{data.data(), data.data() + data.size()};
    if (r.u32() != kMagic) {
        error = "no es una repeticion";
        return false;
    }
    const std::uint32_t format = r.u32();
    if (format != 1 && format != kFormat) {
        error = "formato de otra version";
        return false;
    }
    const std::uint32_t mlen = r.u32();
    if (!r.need(mlen)) {
        error = "archivo incompleto";
        return false;
    }
    const std::string meta(reinterpret_cast<const char*>(r.p), mlen);
    r.p += mlen;
    f.meta.clear();
    std::size_t at = 0;
    while (at < meta.size()) {
        const std::size_t nl = meta.find('\n', at);
        const std::string line = meta.substr(at, nl == std::string::npos ? std::string::npos : nl - at);
        const std::size_t eq = line.find('=');
        if (eq != std::string::npos) f.meta.emplace_back(line.substr(0, eq), line.substr(eq + 1));
        if (nl == std::string::npos) break;
        at = nl + 1;
    }
    if (header_only) return true;
    f.kind = r.u8();
    f.vbase = r.u64();
    f.f0 = static_cast<std::int64_t>(r.u64());
    f.snap = r.blob();
    f.cheats = r.blob();
    const std::uint32_t raw = r.u32();
    const std::vector<std::uint8_t> packed = r.blob();
    f.inputs = r.words();
    f.hashes = r.words();
    f.keys.clear();
    if (format >= 2) {
        const std::uint32_t n = r.u32();
        for (std::uint32_t i = 0; i < n && r.ok; ++i) {
            KofxiReplayFile::Key key;
            key.k = r.u32();
            key.packed = r.blob();
            if (r.ok) f.keys.push_back(std::move(key));
        }
    }
    if (!r.ok) {
        error = "archivo incompleto";
        return false;
    }
    f.state.resize(raw);
    if (raw && kofxi_inflate(packed.data(), packed.size(), f.state.data(), raw) != raw) {
        error = "estado danado";
        return false;
    }
    return true;
}

namespace {
// El juego borra la marca de lider del equipo que pierde un KO: se recuerda la ultima vista mientras el
// equipo siga siendo el mismo (se olvida al cambiar de personajes o al reiniciar el juego).
struct LeaderMemo {
    int slot = -1;
    unsigned ids[3] = {0xFFu, 0xFFu, 0xFFu};
} g_leader_memo[2];
// 0.9.14: al empezar una pelea el juego todavia tiene la vida del partido anterior (visto en el estado con que
// empiezan las repeticiones: 0xFFFF en los derrotados del ganador y en los tres del perdedor) y la pone en 0
// unos cuadros despues. Un miembro cuenta como derrotado solo si se le vio vivo en esta pelea; sin esto el
// panel TEAM mostraba al empezar a los derrotados del partido anterior en rojo oscuro.
struct AliveMemo {
    bool in_fight = false;
    bool seen[2][3] = {};
} g_alive_memo;
}  // namespace

KofxiFightView kofxi_fight_view(const unsigned char* ram) {
    KofxiFightView v;
    if (!ram) return v;
    const std::uint32_t sig = kofxi_match_signature(ram);
    v.in_fight = (sig & 0xFFFFu) == kSceneFight;
    if (v.in_fight && !g_alive_memo.in_fight)
        for (auto& side_seen : g_alive_memo.seen)
            for (bool& s : side_seen) s = false;
    g_alive_memo.in_fight = v.in_fight;
    // Fuera de la pelea (tambien la pausa de KO entre personajes) no se olvida: el juego ya puede haber
    // borrado la marca del equipo que perdio, y al volver a pelear se sigue mostrando el mismo lider.
    if (!v.in_fight) return v;
    v.cpu[0] = ((sig >> 16) & 0xFu) == 2u;
    v.cpu[1] = ((sig >> 20) & 0xFu) == 2u;
    for (unsigned side = 0; side < 2; ++side) {
        unsigned ids[3];
        kofxi_team_ids(ram, side, ids);
        bool ko[3];
        unsigned place[3];
        int on = -1;
        kofxi_team_state(ram, side, ko, place, on);
        for (unsigned i = 0; i < 3; ++i) {
            if (!ko[i]) g_alive_memo.seen[side][i] = true;
            else if (!g_alive_memo.seen[side][i]) ko[i] = false;  // resto del partido anterior
        }
        for (unsigned i = 0; i < 3; ++i) {  // i = miembro (orden de eleccion); place[i] = su lugar en la pelea
            const char* n = kofxi_char_display_name(ids[i]);  // 0.9.17: como en el port PS2
            if (n) v.team[side][place[i]] = n;
            v.ko[side][place[i]] = ko[i];
        }
        v.on_screen[side] = on >= 0 ? static_cast<int>(place[on]) : -1;
        {   // 9.13: en startup.log cada cambio del equipo (para comprobar el orden de pelea y quien esta en pantalla)
            static std::string last[2];
            char line[160];
            std::snprintf(line, sizeof line, "lugares %u%u%u, en pantalla %d, KO %d%d%d", place[0], place[1], place[2], on,
                          ko[0] ? 1 : 0, ko[1] ? 1 : 0, ko[2] ? 1 : 0);
            if (last[side] != line) {
                last[side] = line;
                std::printf("equipo P%u: %s (%s / %s / %s)\n", side + 1, line, v.team[side][0].c_str(),
                            v.team[side][1].c_str(), v.team[side][2].c_str());
            }
        }
        LeaderMemo& memo = g_leader_memo[side];
        const bool same_team = memo.ids[0] == ids[0] && memo.ids[1] == ids[1] && memo.ids[2] == ids[2];
        const int now = kofxi_team_leader(ram, side);
        if (now >= 0) {
            memo.slot = now;
            for (unsigned i = 0; i < 3; ++i) memo.ids[i] = ids[i];
        } else if (!same_team) {
            memo = LeaderMemo{};
        }
        v.leader[side] = memo.slot >= 0 && memo.slot < 3 ? static_cast<int>(place[memo.slot]) : -1;
    }
    return v;
}

std::uint32_t kofxi_replay_ram_hash(const unsigned char* ram, std::int64_t frame, unsigned set) {
    return ram_hash(ram, frame, set);
}

namespace {

std::string meta_of(const KofxiReplayFile& f, const char* key) {
    for (const auto& [k, v] : f.meta)
        if (k == key) return v;
    return {};
}

void prune() {
    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(C.dir, ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".kxr") files.push_back(e.path());
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return a.filename() > b.filename(); });
    // 0.9.25: de la mas nueva a la mas vieja: un set que ya se conserva se conserva entero; lo demas mientras no se
    // pasen las 100 peleas ni los 20 sets.
    std::vector<std::string> kept_sets;
    std::size_t fights = 0;
    bool full = false;
    for (const auto& p : files) {
        KofxiReplayFile f;
        std::string error;
        const std::string set = kofxi_replay_read_file(p.string(), f, true, error) ? meta_of(f, "set") : std::string();
        const bool known = !set.empty() && std::find(kept_sets.begin(), kept_sets.end(), set) != kept_sets.end();
        if (!known && (full || fights >= kKeepFights || (!set.empty() && kept_sets.size() >= kKeepSets))) {
            full = true;
            fs::remove(p, ec);
            continue;
        }
        if (!set.empty() && !known) kept_sets.push_back(set);
        ++fights;
    }
}

// Comprime y escribe en otro hilo: el juego sigue mientras tanto.
void write_async(KofxiReplayFile f, std::string name, std::vector<std::future<KofxiReplayFile::Key>> keys = {}) {
    ++g_writing;
    std::thread([f = std::move(f), name = std::move(name), keys = std::move(keys)]() mutable {
        bool chain_ok = true;  // van encadenadas: si una no se pudo comprimir, las siguientes no sirven
        for (auto& key : keys) {
            KofxiReplayFile::Key one = key.get();
            chain_ok = chain_ok && !one.packed.empty();
            if (chain_ok) f.keys.push_back(std::move(one));
        }
        std::sort(f.keys.begin(), f.keys.end(), [](const auto& a, const auto& b) { return a.k < b.k; });
        std::string error;
        const std::string path = (fs::path(C.dir) / name).string();
        if (kofxi_replay_write_file(path, f, error)) {
            std::fprintf(stderr, "repeticion guardada: %s (%zu cuadros)\n", path.c_str(), f.hashes.size());
            prune();
        } else {
            std::fprintf(stderr, "repeticion NO guardada: %s\n", error.c_str());
        }
        give_buffer(std::move(f.state));
        --g_writing;
    }).detach();
}

template <class T>
std::vector<std::uint8_t> raw_of(const T& v) {
    std::vector<std::uint8_t> out(sizeof(T));
    std::memcpy(out.data(), &v, sizeof(T));
    return out;
}

// ---------------------------------------------------------------- fotos de la memoria (0.9.16)
// Se comprimen en otro hilo: en el cuadro solo se copia la memoria (16 MB, unos pocos ms).
using RamBase = std::shared_ptr<const std::vector<std::uint8_t>>;
RamBase ram_copy(const unsigned char* ram) { return std::make_shared<const std::vector<std::uint8_t>>(ram, ram + kRamSize); }
// La foto guarda las paginas de 4 KB que cambiaron desde la foto anterior (la primera, desde el estado inicial),
// enteras: un mapa de 4096 bits y despues esas paginas, todo comprimido. Asi cada una lleva solo lo de sus 5 s
// (al entrar el personaje siguiente del equipo cambia media memoria, pero una sola vez).
constexpr std::size_t kPage = 4096, kPages = kRamSize / kPage, kPageMap = kPages / 8;
std::future<KofxiReplayFile::Key> key_async(RamBase base, RamBase now, std::uint32_t k) {
    return std::async(std::launch::async, [base = std::move(base), now = std::move(now), k] {
        const auto t0 = std::chrono::steady_clock::now();
        KofxiReplayFile::Key key;
        key.k = k;
        std::vector<std::uint8_t> raw(kPageMap);
        raw.reserve(kPageMap + kRamSize / 4);
        std::size_t changed = 0;
        for (std::size_t p = 0; p < kPages; ++p) {
            const std::uint8_t* a = now->data() + p * kPage;
            if (std::memcmp(a, base->data() + p * kPage, kPage) == 0) continue;
            raw[p / 8] = static_cast<std::uint8_t>(raw[p / 8] | (1u << (p % 8)));
            raw.insert(raw.end(), a, a + kPage);
            ++changed;
        }
        // Primero, sin comprimir, cuantas paginas trae (para saber el tamano al descomprimir).
        std::vector<std::uint8_t> packed(4 + kofxi_deflate_bound(raw.size()));
        for (int i = 0; i < 4; ++i) packed[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(changed >> (8 * i));
        const std::size_t n = kofxi_deflate(raw.data(), raw.size(), packed.data() + 4, packed.size() - 4);
        if (n) {
            packed.resize(4 + n);
            key.packed = std::move(packed);
        }
        std::fprintf(stderr, "repeticion: foto del cuadro %u: %zu paginas cambiadas, %zu KB, %.0f ms\n", k, changed,
                     n / 1024, ms_since(t0));
        return key;
    });
}

// Lleva `mem` (la memoria de la foto anterior) a la de esta foto.
bool key_apply(const KofxiReplayFile::Key& key, std::vector<std::uint8_t>& mem) {
    if (mem.size() != kRamSize || key.packed.size() < 4) return false;
    std::size_t pages = 0;
    for (int i = 0; i < 4; ++i) pages |= static_cast<std::size_t>(key.packed[static_cast<std::size_t>(i)]) << (8 * i);
    if (pages > kPages) return false;
    std::vector<std::uint8_t> raw(kPageMap + pages * kPage);
    if (kofxi_inflate(key.packed.data() + 4, key.packed.size() - 4, raw.data(), raw.size()) != raw.size()) return false;
    const std::uint8_t* src = raw.data() + kPageMap;
    for (std::size_t p = 0; p < kPages; ++p)
        if ((raw[p / 8] >> (p % 8)) & 1u) {
            std::memcpy(mem.data() + p * kPage, src, kPage);
            src += kPage;
        }
    return true;
}

// Version de simulacion de una repeticion: la que guarda (desde 0.9.16) o la de su version si se conoce. Las
// de entregas anteriores se calcularon con recomp/cmake_compat_id.py sobre el codigo de cada etiqueta.
std::string sim_of(const std::vector<std::pair<std::string, std::string>>& meta) {
    std::string version;
    for (const auto& [k, v] : meta) {
        if (k == "sim") return v;
        if (k == "version") version = v;
    }
    static const std::pair<const char*, const char*> known[] = {
        {"9.9", "adfd8179"},  {"9.9.1", "adfd8179"},  {"9.10", "0e0481d3"},   {"9.11", "34d00d88"},
        {"9.12", "7b262e9a"}, {"9.12.1", "651f8ff6"}, {"0.9.13", "1fca35ac"}, {"0.9.14", "33e1d20a"},
        {"0.9.15", "33e1d20a"}};
    for (const auto& [v, s] : known)
        if (version == v) return s;
    return {};
}

// ---------------------------------------------------------------- grabacion sin red
struct LocalRec {
    bool on = false;
    KofxiReplayFile f;
    RamBase base;                                          // memoria al empezar la pelea
    std::vector<std::future<KofxiReplayFile::Key>> keys;  // fotos que se estan comprimiendo
    int winner = 0;
    kofxi::CheatOptions cheats_at_start;
    std::uint32_t prev_scene = 0;
    bool wait_fighters = false;  // 0.9.16: empezo la pelea; se graba desde que aparecen los personajes
    bool vbase_set = false;
} R;

void local_abort(const char* why) {
    if (!R.on) return;
    std::fprintf(stderr, "repeticion descartada: %s\n", why);
    R.on = false;
    give_buffer(std::move(R.f.state));
    R.f = KofxiReplayFile{};
    R.keys.clear();  // espera a las que se estaban comprimiendo
    R.base.reset();
}

void local_begin(dream::System& sys, std::uint32_t sig) {
    KofxiReplayFile f;
    f.kind = 0;
    const auto start = std::chrono::steady_clock::now();
    f.state = take_buffer();
    const bool reused = f.state.capacity() >= kStateCap;
    if (sys.nesting != 0 || !kofxi_state_save_portable(sys, f.state)) {
        give_buffer(std::move(f.state));
        std::fprintf(stderr, "repeticion: no se pudo guardar el estado al empezar la pelea\n");
        return;
    }
    std::fprintf(stderr, "repeticion: estado al empezar la pelea en %.1f ms%s\n", ms_since(start),
                 reused ? "" : " (bufer nuevo)");
    const unsigned char* ram = sys.memory.ram();
    const unsigned t0 = (sig >> 16) & 0xFu, t1 = (sig >> 20) & 0xFu;
    f.meta = {{"kind", t0 == 1 && t1 == 1 ? "vs" : "cpu"},
              {"date", now_text("%Y-%m-%d %H:%M:%S")},
              {"p1", t0 == 2 ? "CPU" : "P1"},
              {"p2", t1 == 2 ? "CPU" : "P2"},
              {"team1", team_text(ram, 0)},
              {"team2", team_text(ram, 1)},
              {"version", C.version},
              {"sim", KOFXI_SIM_ID}};
    f.snap = raw_of(kofxi_input_capture());
    f.cheats = raw_of(kofxi::cheat_runtime());
    f.hashes.push_back(ram_hash(ram, 0, 0));  // inicio del cuadro 0
    R.f = std::move(f);
    R.cheats_at_start = kofxi::cheats();
    R.vbase_set = false;
    R.base = ram_copy(ram);
    R.keys.clear();
    R.winner = 0;
    R.on = true;
    ++g_rec_id;  // aviso REC (0.9.16)
}

void local_finish() {
    if (!R.on) return;
    R.on = false;
    KofxiReplayFile f = std::move(R.f);
    R.f = KofxiReplayFile{};
    if (f.hashes.size() < 120) {  // menos de 2 s: no es una pelea
        give_buffer(std::move(f.state));
        R.keys.clear();
        R.base.reset();
        return;
    }
    f.meta.emplace_back("frames", std::to_string(f.hashes.size()));
    if (R.winner) f.meta.emplace_back("winner", std::to_string(R.winner));
    const std::string kind = meta_of(f, "kind");
    write_async(std::move(f), now_text("%Y-%m-%d_%H-%M-%S_") + kind + ".kxr", std::move(R.keys));
    R.keys.clear();
    R.base.reset();
}

void local_record(dream::System& sys) {
    const unsigned char* ram = sys.memory.ram();
    const std::uint32_t sig = kofxi_match_signature(ram);
    const std::uint32_t scene = sig & 0xFFFFu;
    if (!recording_on() || kofxi_versus_active()) {
        if (!recording_on() && scene == kSceneFight && R.prev_scene != kSceneFight && R.prev_scene != 0)
            std::fprintf(stderr, "repeticion: pelea sin grabar (SAVE REPLAYS apagado)\n");
        local_abort(recording_on() ? "modo sin grabacion" : "grabacion apagada");
        R.prev_scene = scene;  // al volver a encender no empieza a mitad de una pelea
        return;
    }
    if (!R.on) {
        // 0.9.16: la grabacion empieza cuando aparecen los personajes, no con la presentacion del escenario.
        if (scene == kSceneFight && R.prev_scene != kSceneFight && R.prev_scene != 0) R.wait_fighters = true;
        if (scene != kSceneFight) R.wait_fighters = false;
        if (R.wait_fighters && kofxi_replay_fighters_present(ram)) {
            R.wait_fighters = false;
            local_begin(sys, sig);
        }
    } else if (!(kofxi::cheats() == R.cheats_at_start)) {
        local_abort("cambiaron los trucos durante la pelea");
    } else if (scene != kSceneFight) {
        local_finish();
    } else if (R.f.hashes.size() >= kMaxFrames) {
        local_abort("pelea demasiado larga");
    } else {
        const auto k = static_cast<std::int64_t>(R.f.hashes.size());
        if (k % static_cast<std::int64_t>(kofxi_replay_key_every) == 0 && R.base) {
            RamBase now = ram_copy(ram);
            R.keys.push_back(key_async(R.base, now, static_cast<std::uint32_t>(k)));
            R.base = std::move(now);
        }
        R.f.hashes.push_back(ram_hash(ram, k, static_cast<unsigned>(k % 16)));
        if (const int w = winner_now(ram)) R.winner = w;
    }
    R.prev_scene = scene;
}

void local_vblank(std::uint64_t vblank, std::uint16_t buttons, bool high) {
    if (!R.on) return;
    if (!R.vbase_set) {
        R.f.vbase = vblank;
        R.vbase_set = true;
    }
    if (vblank < R.f.vbase) return;
    const std::size_t i = static_cast<std::size_t>(vblank - R.f.vbase);
    if (i > 1000000) return;
    while (R.f.inputs.size() <= i) R.f.inputs.push_back(R.f.inputs.empty() ? 0xFFFFFFFFu : R.f.inputs.back());
    std::uint32_t& w = R.f.inputs[i];
    w = high ? (w & 0xFFFFu) | (static_cast<std::uint32_t>(buttons) << 16) : (w & 0xFFFF0000u) | buttons;
}

// ---------------------------------------------------------------- grabacion en red
struct NetRec {
    bool on = false, ended = false;
    KofxiReplayFile f;
    int from = 0, to = 0;
    std::uint32_t trace0 = 0;
    RamBase base;
    struct Pending {
        int frame = 0;
        std::uint32_t trace_before = 0;
        std::future<KofxiReplayFile::Key> key;
    };
    std::vector<Pending> keys;
    int winner = 0;
} NR;

// ---------------------------------------------------------------- reproduccion
enum class St { Off, Pending, Playing, Stopping, Takeover };
struct Player {
    St st = St::Off;
    KofxiReplayFile f;
    std::vector<std::uint8_t> ret;
    KofxiInputSnap ret_snap{};
    kofxi::CheatRuntime ret_cheats{};
    bool ret_net_on = false;
    std::uint16_t ret_net_inputs[2] = {0xFFFFu, 0xFFFFu};
    std::vector<std::uint8_t> flash_backup;
    bool flash_suspended = false;
    std::uint32_t k = 0;
    // 0.9.16: retroceder y reiniciar. Mientras se mira, cada kMarkEvery cuadros se guarda el estado completo en
    // memoria (comprimido en otro hilo, no va al archivo); ir atras carga el anterior y avanza rapido hasta el
    // cuadro pedido. seek_to: pedido pendiente (kNoSeek si no hay); seeking: avanzando rapido hasta seek_target.
    std::map<std::uint32_t, std::shared_future<std::vector<std::uint8_t>>> marks;
    // Los botones que el programa tiene retenidos en ese cuadro (no van en el estado del juego): sin ellos, el
    // primer cuadro despues de volver leia los del cuadro desde el que se volvio y la repeticion se separaba.
    std::map<std::uint32_t, KofxiInputSnap> mark_snap;
    KofxiInputSnap tk_snap{};
    std::uint32_t seek_to = 0xFFFFFFFFu, seek_target = 0;
    bool seeking = false, pause_after_seek = false;
    unsigned kos_at_skip = 0;
    std::vector<std::uint8_t> base0;  // memoria del estado inicial, para rehacer la cadena de fotos tras ir atras
    std::vector<std::uint8_t> chain;  // 0.9.16: memoria de la ultima foto aplicada a la cadena (al inicio, la inicial)
    std::size_t chain_keys = 0;       // fotos ya aplicadas a `chain`
    std::size_t next_key = 0;
    unsigned resyncs = 0;
    bool paused = false;
    int steps = 0;
    unsigned speed = 1;
    bool skipping = false;
    std::uint16_t last_clock = 0;
    bool desync = false;
    std::uint32_t desync_frame = 0;
    std::uint16_t last_in[2] = {0, 0};
    std::deque<std::pair<std::uint16_t, std::uint32_t>> hist[2];
    bool live = false;        // espectador: los cuadros siguen llegando (9.9.2)
    bool live_ended = false;  // ya no llegan mas
    // TAKE OVER
    std::vector<std::uint8_t> tk_state;
    std::uint32_t tk_k = 0;
    unsigned tk_side = 0, tk_other = 0;
    int tk_req = 0;  // 1 tomar, 2 volver a intentar, 3 seguir la repeticion
} P;

// Punto de batalla (TRAINING) y gancho tras cargar un estado.
struct BattlePoint {
    std::vector<std::uint8_t> st;
    bool has = false;
    int req = 0;  // 1 guardar, 2 volver
    unsigned cool = 0;
    unsigned event = 0;
    std::uint32_t event_id = 0;
} PT;
void (*g_load_hook)() = nullptr;

// Repeticion en vivo (9.9.2): lo que deja el hilo del espectador, que el hilo del juego recoge en el
// punto de cuadro (o en el vblank mientras espera cuadros).
constexpr std::uint32_t kLiveMargin = 120;  // unos 2 s
struct LiveFeed {
    std::mutex m;
    bool has_file = false;
    KofxiReplayFile file;
    std::vector<std::uint32_t> inputs, hashes;
    bool ended = false;
} LF;
std::atomic<int> g_live_state{0};
std::atomic<std::uint32_t> g_live_buffered{0};

std::uint32_t live_buffered() {
    return P.k < P.f.inputs.size() ? static_cast<std::uint32_t>(P.f.inputs.size() - P.k) : 0u;
}

// Hilo del juego: recoge un archivo nuevo y los cuadros que llegaron.
void live_merge() {
    std::lock_guard<std::mutex> lock(LF.m);
    if (LF.has_file && P.st == St::Off && !kofxi_net_on()) {
        P.f = std::move(LF.file);
        LF.file = KofxiReplayFile{};
        LF.has_file = false;
        P.live = true;
        P.live_ended = false;
        P.k = 0;
        P.st = St::Pending;
        g_live_state = 1;
        std::fprintf(stderr, "espectador: estado recibido (cuadro %lld), esperando %u cuadros de margen\n",
                     static_cast<long long>(P.f.f0), kLiveMargin);
    }
    if (P.live) {
        P.f.inputs.insert(P.f.inputs.end(), LF.inputs.begin(), LF.inputs.end());
        P.f.hashes.insert(P.f.hashes.end(), LF.hashes.begin(), LF.hashes.end());
        if (LF.ended && !P.live_ended) {
            P.live_ended = true;
            std::fprintf(stderr, "espectador: no llegan mas cuadros (%zu en total)\n", P.f.inputs.size());
        }
    }
    LF.inputs.clear();
    LF.hashes.clear();
    if (P.live) g_live_buffered = live_buffered();
}

// Velocidad del vivo: x1 con unos 2 s de margen; mas atras, x2 o x4 hasta volver a ese margen.
unsigned live_speed() {
    if (P.live_ended) return 1;
    const std::uint32_t b = live_buffered();
    return b > kLiveMargin * 2 ? 4u : b > kLiveMargin + kLiveMargin / 3 ? 2u : 1u;
}

// Verificacion (9.9b, --verificar-replays): reproduce una lista de repeticiones a toda velocidad,
// sin mostrar casi nada, y anota cuales se separan de lo grabado.
struct VerifyResult {
    std::string name, version, what;  // what: "" igual, si no el problema
    std::uint32_t frames = 0, played = 0;
    bool ok = false;
};
struct Verify {
    bool active = false, done = false, aborted = false;
    std::vector<std::string> queue;
    std::size_t next = 0;
    std::vector<VerifyResult> results;
    VerifyResult cur;
    bool cur_open = false;
    std::string report;
    int exit_code = -1;
    std::chrono::steady_clock::time_point t0{};
} V;

void verify_close(bool ok, const std::string& what, std::uint32_t played) {
    if (!V.cur_open) return;
    V.cur.ok = ok;
    V.cur.what = what;
    V.cur.played = played;
    V.results.push_back(V.cur);
    V.cur_open = false;
    std::fprintf(stderr, "verificacion: %s %s%s%s\n", ok ? "IGUAL" : "PROBLEMA", V.cur.name.c_str(),
                 what.empty() ? "" : ": ", what.c_str());
}

void note_input(unsigned side, std::uint16_t buttons_active_low) {
    const auto held = static_cast<std::uint16_t>(~buttons_active_low);
    kofxi::crash_note_input(side, held);  // 0.9.19: para logs/crash.txt
    auto& h = P.hist[side];
    if (!h.empty() && h.front().first == held) {
        ++h.front().second;
        return;
    }
    h.emplace_front(held, 1u);
    while (h.size() > kHistory) h.pop_back();
}

// ---------------------------------------------------------------- historial en vivo (9.9.3)
// Los botones de cada lado mientras se juega una pelea propia sin red (contra otra persona o contra la
// CPU), para el cuadro de INPUT HISTORY. Se alimenta del mismo gancho del vblank que usa la grabacion,
// pero no depende de que SAVE REPLAYS este encendido.
// Despues de la 9.11: se ve en todo momento (seleccion, menus del juego, pelea) y se limpia al empezar
// cada pelea; el lado de la CPU no tiene botones que mostrar.
struct LiveHistory {
    bool on = false;     // ya hay botones que mostrar (el juego corre sin red o en red)
    bool fight = false;
    bool cpu[2] = {false, false};
    std::deque<std::pair<std::uint16_t, std::uint32_t>> hist[2];
} LH;

void live_note(unsigned side, std::uint16_t buttons_active_low) {
    const auto held = static_cast<std::uint16_t>(~buttons_active_low);
    kofxi::crash_note_input(side, held);  // 0.9.19: para logs/crash.txt
    if (!LH.on) return;
    auto& h = LH.hist[side];
    if (!h.empty() && h.front().first == held) {
        ++h.front().second;
        return;
    }
    h.emplace_front(held, 1u);
    while (h.size() > kHistory) h.pop_back();
}

void live_frame(const unsigned char* ram) {
    const std::uint32_t sig = kofxi_match_signature(ram);
    const bool fight = (sig & 0xFFFFu) == kSceneFight;
    if (fight && !LH.fight) {  // empieza una pelea: la lista parte limpia
        LH.hist[0].clear();
        LH.hist[1].clear();
    }
    LH.on = true;
    LH.fight = fight;
    LH.cpu[0] = fight && ((sig >> 16) & 0xFu) == 2u;
    LH.cpu[1] = fight && ((sig >> 20) & 0xFu) == 2u;
}

std::uint32_t total_frames() {
    return static_cast<std::uint32_t>(P.f.kind == 1 ? P.f.inputs.size() : P.f.hashes.size());
}

void restore_after(dream::System& sys) {
    kofxi_input_apply(P.ret_snap);
    kofxi::set_cheat_runtime(P.ret_cheats);
    kofxi::set_replay_cheat_lock(false);  // aplica lo que se cambio en el menu durante la repeticion
    kofxi::set_replay_net_rules(false);
    g_kofxi_net_inputs_on = P.ret_net_on;
    g_kofxi_net_inputs[0] = P.ret_net_inputs[0];
    g_kofxi_net_inputs[1] = P.ret_net_inputs[1];
    P.flash_suspended = false;
    P.st = St::Off;
    if (P.live) {
        P.live = false;
        g_live_state = 3;
        g_live_buffered = 0;
    }
    give_buffer(std::move(P.ret));
    P.f = KofxiReplayFile{};
    std::vector<std::uint8_t>().swap(P.chain);
    std::vector<std::uint8_t>().swap(P.base0);
    P.marks.clear();
    P.mark_snap.clear();
    P.seek_to = kNoSeek;
    P.seeking = false;
    (void)sys;
}

void start_playback(dream::System& sys) {
    P.ret = take_buffer();
    if (sys.nesting != 0 || !kofxi_state_save_portable(sys, P.ret)) {
        P.st = St::Off;
        say("REPLAY: COULD NOT SAVE THE GAME FIRST");
        return;
    }
    P.ret_snap = kofxi_input_capture();
    P.ret_cheats = kofxi::cheat_runtime();
    P.ret_net_on = g_kofxi_net_inputs_on;
    P.ret_net_inputs[0] = g_kofxi_net_inputs[0];
    P.ret_net_inputs[1] = g_kofxi_net_inputs[1];
    P.flash_backup.assign(sys.memory.flash(), sys.memory.flash() + kFlashSize);
    P.flash_suspended = true;
    kofxi::set_replay_cheat_lock(true);
    try {
        kofxi_state_load_portable(sys, P.f.state);
    } catch (...) {
        try {
            kofxi_state_load_portable(sys, P.ret);
        } catch (...) {
        }
        restore_after(sys);
        verify_close(false, "el estado no se pudo cargar (otra version del formato)", 0);
        say("REPLAY FROM ANOTHER VERSION: CANNOT PLAY IT");
        std::fprintf(stderr, "repeticion: el estado no se pudo cargar (otra version)\n");
        kofxi_state_resume(sys, kFramePointEntry);
    }
    if (P.f.kind == 0) {
        KofxiInputSnap snap{};
        if (P.f.snap.size() == sizeof snap) std::memcpy(&snap, P.f.snap.data(), sizeof snap);
        kofxi_input_apply(snap);
        kofxi::CheatRuntime c{};
        if (P.f.cheats.size() == sizeof c) std::memcpy(&c, P.f.cheats.data(), sizeof c);
        kofxi::set_cheat_runtime(c);
    } else {
        kofxi::set_cheat_runtime(kofxi::CheatRuntime{});
        kofxi::set_replay_net_rules(true);
        g_kofxi_net_inputs_on = true;
    }
    std::vector<std::uint8_t>().swap(P.f.state);
    if (!P.f.keys.empty()) {
        P.chain.assign(sys.memory.ram(), sys.memory.ram() + kRamSize);
        P.base0 = P.chain;
    }
    P.marks.clear();
    P.mark_snap.clear();
    P.seek_to = kNoSeek;
    P.seeking = false;
    P.chain_keys = 0;
    P.next_key = 0;
    P.resyncs = 0;
    P.st = St::Playing;
    P.k = 0;
    P.paused = false;
    P.steps = 0;
    P.speed = 1;
    P.skipping = false;
    P.desync = false;
    P.last_clock = read16(sys.memory.ram(), kRoundClock);
    P.hist[0].clear();
    P.hist[1].clear();
    if (P.live) g_live_state = 2;
    std::fprintf(stderr, P.live ? "espectador: mirando (%u cuadros de margen)\n" : "repeticion: reproduciendo (%u cuadros)\n",
                 total_frames());
    kofxi_state_resume(sys, kFramePointEntry);
}

void stop_playback(dream::System& sys) {
    if (V.active) {
        char b[96];
        if (P.desync) std::snprintf(b, sizeof b, "se separa en el cuadro %u de %u", P.desync_frame, total_frames());
        verify_close(!P.desync && P.k >= total_frames(), P.desync ? b : P.k < total_frames() ? "interrumpida" : "",
                     P.k);
    }
    try {
        kofxi_state_load_portable(sys, P.ret);
    } catch (...) {
        std::fprintf(stderr, "repeticion: ERROR al volver al juego\n");
    }
    restore_after(sys);
    std::fprintf(stderr, "repeticion: fin, de vuelta al juego\n");
    kofxi_state_resume(sys, kFramePointEntry);
}

// Compara la memoria con la huella grabada para este punto de cuadro.
// Sin red: hashes[k] es el inicio del cuadro k. En red: GekkoNet guarda el cuadro F DESPUES de
// avanzarlo, asi que el rastro F es el final del cuadro F (= inicio de F + 1). En el punto del
// cuadro k (inicio de f0 + k) toca hashes[k - 1], con su semilla f0 + k - 1.
void check_hash(const unsigned char* ram) {
    if (P.desync) return;
    const std::uint32_t k = P.k;
    std::size_t idx;
    std::int64_t f;
    if (P.f.kind == 1) {
        if (k == 0) return;  // el inicio es el estado cargado
        idx = k - 1;
        f = P.f.f0 + static_cast<std::int64_t>(k) - 1;
    } else {
        idx = k;
        f = static_cast<std::int64_t>(k);
    }
    if (idx >= P.f.hashes.size() || P.f.hashes[idx] == 0) return;
    if (ram_hash(ram, f, static_cast<unsigned>(f % 16)) != P.f.hashes[idx]) {
        P.desync = true;
        P.desync_frame = k;
        std::fprintf(stderr, "repeticion: se separo de la grabacion en el cuadro %u\n", k);
        if (V.active && P.st == St::Playing) P.st = St::Stopping;  // no hace falta seguir
    }
}

// 0.9.16: si la repeticion ya se separo y este cuadro tiene foto, la memoria vuelve a la grabada.
void apply_key(dream::System& sys) {
    while (P.next_key < P.f.keys.size() && P.f.keys[P.next_key].k < P.k) ++P.next_key;
    if (!P.desync || P.chain.size() != kRamSize || P.next_key >= P.f.keys.size() || P.f.keys[P.next_key].k != P.k)
        return;
    const std::size_t want = ++P.next_key;  // aplicar a la cadena todas hasta esta
    while (P.chain_keys < want)
        if (!key_apply(P.f.keys[P.chain_keys++], P.chain)) {
            std::vector<std::uint8_t>().swap(P.chain);  // cadena rota: no se corrige mas
            return;
        }
    std::memcpy(sys.memory.ram(), P.chain.data(), kRamSize);
    P.desync = false;
    ++P.resyncs;
    std::fprintf(stderr, "repeticion: vuelve a coincidir con la foto del cuadro %u (vez %u)\n", P.k, P.resyncs);
    if (P.resyncs == 1) say("REPLAY BACK IN SYNC");
}

// Cuantos personajes cayeron en total (vida 0xFFFF), para NEXT KO.
unsigned kos_now(const unsigned char* ram) {
    unsigned n = 0;
    for (unsigned side = 0; side < 2; ++side)
        for (unsigned i = 0; i < 3; ++i) {
            const std::uint32_t a = 0x27CB54u + side * 0x1F8u + 0x154u + i * 0x20u;
            if ((ram[a] | (ram[a + 1] << 8)) == 0xFFFF) ++n;
        }
    return n;
}

// 0.9.16: guarda el estado de este cuadro para poder volver (en memoria, comprimido en otro hilo).
void keep_mark(dream::System& sys) {
    if (V.active || P.live || P.k % kMarkEvery != 0 || P.marks.count(P.k) || sys.nesting != 0) return;
    std::vector<std::uint8_t> state = take_buffer();
    if (!kofxi_state_save_portable(sys, state)) {
        give_buffer(std::move(state));
        return;
    }
    P.mark_snap[P.k] = kofxi_input_capture();
    auto raw = std::make_shared<std::vector<std::uint8_t>>(std::move(state));
    P.marks[P.k] = std::async(std::launch::async, [raw] {
        std::vector<std::uint8_t> packed(4 + kofxi_deflate_bound(raw->size()));
        const std::size_t n = raw->size();
        for (int i = 0; i < 4; ++i) packed[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(n >> (8 * i));
        const std::size_t m = kofxi_deflate(raw->data(), raw->size(), packed.data() + 4, packed.size() - 4);
        packed.resize(m ? 4 + m : 0);
        give_buffer(std::move(*raw));
        return packed;
    }).share();
}

// 0.9.16: atiende un pedido de ir a otro cuadro. Hacia adelante solo avanza rapido; hacia atras carga el estado
// guardado mas cercano antes del cuadro pedido y avanza rapido desde ahi. No vuelve si cargo un estado.
void do_seek(dream::System& sys) {
    const std::uint32_t target = std::min(P.seek_to, total_frames() > 0 ? total_frames() - 1 : 0u);
    P.seek_to = kNoSeek;
    if (target >= P.k) {
        P.seek_target = target;
        P.seeking = target > P.k;
        if (!P.seeking) P.paused = P.pause_after_seek;
        return;
    }
    // Un estado de ANTES del cuadro pedido (no el mismo): al cargar un estado la imagen todavia no existe (queda
    // en negro hasta que corre un cuadro), asi que siempre se avanza al menos uno. El cuadro 0 no tiene anterior:
    // por eso reiniciar empieza andando.
    auto it = target > 0 ? P.marks.lower_bound(target) : P.marks.upper_bound(0);
    while (it != P.marks.begin()) {
        --it;
        std::vector<std::uint8_t> packed = it->second.get();
        if (packed.size() < 4) continue;
        std::size_t raw = 0;
        for (int i = 0; i < 4; ++i) raw |= static_cast<std::size_t>(packed[static_cast<std::size_t>(i)]) << (8 * i);
        std::vector<std::uint8_t> state = take_buffer();
        state.resize(raw);
        if (kofxi_inflate(packed.data() + 4, packed.size() - 4, state.data(), raw) != raw) {
            give_buffer(std::move(state));
            continue;
        }
        bool ok = true;
        try {
            kofxi_state_load_portable(sys, state);
        } catch (...) {
            ok = false;
        }
        give_buffer(std::move(state));
        if (!ok) continue;
        P.k = it->first;
        if (const auto snap = P.mark_snap.find(P.k); snap != P.mark_snap.end()) kofxi_input_apply(snap->second);
        P.desync = false;
        if (!P.base0.empty()) {  // la cadena de fotos vuelve a empezar
            P.chain = P.base0;
            P.chain_keys = 0;
            P.next_key = 0;
        }
        P.hist[0].clear();
        P.hist[1].clear();
        P.last_clock = read16(sys.memory.ram(), kRoundClock);
        P.seek_target = target;
        P.seeking = target > P.k;
        if (!P.seeking) P.paused = P.pause_after_seek;
        std::fprintf(stderr, "repeticion: vuelve al cuadro %u (estado del %u)\n", target, P.k);
        if (g_load_hook) g_load_hook();
        kofxi_state_resume(sys, kFramePointEntry);
    }
}

void play_frame(dream::System& sys) {
    if (P.seek_to != kNoSeek) do_seek(sys);  // si cargo un estado, no vuelve
    keep_mark(sys);
    if (P.seeking && P.k >= P.seek_target) {
        P.seeking = false;
        P.paused = P.pause_after_seek;
    }
    if (!V.active) apply_key(sys);  // la verificacion quiere saber si se separa, no corregirla
    const unsigned char* ram = sys.memory.ram();
    const std::uint32_t k = P.k;
    check_hash(ram);
    if (P.f.kind == 1) {
        const std::uint32_t v = k < P.f.inputs.size() ? P.f.inputs[k] : 0xFFFFFFFFu;
        g_kofxi_net_inputs[0] = static_cast<std::uint16_t>(v);
        g_kofxi_net_inputs[1] = static_cast<std::uint16_t>(v >> 16);
        note_input(0, g_kofxi_net_inputs[0]);
        note_input(1, g_kofxi_net_inputs[1]);
    }
    const std::uint16_t clock = read16(ram, kRoundClock);
    // 0.9.16: NEXT KO (KOF XI no tiene rounds): avanza rapido hasta que cae el siguiente personaje.
    if (P.skipping && P.kos_at_skip == 0xFFFFFFFFu) P.kos_at_skip = kos_now(ram);
    if (P.skipping && ((kofxi_match_signature(ram) & 0xFFFFu) != kSceneFight || kos_now(ram) > P.kos_at_skip))
        P.skipping = false;
    P.last_clock = clock;
    ++P.k;
    if (P.live) {
        g_live_buffered = live_buffered();
        if (P.live_ended && P.k >= total_frames()) P.st = St::Stopping;
        return;  // sin cuadros nuevos todavia: el vblank espera (kofxi_replay_hold_vblank)
    }
    if (P.k >= total_frames()) P.st = St::Stopping;  // vuelve en el proximo cuadro
}


// ---------------------------------------------------------------- TAKE OVER y punto de batalla
void takeover_begin(dream::System& sys) {
    P.tk_req = 0;
    P.tk_state = take_buffer();
    if (sys.nesting != 0 || !kofxi_state_save_portable(sys, P.tk_state)) {
        give_buffer(std::move(P.tk_state));
        say("TAKE OVER: COULD NOT SAVE THIS POINT");
        play_frame(sys);
        return;
    }
    P.tk_k = P.k;
    P.tk_snap = kofxi_input_capture();  // 0.9.16: los botones retenidos, para volver igual
    P.st = St::Takeover;
    P.paused = false;
    P.steps = 0;
    P.speed = 1;
    P.skipping = false;
    g_kofxi_net_inputs_on = false;  // los mandos van al juego; el lado de la repeticion lo pone el vblank
    if (g_load_hook) g_load_hook();
    std::fprintf(stderr, "repeticion: TAKE OVER P%u en el cuadro %u (otro lado: %s)\n", P.tk_side + 1, P.k,
                 P.tk_other == 0 ? "repeticion" : P.tk_other == 1 ? "muneco" : "segundo mando");
}

void takeover_frame(dream::System& sys) {
    if (P.tk_req == 2 || P.tk_req == 3) {
        const bool resume = P.tk_req == 3;
        P.tk_req = 0;
        try {
            kofxi_state_load_portable(sys, P.tk_state);
        } catch (...) {
            std::fprintf(stderr, "repeticion: TAKE OVER no pudo volver al punto\n");
            P.st = St::Stopping;
            return;
        }
        P.k = P.tk_k;
        if (resume) kofxi_input_apply(P.tk_snap);
        if (resume) {
            P.st = St::Playing;
            g_kofxi_net_inputs_on = P.f.kind == 1;
            give_buffer(std::move(P.tk_state));
            std::fprintf(stderr, "repeticion: sigue desde el cuadro %u\n", P.k);
        }
        if (g_load_hook) g_load_hook();
        kofxi_state_resume(sys, kFramePointEntry);
    }
    ++P.k;  // para el lado que sigue la repeticion (repeticiones de red, que van por cuadro)
}

void point_frame(dream::System& sys) {
    const int req = PT.req;
    PT.req = 0;
    if (req == 1) {
        if (sys.nesting == 0 && kofxi_state_save_portable(sys, PT.st)) {
            PT.has = true;
            PT.event = 1;
        } else {
            PT.event = 0;
        }
        ++PT.event_id;
        live_frame(sys.memory.ram());
        local_record(sys);
        return;
    }
    if (!PT.has) {
        PT.event = 3;
        ++PT.event_id;
        live_frame(sys.memory.ram());
        local_record(sys);
        return;
    }
    local_abort("vuelve al punto de batalla");
    try {
        kofxi_state_load_portable(sys, PT.st);
    } catch (...) {
        PT.has = false;
        std::fprintf(stderr, "punto de batalla: no se pudo cargar\n");
        return;
    }
    PT.event = 2;
    ++PT.event_id;
    PT.cool = 3;
    if (g_load_hook) g_load_hook();
    kofxi_state_resume(sys, kFramePointEntry);
}
}  // namespace

// ---------------------------------------------------------------- API
void kofxi_replay_configure(const std::string& dir, const std::string& version, bool record) {
    C.dir = dir;
    C.version = version;
    C.record = record;
    static bool warmed = false;
    if (!warmed) {
        warmed = true;
        prewarm_pool(2);
    }
}

void kofxi_replay_set_record(bool on) { g_user_record.store(on, std::memory_order_relaxed); }

void kofxi_replay_shutdown(int ms) {
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
    while (g_writing.load() > 0 && std::chrono::steady_clock::now() < until)
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
}

namespace {
void verify_finish() {
    V.active = false;
    V.done = true;
    std::size_t same = 0, bad = 0;
    for (const auto& r : V.results) (r.ok ? same : bad)++;
    const std::size_t skipped = V.queue.size() - V.results.size();
    std::string out = "kofxi: verificacion de repeticiones con la version " + C.version + " (" + C.dir + ")\n\n";
    for (const auto& r : V.results) {
        char line[512];
        std::snprintf(line, sizeof line, "%-9s %s  %u cuadros%s%s%s\n", r.ok ? "IGUAL" : "PROBLEMA", r.name.c_str(), r.frames,
                      r.version.empty() ? "" : ", grabada con la ", r.version.c_str(),
                      r.what.empty() ? "" : (std::string(": ") + r.what).c_str());
        out += line;
    }
    char tail[256];
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - V.t0).count();
    std::snprintf(tail, sizeof tail, "\nresultado: %zu iguales, %zu con problema%s%s (%.0f s)\n", same, bad,
                  skipped ? ", sin verificar " : "", skipped ? std::to_string(skipped).c_str() : "", s);
    out += tail;
    if (V.queue.empty()) out += "no hay repeticiones (.kxr) en esa carpeta\n";
    V.report = out;
    V.exit_code = bad || skipped || V.queue.empty() ? 1 : 0;
    std::error_code ec;
    fs::create_directories("logs", ec);
    if (std::FILE* f = std::fopen("logs/verificacion-replays.txt", "w")) {
        std::fputs(out.c_str(), f);
        std::fclose(f);
    }
    std::fputs(out.c_str(), stderr);
}

void verify_step() {
    if (V.aborted) V.next = V.queue.size();
    while (V.next < V.queue.size()) {
        const std::string path = V.queue[V.next++];
        V.cur = VerifyResult{};
        V.cur.name = fs::path(path).filename().string();
        V.cur_open = true;
        KofxiReplayFile head;
        std::string why;
        if (kofxi_replay_read_file(path, head, true, why)) {
            V.cur.version = meta_of(head, "version");
            V.cur.frames = static_cast<std::uint32_t>(std::strtoul(meta_of(head, "frames").c_str(), nullptr, 10));
        }
        std::string err;
        if (kofxi_replay_play(path, err)) return;
        verify_close(false, "no se pudo abrir: " + err, 0);
    }
    verify_finish();
}
}  // namespace

void kofxi_replay_frame_point(dream::System& sys) {
    kofxi::crash_note_frame(kofxi_match_signature(sys.memory.ram()));  // 0.9.19: para logs/crash.txt
    live_merge();
    if (P.live && P.st == St::Pending) {
        if (P.f.inputs.size() < kLiveMargin && !P.live_ended) {
            local_record(sys);  // el juego propio sigue mientras llega el margen
            return;
        }
        if (P.f.inputs.empty()) {  // se corto antes de empezar
            P.live = false;
            P.st = St::Off;
            P.f = KofxiReplayFile{};
            g_live_state = 3;
            return;
        }
    }
    if (PT.cool) --PT.cool;
    switch (P.st) {
        case St::Takeover: takeover_frame(sys); return;
        case St::Pending: local_abort("empieza una repeticion"); start_playback(sys); return;
        case St::Stopping:
            if (P.f.kind == 1) check_hash(sys.memory.ram());  // final del ultimo cuadro
            stop_playback(sys);
            return;
        case St::Playing:
            if (P.tk_req == 1) {
                takeover_begin(sys);
                return;
            }
            play_frame(sys);
            return;
        case St::Off: break;
    }
    if (PT.req) {
        point_frame(sys);
        return;
    }
    if (V.active) {
        verify_step();
        if (P.st == St::Pending) kofxi_replay_frame_point(sys);  // empieza ya, en este mismo punto
        return;
    }
    live_frame(sys.memory.ram());
    local_record(sys);
}

void kofxi_replay_vblank_p2(std::uint64_t vblank, std::uint16_t& buttons) {
    if (P.st == St::Takeover) {
        if (1u != P.tk_side && P.tk_other == 0) {  // el otro lado sigue la repeticion
            const std::size_t i = P.f.kind == 0 ? static_cast<std::size_t>(vblank - P.f.vbase) : P.k;
            if ((P.f.kind != 0 || vblank >= P.f.vbase) && i < P.f.inputs.size())
                buttons = static_cast<std::uint16_t>(P.f.inputs[i] >> 16);
            else
                buttons = 0xFFFFu;
        }
        note_input(1, buttons);
        return;
    }
    if ((P.st == St::Playing || P.st == St::Stopping) && P.f.kind == 0) {  // tambien el ultimo cuadro
        if (vblank >= P.f.vbase && vblank - P.f.vbase < P.f.inputs.size())
            buttons = static_cast<std::uint16_t>(P.f.inputs[static_cast<std::size_t>(vblank - P.f.vbase)] >> 16);
        else
            buttons = P.last_in[1];
        P.last_in[1] = buttons;
        note_input(1, buttons);
        return;
    }
    if (P.st != St::Off) return;
    live_note(1, buttons);
    local_vblank(vblank, buttons, true);
}

void kofxi_replay_vblank_p1(std::uint64_t vblank, std::uint16_t& buttons) {
    if (P.st == St::Takeover) {
        if (0u != P.tk_side && P.tk_other == 0) {  // el otro lado sigue la repeticion
            const std::size_t i = P.f.kind == 0 ? static_cast<std::size_t>(vblank - P.f.vbase) : P.k;
            if ((P.f.kind != 0 || vblank >= P.f.vbase) && i < P.f.inputs.size())
                buttons = static_cast<std::uint16_t>(P.f.inputs[i] );
            else
                buttons = 0xFFFFu;
        }
        note_input(0, buttons);
        return;
    }
    if ((P.st == St::Playing || P.st == St::Stopping) && P.f.kind == 0) {  // tambien el ultimo cuadro
        if (vblank >= P.f.vbase && vblank - P.f.vbase < P.f.inputs.size())
            buttons = static_cast<std::uint16_t>(P.f.inputs[static_cast<std::size_t>(vblank - P.f.vbase)]);
        else
            buttons = P.last_in[0];
        P.last_in[0] = buttons;
        note_input(0, buttons);
        return;
    }
    if (P.st != St::Off) return;
    live_note(0, buttons);
    local_vblank(vblank, buttons, false);
}

void kofxi_replay_net_begin(dream::System& sys, int frame, std::uint32_t trace_at_start, unsigned my_side,
                            const std::string& name_p1, const std::string& name_p2) {
    if (!recording_on()) {
        std::fprintf(stderr, "repeticion: pelea en red sin grabar (SAVE REPLAYS apagado)\n");
        return;
    }
    if (NR.on) kofxi_replay_net_session_end(frame - 1);  // la anterior quedo sin cerrar
    KofxiReplayFile f;
    f.kind = 1;
    const auto t0 = std::chrono::steady_clock::now();
    f.state = take_buffer();
    if (sys.nesting != 0 || !kofxi_state_save_portable(sys, f.state)) {
        give_buffer(std::move(f.state));
        std::fprintf(stderr, "repeticion: no se pudo guardar el estado al empezar la pelea en red\n");
        return;
    }
    std::fprintf(stderr, "repeticion: estado al empezar la pelea en red en %.1f ms\n", ms_since(t0));
    const unsigned char* ram = sys.memory.ram();
    f.meta = {{"kind", "net"},
              {"date", now_text("%Y-%m-%d %H:%M:%S")},
              {"p1", name_p1.empty() ? "P1" : name_p1},
              {"p2", name_p2.empty() ? "P2" : name_p2},
              {"team1", team_text(ram, 0)},
              {"team2", team_text(ram, 1)},
              {"side", std::to_string(my_side + 1)},
              {"version", C.version},
              {"sim", KOFXI_SIM_ID}};
    if (g_set_tag.id) {  // 0.9.25: el set de esta pelea
        f.meta.emplace_back("set", std::to_string(g_set_tag.id));
        f.meta.emplace_back("set_ft", std::to_string(g_set_tag.ft));
        f.meta.emplace_back("set_fight", std::to_string(g_set_tag.fight));
        f.meta.emplace_back("set_score", std::to_string(g_set_tag.s0) + "-" + std::to_string(g_set_tag.s1));
        g_set_tag = {};
    }
    f.f0 = frame;
    NR.f = std::move(f);
    NR.from = frame;
    NR.to = frame;
    NR.trace0 = trace_at_start;
    NR.base = ram_copy(ram);
    NR.keys.clear();
    NR.winner = 0;
    NR.on = true;
    NR.ended = false;
    ++g_rec_id;  // aviso REC (0.9.16)
}

void kofxi_replay_net_set_tag(std::uint32_t set_id, unsigned ft, unsigned fight, unsigned score_p1, unsigned score_p2) {
    g_set_tag = {set_id, ft, fight, score_p1, score_p2};
}

void kofxi_replay_net_key(dream::System& sys, int frame, std::uint32_t trace_before) {
    if (!NR.on || NR.ended) return;
    if (const int w = winner_now(sys.memory.ram())) NR.winner = w;
    if (!NR.base || frame <= NR.from || trace_before == 0) return;
    if ((frame - NR.from) % static_cast<int>(kofxi_replay_key_every) != 0) return;
    // Una foto que un rollback invalida despues se descarta al cerrar; la siguiente se compara con esta igual,
    // asi que desde ahi la cadena queda cortada y tambien se descartan las siguientes (ver net_finish).
    RamBase now = ram_copy(sys.memory.ram());
    NR.keys.push_back({frame, trace_before, key_async(NR.base, now, static_cast<std::uint32_t>(frame - NR.from))});
    NR.base = std::move(now);
}

void kofxi_replay_net_end(int frame) {
    if (!NR.on || NR.ended) return;
    NR.to = frame;
    NR.ended = true;
}

bool kofxi_replay_net_pending(int& from, int& to) {
    if (!NR.on || !NR.ended) return false;
    from = NR.from;
    to = NR.to;
    return true;
}

void kofxi_replay_net_finish(const std::vector<std::uint32_t>& inputs, const std::vector<std::uint32_t>& traces,
                             std::uint32_t start_trace) {
    if (!NR.on) return;
    NR.on = false;
    KofxiReplayFile f = std::move(NR.f);
    NR.f = KofxiReplayFile{};
    struct Back {  // si no se escribe, el bufer vuelve a la reserva
        KofxiReplayFile& f;
        ~Back() { if (!f.state.empty() || f.state.capacity()) give_buffer(std::move(f.state)); }
    } back{f};
    // El estado se tomo en el primer paso por ese cuadro; si un rollback lo corrigio despues, la
    // huella confirmada del inicio no coincide y la grabacion no sirve.
    if (NR.trace0 != 0 && start_trace != 0 && start_trace != NR.trace0) {
        std::fprintf(stderr, "repeticion en red descartada: el inicio de la pelea se corrigio despues\n");
        return;
    }
    if (!recording_on()) {
        std::fprintf(stderr, "repeticion en red descartada: SAVE REPLAYS se apago durante la pelea\n");
        return;
    }
    auto pending = std::move(NR.keys);
    NR.keys.clear();
    NR.base.reset();
    if (inputs.size() < 120) return;
    f.inputs = inputs;
    f.hashes = traces;
    f.meta.emplace_back("frames", std::to_string(inputs.size()));
    if (NR.winner) f.meta.emplace_back("winner", std::to_string(NR.winner));
    // Fotos: solo las de cuadros cuyo rastro anterior es el confirmado (rastro i = final del cuadro from + i).
    // Van encadenadas: desde la primera que no sirve, ninguna.
    std::vector<std::future<KofxiReplayFile::Key>> keys;
    for (auto& p : pending) {
        const long idx = static_cast<long>(p.frame) - 1 - static_cast<long>(NR.from);
        if (idx < 0 || static_cast<std::size_t>(idx) >= traces.size() || traces[static_cast<std::size_t>(idx)] != p.trace_before)
            break;
        keys.push_back(std::move(p.key));
    }
    write_async(std::move(f), now_text("%Y-%m-%d_%H-%M-%S_net.kxr"), std::move(keys));
}

void kofxi_replay_net_session_end(int last_frame) {
    if (!NR.on) return;
    if (!NR.ended) {
        NR.to = last_frame;
        NR.ended = true;
    }
}

std::vector<KofxiReplayEntry> kofxi_replay_list() {
    std::vector<KofxiReplayEntry> out;
    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(C.dir, ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".kxr") files.push_back(e.path());
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return a.filename() > b.filename(); });
    for (const auto& p : files) {
        KofxiReplayFile f;
        std::string error;
        if (!kofxi_replay_read_file(p.string(), f, true, error)) continue;
        KofxiReplayEntry e;
        e.path = p.string();
        const std::string date = meta_of(f, "date");  // AAAA-MM-DD HH:MM:SS
        e.when = date.size() >= 16 ? date.substr(8, 2) + "/" + date.substr(5, 2) + " " + date.substr(11, 5) : date;
        const std::string kind = meta_of(f, "kind");
        e.kind = kind == "net" ? "NET" : kind == "vs" ? "VS" : "CPU";
        e.p1 = meta_of(f, "p1");
        e.p2 = meta_of(f, "p2");
        e.team1 = meta_of(f, "team1");
        e.team2 = meta_of(f, "team2");
        e.version = meta_of(f, "version");
        e.winner = std::atoi(meta_of(f, "winner").c_str());
        e.frames = static_cast<std::uint32_t>(std::strtoul(meta_of(f, "frames").c_str(), nullptr, 10));
        e.set_id = static_cast<std::uint32_t>(std::strtoul(meta_of(f, "set").c_str(), nullptr, 10));  // 0.9.25
        e.set_ft = static_cast<unsigned>(std::atoi(meta_of(f, "set_ft").c_str()));
        e.set_fight = static_cast<unsigned>(std::atoi(meta_of(f, "set_fight").c_str()));
        std::sscanf(meta_of(f, "set_score").c_str(), "%u-%u", &e.set_score[0], &e.set_score[1]);
        out.push_back(std::move(e));
    }
    return out;
}

bool kofxi_replay_play(const std::string& path, std::string& error) {
    if (kofxi_net_on()) {
        error = "NOT DURING NETPLAY";
        return false;
    }
    if (P.st != St::Off) {
        error = "A REPLAY IS ALREADY PLAYING";
        return false;
    }
    KofxiReplayFile f;
    std::string why;
    if (!kofxi_replay_read_file(path, f, false, why)) {
        error = "CANNOT READ THIS REPLAY";
        std::fprintf(stderr, "repeticion: %s: %s\n", path.c_str(), why.c_str());
        return false;
    }
    if (f.state.empty() || (f.kind == 0 && f.hashes.empty()) || (f.kind == 1 && f.inputs.empty())) {
        error = "EMPTY REPLAY";
        return false;
    }
    // 0.9.16: se avisa solo si la simulacion de la pelea cambio (o no se sabe), no por cualquier version distinta.
    const std::string version = meta_of(f, "version"), sim = sim_of(f.meta);
    // 0.9.28: versiones de simulacion que dan la misma pelea que esta. 33e1d20a (0.9.14-0.9.27.1): 0.9.28 solo
    // agrego caminos directos a la RAM en las lecturas y escrituras de 8/16 bits, con el mismo resultado byte a byte
    // (recomp/tests/test_sq_mmu.cpp); la huella cambio porque cambio el archivo. 8cb46f3b: las pruebas test1/test2
    // de 0.9.28, antes de que dsp_pack contara el exponente con countl_zero (mismo resultado para todo valor).
    static const char* const kSameSim[] = {"33e1d20a", "8cb46f3b"};
    bool same_sim = sim == KOFXI_SIM_ID;
    for (const char* other : kSameSim) same_sim = same_sim || sim == other;
    if (!same_sim && !version.empty())
        say(f.keys.empty() ? "REPLAY FROM V" + version + ": IT MAY NOT MATCH THIS VERSION"
                           : "REPLAY FROM V" + version + ": IT WILL CORRECT ITSELF IF IT DRIFTS");
    P.f = std::move(f);
    P.st = St::Pending;
    std::fprintf(stderr, "repeticion: %s\n", path.c_str());
    return true;
}

void kofxi_replay_stop() {
    if (P.st == St::Playing || P.st == St::Takeover) P.st = St::Stopping;
    else if (P.st == St::Pending) {
        P.st = St::Off;
        P.f = KofxiReplayFile{};
        if (P.live) {
            P.live = false;
            g_live_state = 3;
        }
    }
    P.paused = false;
}

void kofxi_replay_toggle_pause() {
    if (P.st != St::Playing || P.live) return;
    P.paused = !P.paused;
    P.steps = 0;
}

void kofxi_replay_step() {
    if (P.st == St::Playing && P.paused && !P.live) ++P.steps;
}

void kofxi_replay_change_speed(int delta) {
    if (P.live) return;
    static const unsigned kSpeeds[] = {1, 2, 4};
    int i = P.speed >= 4 ? 2 : P.speed >= 2 ? 1 : 0;
    i = std::clamp(i + delta, 0, 2);
    P.speed = kSpeeds[i];
}

void kofxi_replay_skip_round() {
    if (P.st != St::Playing || P.live) return;
    P.skipping = true;
    P.paused = false;
    P.kos_at_skip = 0xFFFFFFFFu;  // se mide en el proximo cuadro
}

void kofxi_replay_seek(int frames) {
    if (P.st != St::Playing || P.live || V.active) return;
    const long long target = static_cast<long long>(P.seeking ? P.seek_target : P.k) + frames;
    if (P.seek_to == kNoSeek && !P.seeking) P.pause_after_seek = P.paused;
    P.paused = false;  // para que avance mientras busca; se vuelve a pausar al llegar si estaba en pausa
    P.steps = 0;
    P.seek_to = static_cast<std::uint32_t>(std::max(0LL, target));
    P.skipping = false;
}

void kofxi_replay_restart() {
    if (P.st != St::Playing || P.live || V.active) return;
    P.pause_after_seek = false;  // 0.9.16: reiniciar siempre empieza a andar (en pausa quedaba la imagen en negro)
    P.paused = false;
    P.steps = 0;
    P.seek_to = 0;
    P.skipping = false;
}

bool kofxi_replay_playing() { return P.st != St::Off; }

bool kofxi_replay_hold_vblank() {
    if (P.live && P.st == St::Playing) {
        live_merge();  // mientras espera no hay punto de cuadro: los cuadros se recogen aqui
        return P.k >= P.f.inputs.size() && !P.live_ended;
    }
    if (P.st != St::Playing || !P.paused) return false;
    if (P.steps > 0) {
        --P.steps;
        return false;
    }
    return true;
}

unsigned kofxi_replay_speed_now() {
    if (V.active) return 0;  // verificacion: a toda velocidad, tambien entre una y otra
    if (P.st != St::Playing) return 1;
    if (P.live) return live_speed();
    return P.skipping || P.seeking ? 0u : P.speed;
}

bool kofxi_replay_should_present(std::uint64_t vblank) {
    if (V.active) return vblank % 30 == 0;
    if (P.st != St::Playing) return true;
    if (P.live) return live_speed() <= 1 || vblank % live_speed() == 0;
    if (P.skipping || P.seeking) return false;
    return P.speed <= 1 || vblank % P.speed == 0;
}

bool kofxi_replay_quiet() {
    return V.active || (P.st == St::Playing && (P.live ? live_speed() > 1 : (P.skipping || P.seeking || P.speed > 1)));
}

std::vector<std::uint8_t> kofxi_replay_state_buffer() { return take_buffer(); }
void kofxi_replay_state_buffer_return(std::vector<std::uint8_t>&& b) { give_buffer(std::move(b)); }

bool kofxi_replay_live_begin(KofxiReplayFile&& f) {
    std::lock_guard<std::mutex> lock(LF.m);
    if (LF.has_file || g_live_state == 1 || g_live_state == 2) return false;
    LF.file = std::move(f);
    LF.file.kind = 1;
    LF.has_file = true;
    LF.inputs.clear();
    LF.hashes.clear();
    LF.ended = false;
    g_live_state = 1;
    return true;
}

void kofxi_replay_live_feed(const std::vector<std::uint32_t>& inputs, const std::vector<std::uint32_t>& hashes) {
    std::lock_guard<std::mutex> lock(LF.m);
    LF.inputs.insert(LF.inputs.end(), inputs.begin(), inputs.end());
    LF.hashes.insert(LF.hashes.end(), hashes.begin(), hashes.end());
}

void kofxi_replay_live_end() {
    std::lock_guard<std::mutex> lock(LF.m);
    LF.ended = true;
    if (LF.has_file) {  // nunca empezo
        LF.has_file = false;
        LF.file = KofxiReplayFile{};
        g_live_state = 3;
    }
}

int kofxi_replay_live_state() { return g_live_state.load(); }
std::uint32_t kofxi_replay_live_buffered() { return g_live_buffered.load(); }
bool kofxi_replay_live_desync() { return P.live && P.desync; }

bool kofxi_replay_verify_start(const std::string& dir) {
    if (V.active || V.done) return false;
    C.dir = dir.empty() ? C.dir : dir;
    g_user_record.store(false, std::memory_order_relaxed);  // no se graba nada mientras se verifica
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(C.dir, ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".kxr") V.queue.push_back(e.path().string());
    std::sort(V.queue.begin(), V.queue.end());
    V.active = true;
    V.t0 = std::chrono::steady_clock::now();
    std::fprintf(stderr, "verificacion: %zu repeticiones en %s\n", V.queue.size(), C.dir.c_str());
    return true;
}

void kofxi_replay_verify_abort() {
    if (!V.active) return;
    V.aborted = true;
    kofxi_replay_stop();
}

bool kofxi_replay_verify_finished(int& exit_code) {
    if (!V.done) return false;
    exit_code = V.exit_code;
    return true;
}

bool kofxi_replay_verifying() { return V.active; }

KofxiReplayStatus kofxi_replay_status() {
    KofxiReplayStatus s;
    s.message = g_message;
    s.message_id = g_message_id;
    s.rec_id = g_rec_id;
    s.playing = P.st != St::Off;
    if (V.active) {
        s.verify_total = static_cast<std::uint32_t>(V.queue.size());
        s.verify_index = static_cast<std::uint32_t>(V.next);
        s.verify_bad = 0;
        for (const auto& r : V.results) s.verify_bad += r.ok ? 0u : 1u;
    }
    if (!s.playing) return s;
    s.paused = P.paused;
    s.skipping = P.skipping;
    s.seeking = P.seeking || P.seek_to != kNoSeek;
    s.speed = P.speed;
    s.frame = P.k;
    s.frames = total_frames();
    s.desync = P.desync;
    s.desync_frame = P.desync_frame;
    const std::string kind = meta_of(P.f, "kind");
    s.kind = P.live ? "LIVE" : kind == "net" ? "NET" : kind == "vs" ? "VS" : "CPU";
    s.p1 = meta_of(P.f, "p1");
    s.p2 = meta_of(P.f, "p2");
    for (unsigned side = 0; side < 2; ++side) s.history[side].assign(P.hist[side].begin(), P.hist[side].end());
    s.takeover = P.st == St::Takeover;
    s.takeover_side = P.tk_side;
    s.takeover_other = P.tk_other;
    return s;
}

bool kofxi_replay_takeover(unsigned side, unsigned other) {
    if (P.st != St::Playing || P.live || V.active) return false;
    P.tk_side = side & 1u;
    P.tk_other = other > 2 ? 0u : other;
    P.tk_req = 1;
    return true;
}
void kofxi_replay_takeover_retry() {
    if (P.st == St::Takeover) P.tk_req = 2;
}
void kofxi_replay_takeover_resume() {
    if (P.st == St::Takeover) P.tk_req = 3;
}
bool kofxi_replay_in_takeover() { return P.st == St::Takeover; }
unsigned kofxi_replay_takeover_side() { return P.tk_side; }
unsigned kofxi_replay_takeover_other() { return P.tk_other; }

void kofxi_point_request(KofxiPoint what) {
    if (P.st != St::Off) return;
    PT.req = what == KofxiPoint::Save ? 1 : 2;
}
bool kofxi_point_has() { return PT.has; }
bool kofxi_point_busy() { return PT.req != 0 || PT.cool != 0; }
unsigned kofxi_point_event(std::uint32_t& id) {
    id = PT.event_id;
    return PT.event;
}
void kofxi_replay_set_load_hook(void (*hook)()) { g_load_hook = hook; }

// Maquina nueva (reinicio del juego): el historial de la pelea anterior no sigue en pantalla.
void kofxi_live_input_reset() {
    LH = LiveHistory{};
    g_leader_memo[0] = LeaderMemo{};
    g_leader_memo[1] = LeaderMemo{};
}

void kofxi_live_input_net(std::uint16_t p1, std::uint16_t p2, bool fight, bool cpu1, bool cpu2) {
    // Partida en red: los botones de un cuadro ya confirmado (nunca los supuestos de GekkoNet, que un
    // rollback puede cambiar). Mismo formato que en el vblank: activos en bajo.
    if (fight && !LH.fight) {
        LH.hist[0].clear();
        LH.hist[1].clear();
    }
    LH.on = true;
    LH.fight = fight;
    LH.cpu[0] = fight && cpu1;
    LH.cpu[1] = fight && cpu2;
    live_note(0, p1);
    live_note(1, p2);
    kofxi::crash_note_frame(fight ? kSceneFight : 0u);  // en red: un cuadro confirmado
}

KofxiLiveInput kofxi_live_input() {
    KofxiLiveInput v;
    v.active = LH.on;
    for (unsigned side = 0; side < 2; ++side) {
        v.cpu[side] = LH.cpu[side];
        v.history[side].assign(LH.hist[side].begin(), LH.hist[side].end());
    }
    return v;
}

bool kofxi_replay_flash_suspended() { return P.flash_suspended; }

const std::vector<std::uint8_t>& kofxi_replay_flash_backup() {
    static const std::vector<std::uint8_t> empty;
    return P.flash_suspended ? P.flash_backup : empty;
}

// 0.9.17: los nombres del panel TEAM en mayusculas y minusculas, los mismos del port PS2 (la lista de
// odabugs, formas cortas). kofxi_char_name sigue en mayusculas para los registros. Aqui y no en versus.cpp:
// es solo para mostrar, fuera de la version de simulacion.
const char* kofxi_char_display_name(unsigned id) {
    static const char* const kNames[] = {
        "Ash", "Oswald", "Shen Woo", "Elisabeth", "Duo Lon", "Benimaru", "Terry", "Kim",
        "Duck King", "Ryo", "Yuri", "King", "B. Jenet", "Gato", "Tizoc", "Ralf",
        "Clark", "Whip", "Athena", "Kensou", "Momoko", "Vanessa", "Mary", "Ramon",
        "Malin", "Kasumi", "Eiji", "K'", "Kula", "Maxima", "Kyo", "Iori",
        "Shingo", "Gai", "Hayate", "Adelheid", "Silber", "Jyazu", "Shion", "Magaki"};
    return id < sizeof kNames / sizeof kNames[0] ? kNames[id] : nullptr;
}
