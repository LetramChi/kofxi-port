// Guardado y carga del estado emulado completo, en memoria, para el rollback (GekkoNet) y para la
// prueba de determinismo KOFXI_STATE_TEST.
//
// El estado se toma en el punto fijo por cuadro (kofxi_frame_point, entrada de 0x8C023128 desde la
// tarea de cuadro). Ahi no hay ninguna excepcion en curso, y el codigo traducido se puede retomar en
// la entrada de esa funcion con una pila de host limpia: se restaura todo y se lanza NonLocalReturn
// hacia run_guest, el mismo camino que usa un cambio de tarea cooperativo.
//
// Los dispositivos se recorren desde las tablas MMIO de la memoria, asi que un dispositivo nuevo que
// no sepamos guardar aparece en el informe (stderr) en vez de pasar en silencio.
//
// Los miembros privados del runtime se leen con el truco de "#define private public": todos los
// encabezados de la biblioteca estandar se incluyen antes, para que la macro no los toque.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <typeinfo>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#elif !defined(_WIN32)
#include <link.h>
#endif

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#define private public
#define protected public
#include "aw_board.h"
#include "aw_cart.h"
#include "aw_flash.h"
#include "g1_dma.h"
#include "dream/runtime/aica/aica.h"
#include "dream/runtime/aica/arm7.h"
#include "dream/runtime/aica/mixer.h"
#include "dream/runtime/aica/rtc.h"
#include "dream/runtime/holly/g2dma.h"
#include "dream/runtime/holly/intc.h"
#include "dream/runtime/holly/sysblock.h"
#include "dream/runtime/maple/maple.h"
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/pvr/core.h"
#include "dream/runtime/pvr/spg.h"
#include "dream/runtime/sched/scheduler.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ctx.h"
#include "dream/runtime/sh4/dmac.h"
#include "dream/runtime/sh4/intc.h"
#include "dream/runtime/sh4/tmu.h"
#include "dream/runtime/system.h"
#undef private
#undef protected

namespace dream::aica {
extern const std::size_t kMixerChannelBytes;  // mixer.cpp (parche 0085)
}

void kofxi_idle_state_reset();  // kofxi_idle.cpp
void kofxi_idle_new_session();

