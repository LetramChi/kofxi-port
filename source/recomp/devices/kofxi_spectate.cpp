// Espectadores en red (fase 9.9.2). Ver kofxi_spectate.h.
//
// Paquetes ("KXS1" + tipo), todos con enteros little-endian:
//   espectador -> anfitrion
//     H  hola: version del protocolo, huella del juego, nombre        (cada 0,5 s hasta recibir S)
//     A  descarga: id del estado, recibidos, primer pedazo que falta y mapa de los 8192 siguientes
//     F  cuadros: id del estado y cuantos cuadros seguidos tiene      (cada 0,1 s; tambien sirve de "sigo aqui")
//     X  me voy
//   anfitrion -> espectador
//     R  no: 1 lleno, 2 otro ejecutable o datos, 3 la partida no empezo (reintenta), 4 termino
//     S  estado: id, cuadro, tamano original y comprimido, pedazos, nombres   (cada 0,5 s durante la descarga)
//     C  pedazo del estado comprimido
//     I  cuadros: id, ultimo cuadro confirmado, primero que va, cuantos, y por cada uno entrada y huella
//     X  la partida termino
//     N  set nuevo en la misma sesion (0.9.26): el espectador vuelve a saludar y baja un estado nuevo
//
// El estado se toma al empezar un cuadro real y se comprime en otro hilo. Puede venir de un cuadro
// que despues corrige un rollback: solo se entrega cuando ese cuadro esta confirmado y su huella
// sigue igual (si no, se toma otro). Los cuadros solo se mandan confirmados, con su huella.
#include "kofxi_spectate.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include <gekkonet.h>

#include "kofxi_deflate.h"
#include "kofxi_net_lobby.h"
#include "kofxi_replay.h"
#include "kofxi_udp.h"

bool kofxi_state_save_portable(dream::System& sys, std::vector<std::uint8_t>& out);

