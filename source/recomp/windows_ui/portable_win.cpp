#include "portable_win.h"
#include "player_display.h"
#include "portable_profile.h"
#include "../devices/kofxi_net_lobby.h"
#include "../devices/kofxi_net_saves.h"
#include "../devices/kofxi_portmap.h"
#include "../devices/kofxi_prepare.h"
#include "../devices/kofxi_crash.h"

#ifdef _WIN32
#include "kofxi_default_toml.h"
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#include <fcntl.h>
#include <io.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

namespace kofxi::desktop {
namespace fs = std::filesystem;
namespace {
#ifdef _WIN32
fs::path kit_root() {
    std::vector<wchar_t> path(512);
    for (;;) {
        const auto n = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (!n) return {};
        if (n < path.size()) {
            const fs::path dir = fs::path(std::wstring(path.data(), n)).parent_path();
            // Phase 8 installed the binary in bin/. A kit named bin may also be a real root.
            if (CompareStringOrdinal(dir.filename().c_str(), -1, L"bin", -1, TRUE) == CSTR_EQUAL) {
                const auto config = fs::path(L"config") / L"kofxi.toml";
                if (!fs::is_regular_file(dir / config) && fs::is_regular_file(dir.parent_path() / config))
                    return dir.parent_path();
            }
            return dir;
        }
        path.resize(path.size() * 2);
    }
}
bool redirected(HANDLE handle) {
    const auto type = GetFileType(handle);
    return type == FILE_TYPE_PIPE || type == FILE_TYPE_DISK;
}
void connect_stream(FILE* stream, int fd, HANDLE inherited, bool console, const wchar_t* log) {
    if (redirected(inherited)) {
        HANDLE copy = INVALID_HANDLE_VALUE;
        if (DuplicateHandle(GetCurrentProcess(), inherited, GetCurrentProcess(), &copy, 0, FALSE,
                            DUPLICATE_SAME_ACCESS)) {
            if (_fileno(stream) != fd) _wfreopen(L"NUL", L"w", stream);
            const int source = _open_osfhandle(reinterpret_cast<intptr_t>(copy), _O_WRONLY | _O_TEXT);
            if (source >= 0) {
                if (source != fd) { _dup2(source, fd); _close(source); }
            } else CloseHandle(copy);
        }
    } else if (console) {
        _wfreopen(L"CONOUT$", L"w", stream);
    } else if (log) {
        _wfreopen(log, L"a", stream);
    }
    std::setvbuf(stream, nullptr, _IONBF, 0);
}
void configure_console(bool show, bool portable) {
    const auto out = GetStdHandle(STD_OUTPUT_HANDLE), err = GetStdHandle(STD_ERROR_HANDLE);
    if (show && !GetConsoleCP() && !AttachConsole(ATTACH_PARENT_PROCESS)) AllocConsole();
    const bool attached = GetConsoleCP() != 0;
    const wchar_t* log = portable ? L"logs\\startup.log" : nullptr;
    // Un proceso relanzado (red, salir de la red) sigue escribiendo a continuacion del anterior.
    const char* restarts = std::getenv("KOFXI_RESTART_COUNT");
    const bool relaunched = restarts && std::atoi(restarts) > 0;
    if (log && !relaunched && (!redirected(out) || !redirected(err)) && !attached) {
        // 9.9b: el de la vez anterior queda como startup-anterior.log (abrir el juego otra vez, por
        // ejemplo para verificar repeticiones, ya no borra el log de la sesion que se jugo).
        MoveFileExW(log, L"logs\\startup-anterior.log", MOVEFILE_REPLACE_EXISTING);
        if (FILE* f = _wfopen(log, L"w")) std::fclose(f);
    }
    connect_stream(stdout, 1, out, show && attached, log);
    connect_stream(stderr, 2, err, show && attached, log);
    std::fprintf(stderr, "kofxi desktop: console_requested=%u console_attached=%u\n",
                 unsigned(show), unsigned(attached));
}
std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

// Ventanita de progreso de la preparacion: un texto, sin botones. Se repinta entre chip y chip.
struct PrepareWindow {
    HWND wnd = nullptr, label = nullptr;
    PrepareWindow() {
        WNDCLASSW wc{};
        wc.lpfnWndProc = DefWindowProcW;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32514))  /* IDC_WAIT */;
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = L"KofxiPrepare";
        RegisterClassW(&wc);
        const int w = 460, h = 130;
        const int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2, y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
        wnd = CreateWindowExW(WS_EX_TOPMOST, wc.lpszClassName, L"KOF XI - Preparing the game",
                              WS_POPUP | WS_CAPTION | WS_VISIBLE, x, y, w, h, nullptr, nullptr, wc.hInstance, nullptr);
        label = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER, 10, 22, w - 20, 60, wnd,
                                nullptr, wc.hInstance, nullptr);
        SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
        pump();
    }
    ~PrepareWindow() { if (wnd) DestroyWindow(wnd); pump(); }
    void set(const std::string& text) { SetWindowTextW(label, widen(text).c_str()); pump(); }
    static void pump() {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
    }
};

