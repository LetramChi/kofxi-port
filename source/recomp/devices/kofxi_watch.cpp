// Vigilancia de escrituras sobre 8 bytes (diagnostico, ronda 7).
//
// En la base 8 el primer campo del Sink de audio (un contador que solo hold() incrementa) aparecio
// con valores de 32 bits al azar al cerrar el juego: algo escribe sobre el comienzo de ese objeto.
// Con KOFXI_WATCH_SINK=1 se arma un punto de parada de hardware (DR0, escritura, 8 bytes) en
// todos los hilos que existen en ese momento; cada escritura se anota con la direccion de la
// instruccion (relativa al EXE, para buscarla en la tabla de simbolos) y una traza corta de la
// pila. El juego no se detiene: el manejador anota y sigue. Sin la variable no hace nada.
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace {
struct Hit {
    std::uint64_t rip = 0, value = 0, thread = 0;
    void* frames[10]{};
    unsigned short count = 0;
};
constexpr unsigned kMaxHits = 12;
Hit g_hits[kMaxHits];
volatile long g_hit_count = 0;
volatile long g_total = 0;
const volatile std::uint64_t* g_addr = nullptr;
const char* g_name = "";
unsigned g_threads = 0;
bool g_armed = false;
#ifdef _WIN32
unsigned long g_only = 0;
#endif

#ifdef _WIN32
std::uintptr_t g_base = 0;

LONG CALLBACK on_exception(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP)
        return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT* c = ep->ContextRecord;
    if (!(c->Dr6 & 0x1))
        return EXCEPTION_CONTINUE_SEARCH;
    c->Dr6 = 0;
    InterlockedIncrement(&g_total);
    const long n = InterlockedIncrement(&g_hit_count) - 1;
    if (n < static_cast<long>(kMaxHits)) {
        Hit& h = g_hits[n];
        h.rip = c->Rip;
        h.value = g_addr ? *g_addr : 0;
        h.thread = GetCurrentThreadId();
        h.count = RtlCaptureStackBackTrace(0, 10, h.frames, nullptr);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

bool arm_thread(DWORD tid, std::uintptr_t addr) {
    HANDLE t = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME, FALSE, tid);
    if (!t) return false;
    const bool self = tid == GetCurrentThreadId();
    if (!self) SuspendThread(t);
    CONTEXT c{};
    c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    bool ok = GetThreadContext(t, &c) != 0;
    if (ok) {
        c.Dr0 = addr;
        c.Dr7 &= ~0x000F0003ull;
        // L0 = 1, RW0 = 01 (escritura), LEN0 = 10 (8 bytes); addr 0 desarma.
        if (addr) c.Dr7 |= 0x1ull | (0x1ull << 16) | (0x2ull << 18);
        ok = SetThreadContext(t, &c) != 0;
    }
    if (!self) ResumeThread(t);
    CloseHandle(t);
    return ok;
}

struct ArmArgs { std::uintptr_t addr; DWORD only; };  // only != 0: solo ese hilo

DWORD WINAPI arm_all(void* p) {
    auto* a = static_cast<ArmArgs*>(p);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    THREADENTRY32 te{};
    te.dwSize = sizeof te;
    const DWORD pid = GetCurrentProcessId(), me = GetCurrentThreadId();
    for (BOOL more = Thread32First(snap, &te); more; more = Thread32Next(snap, &te))
        if (te.th32OwnerProcessID == pid && te.th32ThreadID != me &&
            (!a->only || te.th32ThreadID == a->only) && arm_thread(te.th32ThreadID, a->addr))
            ++g_threads;
    CloseHandle(snap);
    return 0;
}
#endif
}  // namespace

void kofxi_watch_start(const void* addr, const char* name) {
    // 1: solo el hilo principal (el que corre el juego). 2: todos los hilos que existen ahora.
    const char* env = std::getenv("KOFXI_WATCH_SINK");
    if (!env || (*env != '1' && *env != '2') || !addr) return;
    const bool all = *env == '2';
    g_addr = static_cast<const volatile std::uint64_t*>(addr);
    g_name = name;
#ifdef _WIN32
    g_base = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    AddVectoredExceptionHandler(1, on_exception);
    // Un hilo auxiliar suspende a cada hilo y le carga DR0/DR7: un hilo no puede cambiar sus
    // propios registros de depuracion de forma fiable con SetThreadContext.
    ArmArgs args{reinterpret_cast<std::uintptr_t>(addr), all ? 0 : GetCurrentThreadId()};
    g_only = args.only;
    HANDLE h = CreateThread(nullptr, 0, arm_all, &args, 0, nullptr);
    if (h) {
        WaitForSingleObject(h, 5000);
        CloseHandle(h);
    }
    g_armed = g_threads > 0;
    std::fprintf(stderr, "watch: %s en %p, %u hilos vigilados (%s)\n", name, addr, g_threads,
                 all ? "todos" : "principal");
#else
    std::fprintf(stderr, "watch: solo disponible en Windows\n");
#endif
}

void kofxi_watch_report() {
    if (!g_addr) return;
#ifdef _WIN32
    std::fprintf(stderr, "watch: %s recibio %ld escrituras (valor final 0x%016llx)\n", g_name,
                 g_total, static_cast<unsigned long long>(*g_addr));
    const long n = g_hit_count < static_cast<long>(kMaxHits) ? g_hit_count : static_cast<long>(kMaxHits);
    for (long i = 0; i < n; ++i) {
        const Hit& h = g_hits[i];
        std::fprintf(stderr, "watch #%ld: hilo %llu rip exe+0x%llx valor 0x%016llx pila:", i,
                     static_cast<unsigned long long>(h.thread),
                     static_cast<unsigned long long>(h.rip - g_base),
                     static_cast<unsigned long long>(h.value));
        for (unsigned f = 0; f < h.count; ++f) {
            const auto a = reinterpret_cast<std::uintptr_t>(h.frames[f]);
            if (a >= g_base && a < g_base + 0x10000000u)
                std::fprintf(stderr, " exe+0x%llx", static_cast<unsigned long long>(a - g_base));
            else
                std::fprintf(stderr, " %p", h.frames[f]);
        }
        std::fprintf(stderr, "\n");
    }
    // Se desarma antes de que el objeto deje de existir: sin esto, la memoria de la pila que
    // reutilice el siguiente codigo seguiria disparando el manejador.
    if (g_armed) {
        ArmArgs args{0, g_only};
        HANDLE hh = CreateThread(nullptr, 0, arm_all, &args, 0, nullptr);
        if (hh) { WaitForSingleObject(hh, 5000); CloseHandle(hh); }
    }
#endif
    g_addr = nullptr;
}
