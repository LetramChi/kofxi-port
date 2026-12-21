#include "kofxi_replay.h"
#include "kofxi_restart.h"
#include "kofxi_crash.h"

// 0.9.28: en la compilacion de medicion (KOFXI_PGO_GEN) el perfil se escribe antes de relanzar.
#ifdef KOFXI_PGO_GEN
extern "C" int __llvm_profile_write_file(void);
[[maybe_unused]] static void kofxi_pgo_write() { __llvm_profile_write_file(); }
#else
[[maybe_unused]] static void kofxi_pgo_write() {}
#endif

#include <cstdio>
#include <cstdlib>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <process.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#ifndef _WIN32
#include <filesystem>
#endif
#ifdef __APPLE__
#include <mach-o/dyld.h>

#endif

namespace kofxi {
namespace {
std::vector<std::string> g_command;
std::function<void()> g_before_restart;
constexpr int kMaxRestarts = 10;
bool g_pending = false;
int g_quick_restarts = 0;

int restart_count() {
    const char* v = std::getenv("KOFXI_RESTART_COUNT");
    return v ? std::atoi(v) : 0;
}

void set_restart_count(int n) {
#ifdef _WIN32
    _putenv_s("KOFXI_RESTART_COUNT", std::to_string(n).c_str());
#else
    ::setenv("KOFXI_RESTART_COUNT", std::to_string(n).c_str(), 1);
#endif
}
}

void remember_command_line(int argc, char** argv) {
    g_command.clear();
    for (int i = 0; i < argc; ++i)
        if (argv[i]) g_command.emplace_back(argv[i]);
#ifndef _WIN32
    // El arranque cambia de carpeta: argv[0] relativo dejaria de servir para relanzar.
#ifdef __APPLE__
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    if (_NSGetExecutablePath(path.data(), &size) != 0) return;
#else
    const std::string path = "/proc/self/exe";
#endif
    std::error_code ec;
    const auto full = std::filesystem::canonical(path.c_str(), ec);
    // Solo si argv[0] ya apunta a este mismo ejecutable (ruta relativa): si no, por ejemplo un nombre
    // que se busca en PATH o un argv[0] ficticio de una prueba, se relanzaria otro programa (o el
    // binario de pruebas en bucle).
    if (!ec && !g_command.empty() && std::filesystem::equivalent(g_command.front(), full, ec) && !ec)
        g_command.front() = full.string();
#endif
}

const std::vector<std::string>& restart_command() { return g_command; }

std::string quote_windows_arg(const std::string& arg) {
    if (!arg.empty() && arg.find_first_of(" \t\"") == std::string::npos) return arg;
    std::string out = "\"";
    std::size_t backslashes = 0;
    for (const char c : arg) {
        if (c == '\\') {
            ++backslashes;
        } else if (c == '"') {
            out.append(backslashes * 2 + 1, '\\');
            out += '"';
            backslashes = 0;
        } else {
            out.append(backslashes, '\\');
            backslashes = 0;
            out += c;
        }
    }
    out.append(backslashes * 2, '\\');
    out += '"';
    return out;
}

void set_before_restart(std::function<void()> hook) { g_before_restart = std::move(hook); }

bool restart_game(unsigned long long session_frames) {
    if (std::getenv("KOFXI_RESTART_EXEC")) return restart_process();
    g_quick_restarts = session_frames < 600ull ? g_quick_restarts + 1 : 1;
    if (g_quick_restarts > kMaxRestarts) {
        std::fprintf(stderr, "kofxi restart: %d reinicios seguidos con sesiones muy cortas; no se reinicia otra vez\n",
                     kMaxRestarts);
        g_quick_restarts = 0;
        return false;
    }
    if (g_before_restart) g_before_restart();
    g_pending = true;
    throw RestartRequested{};
}

bool take_restart_request() {
    const bool pending = g_pending;
    g_pending = false;
    return pending;
}

bool restart_process() {
    if (g_command.empty()) return false;
    if (restart_count() >= kMaxRestarts) {
        std::fprintf(stderr, "kofxi restart: %d reinicios seguidos; no se relanza otra vez\n", restart_count());
        return false;
    }
    if (g_before_restart) g_before_restart();
    kofxi_replay_shutdown(5000);  // fase 11: termina de escribir la ultima repeticion antes de relanzar
    set_restart_count(restart_count() + 1);
    std::fflush(stdout);
    std::fflush(stderr);
#ifdef _WIN32
    // Proceso nuevo SIN heredar handles: con _execv el hijo heredaba el socket UDP de la partida en
    // red (GekkoNet) y el puerto 7000 quedaba tomado, asi que el siguiente NETPLAY fallaba con "no se
    // pudo abrir el puerto UDP 7000" (ronda 9.1a). El entorno (KOFXI_NET...) si pasa.
    std::string line;
    for (const auto& arg : g_command) line += (line.empty() ? "" : " ") + quote_windows_arg(arg);
    auto widen = [](const std::string& t) {
        std::wstring w(static_cast<std::size_t>(MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, nullptr, 0)), L'\0');
        if (!w.empty()) MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, w.data(), static_cast<int>(w.size()));
        if (!w.empty() && w.back() == L'\0') w.pop_back();
        return w;
    };
    // El ejecutable de este proceso (argv[0] puede venir sin ruta).
    wchar_t self[MAX_PATH * 2] = {};
    const DWORD self_n = GetModuleFileNameW(nullptr, self, MAX_PATH * 2);
    const std::wstring app = self_n ? std::wstring(self, self_n) : widen(g_command.front());
    std::wstring cmd = widen(line);
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(app.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        std::fflush(nullptr);
        kofxi_pgo_write();
        ExitProcess(0);
    }
    std::fprintf(stderr, "kofxi restart: CreateProcess fallo (%lu); se intenta con _execv\n", GetLastError());
    std::vector<std::string> quoted;
    for (const auto& arg : g_command) quoted.push_back(quote_windows_arg(arg));
    std::vector<const char*> argv;
    for (const auto& arg : quoted) argv.push_back(arg.c_str());
    argv.push_back(nullptr);
    _execv(g_command.front().c_str(), argv.data());
