// 0.9.19: informe de cierre y logs/startup.log en Linux y macOS. Ver kofxi_crash.h.
#include "kofxi_crash.h"

#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <thread>
#include <utility>
#include <vector>

#include "kofxi_compat_id.h"

#ifndef _WIN32
#include <csignal>
#include <execinfo.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace kofxi {
namespace {

struct Entry {
    std::uint32_t frame;
    std::uint16_t in[2];
    std::uint32_t scene;
};
constexpr std::size_t kRing = 32768;
Entry g_ring[kRing];
std::size_t g_count = 0;       // cambios anotados en total (el anillo guarda los ultimos kRing)
std::uint32_t g_frame = 0;     // cuadros anotados desde el arranque del proceso
std::uint16_t g_in[2] = {0, 0};
std::uint32_t g_scene = 0;
CrashFramesWriter g_frames_writer = nullptr;

// Texto sin reservar memoria: numeros a mano en un buffer de la pila.
struct Out {
    CrashSink sink;
    void* ctx;
    void str(const char* s) { sink(s, std::strlen(s), ctx); }
    void dec(std::uint64_t v) {
        char b[24];
        int n = 0;
        do { b[n++] = static_cast<char>('0' + v % 10); v /= 10; } while (v && n < 24);
        char r[24];
        for (int i = 0; i < n; ++i) r[i] = b[n - 1 - i];
        sink(r, static_cast<std::size_t>(n), ctx);
    }
    void hex(std::uint64_t v, int digits) {
        char b[16];
        for (int i = digits - 1; i >= 0; --i) { b[i] = "0123456789abcdef"[v & 0xF]; v >>= 4; }
        sink(b, static_cast<std::size_t>(digits), ctx);
    }
};

#ifndef _WIN32
char g_crash_path[1024] = {};
int g_log_fd = -1;                 // logs/startup.log
int g_orig_out = -1, g_orig_err = -1;
std::thread* g_tee = nullptr;      // solo con terminal: copia lo del pipe a la terminal y al archivo
int g_pipe_in = -1;                // su extremo de lectura
std::atomic<bool> g_log_done{false};

void fd_sink(const char* text, std::size_t size, void* ctx) {
    const int fd = *static_cast<int*>(ctx);
    while (size > 0) {
        const ssize_t n = ::write(fd, text, size);
        if (n <= 0) { if (n < 0 && errno == EINTR) continue; return; }
        text += n;
        size -= static_cast<std::size_t>(n);
    }
}

const char* signal_name(int sig) {
    switch (sig) {
        case SIGSEGV: return "SIGSEGV (invalid memory access)";
        case SIGBUS: return "SIGBUS (bus error: a mapped file or page went away)";
        case SIGILL: return "SIGILL (illegal instruction)";
        case SIGFPE: return "SIGFPE (arithmetic error)";
        case SIGABRT: return "SIGABRT (the program stopped itself)";
        default: return "signal";
    }
}

void on_crash(int sig, siginfo_t* info, void*) {
    // Una falla dentro de este manejador no vuelve a entrar: el sistema termina el proceso.
    ::signal(sig, SIG_DFL);
    char what[160];
    std::pair<char*, std::size_t> buf{what, 0};
    Out o{[](const char* t, std::size_t n, void* c) {  // snprintf no es seguro en una senal: a mano
              auto* p = static_cast<std::pair<char*, std::size_t>*>(c);
              const std::size_t k = n < 159 - p->second ? n : 159 - p->second;
              std::memcpy(p->first + p->second, t, k);
              p->second += k;
          },
          &buf};
    o.str(signal_name(sig));
    o.str(" at 0x");
    o.hex(reinterpret_cast<std::uintptr_t>(info ? info->si_addr : nullptr), 16);
    what[buf.second] = '\0';
    const int fd = g_crash_path[0] ? ::open(g_crash_path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644) : -1;
    if (fd >= 0) {
        int f = fd;
        void* frames[64];
        const int n = ::backtrace(frames, 64);
        crash_write_report(fd_sink, &f, what, frames, n);
        const char* raw = "\nnative stack (newest first):\n";
        fd_sink(raw, std::strlen(raw), &f);
        ::backtrace_symbols_fd(frames, n, fd);
        ::close(fd);
    }
    if (g_tee && g_pipe_in >= 0) {  // lo que el hilo aun no copio: el hilo muere con el proceso
        ::fcntl(g_pipe_in, F_SETFL, ::fcntl(g_pipe_in, F_GETFL) | O_NONBLOCK);
        char pend[4096];
        for (ssize_t n; (n = ::read(g_pipe_in, pend, sizeof pend)) > 0;) {
            int t = g_orig_err, l = g_log_fd;
            fd_sink(pend, static_cast<std::size_t>(n), &t);
            fd_sink(pend, static_cast<std::size_t>(n), &l);
        }
    }
    // Una linea en el log. Sin terminal, 2 ya es logs/startup.log; con terminal, va a la terminal y al archivo.
    const char* tail = fd >= 0 ? " - details in logs/crash.txt\n" : " - could not write logs/crash.txt\n";
    for (int target : {g_tee ? g_orig_err : 2, g_tee ? g_log_fd : -1}) {
        if (target < 0) continue;
        int t = target;
        fd_sink("crash: ", 7, &t);
        fd_sink(what, std::strlen(what), &t);
        fd_sink(tail, std::strlen(tail), &t);
    }
    ::raise(sig);
}
#endif

}  // namespace

