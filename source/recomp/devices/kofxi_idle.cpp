// Salto de la espera activa del planificador cooperativo de KOF XI.
//
// Cuando el juego termina el trabajo de un cuadro, su tarea 4 da vueltas en 0x8C023240: recorre
// 16 manejadores sin trabajo, cede el turno (0x8C023128), se lo devuelve a si misma (0x8C023040)
// y vuelve a empezar. Medido en el escenario de 10.000 cuadros: el 85 % de los ciclos emulados.
// Entre dos eventos del planificador cada vuelta es identica a la anterior: mismos registros,
// misma RAM salvo la palabra de la tabla 0x8C13D250 en la que 0x8C023040 anota la hora del
// TMU0, y la misma duracion en ciclos.
//
// La regla: si la vuelta que acaba de terminar fue una vuelta vacia (mismos registros y pila en
// las dos cabeceras, un solo acceso a dispositivo -la lectura de TCNT0-, ninguna interrupcion y
// ningun evento vencido durante ella), la siguiente parte de exactamente el mismo estado y por
// tanto la repite. Se avanzan entonces N vueltas enteras que terminan antes del proximo evento:
// c.cycles += N * D y se escribe la hora que la ultima de ellas habria anotado. La vuelta que
// cruza el evento se ejecuta siempre de verdad, con lo que el sondeo y la entrega de
// interrupciones ocurren en el mismo punto y con el mismo reloj que sin el salto.
//
// KOFXI_IDLE_SKIP: 0 desactiva el salto (las estadisticas se calculan igual), 3 por defecto. 1
// modo conservador descrito arriba, 2 experimental: tambien salta tras una vuelta en la que se
// procesaron eventos del planificador sin entregar interrupciones. 3 experimental: ademas de lo
// anterior, cruza los eventos sin ejecutar la vuelta que los contiene; procesa uno a uno los
// eventos de esa vuelta y, si alguno deja una interrupcion lista para entregarse, se detiene antes
// de ella y ejecuta la vuelta de verdad con el sondeo armado en el instante de ese evento.
// KOFXI_IDLE_HASH=ruta: en cada cuadro, en un punto fijo del programa del juego (la cesion del
// turno de la tarea 3 tras su trabajo, 0x8C023176), escribe ciclos y una huella de CPU, RAM,
// VRAM y RAM de sonido. Dos corridas equivalentes producen archivos identicos.
// KOFXI_IDLE_HASH_EVERY=N: solo uno de cada N cuadros (por defecto todos).

#include "kofxi_frameprof.h"
#include "kofxi_framedata.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <functional>
#include <map>
#include <string>
#include <vector>

void kofxi_ring_report();  // kofxi_state.cpp

#include "kofxi_input_snap.h"
#include "kofxi_net.h"
#include "kofxi_replay.h"
#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ctx.h"
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/system.h"

using dream::sh4::Ctx;

namespace {

constexpr std::uint32_t kTickTable = 0x8C13D250u;     // hora del ultimo turno de cada tarea
constexpr std::uint32_t kTickWritePc = 0x8C02307Au;   // mov.l r0,@r8 en 0x8C023040
constexpr std::uint32_t kFramePointEntry = 0x8C023128u;  // entrada de la cesion (punto de estado)
constexpr std::uint32_t kFramePointPr = 0x8C023176u;  // tarea 3 cede tras el trabajo del cuadro
constexpr std::uint64_t kMaxSkip = 1u << 20;

struct State {
    bool init = false;
    int mode = 3;
    dream::System* sys = nullptr;
    std::uint64_t dev = 0;  // accesos a dispositivo (on_device_access)

    // Ultima lectura de la hora por 0x8C023040.
    std::uint64_t tick_seen = 0, tick_time = 0;
    std::uint32_t tick_value = 0, tick_addr = 0;
    bool tick_time_valid = false;

    // Cabecera anterior.
    bool prev_valid = false;
    std::uint64_t prev_cycles = 0, prev_deadline = 0, prev_dev = 0, prev_irq = 0, prev_tick_seen = 0;
    std::uint32_t prev_sp = 0, prev_idx = 0;
    Ctx prev_ctx{};

    // Comprobacion de la prediccion de TCNT0 tras un salto.
    bool check_pending = false;
    std::uint64_t check_t = 0, check_limit = 0, check_seen = 0;
    std::uint32_t check_tcnt = 0;
    unsigned check_shift = 0;

    // Estadisticas.
    std::uint64_t heads = 0, idle = 0, skips = 0, skipped = 0, would_skip = 0, checks = 0,
                  mismatches = 0, frames = 0, idle_after_event = 0;

    std::FILE* hash_out = nullptr;
    std::FILE* hash2_out = nullptr;  // KOFXI_IDLE_HASH2: la misma huella sin el anillo del DSP
    std::uint64_t hash_every = 1, frame_calls = 0;

    // Modo 3.
    std::uint64_t crossings = 0, bails = 0, fixups = 0, stale = 0, partial = 0, nounmask = 0;
    std::uint64_t unmask_time = 0;
    bool fixup_pending = false;
    std::uint32_t fixup_value = 0;
} S;

// Prueba de guardado/carga (KOFXI_STATE_TEST=primer,K,periodo,veces). Guarda en el punto de cuadro
// numero primer, corre K cuadros y toma el estado A; carga lo guardado, vuelve a correr K cuadros y
// toma B. A y B deben ser identicos byte a byte. Se repite cada periodo cuadros.
struct StateTest {
    bool on = false, init = false;
    std::uint64_t first = 0, k = 60, period = 600, times = 5, done = 0;
    std::uint64_t calls = 0, saved_at = 0, next_save = 0, saved_frame_calls = 0;
    int phase = 0;  // 0 esperando, 1 primera pasada, 2 segunda pasada
    bool skip_once = false;
    unsigned ring = 0;  // KOFXI_STATE_RING: ranuras del anillo (0 = copia completa)
    unsigned ring_slot = 0;
    bool reported = false;
    std::vector<std::uint8_t> snap, a, b;
    double save_us = 0, load_us = 0;
    unsigned ok = 0, bad = 0;
} T;

bool same_ctx(const Ctx& a, const Ctx& b) {
    constexpr std::size_t pc = offsetof(Ctx, pc), pr = offsetof(Ctx, pr), cyc = offsetof(Ctx, cycles);
    const auto* x = reinterpret_cast<const unsigned char*>(&a);
    const auto* y = reinterpret_cast<const unsigned char*>(&b);
    return std::memcmp(x, y, pc) == 0 && std::memcmp(x + pr, y + pr, cyc - pr) == 0;
}

unsigned tmu0_shift() {
    const unsigned mode = S.sys->tmu.tcr(0) & 7u;
    return mode <= 4 ? 4 + 2 * mode : 4;  // igual que Tmu::update_mode
}

void rollback_report();
void lagtest_report();
void runahead_report();
void write_net_hashes();
}  // namespace
namespace dream::aica { extern bool g_mixer_skip_dsp, g_mixer_quiet; }
namespace dream::sh4 { extern std::uint64_t g_nonlocal_count, g_nonlocal_ns; }
bool kofxi_dsp_ring_range(dream::System& sys, std::uint32_t& start, std::uint32_t& bytes);
void kofxi_dsp_keep_capture(dream::System& sys);
void kofxi_dsp_keep_restore(dream::System& sys);
extern std::uint64_t g_dsp_keep_restored, g_dsp_keep_skipped;
namespace {
void report() {
    if (dream::sh4::g_nonlocal_count)
        std::fprintf(stderr,
                     "kofxi excepciones: %llu salidas por excepcion (cambio de tarea), %.1f por cuadro, "
                     "%.1f us cada una, %.2f s en total\n",
                     (unsigned long long)dream::sh4::g_nonlocal_count,
                     S.sys ? double(dream::sh4::g_nonlocal_count) / std::max<std::uint64_t>(1, S.sys->spg.frames()) : 0.0,
                     double(dream::sh4::g_nonlocal_ns) / 1000.0 / double(dream::sh4::g_nonlocal_count),
                     double(dream::sh4::g_nonlocal_ns) / 1e9);
    rollback_report();
    lagtest_report();
    runahead_report();
    kofxi_prof_report();
    kofxi_ring_report();  // final del anillo (si se uso)
    std::fprintf(stderr,
                 "kofxi idle: mode=%d heads=%llu idle=%llu idle_after_event=%llu skips=%llu "
                 "skipped=%llu would_skip=%llu checks=%llu mismatches=%llu frames_hashed=%llu "
                 "crossings=%llu bails=%llu fixups=%llu stale=%llu partial=%llu nounmask=%llu\n",
                 S.mode, (unsigned long long)S.heads, (unsigned long long)S.idle,
                 (unsigned long long)S.idle_after_event, (unsigned long long)S.skips,
                 (unsigned long long)S.skipped, (unsigned long long)S.would_skip,
                 (unsigned long long)S.checks, (unsigned long long)S.mismatches,
                 (unsigned long long)S.frames, (unsigned long long)S.crossings,
                 (unsigned long long)S.bails, (unsigned long long)S.fixups,
                 (unsigned long long)S.stale, (unsigned long long)S.partial,
                 (unsigned long long)S.nounmask);
    kofxi_net_finish();  // ultimas entradas al rival, resumen y entradas de la sesion
    write_net_hashes();
    if (S.hash_out) std::fclose(S.hash_out);
    S.hash_out = nullptr;
    if (S.hash2_out) std::fclose(S.hash2_out);
    S.hash2_out = nullptr;
}

bool g_idle_rebind = false;  // maquina nueva: S.sys se vuelve a tomar de los ganchos

void initialize() {
    S.init = true;
    if (const char* v = std::getenv("KOFXI_IDLE_SKIP"); v && *v) S.mode = std::atoi(v);
    S.sys = dynamic_cast<dream::System*>(dream::sh4::hooks());
    if (!S.sys) {
        std::fprintf(stderr, "kofxi idle: no System hooks; idle skip disabled\n");
        S.mode = 0;
        return;
    }
    auto previous = std::move(S.sys->memory.on_device_access);
    S.sys->memory.on_device_access = [previous] {
        ++S.dev;
        if (previous) previous();
    };
    if (const char* p = std::getenv("KOFXI_IDLE_HASH"); p && *p) {
        S.hash_out = std::fopen(p, "w");
        if (S.hash_out) std::fprintf(S.hash_out, "# n cycles hash\n");
        if (const char* p2 = std::getenv("KOFXI_IDLE_HASH2"); p2 && *p2) {
            S.hash2_out = std::fopen(p2, "w");
            if (S.hash2_out) std::fprintf(S.hash2_out, "# n cycles hash\n");
        }
        if (const char* e = std::getenv("KOFXI_IDLE_HASH_EVERY"); e && std::atoi(e) > 0)
            S.hash_every = static_cast<std::uint64_t>(std::atoi(e));
    }
    std::atexit(report);
}

std::uint64_t mix(std::uint64_t h, const unsigned char* p, std::size_t n) {
    std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        std::uint64_t w;
        std::memcpy(&w, p + i, 8);
        h = (h ^ w) * 0x100000001B3ull;
        h ^= h >> 29;
    }
    for (; i < n; ++i) h = (h ^ p[i]) * 0x100000001B3ull;
    return h;
}

}  // namespace

