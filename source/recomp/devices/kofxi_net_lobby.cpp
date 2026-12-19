// Conexion previa al juego en red (fase 9.2), antes de arrancar la maquina.
//
// KOFXI_NET con "host" o "join=IP:PUERTO" pasa por aqui. Los dos lados se saludan por UDP en el
// puerto de la partida, comparan el ejecutable y los datos del juego, y el anfitrion envia sus
// partidas guardadas (ajustes de la placa: dificultad, tiempo...). Ambos juegan con esa copia, que
// no se escribe. Al terminar, se cierra el puerto (GekkoNet lo abre de nuevo) y KOFXI_NET queda en
// la forma que entiende kofxi_net.cpp: port=..,peer=..,player=..,delay=..,window=..,prefix[,test].
//
//   anfitrion: host,port=7000,delay=2,window=6[,test]
//   invitado : join=192.168.1.20:7000,port=7000,delay=2
#include "kofxi_compat_id.h"
#include "kofxi_net_lobby.h"
#include "kofxi_net_saves.h"
#include "kofxi_http.h"
#include "kofxi_portmap.h"
#include "kofxi_crypt.h"

#include <algorithm>
#include <atomic>
#include <functional>
#include <mutex>
#include <cstdarg>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using sock_t = SOCKET;
static void close_sock(sock_t s) { closesocket(s); }
static constexpr sock_t kBad = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
using sock_t = int;
static void close_sock(sock_t s) { close(s); }
static constexpr sock_t kBad = -1;
#endif

namespace fs = std::filesystem;

namespace {

constexpr std::uint32_t kMagic = 0x314E584Bu;  // "KXN1"
constexpr std::uint16_t kProto = 9;  // 3: red local, ping y retraso automatico; 4: estado de arranque;
                                     // 5: nombre de cada jugador en el saludo (fase 9.4);
                                     // 6: internet con codigo, perforacion de NAT e IPv6 (fase 10.2);
                                     // 7: personajes desbloqueados por tiempo en los dos lados (9.9)
                                     // 8: claves X25519 en HELLO/WELCOME y partida cifrada (0.9.17)
                                     // 9: el set (FT3/5/10) viaja en WELCOME (0.9.20)
// Paquetes chicos (cabe en cualquier red, aun con MTU reducida) y enviados de a pocos: la ronda 9.2
// mandaba 256 paquetes de 1 KB de golpe y en la red de la casa no llego ninguno.
constexpr unsigned kChunk = 480;
constexpr unsigned kBurst = 8;  // paquetes por vuelta (cada ~2 ms)
const char* const kFiles[] = {"aw_bios_flash.bin", "console.bin"};
constexpr unsigned kNumFiles = 2;

enum Type : std::uint8_t { kHello = 1, kWelcome, kReject, kData, kNeed, kDone, kGo, kGoAck,
                           kProbe, kAnnounce, kPing, kPong, kPunch };
enum Reject : std::uint8_t { kBadProto = 1, kBadExe, kBadData, kBadKey };

using Clock = std::chrono::steady_clock;
double secs_since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

std::mutex g_status_mutex;
std::function<void(const std::string&)> g_status;
std::atomic<bool> g_cancel{false};

// 9.9b: el log sigue en castellano, con todos los detalles; el menu (en ingles, como el resto) recibe
// `ui`, una linea corta. ui vacio: solo log, la linea del menu no cambia.
void say(const std::string& ui, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
void say(const std::string& ui, const char* fmt, ...) {
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    std::fprintf(stderr, "kofxi sala: %s\n", line);
    std::fflush(stderr);
    if (ui.empty()) return;
    std::lock_guard<std::mutex> lock(g_status_mutex);
    if (g_status) g_status(ui);
}
// El error para el menu, en ingles (el de castellano va al log).
std::mutex g_error_mutex;
std::string g_error_en;
void error_ui(const std::string& en) {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    g_error_en = en;
}
std::string fmt_ui(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
std::string fmt_ui(const char* fmt, ...) {
    char line[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    return line;
}

// ---- huellas de archivos (64 bits, rapida) ----
std::uint64_t hash_bytes(std::uint64_t h, const unsigned char* p, std::size_t n) {
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        std::uint64_t v;
        std::memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x100000001B3ull;
        h ^= h >> 29;
    }
    for (; i < n; ++i) h = (h ^ p[i]) * 0x100000001B3ull;
    return h;
}

bool hash_file(const fs::path& path, std::uint64_t& h) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::vector<unsigned char> buf(1 << 20);
    while (f) {
        f.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        const auto got = static_cast<std::size_t>(f.gcount());
        if (!got) break;
        h = hash_bytes(h, buf.data(), got);
    }
    return true;
}

constexpr std::uint32_t kStateMagic = 0x5453584Bu;  // "KXST"

// Clave del estado de arranque: ejecutable, datos y partidas guardadas de la sesion.
std::uint64_t state_key(std::uint64_t exe_h, std::uint64_t data_h, const std::vector<unsigned char>& raw,
                        const std::uint32_t* sizes, unsigned nsizes) {
    std::uint64_t h = 0xCBF29CE484222325ull;
    const std::uint64_t head[3] = {kKofxiStateFormat, exe_h, data_h};
    h = hash_bytes(h, reinterpret_cast<const unsigned char*>(head), sizeof head);
    // Solo aw_bios_flash.bin (el primero, ajustes de la placa), sin console.bin: el juego anota en
    // console.bin su contabilidad (monedas, creditos, partidas) y cambia cada vez que se juega, asi
    // que el estado guardado no servia nunca dos veces (etapa 3g: clave distinta en cada sesion,
    // seccion "flash dc" distinta y "flash aw" igual). Los dos PCs cargan el mismo estado (con la
    // console.bin que tenia), asi que siguen iguales entre si.
    (void)nsizes;
    const std::size_t keep = std::min<std::size_t>(sizes[0], raw.size());
    h = hash_bytes(h, reinterpret_cast<const unsigned char*>(sizes), sizeof(std::uint32_t));
    h = hash_bytes(h, raw.data(), keep);
    return h ? h : 1;
}

// Identidad del juego que se presenta al otro lado: la version de compatibilidad grabada al compilar
// (igual en Windows, macOS y Linux si las fuentes son las mismas). La sincronia la sigue vigilando la
// comparacion de memoria cada 120 cuadros.
// Variables de entorno que cambian como corre el juego (funciones en C, salto de esperas, sonido,
// semillas de prueba). Si un PC las tiene distintas, la partida se separaria aunque la version sea la
// misma: entran en la huella, y el registro dice cuales hay (9.11).
constexpr const char* kSimEnv[] = {"KOFXI_C_FUNCS", "KOFXI_IDLE_SKIP", "KOFXI_DSP_OFF", "KOFXI_DSP_KEEP",
                                   "KOFXI_MIX_QUIET", "KOFXI_RAM_POKE", "KOFXI_RESOURCE_SEED", "KOFXI_MODE_SEED",
                                   "KOFXI_MODE_SEED_EARLY", "KOFXI_DIRECT_ENTRY"};

std::string sim_env_text() {
    std::string out;
    for (const char* name : kSimEnv) {
        const char* v = std::getenv(name);
        if (!v || !*v) continue;
        // KOFXI_C_FUNCS=none es lo normal (el arranque portable lo pone): no cuenta como cambio.
        if (std::strcmp(name, "KOFXI_C_FUNCS") == 0 && std::strcmp(v, "none") == 0) continue;
        out += (out.empty() ? "" : " ") + std::string(name) + "=" + v;
    }
    return out;
}

std::uint64_t build_hash() {
    const char* id = KOFXI_COMPAT_ID;
    std::uint64_t h = hash_bytes(0xCBF29CE484222325ull, reinterpret_cast<const unsigned char*>(id), std::strlen(id));
    const std::string env = sim_env_text();
    if (!env.empty()) h = hash_bytes(h, reinterpret_cast<const unsigned char*>(env.data()), env.size());
    return h;
}

std::uint64_t data_hash() {
    std::uint64_t h = 0xCBF29CE484222325ull;
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator("data", ec))
        if (e.is_regular_file() && e.path().extension() == ".dec") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    files.push_back("config/extracted/kofxi_payload.bin");
    for (const auto& p : files) {
        const std::string name = p.filename().string();
        h = hash_bytes(h, reinterpret_cast<const unsigned char*>(name.data()), name.size());
        if (!hash_file(p, h)) h = hash_bytes(h, reinterpret_cast<const unsigned char*>("-"), 1);
    }
    return h;
}

// ---- compresion simple (PackBits): las partidas guardadas son casi todo 0xFF ----
std::vector<unsigned char> pack(const std::vector<unsigned char>& in) {
    std::vector<unsigned char> out;
    std::size_t i = 0;
    while (i < in.size()) {
        std::size_t run = 1;
        while (i + run < in.size() && run < 130 && in[i + run] == in[i]) ++run;
        if (run >= 3) {
            out.push_back(static_cast<unsigned char>(128 + run - 3));
            out.push_back(in[i]);
            i += run;
            continue;
        }
        std::size_t lit = 0;
        const std::size_t start = i;
        while (i < in.size() && lit < 128) {
            if (i + 2 < in.size() && in[i] == in[i + 1] && in[i] == in[i + 2]) break;
            ++i;
            ++lit;
        }
        out.push_back(static_cast<unsigned char>(lit - 1));
        out.insert(out.end(), in.begin() + static_cast<std::ptrdiff_t>(start), in.begin() + static_cast<std::ptrdiff_t>(i));
    }
    return out;
}

bool unpack(const std::vector<unsigned char>& in, std::vector<unsigned char>& out, std::size_t expect) {
    out.clear();
    out.reserve(expect);
    std::size_t i = 0;
    while (i < in.size()) {
        const unsigned c = in[i++];
        if (c >= 128) {
            if (i >= in.size()) return false;
            out.insert(out.end(), c - 128 + 3, in[i++]);
        } else {
            const std::size_t n = c + 1;
            if (i + n > in.size()) return false;
            out.insert(out.end(), in.begin() + static_cast<std::ptrdiff_t>(i), in.begin() + static_cast<std::ptrdiff_t>(i + n));
            i += n;
        }
    }
    return out.size() == expect;
}

// ---- mensajes ----
struct Writer {
    std::vector<unsigned char> b;
    template <class T> Writer& put(T v) {
        const auto* p = reinterpret_cast<const unsigned char*>(&v);
        b.insert(b.end(), p, p + sizeof v);
        return *this;
    }
    Writer& bytes(const unsigned char* p, std::size_t n) {
        b.insert(b.end(), p, p + n);
        return *this;
    }
};
struct Reader {
    const unsigned char* p;
    std::size_t n, at = 0;
    bool ok = true;
    template <class T> T get() {
        T v{};
        if (at + sizeof v > n) { ok = false; return v; }
        std::memcpy(&v, p + at, sizeof v);
        at += sizeof v;
        return v;
    }
};

Writer msg(Type t) {
    Writer w;
    w.put(kMagic).put(static_cast<std::uint8_t>(t));
    return w;
}

// Direccion IPv4 o IPv6 (fase 10.2). Por internet el rival puede llegar por cualquiera de las dos.
struct Addr {
    sockaddr_storage ss{};
    socklen_t len = 0;
    int family() const { return ss.ss_family; }
    bool valid() const { return len != 0; }
    static Addr v4(const sockaddr_in& a) {
        Addr r;
        std::memcpy(&r.ss, &a, sizeof a);
        r.len = sizeof a;
        return r;
    }
    bool same(const Addr& o) const {
        if (family() != o.family()) return false;
        if (family() == AF_INET6) {
            const auto* a = reinterpret_cast<const sockaddr_in6*>(&ss);
            const auto* b = reinterpret_cast<const sockaddr_in6*>(&o.ss);
            return a->sin6_port == b->sin6_port && std::memcmp(&a->sin6_addr, &b->sin6_addr, 16) == 0;
        }
        const auto* a = reinterpret_cast<const sockaddr_in*>(&ss);
        const auto* b = reinterpret_cast<const sockaddr_in*>(&o.ss);
        return a->sin_port == b->sin_port && a->sin_addr.s_addr == b->sin_addr.s_addr;
    }
};

std::string addr_text(const sockaddr_in& a) {
    char ip[64] = {};
    inet_ntop(AF_INET, &a.sin_addr, ip, sizeof ip);
    return std::string(ip) + ":" + std::to_string(ntohs(a.sin_port));
}

// "IP:PUERTO" o "[IPv6]:PUERTO": la misma forma que usa kofxi_udp.cpp (GekkoNet compara el texto).
std::string addr_text(const Addr& a) {
    if (a.family() == AF_INET6) {
        char ip[64] = {};
        const auto* x = reinterpret_cast<const sockaddr_in6*>(&a.ss);
        inet_ntop(AF_INET6, &x->sin6_addr, ip, sizeof ip);
        return "[" + std::string(ip) + "]:" + std::to_string(ntohs(x->sin6_port));
    }
    return addr_text(*reinterpret_cast<const sockaddr_in*>(&a.ss));
}

// Solo numeros: "1.2.3.4:7000" o "[2800:abcd::1]:7000" (las direcciones del servidor de partidas).
bool parse_endpoint(const std::string& t, Addr& out) {
    out = Addr{};
    if (!t.empty() && t[0] == '[') {
        const auto br = t.find(']');
        if (br == std::string::npos || br + 2 > t.size() || t[br + 1] != ':') return false;
        auto* a = reinterpret_cast<sockaddr_in6*>(&out.ss);
        a->sin6_family = AF_INET6;
        if (inet_pton(AF_INET6, t.substr(1, br - 1).c_str(), &a->sin6_addr) != 1) return false;
        a->sin6_port = htons(static_cast<unsigned short>(std::atoi(t.c_str() + br + 2)));
        out.len = sizeof(sockaddr_in6);
        return a->sin6_port != 0;
    }
    const auto colon = t.rfind(':');
    if (colon == std::string::npos) return false;
    auto* a = reinterpret_cast<sockaddr_in*>(&out.ss);
    a->sin_family = AF_INET;
    if (inet_pton(AF_INET, t.substr(0, colon).c_str(), &a->sin_addr) != 1) return false;
    a->sin_port = htons(static_cast<unsigned short>(std::atoi(t.c_str() + colon + 1)));
    out.len = sizeof(sockaddr_in);
    return a->sin_port != 0;
}

// Dos sockets en el mismo puerto: IPv4 (el de siempre, tambien para STUN y la red local) y solo
// IPv6 (fase 10.2; queda cerrado si el PC no tiene IPv6).
struct Socket {
    sock_t s = kBad;
    sock_t s6 = kBad;
    Addr peer;
    bool have_peer = false;
    ~Socket() { close(); }
    void close() {
        if (s != kBad) close_sock(s);
        if (s6 != kBad) close_sock(s6);
        s = s6 = kBad;
    }
    static sock_t open_one(int family, unsigned short port) {
        sock_t x = socket(family, SOCK_DGRAM, IPPROTO_UDP);
        if (x == kBad) return kBad;
#ifdef _WIN32
        SetHandleInformation(reinterpret_cast<HANDLE>(x), HANDLE_FLAG_INHERIT, 0);  // no pasa al relanzar
#endif
        int yes = 1;
        setsockopt(x, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);
        int big = 1 << 20;  // cola de llegada grande: los paquetes que lleguen juntos no se pierden
        setsockopt(x, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&big), sizeof big);
        int rc;
        if (family == AF_INET6) {
            setsockopt(x, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&yes), sizeof yes);
            sockaddr_in6 a{};
            a.sin6_family = AF_INET6;
            a.sin6_addr = in6addr_any;
            a.sin6_port = htons(port);
            rc = bind(x, reinterpret_cast<sockaddr*>(&a), sizeof a);
        } else {
            sockaddr_in a{};
            a.sin_family = AF_INET;
            a.sin_addr.s_addr = htonl(INADDR_ANY);
            a.sin_port = htons(port);
            rc = bind(x, reinterpret_cast<sockaddr*>(&a), sizeof a);
        }
        if (rc != 0) {
            close_sock(x);
            return kBad;
        }
        return x;
    }
    bool open(unsigned short port, bool ipv6 = true) {
#ifdef _WIN32
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
        s = open_one(AF_INET, port);
        if (s == kBad) return false;
        if (ipv6 && port != 0) s6 = open_one(AF_INET6, port);
        return true;
    }
    void send(const Writer& w) {
        if (!have_peer) return;
        // Solo pruebas: KOFXI_LOBBY_LOSS=% descarta paquetes al enviar.
        static const int loss = [] {
            const char* v = std::getenv("KOFXI_LOBBY_LOSS");
            return v ? std::atoi(v) : 0;
        }();
        if (loss > 0 && std::rand() % 100 < loss) return;
        send_to(w, peer);
    }
    void send_to(const Writer& w, const Addr& to) {
        const sock_t x = to.family() == AF_INET6 ? s6 : s;
        if (x == kBad || !to.valid()) return;
        sendto(x, reinterpret_cast<const char*>(w.b.data()), static_cast<int>(w.b.size()), 0,
               reinterpret_cast<const sockaddr*>(&to.ss), to.len);
    }
    void send_to(const Writer& w, const sockaddr_in& to) { send_to(w, Addr::v4(to)); }
    // Espera hasta ms milisegundos un paquete del protocolo; devuelve su tamano (0 si no hubo).
    int recv(unsigned char* buf, int cap, int ms, Addr* from) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(s, &fds);
        sock_t top = s;
        if (s6 != kBad) {
            FD_SET(s6, &fds);
            top = std::max(top, s6);
        }
        timeval tv{ms / 1000, (ms % 1000) * 1000};
        if (select(static_cast<int>(top + 1), &fds, nullptr, nullptr, &tv) <= 0) return 0;
        const sock_t x = FD_ISSET(s, &fds) ? s : s6;
        Addr f;
        socklen_t fl = sizeof f.ss;
        const int n = static_cast<int>(
            recvfrom(x, reinterpret_cast<char*>(buf), cap, 0, reinterpret_cast<sockaddr*>(&f.ss), &fl));
        if (n < 5) return 0;
        f.len = fl;
        std::uint32_t m;
        std::memcpy(&m, buf, 4);
        if (m != kMagic) return 0;
        if (from) *from = f;
        return n;
    }
};

