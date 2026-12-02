// Combined differential for 0C3B34 and the twelve EC94 handlers with the
// recovered 0C3B34 callees composed in C. The reference side runs the emitted
// bodies with the original callees (dev interpreter); the candidate side runs
// the register transcriptions and routes every direct handler call to the
// live-context C adapter. The comparison covers the full Ctx (integer and FPU
// registers, FPSCR, FPUL, cycles), the full 16 MiB RAM, every ordered RAM
// read/store, the outer call sequence and the complete poll/IRQ trace.
//
// 092C28 and 086F54 have no C body and stay original on both sides; their
// exclusion is explicit in the output. This is entry-only: no internal resume
// dispatch, no natural acceptance and no bridge retirement.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include "../devices/uni_a029_event_abi.h"
extern "C" {
#include "hal_mem.h"
}
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using dream::sh4::Ctx;
static void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

// uni.c declares this bridge for its semantic 0C3B34 path. This verifier never
// calls that path; the symbol only has to exist for the linked translation unit.
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    std::fprintf(stderr, "unexpected semantic 079A54 bridge\n");
    std::abort();
}

struct Access {
    bool write; unsigned width; std::uint32_t address, value;
    bool operator==(const Access&) const = default;
};

static std::vector<unsigned char> load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

// deliver_irq hands every check to this hook, so the full (site, cycles)
// sequence of the emitted bodies and of the composed adapters is observable.
struct PollRecorder : dream::sh4::Hooks {
    std::vector<std::pair<std::uint32_t, std::uint64_t>>* out = nullptr;
    void on_poll(Ctx& c, dream::Memory&) override {
        if (out) out->push_back({c.pc, c.cycles});
    }
    void on_trapa(Ctx&, dream::Memory&, std::uint32_t) override {
        throw std::runtime_error("TRAPA in differential harness");
    }
    void on_rte(Ctx&, dream::Memory&) override {
        throw std::runtime_error("RTE in differential harness");
    }
    void on_untranslated(Ctx&, dream::Memory&, std::uint32_t) override {
        throw std::runtime_error("untranslated target in differential harness");
    }
    bool in_exception_frame() const noexcept override { return true; }
};
static PollRecorder g_poll_recorder;
using IrqTrace = std::vector<std::pair<std::uint32_t, std::uint64_t>>;

static void observe(dream::mem::DcMemory& memory, std::vector<Access>& accesses) {
    memory.set_fast_main_ram(nullptr);
    memory.watch_lo = 0x0c000000u;
    memory.watch_hi = 0x0d000000u;
    memory.on_ram_read = [&](std::uint32_t address, std::uint64_t value, unsigned width) {
        accesses.push_back({false, width, address, static_cast<std::uint32_t>(value)});
    };
    memory.on_watch_write = [&](std::uint32_t address, std::uint32_t value, unsigned width) {
        accesses.push_back({true, width, address, value});
    };
}