namespace {

using Bytes = std::vector<std::uint8_t>;

// 9.13: huella de la forma del estado portatil (el tamano de cada campo, en orden). Va al final del
// estado: si el que carga la calcula distinta (otro sistema con otra forma de algun objeto), se rechaza
// en vez de cargar datos corridos. La repeticion de una Mac en Windows cerraba el juego por eso.
std::uint64_t g_layout = 0;
inline void layout_add(std::size_t n) { g_layout = (g_layout ^ static_cast<std::uint64_t>(n)) * 0x100000001B3ull; }

// Sube con cada maquina nueva (reinicio del juego en el mismo proceso): lo que apunta a la anterior se rehace.
unsigned g_state_session = 0;
std::vector<std::pair<std::size_t, const char*>> g_marks;  // secciones del ultimo guardado

struct Writer {
    Bytes& out;
    void mark(const char* name) { g_marks.emplace_back(out.size(), name); }
    void raw(const void* p, std::size_t n) {
        const auto* b = static_cast<const std::uint8_t*>(p);
        out.insert(out.end(), b, b + n);
    }
    template <typename T>
    void pod(const T& v) {
        layout_add(sizeof v);
        raw(&v, sizeof v);
    }
    template <typename T>
    void vec(const std::vector<T>& v) {
        const std::uint64_t n = v.size();
        pod(n);
        layout_add(sizeof(T));
        if (n) raw(v.data(), n * sizeof(T));
    }
};

struct Reader {
    const std::uint8_t* p;
    const std::uint8_t* end;
    void mark(const char*) {}
    void raw(void* dst, std::size_t n) {
        if (static_cast<std::size_t>(end - p) < n) throw std::runtime_error("kofxi state: snapshot truncado");
        std::memcpy(dst, p, n);
        p += n;
    }
    template <typename T>
    void pod(T& v) {
        layout_add(sizeof v);
        raw(&v, sizeof v);
    }
    template <typename T>
    void vec(std::vector<T>& v) {
        std::uint64_t n = 0;
        pod(n);
        layout_add(sizeof(T));
        v.resize(static_cast<std::size_t>(n));
        if (n) raw(v.data(), static_cast<std::size_t>(n) * sizeof(T));
    }
};

// Copia cruda del objeto entero. Solo para clases cuyos miembros son escalares, arreglos fijos,
// referencias/punteros que no cambian tras la construccion, o std::function asignadas al arrancar
// (se vuelven a escribir los mismos bytes). Nada que reserve memoria despues.
//
// Estado PORTATIL (archivo saves/netplay.state, etapa 3e): esas copias crudas llevan direcciones del
// proceso (tabla virtual, referencias a otros dispositivos, std::function, punteros del mezclador).
// En el anillo del rollback no importa (mismo proceso), pero un archivo se carga en OTRO proceso y
// en otro PC: alli esas direcciones no valen (cargarlas romperia los punteros) y ademas hacian que el
// estado del LC y el del Acer nunca coincidieran (huellas distintas en la etapa 3d). En modo
// portatil, al guardar, cada palabra de 8 bytes que apunta a memoria del proceso se escribe en 0, y
// al cargar se conserva la del proceso actual.
bool g_portable = false;
std::vector<std::pair<std::size_t, std::size_t>> g_raw_spans;  // copias crudas en el ultimo guardado portatil
struct PtrMap {
    std::vector<std::pair<std::uintptr_t, std::uintptr_t>> ranges;  // [inicio, fin) de objetos del proceso
    std::vector<std::pair<std::uintptr_t, std::uintptr_t>> fns;     // std::function: se conservan enteras
    std::uint64_t masked = 0;                                       // palabras tratadas como direccion
} g_ptr;

bool in_ranges(const std::vector<std::pair<std::uintptr_t, std::uintptr_t>>& v, std::uintptr_t a) {
    for (const auto& [lo, hi] : v)
        if (a >= lo && a < hi) return true;
    return false;
}
bool host_word(const std::uint8_t* at) {
    std::uint64_t w;
    std::memcpy(&w, at, 8);
    return w && in_ranges(g_ptr.ranges, static_cast<std::uintptr_t>(w));
}

void raw_masked(Writer& w, const void* p, std::size_t n) {
    if (!g_portable) return w.raw(p, n);
    g_raw_spans.emplace_back(w.out.size(), n);
    const auto* src = static_cast<const std::uint8_t*>(p);
    Bytes tmp(src, src + n);
    const auto base = reinterpret_cast<std::uintptr_t>(src);
    for (std::size_t off = 0; off + 8 <= n; off += 8)
        if (in_ranges(g_ptr.fns, base + off) || host_word(src + off)) {
            std::memset(tmp.data() + off, 0, 8);
            ++g_ptr.masked;
        }
    w.raw(tmp.data(), n);
}
void raw_masked(Reader& r, void* p, std::size_t n) {
    if (!g_portable) return r.raw(p, n);
    auto* dst = static_cast<std::uint8_t*>(p);
    Bytes tmp(n);
    r.raw(tmp.data(), n);
    const auto base = reinterpret_cast<std::uintptr_t>(dst);
    std::size_t off = 0;
    for (; off + 8 <= n; off += 8) {
        if (in_ranges(g_ptr.fns, base + off) || host_word(dst + off)) continue;  // la de este proceso
        std::memcpy(dst + off, tmp.data() + off, 8);
    }
    if (off < n) std::memcpy(dst + off, tmp.data() + off, n - off);
}

template <typename T>
void raw_object(Writer& w, const T& obj) {
    layout_add(sizeof(T));
    raw_masked(w, &obj, sizeof(T));
}
template <typename T>
void raw_object(Reader& r, T& obj) {
    layout_add(sizeof(T));
    raw_masked(r, static_cast<void*>(&obj), sizeof(T));
}

// 9.13: Spg, SysBlock y Dmac llevan un std::function, que mide distinto segun la biblioteca de C++
// (Windows, Mac, Linux). Copiados enteros, el estado de un sistema no se podia cargar en otro: se
// guardan campo por campo (los std::function y las referencias son del proceso y no van).
template <typename IO>
void walk_spg(IO& io, dream::pvr::Spg& s) {
    io.pod(s.spg_hblank_int);
    io.pod(s.spg_vblank_int);
    io.pod(s.spg_control);
    io.pod(s.spg_hblank);
    io.pod(s.spg_load);
    io.pod(s.spg_vblank);
    io.pod(s.spg_width);
    io.pod(s.event_);
    io.pod(s.vclk_full_);
    io.pod(s.line_cycles_);
    io.pod(s.scanline_);
    io.pod(s.vsync_);
    io.pod(s.fieldnum_);
    io.pod(s.frames_);
}
template <typename IO>
void walk_sysblock(IO& io, dream::holly::SysBlock& s) {
    io.pod(s.ch2_yuv_transfers);
    io.pod(s.ch2_transfers);
    io.pod(s.ch2_ta_bytes);
    io.pod(s.ch2_texture_bytes);
    io.pod(s.ch2_errors);
    io.pod(s.sort_dma_starts);
    io.pod(s.first_refused);
    io.pod(s.last_refused);
    io.pod(s.regs_);
}
template <typename IO>
void walk_dmac(IO& io, dream::sh4::Dmac& d) {
    io.pod(d.manual_transfers);
    io.pod(d.ch_);
    io.pod(d.dmaor_);
}

// Un solo recorrido sirve para guardar y cargar: IO es Writer o Reader.
template <typename IO, typename Sys>
void walk_system(IO& io, Sys& sys) {
    io.mark("cpu sh4 ctx");
    io.pod(sys.ctx);
    io.mark("planificador");
    // Planificador: solo los plazos; nombres y callbacks se fijan al construir.
    io.pod(sys.sched.now_);
    io.pod(sys.sched.next_deadline_);
    io.pod(sys.sched.deadline_dirty_);
    std::uint64_t n = sys.sched.events_.size();
    io.pod(n);
    if (n != sys.sched.events_.size()) throw std::runtime_error("kofxi state: cambio el numero de eventos");
    for (auto& e : sys.sched.events_) io.pod(e.deadline);
    io.mark("sh4 intc");
    raw_object(io, sys.intc);
    io.mark("sh4 tmu");
    raw_object(io, sys.tmu);
    io.mark("holly intc");
    raw_object(io, sys.holly);
    io.mark("spg");
    walk_spg(io, sys.spg);
    io.mark("system contadores");
    io.pod(sys.interrupts_delivered);
    io.pod(sys.traps_taken);
    io.pod(sys.task_switch_rtes);
    io.pod(sys.nesting);
    io.pod(sys.advancing_for_device);
}

template <typename IO>
void walk_memory(IO& io, dream::mem::DcMemory& m, bool bulk) {
    using M = dream::mem::DcMemory;
    if (bulk) {  // en el anillo, RAM/VRAM/ARAM van por paginas aparte
        io.mark("ram");
        io.raw(m.ram_.get(), M::kRamSize);
        io.mark("vram");
        io.raw(m.vram_.get(), M::kVramSize);
        io.mark("aram");
        io.raw(m.aram_.get(), M::kAramSize);
    }
    io.mark("ocram");
    io.raw(m.ocram_.get(), M::kOcramSize);
    io.mark("flash dc");
    io.raw(m.flash_.get(), M::kFlashSize);
    io.mark("memoria registros p4/sq");
    io.pod(m.tra);
    io.pod(m.expevt);
    io.pod(m.intevt);
    io.pod(m.sq_);
    io.pod(m.qacr_);
    io.pod(m.utlb_addr_);
    io.pod(m.utlb_data_);
    io.pod(m.ccn_);
    io.pod(m.sq_translation_tag_);
    io.pod(m.sq_translation_base_);
    io.pod(m.sq_translation_valid_);
}

template <typename IO>
void walk_pvr(IO& io, dream::pvr::Core& c) {
    io.mark("pvr ta");
    io.pod(c.ta.lists);
    io.pod(c.ta.chunks);
    io.pod(c.ta.invalid);
    io.pod(c.ta.current_list);
    io.vec(c.ta.stream);
    io.pod(c.ta.state_);
    io.pod(c.ta.pending_v64_);
    io.mark("pvr core");
    io.pod(c.renders);
    io.pod(c.renders_done);
    io.pod(c.frame_swaps);
    io.pod(c.yuv_words);
    io.pod(c.texture_words);
    io.pod(c.list_inits);
    io.pod(c.yuv_mb_);
    io.pod(c.yuv_fill_);
    io.pod(c.yuv_index_);
    io.pod(c.regs_);
    io.pod(c.fifo_buf_);
    io.pod(c.fifo_fill_);
    io.pod(c.seen_ta_data_);
}

template <typename IO>
void walk_aica(IO& io, dream::aica::Aica& a) {
    io.mark("aica regs");
    io.pod(a.regs_);
    io.mark("arm7");
    raw_object(io, a.arm);
    io.mark("aica contadores/timers");
    io.pod(a.samples);
    io.pod(a.timer_irqs);
    io.pod(a.sh4_irq_raises);
    io.pod(a.channel_writes);
    io.pod(a.dsp_writes);
    io.pod(a.timer_step_);
    io.pod(a.timer_left_);
    io.mark("aica dsp");
    io.pod(a.mixer.dsp_);
    io.mark("aica canales");
    raw_masked(io, a.mixer.chans_, 64 * dream::aica::kMixerChannelBytes);
    io.mark("aica mixer contadores");
    io.pod(a.mixer.key_ons);
    io.pod(a.mixer.key_offs);
    io.pod(a.mixer.samples);
    io.pod(a.mixer.nonzero_samples);
}

template <typename IO>
void walk_maple(IO& io, dream::maple::Bus& b) {
    io.mark("maple");
    io.pod(b.mdstar);
    io.pod(b.mdtsel);
    io.pod(b.mden);
    io.pod(b.mdst);
    io.pod(b.msys);
    io.pod(b.mshtcl);
    io.pod(b.mdapro);
    io.pod(b.mmsel);
    io.pod(b.transfers);
    io.pod(b.frames);
    io.pod(b.no_device);
    std::uint64_t n = b.out_.size();
    io.pod(n);
    b.out_.resize(static_cast<std::size_t>(n));
    for (auto& p : b.out_) {
        io.pod(p.addr);
        io.vec(p.words);
    }
}

template <typename IO>
void walk_cart(IO& io, kofxi::AwCart& c) {
    io.mark("cartucho");
    io.pod(c.mpr_offset_);
    io.pod(c.mpr_bank_);
    io.pod(c.epr_offset_);
    io.pod(c.mpr_file_offset_);
    io.pod(c.mpr_record_index_);
    io.pod(c.mpr_first_file_index_);
    io.pod(c.dma_offset_);
    io.pod(c.dma_limit_);
    io.pod(c.mode_);
    io.pod(c.dma_start_offset_);
}

template <typename IO>
void walk_flash(IO& io, kofxi::AmdFlash& f) {
    io.mark("flash aw");
    io.pod(f.data_);
    io.pod(f.busy_reads_);
    io.pod(f.state_);
    io.pod(f.busy_kind_);
    io.pod(f.busy_addr_);
    io.pod(f.busy_value_);
    io.pod(f.busy_left_);
    io.pod(f.toggle_);
    io.pod(f.dirty_);
    io.pod(f.unflushed_);
}

template <typename IO>
void walk_board(IO& io, kofxi::AwBoard& b) {
    io.mark("placa aw");
    io.pod(b.skip_pending_);
    io.pod(b.chute_time_);
    io.pod(b.maple_devs_);
    io.pod(b.output_);
}

struct Registry {
    bool built = false;
    std::vector<dream::mem::RegisterFile*> regfiles;
    std::vector<dream::pvr::Core*> pvrs;
    std::vector<dream::aica::Aica*> aicas;
    std::vector<dream::aica::Rtc*> rtcs;
    std::vector<dream::holly::G2Dma*> g2s;
    std::vector<dream::holly::SysBlock*> sysblocks;
    std::vector<dream::sh4::Dmac*> dmacs;
    std::vector<dream::maple::Bus*> maples;
    std::vector<kofxi::AwCart*> carts;
    std::vector<kofxi::G1Dma*> g1s;
    std::vector<kofxi::AmdFlash*> flashes;
    std::vector<kofxi::AwBoard*> boards;
    std::vector<std::string> unknown;
};

template <typename T>
void add_unique(std::vector<T*>& v, T* p) {
    if (p && std::find(v.begin(), v.end(), p) == v.end()) v.push_back(p);
}

Registry& registry(dream::System& sys) {
    static Registry reg;
    static unsigned built_for = 0;
    if (reg.built && built_for == g_state_session) return reg;
    reg = Registry{};  // los dispositivos de la sesion anterior ya no existen
    built_for = g_state_session;
    reg.built = true;
    std::set<dream::mem::MmioHandler*> seen;
    auto visit = [&](const std::vector<dream::mem::DcMemory::Range>& table) {
        for (const auto& r : table) {
            auto* h = r.h;
            if (!h || !seen.insert(h).second) continue;
            if (auto* p = dynamic_cast<dream::mem::RegisterFile*>(h)) add_unique(reg.regfiles, p);
            else if (dynamic_cast<dream::mem::NullRegion*>(h)) {}
            else if (auto* p = dynamic_cast<dream::pvr::Core*>(h)) add_unique(reg.pvrs, p);
            else if (auto* p = dynamic_cast<dream::aica::Aica*>(h)) add_unique(reg.aicas, p);
            else if (auto* p = dynamic_cast<dream::aica::Rtc*>(h)) add_unique(reg.rtcs, p);
            else if (auto* p = dynamic_cast<dream::holly::G2Dma*>(h)) add_unique(reg.g2s, p);
            else if (auto* p = dynamic_cast<dream::holly::SysBlock*>(h)) {
                add_unique(reg.sysblocks, p);
                add_unique(reg.dmacs, &p->dmac_);
            }
            else if (auto* p = dynamic_cast<dream::sh4::Dmac*>(h)) add_unique(reg.dmacs, p);
            else if (auto* p = dynamic_cast<dream::maple::Bus*>(h)) add_unique(reg.maples, p);
            else if (auto* p = dynamic_cast<kofxi::AwCart*>(h)) add_unique(reg.carts, p);
            else if (auto* p = dynamic_cast<kofxi::G1Dma*>(h)) add_unique(reg.g1s, p);
            else if (auto* p = dynamic_cast<kofxi::AwFlashDevice*>(h)) add_unique(reg.flashes, &p->chip_);
            else if (auto* p = dynamic_cast<kofxi::AwBoard*>(h)) add_unique(reg.boards, p);
            else if (dynamic_cast<dream::sh4::Tmu*>(h) || dynamic_cast<dream::sh4::Intc*>(h) ||
                     dynamic_cast<dream::holly::Intc*>(h) || dynamic_cast<dream::pvr::Spg*>(h)) {
                // Parte de System: se guarda en walk_system.
            } else if (std::string_view(typeid(*h).name()).find("SerialCapture") != std::string_view::npos) {
                // Solo registra lo que el juego manda por el puerto serie de depuracion: sin estado.
            } else {
                reg.unknown.push_back(typeid(*h).name());
            }
        }
    };
    visit(sys.memory.phys_mmio_);
    visit(sys.memory.p4_mmio_);
    std::fprintf(stderr,
                 "kofxi state: dispositivos regfile=%zu pvr=%zu aica=%zu rtc=%zu g2=%zu sysblock=%zu "
                 "dmac=%zu maple=%zu cart=%zu g1=%zu flash=%zu board=%zu desconocidos=%zu\n",
                 reg.regfiles.size(), reg.pvrs.size(), reg.aicas.size(), reg.rtcs.size(),
                 reg.g2s.size(), reg.sysblocks.size(), reg.dmacs.size(), reg.maples.size(),
                 reg.carts.size(), reg.g1s.size(), reg.flashes.size(), reg.boards.size(),
                 reg.unknown.size());
    for (const auto& u : reg.unknown) std::fprintf(stderr, "kofxi state: SIN GUARDAR: %s\n", u.c_str());
    return reg;
}

template <typename IO>
void walk_all(IO& io, dream::System& sys, bool bulk = true) {
    Registry& reg = registry(sys);
    const std::uint32_t magic = 0x4B584932;  // "KXI2" (9.13: Spg/SysBlock/Dmac por campos)
    std::uint32_t m = magic;
    io.pod(m);
    if (m != magic) throw std::runtime_error("kofxi state: snapshot de otro formato");
    walk_system(io, sys);
    walk_memory(io, sys.memory, bulk);
    io.mark("register files");
    for (auto* p : reg.regfiles) io.vec(p->regs_);
    for (auto* p : reg.pvrs) walk_pvr(io, *p);
    for (auto* p : reg.aicas) walk_aica(io, *p);
    io.mark("rtc");
    for (auto* p : reg.rtcs) raw_object(io, *p);
    io.mark("g2 dma");
    for (auto* p : reg.g2s) raw_object(io, *p);
    io.mark("sysblock");
    for (auto* p : reg.sysblocks) walk_sysblock(io, *p);
    io.mark("sh4 dmac");
    for (auto* p : reg.dmacs) walk_dmac(io, *p);
    for (auto* p : reg.maples) walk_maple(io, *p);
    for (auto* p : reg.carts) walk_cart(io, *p);
    io.mark("g1 dma");
    for (auto* p : reg.g1s) raw_object(io, *p);
    for (auto* p : reg.flashes) walk_flash(io, *p);
    for (auto* p : reg.boards) walk_board(io, *p);
}

// ---- Anillo de estados para el rollback ---------------------------------------------------------
// Cada ranura guarda una copia completa de RAM/VRAM/ARAM, pero al guardar solo se copian las
// paginas de 4 KB que cambiaron desde el estado que esa ranura tenia. page_seq[p] es el numero de
// secuencia mas reciente en que se vio escrita la pagina p (por el seguimiento de escritura de
// Windows); una ranura con secuencia s difiere de la memoria actual solo en paginas con
// page_seq > s. Sin seguimiento (otro sistema o KOFXI_NO_WRITE_WATCH) todas cuentan como escritas.
constexpr std::size_t kPage = 4096;

struct Region {
    std::uint8_t* base;
    std::size_t bytes;
    std::size_t first;  // indice de su primera pagina
};

struct Slot {
    // seq: secuencia hasta la que "bulk" coincide con la memoria en las paginas no escritas despues.
    // -1: vacia (se copia todo). valid: se puede cargar (las ranuras de una linea de tiempo
    // abandonada por una carga dejan de ser validas pero conservan su contenido como base).
    std::int64_t seq = -1;
    bool valid = false;
    std::unique_ptr<std::uint8_t[]> bulk;
    Bytes small;
};

struct Ring {
    bool init = false, watch = false;
    std::vector<Region> regions;
    std::size_t pages = 0;
    std::vector<std::int64_t> page_seq;
    std::vector<void*> addrs;
    std::vector<Slot> slots;
    std::int64_t seq = 0;
    // estadisticas
    std::uint64_t saves = 0, loads = 0, pages_saved = 0, pages_loaded = 0, dirty_seen = 0;
    double save_us = 0, save_max_us = 0, load_us = 0, load_max_us = 0;
} R;

double ring_now_us() {
    return std::chrono::duration<double, std::micro>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

void ring_init(dream::System& sys) {
    if (R.init) return;
    R.init = true;
    auto& m = sys.memory;
    using M = dream::mem::DcMemory;
    R.regions = {{m.ram_.get(), M::kRamSize, 0},
                 {m.vram_.get(), M::kVramSize, M::kRamSize / kPage},
                 {m.aram_.get(), M::kAramSize, (M::kRamSize + M::kVramSize) / kPage}};
    R.pages = (M::kRamSize + M::kVramSize + M::kAramSize) / kPage;
    R.page_seq.assign(R.pages, 0);
    R.addrs.resize(M::kRamSize / kPage);
    R.watch = m.write_watch();
#ifdef _WIN32
    if (R.watch) {  // empieza limpio: la primera ranura se llena entera de todos modos
        for (auto& r : R.regions) ResetWriteWatch(r.base, r.bytes);
    }
#endif
    std::fprintf(stderr, "kofxi state ring: seguimiento de escritura %s\n",
                 R.watch ? "ACTIVO" : "no disponible (copia completa)");
}

void ring_scan(std::int64_t mark) {
#ifdef _WIN32
    if (R.watch) {
        for (auto& r : R.regions) {
            ULONG_PTR count = r.bytes / kPage;
            DWORD gran = 0;
            if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, r.base, r.bytes, R.addrs.data(), &count,
                              &gran) != 0) {
                for (std::size_t p = 0; p < r.bytes / kPage; ++p) R.page_seq[r.first + p] = mark;
                continue;
            }
            R.dirty_seen += count;
            for (ULONG_PTR i = 0; i < count; ++i) {
                const std::size_t off = static_cast<std::uint8_t*>(R.addrs[i]) - r.base;
                R.page_seq[r.first + off / kPage] = mark;
            }
        }
        return;
    }
#endif
    std::fill(R.page_seq.begin(), R.page_seq.end(), mark);
    R.dirty_seen += R.pages;
}

