// 0.9.21: apertura del puerto en el router (NAT-PMP y UPnP IGD). Ver kofxi_portmap.h.
#include "kofxi_portmap.h"

#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using sock_t = SOCKET;
constexpr sock_t kNoSock = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using sock_t = int;
constexpr sock_t kNoSock = -1;
inline void closesocket(sock_t s) { ::close(s); }
#endif

namespace {

using Clock = std::chrono::steady_clock;
double ms_since(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }

void net_init() {
#ifdef _WIN32
    static bool done = false;
    if (!done) {
        WSADATA wsa;
        WSAStartup(MAKEWORD(2, 2), &wsa);
        done = true;
    }
#endif
}

bool wait_readable(sock_t s, int ms) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(s, &fds);
    timeval tv{ms / 1000, (ms % 1000) * 1000};
    return select(static_cast<int>(s + 1), &fds, nullptr, nullptr, &tv) > 0;
}

// "IP:PUERTO" -> sockaddr_in.
bool parse_ep(const std::string& text, sockaddr_in& out) {
    const std::size_t colon = text.rfind(':');
    if (colon == std::string::npos) return false;
    out = sockaddr_in{};
    out.sin_family = AF_INET;
    out.sin_port = htons(static_cast<unsigned short>(std::atoi(text.c_str() + colon + 1)));
    return inet_pton(AF_INET, text.substr(0, colon).c_str(), &out.sin_addr) == 1;
}

std::string ip_text(std::uint32_t net_order) {
    in_addr a{};
    a.s_addr = net_order;
    char t[32] = {};
    inet_ntop(AF_INET, &a, t, sizeof t);
    return t;
}

// ---------------------------------------------------------------- NAT-PMP
struct Mapping {
    int kind = 0;  // 0 nada, 1 NAT-PMP, 2 UPnP
    sockaddr_in gw{};
    unsigned short local_port = 0, external_port = 0;
    std::string control_url, service, local_ip;
} g_map;

bool natpmp_request(const sockaddr_in& gw, const unsigned char* req, int req_len, unsigned char* resp, int want) {
    const sock_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == kNoSock) return false;
    bool ok = false;
    for (int attempt = 0; attempt < 2 && !ok; ++attempt) {
        sendto(s, reinterpret_cast<const char*>(req), req_len, 0, reinterpret_cast<const sockaddr*>(&gw), sizeof gw);
        if (!wait_readable(s, 250)) continue;
        sockaddr_in from{};
        socklen_t fl = sizeof from;
        const int n = static_cast<int>(recvfrom(s, reinterpret_cast<char*>(resp), 16, 0, reinterpret_cast<sockaddr*>(&from), &fl));
        // Solo vale la respuesta del router al que se pregunto, con la operacion pedida y resultado 0.
        ok = n >= want && from.sin_addr.s_addr == gw.sin_addr.s_addr && resp[0] == 0 && resp[1] == (req[1] | 0x80) &&
             resp[2] == 0 && resp[3] == 0;
    }
    closesocket(s);
    return ok;
}

bool natpmp_map(const sockaddr_in& gw, unsigned short port, unsigned lifetime, unsigned short& ext) {
    unsigned char req[12] = {0, 1, 0, 0};  // version 0, operacion 1 = UDP
    req[4] = static_cast<unsigned char>(port >> 8);
    req[5] = static_cast<unsigned char>(port);
    if (lifetime) {  // puerto externo sugerido: el mismo (al quitar va en 0)
        req[6] = req[4];
        req[7] = req[5];
    }
    req[8] = static_cast<unsigned char>(lifetime >> 24);
    req[9] = static_cast<unsigned char>(lifetime >> 16);
    req[10] = static_cast<unsigned char>(lifetime >> 8);
    req[11] = static_cast<unsigned char>(lifetime);
    unsigned char r[16] = {};
    if (!natpmp_request(gw, req, 12, r, 16)) return false;
    ext = static_cast<unsigned short>(r[10] << 8 | r[11]);
    return lifetime == 0 || ext != 0;
}