// Primera vez (fase 10.5): el propio EXE prepara el juego desde la ROM del jugador, sin Python.
// Busca kofxi.zip en roms\ o junto al EXE (o el que se arrastro sobre el EXE); si no esta, lo pide.
bool first_time_preparation(std::vector<std::string>& args) {
    const fs::path root = fs::current_path();
    fs::path rom;
    for (std::size_t i = 1; i < args.size(); ++i) {
        fs::path p(args[i]);
        std::string ext = p.extension().string();
        for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if ((ext == ".zip" || ext == ".fmem1") && fs::is_regular_file(p)) {
            rom = p;
            args.erase(args.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    if (rom.empty()) rom = kofxi_prepare_find_rom(root);
    if (rom.empty() &&
        MessageBoxW(nullptr,
                    widen("First time: the game has to be prepared from your KOF XI ROM "
                          "(kofxi.zip, the Atomiswave set).\n\n"
                          "Choose the file in the next window. It takes a few seconds and is only done once.\n\n"
                          "You can also put kofxi.zip in the roms folder, next to the game.").c_str(),
                    L"KOF XI", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK)
        return false;
    // Si el archivo elegido no sirve, se puede elegir otro sin cerrar el juego.
    for (;;) {
    if (rom.empty()) {
        wchar_t file[1024] = L"kofxi.zip";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = L"KOF XI ROM (kofxi.zip)\0*.zip;*.fmem1\0All files\0*.*\0";
        ofn.lpstrFile = file;
        ofn.nMaxFile = 1024;
        ofn.lpstrTitle = L"Select kofxi.zip";
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&ofn)) return false;
        rom = fs::path(file);
    }
    {
        const auto u = rom.u8string();
        std::fprintf(stderr, "preparacion: desde %s\n", std::string(u.begin(), u.end()).c_str());
    }
    std::vector<std::string> log;
    std::string error;
    bool ok = false;
    const auto started = std::chrono::steady_clock::now();
    {
        PrepareWindow window;
        {
            const auto u = rom.filename().u8string();
            window.set("Preparing from " + std::string(u.begin(), u.end()) + "...");
        }
        ok = kofxi_prepare(rom, root, error, &log, [&](int step, int total, const std::string& line) {
            window.set(line + "\n\n" + std::to_string(step) + " of " + std::to_string(total));
        });
    }
    for (const auto& l : log) std::fprintf(stderr, "preparacion: %s\n", l.c_str());
    std::fprintf(stderr, "preparacion: %.1f s\n",
                 std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count());
    if (ok) return true;
    std::fprintf(stderr, "preparacion: ERROR %s\n", error.c_str());
    const std::string text = "The game could not be prepared.\n\n" + error +
                             "\n\nIt needs kofxi.zip, the Atomiswave set used by Flycast and MAME."
                             "\n\nDo you want to choose another file?";
    if (MessageBoxW(nullptr, widen(text).c_str(), L"KOF XI", MB_YESNO | MB_ICONWARNING) != IDYES) return false;
    rom.clear();
    log.clear();
    }
}
void put_env(const char* key, const char* value) { _putenv_s(key, value); }
#else
// macOS y Linux: la carpeta del juego es la del ejecutable, o la que diga KOFXI_ROOT.
fs::path kit_root() {
    if (const char* root = std::getenv("KOFXI_ROOT"); root && *root) return fs::path(root);
#ifdef __APPLE__
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    if (_NSGetExecutablePath(path.data(), &size) != 0) return {};
#else
    const std::string path = "/proc/self/exe";
#endif
    std::error_code ec;
    const auto full = fs::canonical(path.c_str(), ec);
    return ec ? fs::path{} : full.parent_path();
}
// La salida va a la terminal (o a donde la redirija quien lanza el juego). 0.9.19: al jugar (sin --config) queda
// tambien en logs/startup.log, como en Windows; el anterior pasa a startup-anterior.log y un proceso relanzado por
// la red sigue en el mismo archivo. Si el juego se cae, logs/crash.txt.
void configure_console(bool, bool portable) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    if (!portable) return;
    const char* restarts = std::getenv("KOFXI_RESTART_COUNT");
    kofxi::log_start(restarts && std::atoi(restarts) > 0);
    kofxi::crash_install("logs");
}
void put_env(const char* key, const char* value) { ::setenv(key, value, 1); }
#endif
} // namespace