inline std::uint8_t* page_ptr(std::size_t p) {
    const Region* r = &R.regions[0];
    if (p >= R.regions[2].first) r = &R.regions[2];
    else if (p >= R.regions[1].first) r = &R.regions[1];
    return r->base + (p - r->first) * kPage;
}

}  // namespace

// 9.9.3: reiniciar el juego crea una maquina nueva dentro del mismo proceso. El anillo y la lista de
// dispositivos apuntaban a la memoria de la anterior (ya liberada) y el primer guardado del run-ahead
// leia de ahi: el juego se cerraba solo al reiniciar con RUN-AHEAD encendido.
void kofxi_state_new_session() {
    ++g_state_session;
    R = Ring{};
    g_marks.clear();
    kofxi_idle_state_reset();
    kofxi_idle_new_session();
}

// Guarda el estado en la ranura `slot` del anillo (de `count` ranuras).
bool kofxi_ring_save(dream::System& sys, unsigned slot, unsigned count) {
    if (sys.nesting != 0) return false;
    ring_init(sys);
    if (R.slots.size() < count) R.slots.resize(count);
    Slot& s = R.slots[slot % R.slots.size()];
    const double t0 = ring_now_us();
    const std::int64_t S = ++R.seq;
    ring_scan(S);
    if (!s.bulk) s.bulk.reset(new std::uint8_t[R.pages * kPage]);
    std::uint64_t copied = 0;
    for (std::size_t p = 0; p < R.pages; ++p) {
        if (R.page_seq[p] > s.seq) {
            std::memcpy(s.bulk.get() + p * kPage, page_ptr(p), kPage);
            ++copied;
        }
    }
    g_marks.clear();
    s.small.clear();
    Writer w{s.small};
    walk_all(w, sys, false);
    s.seq = S;
    s.valid = true;
    const double dt = ring_now_us() - t0;
    ++R.saves;
    R.pages_saved += copied;
    R.save_us += dt;
    R.save_max_us = std::max(R.save_max_us, dt);
    return true;
}