// Lectura de TCNT0 en timer_get_ticks (0x8C021DFE): hora exacta de la lectura.
void kofxi_idle_tick_time(Ctx& c) {
    if (c.pr != kTickWritePc) return;
    S.tick_time = c.cycles;
    S.tick_time_valid = true;
}

// 0x8C02314E: vuelta de 0x8C022C0C, que restaura IMASK. El sondeo forzado por esa escritura de SR
// es el primer punto de la vuelta donde una interrupcion ya pendiente se entregaria.
void kofxi_idle_unmask(Ctx& c) { S.unmask_time = c.cycles; }

// 0x8C02307A: r0 = hora leida, r8 = &tabla[tarea].
void kofxi_idle_tick(Ctx& c) {
    if (!S.tick_time_valid) return;
    S.tick_time_valid = false;
    if (S.fixup_pending) {
        // Vuelta real tras detenerse ante un evento posterior a la lectura de TCNT0: el reloj del
        // planificador ya estaba en ese evento, asi que la lectura vio un instante posterior.
        // Se escribe la hora que se habria leido en su momento.
        S.fixup_pending = false;
        c.r[0] = S.fixup_value;
        ++S.fixups;
    }
    ++S.tick_seen;
    S.tick_value = c.r[0];
    S.tick_addr = c.r[8];
}

namespace {

void write_tick(Ctx& c, dream::Memory& m, std::uint32_t tcnt) {
    (void)c;
    m.write32_at(kTickWritePc, S.tick_addr, ~tcnt);
}

// Modo 3. La vuelta anterior fue una vuelta vacia; la de ahora (y las siguientes) son replicas.
// Devuelve true si avanzo el reloj (con o sin detenerse ante una interrupcion).
bool cross_events(Ctx& c, dream::Memory& m, std::uint64_t head) {
    auto& sched = S.sys->sched;
    const std::uint64_t d = head - S.prev_cycles;
    if (d == 0 || S.tick_time < S.prev_cycles || S.tick_time - S.prev_cycles >= d) return false;
    const std::uint64_t off = S.tick_time - S.prev_cycles;
    // Un evento procesado por adelantado deja su interrupcion pendiente antes de tiempo; el sondeo
    // forzado al restaurar IMASK la entregaria antes que la vuelta real. Solo se cruzan eventos
    // que caen antes de ese punto; si hay uno despues, la vuelta se ejecuta de verdad.
    if (S.unmask_time <= S.prev_cycles || S.unmask_time - S.prev_cycles >= off) {
        ++S.nounmask;
        return false;
    }
    const std::uint64_t safe_off = S.unmask_time - S.prev_cycles;
    // El sondeo debe estar armado en el proximo evento; si no, los eventos se procesarian en
    // lecturas de dispositivo y la regla de entrega cambia. Se deja al modo 2.
    if (c.next_event != sched.next_deadline() || c.next_event <= head) {
        ++S.stale;
        return false;
    }
    if (sched.now() < head) sched.advance_to(head);
    bool moved = false;
    for (unsigned guard = 0; guard < 4096; ++guard) {
        const std::uint64_t cstart = c.cycles;
        const std::uint64_t e = sched.next_deadline();
        if (e > cstart + d) {
            // Vueltas enteras antes del evento.
            const std::uint64_t n = std::min<std::uint64_t>((e - 1 - cstart) / d, kMaxSkip);
            const std::uint64_t t_last = cstart + (n - 1) * d + off;
            sched.advance_to(t_last);
            write_tick(c, m, S.sys->tmu.tcnt(0));
            c.cycles = cstart + n * d;
            S.skipped += n;
            ++S.skips;
            moved = true;
            continue;
        }
        // Vuelta que contiene al menos un evento: [cstart, cstart + d].
        const std::uint64_t t_read = cstart + off, end = cstart + d, t_safe = cstart + safe_off;
        for (;;) {
            const std::uint64_t nd = sched.next_deadline();
            if (nd > end) break;
            if (nd > t_safe) {
                // Evento tras el desenmascarado: la vuelta corre de verdad desde cstart. El reloj
                // del planificador queda <= t_safe < lectura de TCNT0, unico acceso de la vuelta.
                c.next_event = nd;
                ++S.partial;
                return moved;
            }
            sched.advance_to(nd);
            if (S.sys->intc.select(dream::sh4::read_sr(c))) {
                // Interrupcion lista antes del desenmascarado: la vuelta real la entrega en el
                // mismo punto que sin el salto (primer sondeo >= nd, o el forzado por IMASK).
                c.next_event = nd;
                ++S.bails;
                return true;
            }
        }
        sched.advance_to(t_read);
        const std::uint32_t tcnt = S.sys->tmu.tcnt(0);
        sched.advance_to(end);
        write_tick(c, m, tcnt);
        c.cycles = end;
        c.next_event = sched.next_deadline();
        ++S.crossings;
        moved = true;
    }
    return moved;
}

}  // namespace