bool try_natpmp(unsigned short port, const std::string& local_ip, KofxiPortmap& out) {
    std::vector<sockaddr_in> gws;
    if (const char* e = std::getenv("KOFXI_NATPMP_GW"); e && *e) {
        sockaddr_in a{};
        if (parse_ep(e, a)) gws.push_back(a);
    } else {
        // El router suele ser la .1 (o la .254) de la red de este PC.
        in_addr me{};
        if (inet_pton(AF_INET, local_ip.c_str(), &me) != 1) return false;
        for (unsigned last : {1u, 254u}) {
            sockaddr_in a{};
            a.sin_family = AF_INET;
            a.sin_port = htons(5351);
            a.sin_addr.s_addr = htonl((ntohl(me.s_addr) & 0xFFFFFF00u) | last);
            if (a.sin_addr.s_addr != me.s_addr) gws.push_back(a);
        }
    }
    for (const auto& gw : gws) {
        unsigned short ext = 0;
        if (!natpmp_map(gw, port, 7200, ext)) continue;
        out.ok = true;
        out.method = "NAT-PMP";
        out.external_port = ext;
        const unsigned char ask[2] = {0, 0};  // operacion 0: direccion externa
        unsigned char r[16] = {};
        if (natpmp_request(gw, ask, 2, r, 12)) {
            std::uint32_t ip;
            std::memcpy(&ip, r + 8, 4);
            out.external_ip = ip_text(ip);
        }
        g_map = Mapping{};
        g_map.kind = 1;
        g_map.gw = gw;
        g_map.local_port = port;
        g_map.external_port = ext;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- UPnP IGD
struct Url {
    std::string host, path;
    unsigned short port = 80;
};

bool parse_url(const std::string& url, Url& u) {
    if (url.rfind("http://", 0) != 0) return false;
    const std::size_t slash = url.find('/', 7);
    std::string hp = url.substr(7, slash == std::string::npos ? std::string::npos : slash - 7);
    u.path = slash == std::string::npos ? "/" : url.substr(slash);
    const std::size_t colon = hp.rfind(':');
    u.port = 80;
    if (colon != std::string::npos) {
        u.port = static_cast<unsigned short>(std::atoi(hp.c_str() + colon + 1));
        hp.resize(colon);
    }
    u.host = hp;
    return !u.host.empty() && u.port != 0;
}

// HTTP/1.0 sin cifrar hacia el router (red local), con tope de tiempo y de tamano. Devuelve el codigo (0: nada).
int http_request(const Url& u, const std::string& request, std::string& body, int timeout_ms) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(u.port);
    if (inet_pton(AF_INET, u.host.c_str(), &a.sin_addr) != 1) return 0;  // los routers anuncian su IP, no un nombre
    const sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == kNoSock) return 0;
#ifdef _WIN32
    u_long nb = 1;
    ioctlsocket(s, FIONBIO, &nb);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
#endif
    connect(s, reinterpret_cast<const sockaddr*>(&a), sizeof a);
    const auto t0 = Clock::now();
    {
        fd_set w;
        FD_ZERO(&w);
        FD_SET(s, &w);
        timeval tv{timeout_ms / 1000, (timeout_ms % 1000) * 1000};
        int err = 0;
        socklen_t el = sizeof err;
        if (select(static_cast<int>(s + 1), nullptr, &w, nullptr, &tv) <= 0 ||
            getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&err), &el) != 0 || err != 0) {
            closesocket(s);
            return 0;
        }
    }
    std::size_t sent = 0;
    while (sent < request.size() && ms_since(t0) < timeout_ms) {
        const int n = static_cast<int>(send(s, request.data() + sent, static_cast<int>(request.size() - sent), 0));
        if (n > 0) sent += static_cast<std::size_t>(n);
        else {
            fd_set w;
            FD_ZERO(&w);
            FD_SET(s, &w);
            timeval tv{0, 50 * 1000};
            select(static_cast<int>(s + 1), nullptr, &w, nullptr, &tv);
        }
    }
    std::string all;
    while (ms_since(t0) < timeout_ms && all.size() < 256 * 1024) {
        if (!wait_readable(s, 50)) continue;
        char buf[4096];
        const int n = static_cast<int>(recv(s, buf, sizeof buf, 0));
        if (n <= 0) break;
        all.append(buf, static_cast<std::size_t>(n));
        // Con Content-Length no hace falta esperar a que el router cierre.
        const std::size_t head = all.find("\r\n\r\n");
        if (head != std::string::npos) {
            std::string low = all.substr(0, head);
            for (auto& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            const std::size_t cl = low.find("content-length:");
            if (cl != std::string::npos && all.size() >= head + 4 + static_cast<std::size_t>(std::atoi(low.c_str() + cl + 15))) break;
        }
    }
    closesocket(s);
    if (all.rfind("HTTP/", 0) != 0) return 0;
    const std::size_t sp = all.find(' ');
    const std::size_t head = all.find("\r\n\r\n");
    body = head == std::string::npos ? std::string() : all.substr(head + 4);
    return sp == std::string::npos ? 0 : std::atoi(all.c_str() + sp + 1);
}