bool prepare_windows_launch(std::vector<std::string>& args) {
    auto has = [&](const std::string& key) { return std::find(args.begin()+1,args.end(),key) != args.end(); };
    const auto option = std::find(args.begin()+1,args.end(),"--config");
    const bool help = has("--help") || has("-h");
    const bool portable = option == args.end() && !help;
    fs::path config;
    if (portable) {
        std::error_code ec;
        const auto root = kit_root();
        if (root.empty()) return false;
        fs::current_path(root,ec);
        if (ec) return false;
        fs::create_directories("logs",ec);
        if (ec) return false;
        config = fs::path("config") / "kofxi.toml";
    } else if (option != args.end() && option+1 != args.end()) config = *(option+1);
    bool show = help || (!config.empty() && read_display(config).show_console);
    for (const auto& arg : args) {
        if (arg == "--console") show = true;
        if (arg == "--no-console") show = false;
    }
    configure_console(show, portable);
    std::erase(args, "--console");
    std::erase(args, "--no-console");
    if (!portable) return true;
#ifdef _WIN32
    if (!fs::is_regular_file("config/kofxi.toml")) {
        // Solo son ajustes: si se borro, se vuelve a crear con los valores de fabrica (fase 10.5).
        std::error_code ec;
        fs::create_directories("config", ec);
        std::FILE* f = std::fopen("config/kofxi.toml", "wb");
        const bool ok = f && std::fwrite(kKofxiDefaultToml, 1, sizeof(kKofxiDefaultToml) - 1, f) ==
                                 sizeof(kKofxiDefaultToml) - 1;
        if (f) std::fclose(f);
        if (!ok) {
            std::fprintf(stderr, "No se pudo crear config/kofxi.toml.\n");
            MessageBoxW(nullptr,
                        L"Could not create config\\kofxi.toml. Check that the game folder is not read-only "
                        L"(for example, Program Files).",
                        L"KOF XI", MB_OK | MB_ICONERROR);
            return false;
        }
        std::fprintf(stderr, "config/kofxi.toml no estaba: creado con los valores de fabrica\n");
    }
    if (kofxi_prepare_needed(fs::current_path()) && !first_time_preparation(args)) return false;
#else
    // macOS y Linux: los datos los prepara ./preparar.sh; config/kofxi.toml viene en el kit.
    for (const char* file : {"config/kofxi.toml", "data/prepared.flag"}) {
        if (!fs::is_regular_file(file)) {
            std::fprintf(stderr, "%s is missing. Prepare the data with ./preparar.sh <kofxi.zip>.\n", file);
            return false;
        }
    }
#endif
    fs::create_directories("saves");
    if (!std::getenv("KOFXI_DECRYPTED_DIR")) put_env("KOFXI_DECRYPTED_DIR", "data");
    if (!std::getenv("KOFXI_SAVE_DIR")) put_env("KOFXI_SAVE_DIR", "saves");
    if (!std::getenv("KOFXI_C_FUNCS")) put_env("KOFXI_C_FUNCS", "none");
#ifndef _WIN32
#ifdef __APPLE__
    // SDL no busca en /opt/homebrew/lib el cargador de Vulkan.
    if (!std::getenv("SDL_VULKAN_LIBRARY"))
        for (const char* lib : {"/opt/homebrew/lib/libvulkan.1.dylib", "/usr/local/lib/libvulkan.1.dylib"})
            if (fs::exists(lib)) { put_env("SDL_VULKAN_LIBRARY", lib); break; }
#endif
#endif
    const auto add = [&](const char* key,const char* value) {
        if (!has(key)) { args.emplace_back(key); args.emplace_back(value); }
    };
    add("--config", "config/kofxi.toml");
    add("--settings", "config/kofxi.toml");
    add("--bindings", "config/kofxi.toml");
    add("--report", "logs/last_session.log");
    add("--rtc-seed", "1");
    if (!has("--window")) args.emplace_back("--window");
    // Juego en red (fase 9.2): antes de arrancar, saludo con el otro PC y partidas guardadas del
    // anfitrion en saves_red (sin escribir: las propias no se tocan).
    bool net_session = false;
    // Una sesion en red usa la copia del anfitrion: se quita cualquier --flash de la linea de ordenes.
    const auto drop_flash = [&](bool only_session) {
        for (std::size_t i = 0; i < args.size();) {
            const bool with_value = (args[i] == "--flash" || args[i] == "--dump-flash") && i + 1 < args.size();
            if (with_value && (!only_session || args[i + 1].rfind("saves_red", 0) == 0)) {
                args.erase(args.begin() + static_cast<std::ptrdiff_t>(i), args.begin() + static_cast<std::ptrdiff_t>(i + 2));
                continue;
            }
            if (args[i] == "--flash-persist" && !only_session) {
                args.erase(args.begin() + static_cast<std::ptrdiff_t>(i));
                continue;
            }
            ++i;
        }
    };
    if (kofxi_net_lobby_wanted()) {
        std::string error;
        if (!kofxi_net_lobby("saves", "saves_red", error)) {
            kofxi_portmap_close();  // 0.9.22
            std::fprintf(stderr, "kofxi sala: ERROR %s\n", error.c_str());
            std::fflush(stderr);
            return false;
        }
        put_env("KOFXI_SAVE_DIR", "saves_red");
        drop_flash(false);
        if (fs::is_regular_file("saves_red/console.bin")) add("--flash", "saves_red/console.bin");
        net_session = true;
    } else if (const char* dir = std::getenv("KOFXI_NET_SESSION"); dir && *dir) {
        // Relanzado desde el menu NETPLAY: la sala ya corrio en el proceso anterior y dejo las
        // partidas guardadas de la sesion en esa carpeta.
        put_env("KOFXI_SAVE_DIR", dir);
        const std::string flash = std::string(dir) + "/console.bin";
        drop_flash(false);
        if (fs::is_regular_file(flash)) add("--flash", flash.c_str());
        net_session = true;
    }
    // Sin sesion en red no se toca un --flash dado a mano (la repeticion de una sesion pasa el de
    // saves_red a proposito). Un relanzamiento ya no arrastra el --flash del proceso anterior:
    // main guarda la linea de ordenes original, antes de este arranque.
    if (!net_session && !has("--flash") && !has("--dump-flash")) {
        // 0.9.26.1: instalacion nueva (o sin respaldos): los del port; los que ya existen no se tocan.
        kofxi_install_standard_saves("saves");
        if (fs::is_regular_file("saves/console.bin")) {
            add("--flash", "saves/console.bin");
            if (!has("--flash-persist")) args.emplace_back("--flash-persist");
        } else add("--dump-flash", "saves/console.bin");
    }
    return true;
}
} // namespace kofxi::desktop
