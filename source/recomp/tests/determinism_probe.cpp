// Sonda de bit-exactitud entre sistemas (0.9.14): repite, con entradas fijas, las mismas operaciones que el
// codigo traducido de KOF XI hace en el CPU del arcade (SH-4) y resume los resultados en hashes.
//
// El juego no corre en el CI (no hay ROM), pero todo lo que calcula pasa por estas piezas: la aritmetica de
// punto flotante que el traductor emite en linea (fadd, fmul, fdiv, fsqrt, fsrra, float, ftrc, fcnvsd/ds),
// los ayudantes de ops.h (fmac, fipr, ftrv, fsca) bajo los modos que el juego programa en FPSCR (redondeo al
// mas cercano o hacia cero, denormales a cero o no) y las operaciones enteras con acarreo y division.
// Si en Mac (ARM64) o Windows (x86-64, LLVM-MinGW) algo de esto da un bit distinto que en Linux, una partida
// en red entre esos sistemas se desincroniza tarde o temprano.
//
// Uso:
//   kofxi_determinism_probe                      imprime los hashes (formato del archivo de referencia)
//   kofxi_determinism_probe --check ARCHIVO      compara con la referencia; codigo 1 si algo difiere, y
//                                                muestra los casos del primer tramo distinto
//   kofxi_determinism_probe --dump BLOQUE TRAMO  muestra los casos de un tramo (para comparar a mano)
#include <cinttypes>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "dream/runtime/fenv.h"
#include "dream/runtime/sh4/ops.h"