#else
    std::vector<char*> argv;
    for (auto& arg : g_command) argv.push_back(arg.data());
    argv.push_back(nullptr);
    // exec conserva los descriptores abiertos: el puerto UDP de la sesion quedaria ocupado en el
    // proceso nuevo y no se podria volver a jugar en red. Se cierran los sockets al ejecutar, y solo
    // ellos (0.9.18): el AppImage monta el juego con un proceso aparte que lo sirve mientras siga
    // abierto un pipe heredado de este; si se cerraba tambien, el montaje desaparecia tras el relanzamiento
    // y la primera pagina de codigo que faltaba en memoria daba SIGBUS (Steam Deck, al empezar en red).
    kofxi::log_finish();  // 0.9.19: con terminal, lo pendiente del log sale antes y la terminal vuelve a 1 y 2
    for (int fd = 3, last = static_cast<int>(::sysconf(_SC_OPEN_MAX)); fd < last && fd < 4096; ++fd) {
        struct stat st {};
        if (::fstat(fd, &st) == 0 && S_ISSOCK(st.st_mode)) ::fcntl(fd, F_SETFD, FD_CLOEXEC);
    }
    // 0.9.26: tras actualizar el AppImage se abre el archivo nuevo (su arranque monta la version nueva); el
    // programa de g_command esta dentro del montaje viejo.
    if (const char* app = std::getenv("KOFXI_RESTART_APPIMAGE"); app && *app) {
        static std::string target;
        target = app;
        ::unsetenv("KOFXI_RESTART_APPIMAGE");
        argv[0] = target.data();
        execv(target.c_str(), argv.data());
        std::perror("kofxi restart (AppImage)");
    }
    execvp(g_command.front().c_str(), argv.data());
#endif
    std::perror("kofxi restart");
    return false;
}

void hand_over_to_kofxi_exe() {
#ifdef _WIN32
    wchar_t self[MAX_PATH * 2] = {};
    const DWORD n = GetModuleFileNameW(nullptr, self, MAX_PATH * 2);
    if (!n || n >= MAX_PATH * 2) return;
    std::wstring path(self, n);
    const std::size_t slash = path.find_last_of(L"\\/");
    const std::wstring dir = slash == std::wstring::npos ? std::wstring() : path.substr(0, slash + 1);
    const std::wstring name = slash == std::wstring::npos ? path : path.substr(slash + 1);
    if (_wcsicmp(name.c_str(), L"kofxi_boot.exe") != 0) return;
    const std::wstring target = dir + L"KOFXI.exe";
    if (GetFileAttributesW(target.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    // La linea de ordenes de este proceso, con el programa cambiado por KOFXI.exe.
    std::wstring cmd = L"\"" + target + L"\"";
    const wchar_t* rest = GetCommandLineW();
    if (rest) {  // saltar el primer argumento (entre comillas o hasta el primer espacio)
        if (*rest == L'"') {
            ++rest;
            while (*rest && *rest != L'"') ++rest;
            if (*rest) ++rest;
        } else {
            while (*rest && *rest != L' ' && *rest != L'\t') ++rest;
        }
        cmd += rest;
    }
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(target.c_str(), cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        std::fprintf(stderr, "kofxi: kofxi_boot.exe ya no se usa; se abre KOFXI.exe\n");
        std::fflush(nullptr);
        kofxi_pgo_write();
        ExitProcess(0);
    }
#endif
}

}  // namespace kofxi