// Original nested call used by both sides. The reference emits this same
// interpreter path for every callee that is not composed in C; the composed
// adapters use it for their own unresolved nested targets.
static std::vector<std::uint32_t> g_calls;
static void original_guest(Ctx& c, dream::Memory& memory, std::uint32_t target) {
    const auto return_pc = c.pr;
    c.pc = target;
    dream::devinterp::Options options;
    options.call_translated = true;
    options.max_instructions = 4000000;
    options.catch_nonlocal = true;
    check(dream::devinterp::run(c, memory, return_pc, options) ==
              dream::devinterp::Stop::Returned, "original callee did not return");
}
#define REFCALLEE(a) static void fn_##a(Ctx& c, dream::Memory& m) { \
    g_calls.push_back(0x##a##u); original_guest(c, m, 0x##a##u); }
namespace compose_callee_original {
// Nested targets of the generated callee bodies stay on the original
// interpreter on both sides; the C adapters call the same function.
#define NESTED(a) static void fn_##a(Ctx& c, dream::Memory& m) { \
    original_guest(c, m, 0x##a##u); }
NESTED(8c010978) NESTED(8c079918) NESTED(8c079a54) NESTED(8c086f54)
NESTED(8c092c28) NESTED(8c0b0ccc) NESTED(8c0b1370)
NESTED(8c01ce54) NESTED(8c01cf44) NESTED(8c01cfa8) NESTED(8c01d114)
NESTED(8c01d188) NESTED(8c01d23c) NESTED(8c01d66c) NESTED(8c01e202)
NESTED(8c01e8fc) NESTED(8c020168) NESTED(8c020450) NESTED(8c09f0ac)
NESTED(8c0a04a8) NESTED(8c0a0576) NESTED(8c0a0648) NESTED(8c0a0a84)
NESTED(8c0a0b28) NESTED(8c0a0dd6) NESTED(8c0a0e28) NESTED(8c0a0e9c)
NESTED(8c0a377a) NESTED(8c0a3806) NESTED(8c0a3a18) NESTED(8c0bc688)
NESTED(8c0bc694) NESTED(8c0bc6d4) NESTED(8c0bc714) NESTED(8c0bc734)
NESTED(8c0bca98) NESTED(8c0bcad0) NESTED(8c0bcb58) NESTED(8c0bcb90)
NESTED(8c0c6338) NESTED(8c0fc790) NESTED(8c0fc8b8) NESTED(8c0fc934)
#undef NESTED
}
#include "uni_a029_compose_callees_original.inc"
static void fn_8c0bf2b8(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0bf2b8u); compose_callee_original::fn_8c0bf2b8(c, m);
}
static void fn_8c0b16d4(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0b16d4u); compose_callee_original::fn_8c0b16d4(c, m);
}
static void fn_8c0825e4(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0825e4u); compose_callee_original::fn_8c0825e4(c, m);
}
static void fn_8c0bca62(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0bca62u); compose_callee_original::fn_8c0bca62(c, m);
}
static void fn_8c0939b0(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0939b0u); compose_callee_original::fn_8c0939b0(c, m);
}
static void fn_8c08d170(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c08d170u); compose_callee_original::fn_8c08d170(c, m);
}
static void fn_8c0bf808(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0bf808u); compose_callee_original::fn_8c0bf808(c, m);
}
static void fn_8c0b1788(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0b1788u); compose_callee_original::fn_8c0b1788(c, m);
}
static void fn_8c0c62d6(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0c62d6u); compose_callee_original::fn_8c0c62d6(c, m);
}
// 0A2060's generated reference uses the same original interpreter for its 38
// nested targets as the C adapter, so only the body itself is composed.
static void fn_8c0a2060(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c0a2060u); compose_callee_original::fn_8c0a2060(c, m);
}
static void fn_8c086f54(Ctx& c, dream::Memory& m) {
    g_calls.push_back(0x8c086f54u); original_guest(c, m, 0x8c086f54u);
}
#undef REFCALLEE

#include "uni_a029_compose_original.inc"

// Local bridge: same publish/pull and memory callbacks as ExtraFpuBridge; the
// poll vector records every check site even when the deadline is not due.
struct Bridge {
    Ctx& live;
    dream::Memory& memory;
    UniExtraFpuRegs regs{};
    std::vector<std::uint32_t>* polls = nullptr;
    void pull() {
        auto& i = regs.integer;
        std::memcpy(i.r, live.r, sizeof(i.r)); i.t = live.t; i.pr = live.pr;
        i.mach = live.mach; i.macl = live.macl;
        std::memcpy(regs.fr, live.fr, sizeof(regs.fr));
        std::memcpy(regs.xf, live.xf, sizeof(regs.xf));
        regs.fpscr = live.fpscr; regs.fpul = live.fpul;
    }
    void publish() {
        auto& i = regs.integer;
        live.cycles += i.cycles; i.cycles = 0;
        std::memcpy(live.r, i.r, sizeof(i.r)); live.t = i.t; live.pr = i.pr;
        live.mach = i.mach; live.macl = i.macl;
        std::memcpy(live.fr, regs.fr, sizeof(regs.fr));
        std::memcpy(live.xf, regs.xf, sizeof(regs.xf));
        live.fpscr = regs.fpscr; live.fpul = regs.fpul;
    }
    static std::uint32_t read(void* opaque, std::uint32_t pc, std::uint32_t address, unsigned width) {
        auto& b = *static_cast<Bridge*>(opaque); b.publish();
        const auto value = width == 8 ? std::uint32_t(b.memory.read8_at(pc, address)) :
            width == 16 ? std::uint32_t(b.memory.read16_at(pc, address)) : b.memory.read32_at(pc, address);
        b.pull(); return value;
    }
    static void write(void* opaque, std::uint32_t pc, std::uint32_t address,
                      std::uint32_t value, unsigned width) {
        auto& b = *static_cast<Bridge*>(opaque); b.publish();
        if (width == 8) b.memory.write8_at(pc, address, static_cast<std::uint8_t>(value));
        else if (width == 16) b.memory.write16_at(pc, address, static_cast<std::uint16_t>(value));
        else b.memory.write32_at(pc, address, value);
        b.pull();
    }
    static void write_plain(void* opaque, std::uint32_t address, std::uint32_t value) {
        auto& b = *static_cast<Bridge*>(opaque); b.publish(); b.memory.write32(address, value); b.pull();
    }
    static std::uint32_t read_plain(void* opaque, std::uint32_t address, unsigned width) {
        auto& b = *static_cast<Bridge*>(opaque); b.publish();
        const auto value = width == 8 ? std::uint32_t(b.memory.read8(address)) :
            width == 16 ? std::uint32_t(b.memory.read16(address)) : b.memory.read32(address);
        b.pull(); return value;
    }
    static std::uint32_t read_fast(void* opaque, std::uint32_t address, unsigned width) {
        auto& b = *static_cast<Bridge*>(opaque); b.publish();
        const auto value = width == 8 ? std::uint32_t(b.memory.read8_fast(address)) :
            width == 16 ? std::uint32_t(b.memory.read16_fast(address)) : b.memory.read32_fast(address);
        b.pull(); return value;
    }
};

