// Adaptador UDP de GekkoNet con IPv4 e IPv6 (fase 10.2).
//
// El adaptador que trae GekkoNet abre solo IPv4 y separa la direccion en el primer ':', asi que no
// sirve para IPv6. Este abre dos sockets en el mismo puerto: uno IPv4 y otro solo IPv6 (sin
// direcciones IPv4 mapeadas, para que una misma maquina tenga siempre el mismo texto de direccion).
// Se envia por el que corresponda a la direccion del rival y se recibe de los dos.
//
// El texto de cada direccion recibida tiene que ser identico al de "peer=" (GekkoNet compara el
// texto): los dos lados lo escriben con inet_ntop, en la forma "IP:PUERTO" o "[IPv6]:PUERTO".
#include "kofxi_udp.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using usock_t = SOCKET;
static constexpr usock_t kNoSock = INVALID_SOCKET;
static void uclose(usock_t s) { closesocket(s); }
static void set_nonblocking(usock_t s) {
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
}
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using usock_t = int;
static constexpr usock_t kNoSock = -1;
static void uclose(usock_t s) { close(s); }
static void set_nonblocking(usock_t s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif

namespace {

usock_t g_s4 = kNoSock, g_s6 = kNoSock;
std::vector<GekkoNetResult*> g_results;
char g_buf[65536];

usock_t open_one(int family, unsigned short port) {
    usock_t s = socket(family, SOCK_DGRAM, IPPROTO_UDP);
    if (s == kNoSock) return kNoSock;
#ifdef _WIN32
    SetHandleInformation(reinterpret_cast<HANDLE>(s), HANDLE_FLAG_INHERIT, 0);
    // Sin esto, un envio que rebota (ICMP) hace fallar la siguiente lectura con WSAECONNRESET.
    BOOL off = FALSE;
    DWORD ret = 0;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof off, nullptr, 0, &ret, nullptr, nullptr);
#endif
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof yes);
    int big = 1 << 20;
    setsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&big), sizeof big);
    int rc;
    if (family == AF_INET6) {
        setsockopt(s, IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&yes), sizeof yes);
        sockaddr_in6 a{};
        a.sin6_family = AF_INET6;
        a.sin6_addr = in6addr_any;
        a.sin6_port = htons(port);
        rc = bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a);
    } else {
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons(port);
        rc = bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a);
    }
    if (rc != 0) {
        uclose(s);
        return kNoSock;
    }
    set_nonblocking(s);
    return s;
}

// "1.2.3.4:7000" o "[v6]:7000" -> direccion. Solo numeros: no se consulta ningun nombre.
bool parse(const char* text, unsigned size, sockaddr_storage& out, socklen_t& len) {
    const std::string t(text, size);
    out = sockaddr_storage{};
    if (!t.empty() && t[0] == '[') {
        const auto close_br = t.find(']');
        if (close_br == std::string::npos || close_br + 2 > t.size() || t[close_br + 1] != ':') return false;
        auto* a = reinterpret_cast<sockaddr_in6*>(&out);
        a->sin6_family = AF_INET6;
        if (inet_pton(AF_INET6, t.substr(1, close_br - 1).c_str(), &a->sin6_addr) != 1) return false;
        a->sin6_port = htons(static_cast<unsigned short>(std::atoi(t.c_str() + close_br + 2)));
        len = sizeof(sockaddr_in6);
        return true;
    }
    const auto colon = t.rfind(':');
    if (colon == std::string::npos) return false;
    auto* a = reinterpret_cast<sockaddr_in*>(&out);
    a->sin_family = AF_INET;
    if (inet_pton(AF_INET, t.substr(0, colon).c_str(), &a->sin_addr) != 1) return false;
    a->sin_port = htons(static_cast<unsigned short>(std::atoi(t.c_str() + colon + 1)));
    len = sizeof(sockaddr_in);
    return true;
}

std::string text_of(const sockaddr_storage& ss) {
    char ip[64] = {};
    if (ss.ss_family == AF_INET6) {
        const auto* a = reinterpret_cast<const sockaddr_in6*>(&ss);
        inet_ntop(AF_INET6, &a->sin6_addr, ip, sizeof ip);
        return "[" + std::string(ip) + "]:" + std::to_string(ntohs(a->sin6_port));
    }
    const auto* a = reinterpret_cast<const sockaddr_in*>(&ss);
    inet_ntop(AF_INET, &a->sin_addr, ip, sizeof ip);
    return std::string(ip) + ":" + std::to_string(ntohs(a->sin_port));
}

void udp_send(GekkoNetAddress* addr, const char* data, int length) {
    sockaddr_storage to{};
    socklen_t len = 0;
    if (!parse(static_cast<const char*>(addr->data), addr->size, to, len)) return;
    const usock_t s = to.ss_family == AF_INET6 ? g_s6 : g_s4;
    if (s == kNoSock) return;
    sendto(s, data, length, 0, reinterpret_cast<const sockaddr*>(&to), len);
}

void drain(usock_t s) {
    if (s == kNoSock) return;
    for (;;) {
        sockaddr_storage from{};
        socklen_t fl = sizeof from;
        const auto n = recvfrom(s, g_buf, sizeof g_buf, 0, reinterpret_cast<sockaddr*>(&from), &fl);
        if (n < 0) {
#ifdef _WIN32
            if (WSAGetLastError() == WSAECONNRESET) continue;
#endif
            break;
        }
        const std::string text = text_of(from);
        auto* res = static_cast<GekkoNetResult*>(std::malloc(sizeof(GekkoNetResult)));
        res->addr.size = static_cast<unsigned>(text.size());
        res->addr.data = std::malloc(text.size());
        std::memcpy(res->addr.data, text.data(), text.size());
        res->data_len = static_cast<unsigned>(n);
        res->data = std::malloc(static_cast<std::size_t>(n) ? static_cast<std::size_t>(n) : 1);
        std::memcpy(res->data, g_buf, static_cast<std::size_t>(n));
        g_results.push_back(res);
    }
}

GekkoNetResult** udp_receive(int* length) {
    g_results.clear();
    drain(g_s4);
    drain(g_s6);
    *length = static_cast<int>(g_results.size());
    return g_results.data();
}

void udp_free(void* p) { std::free(p); }

GekkoNetAdapter g_adapter{udp_send, udp_receive, udp_free};

}  // namespace

void kofxi_udp_close() {
    if (g_s4 != kNoSock) uclose(g_s4);
    if (g_s6 != kNoSock) uclose(g_s6);
    g_s4 = g_s6 = kNoSock;
}

GekkoNetAdapter* kofxi_udp_adapter(unsigned short port) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    if (g_s4 != kNoSock) uclose(g_s4);
    if (g_s6 != kNoSock) uclose(g_s6);
    g_s4 = open_one(AF_INET, port);
    if (g_s4 == kNoSock) return nullptr;
    g_s6 = open_one(AF_INET6, port);  // sin IPv6 en este PC: solo IPv4
    return &g_adapter;
}