namespace {

using dream::sh4::Ctx;

constexpr unsigned kChunk = 1024;   // casos por tramo
constexpr unsigned kChunks = 64;    // tramos por bloque

struct Rng {  // splitmix64: la misma secuencia en todos los sistemas
    std::uint64_t s;
    std::uint64_t next() {
        std::uint64_t z = (s += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }
    std::uint32_t u32() { return static_cast<std::uint32_t>(next() >> 32); }
};

float bits_f(std::uint32_t u) { float f; std::memcpy(&f, &u, 4); return f; }
std::uint32_t f_bits(float f) { std::uint32_t u; std::memcpy(&u, &f, 4); return u; }
double bits_d(std::uint64_t u) { double d; std::memcpy(&d, &u, 8); return d; }
std::uint64_t d_bits(double d) { std::uint64_t u; std::memcpy(&u, &d, 8); return u; }

// Valores de entrada: bordes (cero con signo, denormales, infinitos, NaN, limites de enteros), numeros como
// los del juego (posiciones, velocidades, escalas) y bits al azar (que incluyen NaN y denormales).
const std::uint32_t kSpecialF[] = {
    0x00000000u, 0x80000000u, 0x00000001u, 0x80000001u, 0x007FFFFFu, 0x807FFFFFu, 0x00800000u, 0x80800000u,
    0x3F800000u, 0xBF800000u, 0x7F7FFFFFu, 0xFF7FFFFFu, 0x7F800000u, 0xFF800000u, 0x7FC00000u, 0xFFC00000u,
    0x7FBFFFFFu, 0x7F800001u, 0x4F000000u, 0xCF000000u, 0x4EFFFFFFu, 0x3EAAAAABu, 0x34000000u, 0x00400000u};

float pick_f(Rng& r) {
    const std::uint32_t k = r.u32() % 8;
    if (k == 0) return bits_f(kSpecialF[r.u32() % (sizeof(kSpecialF) / 4)]);
    if (k <= 2) return bits_f(r.u32());
    if (k == 3) return bits_f((r.u32() & 0x807FFFFFu) | ((r.u32() % 3) << 23));  // denormales y casi
    const float m = static_cast<float>(static_cast<std::int32_t>(r.u32())) / 2147483648.0f;  // [-1, 1)
    const float scale[] = {1.0f, 16.0f, 320.0f, 65536.0f, 0.001953125f};
    return m * scale[r.u32() % 5];
}

double pick_d(Rng& r) {
    const std::uint32_t k = r.u32() % 6;
    if (k == 0) return static_cast<double>(pick_f(r));
    if (k <= 2) return bits_d(r.next());
    const double m = static_cast<double>(static_cast<std::int64_t>(r.next())) / 9223372036854775808.0;
    return m * (k == 3 ? 1.0 : k == 4 ? 4096.0 : 1e-310);  // el ultimo: denormales dobles
}

struct Hasher {
    std::uint64_t h = 0xCBF29CE484222325ull;
    void add(std::uint64_t v) {
        for (int i = 0; i < 8; ++i) {
            h ^= (v >> (8 * i)) & 0xFFu;
            h *= 0x100000001B3ull;
        }
    }
};

// Resultados de un caso, con su tipo: los NaN (cualquier patron) se cuentan aparte. Su valor no cambia
// ninguna cuenta del juego, pero sus bits si cambian entre compiladores (clang/GCC) y CPU (x86-64/ARM64):
// bloque "nan-bits", que avisa sin fallar mientras no se unifiquen en el motor.
struct Out {
    std::vector<std::uint64_t> v;
    std::vector<char> nan;  // 1 si el valor es un NaN
    void f(float x) { v.push_back(f_bits(x)); nan.push_back(std::isnan(x) ? 1 : 0); }
    void d(double x) { v.push_back(d_bits(x)); nan.push_back(std::isnan(x) ? 1 : 0); }
    void i(std::uint64_t x) { v.push_back(x); nan.push_back(0); }
};

// Un bloque: cada caso escribe sus resultados (y sus entradas, para --dump) en un vector de palabras.
struct Block {
    std::string name;
    std::uint32_t fpscr;  // modo que se programa antes de cada caso (como hace el juego con LDS FPSCR)
    std::function<void(Rng&, Ctx&, std::vector<std::uint64_t>& in, Out& out)> run;
};

// Los modos que el juego usa: RM=0 mas cercano / RM=1 hacia cero; DN=1 denormales a cero / DN=0 no.
struct ModeInfo { const char* tag; std::uint32_t fpscr; };
const ModeInfo kModes[] = {{"rn-dn1", 0x00040000u}, {"rz-dn1", 0x00040001u}, {"rn-dn0", 0x00000000u},
                           {"rz-dn0", 0x00000001u}};

void single_case(Rng& r, Ctx& c, std::vector<std::uint64_t>& in, Out& out) {
    volatile float a = pick_f(r), b = pick_f(r), d = pick_f(r);
    const volatile std::int32_t n = static_cast<std::int32_t>(r.u32());
    in = {f_bits(a), f_bits(b), f_bits(d), static_cast<std::uint32_t>(n)};
    float x;
    x = a; x += b; out.f(x);               // FADD
    x = a; x -= b; out.f(x);               // FSUB
    out.f(dream::sh4::fmul(a, b));         // FMUL (como lo emite el traductor)
    out.f(dream::sh4::fdiv(a, b));         // FDIV
    out.f(std::sqrt(static_cast<float>(a)));         // FSQRT
    out.f(1.0f / std::sqrt(static_cast<float>(a)));  // FSRRA
    out.f(dream::sh4::fmac(a, b, d));      // FMAC
    out.i(dream::sh4::ftrc(static_cast<float>(a)));  // FTRC
    out.f(static_cast<float>(n));          // FLOAT
    out.i((a == b ? 1u : 0u) | (a > b ? 2u : 0u));  // FCMP/EQ, FCMP/GT
    out.d(static_cast<double>(static_cast<float>(a)));  // FCNVSD
    (void)c;
}

void double_case(Rng& r, Ctx& c, std::vector<std::uint64_t>& in, Out& out) {
    volatile double a = pick_d(r), b = pick_d(r);
    const volatile std::int32_t n = static_cast<std::int32_t>(r.u32());
    in = {d_bits(a), d_bits(b), static_cast<std::uint32_t>(n)};
    out.d(a + b);
    out.d(a - b);
    out.d(a * b);
    out.d(a / b);
    out.d(std::sqrt(static_cast<double>(a)));
    out.i(dream::sh4::ftrc(static_cast<double>(a)));
    out.d(static_cast<double>(n));
    out.f(dream::sh4::d2f(a));  // FCNVDS
    out.i((a == b ? 1u : 0u) | (a > b ? 2u : 0u));
    (void)c;
}

// Resultados justo alrededor de FLT_MIN (0.9.14): donde x86-64 y ARM64 llevaban a cero en distinto momento.
// Con entradas al azar casi nunca se llega ahi; aqui todas las operaciones apuntan a esa frontera.
void tiny_case(Rng& r, Ctx& c, std::vector<std::uint64_t>& in, Out& out) {
    const double kMin = 1.17549435082228750797e-38;
    const double target = kMin * (1.0 + (static_cast<double>(static_cast<int>(r.u32() % 17) - 12) * 0x1p-25));
    // Entradas normales (un denormal de entrada valdria cero con DN = 1): a y b cerca de 2^-63.
    const float a = (1.0f + static_cast<float>(r.u32() >> 9) * 0x1p-23f) * 0x1p-63f;
    const volatile float b = static_cast<float>(target / static_cast<double>(a));     // a*b cerca de target
    const volatile float n = a * 0x1p60f;                                             // ~2^-3
    // ~2^123: n/d cerca de target, movido unos ulp para que el cociente caiga tambien entre dos floats.
    const volatile float d = bits_f(f_bits(static_cast<float>(static_cast<double>(n) / target)) +
                                    static_cast<std::uint32_t>(static_cast<int>(r.u32() % 7) - 3));
    const double p = static_cast<double>(a) * 4.0 * static_cast<double>(b);
    const volatile float e = static_cast<float>(target - p);                          // ~-3*target: 4ab + e cerca de target
    in = {f_bits(a), f_bits(b), f_bits(d), f_bits(e)};
    out.f(dream::sh4::fmul(a, b));
    out.f(dream::sh4::fdiv(n, d));
    out.f(dream::sh4::fmac(a * 4.0f, b, e));
    out.f(dream::sh4::d2f(target));
    out.f(dream::sh4::d2f(-target));
    (void)c;
}

void vector_case(Rng& r, Ctx& c, std::vector<std::uint64_t>& in, Out& out) {
    for (int i = 0; i < 16; ++i) { c.fr[i] = pick_f(r); c.xf[i] = pick_f(r); }
    for (int i = 0; i < 16; ++i) in.push_back(f_bits(c.fr[i]));
    for (int i = 0; i < 16; ++i) in.push_back(f_bits(c.xf[i]));
    dream::sh4::fipr(c, 4, 0);   // FIPR FV4,FV0
    dream::sh4::fipr(c, 12, 8);  // FIPR FV12,FV8
    dream::sh4::ftrv(c, 4);      // FTRV XMTRX,FV4
    for (int i = 0; i < 16; ++i) out.f(c.fr[i]);
}

void integer_case(Rng& r, Ctx& c, std::vector<std::uint64_t>& in, Out& out) {
    const std::uint32_t a = r.u32(), b = r.u32(), t = r.u32() & 1u;
    in = {a, b, t};
    c.t = t;
    out.i(dream::sh4::addc(c, a, b)); out.i(c.t);
    c.t = t;
    out.i(dream::sh4::subc(c, a, b)); out.i(c.t);
    out.i(dream::sh4::addv(c, a, b)); out.i(c.t);
    out.i(dream::sh4::subv(c, a, b)); out.i(c.t);
    out.i(dream::sh4::shad(a, b)); out.i(dream::sh4::shld(a, b));
    c.t = t;
    out.i(dream::sh4::rotcl(c, a)); out.i(c.t);
    dream::sh4::div0s(c, a, b | 1u);
    std::uint32_t rn = a;
    for (int i = 0; i < 32; ++i) rn = dream::sh4::div1(c, rn, b | 1u);
    out.i(rn); out.i(c.t); out.i(c.sr);
    dream::sh4::dmuls(c, a, b); out.i(c.mach); out.i(c.macl);
    c.mach = a; c.macl = b; c.sr = (c.sr & ~dream::sh4::SR_S) | (t ? dream::sh4::SR_S : 0u);
    dream::sh4::mac_l(c, static_cast<std::int32_t>(a), static_cast<std::int32_t>(b));
    out.i(c.mach); out.i(c.macl);
}

std::vector<Block> blocks() {
    std::vector<Block> v;
    for (const ModeInfo& m : kModes) v.push_back({std::string("single-") + m.tag, m.fpscr, single_case});
    for (const ModeInfo& m : kModes) v.push_back({std::string("double-") + m.tag, m.fpscr | 0x00080000u, double_case});
    for (const ModeInfo& m : kModes) v.push_back({std::string("vector-") + m.tag, m.fpscr, vector_case});
    for (const ModeInfo& m : kModes) v.push_back({std::string("tiny-") + m.tag, m.fpscr, tiny_case});
    v.push_back({"integer", 0x00040001u, integer_case});
    return v;
}

// FSCA no depende del modo: la tabla entera, en un bloque aparte.
std::vector<std::uint64_t> fsca_chunks(std::uint64_t& total) {
    Ctx c{};
    std::vector<std::uint64_t> chunks;
    Hasher all;
    for (unsigned ch = 0; ch < kChunks; ++ch) {
        Hasher h;
        for (unsigned i = 0; i < 65536 / kChunks; ++i) {
            c.fpul = ch * (65536 / kChunks) + i;
            dream::sh4::fsca(c, 0);
            const std::uint64_t v = (std::uint64_t{f_bits(c.fr[0])} << 32) | f_bits(c.fr[1]);
            h.add(v);
            all.add(v);
        }
        chunks.push_back(h.h);
    }
    total = all.h;
    return chunks;
}

struct Result {
    std::uint64_t total = 0;
    std::vector<std::uint64_t> chunks;
    std::uint64_t nan_bits = 0;  // los bits de los NaN del bloque (aparte: ver Out)
};

Result run_block(const Block& b, int dump_chunk = -1, unsigned dump_max = kChunk) {
    Result res;
    Hasher all, nans;
    Rng r{0x4B4F4658ull};  // semilla fija mezclada con el nombre (sin std::hash: cambia entre sistemas)
    for (char ch : b.name) r.s = r.s * 131u + static_cast<unsigned char>(ch);
    Ctx c{};
    for (unsigned chn = 0; chn < kChunks; ++chn) {
        Hasher h;
        for (unsigned i = 0; i < kChunk; ++i) {
            // El juego programa el modo con LDS FPSCR; se aplica en cada caso por si una operacion lo tocara.
            dream::sh4::detail::applied_fp_mode_bits = 0xFFFFFFFFu;
            dream::sh4::write_fpscr(c, b.fpscr);
            std::vector<std::uint64_t> in;
            Out out;
            b.run(r, c, in, out);
            dream::fenv::apply(dream::fenv::Mode{dream::fenv::Rounding::Nearest, false});
            for (std::size_t k = 0; k < out.v.size(); ++k) {
                // Un NaN cuenta como "NaN" en el hash del bloque; sus bits, en el de nan-bits.
                const std::uint64_t v = out.nan[k] ? 0x4E614E4E614E4E61ull : out.v[k];
                h.add(v);
                all.add(v);
                if (out.nan[k]) nans.add(out.v[k] ^ (std::uint64_t{chn} << 48) ^ (std::uint64_t{i} << 32));
            }
            if (static_cast<int>(chn) == dump_chunk && i < dump_max) {
                std::printf("%s tramo %u caso %u  in", b.name.c_str(), chn, i);
                for (auto v : in) std::printf(" %" PRIx64, v);
                std::printf("  out");
                for (auto v : out.v) std::printf(" %" PRIx64, v);
                std::printf("\n");
            }
        }
        res.chunks.push_back(h.h);
    }
    res.total = all.h;
    res.nan_bits = nans.h;
    return res;
}

std::map<std::string, Result> run_all() {
    std::map<std::string, Result> m;
    Result nb;
    Hasher nall;
    for (const Block& b : blocks()) {
        m[b.name] = run_block(b);
        nb.chunks.push_back(m[b.name].nan_bits);
        nall.add(m[b.name].nan_bits);
    }
    nb.total = nall.h;
    m["nan-bits"] = nb;
    Result f;
    f.chunks = fsca_chunks(f.total);
    m["fsca"] = f;
    return m;
}

std::string host() {
#if defined(_WIN32)
    const char* os = "windows";
#elif defined(__APPLE__)
    const char* os = "macos";
#else
    const char* os = "linux";
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
    const char* cpu = "arm64";
#else
    const char* cpu = "x86-64";
#endif
    return std::string(os) + " " + cpu;
}

void print(const std::map<std::string, Result>& m) {
    std::printf("# Sonda de bit-exactitud de KOF XI (recomp/tests/determinism_probe.cpp)\n");
    std::printf("# Generado en: %s. Formato: bloque total tramo0 tramo1 ...\n", host().c_str());
    for (const auto& [name, r] : m) {
        std::printf("%s %016" PRIx64, name.c_str(), r.total);
        for (auto c : r.chunks) std::printf(" %016" PRIx64, c);
        std::printf("\n");
    }
}

int check(const std::map<std::string, Result>& m, const char* path) {
    std::ifstream f(path);
    if (!f) { std::fprintf(stderr, "no se pudo abrir %s\n", path); return 2; }
    std::map<std::string, std::vector<std::uint64_t>> ref;
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line);
        std::string name, hex;
        s >> name;
        while (s >> hex) ref[name].push_back(std::stoull(hex, nullptr, 16));
    }
    int bad = 0;
    std::printf("Sonda de bit-exactitud en %s\n", host().c_str());
    for (const auto& [name, r] : m) {
        auto it = ref.find(name);
        if (it == ref.end() || it->second.size() != r.chunks.size() + 1) {
            std::printf("  %-14s FALTA en la referencia\n", name.c_str());
            ++bad;
            continue;
        }
        if (it->second[0] == r.total) { std::printf("  %-14s igual\n", name.c_str()); continue; }
        if (name == "nan-bits") {
            // Solo aviso: los bits de un NaN cambian entre compiladores y CPU, y ninguna cuenta los usa.
            std::printf("  %-14s AVISO: los NaN tienen otros bits que en la referencia (no falla)\n", name.c_str());
            continue;
        }
        ++bad;
        unsigned first = 0, count = 0;
        for (unsigned i = 0; i < r.chunks.size(); ++i)
            if (it->second[i + 1] != r.chunks[i]) { if (!count) first = i; ++count; }
        std::printf("  %-14s DISTINTO en %u de %zu tramos (el primero: %u)\n", name.c_str(), count,
                    r.chunks.size(), first);
        if (name != "fsca" && name != "nan-bits") {
            // Los casos del primer tramo distinto, para compararlos con --dump en el sistema de referencia.
            for (const Block& b : blocks())
                if (b.name == name) {
                    // 0.9.14: el tramo entero (1024 casos), para encontrar en el registro los que cambian.
                    std::printf("columnas de out: %s\n", b.name.rfind("single", 0) == 0
                                    ? "fadd fsub fmul fdiv fsqrt fsrra fmac ftrc float fcmp fcnvsd"
                                    : b.name.rfind("double", 0) == 0 ? "fadd fsub fmul fdiv fsqrt ftrc float fcnvds fcmp"
                                    : b.name.rfind("tiny", 0) == 0 ? "fmul fdiv fmac d2f d2f(-)"
                                    : b.name.rfind("vector", 0) == 0 ? "fr0..fr15 tras fipr, fipr, ftrv"
                                                                     : "addc t subc t addv t subv t shad shld rotcl t div1 t sr dmuls mac.l");
                    run_block(b, static_cast<int>(first));
                }
        }
    }
    std::printf(bad ? "RESULTADO: %d bloque(s) distintos de la referencia\n" : "RESULTADO: todo igual a la referencia\n", bad);
    return bad ? 1 : 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 4 && std::strcmp(argv[1], "--dump") == 0) {
        for (const Block& b : blocks())
            if (b.name == argv[2]) run_block(b, std::atoi(argv[3]));
        return 0;
    }
    const auto m = run_all();
    if (argc >= 3 && std::strcmp(argv[1], "--check") == 0) return check(m, argv[2]);
    print(m);
    return 0;
}