bool resolve(const std::string& hostport, sockaddr_in& out) {
    const auto colon = hostport.rfind(':');
    const std::string host = colon == std::string::npos ? hostport : hostport.substr(0, colon);
    const std::string port = colon == std::string::npos ? "7000" : hostport.substr(colon + 1);
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &res) != 0 || !res) return false;
    std::memcpy(&out, res->ai_addr, sizeof out);
    freeaddrinfo(res);
    return true;
}


// Internet (fase 10.1): direccion publica por STUN (RFC 5389), desde el mismo socket UDP que despues
// usan la sala y la partida, para conocer el puerto que el router le asigna hacia afuera. Se pregunta
// a dos servidores: si los dos ven el mismo puerto, el router reutiliza la asignacion para cualquier
// destino ("cono") y la conexion directa entre dos casas es posible con perforacion de NAT; si ven
// puertos distintos (NAT simetrico, tipico de redes moviles con CGNAT) hara falta un rele.
struct StunResult {
    bool tried = false, ok = false, same_port = false, both = false, no_nat = false;
    sockaddr_in mapped{};
    std::string summary;  // para el registro (castellano)
    std::string summary_en = "NOT CHECKED";  // para el menu
};
StunResult g_stun;

bool stun_parse(const unsigned char* b, int n, const unsigned char tid[12], sockaddr_in& out) {
    if (n < 20 || b[0] != 0x01 || b[1] != 0x01) return false;  // Binding Success Response
    if (b[4] != 0x21 || b[5] != 0x12 || b[6] != 0xA4 || b[7] != 0x42) return false;
    if (std::memcmp(b + 8, tid, 12) != 0) return false;
    const int len = (b[2] << 8) | b[3];
    int off = 20;
    bool have = false;
    while (off + 4 <= 20 + len && off + 4 <= n) {
        const int type = (b[off] << 8) | b[off + 1];
        const int alen = (b[off + 2] << 8) | b[off + 3];
        const unsigned char* v = b + off + 4;
        if (off + 4 + alen > n) break;
        if ((type == 0x0020 || type == 0x0001) && alen >= 8 && v[1] == 0x01) {
            std::uint16_t port = static_cast<std::uint16_t>((v[2] << 8) | v[3]);
            std::uint32_t ip = (std::uint32_t(v[4]) << 24) | (std::uint32_t(v[5]) << 16) | (std::uint32_t(v[6]) << 8) | v[7];
            if (type == 0x0020) {  // XOR-MAPPED-ADDRESS (preferido)
                port ^= 0x2112;
                ip ^= 0x2112A442u;
            }
            out = sockaddr_in{};
            out.sin_family = AF_INET;
            out.sin_port = htons(port);
            out.sin_addr.s_addr = htonl(ip);
            have = true;
            if (type == 0x0020) break;
        }
        off += 4 + ((alen + 3) & ~3);
    }
    return have;
}

// ¿Es una de las direcciones de este PC? (STUN ve la misma: no hay router con NAT de por medio)
bool is_local_ip(std::uint32_t ip_host_order) {
    char host[256] = {};
    if (gethostname(host, sizeof host) != 0) return false;
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    if (getaddrinfo(host, nullptr, &hints, &res) != 0) return false;
    bool found = false;
    for (auto* a = res; a && !found; a = a->ai_next)
        found = ntohl(reinterpret_cast<sockaddr_in*>(a->ai_addr)->sin_addr.s_addr) == ip_host_order;
    freeaddrinfo(res);
    return found;
}

void stun_probe(sock_t s) {
    g_stun = StunResult{};
    g_stun.tried = true;
    static const char* const kServers[2] = {"stun.cloudflare.com:3478", "stun.l.google.com:19302"};
    sockaddr_in srv[2]{};
    bool have_srv[2] = {false, false};
    unsigned char tid[2][12];
    for (int i = 0; i < 2; ++i) {
        have_srv[i] = resolve(kServers[i], srv[i]);
        for (auto& x : tid[i]) x = static_cast<unsigned char>(std::rand() & 0xFF);
    }
    if (!have_srv[0] && !have_srv[1]) {
        g_stun.summary = "sin internet (no se encontraron los servidores STUN)";
        g_stun.summary_en = "NO INTERNET (STUN SERVERS NOT FOUND)";
        return;
    }
    sockaddr_in got[2]{};
    bool have[2] = {false, false};
    const auto t0 = Clock::now();
    auto last_send = t0 - std::chrono::seconds(1);
    while (secs_since(t0) < 1.5 && !(have[0] && have[1])) {
        if (secs_since(last_send) > 0.4) {  // reenvio: UDP puede perder el primero
            last_send = Clock::now();
            for (int i = 0; i < 2; ++i) {
                if (!have_srv[i] || have[i]) continue;
                unsigned char req[20] = {0x00, 0x01, 0x00, 0x00, 0x21, 0x12, 0xA4, 0x42};
                std::memcpy(req + 8, tid[i], 12);
                sendto(s, reinterpret_cast<const char*>(req), 20, 0, reinterpret_cast<const sockaddr*>(&srv[i]),
                       sizeof srv[i]);
            }
        }
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(s, &fds);
        timeval tv{0, 50 * 1000};
        if (select(static_cast<int>(s + 1), &fds, nullptr, nullptr, &tv) <= 0) continue;
        unsigned char b[512];
        sockaddr_in f{};
        socklen_t fl = sizeof f;
        const int n = static_cast<int>(recvfrom(s, reinterpret_cast<char*>(b), sizeof b, 0,
                                                reinterpret_cast<sockaddr*>(&f), &fl));
        for (int i = 0; i < 2; ++i)
            if (!have[i] && stun_parse(b, n, tid[i], got[i])) have[i] = true;
        // (un saludo de la sala que llegue ahora se pierde; el rival lo reenvia cada 0.3 s)
    }
    if (!have[0] && !have[1]) {
        g_stun.summary = "sin respuesta de los servidores STUN (sin internet o UDP bloqueado)";
        g_stun.summary_en = "NO ANSWER FROM THE STUN SERVERS (NO INTERNET OR UDP BLOCKED)";
        return;
    }
    g_stun.ok = true;
    g_stun.mapped = have[0] ? got[0] : got[1];
    g_stun.both = have[0] && have[1];
    g_stun.same_port = g_stun.both && got[0].sin_port == got[1].sin_port && got[0].sin_addr.s_addr == got[1].sin_addr.s_addr;
    g_stun.no_nat = is_local_ip(ntohl(g_stun.mapped.sin_addr.s_addr));
    if (g_stun.no_nat) {
        g_stun.summary = "conectado directo a internet, sin router (conexion directa posible)";
        g_stun.summary_en = "DIRECT INTERNET, NO ROUTER (DIRECT CONNECTION POSSIBLE)";
    } else if (!g_stun.both) {
        g_stun.summary = "NAT sin comprobar (respondio un solo servidor)";
        g_stun.summary_en = "NAT NOT CHECKED (ONLY ONE SERVER ANSWERED)";
    } else if (g_stun.same_port) {
        g_stun.summary = "NAT compatible con conexion directa";
        g_stun.summary_en = "NAT OK FOR A DIRECT CONNECTION";
    } else {
        g_stun.summary = "NAT estricto (simetrico): la conexion directa probablemente no funcione";
        g_stun.summary_en = "STRICT NAT (SYMMETRIC): A DIRECT CONNECTION WILL PROBABLY FAIL";
    }
    say("INTERNET: " + g_stun.summary_en, "internet: direccion publica %s (Cloudflare %s, Google %s); %s", addr_text(g_stun.mapped).c_str(),
        have[0] ? addr_text(got[0]).c_str() : "-", have[1] ? addr_text(got[1]).c_str() : "-",
        g_stun.summary.c_str());
}

