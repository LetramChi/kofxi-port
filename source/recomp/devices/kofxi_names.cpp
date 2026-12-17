// 0.9.24: nombres del SDK de Atomiswave y pila del juego en el informe de cierre. Ver kofxi_names.h.
#include "kofxi_names.h"

#include <algorithm>
#include <cstring>
#include <vector>

#include "dream/runtime/sh4/abi.h"

namespace kofxi {
namespace {

struct SdkModule {
    std::uint32_t addr, size;
    std::uint16_t lib, module;
    std::uint8_t code;
};
struct SdkSymbol {
    std::uint32_t addr;
    std::uint16_t name;
};

#include "kofxi_sdk_names.inc"

constexpr std::size_t kModules = sizeof kSdkModules / sizeof kSdkModules[0];
constexpr std::size_t kSymbols = sizeof kSdkSymbols / sizeof kSdkSymbols[0];

// Codigo traducido: [kScanLo, kScanHi) cubre el programa (0x8C010000 + 0x122820) y las copias que el juego
// reubica justo debajo (gen/kofxi_reloc_8c00f400 y siguientes).
constexpr std::uint32_t kScanLo = 0x8C00F000u, kScanHi = 0x8C133000u;
// Despues de la ultima funcion traducida no se sabe donde termina: se acepta hasta este margen, o hasta la primera
// funcion conocida de otra parte del programa que este por encima (ver guest_frames_init).
constexpr std::uintptr_t kTailSlack = 16 * 1024;

struct HostFn {
    std::uintptr_t host;
    std::uint32_t guest;
};
// Se arma una vez y despues solo se lee (tambien desde un manejador de senales): puntero y tamano sueltos.
std::vector<HostFn>* g_fns = nullptr;
const HostFn* g_fn_data = nullptr;
std::size_t g_fn_count = 0;
std::uintptr_t g_tail_end = 0;

// Texto sin reservar memoria.
struct Buf {
    char* p;
    std::size_t cap, n = 0;
    void put(const char* s) {
        for (; *s && n + 1 < cap; ++s) p[n++] = *s;
        p[n] = '\0';
    }
    void hex(std::uint64_t v, int digits) {
        char t[17] = {};
        for (int i = digits - 1; i >= 0; --i) {
            t[i] = "0123456789abcdef"[v & 0xF];
            v >>= 4;
        }
        put(t);
    }
    void hex_short(std::uint32_t v) {
        int d = 1;
        for (std::uint32_t t = v >> 4; t; t >>= 4) ++d;
        hex(v, d);
    }
};

}  // namespace

const char* sdk_names_info() { return KOFXI_SDK_NAMES_INFO; }

bool guest_name(std::uint32_t guest_addr, GuestName& out) {
    out = GuestName{};
    const std::uint32_t g = 0x80000000u | (guest_addr & 0x1FFFFFFFu);  // la tabla usa P1 (0x8C......)
    // Modulo: el ultimo que empieza en o antes de g y lo contiene (las zonas grandes van antes que sus modulos).
    const SdkModule* mod = nullptr;
    const SdkModule* it = std::upper_bound(kSdkModules, kSdkModules + kModules, g,
                                           [](std::uint32_t a, const SdkModule& m) { return a < m.addr; });
    for (int steps = 0; it != kSdkModules && steps < 64; ++steps) {
        --it;
        if (g - it->addr < it->size) {
            mod = it;
            break;
        }
    }
    const SdkSymbol* sym = std::upper_bound(kSdkSymbols, kSdkSymbols + kSymbols, g,
                                            [](std::uint32_t a, const SdkSymbol& s) { return a < s.addr; });
    if (sym != kSdkSymbols) {
        --sym;
        const bool exact = sym->addr == g;
        // Fuera de un modulo solo vale el nombre exacto; dentro, el ultimo nombre desde el inicio del modulo. En las
        // zonas grandes sin biblioteca (la de la placa, la de SNK) tambien solo el exacto: ahi hay modulos sin ubicar.
        const bool region = mod && kSdkStrings[mod->lib][0] == '\0';
        if (exact || (mod && !region && sym->addr >= mod->addr)) {
            out.symbol = kSdkStrings[sym->name];
            out.offset = g - sym->addr;
        }
    }
    if (mod) {
        out.module = kSdkStrings[mod->module];
        out.library = kSdkStrings[mod->lib];
        out.code = mod->code != 0;
    }
    return out.symbol || out.module;
}

void format_guest_name(std::uint32_t guest_addr, char* buf, std::size_t size) {
    if (!buf || size == 0) return;
    Buf b{buf, size};
    buf[0] = '\0';
    b.put("fn_");
    b.hex(0x80000000u | (guest_addr & 0x1FFFFFFFu), 8);
    GuestName n;
    if (!guest_name(guest_addr, n)) {
        b.put("  (game code)");
        return;
    }
    if (n.symbol) {
        b.put("  ");
        b.put(n.symbol);
        if (n.offset) {
            b.put("+0x");
            b.hex_short(n.offset);
        }
    }
    if (n.module) {
        b.put(n.symbol ? "  [" : "  [in ");
        b.put(n.module);
        if (n.library && *n.library && std::strcmp(n.library, n.module) != 0) {
            b.put(", ");
            b.put(n.library);
        }
        b.put("]");
    }
}

void guest_frames_init(const void* const* fences, std::size_t fence_count) {
    if (g_fns) return;
    auto* fns = new std::vector<HostFn>();
    fns->reserve(8192);
    for (std::uint32_t a = kScanLo; a < kScanHi; a += 2)
        if (dream::sh4::GuestFn fn = dream::sh4::find_function(a))
            fns->push_back({reinterpret_cast<std::uintptr_t>(fn), a});
    std::sort(fns->begin(), fns->end(), [](const HostFn& x, const HostFn& y) {
        return x.host != y.host ? x.host < y.host : x.guest < y.guest;
    });
    // La misma funcion nativa para dos direcciones (no deberia pasar): queda la primera.
    fns->erase(std::unique(fns->begin(), fns->end(),
                           [](const HostFn& x, const HostFn& y) { return x.host == y.host; }),
               fns->end());
    if (fns->empty()) return;
    const std::uintptr_t last = fns->back().host;
    std::uintptr_t tail = last + kTailSlack;
    const void* const runtime[] = {
        reinterpret_cast<const void*>(&dream::sh4::call_guest_direct),
        reinterpret_cast<const void*>(&dream::sh4::call_guest_indirect),
        reinterpret_cast<const void*>(&dream::sh4::call_direct),
        reinterpret_cast<const void*>(&dream::sh4::call_indirect),
        reinterpret_cast<const void*>(&dream::sh4::register_functions),
        reinterpret_cast<const void*>(&guest_frames_init),
        reinterpret_cast<const void*>(&write_guest_frames),
        reinterpret_cast<const void*>(&crash_write_report),
    };
    auto fence = [&](const void* f) {
        const auto a = reinterpret_cast<std::uintptr_t>(f);
        if (a > last && a < tail) tail = a;
    };
    for (const void* f : runtime) fence(f);
    for (std::size_t i = 0; fences && i < fence_count; ++i) fence(fences[i]);
    g_tail_end = tail;
    g_fns = fns;
    g_fn_data = fns->data();
    g_fn_count = fns->size();
    crash_set_frames_writer(&write_guest_frames);
}

std::size_t guest_frames_count() { return g_fn_count; }

std::uint32_t guest_from_host(const void* pc) {
    if (!g_fn_count || !pc) return 0;
    // Una vuelta de la pila apunta despues de la llamada: un byte antes cae dentro de la funcion que llamo.
    const std::uintptr_t p = reinterpret_cast<std::uintptr_t>(pc) - 1;
    if (p < g_fn_data[0].host || p >= g_tail_end) return 0;
    const HostFn* it = std::upper_bound(g_fn_data, g_fn_data + g_fn_count, p,
                                        [](std::uintptr_t a, const HostFn& f) { return a < f.host; });
    return (it - 1)->guest;
}

unsigned write_guest_frames(CrashSink sink, void* ctx, void* const* frames, int count, unsigned max_lines) {
    unsigned shown = 0;
    std::uint32_t last = 0;
    for (int i = 0; i < count && shown < max_lines; ++i) {
        const std::uint32_t g = guest_from_host(frames[i]);
        if (!g || g == last) continue;  // la funcion y su __resume seguidas cuentan una vez
        last = g;
        char line[192];
        line[0] = ' ';
        line[1] = ' ';
        format_guest_name(g, line + 2, sizeof line - 3);
        const std::size_t n = std::strlen(line);
        line[n] = '\n';
        sink(line, n + 1, ctx);
        ++shown;
    }
    return shown;
}

}  // namespace kofxi