namespace {

constexpr char kMagic[4] = {'K', 'X', 'S', '1'};
constexpr std::uint8_t kProto = 1;
constexpr unsigned kMaxSpectators = 8;
constexpr std::size_t kChunk = 1180;           // datos por paquete (cabe en cualquier MTU de internet)
constexpr unsigned kChunksPerFrame = 8;        // tope por internet (~560 kB/s); el ritmo real lo marca el ping
constexpr unsigned kChunksPerFrameLan = 32;    // ~2,2 MB/s si todos los que descargan estan en la red local
constexpr unsigned kFramesPerPacket = 140;     // 8 bytes por cuadro: 1120 bytes
constexpr double kSilenceDrop = 10.0;          // segundos sin noticias: se da por ido
constexpr double kSnapshotReuse = 20.0;        // un estado sirve para los que entran en estos segundos
constexpr unsigned kAckBits = 8192;  // mapa de 1 kB: cubre unos 9 MB de estado comprimido

double now_s() {
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// ---- escritura y lectura de paquetes ----
struct W {
    std::vector<unsigned char> b;
    explicit W(char type) {
        b.assign(kMagic, kMagic + 4);
        b.push_back(static_cast<unsigned char>(type));
    }
    W& u8(unsigned v) {
        b.push_back(static_cast<unsigned char>(v));
        return *this;
    }
    W& u16(unsigned v) {
        for (int i = 0; i < 2; ++i) b.push_back(static_cast<unsigned char>(v >> (8 * i)));
        return *this;
    }
    W& u32(std::uint32_t v) {
        for (int i = 0; i < 4; ++i) b.push_back(static_cast<unsigned char>(v >> (8 * i)));
        return *this;
    }
    W& str(const std::string& s) {
        const std::size_t n = std::min<std::size_t>(s.size(), 255);
        u8(static_cast<unsigned>(n));
        b.insert(b.end(), s.begin(), s.begin() + static_cast<std::ptrdiff_t>(n));
        return *this;
    }
    W& bytes(const unsigned char* p, std::size_t n) {
        b.insert(b.end(), p, p + n);
        return *this;
    }
};

struct R {
    const unsigned char* p;
    const unsigned char* end;
    bool ok = true;
    bool need(std::size_t n) {
        if (static_cast<std::size_t>(end - p) < n) ok = false;
        return ok;
    }
    unsigned u8() { return need(1) ? *p++ : 0u; }
    unsigned u16() {
        if (!need(2)) return 0;
        const unsigned v = p[0] | p[1] << 8;
        p += 2;
        return v;
    }
    std::uint32_t u32() {
        if (!need(4)) return 0;
        std::uint32_t v = 0;
        for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(p[i]) << (8 * i);
        p += 4;
        return v;
    }
    std::string str() {
        const unsigned n = u8();
        if (!need(n)) return {};
        std::string s(reinterpret_cast<const char*>(p), n);
        p += n;
        return s;
    }
};

bool is_ours(const unsigned char* d, unsigned len) { return len >= 5 && std::memcmp(d, kMagic, 4) == 0; }

// Direccion de la red local o de este mismo PC ("IP:PUERTO" o "[v6]:PUERTO"): ahi la descarga va mas rapido.
bool is_lan(const std::string& a) {
    static const bool force_wan = std::getenv("KOFXI_SPECT_WAN") != nullptr;  // pruebas: todo como internet
    if (force_wan) return false;
    if (a.rfind("127.", 0) == 0 || a.rfind("10.", 0) == 0 || a.rfind("192.168.", 0) == 0) return true;
    if (a.rfind("172.", 0) == 0) {
        const int second = std::atoi(a.c_str() + 4);
        return second >= 16 && second <= 31;
    }
    return a.rfind("[fe80:", 0) == 0 || a.rfind("[fd", 0) == 0 || a.rfind("[::1]", 0) == 0;
}

// Nombre para mostrar: lo mismo que acepta la sala.
std::string clean_name(const std::string& n) {
    std::string out = kofxi_net_clean_name(n);
    return out.empty() ? "WATCHER" : out;
}

// =====================================================================================  anfitrion
struct Snapshot {
    std::uint32_t sid = 0;
    int f0 = 0;
    std::uint32_t raw = 0, chunks = 0;
    std::vector<std::uint8_t> packed;
    std::atomic<bool> ready{false};
    bool failed = false;
    bool valid = false;
    std::uint32_t expect = 0;  // huella del cuadro f0 - 1 al tomarlo
    double taken = 0;
    std::thread worker;
    ~Snapshot() {
        if (worker.joinable()) worker.join();
    }
};

struct Spec {
    std::string addr, name;
    std::uint32_t nonce = 0;  // del espectador: el mismo saludo puede llegar por varias direcciones
    int st = 0;  // 0 espera un estado, 1 descargando, 2 mirando
    std::shared_ptr<Snapshot> snap;
    std::vector<std::uint8_t> got;
    std::vector<float> sent_at_chunk;  // cuando se mando cada pedazo (no se repite antes de 0,3 s)
    std::uint32_t got_count = 0, cursor = 0;
    double last_rx = 0, last_header = 0, joined = 0, last_beat = 0, sent_at = 0, progress_at = 0;
    std::uint32_t contig = 0, next_send = 0;
    std::uint64_t chunks_sent = 0, frames_sent = 0;
};

struct Host {
    bool on = false;
    GekkoNetAdapter* net = nullptr;
    std::string fp, p1, p2;
    KofxiSpectHostSource src;
    std::vector<Spec> specs;
    std::shared_ptr<Snapshot> snap;
    std::uint32_t next_sid = 1;
    bool started = false;
    unsigned rr = 0;
    std::string last_name;
    double last_join = 0;
    std::mutex status_m;  // lo que lee el menu o la pantalla desde otro hilo
    unsigned shown_count = 0;
    std::uint64_t joins = 0, snapshots = 0, discarded = 0;
    double t_base = now_s();  // para guardar tiempos cortos en float
    // Por internet (etapa 2): espectadores que pidieron mirar por el codigo. Se les manda un paquete
    // corto cada 0,2 s durante 15 s para que el router de este PC deje pasar sus saludos.
    struct Punch {
        std::string name;
        std::vector<std::string> addrs;
        double until = 0;
    };
    std::vector<Punch> punches;
    double punch_at = 0;
    // Ritmo de descarga por internet (pedazos por cuadro). Empieza bajo y sube mientras el ping con el
    // rival siga como al principio; si sube o el rival deja de llegar, baja a la mitad (prueba 2b: a
    // 8 pedazos por cuadro la descarga ahogo la conexion de la casa del invitado y se corto la partida).
    double rate = 1.5, credit = 0, rate_at = 0, base_ping = 0;
    unsigned slowdowns = 0;
} H;

void send_to(const std::string& addr, const W& w) {
    if (!H.net) return;
    GekkoNetAddress a{const_cast<char*>(addr.data()), static_cast<unsigned>(addr.size())};
    H.net->send_data(&a, reinterpret_cast<const char*>(w.b.data()), static_cast<int>(w.b.size()));
}

Spec* find_spec(const std::string& addr) {
    for (auto& s : H.specs)
        if (s.addr == addr) return &s;
    return nullptr;
}

void publish_count() {
    std::lock_guard<std::mutex> lock(H.status_m);
    unsigned n = 0;
    for (const auto& s : H.specs) n += s.st == 2 ? 1u : 0u;
    H.shown_count = n;
}

void drop(std::size_t i, const char* why) {
    const Spec& s = H.specs[i];
    std::fprintf(stderr, "espectador %s (%s): %s (estado %u pedazos enviados, %llu cuadros enviados)\n", s.name.c_str(),
                 s.addr.c_str(), why, static_cast<unsigned>(s.chunks_sent), static_cast<unsigned long long>(s.frames_sent));
    H.specs.erase(H.specs.begin() + static_cast<std::ptrdiff_t>(i));
    publish_count();
}

void send_header(Spec& s) {
    const Snapshot& n = *s.snap;
    send_to(s.addr, W('S').u32(n.sid).u32(static_cast<std::uint32_t>(n.f0)).u32(n.raw)
                        .u32(static_cast<std::uint32_t>(n.packed.size())).u32(n.chunks).str(H.p1).str(H.p2));
    s.last_header = now_s();
}

void send_chunk(Spec& s, std::uint32_t idx) {
    const Snapshot& n = *s.snap;
    const std::size_t at = static_cast<std::size_t>(idx) * kChunk;
    const std::size_t len = std::min(kChunk, n.packed.size() - at);
    send_to(s.addr, W('C').u32(n.sid).u32(idx).bytes(n.packed.data() + at, len));
    ++s.chunks_sent;
}

// Cuadros [s.next_send, ultimo confirmado] (relativos al estado), en paquetes de hasta 140.
void send_frames(Spec& s, int confirmed, unsigned max_packets) {
    const int f0 = s.snap->f0;
    const double t = now_s();
    // Sin avance en 0,4 s: lo que no llego se vuelve a mandar desde el primero que falta.
    if (s.next_send > s.contig && t - s.progress_at > 0.4) {
        s.next_send = s.contig;
        s.progress_at = t;
    }
    const int last_rel = confirmed - f0;  // ultimo relativo que se puede mandar
    for (unsigned k = 0; k < max_packets && static_cast<int>(s.next_send) <= last_rel; ++k) {
        const std::uint32_t start = s.next_send;
        const auto count = static_cast<std::uint32_t>(
            std::min<int>(static_cast<int>(kFramesPerPacket), last_rel - static_cast<int>(start) + 1));
        W w('I');
        w.u32(s.snap->sid).u32(static_cast<std::uint32_t>(confirmed)).u32(start).u16(count);
        std::uint32_t n = 0;
        for (; n < count; ++n) {
            std::uint32_t in = 0xFFFFFFFFu, hash = 0;
            if (!H.src.frame || !H.src.frame(f0 + static_cast<int>(start + n), in, hash)) break;
            w.u32(in).u32(hash);
        }
        if (n == 0) break;
        if (n < count) {  // no deberia pasar: se corta el paquete donde se acaban los datos
            w.b[4 + 1 + 12] = static_cast<unsigned char>(n);
            w.b[4 + 1 + 13] = static_cast<unsigned char>(n >> 8);
            w.b.resize(4 + 1 + 14 + n * 8);
        }
        send_to(s.addr, w);
        s.next_send = start + n;
        s.frames_sent += n;
        s.sent_at = t;
        s.last_beat = t;
    }
    if (t - s.last_beat > 0.5) {  // sin cuadros nuevos (el rival se atraso): aviso de que sigo
        send_to(s.addr, W('I').u32(s.snap->sid).u32(static_cast<std::uint32_t>(confirmed)).u32(s.next_send).u16(0));
        s.last_beat = t;
    }
}

void take_snapshot(dream::System& sys, int frame) {
    auto n = std::make_shared<Snapshot>();
    n->sid = H.next_sid++;
    n->f0 = frame;
    n->taken = now_s();
    n->expect = frame > 0 && H.src.trace_now ? H.src.trace_now(frame - 1) : 0u;
    std::vector<std::uint8_t> raw = kofxi_replay_state_buffer();  // ya preparado: sin tiron
    const auto t0 = std::chrono::steady_clock::now();
    if (!kofxi_state_save_portable(sys, raw)) {
        kofxi_replay_state_buffer_return(std::move(raw));
        std::fprintf(stderr, "espectadores: no se pudo tomar el estado en el cuadro %d\n", frame);
        return;
    }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    n->raw = static_cast<std::uint32_t>(raw.size());
    Snapshot* p = n.get();
    n->worker = std::thread([p, data = std::move(raw)]() mutable {
        std::vector<std::uint8_t> out(kofxi_deflate_bound(data.size()));
        const std::size_t len = kofxi_deflate(data.data(), data.size(), out.data(), out.size());
        if (len == 0) {
            p->failed = true;
        } else {
            out.resize(len);
            out.shrink_to_fit();
            p->packed = std::move(out);
            p->chunks = static_cast<std::uint32_t>((p->packed.size() + kChunk - 1) / kChunk);
        }
        kofxi_replay_state_buffer_return(std::move(data));
        p->ready = true;
    });
    ++H.snapshots;
    std::fprintf(stderr, "espectadores: estado del cuadro %d tomado en %.1f ms (%.1f MB), comprimiendo\n", frame, ms,
                 n->raw / 1048576.0);
    H.snap = std::move(n);
}

void host_handle(const std::string& addr, R& r, char type) {
    const double t = now_s();
    Spec* s = find_spec(addr);
    if (s) s->last_rx = t;
    switch (type) {
        case 'H': {
            const unsigned proto = r.u8();
            const std::string fp = r.str();
            const std::string name = clean_name(r.str());
            if (!r.ok) return;
            if (s) return;  // ya esta: solo era un reintento
            // Por codigo el espectador saluda a todas las direcciones del anfitrion (red local, IPv4 e
            // IPv6) y puede llegar por mas de una: vale solo la primera (antes quedaban dos y el estado
            // se mandaba dos veces: 11 s en vez de 3).
            const std::uint32_t nonce = r.need(4) ? r.u32() : 0u;
            if (nonce)
                for (const auto& o : H.specs)
                    if (o.nonce == nonce) return;
            if (proto != kProto || (!H.fp.empty() && !fp.empty() && fp != H.fp)) {
                send_to(addr, W('R').u8(2));
                std::fprintf(stderr, "espectador %s (%s) rechazado: otro ejecutable o datos\n", name.c_str(), addr.c_str());
                return;
            }
            if (!H.started) {
                send_to(addr, W('R').u8(3));
                return;
            }
            if (H.specs.size() >= kMaxSpectators) {
                send_to(addr, W('R').u8(1));
                return;
            }
            Spec n;
            n.addr = addr;
            n.name = name;
            n.nonce = nonce;
            n.last_rx = n.joined = t;
            H.specs.push_back(std::move(n));
            ++H.joins;
            std::fprintf(stderr, "espectador %s (%s): quiere mirar\n", name.c_str(), addr.c_str());
            return;
        }
        case 'A': {
            if (!s || !s->snap) return;
            const std::uint32_t sid = r.u32();
            r.u32();  // recibidos (informativo)
            const std::uint32_t first = r.u32();
            const unsigned nbits = r.u16();
            if (!r.ok || sid != s->snap->sid) return;
            const std::uint32_t chunks = s->snap->chunks;
            for (std::uint32_t i = 0; i < std::min(first, chunks); ++i)
                if (!s->got[i]) {
                    s->got[i] = 1;
                    ++s->got_count;
                }
            for (unsigned b = 0; b < nbits && r.need((b >> 3) + 1); ++b) {
                const std::uint32_t i = first + b;
                if (i < chunks && (r.p[b >> 3] >> (b & 7) & 1) && !s->got[i]) {
                    s->got[i] = 1;
                    ++s->got_count;
                }
            }
            if (s->st == 1 && first >= chunks) {
                s->st = 2;
                s->contig = s->next_send = 0;
                s->progress_at = t;
                publish_count();
                {
                    std::lock_guard<std::mutex> lock(H.status_m);
                    H.last_name = s->name;
                    H.last_join = t;
                }
                std::fprintf(stderr, "espectador %s: estado entregado en %.1f s (%u pedazos, %u reenvios); mirando desde el cuadro %d"
                             " (por internet: ritmo %.1f pedazos por cuadro, %u frenadas por el ping)\n",
                             s->name.c_str(), t - s->joined, chunks,
                             static_cast<unsigned>(s->chunks_sent > chunks ? s->chunks_sent - chunks : 0), s->snap->f0,
                             H.rate, H.slowdowns);
            }
            return;
        }
        case 'F': {
            if (!s || !s->snap) return;
            const std::uint32_t sid = r.u32();
            const std::uint32_t contig = r.u32();
            if (!r.ok || sid != s->snap->sid) return;
            if (contig > s->contig) {
                s->contig = contig;
                s->progress_at = t;
                if (s->next_send < contig) s->next_send = contig;
            }
            return;
        }
        case 'X': {
            for (std::size_t i = 0; i < H.specs.size(); ++i)
                if (H.specs[i].addr == addr) {
                    drop(i, "se fue");
                    break;
                }
            return;
        }
        default:
            return;
    }
}

// =====================================================================================  espectador
struct Client {
    std::thread th;
    std::atomic<bool> stop{false};
    std::mutex m;
    KofxiSpectStatus st;
    // Al salir del programa el hilo tiene que estar terminado: un std::thread sin unir al destruirse
    // cierra el proceso con "libc++abi: terminating" (prueba 1 de espectadores).
    ~Client() {
        stop = true;
        if (th.joinable()) th.join();
    }
} C;

void set_status(int phase, const std::string& line, unsigned percent = 0) {
    std::lock_guard<std::mutex> lock(C.m);
    C.st.phase = phase;
    C.st.line = line;
    C.st.percent = percent;
}

void client_run(std::string host, std::string name) {
    // Por internet (etapa 2): "code:XXXXXX". El servidor da las direcciones del anfitrion y le avisa que
    // abra paso; se saluda a todas y la primera que contesta queda como la del anfitrion.
    std::vector<std::string> cands;
    unsigned short port = 0;
    const bool by_code = host.rfind("code:", 0) == 0;
    std::string shown = host;
    if (by_code) {
        set_status(1, "LOOKING FOR THE MATCH ON THE SERVER...");
        std::string host_name, why;
        if (!kofxi_net_watch_lookup(host.substr(5), name, port, cands, host_name, why)) {
            set_status(5, why);
            std::fprintf(stderr, "espectador: %s\n", why.c_str());
            return;
        }
        shown = host_name.empty() ? std::string("THE HOST") : host_name;
        host.clear();
    }
    GekkoNetAdapter* net = kofxi_udp_adapter(port);
    if (!net) {
        set_status(5, "COULD NOT OPEN A NETWORK PORT");
        return;
    }
    auto send_one = [&](const std::string& a, const W& w) {
        GekkoNetAddress to{const_cast<char*>(a.data()), static_cast<unsigned>(a.size())};
        net->send_data(&to, reinterpret_cast<const char*>(w.b.data()), static_cast<int>(w.b.size()));
    };
    auto send = [&](const W& w) {
        if (!host.empty()) send_one(host, w);
        else
            for (const auto& a : cands) send_one(a, w);
    };
    set_status(1, "CHECKING THE GAME FILES...");
    const std::string fp = kofxi_net_fingerprint();
    set_status(1, "CONNECTING TO " + shown + "...");
    std::fprintf(stderr, "espectador: conectando con %s\n", by_code ? (shown + " por internet").c_str() : host.c_str());
    double last_repeat = now_s();
    const std::uint32_t nonce = static_cast<std::uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count()) | 1u;

    std::uint32_t sid = 0, raw = 0, chunks = 0;
    int f0 = 0;
    std::vector<std::uint8_t> packed, got;
    std::uint32_t got_count = 0;
    bool started_live = false, have_frames_reply = false;
    std::vector<std::uint32_t> in_buf, hash_buf;  // por cuadro relativo
    std::vector<std::uint8_t> have;
    std::uint32_t contig = 0, fed = 0, live_frame = 0;
    const double t_start = now_s();
    double last_rx = 0, last_hello = 0, last_ack = 0, last_f = 0, deadline = t_start + (by_code ? 45.0 : 30.0), dl_start = 0;
    std::string p1, p2;
    bool waiting_start = false;
    bool desync_saved = false;

    auto finish = [&](int phase, const std::string& line) {
        send(W('X').u8(0));
        if (started_live) kofxi_replay_live_end();
        set_status(phase, line);
        std::fprintf(stderr, "espectador: %s\n", line.c_str());
    };

    while (!C.stop) {
        const double t = now_s();
        int n = 0;
        GekkoNetResult** res = net->receive_data(&n);
        for (int i = 0; i < n; ++i) {
            GekkoNetResult* x = res[i];
            const auto* d = static_cast<const unsigned char*>(x->data);
            const std::string from(static_cast<const char*>(x->addr.data), x->addr.size);
            // Los 'P' (el anfitrion abriendo paso) no sirven para elegir: el anfitrion contesta por la
            // direccion por la que le llego el saludo, y esa es la que vale.
            if (host.empty() && is_ours(d, x->data_len) && d[4] != 'P' &&
                std::find(cands.begin(), cands.end(), from) != cands.end()) {
                host = from;  // la primera direccion del anfitrion que contesto
                std::fprintf(stderr, "espectador: el anfitrion contesto desde %s\n", host.c_str());
            }
            if (is_ours(d, x->data_len) && from == host) {
                last_rx = t;
                R r{d + 5, d + x->data_len};
                const char type = static_cast<char>(d[4]);
                if (type == 'R') {
                    const unsigned why = r.u8();
                    if (why == 3) {
                        waiting_start = true;
                        deadline = t + 300.0;
                        if (sid == 0) set_status(1, "CONNECTED. WAITING FOR THE MATCH TO START...");
                    } else if (sid == 0) {
                        finish(5, why == 1   ? "THE MATCH IS FULL (8 WATCHING)"
                                  : why == 2 ? "THE HOST HAS A DIFFERENT GAME VERSION OR FILES"
                                             : "THE MATCH IS OVER");
                        net->free_data(x->addr.data);
                        net->free_data(x->data);
                        net->free_data(x);
                        for (int j = i + 1; j < n; ++j) {
                            net->free_data(res[j]->addr.data);
                            net->free_data(res[j]->data);
                            net->free_data(res[j]);
                        }
                        return;
                    }
                } else if (type == 'S' && sid == 0) {
                    sid = r.u32();
                    f0 = static_cast<int>(r.u32());
                    raw = r.u32();
                    const std::uint32_t psize = r.u32();
                    chunks = r.u32();
                    p1 = r.str();
                    p2 = r.str();
                    if (!r.ok || chunks == 0 || psize == 0 || psize > (64u << 20) || raw > (64u << 20) ||
                        chunks != (psize + kChunk - 1) / kChunk) {
                        sid = 0;
                    } else {
                        packed.assign(psize, 0);
                        got.assign(chunks, 0);
                        got_count = 0;
                        dl_start = t;
                        {
                            std::lock_guard<std::mutex> lock(C.m);
                            C.st.p1 = p1;
                            C.st.p2 = p2;
                        }
                        std::fprintf(stderr, "espectador: %s vs %s, estado del cuadro %d (%.1f MB comprimido)\n",
                                     p1.c_str(), p2.c_str(), f0, psize / 1048576.0);
                    }
                } else if (type == 'C' && sid != 0 && got_count < chunks) {
                    const std::uint32_t s = r.u32(), idx = r.u32();
                    if (r.ok && s == sid && idx < chunks && !got[idx]) {
                        const std::size_t at = static_cast<std::size_t>(idx) * kChunk;
                        const std::size_t len = std::min(kChunk, packed.size() - at);
                        if (static_cast<std::size_t>(r.end - r.p) == len) {
                            std::memcpy(packed.data() + at, r.p, len);
                            got[idx] = 1;
                            ++got_count;
                        }
                    }
                } else if (type == 'I' && sid != 0) {
                    const std::uint32_t s = r.u32();
                    const std::uint32_t live = r.u32();
                    const std::uint32_t start = r.u32();
                    const unsigned count = r.u16();
                    if (r.ok && s == sid) {
                        have_frames_reply = true;
                        live_frame = std::max(live_frame, live);
                        for (unsigned k = 0; k < count && r.need(8); ++k) {
                            const std::uint32_t rel = start + k;
                            const std::uint32_t inp = r.u32(), hsh = r.u32();
                            if (rel >= 60u * 60u * 60u * 6u) break;  // 6 horas: algo anda mal
                            if (have.size() <= rel) {
                                have.resize(rel + 1 + 1024, 0);
                                in_buf.resize(have.size(), 0xFFFFFFFFu);
                                hash_buf.resize(have.size(), 0);
                            }
                            if (!have[rel]) {
                                have[rel] = 1;
                                in_buf[rel] = inp;
                                hash_buf[rel] = hsh;
                            }
                        }
                        while (contig < have.size() && have[contig]) ++contig;
                    }
                } else if (type == 'N' && sid != 0) {
                    // 0.9.26: set nuevo o vuelta a la seleccion: se deja lo que se veia y se vuelve a entrar.
                    const unsigned why_n = r.u8();
                    if (started_live) kofxi_replay_live_end();
                    started_live = have_frames_reply = waiting_start = desync_saved = false;
                    sid = raw = chunks = got_count = 0;
                    packed.clear();
                    got.clear();
                    have.clear();
                    in_buf.clear();
                    hash_buf.clear();
                    contig = fed = live_frame = 0;
                    last_hello = 0;
                    deadline = t + 60.0;
                    set_status(2, why_n == 1 ? "BACK TO CHARACTER SELECT: LOADING..." : "NEXT SET: LOADING THE MATCH...", 0);
                    std::fprintf(stderr, "espectador: %s; vuelve a entrar\n", why_n == 1 ? "vuelta a la seleccion" : "set nuevo");
                } else if (type == 'X') {
                    finish(4, "THE MATCH IS OVER");
                    net->free_data(x->addr.data);
                    net->free_data(x->data);
                    net->free_data(x);
                    for (int j = i + 1; j < n; ++j) {
                        net->free_data(res[j]->addr.data);
                        net->free_data(res[j]->data);
                        net->free_data(res[j]);
                    }
                    return;
                }
            }
            net->free_data(x->addr.data);
            net->free_data(x->data);
            net->free_data(x);
        }

        // Saludo hasta que llegue el estado.
        if (sid == 0) {
            if (t - last_hello > 0.5) {
                send(W('H').u8(kProto).str(fp).str(name).u32(nonce));
                last_hello = t;
            }
            // Por codigo: si el anfitrion no abrio paso, se le vuelve a avisar por el servidor.
            if (by_code && host.empty() && t - last_repeat > 12.0) {
                last_repeat = t;
                kofxi_net_watch_repeat();
            }
            if (t > deadline) {
                finish(5, waiting_start ? "THE MATCH DID NOT START"
                          : by_code     ? "NO ANSWER FROM THE HOST (ITS ROUTER OR FIREWALL MAY BLOCK IT)"
                                        : "NO ANSWER FROM " + host + " (IS THE MATCH RUNNING?)");
                return;
            }
        } else if (got_count < chunks || !have_frames_reply) {
            // Descarga: el anfitrion sabe que pedazos faltan por este mapa.
            if (t - last_ack > 0.1) {
                std::uint32_t first = 0;
                while (first < chunks && got[first]) ++first;
                W w('A');
                w.u32(sid).u32(got_count).u32(first).u16(kAckBits);
                unsigned char bits[kAckBits / 8] = {};
                for (unsigned b = 0; b < kAckBits; ++b)
                    if (first + b < chunks && got[first + b]) bits[b >> 3] |= static_cast<unsigned char>(1u << (b & 7));
                w.bytes(bits, sizeof bits);
                send(w);
                last_ack = t;
            }
            if (got_count < chunks)
                set_status(2, "DOWNLOADING THE MATCH... " + std::to_string(got_count * 100u / std::max(1u, chunks)) + "%",
                           got_count * 100u / std::max(1u, chunks));
        }

        // Estado completo: a la repeticion en vivo.
        if (sid != 0 && got_count == chunks && !started_live) {
            KofxiReplayFile f;
            f.kind = 1;
            f.f0 = f0;
            f.state.resize(raw);
            if (kofxi_inflate(packed.data(), packed.size(), f.state.data(), raw) != raw) {
                finish(5, "THE MATCH DATA ARRIVED DAMAGED");
                return;
            }
            f.meta = {{"kind", "net"}, {"p1", p1}, {"p2", p2}};
            std::fprintf(stderr, "espectador: estado completo en %.1f s\n", t - dl_start);
            if (!kofxi_replay_live_begin(std::move(f))) {
                finish(5, "COULD NOT START WATCHING (A REPLAY IS PLAYING)");
                return;
            }
            started_live = true;
            set_status(3, "WATCHING: " + p1 + " VS " + p2);
        }

        // Cuadros nuevos seguidos: a la repeticion; y cuantos tengo, al anfitrion.
        if (started_live && contig > fed) {
            std::vector<std::uint32_t> a(in_buf.begin() + fed, in_buf.begin() + contig);
            std::vector<std::uint32_t> b(hash_buf.begin() + fed, hash_buf.begin() + contig);
            kofxi_replay_live_feed(a, b);
            fed = contig;
        }
        if (sid != 0 && got_count == chunks && t - last_f > 0.1) {
            send(W('F').u32(sid).u32(contig));
            last_f = t;
        }
        // Diagnostico (prueba de espectadores): si la partida se separa de la del anfitrion, se guarda lo
        // recibido como repeticion en red en replays/ (Verificar_Repeticiones.cmd dice si se repite sin red).
        if (started_live && !desync_saved && kofxi_replay_live_desync()) {
            desync_saved = true;
            KofxiReplayFile f;
            f.kind = 1;
            f.f0 = f0;
            f.state.resize(raw);
            if (kofxi_inflate(packed.data(), packed.size(), f.state.data(), raw) == raw) {
                f.meta = {{"kind", "net"}, {"p1", p1}, {"p2", p2}, {"spectator", "desync"}};
                f.inputs.assign(in_buf.begin(), in_buf.begin() + contig);
                f.hashes.assign(hash_buf.begin(), hash_buf.begin() + contig);
                char name[64];
                const std::time_t now = std::time(nullptr);
                std::strftime(name, sizeof name, "replays/%Y-%m-%d_%H-%M-%S_net.kxr", std::localtime(&now));
                std::string why;
                if (kofxi_replay_write_file(name, f, why))
                    std::fprintf(stderr, "espectador: se separo; lo recibido quedo en %s (%u cuadros desde el %d)\n", name,
                                 contig, f0);
                else
                    std::fprintf(stderr, "espectador: se separo y no se pudo guardar lo recibido: %s\n", why.c_str());
            }
        }
        if (started_live) {
            const int ls = kofxi_replay_live_state();
            if (ls == 3) {  // el jugador salio con Esc, o termino
                send(W('X').u8(0));
                set_status(4, "STOPPED WATCHING");
                std::fprintf(stderr, "espectador: dejo de mirar\n");
                return;
            }
            const std::uint32_t buffered = kofxi_replay_live_buffered();
            const std::uint32_t played = fed > buffered ? fed - buffered : 0;
            const std::int64_t behind = static_cast<std::int64_t>(live_frame) - f0 + 1 - played;
            std::lock_guard<std::mutex> lock(C.m);
            C.st.behind_frames = behind > 0 ? static_cast<unsigned>(behind) : 0u;
        }
        if (last_rx > 0 && t - last_rx > kSilenceDrop) {
            finish(4, "THE HOST STOPPED ANSWERING");
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(sid != 0 && got_count < chunks ? 1 : 4));
    }
    finish(4, "STOPPED WATCHING");
}

}  // namespace