// Carga la ranura `slot`. Las ranuras mas nuevas que ella quedan invalidas (otra linea de tiempo).
bool kofxi_ring_load(dream::System& sys, unsigned slot) {
    if (!R.init || R.slots.empty()) return false;
    Slot& s = R.slots[slot % R.slots.size()];
    if (s.seq < 1 || !s.valid) return false;
    const double t0 = ring_now_us();
    const std::int64_t N = ++R.seq;
    ring_scan(N);
    std::uint64_t copied = 0;
    for (std::size_t p = 0; p < R.pages; ++p) {
        if (R.page_seq[p] > s.seq) {
            std::memcpy(page_ptr(p), s.bulk.get() + p * kPage, kPage);
            ++copied;
        }
    }
    Reader r{s.small.data(), s.small.data() + s.small.size()};
    walk_all(r, sys, false);
    // Las ranuras guardadas despues de esta quedan en una linea de tiempo abandonada: no se pueden
    // cargar. Su contenido coincide con el de esta en toda pagina no escrita despues de s.seq, asi
    // que al volver a guardar en ellas basta copiar esas paginas (antes se marcaban -1 y se copiaba
    // la memoria entera: ~5.300 paginas y 2 ms por guardado justo despues de cada rollback).
    for (auto& o : R.slots)
        if (&o != &s && o.seq > s.seq) {
            o.seq = s.seq;
            o.valid = false;
        }
    for (auto* a : registry(sys).aicas) a->mixer.dsp_.dirty = true;
    kofxi_idle_state_reset();
    const double dt = ring_now_us() - t0;
    ++R.loads;
    R.pages_loaded += copied;
    R.load_us += dt;
    R.load_max_us = std::max(R.load_max_us, dt);
    return true;
}

