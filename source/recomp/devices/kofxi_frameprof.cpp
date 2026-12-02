// Desglose del tiempo de cada cuadro real (9.9.2). Ver kofxi_frameprof.h.
#include "kofxi_frameprof.h"

#include "kofxi_net.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

namespace {

constexpr int kParts = 6;
const char* const kName[kParts] = {"juego", "rollback", "espera red", "dibujar", "presentar", "guardar"};
constexpr double kSlowMs = 16.7;      // un cuadro a 60 Hz
constexpr unsigned kWindow = 1800;    // una linea cada 30 s de juego
constexpr unsigned kWorst = 12;
constexpr int kBins = 400;            // histograma de 0,25 ms hasta 100 ms

struct Frame {
    std::uint64_t frame = 0;
    double total = 0;
    std::array<double, kParts> part{};
};

struct Acc {
    std::uint64_t frames = 0, slow = 0, slow_by[kParts] = {}, over25 = 0, over33 = 0, over50 = 0;
    double sum[kParts] = {}, max[kParts] = {}, total = 0, total_max = 0;
    std::uint64_t sleeps = 0, sleep_late = 0;
    double sleep_want = 0, sleep_got = 0, sleep_over_max = 0;
    std::vector<std::uint32_t> hist = std::vector<std::uint32_t>(kBins + 1, 0);
    void clear() { *this = Acc{}; }
};

struct State {
    double host[kProfHostParts] = {};
    double last_stall = 0, last_rb = 0, last_save = 0;
    bool primed = false;
    Acc win, all;
    std::vector<Frame> worst;
    std::uint64_t skipped_pauses = 0;
} P;

// Causa principal de un cuadro lento: la parte que mas se pasa de su promedio (el juego siempre es la
// parte mas grande; lo que importa es que subio).
int main_cause(const Frame& f, const Acc& base) {
    int big = 0;
    double best = -1e9;
    for (int i = 0; i < kParts; ++i) {
        const double avg = base.frames ? base.sum[i] / static_cast<double>(base.frames) : 0.0;
        if (f.part[i] - avg > best) {
            best = f.part[i] - avg;
            big = i;
        }
    }
    return big;
}

void add(Acc& a, const Frame& f, int cause) {
    ++a.frames;
    a.total += f.total;
    a.total_max = std::max(a.total_max, f.total);
    for (int i = 0; i < kParts; ++i) {
        a.sum[i] += f.part[i];
        a.max[i] = std::max(a.max[i], f.part[i]);
    }
    const int bin = std::min(kBins, static_cast<int>(f.total * 4.0));
    ++a.hist[static_cast<std::size_t>(bin)];
    if (f.total > kSlowMs) {
        ++a.slow;
        ++a.slow_by[cause];
        if (f.total > 25) ++a.over25;
        if (f.total > 33.3) ++a.over33;
        if (f.total > 50) ++a.over50;
    }
}

double percentile(const Acc& a, double q) {
    if (!a.frames) return 0;
    const auto want = static_cast<std::uint64_t>(q * static_cast<double>(a.frames));
    std::uint64_t seen = 0;
    for (int i = 0; i <= kBins; ++i) {
        seen += a.hist[static_cast<std::size_t>(i)];
        if (seen > want) return (i + 1) / 4.0;
    }
    return kBins / 4.0;
}

void print(const char* head, const Acc& a) {
    if (!a.frames) return;
    const double n = static_cast<double>(a.frames);
    std::fprintf(stderr,
                 "%s: %llu cuadros, prom %.1f ms (p95 %.1f, p99 %.1f, max %.1f); lentos (>16.7 ms) %llu (%.1f%%; "
                 ">25 ms %llu, >33 ms %llu, >50 ms %llu)\n",
                 head, (unsigned long long)a.frames, a.total / n, percentile(a, 0.95), percentile(a, 0.99), a.total_max,
                 (unsigned long long)a.slow, 100.0 * static_cast<double>(a.slow) / n, (unsigned long long)a.over25,
                 (unsigned long long)a.over33, (unsigned long long)a.over50);
    std::fprintf(stderr, "  promedio por cuadro:");
    for (int i = 0; i < kParts; ++i) std::fprintf(stderr, " %s %.2f ms (max %.1f)%s", kName[i], a.sum[i] / n, a.max[i], i + 1 < kParts ? "," : "\n");
    if (a.slow) {
        std::fprintf(stderr, "  lentos por causa principal:");
        for (int i = 0; i < kParts; ++i) std::fprintf(stderr, " %s %llu%s", kName[i], (unsigned long long)a.slow_by[i], i + 1 < kParts ? "," : "\n");
    }
    if (a.sleeps)
        std::fprintf(stderr, "  espera del ritmo: pedida prom %.2f ms, real %.2f ms; mas de 2 ms de mas %llu veces (peor +%.1f ms)\n",
                     a.sleep_want / static_cast<double>(a.sleeps), a.sleep_got / static_cast<double>(a.sleeps),
                     (unsigned long long)a.sleep_late, a.sleep_over_max);
}

}  // namespace

