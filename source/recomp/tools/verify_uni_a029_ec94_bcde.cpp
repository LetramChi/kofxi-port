// Full-frame differential for the remaining EC94 handlers: the alternating
// spawn pair 0x8C0C5238/0x8C0C53E0, the double spawn 0x8C0C4F9C, the
// registered spawn 0x8C0C59E0 and the camera fan 0x8C0C4D9C. Both the emitted
// bodies and the register transcriptions run from the same 16 MiB RAM image
// with no exclusions. The comparison covers the full Ctx (integer/FPU
// registers, FPSCR, cycles, next_event), every ordered RAM read/store, the
// emitted cycle charges, the journal undo, the exact callee call sequence and
// the exact sequence of interrupt polls, including the two loop back-edges of
// 4D9C. Callees are never stubs: the original emitted instructions of each
// target run through devinterp on the live register file on both sides.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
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

struct Access {
    bool write; unsigned width; std::uint32_t address, value;
    bool operator==(const Access&) const = default;
};

// Interrupt-delivery recorder. deliver_irq hands every check to these hooks
// instead of clearing next_event, so the full (site, cycles) sequence of the
// emitted body and of the transcription can be compared. Bare-harness behaviour
// is reproduced for every other hook: TRAPA/RTE or an untranslated target throw.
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

static std::vector<unsigned char> load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

// Every RAM read and store, in guest order. The fast RAM window stays disabled
// so the emitted `read*_fast` calls reach the observing slow path, exactly like
// the transcription's UniExtraMemory.read_fast callback.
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