static void poll(void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
    auto& b = *static_cast<Bridge*>(opaque);
    if (b.polls) b.polls->push_back(pc);
    b.publish();
    if (b.live.cycles >= b.live.next_event) { b.live.pc = pc; dream::sh4::deliver_irq(b.live, b.memory); }
    b.pull();
}

// Every direct handler call is composed when a register body exists. The
// default keeps unresolved nested targets on the original interpreter. The C
// adapter owns its own nested callbacks so these do not leak into the outer
// call trace, matching the reference, where nested calls are interpreted.
static void composed_invoke(void* opaque, std::uint32_t target, UniExtraFpuRegs* regs) {
    auto& b = *static_cast<Bridge*>(opaque);
    b.publish(); b.live.pc = regs->integer.pc;
    g_calls.push_back(target);
    switch (target) {
        case 0x8c0bf2b8u: kofxi::call_a029_0bf2b8(b.live, b.memory); break;
        case 0x8c0b16d4u: kofxi::call_a029_0b16d4(b.live, b.memory, original_guest); break;
        case 0x8c0825e4u: kofxi::call_a029_0825e4(b.live, b.memory); break;
        case 0x8c0bca62u: kofxi::call_a029_0bca62(b.live, b.memory); break;
        case 0x8c0939b0u: kofxi::call_a029_0939b0<original_guest>(b.live, b.memory); break;
        case 0x8c08d170u: kofxi::call_a029_08d170(b.live, b.memory); break;
        case 0x8c0bf808u: kofxi::call_a029_0bf808<original_guest>(b.live, b.memory); break;
        case 0x8c0b1788u: kofxi::call_a029_0b1788<original_guest>(b.live, b.memory); break;
        case 0x8c0a2060u: kofxi::call_a029_event_dispatch<original_guest>(b.live, b.memory); break;
        case 0x8c0c62d6u: kofxi::call_a029_0c62d6(b.live, b.memory); break;
        default: original_guest(b.live, b.memory, target); break;
    }
    b.pull(); regs->integer.pc = b.live.pr;
}

using BodyFpu = std::uint32_t (*)(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);

template<BodyFpu Body>
static void candidate_body(Ctx& c, dream::Memory& m) {
    const auto entry_pr = c.pr;
    Bridge bridge{c, m};
    bridge.pull(); bridge.regs.integer.pc = c.pc;
    UniExtraFpuCalls calls{};
    calls.context = &bridge;
    calls.poll = poll;
    calls.invoke = composed_invoke;
    const UniExtraMemory memory{&bridge, Bridge::read, Bridge::write, Bridge::write_plain,
        Bridge::read_plain, Bridge::read_fast};
    Body(&bridge.regs, &calls, &memory);
    bridge.publish();
    if (c.pr != entry_pr) dream::sh4::nonlocal_return(c, m, c.pr);
}

struct Outcome {
    Ctx ctx{};
    std::vector<unsigned char> ram;
    std::vector<Access> accesses;
    std::vector<std::uint32_t> calls;
    std::vector<std::uint32_t> polls;
    IrqTrace irq;
    unsigned devices = 0;
};

static Outcome run_original(dream::mem::DcMemory& memory, const Ctx& initial,
                            const std::vector<unsigned char>& before,
                            void (*body)(Ctx&, dream::Memory&)) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    g_calls.clear();
    g_poll_recorder.out = &out.irq;
    auto advance = memory.on_device_access;
    memory.on_device_access = [&] { ++out.devices; if (advance) advance(); };
    body(out.ctx, memory);
    memory.on_device_access = advance;
    g_poll_recorder.out = nullptr;
    out.calls = g_calls;
    if (memory.faults().total() != 0u) {
        for (const auto& f : memory.faults().records())
            std::fprintf(stderr, "ref fault addr=%08x size=%u write=%u count=%llu\n",
                         f.addr, f.size, f.write,
                         static_cast<unsigned long long>(f.count));
        throw std::runtime_error("emitted reference faulted; not PASS");
    }
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM");
    return out;
}