std::string xml_value(const std::string& xml, const std::string& tag, std::size_t from = 0) {
    const std::size_t a = xml.find("<" + tag + ">", from);
    if (a == std::string::npos) return {};
    const std::size_t b = xml.find("</" + tag + ">", a);
    if (b == std::string::npos) return {};
    return xml.substr(a + tag.size() + 2, b - a - tag.size() - 2);
}

// Respuestas SSDP: la direccion de la descripcion de cada router que conteste.
std::vector<std::string> ssdp_search(int wait_ms) {
    std::vector<std::string> out;
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(1900);
    inet_pton(AF_INET, "239.255.255.250", &to.sin_addr);
    if (const char* e = std::getenv("KOFXI_UPNP_SSDP"); e && *e) parse_ep(e, to);
    const sock_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == kNoSock) return out;
    for (const char* st : {"urn:schemas-upnp-org:device:InternetGatewayDevice:1", "urn:schemas-upnp-org:device:InternetGatewayDevice:2"}) {
        const std::string q = std::string("M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: ") +
                              st + "\r\n\r\n";
        sendto(s, q.data(), static_cast<int>(q.size()), 0, reinterpret_cast<const sockaddr*>(&to), sizeof to);
    }
    const auto t0 = Clock::now();
    while (ms_since(t0) < wait_ms && out.size() < 4) {
        if (!wait_readable(s, 50)) continue;
        char buf[2048];
        const int n = static_cast<int>(recv(s, buf, sizeof buf - 1, 0));
        if (n <= 0) continue;
        const std::string r(buf, static_cast<std::size_t>(n));
        std::string low = r;
        for (auto& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        const std::size_t at = low.find("\nlocation:");
        if (at == std::string::npos) continue;
        std::size_t a = at + 10;
        while (a < r.size() && r[a] == ' ') ++a;
        const std::size_t b = r.find('\r', a);
        const std::string loc = r.substr(a, b == std::string::npos ? std::string::npos : b - a);
        bool dup = false;
        for (const auto& x : out) dup = dup || x == loc;
        if (!dup && !loc.empty()) out.push_back(loc);
        if (!out.empty() && ms_since(t0) > 300) break;  // ya hay uno: no hace falta agotar la espera
    }
    closesocket(s);
    return out;
}