void kofxi_ring_report() {
    if (!R.init) return;
    std::fprintf(stderr,
                 "kofxi state ring: %llu guardados (promedio %.0f us, max %.0f us, %.1f paginas "
                 "copiadas, %.1f paginas escritas por cuadro, parte fija %zu bytes), %llu cargas "
                 "(promedio %.0f us, max %.0f us, %.1f paginas)\n",
                 (unsigned long long)R.saves, R.saves ? R.save_us / R.saves : 0.0, R.save_max_us,
                 R.saves ? double(R.pages_saved) / R.saves : 0.0,
                 R.saves ? double(R.dirty_seen) / (R.saves + R.loads) : 0.0,
                 R.slots.empty() ? std::size_t(0) : R.slots[0].small.size(),
                 (unsigned long long)R.loads, R.loads ? R.load_us / R.loads : 0.0, R.load_max_us,
                 R.loads ? double(R.pages_loaded) / R.loads : 0.0);
}

// Mapa de direcciones del proceso para el modo portatil (se arma una vez).
void build_ptr_map(dream::System& sys) {
    if (!g_ptr.ranges.empty()) return;
    auto add = [](const void* p, std::size_t n) {
        const auto a = reinterpret_cast<std::uintptr_t>(p);
        if (p && n) g_ptr.ranges.emplace_back(a, a + n);
    };
#ifdef _WIN32
    // El ejecutable (tablas virtuales y tablas constantes): las regiones de memoria que el sistema
    // reservo junto con este codigo. Sin leer la cabecera del .exe (etapa 3e: Windows Defender
    // marco como sospechoso el ejecutable que la leia).
    MEMORY_BASIC_INFORMATION mbi{};
    static const int anchor = 0;
    if (VirtualQuery(&anchor, &mbi, sizeof mbi) && mbi.AllocationBase) {
        const auto* base = static_cast<const std::uint8_t*>(mbi.AllocationBase);
        const std::uint8_t* at = base;
        while (VirtualQuery(at, &mbi, sizeof mbi) && mbi.AllocationBase == base && mbi.RegionSize)
            at = static_cast<const std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
        add(base, static_cast<std::size_t>(at - base));
    }
#elif defined(__APPLE__)
    // Lo mismo en macOS: los segmentos del ejecutable (imagen 0), con el desplazamiento de ASLR de
    // este proceso. Sin esto, cargar el estado de otra ejecucion restauraba direcciones viejas y el
    // juego caia en el cuadro 0.
    {
        const auto* header = reinterpret_cast<const mach_header_64*>(_dyld_get_image_header(0));
        const auto slide = static_cast<std::uintptr_t>(_dyld_get_image_vmaddr_slide(0));
        const auto* command = reinterpret_cast<const load_command*>(header + 1);
        for (std::uint32_t i = 0; i < header->ncmds; ++i) {
            if (command->cmd == LC_SEGMENT_64) {
                const auto* seg = reinterpret_cast<const segment_command_64*>(command);
                if (std::strcmp(seg->segname, SEG_PAGEZERO) != 0)
                    add(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(seg->vmaddr) + slide),
                        static_cast<std::size_t>(seg->vmsize));
            }
            command = reinterpret_cast<const load_command*>(reinterpret_cast<const char*>(command) + command->cmdsize);
        }
    }