static Outcome run_candidate(dream::mem::DcMemory& memory, const Ctx& initial,
                             const std::vector<unsigned char>& before,
                             void (*body)(Ctx&, dream::Memory&)) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    g_calls.clear();
    g_poll_recorder.out = &out.irq;
    auto advance = memory.on_device_access;
    memory.on_device_access = [&] { ++out.devices; if (advance) advance(); };
    body(out.ctx, memory);
    memory.on_device_access = advance;
    g_poll_recorder.out = nullptr;
    out.calls = g_calls;
    if (memory.faults().total() != 0u) {
        for (const auto& f : memory.faults().records())
            std::fprintf(stderr, "cand fault addr=%08x size=%u write=%u count=%llu\n",
                         f.addr, f.size, f.write,
                         static_cast<unsigned long long>(f.count));
        throw std::runtime_error("C composition faulted; not PASS");
    }
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM after C composition");
    return out;
}

static bool equal_case(const Outcome& original, const Outcome& actual) {
    return !std::memcmp(&original.ctx, &actual.ctx, sizeof(Ctx)) &&
        original.ctx.cycles == actual.ctx.cycles &&
        original.ctx.fpscr == actual.ctx.fpscr &&
        original.ram == actual.ram &&
        original.accesses == actual.accesses &&
        original.calls == actual.calls &&
        original.devices == actual.devices &&
        original.irq == actual.irq;
}

static void report_mismatch(const Outcome& original, const Outcome& actual) {
    for (unsigned i = 0; i < 16; ++i) if (actual.ctx.r[i] != original.ctx.r[i])
        std::fprintf(stderr, "ctx r%u expected=%08x actual=%08x\n",
                     i, original.ctx.r[i], actual.ctx.r[i]);
    for (unsigned i = 0; i < 16; ++i) {
        if (std::memcmp(&actual.ctx.fr[i], &original.ctx.fr[i], 4) != 0)
            std::fprintf(stderr, "ctx fr%u expected=%08x actual=%08x\n", i,
                         dream::sh4::f2u(original.ctx.fr[i]), dream::sh4::f2u(actual.ctx.fr[i]));
        if (std::memcmp(&actual.ctx.xf[i], &original.ctx.xf[i], 4) != 0)
            std::fprintf(stderr, "ctx xf%u expected=%08x actual=%08x\n", i,
                         dream::sh4::f2u(original.ctx.xf[i]), dream::sh4::f2u(actual.ctx.xf[i]));
    }
    if (actual.ctx.t != original.ctx.t)
        std::fprintf(stderr, "ctx t expected=%u actual=%u\n", original.ctx.t, actual.ctx.t);
    if (actual.ctx.fpscr != original.ctx.fpscr)
        std::fprintf(stderr, "ctx fpscr expected=%08x actual=%08x\n",
                     original.ctx.fpscr, actual.ctx.fpscr);
    if (actual.ctx.fpul != original.ctx.fpul)
        std::fprintf(stderr, "ctx fpul expected=%08x actual=%08x\n",
                     original.ctx.fpul, actual.ctx.fpul);
    std::fprintf(stderr, "cycles expected=%llu actual=%llu pc expected=%08x actual=%08x\n",
                 static_cast<unsigned long long>(original.ctx.cycles),
                 static_cast<unsigned long long>(actual.ctx.cycles),
                 original.ctx.pc, actual.ctx.pc);
    if (original.accesses != actual.accesses) {
        const auto n = std::min(original.accesses.size(), actual.accesses.size());
        std::fprintf(stderr, "accesses expected=%zu actual=%zu\n",
                     original.accesses.size(), actual.accesses.size());
        for (std::size_t i = 0; i < n; ++i) if (!(original.accesses[i] == actual.accesses[i])) {
            const auto& e = original.accesses[i];
            const auto& a = actual.accesses[i];
            std::fprintf(stderr, "access %zu expected=%d/%u/%08x/%08x actual=%d/%u/%08x/%08x\n",
                         i, e.write, e.width, e.address, e.value,
                         a.write, a.width, a.address, a.value);
            break;
        }
    }
    if (original.calls != actual.calls) {
        std::fprintf(stderr, "calls expected=%zu actual=%zu\n",
                     original.calls.size(), actual.calls.size());
        const auto n = std::min(original.calls.size(), actual.calls.size());
        for (std::size_t i = 0; i < n; ++i) if (original.calls[i] != actual.calls[i]) {
            std::fprintf(stderr, "call %zu expected=%08x actual=%08x\n", i,
                         original.calls[i], actual.calls[i]);
            break;
        }
    }
    if (original.devices != actual.devices)
        std::fprintf(stderr, "devices expected=%u actual=%u\n", original.devices, actual.devices);
    if (original.irq != actual.irq) {
        std::fprintf(stderr, "irq expected=%zu actual=%zu\n", original.irq.size(), actual.irq.size());
        const auto n = std::min(original.irq.size(), actual.irq.size());
        for (std::size_t i = 0; i < n; ++i) if (original.irq[i] != actual.irq[i]) {
            std::fprintf(stderr, "irq %zu expected=%08x/%llu actual=%08x/%llu\n", i,
                         original.irq[i].first,
                         static_cast<unsigned long long>(original.irq[i].second),
                         actual.irq[i].first,
                         static_cast<unsigned long long>(actual.irq[i].second));
            break;
        }
    }
    if (original.ram != actual.ram) {
        for (std::size_t i = 0; i < original.ram.size(); ++i)
            if (original.ram[i] != actual.ram[i]) {
                std::fprintf(stderr, "ram first difference at %06zx expected=%02x actual=%02x\n",
                             i, original.ram[i], actual.ram[i]);
                break;
            }
    }
}