void crash_note_input(unsigned side, std::uint16_t held) {
    if (side < 2) g_in[side] = held;
}

void crash_note_frame(std::uint32_t scene_sig) {
    const Entry* last = g_count ? &g_ring[(g_count - 1) % kRing] : nullptr;
    if (!last || last->in[0] != g_in[0] || last->in[1] != g_in[1] || last->scene != scene_sig) {
        g_ring[g_count % kRing] = Entry{g_frame, {g_in[0], g_in[1]}, scene_sig};
        ++g_count;
    }
    g_scene = scene_sig;
    ++g_frame;
}

void crash_write_report(CrashSink sink, void* ctx, const char* what, void* const* frames, int count) {
    Out o{sink, ctx};
    o.str("KOF XI crash report\nversion: ");
    o.str(KOFXI_COMPAT_ID);
#if defined(_WIN32)
    o.str(" (Windows)");
#elif defined(__APPLE__)
    o.str(" (macOS)");
#else
    o.str(" (Linux)");
#endif
    o.str("\nwhat: ");
    o.str(what ? what : "?");
    o.str("\nframe: ");
    o.dec(g_frame);
    o.str("  scene: 0x");
    o.hex(g_scene, 8);
    o.str("\n");
    if (frames && count > 0) crash_write_guest_frames(sink, ctx, frames, count);
    const std::size_t kept = g_count < kRing ? g_count : kRing;
    o.str("\ninputs: the last ");
    o.dec(kept);
    o.str(" changes of ");
    o.dec(g_count);
    o.str(" (frame, P1 and P2 buttons active high, scene)\n");
    for (std::size_t i = g_count - kept; i < g_count; ++i) {
        const Entry& e = g_ring[i % kRing];
        o.dec(e.frame);
        o.str(" ");
        o.hex(e.in[0], 4);
        o.str(" ");
        o.hex(e.in[1], 4);
        o.str(" ");
        o.hex(e.scene, 8);
        o.str("\n");
    }
}

void crash_set_frames_writer(CrashFramesWriter writer) { g_frames_writer = writer; }

void crash_write_guest_frames(CrashSink sink, void* ctx, void* const* frames, int count) {
    if (!g_frames_writer) return;
    Out o{sink, ctx};
    o.str("\ngame functions on the stack (newest first; names from the Atomiswave SDK):\n");
    if (g_frames_writer(sink, ctx, frames, count, 16) == 0)
        o.str("  (none: the fault is in the runtime, the renderer or a system library)\n");
}