// Cabecera del bucle de la tarea (0x8C02324C).
bool kofxi_idle_head(Ctx& c, dream::Memory& m) {
    if (!S.init) initialize();
    else if (g_idle_rebind) {
        g_idle_rebind = false;
        S.sys = dynamic_cast<dream::System*>(dream::sh4::hooks());
    }
    if (!S.sys) return false;
    ++S.heads;
    const std::uint32_t sp = c.r[15];
    const std::uint32_t idx = m.read32_fast(sp + 4u);
    const std::uint64_t irq = S.sys->interrupts_delivered;
    const std::uint64_t dev = S.dev;
    const std::uint64_t deadline = std::min<std::uint64_t>(c.next_event, S.sys->sched.next_deadline());
    const std::uint64_t now = c.cycles;

    // Prediccion pendiente: la vuelta real que siguio al salto leyo la hora en tick_time.
    if (S.check_pending && S.tick_seen == S.check_seen + 1) {
        if (S.tick_time < S.check_limit) {
            const std::uint32_t expect =
                S.check_tcnt - static_cast<std::uint32_t>((S.tick_time >> S.check_shift) -
                                                          (S.check_t >> S.check_shift));
            ++S.checks;
            if (~S.tick_value != expect) {
                ++S.mismatches;
                if (S.mismatches == 1)
                    std::fprintf(stderr, "kofxi idle: TCNT0 prediction mismatch at %llu; skip off\n",
                                 (unsigned long long)S.tick_time);
                if (S.mode != 0) S.mode = -S.mode;  // queda registrado y desactivado
            }
        }
    }
    S.check_pending = false;

    bool idle = false, after_event = false;
    if (S.prev_valid && idx == S.prev_idx && sp == S.prev_sp && irq == S.prev_irq &&
        dev - S.prev_dev == 1 && S.tick_seen - S.prev_tick_seen == 1 &&
        S.tick_addr == kTickTable + 4u * idx && same_ctx(c, S.prev_ctx)) {
        if (S.prev_deadline > now) idle = true;
        else after_event = true;  // hubo eventos durante la vuelta, sin interrupciones
    }
    if (idle) ++S.idle;
    if (after_event) ++S.idle_after_event;

    bool crossed = false;
    if (S.mode >= 3 && (idle || after_event)) crossed = cross_events(c, m, now);

    std::uint64_t n = 0;
    const bool may_skip = idle || (after_event && (S.mode >= 2));
    if (!crossed && (idle || after_event) && deadline > now) {
        const std::uint64_t d = now - S.prev_cycles;
        if (d > 0 && deadline - now > d) {
            n = std::min<std::uint64_t>((deadline - 1 - now) / d, kMaxSkip);
            if (n && idle) S.would_skip += n;
            if (n && may_skip && S.mode > 0) {
                const unsigned s = tmu0_shift();
                const std::uint32_t tcnt_prev = ~S.tick_value;
                const std::uint64_t t_last = S.tick_time + n * d;
                const std::uint32_t tcnt_last =
                    tcnt_prev - static_cast<std::uint32_t>((t_last >> s) - (S.tick_time >> s));
                m.write32_at(kTickWritePc, S.tick_addr, ~tcnt_last);
                c.cycles += n * d;
                ++S.skips;
                S.skipped += n;
                S.check_pending = true;
                S.check_t = S.tick_time;
                S.check_tcnt = tcnt_prev;
                S.check_shift = s;
                S.check_limit = deadline;
                S.check_seen = S.tick_seen;
            } else {
                n = 0;
            }
        } else {
            n = 0;
        }
    }

    S.prev_valid = true;
    S.prev_cycles = c.cycles;
    S.prev_deadline = crossed ? std::min<std::uint64_t>(c.next_event, S.sys->sched.next_deadline())
                              : deadline;
    S.prev_dev = dev;
    S.prev_irq = irq;
    S.prev_tick_seen = S.tick_seen;
    S.prev_sp = sp;
    S.prev_idx = idx;
    std::memcpy(static_cast<void*>(&S.prev_ctx), &c, sizeof(Ctx));
    return n != 0 || crossed;
}

// Punto fijo por cuadro para comparar corridas (KOFXI_IDLE_HASH).
bool kofxi_state_save(dream::System& sys, std::vector<std::uint8_t>& out);
bool kofxi_ring_save(dream::System& sys, unsigned slot, unsigned count);
bool kofxi_ring_load(dream::System& sys, unsigned slot);
void kofxi_ring_report();
void kofxi_state_load(dream::System& sys, const std::vector<std::uint8_t>& in);
[[noreturn]] void kofxi_state_resume(dream::System& sys, std::uint32_t pc);
const char* kofxi_state_section_at(std::size_t offset);

void kofxi_idle_new_session() { g_idle_rebind = true; }

void kofxi_idle_state_reset() {
    S.prev_valid = false;
    S.check_pending = false;
    S.fixup_pending = false;
    S.tick_time_valid = false;
}