static void compare_or_throw(const Outcome& original, const Outcome& actual, const char* what) {
    if (!equal_case(original, actual)) {
        report_mismatch(original, actual);
        throw std::runtime_error(std::string("composition mismatch: ") + what);
    }
}

// Negative controls: every comparison dimension must reject a one-bit change.
static unsigned negative_controls(const Outcome& base) {
    unsigned guards = 0;
    auto bad = base;
    bad.ctx.cycles ^= 1u; if (!equal_case(base, bad)) ++guards;
    bad = base; bad.ctx.r[3] ^= 1u; if (!equal_case(base, bad)) ++guards;
    bad = base; bad.ctx.t ^= 1u; if (!equal_case(base, bad)) ++guards;
    bad = base; bad.ctx.fpscr ^= 1u; if (!equal_case(base, bad)) ++guards;
    bad = base; std::memcpy(&bad.ctx.fr[0], std::array<std::uint32_t, 1>{0x7fc00001u}.data(), 4);
        if (!equal_case(base, bad)) ++guards;
    bad = base; if (!bad.ram.empty()) bad.ram[bad.ram.size() / 2u] ^= 1u;
        if (!equal_case(base, bad)) ++guards;
    bad = base; if (!bad.accesses.empty()) {
        bad.accesses.front().width = bad.accesses.front().width == 4u ? 2u : 4u;
        if (!equal_case(base, bad)) ++guards;
    }
    bad = base; if (!bad.calls.empty()) { bad.calls.front() ^= 0x40u; if (!equal_case(base, bad)) ++guards; }
    bad = base; bad.devices ^= 1u; if (!equal_case(base, bad)) ++guards;
    bad = base; bad.irq.push_back({0x8c0c3b34u, 1u}); if (!equal_case(base, bad)) ++guards;
    return guards;
}

static const std::uint32_t kObject = 0x8c1a8000u;
static const std::uint32_t kDescriptor = 0x8c1a9000u;
static const std::uint32_t kCursor = 0x8c1ab000u;
static const std::uint32_t kTable = 0x8c35be08u;
static const std::uint32_t kCamera = 0x8c27caa8u;
static const std::uint32_t kPoolCount = 0x8c193444u;
static const std::uint32_t kPoolArray = 0x8c193044u;
static const std::uint32_t kSyntheticNode = 0x8c1b0000u;
static const std::uint32_t kContext = 0x8c19fed8u;

struct CaseSpec {
    int alloc_count = 4;       // -1 keeps the captured pool; >=0 seeds that many successes
    bool parent_null = false;
    std::uint32_t index = 1u;
    std::uint32_t spin = 2u;
    std::uint32_t actor_flags = 3u;
    std::uint32_t align = 0u;
    std::uint16_t x = 0x7fffu;
    std::uint16_t y = 0x8000u;
    std::uint16_t camera_x = 0x1234u;
    std::uint16_t camera_y = 0x5678u;
    bool sz = false;
    bool irq = false;
    std::uint32_t selector = 0u;
};

static void seed_pool(dream::mem::DcMemory& memory, int allocations) {
    memory.write16(kPoolCount, static_cast<std::uint16_t>(255 - allocations));
    for (int i = 0; i < allocations; ++i)
        memory.write32(kPoolArray + 4u * static_cast<unsigned>(255 - allocations + i),
                       kSyntheticNode + 0x4000u * static_cast<unsigned>(i));
    memory.write32(kPoolArray + 4u * 255u, 0u);
}