struct Config {
    bool host = false, test = false;
    std::string join;
    unsigned short port = 7000;
    unsigned delay = 2, window = 6, timeout = 300;
    bool delay_auto = false;  // el anfitrion elige el retraso segun el ping
    // 0.9.22: reconexion. resume es la clave (hex) de la sesion que se corto: los dos la mezclan en la clave nueva,
    // asi que solo el mismo rival puede volver. rpeer: la direccion que tenia el rival. carry: marcador, set y
    // racha del anfitrion, que viajan en WELCOME y siguen en la sesion nueva.
    std::string resume, rpeer, carry;
    bool upnp = true;         // 0.9.21: pedir al router que abra el puerto (NAT-PMP / UPnP); upnp=0 lo apaga
    unsigned ft = 0;          // 0.9.20: set (0 casual, 3, 5 o 10); lo elige el anfitrion y viaja en WELCOME
    unsigned adapt_max = 0;   // 0.9.17: con AUTO cada lado ajusta el suyo durante la partida (hasta 6, o 2 con AUTO LOW)
    std::string name;         // nombre del jugador (F2 -> NETPLAY -> NAME); vacio: el del PC
};

// Nombre de jugador que viaja por la red y en KOFXI_NET: mayusculas, numeros, espacio, guion, punto y
// barra '|' (para "EQUIPO | NOMBRE"), hasta 24 (fase 9.4b; cabe bajo CHALLENGER). Sin comas ni '='
// porque KOFXI_NET es "clave=valor,clave=valor".
std::string clean_name(const std::string& in) {
    std::string out;
    for (char c : in) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '.' || c == '|') out += c;
        if (out.size() >= 24) break;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    while (!out.empty() && out.front() == ' ') out.erase(out.begin());
    return out;
}

void put_name(Writer& w, const std::string& name) {
    const std::string n = clean_name(name);
    w.put(static_cast<std::uint8_t>(n.size()));
    w.bytes(reinterpret_cast<const unsigned char*>(n.data()), n.size());
}

std::string get_name(Reader& r) {
    const auto len = r.get<std::uint8_t>();
    if (!r.ok || r.at + len > r.n) return {};
    std::string n(reinterpret_cast<const char*>(r.p + r.at), len);
    r.at += len;
    return clean_name(n);
}

void parse(const char* e, Config& c) {
    std::string all = e;
    std::size_t at = 0;
    while (at <= all.size()) {
        std::size_t comma = all.find(',', at);
        if (comma == std::string::npos) comma = all.size();
        const std::string one = all.substr(at, comma - at);
        const std::size_t eq = one.find('=');
        const std::string k = eq == std::string::npos ? one : one.substr(0, eq);
        const std::string v = eq == std::string::npos ? std::string() : one.substr(eq + 1);
        if (k == "host") c.host = true;
        else if (k == "join") c.join = v;
        else if (k == "port") c.port = static_cast<unsigned short>(std::atoi(v.c_str()));
        else if (k == "delay" && (v == "auto" || v == "auto_low")) {
            c.delay_auto = true;
            c.adapt_max = v == "auto" ? 6 : 2;
        }
        else if (k == "delay") c.delay = static_cast<unsigned>(std::clamp(std::atoi(v.c_str()), 0, 10));
        else if (k == "ft") { const int n = std::atoi(v.c_str()); c.ft = n == 3 || n == 5 || n == 10 ? static_cast<unsigned>(n) : 0u; }
        else if (k == "upnp") c.upnp = v != "0";
        else if (k == "resume") c.resume = v;
        else if (k == "rpeer") c.rpeer = v;
        else if (k == "carry") c.carry = v.substr(0, 60);
        else if (k == "window") c.window = static_cast<unsigned>(std::clamp(std::atoi(v.c_str()), 1, 12));
        else if (k == "timeout") c.timeout = static_cast<unsigned>(std::max(5, std::atoi(v.c_str())));
        else if (k == "test") c.test = true;
        else if (k == "name") c.name = clean_name(v);
        at = comma + 1;
    }
}

void set_env(const char* k, const std::string& v) {
#ifdef _WIN32
    _putenv_s(k, v.c_str());
#else
    setenv(k, v.c_str(), 1);
#endif
}

// 0.9.26.1: en red no se usan los respaldos de la carpeta saves/ del anfitrion sino los del port (kofxi_net_saves):
// las mismas reglas para todos (AREA, idioma, dificultad, sangre), sin importar lo que cada uno cambio en su TEST.
// KOFXI_NET_OWN_SAVES=1 vuelve a mandar los propios (pruebas).
std::vector<unsigned char> read_saves(const fs::path& dir, std::uint32_t sizes[kNumFiles]) {
    std::vector<unsigned char> blob;
    const char* own = std::getenv("KOFXI_NET_OWN_SAVES");
    for (unsigned i = 0; i < kNumFiles; ++i) {
        sizes[i] = 0;
        std::vector<unsigned char> d;
        if (own && *own == '1') {
            std::ifstream f(dir / kFiles[i], std::ios::binary);
            if (!f) continue;
            d.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        } else {
            d = kofxi_standard_save(i);
        }
        sizes[i] = static_cast<std::uint32_t>(d.size());
        blob.insert(blob.end(), d.begin(), d.end());
    }
    return blob;
}

bool write_saves(const fs::path& dir, const std::vector<unsigned char>& blob, const std::uint32_t sizes[kNumFiles]) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    std::size_t at = 0;
    for (unsigned i = 0; i < kNumFiles; ++i) {
        const fs::path p = dir / kFiles[i];
        fs::remove(p, ec);
        if (!sizes[i]) continue;
        std::ofstream f(p, std::ios::binary);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(blob.data() + at), sizes[i]);
        at += sizes[i];
        if (!f) return false;
    }
    return true;
}

std::string computer_name() {
    char host[256] = {};
    if (gethostname(host, sizeof host) != 0 || !host[0]) return "KOF XI";
    return std::string(host).substr(0, 32);
}

Writer announce_msg(std::uint64_t exe_h, std::uint64_t data_h, unsigned short port, const std::string& player) {
    const std::string name = player.empty() ? computer_name() : player;
    Writer w = msg(kAnnounce);
    w.put(kProto).put(exe_h).put(data_h).put(static_cast<std::uint16_t>(port))
        .put(static_cast<std::uint8_t>(name.size()));
    w.bytes(reinterpret_cast<const unsigned char*>(name.data()), name.size());
    return w;
}

double median(std::vector<double> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

const char* reject_text_en(unsigned r) {
    switch (r) {
        case kBadProto: return "DIFFERENT NETPLAY VERSION";
        case kBadExe: return "DIFFERENT GAME VERSION (THIS PC: " KOFXI_COMPAT_ID ")";
        case kBadData: return "THE GAME DATA IS NOT THE SAME ON BOTH PCS";
        case kBadKey: return "THE SECURE CONNECTION COULD NOT BE CHECKED (WRONG CODE?)";
        default: return "REJECTED";
    }
}
const char* reject_text(unsigned r) {
    switch (r) {
        case kBadProto: return "version de red distinta";
        case kBadExe: return "version del juego distinta (este equipo: " KOFXI_COMPAT_ID ")";
        case kBadData: return "los datos del juego (carpeta data o el payload) no son iguales";
        case kBadKey: return "no coincide la clave de la conexion cifrada (codigo equivocado o alguien en medio)";
        default: return "rechazado";
    }
}


// ---- internet (fase 10.2) ----
// Servidor de encuentro (server/kofxi-match, Cloudflare Workers): el anfitrion recibe un codigo de 6
// letras y el invitado lo escribe. El servidor solo intercambia las direcciones de los dos PCs (red
// local, la publica que vio STUN e IPv6); despues los dos se envian paquetes a la vez a todas
// (perforacion de NAT) y la partida sigue por la primera que responde. KOFXI_MATCH_SERVER cambia el
// servidor ("off": sin internet).
constexpr const char* kDefaultMatchServer = "https://kofxi-match.kofxi.workers.dev";

std::string match_server() {
    const char* e = std::getenv("KOFXI_MATCH_SERVER");
    std::string s = e && *e ? e : kDefaultMatchServer;
    while (!s.empty() && s.back() == '/') s.pop_back();
    return s == "off" ? std::string() : s;
}

// Valor de una linea "clave=valor" de la respuesta del servidor.
std::string reply_get(const std::string& body, const std::string& key) {
    std::size_t at = 0;
    while (at < body.size()) {
        std::size_t nl = body.find('\n', at);
        if (nl == std::string::npos) nl = body.size();
        const std::string line = body.substr(at, nl - at);
        if (line.size() > key.size() && line.compare(0, key.size(), key) == 0 && line[key.size()] == '=')
            return line.substr(key.size() + 1);
        at = nl + 1;
    }
    return {};
}

// Codigo escrito por el jugador -> 6 letras del alfabeto del servidor (sin 0/O ni 1/I); vacio si no lo es.
std::string clean_code(const std::string& in) {
    static const char* const kAlphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::string out;
    for (char c : in) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        if (c == '-' || c == ' ') continue;
        if (!std::strchr(kAlphabet, c) || c == 0) return {};
        out += c;
    }
    return out.size() == 6 ? out : std::string();
}

std::string pretty_code(const std::string& code) {
    return code.size() == 6 ? code.substr(0, 3) + "-" + code.substr(3) : code;
}

// IPv4 con la que este PC sale hacia internet (la de su red local). Mismo metodo que local_ipv6:
// complementa a kofxi_net_local_ips, que depende del nombre del PC.
std::string local_ipv4_route() {
    sock_t t = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (t == kBad) return {};
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(53);
    inet_pton(AF_INET, "1.1.1.1", &to.sin_addr);
    std::string out;
    if (connect(t, reinterpret_cast<sockaddr*>(&to), sizeof to) == 0) {
        sockaddr_in me{};
        socklen_t ml = sizeof me;
        if (getsockname(t, reinterpret_cast<sockaddr*>(&me), &ml) == 0 && me.sin_addr.s_addr != 0) {
            char ip[64] = {};
            inet_ntop(AF_INET, &me.sin_addr, ip, sizeof ip);
            out = ip;
        }
    }
    close_sock(t);
    return out;
}

// IPv6 global con la que este PC sale a internet (vacio si no tiene). Se "conecta" un socket UDP a
// una direccion publica sin enviar nada: el sistema elige la direccion de salida.
std::string local_ipv6() {
    sock_t t = socket(AF_INET6, SOCK_DGRAM, IPPROTO_UDP);
    if (t == kBad) return {};
    sockaddr_in6 to{};
    to.sin6_family = AF_INET6;
    to.sin6_port = htons(53);
    inet_pton(AF_INET6, "2606:4700:4700::1111", &to.sin6_addr);
    std::string out;
    if (connect(t, reinterpret_cast<sockaddr*>(&to), sizeof to) == 0) {
        sockaddr_in6 me{};
        socklen_t ml = sizeof me;
        if (getsockname(t, reinterpret_cast<sockaddr*>(&me), &ml) == 0 && (me.sin6_addr.s6_addr[0] & 0xE0) == 0x20) {
            char ip[64] = {};
            inet_ntop(AF_INET6, &me.sin6_addr, ip, sizeof ip);
            out = ip;
        }
    }
    close_sock(t);
    return out;
}

