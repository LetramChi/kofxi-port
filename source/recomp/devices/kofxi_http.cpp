// Peticiones HTTP(S) al servidor de partidas por internet (fase 10.2).
//
// Windows: WinHTTP (viene con el sistema, usa los certificados y el proxy de Windows).
// Otros sistemas: solo "http://" con sockets, suficiente para probar contra un servidor local
// (npx wrangler dev). Para HTTPS en macOS hay que implementar esta funcion con NSURLSession o
// libcurl: el resto del juego no depende de como se haga.
#include "kofxi_http.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#else
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

std::string kofxi_http_escape(const std::string& v) {
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : v) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~') {
            out += static_cast<char>(c);
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 15];
        }
    }
    return out;
}

#ifdef _WIN32

namespace {

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

std::string win_error(const char* what, DWORD code) {
    char t[160];
    const char* why = code == ERROR_WINHTTP_TIMEOUT                ? "tiempo agotado"
                      : code == ERROR_WINHTTP_NAME_NOT_RESOLVED    ? "no se encontro el servidor (sin internet?)"
                      : code == ERROR_WINHTTP_CANNOT_CONNECT       ? "no se pudo conectar"
                      : code == ERROR_WINHTTP_CONNECTION_ERROR     ? "conexion cortada"
                      : code == ERROR_WINHTTP_SECURE_FAILURE       ? "fallo la conexion segura (revisa la fecha del PC)"
                                                                   : nullptr;
    if (why) std::snprintf(t, sizeof t, "%s: %s", what, why);
    else std::snprintf(t, sizeof t, "%s: error %lu", what, static_cast<unsigned long>(code));
    return t;
}

struct Handle {
    HINTERNET h = nullptr;
    explicit Handle(HINTERNET x) : h(x) {}
    ~Handle() {
        if (h) WinHttpCloseHandle(h);
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
};

}  // namespace

namespace {
bool http_core(const char* method, const std::string& url, const std::string& form, KofxiHttpResult& out,
               int timeout_ms, std::size_t cap, const KofxiHttpProgress* progress) {
    out = KofxiHttpResult{};
    const std::wstring wurl = widen(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof uc;
    wchar_t host[256] = {}, path[2048] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 1024;
    wchar_t extra[1024] = {};
    uc.lpszExtraInfo = extra;
    uc.dwExtraInfoLength = 1024;
    if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) {
        out.error = "direccion del servidor no valida";
        return false;
    }
    // Una sesion para todo el programa: WinHTTP reutiliza las conexiones abiertas (menos espera).
    static HINTERNET session = WinHttpOpen(L"kofxi/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                                           WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        out.error = win_error("WinHTTP", GetLastError());
        return false;
    }
    Handle conn(WinHttpConnect(session, host, uc.nPort, 0));
    if (!conn.h) {
        out.error = win_error("conectar", GetLastError());
        return false;
    }
    const std::wstring wpath = std::wstring(path) + extra;
    const bool secure = uc.nScheme == INTERNET_SCHEME_HTTPS;
    Handle req(WinHttpOpenRequest(conn.h, widen(method).c_str(), wpath.c_str(), nullptr, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0));
    if (!req.h) {
        out.error = win_error("peticion", GetLastError());
        return false;
    }
    WinHttpSetTimeouts(req.h, timeout_ms, timeout_ms, timeout_ms, timeout_ms);
    const wchar_t* headers = form.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS
                                          : L"Content-Type: application/x-www-form-urlencoded\r\n";
    if (!WinHttpSendRequest(req.h, headers, form.empty() ? 0 : static_cast<DWORD>(-1L),
                            form.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(form.data()),
                            static_cast<DWORD>(form.size()), static_cast<DWORD>(form.size()), 0) ||
        !WinHttpReceiveResponse(req.h, nullptr)) {
        out.error = win_error("servidor", GetLastError());
        return false;
    }
    DWORD status = 0, len = sizeof status;
    WinHttpQueryHeaders(req.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &len, WINHTTP_NO_HEADER_INDEX);
    out.status = static_cast<int>(status);
    DWORD total = 0;
    len = sizeof total;
    if (!WinHttpQueryHeaders(req.h, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &total, &len, WINHTTP_NO_HEADER_INDEX))
        total = 0;
    if (total && total <= cap) out.body.reserve(total);
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(req.h, &avail)) {
            out.error = win_error("descarga", GetLastError());
            return false;  // se corto a mitad
        }
        if (avail == 0) break;
        const std::size_t at = out.body.size();
        out.body.resize(at + avail);
        DWORD got = 0;
        if (!WinHttpReadData(req.h, out.body.data() + at, avail, &got)) {
            out.error = win_error("descarga", GetLastError());
            return false;
        }
        out.body.resize(at + got);
        if (progress && *progress) (*progress)(out.body.size(), total);
        if (out.body.size() > cap) {
            if (progress) {  // descarga de archivo: pasarse del tope es un error, no se corta en silencio
                out.error = "el archivo es mas grande de lo esperado";
                return false;
            }
            break;
        }
    }
    if (progress && total && out.body.size() != total) {
        out.error = "descarga incompleta";
        return false;
    }
    return true;
}
}  // namespace