#else
    // Linux (9.12.1): los segmentos cargados del ejecutable, el primer objeto de dl_iterate_phdr.
    dl_iterate_phdr(
        [](dl_phdr_info* info, std::size_t, void* data) -> int {
            auto& out = *static_cast<std::vector<std::pair<std::uintptr_t, std::uintptr_t>>*>(data);
            for (int i = 0; i < info->dlpi_phnum; ++i) {
                const auto& ph = info->dlpi_phdr[i];
                if (ph.p_type == PT_LOAD && ph.p_memsz)
                    out.emplace_back(info->dlpi_addr + ph.p_vaddr, info->dlpi_addr + ph.p_vaddr + ph.p_memsz);
            }
            return 1;  // solo el programa principal
        },
        &g_ptr.ranges);
#endif
    using M = dream::mem::DcMemory;
    add(&sys, sizeof sys);
    add(sys.memory.ram_.get(), M::kRamSize);
    add(sys.memory.vram_.get(), M::kVramSize);
    add(sys.memory.aram_.get(), M::kAramSize);
    add(sys.memory.ocram_.get(), M::kOcramSize);
    add(sys.memory.flash_.get(), M::kFlashSize);
    add(sys.memory.bios_.get(), M::kBiosSize);
    Registry& reg = registry(sys);
    for (auto* p : reg.regfiles) add(p, sizeof *p);
    for (auto* p : reg.pvrs) add(p, sizeof *p);
    for (auto* p : reg.aicas) {
        add(p, sizeof *p);
        add(p->mixer.chans_, 64 * dream::aica::kMixerChannelBytes);
    }
    for (auto* p : reg.rtcs) add(p, sizeof *p);
    for (auto* p : reg.g2s) add(p, sizeof *p);
    for (auto* p : reg.sysblocks) add(p, sizeof *p);
    for (auto* p : reg.dmacs) add(p, sizeof *p);
    for (auto* p : reg.maples) add(p, sizeof *p);
    for (auto* p : reg.carts) add(p, sizeof *p);
    for (auto* p : reg.g1s) add(p, sizeof *p);
    for (auto* p : reg.flashes) add(p, sizeof *p);
    for (auto* p : reg.boards) add(p, sizeof *p);
    // std::function: pueden capturar objetos de fuera de la emulacion; se conservan enteras.
    auto fn = [](const void* p, std::size_t n) {
        const auto a = reinterpret_cast<std::uintptr_t>(p);
        g_ptr.fns.emplace_back(a, a + n);
    };
    fn(&sys.spg.on_vblank_out, sizeof sys.spg.on_vblank_out);
    for (auto* p : reg.sysblocks) fn(&p->on_soft_reset, sizeof p->on_soft_reset);
    for (auto* p : reg.dmacs) fn(&p->on_transfer_end, sizeof p->on_transfer_end);
}