void kofxi_prof_add(int part, double us) {
    if (part >= 0 && part < kProfHostParts) P.host[part] += us;
}

void kofxi_prof_frame(std::uint64_t frame, double work_ms) {
    double stall = 0, rb = 0, save = 0;
    kofxi_net_prof_totals(stall, rb, save);
    Frame f;
    f.frame = frame;
    f.total = work_ms;
    f.part[1] = (rb - P.last_rb) / 1000.0;
    f.part[2] = (stall - P.last_stall) / 1000.0;
    f.part[3] = P.host[kProfRender] / 1000.0;
    f.part[4] = P.host[kProfPresent] / 1000.0;
    f.part[5] = (save - P.last_save) / 1000.0;
    P.last_rb = rb;
    P.last_stall = stall;
    P.last_save = save;
    P.host[kProfRender] = P.host[kProfPresent] = 0;
    if (!P.primed) {  // el primer cuadro no tiene inicio medido
        P.primed = true;
        return;
    }
    // Sin red, mas de 200 ms es una pausa (menu, ventana movida), no un cuadro lento.
    if (work_ms > 200.0 && !kofxi_net_on()) {
        ++P.skipped_pauses;
        return;
    }
    double known = 0;
    for (int i = 1; i < kParts; ++i) known += f.part[i];
    f.part[0] = std::max(0.0, work_ms - known);
    const int cause = main_cause(f, P.all);
    add(P.win, f, cause);
    add(P.all, f, cause);
    if (P.worst.size() < kWorst || f.total > P.worst.back().total) {
        P.worst.push_back(f);
        std::sort(P.worst.begin(), P.worst.end(), [](const Frame& a, const Frame& b) { return a.total > b.total; });
        if (P.worst.size() > kWorst) P.worst.pop_back();
    }
    if (P.win.frames >= kWindow) {
        print("rendimiento 30 s", P.win);
        P.win.clear();
    }
}

void kofxi_prof_sleep(double want_ms, double got_ms) {
    for (Acc* a : {&P.win, &P.all}) {
        ++a->sleeps;
        a->sleep_want += want_ms;
        a->sleep_got += got_ms;
        const double over = got_ms - want_ms;
        if (over > 2.0) ++a->sleep_late;
        a->sleep_over_max = std::max(a->sleep_over_max, over);
    }
}

void kofxi_prof_report() {
    print("rendimiento total", P.all);
    if (P.skipped_pauses) std::fprintf(stderr, "  pausas sin red no contadas: %llu\n", (unsigned long long)P.skipped_pauses);
    if (P.worst.empty() || P.worst.front().total <= kSlowMs) return;
    std::fprintf(stderr, "  peores cuadros:\n");
    for (const auto& f : P.worst) {
        if (f.total <= kSlowMs) break;
        std::fprintf(stderr, "    cuadro %llu: %.1f ms =", (unsigned long long)f.frame, f.total);
        for (int i = 0; i < kParts; ++i) std::fprintf(stderr, " %s %.1f%s", kName[i], f.part[i], i + 1 < kParts ? "," : "\n");
    }
}