// Linea de internet para el menu NETPLAY (codigo de partida o estado del servidor).
std::mutex g_inet_mutex;
std::string g_inet;
void set_inet(const std::string& line) {
    std::lock_guard<std::mutex> lock(g_inet_mutex);
    g_inet = line;
}

// 0.9.21: puerto abierto en el router (NAT-PMP o UPnP). Con el, la direccion publica de este PC acepta al otro
// jugador aunque su red sea estricta. Si el router esta detras de otro NAT (CGNAT) no sirve y se dice.
std::string g_portmap_ep;  // "IP:PUERTO" que se publica junto a la de STUN (vacio si no hay)

void portmap_try(unsigned short port) {
    g_portmap_ep.clear();
    if (!g_stun.ok || g_stun.no_nat) return;  // sin internet o sin router: nada que abrir
    if (const char* e = std::getenv("KOFXI_PORTMAP"); e && std::string(e) == "off") return;
    const std::string me = local_ipv4_route();
    if (me.empty()) return;
    const KofxiPortmap m = kofxi_portmap_open(port, me);
    char stun_ip[32] = {};
    inet_ntop(AF_INET, &g_stun.mapped.sin_addr, stun_ip, sizeof stun_ip);
    if (!m.ok) {
        std::fprintf(stderr, "kofxi sala: internet: puerto en el router: %s\n", m.detail.c_str());
        return;
    }
    if (!m.external_ip.empty() && (kofxi_portmap_private_ip(m.external_ip) || m.external_ip != stun_ip)) {
        std::fprintf(stderr, "kofxi sala: internet: %s, pero el router esta detras de otro NAT (su direccion %s no es la "
                             "publica %s): la apertura no sirve desde internet\n", m.detail.c_str(), m.external_ip.c_str(), stun_ip);
        kofxi_portmap_close();
        return;
    }
    g_portmap_ep = std::string(stun_ip) + ":" + std::to_string(m.external_port);
    std::fprintf(stderr, "kofxi sala: internet: %s; se publica %s\n", m.detail.c_str(), g_portmap_ep.c_str());
    g_stun.summary += "; puerto abierto en el router (" + m.method + ")";
    g_stun.summary_en += " + ROUTER PORT OPEN (" + std::string(m.method == "UPnP" ? "UPNP" : "NAT-PMP") + ")";
}

// Direcciones de este PC para el otro jugador: red local, publica (STUN) e IPv6.
std::string own_endpoints_form(const Socket& sock, unsigned short port, std::string& v6_text) {
    std::string lan;
    const std::string route_ip = local_ipv4_route();
    const std::string ips = route_ip + " " + kofxi_net_local_ips();
    std::size_t at = 0;
    while (at < ips.size()) {
        std::size_t sp = ips.find(' ', at);
        if (sp == std::string::npos) sp = ips.size();
        const std::string ip = ips.substr(at, sp - at);
        in_addr a{};
        const std::string ep = ip + ":" + std::to_string(port);
        if (inet_pton(AF_INET, ip.c_str(), &a) == 1 && ip.rfind("127.", 0) != 0 && ("," + lan + ",").find("," + ep + ",") == std::string::npos)
            lan += (lan.empty() ? "" : ",") + ep;
        at = sp + 1;
    }
    std::string pub = g_stun.ok ? addr_text(g_stun.mapped) : std::string();
    if (!g_portmap_ep.empty() && g_portmap_ep != pub) pub += (pub.empty() ? "" : ",") + g_portmap_ep;  // 0.9.21
    v6_text.clear();
    if (sock.s6 != kBad) {
        const std::string ip6 = local_ipv6();
        if (!ip6.empty()) v6_text = "[" + ip6 + "]:" + std::to_string(port);
    }
    const char* nat = !g_stun.ok ? "unknown" : g_stun.no_nat ? "open" : !g_stun.both ? "unknown"
                      : g_stun.same_port ? "cone" : "symmetric";
    return "lan=" + kofxi_http_escape(lan) + "&pub=" + kofxi_http_escape(pub) + "&v6=" + kofxi_http_escape(v6_text) +
           "&nat=" + nat;
}

// Direcciones del otro jugador en la respuesta del servidor (lan, pub y v6, separadas por comas).
std::vector<Addr> reply_endpoints(const std::string& body) {
    std::vector<Addr> out;
    for (const char* key : {"lan", "pub", "v6"}) {
        const std::string list = reply_get(body, key);
        std::size_t at = 0;
        while (at < list.size()) {
            std::size_t comma = list.find(',', at);
            if (comma == std::string::npos) comma = list.size();
            Addr a;
            if (parse_endpoint(list.substr(at, comma - at), a)) {
                bool dup = false;
                for (const auto& x : out) dup = dup || x.same(a);
                if (!dup) out.push_back(a);
            }
            at = comma + 1;
        }
    }
    return out;
}

std::string families_text(const std::vector<Addr>& v) {
    unsigned n4 = 0, n6 = 0;
    for (const auto& a : v) (a.family() == AF_INET6 ? n6 : n4)++;
    char t[64];
    std::snprintf(t, sizeof t, "%u IPv4, %u IPv6", n4, n6);
    return t;
}

// Registro del anfitrion en el servidor, en su propio hilo (una peticion HTTPS tarda 0,1-0,5 s y la
// sala no puede dejar de atender la red local mientras tanto).
struct HostReg {
    std::atomic<bool> stop{false};
    std::mutex m;
    unsigned gen = 0;  // sube cada vez que llegan direcciones nuevas del invitado
    std::string guest_name;
    std::vector<Addr> guest;
    // Espectadores (9.9.2): el codigo sigue sirviendo durante la partida. Al empezar se le pasa al
    // proceso del juego en red y la sala del servidor no se cierra (keep).
    std::string code, token;
    std::atomic<bool> keep{false};
};

void sleep_unless(const std::shared_ptr<HostReg>& reg, double secs) {
    const auto end = Clock::now() + std::chrono::milliseconds(static_cast<int>(secs * 1000));
    while (!reg->stop && Clock::now() < end) std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

void host_register(std::shared_ptr<HostReg> reg, std::string server, std::string form) {
    std::string code, token, last_guest;
    bool warned = false;
    while (!reg->stop) {
        if (code.empty()) {
            KofxiHttpResult r;
            const bool ok = kofxi_http("POST", server + "/v1/host", form, r) && r.status == 200;
            if (reg->stop) break;
            if (ok) {
                code = reply_get(r.body, "code");
                token = reply_get(r.body, "token");
            }
            if (!ok || code.empty() || token.empty()) {
                code.clear();
                if (!warned)
                    say("", "internet: el servidor de partidas no responde (%s); se reintenta, la red local sigue disponible",
                        r.error.empty() ? ("codigo " + std::to_string(r.status)).c_str() : r.error.c_str());
                warned = true;
                set_inet("INTERNET: MATCH SERVER UNAVAILABLE, RETRYING");
                sleep_unless(reg, 5);
                continue;
            }
            warned = false;
            {
                std::lock_guard<std::mutex> lock(reg->m);
                reg->code = code;
                reg->token = token;
            }
            std::fprintf(stderr, "kofxi sala: internet: codigo de partida %s\n", pretty_code(code).c_str());
            set_inet("INTERNET CODE: " + pretty_code(code));
        }
        sleep_unless(reg, 1.5);
        if (reg->stop) break;
        KofxiHttpResult r;
        if (!kofxi_http("GET", server + "/v1/poll?code=" + code + "&token=" + token, "", r)) continue;
        if (r.status == 410 || r.status == 403) {
            // La sala vencio (por ejemplo, el PC se suspendio): se pide un codigo nuevo.
            code.clear();
            std::lock_guard<std::mutex> lock(reg->m);
            reg->code.clear();
            reg->token.clear();
            continue;
        }
        if (r.status != 200 || reply_get(r.body, "state") != "matched") continue;
        // Invitado (o el mismo invitado de nuevo, con direcciones nuevas).
        const std::string key = reply_get(r.body, "lan") + "|" + reply_get(r.body, "pub") + "|" + reply_get(r.body, "v6");
        if (key == last_guest) continue;
        last_guest = key;
        std::lock_guard<std::mutex> lock(reg->m);
        reg->guest = reply_endpoints(r.body);
        reg->guest_name = clean_name(reply_get(r.body, "name"));
        ++reg->gen;
    }
    if (!code.empty() && !reg->keep) {
        KofxiHttpResult r;
        kofxi_http("POST", server + "/v1/close", "code=" + code + "&token=" + token, r, 2000);
    }
}

}  // namespace

std::string kofxi_net_lobby_internet() {
    std::lock_guard<std::mutex> lock(g_inet_mutex);
    return g_inet;
}

std::string kofxi_net_lobby_error_ui() {
    std::lock_guard<std::mutex> lock(g_error_mutex);
    return g_error_en;
}

void kofxi_net_lobby_set_status(std::function<void(const std::string&)> fn) {
    std::lock_guard<std::mutex> lock(g_status_mutex);
    g_status = std::move(fn);
}

void kofxi_net_lobby_cancel() { g_cancel = true; }

std::string kofxi_net_local_ips() {
    std::string out;
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
#ifndef _WIN32
    // En macOS el nombre del equipo no siempre resuelve a sus direcciones: se leen las interfaces.
    // Incluye las de una VPN (Tailscale, ZeroTier...), que es la direccion util para jugar lejos.
    ifaddrs* list = nullptr;
    if (getifaddrs(&list) == 0) {
        for (auto* a = list; a; a = a->ifa_next) {
            if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP)) continue;
            char ip[64] = {};
            inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(a->ifa_addr)->sin_addr, ip, sizeof ip);
            const std::string t = ip;
            if (t.rfind("127.", 0) == 0 || t.rfind("169.254.", 0) == 0) continue;
            out += (out.empty() ? "" : " ") + t;
        }
        freeifaddrs(list);
    }
    return out.empty() ? "SEE IFCONFIG" : out;
#else
    char host[256] = {};
    if (gethostname(host, sizeof host) == 0) {
        addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_INET;
        if (getaddrinfo(host, nullptr, &hints, &res) == 0) {
            for (auto* a = res; a; a = a->ai_next) {
                char ip[64] = {};
                inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(a->ai_addr)->sin_addr, ip, sizeof ip);
                const std::string t = ip;
                if (t.rfind("127.", 0) == 0 || t.rfind("169.254.", 0) == 0) continue;
                if (out.find(t) != std::string::npos) continue;
                out += (out.empty() ? "" : " ") + t;
            }
            freeaddrinfo(res);
        }
    }
    return out.empty() ? "SEE IPCONFIG" : out;
#endif
}

bool kofxi_net_lobby_wanted() {
    const char* e = std::getenv("KOFXI_NET");
    if (!e || !*e) return false;
    Config c;
    parse(e, c);
    return c.host || !c.join.empty();
}