// API para el resto del port (rollback y prueba).
bool kofxi_state_save(dream::System& sys, std::vector<std::uint8_t>& out) {
    if (sys.nesting != 0) return false;  // dentro de una excepcion: no es un punto seguro
    g_marks.clear();
    out.clear();
    out.reserve(32u << 20);
    Writer w{out};
    walk_all(w, sys);
    return true;
}

bool kofxi_state_safe_point(dream::System& sys) { return sys.nesting == 0; }

// Estado portatil para guardar en archivo y cargar en otro proceso u otro PC (netplay.state).
bool kofxi_state_save_portable(dream::System& sys, std::vector<std::uint8_t>& out) {
    if (sys.nesting != 0) return false;
    build_ptr_map(sys);
    g_ptr.masked = 0;
    g_raw_spans.clear();
    g_portable = true;
    g_marks.clear();
    out.clear();
    out.reserve(32u << 20);
    Writer w{out};
    g_layout = 0;
    walk_all(w, sys);
    const std::uint64_t layout = g_layout;
    w.raw(&layout, sizeof layout);
    g_portable = false;
    return true;
}

void kofxi_state_load_portable(dream::System& sys, const std::vector<std::uint8_t>& in) {
    build_ptr_map(sys);
    g_portable = true;
    try {
        Reader r{in.data(), in.data() + in.size()};
        g_layout = 0;
        walk_all(r, sys);
        const std::uint64_t mine = g_layout;
        std::uint64_t theirs = 0;
        r.raw(&theirs, sizeof theirs);
        if (theirs != mine)
            throw std::runtime_error("kofxi state: estado de otro sistema (la forma de los datos no coincide)");
    } catch (...) {
        g_portable = false;
        throw;
    }
    g_portable = false;
    // 9.9.2: los punteros de los canales de sonido que dependen de los registros quedaban con los
    // del proceso que carga (el modo portatil conserva las direcciones propias). Con otro sonido
    // sonando en ese momento el canal decodificaba con otro formato y la partida se separaba unos
    // cuadros despues (espectador: OUT OF SYNC en el cuadro 18).
    unsigned fixed = 0;
    for (auto* a : registry(sys).aicas) {
        a->mixer.dsp_.dirty = true;
        fixed += a->mixer.rebind_after_load();
    }
    if (fixed) std::fprintf(stderr, "kofxi state: %u canales de sonido reajustados al cargar\n", fixed);
    kofxi_idle_state_reset();
}

// Huella comparable del ultimo guardado portatil: todo menos las copias crudas de objetos. Esas
// copias llevan bytes de relleno entre campos con basura de la memoria de cada proceso (medido en
// la 3e: arm7, canales aica, sysblock y g1 dma salian distintos en el LC y el Acer con la
// emulacion igual). Al cargar, cada PC usa su propio archivo, asi que eso no afecta.
std::uint64_t kofxi_state_agree_hash(const std::vector<std::uint8_t>& data) {
    std::uint64_t h = 0xCBF29CE484222325ull;
    std::size_t at = 0;
    auto mix = [&](std::size_t from, std::size_t to) {
        for (std::size_t k = from; k < to && k < data.size(); ++k) h = (h ^ data[k]) * 0x100000001B3ull;
    };
    for (const auto& [off, n] : g_raw_spans) {
        mix(at, off);
        at = off + n;
    }
    mix(at, data.size());
    return h ? h : 1;
}

// Huella corta de cada seccion del ultimo guardado (para comparar el estado de los dos PCs).
std::string kofxi_state_section_hashes(const std::vector<std::uint8_t>& data) {
    std::string out;
    char buf[96];
    std::snprintf(buf, sizeof buf, "%llu direcciones anuladas;", (unsigned long long)g_ptr.masked);
    out += buf;
    for (std::size_t i = 0; i < g_marks.size(); ++i) {
        const std::size_t a = g_marks[i].first;
        const std::size_t b = i + 1 < g_marks.size() ? g_marks[i + 1].first : data.size();
        std::uint32_t h = 2166136261u;
        for (std::size_t k = a; k < b && k < data.size(); ++k) h = (h ^ data[k]) * 16777619u;
        std::snprintf(buf, sizeof buf, " %s=%08x", g_marks[i].second, h);
        out += buf;
    }
    return out;
}