#ifdef _WIN32
void crash_install(const char*) {}
void log_start(bool) {}
void log_finish() {}
#else
void crash_install(const char* logs_dir) {
    std::snprintf(g_crash_path, sizeof g_crash_path, "%s/crash.txt", logs_dir && *logs_dir ? logs_dir : "logs");
    if (g_crash_path[0] != '/') {  // ruta absoluta: el manejador no depende de la carpeta actual
        char cwd[768];
        if (::getcwd(cwd, sizeof cwd)) {
            char full[1024];
            std::snprintf(full, sizeof full, "%s/%s", cwd, g_crash_path);
            std::memcpy(g_crash_path, full, sizeof g_crash_path);
            g_crash_path[sizeof g_crash_path - 1] = '\0';
        }
    }
    {   // backtrace() carga libgcc la primera vez (reserva memoria): mejor ahora que dentro de la senal.
        void* warm[4];
        (void)::backtrace(warm, 4);
    }
    // Pila aparte para la senal: una falla por pila agotada tambien deja su informe.
    static std::vector<char> alt(1u << 16);
    stack_t ss{};
    ss.ss_sp = alt.data();
    ss.ss_size = alt.size();
    ::sigaltstack(&ss, nullptr);
    struct sigaction sa {};
    sa.sa_sigaction = on_crash;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    for (int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT}) ::sigaction(sig, &sa, nullptr);
}

void log_start(bool relaunched) {
    if (g_log_fd >= 0) return;
    ::mkdir("logs", 0755);
    if (!relaunched) ::rename("logs/startup.log", "logs/startup-anterior.log");
    g_log_fd = ::open("logs/startup.log", O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC | (relaunched ? 0 : O_TRUNC), 0644);
    if (g_log_fd < 0) return;
    std::fflush(stdout);
    std::fflush(stderr);
    if (!::isatty(2)) {  // sin terminal (Steam, el escritorio): todo al archivo
        ::dup2(g_log_fd, 1);
        ::dup2(g_log_fd, 2);
        return;
    }
    int p[2];
    if (::pipe(p) != 0) return;
    ::fcntl(p[0], F_SETFD, FD_CLOEXEC);
    g_orig_out = ::fcntl(1, F_DUPFD_CLOEXEC, 3);
    g_orig_err = ::fcntl(2, F_DUPFD_CLOEXEC, 3);
    ::dup2(p[1], 1);
    ::dup2(p[1], 2);
    ::close(p[1]);
    const int in = g_pipe_in = p[0], term = g_orig_err, file = g_log_fd;
    g_tee = new std::thread([in, term, file] {
        char buf[4096];
        for (;;) {
            const ssize_t n = ::read(in, buf, sizeof buf);
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) break;
            int t = term, f = file;
            fd_sink(buf, static_cast<std::size_t>(n), &t);
            fd_sink(buf, static_cast<std::size_t>(n), &f);
        }
        ::close(in);
    });
    std::atexit(log_finish);
}

void log_finish() {
    if (g_log_done.exchange(true)) return;
    std::fflush(stdout);
    std::fflush(stderr);
    if (!g_tee) return;
    // Al devolver 1 y 2 a la terminal se cierra el ultimo extremo de escritura: el hilo termina al vaciar el pipe.
    ::dup2(g_orig_out, 1);
    ::dup2(g_orig_err, 2);
    g_tee->join();
    delete g_tee;
    g_tee = nullptr;
}
#endif

const char* compat_id() { return KOFXI_COMPAT_ID; }

std::string log_tail(const std::string& path, unsigned lines) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    const std::streamoff from = size > 65536 ? size - 65536 : 0;
    in.seekg(from);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::size_t pos = text.size();
    if (pos && text[pos - 1] == '\n') --pos;
    for (unsigned n = 0; n < lines && pos != std::string::npos && pos > 0; ++n) {
        pos = text.rfind('\n', pos - 1);
    }
    return pos == std::string::npos || pos == 0 ? text.substr(from ? text.find('\n') + 1 : 0) : text.substr(pos + 1);
}

}  // namespace kofxi