bool kofxi_net_lobby(const std::string& saves_dir, const std::string& session_dir, std::string& error) {
    const char* e = std::getenv("KOFXI_NET");
    Config c;
    parse(e, c);
    const auto t0 = Clock::now();
    g_cancel = false;
    error_ui("");
    say("CHECKING THE GAME FILES...", "calculando la huella del ejecutable y de los datos...");
    const std::uint64_t exe_h = build_hash();
    say("", "version de compatibilidad %s", KOFXI_COMPAT_ID);
    if (const std::string env = sim_env_text(); !env.empty())
        say("", "opciones que cambian la simulacion (deben ser iguales en los dos PCs): %s", env.c_str());
    const std::uint64_t data_h = data_hash();
    say("", "ejecutable %016llx, datos %016llx (%.1f s)", (unsigned long long)exe_h, (unsigned long long)data_h,
        secs_since(t0));

    Socket sock;
    // Al volver de una partida en red el proceso anterior puede tardar un momento en soltar el puerto.
    bool opened = sock.open(c.port);
    for (int i = 0; !opened && i < 15 && !g_cancel; ++i) {
        if (i == 0) say(fmt_ui("UDP PORT %u IS BUSY, RETRYING...", c.port), "el puerto UDP %u esta ocupado; reintentando...", c.port);
        sock.close();
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        opened = sock.open(c.port);
    }
    if (!opened) {
        error = "no se pudo abrir el puerto UDP " + std::to_string(c.port) +
                " (otro programa o una ventana anterior del juego lo usa: cierra el juego y abrelo de nuevo)";
        error_ui("COULD NOT OPEN UDP PORT " + std::to_string(c.port) +
                 " (ANOTHER PROGRAM OR AN EARLIER GAME WINDOW IS USING IT: CLOSE THE GAME AND OPEN IT AGAIN)");
        return false;
    }
    stun_probe(sock.s);
    // 0.9.21: por internet (anfitrion con codigo, o invitado que entra con codigo) se pide el puerto al router.
    if (c.upnp && c.resume.empty() && !match_server().empty() && (c.host || c.join.rfind("code:", 0) == 0)) {
        say("INTERNET: ASKING THE ROUTER TO OPEN THE PORT...", "internet: pidiendo al router que abra el puerto UDP %u", c.port);
        portmap_try(c.port);
    } else {
        g_portmap_ep.clear();
    }
    // 0.9.17: claves de esta sesion (nuevas cada vez). La clave de la partida sale de las dos publicas.
    KofxiKeyPair kp;
    if (!kofxi_crypt_keypair(kp)) {
        error = "el sistema no entrego numeros al azar para la clave de la partida";
        error_ui("THIS PC COULD NOT CREATE THE MATCH KEY");
        return false;
    }
    std::uint8_t session_key[32] = {};
    bool keyed = false;
    struct Wipe {
        KofxiKeyPair& k;
        std::uint8_t* s;
        ~Wipe() { kofxi_crypt_wipe(&k, sizeof k); kofxi_crypt_wipe(s, 32); }
    } wipe{kp, session_key};
    unsigned char buf[2048];
    Addr from;
    const std::string server = match_server();
    char version[64];
    std::snprintf(version, sizeof version, "k%u-%016llx-%016llx", static_cast<unsigned>(kProto),
                  (unsigned long long)exe_h, (unsigned long long)data_h);
    std::string peer_text;
    std::string match_code, match_token;  // anfitrion con codigo de internet: sigue para los espectadores
    const std::string my_name = c.name.empty() ? clean_name(computer_name()) : c.name;
    std::string peer_name;
    unsigned window = c.window;
    unsigned ft = c.ft;
    std::string carry = c.carry;  // el invitado lo recibe en WELCOME
    bool test = c.test;
    // Estado de arranque (saves/netplay.state): clave de esta sesion, huella del propio y si se usa.
    const std::string state_path = (fs::path(saves_dir) / "netplay.state").generic_string();
    std::uint64_t skey = 0, my_state = 0;
    bool use_state = false;
    auto check_state = [&](const std::vector<unsigned char>& raw, const std::uint32_t* sizes) {
        skey = state_key(exe_h, data_h, raw, sizes, kNumFiles);
        KofxiStateInfo info;
        std::string why;
        if (kofxi_state_file_read(state_path, skey, info, nullptr, why)) {
            my_state = info.hash;
            say("", "estado de arranque %s: formato %u, %.1f MB, huella %016llx", state_path.c_str(), info.format,
                info.size / 1048576.0, (unsigned long long)info.hash);
        } else {
            say("", "estado de arranque %s: %s (se arranca normal y se guarda uno nuevo)", state_path.c_str(), why.c_str());
        }
    };

    if (c.host) {
        std::uint32_t sizes[kNumFiles];
        const std::vector<unsigned char> raw = read_saves(saves_dir, sizes);
        const std::vector<unsigned char> blob = pack(raw);
        check_state(raw, sizes);
        const std::uint32_t chunks = static_cast<std::uint32_t>((blob.size() + kChunk - 1) / kChunk);
        say(fmt_ui("HOST: WAITING FOR PLAYER 2 ON PORT %u (UP TO %u S). INTERNET: %s", c.port, c.timeout, g_stun.summary_en.c_str()),
            "ANFITRION: esperando al invitado en el puerto %u (hasta %u s). Internet: %s", c.port, c.timeout,
            g_stun.summary.c_str());
        // Internet (fase 10.2): codigo de partida en el servidor, en paralelo a la red local.
        std::shared_ptr<HostReg> reg;
        if (!server.empty() && c.resume.empty()) {
            std::string v6;
            const std::string form = "name=" + kofxi_http_escape(my_name) + "&ver=" + version + "&" +
                                     own_endpoints_form(sock, c.port, v6);
            std::fprintf(stderr, "kofxi sala: internet: IPv6 %s\n", v6.empty() ? "no disponible" : v6.c_str());
            reg = std::make_shared<HostReg>();
            set_inet("INTERNET: GETTING A MATCH CODE...");
            std::thread(host_register, reg, server, form).detach();
        }
        struct RegStop {
            std::shared_ptr<HostReg> r;
            ~RegStop() {
                if (r) r->stop = true;
                set_inet("");
            }
        } reg_stop{reg};
        unsigned punch_gen = 0;
        std::vector<Addr> punch;  // direcciones del invitado de internet: se les envia hasta que salude
        if (!c.resume.empty()) {  // 0.9.22: reconexion: se le abre paso en la direccion que tenia
            Addr a;
            if (parse_endpoint(c.rpeer, a)) punch.push_back(a);
        }
        auto punch_t = Clock::now();
        std::vector<std::uint32_t> queue;  // trozos por enviar, de a kBurst por vuelta
        std::vector<bool> queued(chunks, false);
        auto enqueue = [&](std::uint32_t i) {
            if (i < chunks && !queued[i]) {
                queued[i] = true;
                queue.push_back(i);
            }
        };
        auto send_chunk = [&](std::uint32_t i) {
            const std::size_t off = std::size_t(i) * kChunk;
            const auto len = static_cast<std::uint16_t>(std::min<std::size_t>(kChunk, blob.size() - off));
            sock.send(msg(kData).put(i).put(len).bytes(blob.data() + off, len));
        };
        auto welcome = [&] {
            Writer w = msg(kWelcome);
            w.put(kProto).put(exe_h).put(data_h).put(static_cast<std::uint8_t>(window))
                .put(static_cast<std::uint8_t>((test ? 1 : 0) | (ft << 1))).put(static_cast<std::uint8_t>(kNumFiles));
            for (auto s : sizes) w.put(s);
            w.put(static_cast<std::uint32_t>(blob.size())).put(chunks);
            put_name(w, my_name);
            w.bytes(kp.pub, 32);
            // 0.9.22: marcador, set y racha que siguen tras una reconexion (vacio en una partida nueva).
            w.put(static_cast<std::uint8_t>(c.carry.size()));
            w.bytes(reinterpret_cast<const unsigned char*>(c.carry.data()), c.carry.size());
            sock.send(w);
        };
        enum { kWait, kSending, kGoing } phase = kWait;
        unsigned chosen_delay = c.delay;
        auto send_go = [&] {
            std::uint8_t tag[16];
            kofxi_crypt_tag(session_key, "kofxi host", tag);
            sock.send(msg(kGo).put(static_cast<std::uint8_t>(chosen_delay)).put(static_cast<std::uint8_t>(use_state)).bytes(tag, 16));
        };
        // Ping durante la preparacion: el anfitrion mide la ida y vuelta y, con "delay=auto", elige el
        // retraso de los dos lados (viaja en el GO).
        std::vector<double> rtts;
        auto ping_t = Clock::now();
        std::uint32_t ping_seq = 0;
        auto heard = Clock::now();  // ultima vez que llego algo del invitado
        auto phase_t = Clock::now();
        auto go_t = Clock::now();
        std::uint64_t heard_n = 0;
        for (;;) {
            if (g_cancel) {
                error = "cancelado";
                error_ui("CANCELLED");
                return false;
            }
            if (phase == kWait && secs_since(t0) > c.timeout) {
                error = "el invitado no se conecto a tiempo";
                error_ui("PLAYER 2 DID NOT CONNECT IN TIME");
                return false;
            }
            if (phase != kWait && secs_since(heard) > 20) {
                error = heard_n <= 1
                    ? "el invitado llego pero no recibe nuestras respuestas (revisa el firewall del invitado)"
                    : "se perdio la conexion con el invitado durante la preparacion";
                error_ui(heard_n <= 1 ? "PLAYER 2 ARRIVED BUT DOES NOT GET OUR REPLIES (CHECK THE FIREWALL OF PLAYER 2)"
                                      : "LOST THE CONNECTION WITH PLAYER 2 WHILE PREPARING");
                return false;
            }
            if (phase != kWait && secs_since(ping_t) > 0.1) {
                ping_t = Clock::now();
                const double t = std::chrono::duration<double, std::milli>(ping_t.time_since_epoch()).count();
                sock.send(msg(kPing).put(++ping_seq).put(t));
            }
            if (phase == kGoing && secs_since(go_t) > 0.1) {
                send_go();
                go_t = Clock::now();
                if (secs_since(phase_t) > 3) break;  // el invitado ya recibio GO casi seguro
            }
            if (reg && phase == kWait) {
                std::lock_guard<std::mutex> lock(reg->m);
                if (reg->gen != punch_gen) {
                    punch_gen = reg->gen;
                    punch = reg->guest;
                    say("", "internet: %s busca la partida; abriendo la conexion (%s)...",
                        reg->guest_name.empty() ? "el invitado" : reg->guest_name.c_str(), families_text(punch).c_str());
                    set_inet("INTERNET: PLAYER 2 FOUND, CONNECTING...");
                }
            }
            if (phase == kWait && !punch.empty() && secs_since(punch_t) > 0.1) {
                punch_t = Clock::now();
                for (const auto& a : punch) sock.send_to(msg(kPunch), a);
            }
            for (unsigned k = 0; k < kBurst && !queue.empty(); ++k) {
                const auto idx = queue.front();
                queue.erase(queue.begin());
                queued[idx] = false;
                send_chunk(idx);
            }
            const int n = sock.recv(buf, sizeof buf, queue.empty() ? 50 : 2, &from);
            if (!n) continue;
            Reader r{buf, static_cast<std::size_t>(n), 5};
            const auto type = buf[4];
            if (type == kProbe) {
                // Un PC de la red local busca partidas: solo se responde mientras se espera al invitado.
                if (phase == kWait) sock.send_to(announce_msg(exe_h, data_h, c.port, c.name), from);
                continue;
            }
            if (type == kPunch) continue;
            heard = Clock::now();
            ++heard_n;
            if (type == kPong && phase != kWait) {
                r.get<std::uint32_t>();
                const double t = r.get<double>();
                if (r.ok) {
                    const double now = std::chrono::duration<double, std::milli>(Clock::now().time_since_epoch()).count();
                    if (now >= t && now - t < 5000) rtts.push_back(now - t);
                }
                continue;
            }
            if (type == kHello) {
                const auto proto = r.get<std::uint16_t>();
                const auto ex = r.get<std::uint64_t>();
                const auto da = r.get<std::uint64_t>();
                r.get<std::uint8_t>();  // retraso del invitado (lo decide el anfitrion)
                const std::string hello_name = get_name(r);
                const auto via_code = r.get<std::uint8_t>();
                std::uint8_t guest_pub[32] = {};
                const bool have_pub = r.ok && r.at + 32 <= r.n;
                if (have_pub) std::memcpy(guest_pub, buf + r.at, 32);
                if (!c.resume.empty() && via_code != 2) continue;  // reconexion: solo el rival de la sesion cortada
                sock.peer = from;
                sock.have_peer = true;
                if (phase == kWait) {
                    peer_text = addr_text(from);
                    peer_name = hello_name;
                    std::fprintf(stderr, "kofxi sala: invitado desde %s\n", peer_text.c_str());
                    say(fmt_ui("PLAYER 2 %s CONNECTED%s", peer_name.empty() ? "?" : peer_name.c_str(), punch.empty() ? "" : " OVER THE INTERNET"),
                        "invitado %s conectado%s", peer_name.empty() ? "?" : peer_name.c_str(),
                        punch.empty() ? "" : from.family() == AF_INET6 ? " por internet (IPv6)" : " por internet (IPv4)");
                    if (!punch.empty()) set_inet("");
                }
                std::uint8_t why = 0;
                if (proto != kProto) why = kBadProto;
                else if (ex != exe_h) why = kBadExe;
                else if (da != data_h) why = kBadData;
                if (!why) {
                    // El invitado que entro con el codigo lo mezcla en la clave: sin el codigo no coincide.
                    std::string psk;
                    if (via_code == 2) psk = c.resume;
                    else if (via_code && reg) {
                        std::lock_guard<std::mutex> lock(reg->m);
                        psk = reg->code;
                    }
                    if (!have_pub || (via_code && psk.empty()) ||
                        !kofxi_crypt_session_key(kp.secret, guest_pub, kp.pub, guest_pub, psk, session_key))
                        why = kBadKey;
                    else
                        keyed = true;
                }
                if (why) {
                    sock.send(msg(kReject).put(why));
                    error = std::string("el invitado no coincide: ") + reject_text(why);
                    error_ui(std::string("PLAYER 2 DOES NOT MATCH: ") + reject_text_en(why));
                    return false;
                }
                welcome();
                if (phase == kWait) {
                    say("SENDING THE SAVE DATA...", "enviando partidas guardadas (%zu bytes, %zu comprimidas, %u paquetes)...", raw.size(),
                        blob.size(), chunks);
                    for (std::uint32_t i = 0; i < chunks; ++i) enqueue(i);
                    phase = kSending;
                    phase_t = Clock::now();
                }
            } else if (type == kNeed && phase == kSending) {
                const auto count = r.get<std::uint16_t>();
                for (unsigned k = 0; k < count && r.ok; ++k) {
                    const auto i = r.get<std::uint32_t>();
                    if (r.ok) enqueue(i);
                }
            } else if (type == kDone && phase == kSending) {
                // Hacen falta unas cuantas medidas de ping (el invitado repite DONE cada 150 ms).
                if (rtts.size() < 5 && secs_since(phase_t) < 5) continue;
                const std::uint64_t guest_state = r.get<std::uint64_t>();
                if (!keyed || !r.ok || r.at + 16 > r.n || !kofxi_crypt_tag_ok(session_key, "kofxi guest", buf + r.at)) {
                    sock.send(msg(kReject).put(static_cast<std::uint8_t>(kBadKey)));
                    error = std::string("el invitado no coincide: ") + reject_text(kBadKey);
                    error_ui(std::string("PLAYER 2 DOES NOT MATCH: ") + reject_text_en(kBadKey));
                    return false;
                }
                use_state = r.ok && my_state && guest_state == my_state;
                say("", use_state ? "los dos PCs tienen el mismo estado de arranque: se salta el arranque"
                              : "estado de arranque distinto o ausente en un PC: arranque normal");
                const double rtt = median(rtts);
                chosen_delay = c.delay_auto ? std::min(kofxi_net_suggest_delay(rtt), c.adapt_max) : c.delay;
                say(fmt_ui("SAVE DATA SENT. PING %.0f MS, DELAY %u. STARTING...", rtt, chosen_delay),
                    "partidas guardadas entregadas en %.1f s; ping %.0f ms, retraso %u%s; empezando",
                    secs_since(phase_t), rtt, chosen_delay, c.delay_auto ? " (automatico)" : "");
                phase = kGoing;
                phase_t = Clock::now();
                send_go();
                go_t = Clock::now();
            } else if (type == kGoAck && phase == kGoing) {
                break;
            }
        }
        c.delay = chosen_delay;
        if (reg) {
            std::lock_guard<std::mutex> lock(reg->m);
            if (!reg->code.empty()) {
                match_code = reg->code;
                match_token = reg->token;
                reg->keep = true;
            }
        }
        std::error_code ec;
        fs::remove_all(session_dir, ec);
        if (!write_saves(session_dir, raw, sizes)) {
            error = "no se pudo copiar las partidas guardadas a " + session_dir;
            error_ui("COULD NOT COPY THE SAVE DATA TO " + session_dir);
            return false;
        }
    } else {
        // Internet (fase 10.2): "join=code:XXXXXX" busca la partida en el servidor y prueba todas las
        // direcciones del anfitrion a la vez; la primera que responde queda como la del rival.
        std::vector<Addr> cands;
        const bool by_code = c.join.rfind("code:", 0) == 0;
        std::string psk;  // el codigo entra en la clave de la partida
        if (by_code) {
            const std::string code = clean_code(c.join.substr(5));
            psk = code;
            if (code.empty()) {
                error = "el codigo de partida tiene 6 letras y numeros (sin 0, O, 1 ni I)";
                error_ui("THE MATCH CODE HAS 6 LETTERS AND NUMBERS (NO 0, O, 1 OR I)");
                return false;
            }
            if (server.empty()) {
                error = "el servidor de partidas esta desactivado (KOFXI_MATCH_SERVER=off)";
                error_ui("THE MATCH SERVER IS TURNED OFF (KOFXI_MATCH_SERVER=OFF)");
                return false;
            }
            say(fmt_ui("GUEST: LOOKING FOR MATCH %s ON THE SERVER...", pretty_code(code).c_str()),
                "INVITADO: buscando la partida %s en el servidor...", pretty_code(code).c_str());
            std::string v6;
            const std::string form = "code=" + code + "&name=" + kofxi_http_escape(my_name) + "&ver=" + version + "&" +
                                     own_endpoints_form(sock, c.port, v6);
            std::fprintf(stderr, "kofxi sala: internet: IPv6 %s\n", v6.empty() ? "no disponible" : v6.c_str());
            KofxiHttpResult r;
            if (!kofxi_http("POST", server + "/v1/join", form, r)) {
                error = "no se pudo contactar al servidor de partidas (" + r.error + ")";
                error_ui("COULD NOT REACH THE MATCH SERVER (CHECK THE INTERNET ON THIS PC)");
                return false;
            }
            if (r.status != 200) {
                const std::string why = reply_get(r.body, "error");
                error = why == "not_found" ? "no hay ninguna partida esperando con el codigo " + pretty_code(code) +
                                                 " (revisa el codigo; vence si el anfitrion cancela)"
                        : why == "version" ? std::string("el anfitrion tiene otra version o datos distintos (este equipo: " KOFXI_COMPAT_ID ")")
                        : why == "busy"    ? std::string("esa partida ya tiene un invitado")
                                           : "el servidor de partidas respondio " + std::to_string(r.status) + " " + why;
                error_ui(why == "not_found" ? "NO MATCH IS WAITING WITH CODE " + pretty_code(code) +
                                                  " (CHECK THE CODE; IT ENDS IF THE HOST CANCELS)"
                         : why == "version" ? std::string("HOST HAS ANOTHER VERSION OR DATA (THIS PC: " KOFXI_COMPAT_ID ")")
                         : why == "busy"    ? std::string("THAT MATCH ALREADY HAS A PLAYER 2")
                                            : "THE MATCH SERVER ANSWERED " + std::to_string(r.status));
                return false;
            }
            peer_name = clean_name(reply_get(r.body, "name"));
            cands = reply_endpoints(r.body);
            if (cands.empty()) {
                error = "el anfitrion no publico ninguna direccion";
                error_ui("THE HOST DID NOT PUBLISH ANY ADDRESS");
                return false;
            }
            std::fprintf(stderr, "kofxi sala: internet: anfitrion con %zu direcciones (%s)\n", cands.size(),
                         families_text(cands).c_str());
            for (const auto& a : cands) std::fprintf(stderr, "kofxi sala:   %s\n", addr_text(a).c_str());
            say(fmt_ui("HOST %s FOUND, CONNECTING...", peer_name.empty() ? "?" : peer_name.c_str()),
                "anfitrion %s encontrado; abriendo la conexion (%s)...", peer_name.empty() ? "?" : peer_name.c_str(),
                families_text(cands).c_str());
            peer_text = "internet";
        } else if (!c.resume.empty()) {  // 0.9.22: reconexion con el anfitrion en la direccion que tenia
            psk = c.resume;
            if (!parse_endpoint(c.join, sock.peer)) {
                error = "no se reconoce la direccion " + c.join;
                error_ui("UNKNOWN ADDRESS " + c.join);
                return false;
            }
            sock.have_peer = true;
            peer_text = addr_text(sock.peer);
            say("RECONNECTING...", "INVITADO: reconectando con %s ...", peer_text.c_str());
        } else {
            sockaddr_in to{};
            if (!resolve(c.join, to)) {
                error = "no se reconoce la direccion " + c.join;
                error_ui("UNKNOWN ADDRESS " + c.join);
                return false;
            }
            sock.peer = Addr::v4(to);
            sock.have_peer = true;
            peer_text = addr_text(sock.peer);
            say(fmt_ui("GUEST: CONNECTING TO %s...", peer_text.c_str()), "INVITADO: conectando con %s ...", peer_text.c_str());
        }
        std::vector<unsigned char> blob;
        std::vector<bool> have;
        std::uint32_t sizes[kNumFiles] = {};
        std::uint32_t chunks = 0, got = 0;
        std::size_t raw_total = 0;
        bool welcomed = false, done = false, checked = false;
        std::vector<unsigned char> raw;
        auto hello_t = Clock::now() - std::chrono::seconds(1);
        auto need_t = Clock::now();
        auto last_data = Clock::now();
        for (;;) {
            if (g_cancel) {
                error = "cancelado";
                error_ui("CANCELLED");
                return false;
            }
            if (!welcomed && secs_since(t0) > c.timeout) {
                error = "el anfitrion no responde en " + peer_text;
                error_ui("THE HOST DOES NOT ANSWER AT " + peer_text);
                return false;
            }
            if (by_code && !sock.have_peer && secs_since(t0) > 25) {
                error = "no se pudo abrir una conexion directa con el anfitrion por internet (los routers de los "
                        "dos lados la bloquean)";
                error_ui("COULD NOT OPEN A DIRECT INTERNET CONNECTION WITH THE HOST (THE ROUTERS ON BOTH SIDES BLOCK IT)");
                return false;
            }
            if (welcomed && secs_since(last_data) > 20) {
                error = got == 0 ? "el anfitrion acepto pero no llego ninguna partida guardada (paquetes perdidos en la red)"
                                 : "se perdio la conexion con el anfitrion durante la preparacion";
                error_ui(got == 0 ? "THE HOST ACCEPTED BUT NO SAVE DATA ARRIVED (PACKETS LOST ON THE NETWORK)"
                                  : "LOST THE CONNECTION WITH THE HOST WHILE PREPARING");
                return false;
            }
            if (!welcomed && secs_since(hello_t) > (sock.have_peer ? 0.3 : 0.1)) {
                Writer hello = msg(kHello);
                hello.put(kProto).put(exe_h).put(data_h).put(static_cast<std::uint8_t>(c.delay));
                put_name(hello, my_name);
                hello.put(static_cast<std::uint8_t>(!c.resume.empty() ? 2 : by_code ? 1 : 0)).bytes(kp.pub, 32);
                if (sock.have_peer) sock.send(hello);
                else
                    for (const auto& a : cands) sock.send_to(hello, a);  // perforacion: a todas a la vez
                hello_t = Clock::now();
            }
            if (welcomed && secs_since(need_t) > 0.15) {
                need_t = Clock::now();
                if (got == chunks) {
                    if (!checked) {
                        // Ya estan las partidas del anfitrion: con ellas sale la clave del estado de arranque.
                        checked = true;
                        if (!unpack(blob, raw, raw_total)) {
                            error = "las partidas guardadas llegaron danadas";
error_ui("THE SAVE DATA ARRIVED DAMAGED");
                            return false;
                        }
                        check_state(raw, sizes);
                    }
                    std::uint8_t tag[16];
                    kofxi_crypt_tag(session_key, "kofxi guest", tag);
                    sock.send(msg(kDone).put(my_state).bytes(tag, 16));
                    done = true;
                } else {
                    Writer w = msg(kNeed);
                    std::vector<std::uint32_t> missing;
                    for (std::uint32_t i = 0; i < chunks && missing.size() < 64; ++i)
                        if (!have[i]) missing.push_back(i);
                    w.put(static_cast<std::uint16_t>(missing.size()));
                    for (auto i : missing) w.put(i);
                    sock.send(w);
                }
            }
            const int n = sock.recv(buf, sizeof buf, 30, &from);
            if (!n) continue;
            Reader r{buf, static_cast<std::size_t>(n), 5};
            const auto type = buf[4];
            if (!sock.have_peer) {
                // Primera respuesta del anfitrion por internet: esa direccion queda como la del rival.
                if (type != kPunch && type != kWelcome && type != kReject && type != kPing) continue;
                sock.peer = from;
                sock.have_peer = true;
                peer_text = addr_text(from);
                std::fprintf(stderr, "kofxi sala: internet: conexion abierta con %s (%.1f s)\n", peer_text.c_str(),
                             secs_since(t0));
                say(fmt_ui("CONNECTED OVER THE INTERNET (%s). PREPARING THE MATCH...", from.family() == AF_INET6 ? "IPV6" : "IPV4"),
                    "conexion abierta por internet (%s); preparando la partida...",
                    from.family() == AF_INET6 ? "IPv6" : "IPv4");
                hello_t = Clock::now() - std::chrono::seconds(1);  // saludo de inmediato por esa direccion
                continue;
            }
            if (type == kPunch) continue;
            if (type == kPing) {
                // Eco para que el anfitrion mida el ping (mismo contenido).
                Writer w = msg(kPong);
                w.bytes(buf + 5, static_cast<std::size_t>(n) - 5);
                sock.send(w);
                continue;
            }
            if (type == kReject) {
                {
                    const auto rj = r.get<std::uint8_t>();
                    error = std::string("el anfitrion rechazo la conexion: ") + reject_text(rj);
                    error_ui(std::string("THE HOST REJECTED THE CONNECTION: ") + reject_text_en(rj));
                }
                return false;
            } else if (type == kWelcome && !welcomed) {
                r.get<std::uint16_t>();
                r.get<std::uint64_t>();
                r.get<std::uint64_t>();
                window = r.get<std::uint8_t>();
                {   // 0.9.20: el bit 0 es `test`; el resto, el set que eligio el anfitrion (0, 3, 5 o 10)
                    const auto tb = r.get<std::uint8_t>();
                    test = (tb & 1) != 0;
                    ft = tb >> 1;
                    if (ft != 3 && ft != 5 && ft != 10) ft = 0;
                }
                const auto nf = r.get<std::uint8_t>();
                for (unsigned i = 0; i < nf && i < kNumFiles; ++i) raw_total += (sizes[i] = r.get<std::uint32_t>());
                const auto packed = r.get<std::uint32_t>();
                chunks = r.get<std::uint32_t>();
                peer_name = get_name(r);
                const bool have_pub = r.ok && r.at + 32 <= r.n;
                if (have_pub && !kofxi_crypt_session_key(kp.secret, buf + r.at, buf + r.at, kp.pub, psk, session_key)) {
                    error = std::string("el anfitrion no coincide: ") + reject_text(kBadKey);
                    error_ui(std::string("THE HOST DOES NOT MATCH: ") + reject_text_en(kBadKey));
                    return false;
                }
                keyed = have_pub;
                if (have_pub && r.at + 33 <= r.n) {  // 0.9.22: lo que sigue de la sesion cortada
                    const std::size_t len = buf[r.at + 32];
                    if (r.at + 33 + len <= r.n) carry.assign(reinterpret_cast<const char*>(buf + r.at + 33), len);
                }
                if (!r.ok || !have_pub || nf != kNumFiles || chunks != (packed + kChunk - 1) / kChunk) {
                    error = "mensaje del anfitrion no valido";
                    error_ui("INVALID MESSAGE FROM THE HOST");
                    return false;
                }
                blob.assign(packed, 0);
                have.assign(chunks, false);
                welcomed = true;
                last_data = Clock::now();
                say(fmt_ui("HOST %s ACCEPTED. RECEIVING THE SAVE DATA...", peer_name.empty() ? "?" : peer_name.c_str()),
                    "anfitrion %s acepto: rollback hasta %u cuadros%s; recibiendo partidas guardadas (%zu bytes, %u paquetes)...",
                    peer_name.empty() ? "?" : peer_name.c_str(), window, test ? ", entradas de prueba" : "", raw_total, chunks);
            } else if (type == kData && welcomed) {
                const auto i = r.get<std::uint32_t>();
                const auto len = r.get<std::uint16_t>();
                if (r.ok && i < chunks && !have[i] && r.at + len <= r.n &&
                    std::size_t(i) * kChunk + len <= blob.size()) {
                    std::memcpy(blob.data() + std::size_t(i) * kChunk, buf + r.at, len);
                    have[i] = true;
                    ++got;
                }
                last_data = Clock::now();
            } else if (type == kGo && welcomed && (done || got == chunks)) {
                // El anfitrion decide el retraso de los dos lados (fijo o segun el ping).
                const auto d = r.get<std::uint8_t>();  // retraso que eligio el anfitrion
                const auto st = r.get<std::uint8_t>();
                if (!keyed || !r.ok || r.at + 16 > r.n || !kofxi_crypt_tag_ok(session_key, "kofxi host", buf + r.at)) {
                    error = std::string("el anfitrion no coincide: ") + reject_text(kBadKey);
                    error_ui(std::string("THE HOST DOES NOT MATCH: ") + reject_text_en(kBadKey));
                    return false;
                }
                // 0.9.17: el invitado con AUTO parte con el del anfitrion (mismo ping) y despues ajusta el suyo;
                // con un numero fijo usa el suyo.
                if (c.delay_auto && d <= 10) c.delay = std::min<unsigned>(d, c.adapt_max);
                use_state = st != 0 && my_state != 0;
                say(fmt_ui("INPUT DELAY %u. STARTING...", c.delay), "retraso propio %u (el anfitrion eligio %u)%s", c.delay, d,
                    use_state ? "; se usa el estado de arranque" : "");
                // Responder a los GO repetidos un momento, por si se pierde el primer GOACK.
                const auto end = Clock::now() + std::chrono::milliseconds(400);
                sock.send(msg(kGoAck));
                while (Clock::now() < end) {
                    if (sock.recv(buf, sizeof buf, 20, &from) && buf[4] == kGo) sock.send(msg(kGoAck));
                }
                break;
            }
        }
        if (!checked && !unpack(blob, raw, raw_total)) {
            error = "las partidas guardadas llegaron danadas";
error_ui("THE SAVE DATA ARRIVED DAMAGED");
            return false;
        }
        std::error_code ec;
        fs::remove_all(session_dir, ec);
        if (!write_saves(session_dir, raw, sizes)) {
            error = "no se pudo escribir las partidas guardadas en " + session_dir;
            error_ui("COULD NOT WRITE THE SAVE DATA TO " + session_dir);
            return false;
        }
    }

    // Forma que entiende kofxi_net.cpp. El rival es la direccion de la que llegaron sus mensajes.
    std::string net = "port=" + std::to_string(c.port) + ",peer=" + peer_text +
                      ",player=" + (c.host ? "0" : "1") + ",delay=" + std::to_string(c.delay) +
                      ",window=" + std::to_string(window) + ",prefix" + (test ? ",test" : "") +
                      ",me=" + my_name + ",them=" + peer_name;
    if (c.delay_auto) net += ",adapt=" + std::to_string(c.adapt_max);
    if (ft) net += ",ft=" + std::to_string(ft);
    {   // carry: solo numeros y puntos
        std::string ok;
        for (char ch : carry)
            if ((ch >= '0' && ch <= '9') || ch == '.') ok += ch;
        if (!ok.empty()) net += ",carry=" + ok;
    }
    {
        // Huella de ejecutable y datos (9.9.2): el anfitrion la compara con la de cada espectador.
        char t[48];
        std::snprintf(t, sizeof t, ",fp=%016llx%016llx", (unsigned long long)exe_h, (unsigned long long)data_h);
        net += t;
    }
    if (skey) {
        char t[96];
        std::snprintf(t, sizeof t, ",skey=%016llx", (unsigned long long)skey);
        net += t;
        if (use_state) {
            std::snprintf(t, sizeof t, ",state=%016llx", (unsigned long long)my_state);
            net += t;
        }
        net += ",sfile=" + state_path;
    }
    // El codigo queda en el registro; la clave del servidor (mtok) no se escribe en ningun log.
    const std::string shown = net + (match_code.empty() ? "" : ",mcode=" + match_code);
    if (!match_code.empty()) net += ",mcode=" + match_code + ",mtok=" + match_token;
    // La clave de la partida (0.9.17) tampoco va a ningun registro.
    net += ",key=" + kofxi_crypt_hex(session_key, 32);
    set_env("KOFXI_NET", net);
    say("READY. STARTING THE MATCH...", "listo en %.1f s: %s", secs_since(t0), shown.c_str());
    return true;
}