namespace {
double now_us() {
    return std::chrono::duration<double, std::micro>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

// Devuelve true si este cuadro no debe entrar en la huella (pasada descartada o re-entrada).
bool state_test(Ctx& c) {
    if (!T.init) {
        T.init = true;
        if (const char* e = std::getenv("KOFXI_STATE_TEST"); e && *e) {
            unsigned long long v[4] = {0, 60, 600, 5};
            std::sscanf(e, "%llu,%llu,%llu,%llu", &v[0], &v[1], &v[2], &v[3]);
            T.on = true;
            T.first = v[0];
            T.k = v[1] ? v[1] : 1;
            T.period = std::max<unsigned long long>(v[2], T.k + 1);
            T.times = v[3] ? v[3] : 1;
            T.next_save = T.first;
            if (const char* r = std::getenv("KOFXI_STATE_RING"); r && *r) {
                T.ring = static_cast<unsigned>(std::atoi(r));
                if (T.ring && T.k >= T.ring) T.k = T.ring - 1;  // el estado debe seguir en el anillo
            }
            std::fprintf(stderr, "kofxi state test: primer=%llu K=%llu periodo=%llu veces=%llu\n",
                         v[0], (unsigned long long)T.k, (unsigned long long)T.period,
                         (unsigned long long)T.times);
        }
    }
    if (!T.on || !S.sys) return false;
    if (T.skip_once) {  // re-entrada de la cesion recien restaurada: ya se conto
        T.skip_once = false;
        return true;
    }
    const std::uint64_t call = T.calls++;
    c.pc = kFramePointEntry;  // igual en ambas pasadas
    // Modo anillo: como en el rollback, se guarda en cada cuadro (ranura = cuadro % ranuras).
    const bool ring_ok = T.ring && call + 2ull * T.ring >= T.first &&
                         kofxi_ring_save(*S.sys, static_cast<unsigned>(call % T.ring), T.ring);
    if (T.phase == 0 && T.done < T.times && call >= T.next_save) {
        if (T.ring) {
            if (!ring_ok) return false;
            T.ring_slot = static_cast<unsigned>(call % T.ring);
        } else {
            const double t0 = now_us();
            if (!kofxi_state_save(*S.sys, T.snap)) return false;  // reintenta en el proximo cuadro
            T.save_us += now_us() - t0;
        }
        T.saved_at = call;
        T.saved_frame_calls = S.frame_calls;
        T.phase = 1;
        return false;
    }
    if (T.phase == 1 && call == T.saved_at + T.k) {
        kofxi_state_save(*S.sys, T.a);
        const double t0 = now_us();
        if (T.ring) {
            if (!kofxi_ring_load(*S.sys, T.ring_slot)) {
                std::fprintf(stderr, "kofxi state test: la ranura %u ya no es valida\n", T.ring_slot);
                T.on = false;
                return true;
            }
        } else {
            kofxi_state_load(*S.sys, T.snap);
        }
        T.load_us += now_us() - t0;
        T.phase = 2;
        T.calls = T.saved_at + 1;
        T.skip_once = true;
        S.frame_calls = T.saved_frame_calls + 1;  // la huella sigue desde el cuadro guardado
        kofxi_state_resume(*S.sys, kFramePointEntry);
    }
    if (T.phase == 1) return true;  // pasada que se descartara: fuera de la huella
    if (T.phase == 2 && call == T.saved_at + T.k) {
        kofxi_state_save(*S.sys, T.b);
        ++T.done;
        T.phase = 0;
        T.next_save = T.saved_at + T.period;
        std::size_t diff = 0;
        const std::size_t n = std::min(T.a.size(), T.b.size());
        while (diff < n && T.a[diff] == T.b[diff]) ++diff;
        if (diff == n && T.a.size() == T.b.size()) {
            ++T.ok;
            std::fprintf(stderr, "kofxi state test %llu: IDENTICO (cuadro %llu -> %llu, %zu bytes)\n",
                         (unsigned long long)T.done, (unsigned long long)T.saved_at,
                         (unsigned long long)(T.saved_at + T.k), T.a.size());
        } else {
            ++T.bad;
            std::size_t ndiff = 0;
            for (std::size_t i = 0; i < n; ++i) ndiff += T.a[i] != T.b[i];
            std::fprintf(stderr,
                         "kofxi state test %llu: DISTINTO (cuadro %llu -> %llu) primer byte %zu en [%s], "
                         "%zu bytes distintos, tamanos %zu/%zu\n",
                         (unsigned long long)T.done, (unsigned long long)T.saved_at,
                         (unsigned long long)(T.saved_at + T.k), diff, kofxi_state_section_at(diff),
                         ndiff, T.a.size(), T.b.size());
            // Las primeras secciones distintas, para saber que dispositivo falta.
            const char* last = nullptr;
            unsigned shown = 0;
            for (std::size_t i = diff; i < n && shown < 12; ++i) {
                if (T.a[i] == T.b[i]) continue;
                const char* sec = kofxi_state_section_at(i);
                if (sec != last) {
                    std::fprintf(stderr, "kofxi state test:   difiere [%s] desde byte %zu\n", sec, i);
                    last = sec;
                    ++shown;
                }
            }
        }
        if (T.done == T.times)
            std::fprintf(stderr, "kofxi state test: RESULTADO %u identicos, %u distintos; guardar %.0f us, cargar %.0f us (promedio)\n",
                         T.ok, T.bad, T.save_us / T.done, T.load_us / T.done);
        if (T.done == T.times && T.ring) kofxi_ring_report();
    }

    return false;
}

// Rollback de prueba (KOFXI_ROLLBACK=N[,cada]): como la sesion de estres de GekkoNet, sin red.
// Guarda el estado en cada punto de cuadro (anillo de N+2 ranuras) y, en cada cuadro nuevo (o cada
// "cada" cuadros), carga el de N cuadros atras y vuelve a simular esos N cuadros sin dibujar, sin
// sonido y sin esperar. Las entradas del guion dependen del numero de cuadro, que vuelve con el
// estado, asi que la re-simulacion recibe las mismas entradas. Si todo queda en el estado, la
// huella es identica a la de una corrida sin rollback. Mide cuanto cuesta re-simular un cuadro.
struct Rollback {
    bool on = false, init = false, resim = false, skip_once = false, dsp_keep = false, mix_quiet = false;
    unsigned n = 0, every = 1, ring = 0;
    std::uint64_t f = 0, frontier = 0;
    std::vector<std::uint64_t> slot_frame;
    std::vector<KofxiInputSnap> slot_input;  // entradas del host en ese punto de cuadro
    // Medicion.
    std::uint64_t real = 0, rollbacks = 0, resim_frames = 0, save_fail = 0, no_slot = 0;
    double episode_t0 = 0, episode_us = 0, episode_max_us = 0, load_us = 0;
    std::uint64_t episode_frontier = 0;
    struct Window { double us = 0, max_us = 0; std::uint64_t n = 0; };
    std::vector<Window> windows;  // por tramo de 600 cuadros nuevos
} B;

constexpr std::uint64_t kNoFrame = ~0ull;

void rollback_init() {
    B.init = true;
    if (const char* off = std::getenv("KOFXI_DSP_OFF"); off && *off == '1') {
        dream::aica::g_mixer_skip_dsp = true;
        std::fprintf(stderr, "kofxi: DSP de efectos apagado (prueba)\n");
    }
    const char* e = std::getenv("KOFXI_ROLLBACK");
    if (!e || !*e) return;
    unsigned n = 0, every = 1;
    std::sscanf(e, "%u,%u", &n, &every);
    if (n == 0) return;
    B.on = true;
    B.n = std::min(n, 30u);
    B.every = every ? every : 1;
    B.ring = B.n + 2;
    B.slot_frame.assign(B.ring, kNoFrame);
    B.slot_input.assign(B.ring, KofxiInputSnap{});
    if (const char* k = std::getenv("KOFXI_DSP_KEEP"); k && *k == '1') B.dsp_keep = true;
    if (const char* q = std::getenv("KOFXI_MIX_QUIET"); q && *q == '1') B.mix_quiet = true;
    std::fprintf(stderr, "kofxi rollback: re-simular %u cuadros cada %u cuadro(s), anillo de %u%s\n",
                 B.n, B.every, B.ring, std::getenv("KOFXI_DSP_KEEP") ? ", DSP fuera del rollback" : "");
    if (B.mix_quiet) std::fprintf(stderr, "kofxi rollback: canales sin mezcla al re-simular\n");
}

// Antes de la huella. Devuelve true si esta visita no debe entrar en la huella (re-simulacion o
// re-entrada justo despues de cargar).
bool rollback_pre(Ctx& c) {
    if (!B.init) rollback_init();
    if (!B.on || !S.sys) return false;
    if (B.skip_once) {  // re-entrada del punto recien cargado: ya se guardo en su momento
        B.skip_once = false;
        return true;
    }
    const std::uint64_t f = B.f++;
    c.pc = kFramePointEntry;  // igual en todas las pasadas
    const unsigned slot = static_cast<unsigned>(f % B.ring);
    if (kofxi_ring_save(*S.sys, slot, B.ring)) {
        B.slot_frame[slot] = f;
        B.slot_input[slot] = kofxi_input_capture();
    } else {
        B.slot_frame[slot] = kNoFrame;
        ++B.save_fail;
    }
    if (f < B.frontier) {  // visita repetida: re-simulacion
        ++B.resim_frames;
        if (f + 1 == B.frontier) {  // volvimos al cuadro donde empezo el rollback
            B.resim = false;
            if (B.dsp_keep) dream::aica::g_mixer_skip_dsp = false;
            if (B.mix_quiet) dream::aica::g_mixer_quiet = false;
            const double dt = now_us() - B.episode_t0;
            B.episode_us += dt;
            B.episode_max_us = std::max(B.episode_max_us, dt);
            const std::size_t w = static_cast<std::size_t>(B.episode_frontier / 600);
            if (B.windows.size() <= w) B.windows.resize(w + 1);
            B.windows[w].us += dt;
            B.windows[w].max_us = std::max(B.windows[w].max_us, dt);
            ++B.windows[w].n;
        }
        return true;
    }
    B.frontier = f + 1;
    ++B.real;
    return false;
}

// Despues de la huella, solo en cuadros nuevos: dispara el rollback.
void rollback_post() {
    if (!B.on || B.resim || !S.sys) return;
    const std::uint64_t f = B.frontier - 1;
    if (f < B.n || f % B.every) return;
    const std::uint64_t target = f - B.n;
    const unsigned slot = static_cast<unsigned>(target % B.ring);
    if (B.slot_frame[slot] != target) {
        ++B.no_slot;
        return;
    }
    const double t0 = now_us();
    if (B.dsp_keep) kofxi_dsp_keep_capture(*S.sys);
    if (!kofxi_ring_load(*S.sys, slot)) {
        ++B.no_slot;
        return;
    }
    if (B.dsp_keep) {
        kofxi_dsp_keep_restore(*S.sys);
        dream::aica::g_mixer_skip_dsp = true;
    }
    if (B.mix_quiet) dream::aica::g_mixer_quiet = true;
    kofxi_input_apply(B.slot_input[slot]);  // las entradas que habia en ese cuadro
    B.load_us += now_us() - t0;
    for (unsigned i = 0; i < B.ring; ++i)  // la carga invalida las ranuras mas nuevas
        if (B.slot_frame[i] != kNoFrame && B.slot_frame[i] > target) B.slot_frame[i] = kNoFrame;
    ++B.rollbacks;
    B.episode_t0 = t0;
    B.episode_frontier = f;
    B.resim = true;
    B.f = target + 1;
    B.skip_once = true;
    kofxi_state_resume(*S.sys, kFramePointEntry);
}

void rollback_report() {
    if (B.dsp_keep)
        std::fprintf(stderr, "kofxi DSP fuera del rollback: estado repuesto %llu veces, omitido %llu\n",
                     (unsigned long long)g_dsp_keep_restored, (unsigned long long)g_dsp_keep_skipped);
    if (!B.on) return;
    const double per_frame = B.rollbacks ? B.episode_us / (double(B.rollbacks) * B.n) / 1000.0 : 0.0;
    std::fprintf(stderr,
                 "kofxi rollback: N=%u, %llu cuadros nuevos, %llu rollbacks, %llu cuadros re-simulados; "
                 "re-simular un cuadro cuesta %.2f ms en promedio (episodio de %u cuadros: prom %.2f ms, "
                 "peor %.2f ms); cargar %.0f us; guardados fallidos %llu, sin ranura %llu\n",
                 B.n, (unsigned long long)B.real, (unsigned long long)B.rollbacks,
                 (unsigned long long)B.resim_frames, per_frame, B.n,
                 B.rollbacks ? B.episode_us / B.rollbacks / 1000.0 : 0.0, B.episode_max_us / 1000.0,
                 B.rollbacks ? B.load_us / B.rollbacks : 0.0, (unsigned long long)B.save_fail,
                 (unsigned long long)B.no_slot);
    for (std::size_t w = 0; w < B.windows.size(); ++w) {
        const auto& x = B.windows[w];
        if (!x.n) continue;
        std::fprintf(stderr, "kofxi rollback tramo %zu (cuadros %zu-%zu): %.2f ms por cuadro re-simulado, peor episodio %.2f ms\n",
                     w, w * 600, w * 600 + 599, x.us / (double(x.n) * B.n) / 1000.0, x.max_us / 1000.0);
    }
}
}  // namespace

namespace {
// Prueba de lag interno (KOFXI_LAGTEST=1, sin red, fase 9.6). Cada vez que P1 aprieta un golpe
// (LP, LK, HP, HK o E) se guarda el estado justo antes del cuadro y se simulan 12 cuadros dos veces,
// sin dibujar ni sonar: una sin la pulsacion y otra con ella. Despues se vuelve al punto guardado y
// el juego sigue con la pulsacion real (un tiron de ~40 ms en pantalla por cada medicion). Se anota
// en que cuadro cambia por primera vez (a) lo que el juego manda a dibujar y (b) la imagen que la
// pantalla mostraria (el bufer que apunta FB_R_SOF1). Si (b) es +1, la pulsacion se ve en el primer
// cuadro posible y el run-ahead no tiene nada que quitar; cada cuadro mas es uno que podria quitar.
}  // namespace
bool kofxi_versus_active();
extern std::uint16_t g_kofxi_lag_watch;
extern bool g_kofxi_lag_seen;
namespace {
struct LagTest {
    bool init = false, on = false, resim = false, skip_once = false;
    int phase = 0;  // 0 esperando una pulsacion, 1 sin pulsacion, 2 con pulsacion
    static constexpr unsigned kK = 12;
    static constexpr std::uint16_t kAttack = 0x0607u;  // blowback, hp, lp (bits 0-2), hk, lk (9, 10)
    unsigned k = 0;
    std::uint16_t prev = 0xFFFFu, bits = 0;
    std::uint64_t f = 0, cooldown_until = 0, press_frame = 0;
    KofxiInputSnap real{}, nopress{}, prev_input{};
    KofxiInputSnap slot_input[2]{};
    bool slot_ok[2]{};
    std::uint64_t disp[3][kK]{}, draw[3][kK]{};
    const std::uint32_t* regs = nullptr;
    struct Buf { std::uint32_t addr = 0; std::uint64_t h = 0; };
    Buf bufs[4], slot_bufs[2][4];
    unsigned next_buf = 0, slot_next[2]{};
    std::uint64_t frame_draw = 0;
    std::vector<int> res_disp, res_draw, res_internal;
    int read_k = -1;
} L;

std::uint64_t lag_fnv(const std::uint32_t* w, std::size_t n) {
    std::uint64_t h = 0xCBF29CE484222325ull;
    for (std::size_t i = 0; i < n; ++i) {
        h ^= w[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

std::uint64_t lag_display_sig() {
    if (!L.regs) return 0;
    const std::uint32_t a = L.regs[0x50 >> 2] & 0x00FFFFFFu;  // FB_R_SOF1
    for (const auto& b : L.bufs)
        if (b.h && b.addr == a) return b.h ^ a;
    return a;
}

const char* lag_button(std::uint16_t bits) {
    if (bits & 4u) return "LP";
    if (bits & 0x400u) return "LK";
    if (bits & 2u) return "HP";
    if (bits & 0x200u) return "HK";
    if (bits & 1u) return "E";
    return "?";
}

int lag_first_diff(const std::uint64_t* a, const std::uint64_t* b) {
    for (unsigned i = 0; i < LagTest::kK; ++i)
        if (a[i] != b[i]) return static_cast<int>(i) + 1;
    return -1;
}

// Devuelve true si esta visita al punto de cuadro es parte de la prueba (fuera de la huella).
//
// 6b: la primera version guardaba en el punto de cuadro en que se detecta la pulsacion, pero para
// entonces el juego ya podia haber leido el mando de ese cuadro (el 64% de las mediciones no vio
// diferencia: las dos pasadas tenian la pulsacion de un cuadro). Ahora se guarda en todos los puntos
// de cuadro y la prueba parte del anterior: la pulsacion queda disponible desde la lectura mas
// temprana posible. "+1" = se ve en el primer cuadro posible; cada cuadro mas, uno que el run-ahead
// podria quitar. Al terminar se repite el cuadro anterior con su entrada real para volver al punto
// exacto en que estaba el juego.
bool lagtest_step() {
    if (!L.init) {
        L.init = true;
        const char* e = std::getenv("KOFXI_LAGTEST");
        L.on = e && *e && *e != '0';
        if (L.on) std::fprintf(stderr, "kofxi lag: prueba de lag interno activa (pulsa golpes sueltos en una pelea)\n");
    }
    if (!L.on || !S.sys) return false;
    if (L.skip_once) {  // re-entrada justo despues de cargar: la entrada ya quedo puesta
        L.skip_once = false;
        L.frame_draw = 0;
        return true;
    }
    auto rolling_save = [](const KofxiInputSnap& cur) {
        const unsigned slot = static_cast<unsigned>(L.f % 2);
        L.slot_ok[slot] = S.sys->nesting == 0 && kofxi_ring_save(*S.sys, slot, 2);
        L.slot_input[slot] = cur;
        if (L.slot_ok[slot]) {
            std::memcpy(L.slot_bufs[slot], L.bufs, sizeof L.bufs);
            L.slot_next[slot] = L.next_buf;
        }
    };
    auto load_prev = [] {
        const unsigned slot = static_cast<unsigned>((L.f - 1) % 2);
        std::memcpy(L.bufs, L.slot_bufs[slot], sizeof L.bufs);
        L.next_buf = L.slot_next[slot];
        return kofxi_ring_load(*S.sys, slot);
    };
    if (L.phase == 0) {
        ++L.f;
        const KofxiInputSnap cur = kofxi_input_capture();
        const std::uint16_t now = cur.p1.buttons;
        const std::uint16_t pressed = static_cast<std::uint16_t>((L.prev & ~now) & LagTest::kAttack);
        L.prev = now;
        L.frame_draw = 0;
        rolling_save(cur);
        const unsigned prev_slot = static_cast<unsigned>((L.f - 1) % 2);
        if (!pressed || L.f < 2 || L.f < L.cooldown_until || !L.slot_ok[prev_slot]) return false;
        L.real = cur;
        L.prev_input = L.slot_input[prev_slot];
        L.nopress = cur;
        L.nopress.p1.buttons = static_cast<std::uint16_t>(L.nopress.p1.buttons | pressed);
        L.bits = pressed;
        L.press_frame = L.f;
        L.phase = 1;
        L.k = 0;
        L.resim = true;
        if (!load_prev()) { L.phase = 0; L.resim = false; return false; }
        kofxi_input_apply(L.nopress);
        L.skip_once = true;
        kofxi_state_resume(*S.sys, kFramePointEntry);
    }
    if (L.phase == 3) {  // volvimos al punto de cuadro de la pulsacion con la historia real
        kofxi_input_apply(L.real);
        L.phase = 0;
        L.resim = false;
        L.frame_draw = 0;
        L.cooldown_until = L.f + 30;
        rolling_save(L.real);
        return true;
    }
    // Paso un cuadro de la simulacion de prueba.
    if (L.phase == 2 && g_kofxi_lag_seen && L.read_k < 0) L.read_k = static_cast<int>(L.k) + 1;
    L.disp[L.phase][L.k] = lag_display_sig();
    L.draw[L.phase][L.k] = L.frame_draw;
    L.frame_draw = 0;
    ++L.k;
    kofxi_input_apply(L.phase == 1 ? L.nopress : L.real);
    if (L.k < LagTest::kK) return true;
    if (L.phase == 1) {
        L.phase = 2;
        L.k = 0;
        if (!load_prev()) { L.phase = 0; L.resim = false; return false; }
        kofxi_input_apply(L.real);
        g_kofxi_lag_watch = L.bits;
        g_kofxi_lag_seen = false;
        L.read_k = -1;
        L.skip_once = true;
        kofxi_state_resume(*S.sys, kFramePointEntry);
    }
    g_kofxi_lag_watch = 0;
    const int dd = lag_first_diff(L.draw[1], L.draw[2]);
    const int dp = lag_first_diff(L.disp[1], L.disp[2]);
    L.res_draw.push_back(dd);
    L.res_disp.push_back(dp);
    // Demora interna: cuadros entre el cuadro en que el juego lee la pulsacion y el primero que la
    // muestra (0 = la muestra en el mismo cuadro en que la lee). Es lo que el run-ahead puede quitar.
    const int internal = (dp > 0 && L.read_k > 0) ? dp - L.read_k : -1;
    if (internal >= 0) L.res_internal.push_back(internal);
    std::fprintf(stderr, "kofxi lag: %s en el cuadro %llu: lectura en +%d, dibujo distinto en +%d, imagen en "
                 "pantalla distinta en +%d, demora interna %d\n",
                 lag_button(L.bits), (unsigned long long)L.press_frame, L.read_k, dd, dp, internal);
    // Repetir el cuadro anterior con su entrada real (sin dibujar ni sonar) y seguir.
    L.phase = 3;
    if (!load_prev()) { L.phase = 0; L.resim = false; return false; }
    kofxi_input_apply(L.prev_input);
    L.skip_once = true;
    kofxi_state_resume(*S.sys, kFramePointEntry);
}

void lagtest_report() {
    if (!L.on || L.res_disp.empty()) return;
    unsigned hist[LagTest::kK + 2] = {};
    for (int v : L.res_disp) ++hist[v < 0 ? LagTest::kK + 1 : static_cast<unsigned>(v)];
    std::string line;
    for (unsigned i = 1; i <= LagTest::kK; ++i)
        if (hist[i]) line += "  +" + std::to_string(i) + ": " + std::to_string(hist[i]);
    if (hist[LagTest::kK + 1]) line += "  sin cambio: " + std::to_string(hist[LagTest::kK + 1]);
    std::fprintf(stderr, "kofxi lag: %zu mediciones; imagen en pantalla distinta en%s\n", L.res_disp.size(),
                 line.c_str());
    unsigned ih[LagTest::kK + 1] = {};
    for (int v : L.res_internal) ++ih[std::min<unsigned>(static_cast<unsigned>(v), LagTest::kK)];
    std::string iline;
    for (unsigned i = 0; i <= LagTest::kK; ++i)
        if (ih[i]) iline += "  " + std::to_string(i) + ": " + std::to_string(ih[i]);
    std::fprintf(stderr, "kofxi lag: demora interna (cuadros entre la lectura y la imagen):%s\n", iline.c_str());
}
}  // namespace

namespace {
// Run-ahead sin red (fase 9.6). La prueba de lag midio que KOF XI muestra un golpe 3 cuadros despues
// de leerlo. Con run-ahead N, en cada cuadro real (que suena pero no se presenta) se guarda el estado,
// se simulan N cuadros mas con la misma entrada sin sonido, se presenta el ultimo y se vuelve al
// estado guardado: lo que se ve va N cuadros adelante. Se dibuja un solo cuadro por rafaga, el ultimo
// adelantado: la ventana del port muestra siempre el ultimo dibujo (no espera el cambio de bufer de la
// placa, que en la placa agrega un cuadro). 6g: la 6f dibujaba el adelantado N-1 (pensando en el
// doble bufer de la placa) y asi el run-ahead 1 no adelantaba nada. Los cuadros reales no se dibujan:
// el costo extra es solo emular N cuadros mas, el mismo numero de dibujos que sin run-ahead. Seguro automatico (6e): se mide el trabajo de cada cuadro real con su rafaga; si en
// una ventana de 2 s mas del 20% pasa de 16 ms (o mas del 10% dos ventanas seguidas), baja un nivel. Un
// tiron suelto no cuenta (en la 6d bajaba el nivel con uno solo). Tras 30 s limpios vuelve a subir.
struct RunAhead {
    unsigned want = 0, applied = ~0u, n = 0, phase = 0, k = 0;
    bool resim = false, skip_once = false, render = true, present_next = false, running = false;
    // Fase 10.5: hubo presentacion de rafaga desde el vblank real anterior. Si no (el juego no llego a su
    // cuadro: cargas, transiciones, entre rounds), se muestran los cuadros reales hasta la proxima.
    bool presented_since = false;
    unsigned missed = 0;  // vblanks reales seguidos sin rafaga
    std::uint64_t fallback = 0;
    std::uint64_t real = 0, bursts = 0, ahead_frames = 0, lowered = 0, raised = 0, failed = 0;
    unsigned win_n = 0, win_over = 0, prev_over = 0, clean = 0, logged = 0;
    double win_sum = 0, win_max = 0;
    double base_sum = 0, base_max = 0;  // cuadros sin run-ahead (referencia)
    std::uint64_t base_n = 0, base_over = 0;
    double t0 = 0, burst_us = 0, burst_max_us = 0;
    // Estudio H2 (docs/plans/plan-latencia-virtual-netplay.md): cuadros adelantados con el sonido
    // en modo liviano. KOFXI_RA_LITE=1 apaga el DSP de efectos; =2 ademas los canales avanzan sin
    // calcular la muestra. KOFXI_RA_HASH=archivo anota la huella (CPU, RAM y VRAM, sin la memoria
    // de sonido) del ultimo cuadro adelantado de cada rafaga, para comparar liviano contra completo.
    unsigned lite = 0;
    bool env_read = false;
    std::FILE* hash = nullptr;
    KofxiInputSnap input_before;  // solo en el estudio: el guion --press no debe filtrarse de la rafaga
    // KOFXI_RA_DUAL=1: cada rafaga se hace dos veces desde el mismo estado (primero con el nivel de
    // KOFXI_RA_LITE, despues completa) y se comparan CPU, RAM y VRAM en memoria. Con LITE=0 es el
    // control: mide el ruido entre dos pasadas iguales.
    bool dual = false;
    unsigned pass = 0;
    std::vector<unsigned char> ram_a, vram_a, aram_a;
    unsigned force_n = 0;
    std::uint64_t d_aram_bad = 0, d_aram_bytes = 0, lite_set = 0;
    Ctx ctx_a{};
    std::uint64_t d_bursts = 0, d_ctx_bad = 0, d_ram_bad = 0, d_vram_bad = 0, d_ram_bytes = 0, d_vram_bytes = 0;
    std::map<std::uint32_t, std::uint64_t> d_ram_hist, d_vram_hist;  // por bloque de 16 bytes
} RA;

void ra_burst_hash(Ctx& c);  // despues de state_hash

void ra_lite_apply(bool on) {
    if (RA.lite == 0) return;
    if (on) ++RA.lite_set;
    dream::aica::g_mixer_skip_dsp = on;
    dream::aica::g_mixer_quiet = on && RA.lite >= 2;
}

bool runahead_step(Ctx& c) {
    if (!RA.env_read) {
        RA.env_read = true;
        if (const char* v = std::getenv("KOFXI_RA_LITE"); v && *v) RA.lite = static_cast<unsigned>(std::min(std::atoi(v), 2));
        if (const char* h = std::getenv("KOFXI_RA_HASH"); h && *h) {
            RA.hash = std::fopen(h, "w");
            if (RA.hash) std::fprintf(RA.hash, "# cuadro_real cuadros_adelantados huella\n");
        }
        if (const char* d = std::getenv("KOFXI_RA_DUAL"); d && *d == '1') RA.dual = true;
        if (const char* n = std::getenv("KOFXI_RA_N"); n && *n) RA.force_n = static_cast<unsigned>(std::clamp(std::atoi(n), 0, 4));
        if (RA.lite) std::fprintf(stderr, "kofxi run-ahead: sonido liviano nivel %u en los cuadros adelantados (estudio)\n", RA.lite);
    }
    if (RA.skip_once) {  // re-entrada tras volver al estado real: sigue el cuadro real
        RA.skip_once = false;
        return true;
    }
    if (RA.force_n) RA.want = RA.force_n;
    const bool ctx_ok = RA.want > 0 && !kofxi_net_on() && !B.on && !L.on && S.sys && !kofxi_versus_active() &&
                        !kofxi_replay_playing() &&  // fase 11: la repeticion va sin run-ahead
                        !kofxi_point_busy();        // punto de batalla: se rehace desde el estado nuevo
    if (!ctx_ok) {
        if (RA.running) std::fprintf(stderr, "kofxi run-ahead: apagado\n");
        RA.running = false;
        RA.n = 0;
        RA.applied = ~0u;
        RA.render = true;
        return false;
    }
    if (RA.phase == 0) {
        if (RA.applied != RA.want) {
            RA.applied = RA.want;
            RA.n = RA.want;
            RA.win_n = RA.win_over = RA.prev_over = RA.clean = RA.logged = 0;
            RA.win_sum = RA.win_max = 0;
            std::fprintf(stderr, "kofxi run-ahead: %u cuadro(s)\n", RA.n);
        }
        ++RA.real;
        if (RA.n == 0) {
            RA.running = false;
            RA.render = true;
            return false;
        }
        RA.running = true;
        if (S.sys->nesting != 0 || !kofxi_ring_save(*S.sys, 0, 1)) {
            ++RA.failed;
            return false;
        }
        RA.phase = 1;
        RA.k = 0;
        RA.pass = 0;
        RA.resim = true;
        if (RA.hash || RA.dual) RA.input_before = kofxi_input_capture();
        ra_lite_apply(true);
        RA.t0 = now_us();
        RA.render = RA.n == 1;  // el adelantado 1 se dibuja si es el ultimo
        RA.present_next = RA.n == 1;
        return true;
    }
    // Termino un cuadro adelantado.
    ++RA.k;
    ++RA.ahead_frames;
    if (RA.k < RA.n) {
        const unsigned next = RA.k + 1;
        RA.render = next == RA.n;
        RA.present_next = next == RA.n;
        return true;
    }
    if (RA.dual) {
        auto& mem = S.sys->memory;
        Ctx cc;
        std::memcpy(static_cast<void*>(&cc), &c, sizeof(Ctx));
        cc.pc = 0;
        cc.next_event = 0;
        if (RA.pass == 0) {  // termino la primera pasada (nivel pedido): se guarda y se repite completa
            RA.ram_a.assign(mem.ram(), mem.ram() + dream::mem::DcMemory::kRamSize);
            RA.vram_a.assign(mem.vram(), mem.vram() + dream::mem::DcMemory::kVramSize);
            RA.aram_a.assign(mem.aram(), mem.aram() + dream::mem::DcMemory::kAramSize);
            RA.ctx_a = cc;
            ra_lite_apply(false);
            kofxi_input_apply(RA.input_before);
            if (kofxi_ring_load(*S.sys, 0)) {
                RA.pass = 1;
                RA.k = 0;
                RA.skip_once = true;
                RA.render = RA.n == 1;
                RA.present_next = RA.n == 1;
                kofxi_state_resume(*S.sys, kFramePointEntry);
            }
        }
        if (RA.pass == 1) {  // segunda pasada terminada: comparar
        ++RA.d_bursts;
        if (std::memcmp(static_cast<const void*>(&RA.ctx_a), static_cast<const void*>(&cc), sizeof(Ctx)) != 0) ++RA.d_ctx_bad;
        auto cmp = [](const unsigned char* a, const unsigned char* b, std::size_t n, std::uint64_t& bad,
                      std::uint64_t& bytes, std::map<std::uint32_t, std::uint64_t>& hist) {
            bool any = false;
            for (std::size_t i = 0; i < n; i += 16) {
                const std::size_t m = std::min<std::size_t>(16, n - i);
                if (std::memcmp(a + i, b + i, m) == 0) continue;
                any = true;
                for (std::size_t j = 0; j < m; ++j) bytes += a[i + j] != b[i + j];
                ++hist[static_cast<std::uint32_t>(i)];
            }
            if (any) ++bad;
        };
        cmp(RA.ram_a.data(), mem.ram(), RA.ram_a.size(), RA.d_ram_bad, RA.d_ram_bytes, RA.d_ram_hist);
        cmp(RA.vram_a.data(), mem.vram(), RA.vram_a.size(), RA.d_vram_bad, RA.d_vram_bytes, RA.d_vram_hist);
        std::map<std::uint32_t, std::uint64_t> aram_h;
        cmp(RA.aram_a.data(), mem.aram(), RA.aram_a.size(), RA.d_aram_bad, RA.d_aram_bytes, aram_h);
        }
    }
    const double dt = now_us() - RA.t0;
    ++RA.bursts;
    RA.burst_us += dt;
    RA.burst_max_us = std::max(RA.burst_max_us, dt);
    RA.phase = 0;
    RA.resim = false;
    RA.render = false;  // el cuadro real no se dibuja (lo que se ve sale de la rafaga)
    RA.present_next = false;
    ra_lite_apply(false);
    if (RA.hash) ra_burst_hash(c);
    if (RA.hash || RA.dual) kofxi_input_apply(RA.input_before);
    if (!kofxi_ring_load(*S.sys, 0)) {
        ++RA.failed;
        return false;
    }
    RA.skip_once = true;
    kofxi_state_resume(*S.sys, kFramePointEntry);
}

void ra_dual_report() {
    if (!RA.dual || !RA.d_bursts) return;
    std::fprintf(stderr,
                 "kofxi run-ahead DUAL (liviano %u contra completo): %llu rafagas; distintas: CPU %llu, RAM %llu (%llu bytes), "
                 "VRAM %llu (%llu bytes)\n",
                 RA.lite, (unsigned long long)RA.d_bursts, (unsigned long long)RA.d_ctx_bad, (unsigned long long)RA.d_ram_bad,
                 (unsigned long long)RA.d_ram_bytes, (unsigned long long)RA.d_vram_bad, (unsigned long long)RA.d_vram_bytes);
    std::fprintf(stderr, "  (control positivo) memoria de sonido distinta en %llu rafagas (%llu bytes); modo liviano aplicado %llu veces; cuadros adelantados por rafaga %u\n",
                 (unsigned long long)RA.d_aram_bad, (unsigned long long)RA.d_aram_bytes, (unsigned long long)RA.lite_set, RA.n);
    auto top = [](const char* name, const std::map<std::uint32_t, std::uint64_t>& h) {
        std::vector<std::pair<std::uint64_t, std::uint32_t>> v;
        for (auto& kv : h) v.push_back({kv.second, kv.first});
        std::sort(v.rbegin(), v.rend());
        for (std::size_t i = 0; i < v.size() && i < 40; ++i)
            std::fprintf(stderr, "  %s +0x%06x: %llu rafagas\n", name, v[i].second, (unsigned long long)v[i].first);
        std::fprintf(stderr, "  %s: %zu bloques de 16 bytes distintos en total\n", name, h.size());
    };
    top("RAM", RA.d_ram_hist);
    top("VRAM", RA.d_vram_hist);
}

void runahead_report() {
    ra_dual_report();
    if (RA.base_n)
        std::fprintf(stderr, "kofxi trabajo por cuadro sin run-ahead: prom %.1f ms, max %.1f ms, sobre 16 ms %llu de %llu\n",
                     RA.base_sum / RA.base_n, RA.base_max, (unsigned long long)RA.base_over,
                     (unsigned long long)RA.base_n);
    if (!RA.bursts && !RA.failed) return;
    std::fprintf(stderr,
                 "kofxi run-ahead: %llu cuadros reales con rafaga, %llu cuadros adelantados, rafaga prom %.2f ms "
                 "(max %.2f ms), bajadas automaticas %llu, subidas %llu, fallos %llu, cuadros sin rafaga mostrados %llu\n",
                 (unsigned long long)RA.bursts, (unsigned long long)RA.ahead_frames,
                 RA.bursts ? RA.burst_us / RA.bursts / 1000.0 : 0.0, RA.burst_max_us / 1000.0,
                 (unsigned long long)RA.lowered, (unsigned long long)RA.raised, (unsigned long long)RA.failed,
                 (unsigned long long)RA.fallback);
}
}  // namespace

void kofxi_runahead_set(unsigned frames) { RA.want = std::min(frames, 2u); }
bool kofxi_runahead_active() { return RA.running; }
int kofxi_runahead_render_mode() { return RA.running ? (RA.render ? 1 : 0) : -1; }
bool kofxi_runahead_take_present() {
    if (!RA.present_next) return false;
    RA.present_next = false;
    RA.presented_since = true;
    return true;
}
// Fase 10.5: en un vblank real. true = no hubo rafaga desde el anterior: hay que presentar este cuadro
// como sin run-ahead (y dibujar los siguientes hasta que vuelva la rafaga). Antes la pantalla quedaba
// congelada 250-470 ms en esas escenas aunque el juego siguiera a 1.0x.
// 8m: recien desde el segundo vblank seguido sin rafaga. Con uno solo (el juego va a 30 cuadros por
// segundo en algunas escenas) la rafaga siguiente ya muestra la imagen nueva; presentar tambien aqui
// daba dos imagenes en un mismo cuadro (70 FPS en el contador).
bool kofxi_runahead_real_vblank() {
    if (!RA.running) return false;
    if (RA.presented_since) {
        RA.presented_since = false;
        RA.missed = 0;
        return false;
    }
    if (++RA.missed < 2) return false;
    RA.render = true;
    ++RA.fallback;
    return true;
}
void kofxi_runahead_tick(double work_ms) {
    if (work_ms > 200.0) return;  // pausa (menu, ventana movida)
    if (!RA.running || RA.applied == ~0u) {
        RA.base_sum += work_ms;
        RA.base_max = std::max(RA.base_max, work_ms);
        ++RA.base_n;
        if (work_ms > 16.0) ++RA.base_over;
        return;
    }
    ++RA.win_n;
    RA.win_sum += work_ms;
    RA.win_max = std::max(RA.win_max, work_ms);
    if (work_ms > 16.7) ++RA.win_over;  // un cuadro completo: ahi si llega tarde
    if (RA.win_n < 120) return;
    const double avg = RA.win_sum / RA.win_n;
    const unsigned before = RA.n;
    if (RA.n > 0 && (RA.win_over > 24 || (RA.win_over > 12 && RA.prev_over > 12))) {
        --RA.n;
        ++RA.lowered;
        RA.clean = 0;
    } else if (RA.n < RA.applied && RA.win_over == 0 && avg < 9.0) {
        if (++RA.clean >= 15) {
            ++RA.n;
            ++RA.raised;
            RA.clean = 0;
        }
    } else {
        RA.clean = 0;
    }
    if (RA.logged < 5 || RA.n != before) {
        ++RA.logged;
        std::fprintf(stderr, "kofxi run-ahead %u: trabajo por cuadro prom %.1f ms, max %.1f ms, sobre 16.7 ms %u de %u%s\n",
                     before, avg, RA.win_max, RA.win_over, RA.win_n,
                     RA.n < before ? " -> baja un nivel (el PC no alcanza)" :
                     RA.n > before ? " -> vuelve a subir" : "");
    }
    RA.prev_over = RA.win_over;
    RA.win_n = RA.win_over = 0;
    RA.win_sum = RA.win_max = 0;
}

void kofxi_lagtest_render(const std::vector<std::uint32_t>& stream, const std::uint32_t* regs) {
    if (!L.on) return;
    L.regs = regs;
    const std::uint64_t h = lag_fnv(stream.data(), stream.size());
    const std::uint32_t addr = regs[0x60 >> 2] & 0x00FFFFFFu;  // FB_W_SOF1
    LagTest::Buf* slot = nullptr;
    for (auto& b : L.bufs)
        if (b.h && b.addr == addr) slot = &b;
    if (!slot) {
        slot = &L.bufs[L.next_buf];
        L.next_buf = (L.next_buf + 1) % 4;
    }
    slot->addr = addr;
    slot->h = h ? h : 1;
    L.frame_draw = L.frame_draw * 0x100000001B3ull ^ h;
}

bool kofxi_rollback_resimulating() { return B.resim || kofxi_net_resim() || L.resim || RA.resim; }

namespace {
struct HashPair {
    std::uint64_t main = 0, no_ring = 0;
};
HashPair state_hash(Ctx& c, bool want_both) {
    auto& mem = S.sys->memory;
    std::uint64_t h = 0xCBF29CE484222325ull;
    Ctx copy;
    std::memcpy(static_cast<void*>(&copy), &c, sizeof(Ctx));
    copy.pc = 0;
    copy.next_event = 0;
    h = mix(h, reinterpret_cast<const unsigned char*>(&copy), sizeof(Ctx));
    h = mix(h, mem.ram(), dream::mem::DcMemory::kRamSize);
    h = mix(h, mem.vram(), dream::mem::DcMemory::kVramSize);
    static const bool no_ring = [] {
        const char* v = std::getenv("KOFXI_HASH_NO_DSP_RING");
        return v && *v == '1';
    }();
    std::uint32_t rs = 0, rb = 0;
    const bool ring = kofxi_dsp_ring_range(*S.sys, rs, rb);
    std::uint64_t h_ring = h;  // sin el anillo del DSP
    if (ring) {
        h_ring = mix(h_ring, mem.aram(), rs);
        h_ring = mix(h_ring, mem.aram() + rs + rb, dream::mem::DcMemory::kAramSize - rs - rb);
    }
    std::uint64_t h_full = h;
    if (!(no_ring && ring) || want_both) h_full = mix(h_full, mem.aram(), dream::mem::DcMemory::kAramSize);
    if (!ring) h_ring = h_full;
    return {(no_ring && ring) ? h_ring : h_full, h_ring};
}

void ra_burst_hash(Ctx& c) {
    auto& mem = S.sys->memory;
    Ctx copy;
    std::memcpy(static_cast<void*>(&copy), &c, sizeof(Ctx));
    copy.pc = 0;
    copy.next_event = 0;
    const std::uint64_t seed = 0xCBF29CE484222325ull;
    const std::uint64_t hc = mix(seed, reinterpret_cast<const unsigned char*>(&copy), sizeof(Ctx));
    const std::uint64_t hr = mix(seed, mem.ram(), dream::mem::DcMemory::kRamSize);
    const std::uint64_t hv = mix(seed, mem.vram(), dream::mem::DcMemory::kVramSize);
    if (const char* d = std::getenv("KOFXI_RA_DUMP"); d && *d && RA.real == 5) {
        if (FILE* f = std::fopen(d, "wb")) {
            std::fwrite(mem.ram(), 1, dream::mem::DcMemory::kRamSize, f);
            std::fclose(f);
        }
    }
    std::fprintf(RA.hash, "%llu %u ctx=%016llx ram=%016llx vram=%016llx\n", (unsigned long long)RA.real, RA.k,
                 (unsigned long long)hc, (unsigned long long)hr, (unsigned long long)hv);
}

void frame_hash(Ctx& c) {
    if (!S.hash_out || !S.sys) return;
    const std::uint64_t call = S.frame_calls++;
    if (call % S.hash_every) return;
    const HashPair h = state_hash(c, S.hash2_out != nullptr);
    if (S.hash2_out)
        std::fprintf(S.hash2_out, "%llu %llu %016llx\n", (unsigned long long)call,
                     (unsigned long long)c.cycles, (unsigned long long)h.no_ring);
    std::fprintf(S.hash_out, "%llu %llu %016llx\n", (unsigned long long)call,
                 (unsigned long long)c.cycles, (unsigned long long)h.main);
    ++S.frames;
}

// Juego en red: la huella de cada cuadro se anota al simularlo y se reescribe si un rollback lo
// vuelve a simular; al salir queda la version corregida de cada cuadro (kofxi_net.cpp).
struct NetHash {
    bool set = false;
    std::uint64_t cycles = 0;
    HashPair h;
};
std::vector<NetHash> g_net_hash;

void write_net_hashes() {
    // Los ultimos cuadros pueden seguir con la entrada predicha del rival: no entran.
    std::size_t last = g_net_hash.size();
    while (last > 0 && !g_net_hash[last - 1].set) --last;
    const std::size_t tail = kofxi_net_unconfirmed_tail();
    if (tail) last = last > tail ? last - tail : 0;
    if (g_net_hash.size() > last) g_net_hash.resize(last);
    for (std::size_t i = 0; i < g_net_hash.size(); ++i) {
        const NetHash& x = g_net_hash[i];
        if (!x.set) continue;
        if (S.hash_out)
            std::fprintf(S.hash_out, "%zu %llu %016llx\n", i, (unsigned long long)x.cycles,
                         (unsigned long long)x.h.main);
        if (S.hash2_out)
            std::fprintf(S.hash2_out, "%zu %llu %016llx\n", i, (unsigned long long)x.cycles,
                         (unsigned long long)x.h.no_ring);
    }
}
}  // namespace

void kofxi_hash_record(Ctx& c, std::int64_t frame) {
    if (!S.hash_out || !S.sys || frame < 0) return;
    if (static_cast<std::uint64_t>(frame) % S.hash_every) return;
    const std::size_t i = static_cast<std::size_t>(frame);
    if (g_net_hash.size() <= i) g_net_hash.resize(i + 1 + 4096);
    g_net_hash[i] = {true, c.cycles, state_hash(c, S.hash2_out != nullptr)};
}

void kofxi_frame_point(Ctx& c, dream::Memory&) {
    if (!S.init) initialize();
    else if (g_idle_rebind) {
        g_idle_rebind = false;
        S.sys = dynamic_cast<dream::System*>(dream::sh4::hooks());
    }
    if (c.pr != kFramePointPr) return;
    if (kofxi_net_on() && S.sys) {
        kofxi_net_frame_point(c, *S.sys);
        return;
    }
    if (!B.init) rollback_init();
    // KOFXI_ARAM_DUMP=archivo: en el cuadro 9000 copia los primeros 256 KB de la memoria de sonido
    // (programa del ARM7) para estudiar donde espera el procesador de sonido.
    static bool aram_dumped = false;
    if (!aram_dumped && S.sys && S.sys->spg.frames() >= 9000) {
        aram_dumped = true;
        if (const char* path = std::getenv("KOFXI_ARAM_DUMP"); path && *path)
            if (FILE* f = std::fopen(path, "wb")) {
                std::fwrite(S.sys->memory.aram(), 1, 0x40000, f);
                std::fclose(f);
                std::fprintf(stderr, "kofxi: memoria de sonido copiada en %s\n", path);
            }
    }
    // Repeticiones (fase 11): una vez por cuadro real, antes del run-ahead (no en sus cuadros adelantados
    // ni en la re-entrada tras volver al estado real). Puede cargar un estado y no volver.
    // Registro de cuadros (--registrar-cuadros) y medidor de F2: el mismo cuadro real, antes de que una repeticion
    // pueda cargar un estado. Solo lee la RAM.
    if (!B.on && !L.on && !RA.skip_once && !RA.resim && S.sys && kofxi_framedata_active()) {
        std::uint16_t held[2] = {0, 0};
        if (kofxi_framedata_enabled()) {  // los botones solo van al CSV del registro
        const KofxiReplayStatus rs = kofxi_replay_status();
        const KofxiLiveInput li = rs.playing ? KofxiLiveInput{} : kofxi_live_input();
        for (unsigned side = 0; side < 2; ++side) {
            const auto& h = rs.playing ? rs.history[side] : li.history[side];
            if (!h.empty()) held[side] = h.front().first;
        }
        }
        kofxi_framedata_frame(S.sys->memory.ram(), S.sys->spg.frames(), held);
    }
    if (!B.on && !L.on && !RA.skip_once && !RA.resim && S.sys) kofxi_replay_frame_point(*S.sys);
    if (!B.on && lagtest_step()) return;
    if (!B.on && runahead_step(c)) return;
    if (B.on) {
        if (rollback_pre(c)) return;  // re-simulacion: fuera de la huella
        frame_hash(c);
        rollback_post();  // puede no volver (carga un estado y salta al punto de cuadro)
        return;
    }
    if (state_test(c)) return;
    frame_hash(c);
}