static void seed_scene(dream::mem::DcMemory& memory, const std::vector<unsigned char>& snapshot,
                       const CaseSpec& spec, bool is_handler_0c3b34) {
    std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
    memory.on_ram_read = {};
    memory.on_watch_write = {};
    memory.faults().clear();
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = false;
    memory.write32(kObject + 16u, spec.parent_null ? 0u : kDescriptor);
    memory.write32(kContext + 16u, spec.parent_null ? 0u : kDescriptor);
    memory.write32(kObject + 0xd8u, 0x8c1a7000u);
    memory.write32(kDescriptor + 0xdcu, 0x8c1a6000u);
    memory.write32(kDescriptor + 0x8u, 0x5au);
    memory.write16(kDescriptor + 0xf2u, 0x5a5au);
    memory.write16(kDescriptor + 0x5e0u, 0x1234u);
    memory.write32(kDescriptor + 0x5e8u, 0xdeadbeefu);
    memory.write32(kDescriptor + 220u, (spec.index << 2) | (spec.spin & 3u));
    memory.write32(kDescriptor + 0x220u, (spec.index << 2) | (spec.spin & 3u));
    memory.write32(kDescriptor + 0x268u, 0xfeedfaceu);
    memory.write8(kDescriptor + 140u, static_cast<std::uint8_t>(spec.actor_flags));
    memory.write8(kDescriptor + 0x8cu, static_cast<std::uint8_t>(spec.actor_flags));
    memory.write8(kDescriptor + 0x59cu, 0u);
    memory.write16(kDescriptor, 0x1234u);
    memory.write16(kDescriptor + 2u, 0x5678u);
    memory.write16(kCamera - 4u, 0x1111u);
    memory.write16(kCamera - 2u, 0x2222u);
    memory.write16(kCamera + 0u, spec.camera_x);
    memory.write16(kCamera + 2u, spec.camera_y);
    memory.write16(kCamera + 4u, 0x3333u);
    const std::uint32_t base = kCursor + spec.align;
    const std::uint32_t x_address = spec.align == 2u ? base - 2u : base;
    const std::uint32_t y_address = spec.align == 2u ? base : base + 4u;
    memory.write16(kCursor - 6u, 0x1111u);
    memory.write16(kCursor - 4u, 0x2222u);
    memory.write16(kCursor + 0u, 0x3333u);
    memory.write16(kCursor + 2u, 0x4444u);
    memory.write16(kCursor + 4u, 0x5555u);
    memory.write16(kCursor + 6u, 0x6666u);
    memory.write16(x_address, spec.x);
    memory.write16(y_address, spec.y);
    for (unsigned slot = 0; slot < 4; ++slot) {
        memory.write32(kTable + slot * 36u, 0u);
        memory.write8(0x8c35bde4u + slot, 0xa5u);
        memory.write8(0x8c35bdecu + slot * 36u, 0x5au);
        memory.write32(0x8c35bdf0u + slot * 36u, 0xdeadc0deu);
    }
    if (spec.alloc_count >= 0) seed_pool(memory, spec.alloc_count);
    check(memory.faults().total() == 0u, "synthetic seeding faulted");
    (void)is_handler_0c3b34;
}

static Ctx initial_ctx(std::uint32_t target, const CaseSpec& spec) {
    Ctx c{};
    const bool handler = target == 0x8c0c3b34u;
    c.pc = target; c.pr = 0x8c00f000u;
    c.cycles = (1ull << 33) + 71u;
    c.next_event = spec.irq ? c.cycles : ~std::uint64_t{0};
    for (unsigned i = 0; i < 16; ++i) c.r[i] = 0xa5000000u + i * 0x10101u;
    c.r[4] = handler ? (0x1100u | spec.selector) : 0x5au;
    c.r[5] = handler ? kContext : kObject;
    c.r[6] = kCursor + spec.align;
    c.r[7] = 0xa7a70000u | spec.x;
    c.r[15] = 0x8c00e000u;
    c.mach = 0x12345678u; c.macl = 0x9abcdef0u;
    for (unsigned i = 0; i < 16; ++i) {
        const std::uint32_t fr = 0x3f000001u + i * 0x1234u, xf = 0xbf000001u + i * 0x4321u;
        std::memcpy(&c.fr[i], &fr, 4); std::memcpy(&c.xf[i], &xf, 4);
    }
    const std::uint32_t fr0 = 0x3f800000u, fr1 = 0x40000000u, fr3 = 0x40400000u, fr4 = 0x40800000u;
    std::memcpy(&c.fr[0], &fr0, 4); std::memcpy(&c.fr[1], &fr1, 4);
    std::memcpy(&c.fr[3], &fr3, 4); std::memcpy(&c.fr[4], &fr4, 4);
    c.fpul = 0xa5a55a5au; c.fpscr = spec.sz ? (1u << 20) : 0u;
    for (unsigned i = 0; i < 8; ++i) c.r_bank[i] = 0xbabe0000u + i;
    return c;
}