bool kofxi_http(const char* method, const std::string& url, const std::string& form, KofxiHttpResult& out,
                int timeout_ms) {
    return http_core(method, url, form, out, timeout_ms, 65536, nullptr);
}

bool kofxi_http_download(const std::string& url, KofxiHttpResult& out, std::size_t max_bytes,
                         const KofxiHttpProgress& progress, int timeout_ms) {
    return http_core("GET", url, "", out, timeout_ms, max_bytes, &progress);
}

#else

bool kofxi_http_download(const std::string&, KofxiHttpResult& out, std::size_t, const KofxiHttpProgress&, int) {
    out = KofxiHttpResult{};
    out.error = "las descargas solo estan implementadas en Windows";
    return false;
}

// Solo http:// (servidor local de pruebas). macOS: reemplazar por NSURLSession o libcurl para HTTPS.
bool kofxi_http(const char* method, const std::string& url, const std::string& form, KofxiHttpResult& out,
                int timeout_ms) {
    out = KofxiHttpResult{};
    if (url.rfind("http://", 0) != 0) {
        out.error = "HTTPS no implementado en este sistema (ver kofxi_http.cpp)";
        return false;
    }
    const std::string rest = url.substr(7);
    const auto slash = rest.find('/');
    const std::string hostport = rest.substr(0, slash);
    const std::string path = slash == std::string::npos ? "/" : rest.substr(slash);
    const auto colon = hostport.rfind(':');
    const std::string host = colon == std::string::npos ? hostport : hostport.substr(0, colon);
    const std::string port = colon == std::string::npos ? "80" : hostport.substr(colon + 1);
    addrinfo hints{}, *res = nullptr;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &res) != 0 || !res) {
        out.error = "no se encontro el servidor";
        return false;
    }
    const int s = socket(res->ai_family, SOCK_STREAM, 0);
    timeval tv{timeout_ms / 1000, (timeout_ms % 1000) * 1000};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    const bool ok = s >= 0 && connect(s, res->ai_addr, res->ai_addrlen) == 0;
    freeaddrinfo(res);
    if (!ok) {
        if (s >= 0) close(s);
        out.error = "no se pudo conectar";
        return false;
    }
    std::string req = std::string(method) + " " + path + " HTTP/1.0\r\nHost: " + hostport + "\r\n";
    if (!form.empty())
        req += "Content-Type: application/x-www-form-urlencoded\r\nContent-Length: " + std::to_string(form.size()) +
               "\r\n";
    req += "\r\n" + form;
    send(s, req.data(), req.size(), 0);
    std::string all;
    char buf[4096];
    for (;;) {
        const auto n = recv(s, buf, sizeof buf, 0);
        if (n <= 0) break;
        all.append(buf, static_cast<std::size_t>(n));
    }
    close(s);
    const auto sp = all.find(' ');
    const auto hdr_end = all.find("\r\n\r\n");
    if (sp == std::string::npos || hdr_end == std::string::npos) {
        out.error = "respuesta no valida";
        return false;
    }
    out.status = std::atoi(all.c_str() + sp + 1);
    out.body = all.substr(hdr_end + 4);
    return true;
}

#endif