// SOAP: devuelve el codigo HTTP; error_code es el de UPnP (718 puerto ocupado, 725 solo aperturas permanentes...).
int soap(const std::string& control_url, const std::string& service, const std::string& action, const std::string& args,
         std::string& body, int& error_code) {
    Url u;
    if (!parse_url(control_url, u)) return 0;
    const std::string xml =
        "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
        "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:" + action + " xmlns:u=\"" + service +
        "\">" + args + "</u:" + action + "></s:Body></s:Envelope>\r\n";
    const std::string req = "POST " + u.path + " HTTP/1.0\r\nHost: " + u.host + ":" + std::to_string(u.port) +
                            "\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \"" + service + "#" + action +
                            "\"\r\nContent-Length: " + std::to_string(xml.size()) + "\r\nConnection: close\r\n\r\n" + xml;
    const int code = http_request(u, req, body, 1500);
    error_code = std::atoi(xml_value(body, "errorCode").c_str());
    return code;
}

bool try_upnp(unsigned short port, const std::string& local_ip, KofxiPortmap& out) {
    for (const std::string& loc : ssdp_search(1000)) {
        Url u;
        if (!parse_url(loc, u)) continue;
        std::string desc;
        if (http_request(u, "GET " + u.path + " HTTP/1.0\r\nHost: " + u.host + ":" + std::to_string(u.port) + "\r\nConnection: close\r\n\r\n",
                         desc, 1500) != 200)
            continue;
        // El servicio que abre puertos: WANIPConnection (o WANPPPConnection en modems ADSL), version 1 o 2.
        std::string service, control;
        for (const char* kind : {"urn:schemas-upnp-org:service:WANIPConnection:", "urn:schemas-upnp-org:service:WANPPPConnection:"}) {
            const std::size_t at = desc.find(kind);
            if (at == std::string::npos) continue;
            const std::size_t end = desc.find('<', at);
            service = desc.substr(at, end == std::string::npos ? std::string::npos : end - at);
            control = xml_value(desc, "controlURL", at);
            if (!control.empty()) break;
        }
        if (control.empty()) continue;
        if (control.rfind("http://", 0) != 0) {
            std::string base = xml_value(desc, "URLBase");
            if (base.rfind("http://", 0) != 0) base = "http://" + u.host + ":" + std::to_string(u.port);
            while (!base.empty() && base.back() == '/') base.pop_back();
            control = base + (control.empty() || control[0] != '/' ? "/" : "") + control;
        }
        const auto add = [&](unsigned short ext, unsigned lease, int& err) {
            std::string body;
            const std::string args = "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(ext) +
                                     "</NewExternalPort><NewProtocol>UDP</NewProtocol><NewInternalPort>" + std::to_string(port) +
                                     "</NewInternalPort><NewInternalClient>" + local_ip +
                                     "</NewInternalClient><NewEnabled>1</NewEnabled><NewPortMappingDescription>KOF XI"
                                     "</NewPortMappingDescription><NewLeaseDuration>" + std::to_string(lease) + "</NewLeaseDuration>";
            return soap(control, service, "AddPortMapping", args, body, err) == 200;
        };
        unsigned short ext = 0;
        // Puerto externo: el mismo; si otro equipo de la casa ya lo tiene (718), los tres siguientes.
        for (unsigned short cand = port; cand < port + 4 && !ext; ++cand) {
            int err = 0;
            if (add(cand, 7200, err)) ext = cand;
            else if (err == 725 && add(cand, 0, err)) ext = cand;  // este router solo acepta aperturas sin vencimiento
            else if (err != 718) break;
        }
        if (!ext) {
            out.detail = "el router respondio por UPnP pero no acepto abrir el puerto";
            continue;
        }
        out.ok = true;
        out.method = "UPnP";
        out.external_port = ext;
        std::string body;
        int err = 0;
        if (soap(control, service, "GetExternalIPAddress", "", body, err) == 200)
            out.external_ip = xml_value(body, "NewExternalIPAddress");
        g_map = Mapping{};
        g_map.kind = 2;
        g_map.control_url = control;
        g_map.service = service;
        g_map.local_port = port;
        g_map.external_port = ext;
        g_map.local_ip = local_ip;
        return true;
    }
    return false;
}

}  // namespace