std::string kofxi_net_clean_name(const std::string& name) { return clean_name(name); }
std::string kofxi_net_default_name() {
    const std::string n = clean_name(computer_name());
    return n.empty() ? std::string("PLAYER") : n;
}

unsigned kofxi_net_suggest_delay(double rtt_ms) {
    // El retraso local tapa la ida (la mitad del ping) y un cuadro mas para la variacion: en la red de
    // la casa da 2 (lo que se usa por defecto), con 100 ms de ping da 4 y desde 150 ms, 6.
    // Red local (fase 9.5): con ping bajo 20 ms la entrada del rival llega dentro del mismo cuadro;
    // retraso 1 (16 ms menos que antes) y el rollback cubre lo que llegue tarde.
    if (rtt_ms < 20.0) return 1;
    const double one_way_frames = rtt_ms / 2.0 / (1000.0 / 60.0);
    const int frames = static_cast<int>(std::ceil(one_way_frames)) + 1;
    return static_cast<unsigned>(std::clamp(frames, 1, 6));
}

std::vector<KofxiNetHost> kofxi_net_discover(unsigned short port, int wait_ms) {
    std::vector<KofxiNetHost> found;
    // Huellas propias (una vez): para marcar las partidas de otra version.
    static const std::uint64_t my_exe = build_hash(), my_data = data_hash();
    Socket sock;
    if (!sock.open(0)) return found;
    int yes = 1;
    setsockopt(sock.s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&yes), sizeof yes);
    // A la difusion general y a la de cada red /24 de este PC (Windows manda la general solo por una).
    std::vector<std::uint32_t> targets{0xFFFFFFFFu};
    std::string ips = kofxi_net_local_ips();
    std::size_t at = 0;
    while (at < ips.size()) {
        std::size_t sp = ips.find(' ', at);
        if (sp == std::string::npos) sp = ips.size();
        in_addr a{};
        if (inet_pton(AF_INET, ips.substr(at, sp - at).c_str(), &a) == 1)
            targets.push_back((ntohl(a.s_addr) & 0xFFFFFF00u) | 0xFFu);
        at = sp + 1;
    }
    const Writer probe = msg(kProbe).put(kProto);
    for (std::uint32_t t : targets) {
        sockaddr_in to{};
        to.sin_family = AF_INET;
        to.sin_port = htons(port);
        to.sin_addr.s_addr = htonl(t);
        sock.send_to(probe, to);
    }
    unsigned char buf[512];
    const auto end = Clock::now() + std::chrono::milliseconds(wait_ms);
    while (Clock::now() < end) {
        Addr from;
        const int left = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(end - Clock::now()).count());
        const int n = sock.recv(buf, sizeof buf, std::max(1, left), &from);
        if (!n || buf[4] != kAnnounce || from.family() != AF_INET) continue;
        Reader r{buf, static_cast<std::size_t>(n), 5};
        const auto proto = r.get<std::uint16_t>();
        const auto ex = r.get<std::uint64_t>();
        const auto da = r.get<std::uint64_t>();
        const auto hport = r.get<std::uint16_t>();
        const auto len = r.get<std::uint8_t>();
        if (!r.ok || r.at + len > r.n) continue;
        KofxiNetHost h;
        h.name.assign(reinterpret_cast<const char*>(buf + r.at), len);
        char ip[64] = {};
        inet_ntop(AF_INET, &reinterpret_cast<const sockaddr_in*>(&from.ss)->sin_addr, ip, sizeof ip);
        h.address = ip;
        if (hport != 7000) h.address += ":" + std::to_string(hport);
        h.compatible = proto == kProto && ex == my_exe && da == my_data;
        bool dup = false;
        for (const auto& f : found) dup = dup || f.address == h.address;
        if (!dup) found.push_back(h);
    }
    return found;
}