// Every unresolved callee runs its original emitted instructions on the same
// live Ctx. No C body or synthetic stub stands in for them. The wrapper records
// the call so both sides expose the same ordered call sequence.
static std::vector<std::uint32_t> g_calls;
static void original_callee(Ctx& c, dream::Memory& memory, std::uint32_t target) {
    const auto return_pc = c.pr;
    c.pc = target;
    dream::devinterp::Options options;
    options.call_translated = true;
    options.max_instructions = 2000000;
    options.catch_nonlocal = true;
    check(dream::devinterp::run(c, memory, return_pc, options) ==
              dream::devinterp::Stop::Returned, "original callee did not return");
}
#define CALLEE(a) static void fn_##a(Ctx& c, dream::Memory& m) { \
    g_calls.push_back(0x##a##u); original_callee(c, m, 0x##a##u); }
CALLEE(8c0b16d4) CALLEE(8c0bca62) CALLEE(8c0939b0) CALLEE(8c0825e4)
CALLEE(8c08d170) CALLEE(8c0c62d6) CALLEE(8c0bf808) CALLEE(8c0b1788)
#undef CALLEE

#include "uni_a029_ec94_bcde_original.inc"

struct Outcome {
    Ctx ctx{};
    std::vector<unsigned char> ram;
    std::vector<Access> accesses;
    std::vector<std::uint32_t> calls;
    std::vector<std::uint32_t> polls;
    IrqTrace irq;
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
    body(out.ctx, memory);
    g_poll_recorder.out = nullptr;
    out.calls = g_calls;
    check(!memory.journal_saw_device, "emitted reference touched non-RAM; not PASS");
    check(memory.faults().total() == 0u, "emitted reference faulted; not PASS");
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM");
    return out;
}

// Local bridge: identical publish/pull and memory callbacks to ExtraFpuBridge.
struct Bridge {
    Ctx& live;
    dream::Memory& memory;
    UniExtraFpuRegs regs{};
    std::vector<std::uint32_t>& polls;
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

// The candidate side's callbacks run the same original callee through
// call_guest_direct on the bridge's live register file, so the nested frame and
// stack are identical to the emitted call site. The poll callback mirrors the
// emitted check and records its site, which makes the back-edge polls of 4D9C
// comparable instead of invisible.
static void poll(void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
    auto& b = *static_cast<Bridge*>(opaque);
    b.polls.push_back(pc);
    b.publish();
    if (b.live.cycles >= b.live.next_event) { b.live.pc = pc; dream::sh4::deliver_irq(b.live, b.memory); }
    b.pull();
}
static dream::sh4::GuestFn callee(std::uint32_t address) {
    switch (address) {
#define TARGET(a) case 0x##a##u: return &fn_##a;
        TARGET(8c0b16d4) TARGET(8c0bca62) TARGET(8c0939b0) TARGET(8c0825e4)
        TARGET(8c08d170) TARGET(8c0c62d6) TARGET(8c0bf808) TARGET(8c0b1788)
#undef TARGET
        default: throw std::runtime_error("unlisted callee");
    }
}
static void invoke(void* opaque, std::uint32_t target, UniExtraFpuRegs* regs) {
    auto& b = *static_cast<Bridge*>(opaque);
    b.publish();
    b.live.pc = regs->integer.pc;
    dream::sh4::call_guest_direct(b.live, b.memory, target, callee(target));
    b.pull();
    regs->integer.pc = b.live.pr;
}
using Body = std::uint32_t (*)(UniExtraFpuRegs*, const UniExtraFpuCalls*, const UniExtraMemory*);

static Outcome run_candidate(dream::mem::DcMemory& memory, const Ctx& initial,
                             const std::vector<unsigned char>& before, Body body) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    Bridge bridge{out.ctx, memory, {}, out.polls};
    bridge.pull();
    UniExtraFpuCalls calls{};
    calls.context = &bridge;
    calls.poll = poll;
    calls.invoke = invoke;
    const UniExtraMemory callbacks{&bridge, Bridge::read, Bridge::write, Bridge::write_plain,
        Bridge::read_plain, Bridge::read_fast};
    g_calls.clear();
    g_poll_recorder.out = &out.irq;
    body(&bridge.regs, &calls, &callbacks);
    g_poll_recorder.out = nullptr;
    bridge.publish();
    out.calls = g_calls;
    check(!memory.journal_saw_device, "C body touched non-RAM; not PASS");
    check(memory.faults().total() == 0u, "C body faulted; not PASS");
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM after C body");
    return out;
}

static bool equal_case(const Outcome& original, const Outcome& actual,
                       const std::vector<std::uint32_t>& expected_calls,
                       const std::vector<std::uint32_t>& expected_polls) {
    return !std::memcmp(&original.ctx, &actual.ctx, sizeof(Ctx)) &&
        original.ctx.cycles == actual.ctx.cycles &&
        original.ctx.fpscr == actual.ctx.fpscr &&
        original.ram == actual.ram &&
        original.accesses == actual.accesses &&
        original.calls == expected_calls && actual.calls == expected_calls &&
        actual.polls == expected_polls &&
        original.irq == actual.irq;
}

static void report_mismatch(const Outcome& original, const Outcome& actual) {
    for (unsigned i = 0; i < 16; ++i) if (actual.ctx.r[i] != original.ctx.r[i])
        std::fprintf(stderr, "ctx r%u expected=%08x actual=%08x\n",
                     i, original.ctx.r[i], actual.ctx.r[i]);
    for (unsigned i = 0; i < 16; ++i) {
        if (actual.ctx.fr[i] != original.ctx.fr[i])
            std::fprintf(stderr, "ctx fr%u expected=%08x actual=%08x\n", i,
                         dream::sh4::f2u(original.ctx.fr[i]), dream::sh4::f2u(actual.ctx.fr[i]));
        if (actual.ctx.xf[i] != original.ctx.xf[i])
            std::fprintf(stderr, "ctx xf%u expected=%08x actual=%08x\n", i,
                         dream::sh4::f2u(original.ctx.xf[i]), dream::sh4::f2u(actual.ctx.xf[i]));
    }
    std::fprintf(stderr, "cycles expected=%llu actual=%llu pc expected=%08x actual=%08x "
                 "pr expected=%08x actual=%08x sr expected=%08x actual=%08x "
                 "fpscr expected=%08x actual=%08x fpul expected=%08x actual=%08x\n",
                 static_cast<unsigned long long>(original.ctx.cycles),
                 static_cast<unsigned long long>(actual.ctx.cycles),
                 original.ctx.pc, actual.ctx.pc, original.ctx.pr, actual.ctx.pr,
                 original.ctx.sr, actual.ctx.sr, original.ctx.fpscr, actual.ctx.fpscr,
                 original.ctx.fpul, actual.ctx.fpul);
    std::fprintf(stderr, "t expected=%u actual=%u mach expected=%08x actual=%08x "
                 "macl expected=%08x actual=%08x next expected=%llu actual=%llu\n",
                 original.ctx.t, actual.ctx.t, original.ctx.mach, actual.ctx.mach,
                 original.ctx.macl, actual.ctx.macl,
                 static_cast<unsigned long long>(original.ctx.next_event),
                 static_cast<unsigned long long>(actual.ctx.next_event));
    for (unsigned i = 0; i < 8; ++i) if (actual.ctx.r_bank[i] != original.ctx.r_bank[i])
        std::fprintf(stderr, "ctx r_bank%u expected=%08x actual=%08x\n",
                     i, original.ctx.r_bank[i], actual.ctx.r_bank[i]);
    {
        const auto* a = reinterpret_cast<const unsigned char*>(&original.ctx);
        const auto* b = reinterpret_cast<const unsigned char*>(&actual.ctx);
        for (std::size_t i = 0; i < sizeof(Ctx); ++i) if (a[i] != b[i]) {
            std::fprintf(stderr, "ctx byte %zu expected=%02x actual=%02x\n", i, a[i], b[i]);
            break;
        }
    }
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
    std::fprintf(stderr, "calls original=%zu actual=%zu", original.calls.size(), actual.calls.size());
    for (auto v : original.calls) std::fprintf(stderr, " o:%08x", v);
    for (auto v : actual.calls) std::fprintf(stderr, " a:%08x", v);
    std::fprintf(stderr, "\npolls actual=%zu", actual.polls.size());
    for (auto v : actual.polls) std::fprintf(stderr, " %08x", v);
    std::fprintf(stderr, "\nirq original=%zu actual=%zu", original.irq.size(), actual.irq.size());
    for (std::size_t i = 0; i < std::min(original.irq.size(), actual.irq.size()); ++i)
        if (original.irq[i] != actual.irq[i]) {
            std::fprintf(stderr, " first=%zu o:%08x/%llu a:%08x/%llu", i,
                         original.irq[i].first,
                         static_cast<unsigned long long>(original.irq[i].second),
                         actual.irq[i].first,
                         static_cast<unsigned long long>(actual.irq[i].second));
            break;
        }
    std::fprintf(stderr, "\n");
    if (original.ram != actual.ram) {
        for (std::size_t i = 0; i < original.ram.size(); ++i)
            if (original.ram[i] != actual.ram[i]) {
                std::fprintf(stderr, "ram first difference at %06zx expected=%02x actual=%02x\n",
                             i, original.ram[i], actual.ram[i]);
                break;
            }
    }
}

// Returns true when the case passed; adds the negative controls to `guards`.
// The guards assert that the comparison distinguishes a corrupted cycle count,
// register, T bit, FPSCR, ordered access, call sequence, poll site, IRQ trace
// and RAM byte.
static bool compare_case(const Outcome& original, const Outcome& actual,
                         const std::vector<std::uint32_t>& expected_calls,
                         const std::vector<std::uint32_t>& expected_polls, unsigned& guards) {
    if (equal_case(original, actual, expected_calls, expected_polls)) {
        auto variant = [&] {
            return Outcome{original.ctx, original.ram, original.accesses,
                           original.calls, expected_polls, original.irq};
        };
        auto reject = [&](const Outcome& mutant) {
            if (!equal_case(original, mutant, expected_calls, expected_polls)) ++guards;
        };
        auto bad = variant(); bad.ctx.cycles ^= 1u; reject(bad);
        bad = variant(); bad.ctx.r[3] ^= 1u; reject(bad);
        bad = variant(); bad.ctx.t ^= 1u; reject(bad);
        bad = variant(); bad.ctx.fpscr ^= (1u << 20); reject(bad);
        bad = variant();
        for (const auto& access : original.accesses) if (access.write) {
            bad.ram[access.address & 0x00ffffffu] ^= 1u;
            break;
        }
        reject(bad);
        bad = variant();
        if (!bad.accesses.empty())
            bad.accesses.front().width = bad.accesses.front().width == 4u ? 2u : 4u;
        reject(bad);
        bad = variant();
        if (!bad.calls.empty()) bad.calls.front() ^= 4u;
        reject(bad);
        bad = variant();
        if (!bad.polls.empty()) bad.polls.front() ^= 4u;
        reject(bad);
        bad = variant();
        if (!bad.irq.empty()) bad.irq.front().second ^= 1u;
        reject(bad);
        return true;
    }
    report_mismatch(original, actual);
    std::fprintf(stderr, "expected_calls=%zu", expected_calls.size());
    for (auto v : expected_calls) std::fprintf(stderr, " e:%08x", v);
    std::fprintf(stderr, "\nexpected_polls=%zu", expected_polls.size());
    for (auto v : expected_polls) std::fprintf(stderr, " e:%08x", v);
    std::fprintf(stderr, "\n");
    return false;
}

struct CaseSpec {
    int alloc_count;       // -1: natural pool of the snapshot, 0..4: allocations allowed
    unsigned index;        // descriptor &12 >> 2, 0..3
    unsigned spin;         // low two descriptor bits copied into +220
    unsigned actor_flags;  // u8[parent+140] consumed by the +1516/+84 branches
    std::uint16_t camera_x;
    std::uint16_t camera_y;
    unsigned sz;           // FPSCR.SZ for the fmov stores
    unsigned align;        // cursor & 3
    std::uint16_t x;       // first cursor word after the alignment rule
    std::uint16_t y;       // second cursor word after the alignment rule
    unsigned irq_after;    // 0: never; else next_event = entry cycles + this
};

static const std::uint32_t kObject = 0x8c1a8000u;
static const std::uint32_t kDescriptor = 0x8c1a9000u;
static const std::uint32_t kCursor = 0x8c1ab000u;
static const std::uint32_t kTable = 0x8c35be08u;
static const std::uint32_t kCamera = 0x8c27caa8u;
static const std::uint32_t kPoolCount = 0x8c193444u;
static const std::uint32_t kPoolArray = 0x8c193044u;
static const std::uint32_t kSyntheticNode = 0x8c1b0000u;

int main(int argc, char** argv) try {
    std::set_terminate([] { std::fprintf(stderr, "TERMINATE\n"); std::abort(); });
    check(argc == 3, "usage: verifier <ROM 8MiB> <16MiB snapshot>");
    // Every IRQ check is delivered to the recorder instead of clearing
    // next_event, so the emitted and transcribed delivery sequences are
    // comparable point by point rather than merely ending in the same state.
    dream::sh4::set_hooks(&g_poll_recorder);
    auto image = load(argv[1]);
    auto snapshot = load(argv[2]);
    check(image.size() == 0x800000u, "wrong ROM size");
    check(snapshot.size() == 0x1000000u, "wrong snapshot size");
    const std::array<std::uint32_t, 5> entries{{
        0x8c0c5238u, 0x8c0c53e0u, 0x8c0c4f9cu, 0x8c0c59e0u, 0x8c0c4d9cu}};
    for (const auto entry : entries) {
        const std::size_t offset = entry & 0x00ffffffu;
        check(!std::memcmp(snapshot.data() + offset, image.data() + offset - 0xff00u, 32),
              "handler entry differs from ROM");
    }

    dream::mem::DcMemory memory;
    memory.faults().clear();
    unsigned guards = 0, cases = 0, alloc_ok_cases = 0, alloc_fail_cases = 0;
    unsigned normal_path_cases = 0, fmov_store_cases = 0, pair_store_cases = 0;
    unsigned irq_cases = 0, release_cases = 0, negative_rejections = 0, irq_events = 0;
    std::array<unsigned, 5> handler_cases{};
    std::array<unsigned, 5> handler_alloc_ok{};

    auto handler_slot = [](std::uint32_t target) -> unsigned {
        switch (target) {
            case 0x8c0c5238u: return 0u;
            case 0x8c0c53e0u: return 1u;
            case 0x8c0c4f9cu: return 2u;
            case 0x8c0c59e0u: return 3u;
            default: return 4u;
        }
    };

    auto reset_memory = [&] {
        std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        memory.faults().clear();
        memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = false;
    };

    auto seed_pool = [&](int allocations) {
        // The pool is a downward stack: allocation k returns array[counter0+k-1]
        // and fails when the word is zero or the counter reaches 256. Seeding
        // counter0 = 255-N and array[255-N..254] with live nodes makes exactly N
        // allocations succeed. The nodes are ordinary RAM frames.
        memory.write16(kPoolCount, static_cast<std::uint16_t>(255 - allocations));
        for (int i = 0; i < allocations; ++i)
            memory.write32(kPoolArray + 4u * static_cast<unsigned>(255 - allocations + i),
                           kSyntheticNode + 0x4000u * static_cast<unsigned>(i));
        memory.write32(kPoolArray + 4u * 255u, 0u);
    };

    auto run_case = [&](std::uint32_t target, void (*original)(Ctx&, dream::Memory&),
                        Body candidate, const CaseSpec& spec,
                        const std::vector<std::uint32_t>& expected_calls,
                        const std::vector<std::uint32_t>& expected_polls) {
        reset_memory();
        memory.write32(kObject + 16u, kDescriptor);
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
        // Camera words consumed by 4F9C/4D9C/59E0, with guard words around them.
        memory.write16(kCamera - 4u, 0x1111u);
        memory.write16(kCamera - 2u, 0x2222u);
        memory.write16(kCamera + 0u, spec.camera_x);
        memory.write16(kCamera + 2u, spec.camera_y);
        memory.write16(kCamera + 4u, 0x3333u);
        const std::uint32_t base = kCursor + spec.align;
        // Emitted cursor rule (5238/53E0): the first word ends at the
        // alignment-corrected cursor and the second at the following word.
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
        // Slot table consumed by 59E0: every slot starts empty.
        for (unsigned slot = 0; slot < 4; ++slot) {
            memory.write32(kTable + slot * 36u, 0u);
            memory.write8(0x8c35bde4u + slot, 0xa5u);
            memory.write8(0x8c35bdecu + slot * 36u, 0x5au);
            memory.write32(0x8c35bdf0u + slot * 36u, 0xdeadc0deu);
        }
        if (spec.alloc_count >= 0) seed_pool(spec.alloc_count);
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        auto ram_word = [&](std::uint32_t address) {
            std::uint32_t value;
            std::memcpy(&value, memory.ram() + (address & 0x00ffffffu), 4);
            return value;
        };
        check(ram_word(kDescriptor + 220u) == ((spec.index << 2) | (spec.spin & 3u)),
              "descriptor seed lost");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
        Ctx initial{};
        initial.pc = target; initial.pr = 0x8c00f000u;
        initial.cycles = (1ull << 33) + 71u;
        initial.next_event = initial.cycles + spec.irq_after;
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = 0x5au;
        initial.r[5] = kObject;
        initial.r[6] = base;
        initial.r[7] = 0xa7a70000u | spec.x;
        initial.r[15] = 0x8c00e000u;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        for (unsigned i = 0; i < 16; ++i) {
            const std::uint32_t fr = 0x3f000001u + i * 0x1234u, xf = 0xbf000001u + i * 0x4321u;
            std::memcpy(&initial.fr[i], &fr, 4); std::memcpy(&initial.xf[i], &xf, 4);
        }
        std::uint32_t fr0 = 0x3f800000u, fr1 = 0x40000000u, fr3 = 0x40400000u, fr4 = 0x40800000u;
        std::memcpy(&initial.fr[0], &fr0, 4);
        std::memcpy(&initial.fr[1], &fr1, 4);
        std::memcpy(&initial.fr[3], &fr3, 4);
        std::memcpy(&initial.fr[4], &fr4, 4);
        initial.fpul = 0xa5a55a5a; initial.fpscr = spec.sz ? (1u << 20) : 0u;
        for (unsigned i = 0; i < 8; ++i) initial.r_bank[i] = 0xbabe0000u + i;
        const auto expected = run_original(memory, initial, before, original);
        const auto actual = run_candidate(memory, initial, before, candidate);
        if (!compare_case(expected, actual, expected_calls, expected_polls, guards)) {
            std::fprintf(stderr, "case alloc=%d index=%u spin=%u flags=%u cam=%04x/%04x "
                         "sz=%u align=%u x=%04x y=%04x irq=%u\n",
                         spec.alloc_count, spec.index, spec.spin, spec.actor_flags,
                         spec.camera_x, spec.camera_y, spec.sz, spec.align,
                         spec.x, spec.y, spec.irq_after);
            throw std::runtime_error("EC94 BCDE case mismatch at " +
                                     std::to_string(static_cast<unsigned long long>(target)));
        }
        ++cases; ++handler_cases[handler_slot(target)];
        irq_events += static_cast<unsigned>(actual.irq.size());
        if (expected.ctx.r[0] != 0u) { ++alloc_ok_cases; ++handler_alloc_ok[handler_slot(target)]; }
        else ++alloc_fail_cases;
        bool tagged = false;
        std::uint32_t effect = 0;
        for (const auto& access : expected.accesses)
            if (access.write && access.width == 4u &&
                (access.value == 0x8c12cc74u || access.value == 0x8c12cc76u ||
                 access.value == 0x8c12cc72u || access.value == 0x8c12cc6eu ||
                 access.value == 0x8c12cc85u)) {
                tagged = true; effect = access.address - 1512u; break;
            }
        if (tagged) ++normal_path_cases;
        bool fmov_single = false, fmov_pair = false;
        if (tagged) {
            for (const auto& access : expected.accesses) {
                if (!access.write || access.width != 4u) continue;
                if (access.address == effect + 4u) fmov_single = true;
                if (access.address == effect + 8u) fmov_pair = true;
            }
        }
        if (fmov_single) ++fmov_store_cases;
        if (fmov_pair) ++pair_store_cases;
        if (spec.irq_after != 0u) ++irq_cases;
        if (target == 0x8c0c4d9c && expected.ctx.r[0] == 0u &&
            expected.calls.size() > 1u) ++release_cases;
    };

    const std::array<std::uint16_t, 4> words{0x0000u, 0x7fffu, 0x8000u, 0xffffu};

    // 5238/53E0: allocation ok/fail, both cursor alignments, both FPSCR.SZ
    // values, all four descriptor classes and the extreme cursor words.
    auto run_pair = [&](std::uint32_t target, void (*original)(Ctx&, dream::Memory&),
                        Body candidate, const CaseSpec& spec) {
        std::vector<std::uint32_t> calls{0x8c0b16d4u};
        if (spec.alloc_count != 0)
            calls.insert(calls.end(), {0x8c0bca62u, 0x8c0939b0u, 0x8c0825e4u,
                                       0x8c08d170u, 0x8c0c62d6u});
        run_case(target, original, candidate, spec, calls, {target});
    };
    for (int alloc : {1, 0})
        for (unsigned align : {0u, 2u})
            for (unsigned sz : {0u, 1u})
                for (unsigned index = 0; index < 4; ++index)
                    for (unsigned camera : {0u, 1u}) {
                        CaseSpec spec{alloc, index, index ^ 1u, 3u,
                                      words[camera], words[3u - camera], sz, align,
                                      words[(index + align) & 3u], words[(index + sz) & 3u], 0u};
                        run_pair(0x8c0c5238u, ec94_bcde_original::fn_8c0c5238,
                                 uni_a029_0c5238_regs, spec);
                        run_pair(0x8c0c53e0u, ec94_bcde_original::fn_8c0c53e0,
                                 uni_a029_0c53e0_regs, spec);
                    }

    // 4F9C: the natural pool for the two-allocation path, plus a controlled
    // pool for a null first and a null second allocation (which releases the
    // first through 0B1788).
    auto run_4f9c = [&](const CaseSpec& spec) {
        std::vector<std::uint32_t> calls;
        const bool first = spec.alloc_count != 0;
        const bool second = spec.alloc_count == -1 || spec.alloc_count >= 2;
        calls.push_back(0x8c0b16d4u);
        if (first) {
            calls.insert(calls.end(), {0x8c0bca62u, 0x8c0939b0u, 0x8c0825e4u, 0x8c08d170u});
            calls.push_back(0x8c0b16d4u);
            if (second)
                calls.insert(calls.end(), {0x8c0bca62u, 0x8c0939b0u, 0x8c0825e4u, 0x8c08d170u});
            else calls.push_back(0x8c0b1788u);
        }
        run_case(0x8c0c4f9cu, ec94_bcde_original::fn_8c0c4f9c,
                 uni_a029_0c4f9c_regs, spec, calls, {0x8c0c4f9cu});
    };
    for (int alloc : {-1, 0, 1})
        for (unsigned sz : {0u, 1u})
            for (unsigned index = 0; index < 4; ++index)
                run_4f9c({alloc, index, index, 0u, words[index], words[3u - index], sz,
                          0u, words[index], words[index], 0u});
    for (unsigned flags : {0u, 2u})
        for (unsigned sz : {0u, 1u})
            run_4f9c({-1, 1u, 2u, flags, 0x8000u, 0xffffu, sz, 2u,
                      words[0], words[3], 0u});

    // 59E0: one allocation, both actor-flag branches of +1516, both FPSCR.SZ
    // values and every descriptor slot class.
    auto run_59e0 = [&](const CaseSpec& spec) {
        std::vector<std::uint32_t> calls{0x8c0b16d4u};
        if (spec.alloc_count != 0)
            calls.insert(calls.end(), {0x8c0825e4u, 0x8c08d170u});
        run_case(0x8c0c59e0u, ec94_bcde_original::fn_8c0c59e0,
                 uni_a029_0c59e0_regs, spec, calls, {0x8c0c59e0u});
    };
    for (int alloc : {1, 0})
        for (unsigned flags : {0u, 1u, 2u, 3u})
            for (unsigned sz : {0u, 1u})
                for (unsigned index = 0; index < 4; ++index)
                    run_59e0({alloc, index, index ^ 1u, flags, words[index],
                              words[3u - index], sz, 0u, words[0], words[3], 0u});

    // 4D9C: the natural pool for the four-iteration fan, plus the controlled
    // pool for a failure at iterations 0..3, which exercises the release chain
    // of 0B1788 for every count. The poll list asserts the entry poll and both
    // loop back-edges.
    auto run_4d9c = [&](const CaseSpec& spec) {
        const unsigned successful = spec.alloc_count < 0 ? 4u
                                                        : static_cast<unsigned>(spec.alloc_count);
        const bool failed = spec.alloc_count >= 0 && spec.alloc_count < 4;
        std::vector<std::uint32_t> calls;
        for (unsigned i = 0; i < successful; ++i)
            calls.insert(calls.end(), {0x8c0b16d4u, 0x8c0bca62u, 0x8c0939b0u,
                                       0x8c0825e4u, 0x8c08d170u, 0x8c0bf808u});
        if (failed) {
            calls.push_back(0x8c0b16d4u);
            for (unsigned i = 0; i < successful; ++i) calls.push_back(0x8c0b1788u);
        }
        // Entry poll, one 0x8C0C4DDC poll per loop iteration (the prologue
        // branches to the counter check, so the first iteration polls too) and
        // one 0x8C0C4F0A poll per released node.
        std::vector<std::uint32_t> polls{0x8c0c4d9cu};
        const unsigned iterations = failed ? successful + 1u : successful;
        for (unsigned i = 0; i < iterations; ++i) polls.push_back(0x8c0c4ddcu);
        if (failed)
            for (unsigned i = 0; i < successful; ++i) polls.push_back(0x8c0c4f0au);
        run_case(0x8c0c4d9cu, ec94_bcde_original::fn_8c0c4d9c,
                 uni_a029_0c4d9c_regs, spec, calls, polls);
    };
    for (unsigned sz : {0u, 1u})
        for (unsigned flags : {0u, 2u})
            for (unsigned index = 0; index < 4; ++index)
                run_4d9c({-1, index, index ^ 1u, flags, words[index], words[3u - index],
                          sz, 0u, words[0], words[3], 0u});
    for (int alloc = 0; alloc < 4; ++alloc)
        for (unsigned flags : {0u, 2u})
            run_4d9c({alloc, static_cast<unsigned>(alloc) & 3u, 0u, flags, words[alloc & 3u],
                      words[(alloc + 1) & 3u], alloc & 1u, 0u, words[1], words[2], 0u});

    // 4D9C interrupt polls: the entry poll and both back-edges must fire in the
    // emitted order when the cycle budget crosses mid-handler. In the bare
    // harness deliver_irq only clears next_event, so the observable contract is
    // the poll sequence and the identical post-poll state.
    for (unsigned after : {60u, 400u, 1200u, 3000u, 6000u, 9000u}) {
        CaseSpec spec{-1, 1u, 2u, 0u, 0x0000u, 0x7fffu, 0u, 0u, words[0], words[3], after};
        std::vector<std::uint32_t> calls;
        for (unsigned i = 0; i < 4; ++i)
            calls.insert(calls.end(), {0x8c0b16d4u, 0x8c0bca62u, 0x8c0939b0u,
                                       0x8c0825e4u, 0x8c08d170u, 0x8c0bf808u});
        run_case(0x8c0c4d9cu, ec94_bcde_original::fn_8c0c4d9c,
                 uni_a029_0c4d9c_regs, spec, calls,
                 {0x8c0c4d9cu, 0x8c0c4ddcu, 0x8c0c4ddcu, 0x8c0c4ddcu, 0x8c0c4ddcu});
    }

    // Explicit rejection checks on synthetic outcomes: every comparison
    // dimension must distinguish a one-bit change.
    {
        Outcome base{};
        base.ctx.cycles = 77u; base.ctx.r[0] = 0x1234u; base.ctx.fpscr = 0u;
        base.ram.assign(64u, 0x11u);
        base.accesses.push_back({true, 4u, 0x0c001000u, 0xa5a5a5a5u});
        base.calls = {0x8c0b1788u};
        base.polls = {0x8c0c4d9cu};
        base.irq = {{0x8c0c4ddcu, 1234u}};
        auto reject = [&](const Outcome& mutant,
                          const std::vector<std::uint32_t>& calls,
                          const std::vector<std::uint32_t>& polls) {
            if (!equal_case(base, mutant, calls, polls)) ++negative_rejections;
        };
        auto mutant = base; mutant.ctx.cycles ^= 1u; reject(mutant, base.calls, base.polls);
        mutant = base; mutant.ctx.r[0] ^= 1u; reject(mutant, base.calls, base.polls);
        mutant = base; mutant.ctx.fpscr ^= (1u << 20); reject(mutant, base.calls, base.polls);
        mutant = base; mutant.ram[0] ^= 1u; reject(mutant, base.calls, base.polls);
        mutant = base; mutant.accesses[0].width = 2u; reject(mutant, base.calls, base.polls);
        mutant = base; reject(mutant, {0x8c0b16d4u}, base.polls);
        mutant = base; reject(mutant, base.calls, {0x8c0c4ddcu});
        mutant = base; mutant.irq[0].second ^= 1u; reject(mutant, base.calls, base.polls);
        check(negative_rejections == 8u, "synthetic comparison controls did not reject");
    }

    check(guards >= 20u, "negative controls were not exercised");
    std::printf("CASES UNI_A029_EC94_BCDE alloc_ok=%u alloc_fail=%u normal_path=%u "
                "fmov_store=%u pair_store_sz1=%u irq_poll_cases=%u irq_events=%u release=%u\n",
                alloc_ok_cases, alloc_fail_cases, normal_path_cases, fmov_store_cases,
                pair_store_cases, irq_cases, irq_events, release_cases);
    const char* const names[5] = {"UNI_A029_0C5238_REGS", "UNI_A029_0C53E0_REGS",
        "UNI_A029_0C4F9C_REGS", "UNI_A029_0C59E0_REGS", "UNI_A029_0C4D9C_REGS"};
    const unsigned frames[5] = {32u, 32u, 32u, 28u, 48u};
    const unsigned callees[5] = {6u, 6u, 6u, 3u, 7u};
    for (unsigned i = 0; i < 5; ++i) {
        std::printf("RESULT %s ctx=1 ram=1 accesses=1 cycles_equal=1 fpscr=1 calls=1 polls=1\n",
                    names[i]);
        std::printf("PASS %s cases=%u alloc_ok=%u guards=%u full_ram_bytes=16777216 "
                    "ordered_accesses=ram_reads+stores private_frame=%u entry_only=1 calls=%u\n",
                    names[i], handler_cases[i], handler_alloc_ok[i], guards, frames[i], callees[i]);
    }
    std::printf("PASS UNI_A029_EC94_BCDE cases=%u guards=%u negative_rejections=%u "
                "constants=10+4/cc74,10+6/cc76,10+8/cc72,10+6/cc6e,170/cc85 "
                "back_edges=2 polls_compared=1\n",
                cases, guards, negative_rejections);
    std::fflush(stdout);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_EC94_BCDE: %s\n", e.what());
    return 1;
}