// ---- anfitrion ----
void kofxi_spect_host_init(GekkoNetAdapter* adapter, const std::string& fingerprint, const std::string& name_p1,
                           const std::string& name_p2, KofxiSpectHostSource source) {
    H.on = adapter != nullptr;
    H.net = adapter;
    H.fp = fingerprint;
    H.p1 = name_p1;
    H.p2 = name_p2;
    H.src = std::move(source);
}

bool kofxi_spect_host_packet(const void* addr, unsigned addr_len, const unsigned char* data, unsigned len) {
    if (!is_ours(data, len)) return false;
    if (!H.on) return true;
    const std::string a(static_cast<const char*>(addr), addr_len);
    R r{data + 5, data + len};
    host_handle(a, r, static_cast<char>(data[4]));
    return true;
}

// 0.9.26: NEW SET en la misma sesion. Lo que tienen los espectadores ya no sigue (el juego cargo la foto de la
// seleccion de personajes): se les avisa con N, vuelven a entrar solos y bajan un estado nuevo, tomado despues.
// why: 0 set nuevo, 1 el anfitrion volvio a la seleccion de personajes.
void kofxi_spect_host_newset(unsigned why) {
    if (!H.on) return;
    for (const auto& sp : H.specs)
        for (int i = 0; i < 3; ++i) send_to(sp.addr, W('N').u8(why));
    if (!H.specs.empty())
        std::fprintf(stderr, "espectadores: %s; %zu vuelven a entrar con un estado nuevo\n",
                     why == 1 ? "vuelta a la seleccion" : "set nuevo", H.specs.size());
    H.specs.clear();
    H.snap.reset();
    publish_count();
}