bool kofxi_state_file_read(const std::string& path, std::uint64_t key, KofxiStateInfo& info,
                           std::vector<std::uint8_t>* payload, std::string& why) {
    std::ifstream f(fs::path(path), std::ios::binary);
    if (!f) {
        why = "no existe";
        return false;
    }
    std::uint32_t head[2] = {};
    std::uint64_t meta[5] = {};
    f.read(reinterpret_cast<char*>(head), sizeof head);
    f.read(reinterpret_cast<char*>(meta), sizeof meta);
    if (!f || head[0] != kStateMagic) {
        why = "archivo no valido";
        return false;
    }
    info.format = head[1];
    info.key = meta[0];
    info.size = meta[1];
    info.frame = meta[3];
    if (info.format != kKofxiStateFormat) {
        why = "formato " + std::to_string(info.format) + " (se usa el " + std::to_string(kKofxiStateFormat) + ")";
        return false;
    }
    if (info.key != key) {
        why = "de otra version o de otras partidas guardadas";
        return false;
    }
    if (info.size == 0 || info.size > (256ull << 20)) {
        why = "tamano no valido";
        return false;
    }
    std::vector<std::uint8_t> local;
    std::vector<std::uint8_t>& data = payload ? *payload : local;
    data.resize(static_cast<std::size_t>(info.size));
    f.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    if (static_cast<std::uint64_t>(f.gcount()) != info.size) {
        why = "archivo incompleto";
        return false;
    }
    info.full = hash_bytes(0xCBF29CE484222325ull, data.data(), data.size());
    if (!info.full) info.full = 1;
    if (info.full != meta[2]) {
        why = "contenido danado (la huella no coincide)";
        return false;
    }
    info.hash = meta[4];
    if (!info.hash) {
        why = "sin huella comparable";
        return false;
    }
    return true;
}