void kofxi_state_load(dream::System& sys, const std::vector<std::uint8_t>& in) {
    Reader r{in.data(), in.data() + in.size()};
    walk_all(r, sys);
    for (auto* a : registry(sys).aicas) a->mixer.dsp_.dirty = true;  // re-decodificar el programa DSP
    kofxi_idle_state_reset();
}

[[noreturn]] void kofxi_state_resume(dream::System& sys, std::uint32_t pc) {
    sys.ctx.pc = pc;
    throw dream::sh4::NonLocalReturn{pc};
}

const char* kofxi_state_section_at(std::size_t offset) {
    const char* name = "?";
    for (const auto& [off, n] : g_marks) {
        if (off > offset) break;
        name = n;
    }
    return name;
}

// ---- DSP de efectos fuera del rollback (ronda 9) ----
// El DSP solo produce el eco/reverberacion que se oye. Con KOFXI_DSP_KEEP=1 no corre durante la
// re-simulacion y su estado (registros internos, EFREG y el anillo que usa en la memoria de sonido)
// sigue el tiempo real: se toma antes de cargar un estado y se repone despues.
// Ronda 9b: el anillo solo cuenta si el juego cargo un programa DSP (MPRO no vacio) y se calcula
// desde los registros RBP/RBL. Al arrancar, sin programa, el anillo por defecto cae sobre el
// programa del ARM7 al inicio de la memoria de sonido: reponerlo ahi rompia la re-simulacion.
namespace {
struct DspKeep {
    bool valid = false;
    dream::aica::Mixer::DspState state{};
    std::uint8_t efreg[64]{};
    std::uint32_t rbp = 0, bytes = 0;
    std::vector<std::uint8_t> ring;
} g_dsp_keep;

bool dsp_program_loaded(const std::uint8_t* regs) {
    for (unsigned off = 0x3400; off < 0x3C00; off += 4) {
        std::uint32_t v;
        std::memcpy(&v, regs + off, 4);
        if (v) return true;
    }
    return false;
}

bool dsp_ring_from_regs(const std::uint8_t* regs, std::uint32_t& start, std::uint32_t& bytes) {
    if (!dsp_program_loaded(regs)) return false;
    std::uint32_t w;
    std::memcpy(&w, regs + 0x2804, 4);
    const std::uint32_t rbp = w & 0xFFFu, rbl = (w >> 13) & 3u;
    start = (rbp * 2048u) & 0x1FFFFFu;
    bytes = (8192u << rbl) * 2u;
    if (start >= dream::mem::DcMemory::kAramSize) return false;
    if (bytes > dream::mem::DcMemory::kAramSize - start) bytes = dream::mem::DcMemory::kAramSize - start;
    return true;
}
}  // namespace

bool kofxi_dsp_ring_range(dream::System& sys, std::uint32_t& start, std::uint32_t& bytes) {
    auto& reg = registry(sys);
    if (reg.aicas.empty()) return false;
    return dsp_ring_from_regs(reg.aicas[0]->regs_.data(), start, bytes);
}

void kofxi_dsp_keep_capture(dream::System& sys) {
    auto& reg = registry(sys);
    g_dsp_keep.valid = false;
    if (reg.aicas.empty()) return;
    auto& mx = reg.aicas[0]->mixer;
    if (!dsp_ring_from_regs(mx.regs_, g_dsp_keep.rbp, g_dsp_keep.bytes)) return;
    g_dsp_keep.state = mx.dsp_;
    std::memcpy(g_dsp_keep.efreg, mx.regs_ + 0x3000 + 0x1580, sizeof g_dsp_keep.efreg);
    g_dsp_keep.ring.assign(sys.memory.aram() + g_dsp_keep.rbp,
                           sys.memory.aram() + g_dsp_keep.rbp + g_dsp_keep.bytes);
    g_dsp_keep.valid = true;
}

std::uint64_t g_dsp_keep_restored = 0, g_dsp_keep_skipped = 0;

void kofxi_dsp_keep_restore(dream::System& sys) {
    if (!g_dsp_keep.valid) return;
    auto& reg = registry(sys);
    if (reg.aicas.empty()) return;
    auto& mx = reg.aicas[0]->mixer;
    // El estado cargado debe tener programa y el mismo anillo; si no, se deja como se cargo.
    std::uint32_t rbp = 0, bytes = 0;
    if (!dsp_ring_from_regs(mx.regs_, rbp, bytes) || rbp != g_dsp_keep.rbp || bytes != g_dsp_keep.bytes ||
        mx.dsp_.RBP != g_dsp_keep.state.RBP || mx.dsp_.RBL != g_dsp_keep.state.RBL) {
        ++g_dsp_keep_skipped;
        return;
    }
    const bool stopped = mx.dsp_.stopped;
    mx.dsp_ = g_dsp_keep.state;
    mx.dsp_.stopped = stopped;
    mx.dsp_.dirty = true;  // el programa es el del estado cargado: se decodifica de nuevo
    std::memcpy(mx.regs_ + 0x3000 + 0x1580, g_dsp_keep.efreg, sizeof g_dsp_keep.efreg);
    std::memcpy(sys.memory.aram() + g_dsp_keep.rbp, g_dsp_keep.ring.data(), g_dsp_keep.bytes);
    ++g_dsp_keep_restored;
}