bool kofxi_portmap_private_ip(const std::string& ip) {
    in_addr a{};
    if (inet_pton(AF_INET, ip.c_str(), &a) != 1) return true;
    const std::uint32_t h = ntohl(a.s_addr);
    return (h >> 24) == 10 || (h >> 20) == 0xAC1 || (h >> 16) == 0xC0A8 || (h >> 22) == (0x64400000u >> 22) ||
           (h >> 16) == 0xA9FE || (h >> 24) == 127 || h == 0;
}

namespace {
// 0.9.22: la sala abre el puerto en un proceso y la partida corre en otro (el juego se relanza). Lo necesario
// para quitar la apertura viaja en la variable de entorno KOFXI_PORTMAP_STATE, que el proceso nuevo hereda.
void put_state(const std::string& v) {
#ifdef _WIN32
    _putenv_s("KOFXI_PORTMAP_STATE", v.c_str());
#else
    if (v.empty()) unsetenv("KOFXI_PORTMAP_STATE");
    else setenv("KOFXI_PORTMAP_STATE", v.c_str(), 1);
#endif
}

void save_state() {
    std::string v;
    if (g_map.kind == 1) {
        char ip[32] = {};
        inet_ntop(AF_INET, &g_map.gw.sin_addr, ip, sizeof ip);
        v = "1|" + std::string(ip) + ":" + std::to_string(ntohs(g_map.gw.sin_port)) + "|" + std::to_string(g_map.local_port);
    } else if (g_map.kind == 2) {
        v = "2|" + g_map.control_url + "|" + g_map.service + "|" + std::to_string(g_map.external_port);
    }
    put_state(v);
}

void load_state() {
    const char* e = std::getenv("KOFXI_PORTMAP_STATE");
    if (!e || !*e) return;
    std::vector<std::string> f;
    std::string cur;
    for (const char* p = e;; ++p) {
        if (*p == '|' || !*p) { f.push_back(cur); cur.clear(); if (!*p) break; }
        else cur += *p;
    }
    if (f.size() == 3 && f[0] == "1" && parse_ep(f[1], g_map.gw)) {
        g_map.kind = 1;
        g_map.local_port = static_cast<unsigned short>(std::atoi(f[2].c_str()));
    } else if (f.size() == 4 && f[0] == "2") {
        g_map.kind = 2;
        g_map.control_url = f[1];
        g_map.service = f[2];
        g_map.external_port = static_cast<unsigned short>(std::atoi(f[3].c_str()));
    }
}

}  // namespace

KofxiPortmap kofxi_portmap_open(unsigned short local_port, const std::string& local_ip) {
    KofxiPortmap out;
    net_init();
    kofxi_portmap_close();
    if (try_natpmp(local_port, local_ip, out) || try_upnp(local_port, local_ip, out)) {
        save_state();
        out.detail = "puerto UDP " + std::to_string(out.external_port) + " abierto en el router por " + out.method +
                     (out.external_ip.empty() ? std::string() : " (direccion externa del router " + out.external_ip + ")");
        return out;
    }
    if (out.detail.empty()) out.detail = "el router no respondio a NAT-PMP ni a UPnP (apagados o no los tiene)";
    return out;
}

void kofxi_portmap_close() {
    net_init();
    if (g_map.kind == 0) load_state();
    put_state("");
    if (g_map.kind == 1) {
        unsigned short ext = 0;
        natpmp_map(g_map.gw, g_map.local_port, 0, ext);  // duracion 0: quitar
    } else if (g_map.kind == 2) {
        std::string body;
        int err = 0;
        soap(g_map.control_url, g_map.service, "DeletePortMapping",
             "<NewRemoteHost></NewRemoteHost><NewExternalPort>" + std::to_string(g_map.external_port) +
                 "</NewExternalPort><NewProtocol>UDP</NewProtocol>",
             body, err);
    }
    g_map = Mapping{};
}