bool kofxi_state_file_write(const std::string& path, std::uint64_t key, std::uint64_t frame,
                            const std::vector<std::uint8_t>& payload, std::uint64_t agree, std::uint64_t& hash) {
    hash = hash_bytes(0xCBF29CE484222325ull, payload.data(), payload.size());
    if (!hash) hash = 1;
    const fs::path final_path = fs::path(path);
    const fs::path tmp = final_path.string() + ".tmp";
    std::error_code ec;
    if (final_path.has_parent_path()) fs::create_directories(final_path.parent_path(), ec);
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        const std::uint32_t head[2] = {kStateMagic, kKofxiStateFormat};
        const std::uint64_t meta[5] = {key, payload.size(), hash, frame, agree};
        f.write(reinterpret_cast<const char*>(head), sizeof head);
        f.write(reinterpret_cast<const char*>(meta), sizeof meta);
        f.write(reinterpret_cast<const char*>(payload.data()), static_cast<std::streamsize>(payload.size()));
        if (!f) return false;
    }
    fs::rename(tmp, final_path, ec);
    if (ec) {
        fs::remove(final_path, ec);
        ec.clear();
        fs::rename(tmp, final_path, ec);
    }
    return !ec;
}

// Huella de ejecutable y datos de este PC, como la escribe la sala en "fp=" (espectadores, 9.9.2).
std::string kofxi_net_fingerprint() {
    // Version de compatibilidad (no los bytes del ejecutable): igual en Windows, macOS y Linux.
    const std::uint64_t exe_h = build_hash();
    const std::uint64_t data_h = data_hash();
    char t[40];
    std::snprintf(t, sizeof t, "%016llx%016llx", (unsigned long long)exe_h, (unsigned long long)data_h);
    return t;
}

// ---- Espectadores por internet (9.9.2, etapa 2) ----
namespace {

// Anfitrion: durante la partida consulta la sala con live=1 y entrega los espectadores nuevos.
struct WatchBeacon {
    std::thread th;
    std::atomic<bool> stop{false};
    std::mutex m;
    std::vector<std::pair<std::string, std::vector<std::string>>> pending;  // nombre, direcciones
    std::string code;
} g_beacon;

void beacon_run(std::string server, std::string code, std::string token) {
    std::vector<std::string> seen_ids;
    bool warned = false, first = true;
    while (!g_beacon.stop) {
        KofxiHttpResult r;
        if (kofxi_http("GET", server + "/v1/poll?code=" + code + "&token=" + token + "&live=1", "", r, 3000)) {
            if (r.status == 410 || r.status == 403 || r.status == 404) {
                std::fprintf(stderr, "espectadores: el codigo %s ya no esta en el servidor (%d); por internet no se puede entrar\n",
                             pretty_code(code).c_str(), r.status);
                return;
            }
            if (r.status == 200) {
                if (first) {
                    std::fprintf(stderr, "espectadores: codigo %s abierto para mirar por internet\n", pretty_code(code).c_str());
                    first = false;
                }
                warned = false;
                const int n = std::min(16, std::atoi(reply_get(r.body, "watchers").c_str()));
                for (int i = 0; i < n; ++i) {
                    const std::string e = reply_get(r.body, "w" + std::to_string(i));
                    std::vector<std::string> f;
                    std::size_t at = 0;
                    for (int k = 0; k < 5; ++k) {
                        const std::size_t bar = e.find('|', at);
                        f.push_back(e.substr(at, bar == std::string::npos ? std::string::npos : bar - at));
                        at = bar == std::string::npos ? e.size() : bar + 1;
                    }
                    if (f[0].empty() || std::find(seen_ids.begin(), seen_ids.end(), f[0]) != seen_ids.end()) continue;
                    seen_ids.push_back(f[0]);
                    if (seen_ids.size() > 64) seen_ids.erase(seen_ids.begin());
                    const std::string body = "lan=" + f[2] + "\npub=" + f[3] + "\nv6=" + f[4] + "\n";
                    std::vector<std::string> addrs;
                    for (const auto& a : reply_endpoints(body)) addrs.push_back(addr_text(a));
                    if (addrs.empty()) continue;
                    std::fprintf(stderr, "espectadores: %s pide mirar por internet (%zu direcciones)\n",
                                 clean_name(f[1]).c_str(), addrs.size());
                    std::lock_guard<std::mutex> lock(g_beacon.m);
                    g_beacon.pending.emplace_back(clean_name(f[1]), std::move(addrs));
                }
            }
        } else if (!warned) {
            std::fprintf(stderr, "espectadores: el servidor de partidas no responde (%s); se reintenta\n", r.error.c_str());
            warned = true;
        }
        for (int i = 0; i < 25 && !g_beacon.stop; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    // Fin de la partida: el codigo deja de servir.
    KofxiHttpResult r;
    kofxi_http("POST", server + "/v1/close", "code=" + code + "&token=" + token, r, 1500);
}

// Espectador: el ultimo pedido, para repetirlo si el anfitrion no abrio paso a tiempo.
std::string g_watch_form;

}  // namespace

void kofxi_net_watch_beacon_start(const std::string& code, const std::string& token) {
    const std::string server = match_server();
    if (server.empty() || code.empty() || token.empty() || g_beacon.th.joinable()) return;
    g_beacon.stop = false;
    g_beacon.code = pretty_code(code);
    g_beacon.th = std::thread(beacon_run, server, code, token);
}

void kofxi_net_watch_beacon_stop() {
    if (!g_beacon.th.joinable()) return;
    g_beacon.stop = true;
    g_beacon.th.join();
}

bool kofxi_net_watch_beacon_take(std::vector<std::string>& addrs, std::string& name) {
    std::lock_guard<std::mutex> lock(g_beacon.m);
    if (g_beacon.pending.empty()) return false;
    name = g_beacon.pending.front().first;
    addrs = std::move(g_beacon.pending.front().second);
    g_beacon.pending.erase(g_beacon.pending.begin());
    return true;
}

std::string kofxi_net_watch_code() { return g_beacon.th.joinable() ? g_beacon.code : std::string(); }

bool kofxi_net_watch_lookup(const std::string& code_in, const std::string& name, unsigned short& port,
                            std::vector<std::string>& addrs, std::string& host_name, std::string& error_en) {
    const std::string code = clean_code(code_in);
    if (code.empty()) {
        error_en = "THE MATCH CODE HAS 6 LETTERS AND NUMBERS (NO 0, O, 1 OR I)";
        return false;
    }
    const std::string server = match_server();
    if (server.empty()) {
        error_en = "THE MATCH SERVER IS TURNED OFF (KOFXI_MATCH_SERVER=OFF)";
        return false;
    }
    // Version de compatibilidad (no los bytes del ejecutable): igual en Windows, macOS y Linux.
    const std::uint64_t exe_h = build_hash();
    const std::uint64_t data_h = data_hash();
    char version[64];
    std::snprintf(version, sizeof version, "k%u-%016llx-%016llx", static_cast<unsigned>(kProto),
                  (unsigned long long)exe_h, (unsigned long long)data_h);
    // Puerto propio fijo (7001-7099) para que STUN vea el mismo que despues usa el espectador.
    Socket sock;
    port = 0;
    const unsigned start = 7001u + static_cast<unsigned>(std::rand() % 99);
    for (unsigned k = 0; k < 99 && !port; ++k) {
        const auto p = static_cast<unsigned short>(7001u + (start - 7001u + k) % 99u);
        if (sock.open(p)) port = p;
        else sock.close();
    }
    if (!port) {
        error_en = "COULD NOT OPEN A NETWORK PORT";
        return false;
    }
    stun_probe(sock.s);
    std::string v6;
    const std::string form = "code=" + code + "&name=" + kofxi_http_escape(clean_name(name)) + "&ver=" + version + "&" +
                             own_endpoints_form(sock, port, v6);
    sock.close();
    std::fprintf(stderr, "espectador: buscando la partida %s en el servidor (puerto propio %u)\n", pretty_code(code).c_str(), port);
    KofxiHttpResult r;
    if (!kofxi_http("POST", server + "/v1/watch", form, r)) {
        std::fprintf(stderr, "espectador: no se pudo contactar al servidor de partidas (%s)\n", r.error.c_str());
        error_en = "COULD NOT REACH THE MATCH SERVER (CHECK THE INTERNET ON THIS PC)";
        return false;
    }
    if (r.status != 200) {
        const std::string why = reply_get(r.body, "error");
        std::fprintf(stderr, "espectador: el servidor respondio %d %s\n", r.status, why.c_str());
        error_en = why == "not_found"     ? "NO MATCH WITH CODE " + pretty_code(code) + " (CHECK THE CODE)"
                   : why == "not_started" ? std::string("THAT MATCH HAS NOT STARTED YET: TRY AGAIN IN A MOMENT")
                   : why == "version"     ? std::string("THE HOST HAS A DIFFERENT GAME VERSION OR FILES")
                   : why == "busy"        ? std::string("TOO MANY PEOPLE ARE JOINING THAT MATCH: TRY AGAIN")
                                          : "THE MATCH SERVER ANSWERED " + std::to_string(r.status);
        return false;
    }
    host_name = clean_name(reply_get(r.body, "name"));
    addrs.clear();
    // Si el anfitrion sale a internet por otra IP publica, esta en otra casa: sus direcciones de red local
    // no son suyas aqui (prueba 2b: las dos casas usaban 192.168.100.x y el saludo llego al juego del
    // invitado en este mismo PC).
    std::string body = r.body;
    const std::string host_pub = reply_get(r.body, "pub");
    if (g_stun.ok && !host_pub.empty()) {
        char mine[64] = {};
        inet_ntop(AF_INET, &g_stun.mapped.sin_addr, mine, sizeof mine);
        const std::string mine_ip = std::string(mine) + ":";
        if (host_pub.rfind(mine_ip, 0) != 0) {
            std::string out;
            std::size_t at = 0;
            while (at < body.size()) {
                std::size_t nl = body.find('\n', at);
                if (nl == std::string::npos) nl = body.size();
                const std::string line = body.substr(at, nl - at);
                if (line.rfind("lan=", 0) != 0) out += line + "\n";
                at = nl + 1;
            }
            body = out;
            std::fprintf(stderr, "espectador: el anfitrion esta en otra red; se usan solo sus direcciones de internet\n");
        }
    }
    for (const auto& a : reply_endpoints(body)) addrs.push_back(addr_text(a));
    if (addrs.empty()) {
        error_en = "THE HOST DID NOT PUBLISH ANY ADDRESS";
        return false;
    }
    std::fprintf(stderr, "espectador: anfitrion %s con %zu direcciones\n", host_name.c_str(), addrs.size());
    g_watch_form = form;
    return true;
}

bool kofxi_net_watch_repeat() {
    const std::string server = match_server();
    if (server.empty() || g_watch_form.empty()) return false;
    KofxiHttpResult r;
    return kofxi_http("POST", server + "/v1/watch", g_watch_form, r, 4000) && r.status == 200;
}