void kofxi_spect_host_frame(dream::System& sys, int frame, bool session_started) {
    if (!H.on) return;
    H.started = session_started;
    const double t = now_s();
    for (std::size_t i = 0; i < H.specs.size();) {
        if (t - H.specs[i].last_rx > kSilenceDrop) drop(i, "dejo de responder");
        else ++i;
    }
    {
        Host::Punch p;
        while (kofxi_net_watch_beacon_take(p.addrs, p.name)) {
            p.until = t + 15.0;
            H.punches.push_back(p);
        }
        if (!H.punches.empty() && t - H.punch_at > 0.2) {
            H.punch_at = t;
            for (std::size_t i = 0; i < H.punches.size();) {
                auto& q = H.punches[i];
                bool arrived = false;
                for (const auto& a : q.addrs) arrived |= find_spec(a) != nullptr;
                for (const auto& s : H.specs) arrived |= s.name == q.name;  // por otra direccion (misma red)
                if (arrived || t > q.until) {
                    if (!arrived)
                        std::fprintf(stderr, "espectadores: %s no llego por internet (su router o el de este PC no dejo pasar)\n",
                                     q.name.c_str());
                    H.punches.erase(H.punches.begin() + static_cast<std::ptrdiff_t>(i));
                    continue;
                }
                for (const auto& a : q.addrs) send_to(a, W('P').u8(0));
                ++i;
            }
        }
    }
    if (!session_started || H.specs.empty()) return;
    const int confirmed = H.src.confirmed ? H.src.confirmed() : -1;

    // Estado: validar el que hay, o tomar uno nuevo si alguien espera.
    if (H.snap && H.snap->ready && !H.snap->valid) {
        if (H.snap->failed) {
            std::fprintf(stderr, "espectadores: no se pudo comprimir el estado\n");
            H.snap.reset();
        } else if (confirmed >= H.snap->f0 - 1) {
            const std::uint32_t now_trace = H.snap->f0 > 0 && H.src.trace_now ? H.src.trace_now(H.snap->f0 - 1) : 0u;
            if (now_trace == H.snap->expect) {
                H.snap->valid = true;
                std::fprintf(stderr, "espectadores: estado del cuadro %d listo (%.1f MB, %u pedazos)\n", H.snap->f0,
                             H.snap->packed.size() / 1048576.0, H.snap->chunks);
            } else {
                ++H.discarded;
                std::fprintf(stderr, "espectadores: el estado del cuadro %d quedo corregido por un rollback; se toma otro\n",
                             H.snap->f0);
                H.snap.reset();
            }
        }
    }
    bool waiting = false;
    for (const auto& s : H.specs) waiting |= s.st == 0;
    const bool stale = H.snap && H.snap->valid && t - H.snap->taken > kSnapshotReuse;
    if (waiting && (!H.snap || stale)) take_snapshot(sys, frame);
    if (H.snap && H.snap->valid)
        for (auto& s : H.specs)
            if (s.st == 0) {
                s.snap = H.snap;
                s.st = 1;
                s.got.assign(s.snap->chunks, 0);
                s.sent_at_chunk.assign(s.snap->chunks, -1e9f);
                s.got_count = 0;
                s.cursor = 0;
                send_header(s);
            }

    // Descargas: hasta kChunksPerFrame pedazos por cuadro entre todos, por turnos.
    std::vector<Spec*> dl;
    for (auto& s : H.specs)
        if (s.st == 1) {
            if (t - s.last_header > 0.5) send_header(s);
            if (s.got_count < s.snap->chunks) dl.push_back(&s);
        }
    // Un pedazo ya mandado no se repite hasta 0,3 s despues (si no, se reenvian los que aun viajan).
    const auto tf = static_cast<float>(t - H.t_base);
    bool all_lan = !dl.empty();
    for (const Spec* s : dl) all_lan &= is_lan(s->addr);
    unsigned budget = kChunksPerFrameLan;
    if (!all_lan && !dl.empty()) {
        double ping = 0, silent = 0;
        if (H.src.link) H.src.link(ping, silent);
        if (t - H.rate_at > 0.5) {
            H.rate_at = t;
            if (ping > 0) H.base_ping = H.base_ping > 0 ? std::min(H.base_ping + 0.5, ping) : ping;  // sube despacio
            const bool congested = silent > 0.3 || (H.base_ping > 0 && ping > H.base_ping + 30.0);
            if (congested) {
                if (H.rate > 0.5) ++H.slowdowns;
                H.rate = std::max(0.5, H.rate * 0.5);
            } else if (H.base_ping <= 0 || ping < H.base_ping + 15.0) {
                H.rate = std::min(static_cast<double>(kChunksPerFrame), H.rate + 0.25);
            }
        }
        if (silent > 0.5) {
            budget = 0;  // el rival no llega: nada para los espectadores hasta que vuelva
            H.credit = 0;
        } else {
            H.credit = std::min(H.credit + H.rate, 2.0 * kChunksPerFrame);
            budget = static_cast<unsigned>(H.credit);
            H.credit -= budget;
        }
    }
    for (unsigned b = 0; b < budget && !dl.empty(); ++b) {
        Spec& s = *dl[(H.rr++) % dl.size()];
        const std::uint32_t chunks = s.snap->chunks;
        for (std::uint32_t k = 0; k < chunks; ++k) {  // siguiente pedazo que falta (vuelve a empezar al final)
            const std::uint32_t i = (s.cursor + k) % chunks;
            if (!s.got[i] && tf - s.sent_at_chunk[i] > 0.3f) {
                send_chunk(s, i);
                s.sent_at_chunk[i] = tf;
                s.cursor = (i + 1) % chunks;
                break;
            }
        }
    }
    // Cuadros confirmados a los que ya miran.
    for (auto& s : H.specs)
        if (s.st == 2) send_frames(s, confirmed, 2);
}