struct Entry {
    std::uint32_t address;
    void (*original)(Ctx&, dream::Memory&);
    void (*candidate)(Ctx&, dream::Memory&);
    const char* name;
};

int main(int argc, char** argv) try {
    std::set_terminate([] { std::fprintf(stderr, "TERMINATE\n"); std::abort(); });
    check(argc == 3, "usage: verifier <ROM 8MiB> <16MiB snapshot>");
    auto image = load(argv[1]);
    auto snapshot = load(argv[2]);
    check(image.size() == 0x800000u, "wrong ROM size");
    check(snapshot.size() == 0x1000000u, "wrong snapshot size");
    // Entry-byte identity for the handler and its ten direct callees.
    const std::array<std::pair<std::uint32_t, std::uint16_t>, 11> entries{{
        {0x8c0c3b34u, 0x2f86u}, {0x8c0bf2b8u, 0x7ff4u}, {0x8c0b16d4u, 0x4f22u},
        {0x8c0825e4u, 0x7ff8u}, {0x8c0bca62u, 0x7ffcu}, {0x8c0939b0u, 0x4f22u},
        {0x8c08d170u, 0x7ff0u}, {0x8c0bf808u, 0x4f22u}, {0x8c0b1788u, 0x4f22u},
        {0x8c0a2060u, 0x2f86u}, {0x8c0c62d6u, 0x7ff4u}}};
    for (const auto& entry : entries) {
        const std::uint32_t ram_offset = entry.first & 0x00ffffffu;
        check(snapshot[ram_offset] == (entry.second & 0xffu) &&
              snapshot[ram_offset + 1u] == (entry.second >> 8), "entry bytes differ from ROM");
    }

    dream::System system;
    auto& memory = system.memory;
    system.install();
    memory.faults().clear();
    hal_mem_set_ram(memory.ram());
    dream::sh4::set_hooks(&g_poll_recorder);

    const Entry table[] = {
        {0x8c0c3b34u, compose_original::fn_8c0c3b34,
         &candidate_body<uni_a029_0c3b34_regs>, "0C3B34"},
        {0x8c0c4aceu, compose_original::fn_8c0c4ace,
         &candidate_body<uni_a029_0c4ace_regs>, "0C4ACE"},
        {0x8c0c4c32u, compose_original::fn_8c0c4c32,
         &candidate_body<uni_a029_0c4c32_regs>, "0C4C32"},
        {0x8c0c4d9cu, compose_original::fn_8c0c4d9c,
         &candidate_body<uni_a029_0c4d9c_regs>, "0C4D9C"},
        {0x8c0c4f9cu, compose_original::fn_8c0c4f9c,
         &candidate_body<uni_a029_0c4f9c_regs>, "0C4F9C"},
        {0x8c0c5238u, compose_original::fn_8c0c5238,
         &candidate_body<uni_a029_0c5238_regs>, "0C5238"},
        {0x8c0c53e0u, compose_original::fn_8c0c53e0,
         &candidate_body<uni_a029_0c53e0_regs>, "0C53E0"},
        {0x8c0c5588u, compose_original::fn_8c0c5588,
         &candidate_body<uni_a029_0c5588_regs>, "0C5588"},
        {0x8c0c56f4u, compose_original::fn_8c0c56f4,
         &candidate_body<uni_a029_0c56f4_regs>, "0C56F4"},
        {0x8c0c5854u, compose_original::fn_8c0c5854,
         &candidate_body<uni_a029_0c5854_regs>, "0C5854"},
        {0x8c0c59e0u, compose_original::fn_8c0c59e0,
         &candidate_body<uni_a029_0c59e0_regs>, "0C59E0"},
        {0x8c0c5b42u, compose_original::fn_8c0c5b42,
         &candidate_body<uni_a029_0c5b42_regs>, "0C5B42"},
        {0x8c0c5c38u, compose_original::fn_8c0c5c38,
         &candidate_body<uni_a029_0c5c38_regs>, "0C5C38"},
    };

    struct Stats {
        unsigned cases = 0, guards = 0, irq_events = 0, call_events = 0;
        std::array<unsigned, 13> per_handler{};
        std::array<unsigned, 10> callee_reached{};
    } stats;

    auto run_scene = [&](const Entry& entry, const CaseSpec& spec) {
        seed_scene(memory, snapshot, spec, entry.address == 0x8c0c3b34u);
        std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
        const Ctx initial = initial_ctx(entry.address, spec);
        const Outcome expected = run_original(memory, initial, before, entry.original);
        const Outcome actual = run_candidate(memory, initial, before, entry.candidate);
        compare_or_throw(expected, actual, entry.name);
        ++stats.cases;
        std::size_t index = 0;
        for (; index < std::size(table); ++index) if (table[index].address == entry.address) break;
        if (index < std::size(table)) ++stats.per_handler[index];
        stats.irq_events += static_cast<unsigned>(actual.irq.size());
        stats.call_events += static_cast<unsigned>(actual.calls.size());
        constexpr std::array<std::uint32_t, 10> callees{{
            0x8c0bf2b8u, 0x8c0b16d4u, 0x8c0825e4u, 0x8c0bca62u, 0x8c0939b0u,
            0x8c08d170u, 0x8c0bf808u, 0x8c0b1788u, 0x8c0a2060u, 0x8c0c62d6u}};
        for (const auto call : actual.calls)
            for (unsigned i = 0; i < callees.size(); ++i)
                if (call == callees[i]) ++stats.callee_reached[i];
        if (spec.irq) stats.guards += negative_controls(actual);
    };

    // 0C3B34: creative success at both selector classes, a controlled second
    // allocation failure that releases the first node, and a null parent.
    for (bool sz : {false, true})
        for (bool irq : {false, true}) {
            run_scene(table[0], CaseSpec{4, false, 1u, 2u, 3u, 0u, 0x7fffu, 0x8000u,
                                         0x1234u, 0x5678u, sz, irq, 0u});
            run_scene(table[0], CaseSpec{4, false, 1u, 2u, 3u, 0u, 0x0000u, 0xffffu,
                                         0x5678u, 0x1234u, sz, irq, 74u});
            run_scene(table[0], CaseSpec{1, false, 1u, 2u, 3u, 0u, 0x8000u, 0x7fffu,
                                         0x1111u, 0x2222u, sz, irq, 0u});
            run_scene(table[0], CaseSpec{4, true, 1u, 2u, 3u, 0u, 0x7fffu, 0x8000u,
                                         0x3333u, 0x4444u, sz, irq, 0u});
        }

    // The twelve EC94 handlers: allocation-success and allocation-failure
    // paths, both FPSCR.SZ values and one due-IRQ variant. 4D9C also gets a
    // controlled failure after one created node to exercise 0B1788.
    for (std::size_t i = 1; i < std::size(table); ++i) {
        for (bool sz : {false, true}) {
            run_scene(table[i], CaseSpec{8, false, 1u, 2u, 3u, 0u, 0x7fffu, 0x8000u,
                                         0x1234u, 0x5678u, sz, false, 0u});
            run_scene(table[i], CaseSpec{0, false, 1u, 2u, 3u, 0u, 0x0000u, 0xffffu,
                                         0x5678u, 0x1234u, sz, false, 0u});
        }
        run_scene(table[i], CaseSpec{8, false, 1u, 2u, 3u, 2u, 0x8000u, 0x7fffu,
                                     0x1111u, 0x2222u, false, true, 0u});
    }
    run_scene(table[3], CaseSpec{1, false, 1u, 2u, 3u, 0u, 0x7fffu, 0x8000u,
                                 0x1234u, 0x5678u, false, true, 0u});

    check(stats.cases != 0u, "no cases");
    check(stats.guards >= 9u, "negative controls were not exercised");
    std::printf("RESULT UNI_A029_CALLEES_COMPOSE ctx=1 ram=1 accesses=1 cycles=1 "
                "calls=1 polls=1 irq=1 cases=%u guards=%u call_events=%u irq_events=%u\n",
                stats.cases, stats.guards, stats.call_events, stats.irq_events);
    for (std::size_t i = 0; i < std::size(table); ++i)
        std::printf("CASE %s cases=%u\n", table[i].name, stats.per_handler[i]);
    std::printf("COMPOSED composed_callees=10 excluded_original=2(092C28,086F54) "
                "call_reached=%u/%u/%u/%u/%u/%u/%u/%u/%u/%u\n",
                stats.callee_reached[0], stats.callee_reached[1], stats.callee_reached[2],
                stats.callee_reached[3], stats.callee_reached[4], stats.callee_reached[5],
                stats.callee_reached[6], stats.callee_reached[7], stats.callee_reached[8],
                stats.callee_reached[9]);
    std::printf("PASS UNI_A029_CALLEES_COMPOSE cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores entry_only=1 composed_callees=10 "
                "excluded_original=2\n", stats.cases, stats.guards);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_CALLEES_COMPOSE: %s\n", e.what());
    return 1;
}