unsigned kofxi_spect_host_count() {
    std::lock_guard<std::mutex> lock(H.status_m);
    return H.shown_count;
}

std::string kofxi_spect_host_last_join(double& seconds_ago) {
    std::lock_guard<std::mutex> lock(H.status_m);
    seconds_ago = H.last_join > 0 ? now_s() - H.last_join : 1e9;
    return H.last_name;
}

void kofxi_spect_host_shutdown() {
    if (!H.on) return;
    for (const auto& s : H.specs)
        for (int i = 0; i < 3; ++i) send_to(s.addr, W('X').u8(0));
    H.specs.clear();
    publish_count();
}

void kofxi_spect_host_report() {
    if (!H.on || (H.joins == 0 && H.snapshots == 0)) return;
    std::fprintf(stderr, "espectadores: %llu entraron, %llu estados tomados (%llu descartados por rollback)\n",
                 static_cast<unsigned long long>(H.joins), static_cast<unsigned long long>(H.snapshots),
                 static_cast<unsigned long long>(H.discarded));
}

// ---- espectador ----
bool kofxi_spect_watch_start(const std::string& host, const std::string& name, std::string& error) {
    if (C.th.joinable()) {
        if (kofxi_spect_watching()) {
            error = "ALREADY WATCHING";
            return false;
        }
        C.th.join();
    }
    std::string addr = host;
    while (!addr.empty() && addr.back() == ' ') addr.pop_back();
    if (addr.empty()) {
        error = "TYPE THE HOST IP";
        return false;
    }
    if (addr.find(':') == std::string::npos) addr += ":7000";
    C.stop = false;
    {
        std::lock_guard<std::mutex> lock(C.m);
        C.st = KofxiSpectStatus{};
        C.st.phase = 1;
        C.st.line = "CONNECTING...";
    }
    C.th = std::thread(client_run, addr, clean_name(name));
    return true;
}

void kofxi_spect_watch_stop() {
    C.stop = true;
    if (C.th.joinable()) C.th.join();
}

KofxiSpectStatus kofxi_spect_watch_status() {
    std::lock_guard<std::mutex> lock(C.m);
    return C.st;
}

bool kofxi_spect_watching() {
    std::lock_guard<std::mutex> lock(C.m);
    return C.st.phase >= 1 && C.st.phase <= 3;
}
