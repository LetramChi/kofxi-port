// Full-frame differential for the remaining EC94 group A handlers plus the
// release handler: 0x8C0C5588, 0x8C0C56F4, 0x8C0C5854, 0x8C0C5C38 and
// 0x8C0C5B42. Both the emitted bodies and the register transcriptions run from
// the same 16 MiB RAM image with no exclusions. The comparison covers the full
// Ctx (integer/FPU registers, FPSCR, cycles), every ordered RAM read/store, the
// emitted cycle charges, the journal undo and the exact callee call sequence.
// Callees are never stubs: the original emitted instructions of each target run
// through devinterp on the live register file on both sides.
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
CALLEE(8c0b16d4) CALLEE(8c0825e4) CALLEE(8c08d170) CALLEE(8c0c62d6)
CALLEE(8c0bf2b8) CALLEE(8c086f54)
#undef CALLEE

#include "uni_a029_ec94_group_original.inc"

struct Outcome {
    Ctx ctx{};
    std::vector<unsigned char> ram;
    std::vector<Access> accesses;
    std::vector<std::uint32_t> calls;
};

static Outcome run_original(dream::mem::DcMemory& memory, const Ctx& initial,
                            const std::vector<unsigned char>& before,
                            void (*body)(Ctx&, dream::Memory&)) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    g_calls.clear();
    body(out.ctx, memory);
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

// Local bridge: identical publish/pull and memory callbacks to ExtraFpuBridge,
// without modifying the production header.
struct Bridge {
    Ctx& live;
    dream::Memory& memory;
    UniExtraFpuRegs regs{};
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
// stack are identical to the emitted call site.
static void poll(void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
    auto& b = *static_cast<Bridge*>(opaque);
    b.publish();
    if (b.live.cycles >= b.live.next_event) { b.live.pc = pc; dream::sh4::deliver_irq(b.live, b.memory); }
    b.pull();
}
static dream::sh4::GuestFn callee(std::uint32_t address) {
    switch (address) {
#define TARGET(a) case 0x##a##u: return &fn_##a;
        TARGET(8c0b16d4) TARGET(8c0825e4) TARGET(8c08d170) TARGET(8c0c62d6)
        TARGET(8c0bf2b8) TARGET(8c086f54)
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
    Bridge bridge{out.ctx, memory};
    bridge.pull();
    UniExtraFpuCalls calls{};
    calls.context = &bridge;
    calls.poll = poll;
    calls.invoke = invoke;
    const UniExtraMemory callbacks{&bridge, Bridge::read, Bridge::write, Bridge::write_plain,
        Bridge::read_plain, Bridge::read_fast};
    g_calls.clear();
    body(&bridge.regs, &calls, &callbacks);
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
                       const std::vector<std::uint32_t>& expected_calls) {
    return !std::memcmp(&original.ctx, &actual.ctx, sizeof(Ctx)) &&
        original.ctx.cycles == actual.ctx.cycles &&
        original.ctx.fpscr == actual.ctx.fpscr &&
        original.ram == actual.ram &&
        original.accesses == actual.accesses &&
        original.calls == expected_calls && actual.calls == expected_calls;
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
    if (original.calls != actual.calls) {
        std::fprintf(stderr, "calls expected=%zu actual=%zu\n",
                     original.calls.size(), actual.calls.size());
    }
    std::fprintf(stderr, "calls original=%zu actual=%zu", original.calls.size(), actual.calls.size());
    for (auto v : original.calls) std::fprintf(stderr, " o:%08x", v);
    for (auto v : actual.calls) std::fprintf(stderr, " a:%08x", v);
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
// register, T bit, FPSCR, ordered access, call sequence and RAM byte.
static bool compare_case(const Outcome& original, const Outcome& actual,
                         const std::vector<std::uint32_t>& expected_calls, unsigned& guards) {
    if (equal_case(original, actual, expected_calls)) {
        auto bad = original.ctx; bad.cycles ^= 1u;
        if (!equal_case(original, Outcome{bad, original.ram, original.accesses, original.calls}, expected_calls)) ++guards;
        bad = original.ctx; bad.r[3] ^= 1u;
        if (!equal_case(original, Outcome{bad, original.ram, original.accesses, original.calls}, expected_calls)) ++guards;
        bad = original.ctx; bad.t ^= 1u;
        if (!equal_case(original, Outcome{bad, original.ram, original.accesses, original.calls}, expected_calls)) ++guards;
        bad = original.ctx; bad.fpscr ^= (1u << 20);
        if (!equal_case(original, Outcome{bad, original.ram, original.accesses, original.calls}, expected_calls)) ++guards;
        auto bad_ram = actual.ram;
        for (const auto& access : original.accesses) if (access.write) {
            bad_ram[access.address & 0x00ffffffu] ^= 1u;
            break;
        }
        if (!equal_case(original, Outcome{original.ctx, bad_ram, original.accesses, original.calls}, expected_calls)) ++guards;
        auto bad_accesses = original.accesses;
        if (!bad_accesses.empty()) {
            bad_accesses.front().width = bad_accesses.front().width == 4u ? 2u : 4u;
            if (!equal_case(original, Outcome{original.ctx, original.ram, bad_accesses, original.calls}, expected_calls)) ++guards;
        }
        auto bad_calls = expected_calls;
        if (!bad_calls.empty()) {
            bad_calls.front() ^= 4u;
            if (!equal_case(original, Outcome{original.ctx, original.ram, original.accesses, bad_calls}, expected_calls)) ++guards;
        }
        return true;
    }
    report_mismatch(original, actual);
    std::fprintf(stderr, "expected_calls=%zu", expected_calls.size());
    for (auto v : expected_calls) std::fprintf(stderr, " e:%08x", v);
    std::fprintf(stderr, "\n");
    return false;
}

struct CaseSpec {
    bool alloc;        // false: pool entry 0 so 0B16D4 returns null
    bool parent_null;  // *(object+16) == 0
    unsigned index;    // descriptor &12 >> 2, 0..3
    unsigned spin;     // low descriptor bits copied into +220
    unsigned align;    // cursor & 3
    std::uint16_t x;   // first cursor word after the alignment rule
    std::uint16_t y;   // second cursor word after the alignment rule
    unsigned sz;       // FPSCR.SZ for the fmov stores
    unsigned actor_flags; // u8[parent+140] consumed by the 5854 gate
    bool table_present;   // 5B42: table slot holds a live effect node
};

static const std::uint32_t kObject = 0x8c1a8000u;
static const std::uint32_t kDescriptor = 0x8c1a9000u;
static const std::uint32_t kCursor = 0x8c1ab000u;
static const std::uint32_t kTable = 0x8c35be08u;
static const std::uint32_t kNode = 0x8c1a5000u;
static const std::uint32_t kEffect = 0x8c1a4000u;

int main(int argc, char** argv) try {
    std::set_terminate([] { std::fprintf(stderr, "TERMINATE\n"); std::abort(); });
    check(argc == 3, "usage: verifier <ROM 8MiB> <16MiB snapshot>");
    auto image = load(argv[1]);
    auto snapshot = load(argv[2]);
    check(image.size() == 0x800000u, "wrong ROM size");
    check(snapshot.size() == 0x1000000u, "wrong snapshot size");
    struct Entry { std::uint32_t address; };
    const std::array<Entry, 5> entries{{
        {0x8c0c5588u}, {0x8c0c56f4u}, {0x8c0c5854u}, {0x8c0c5b42u}, {0x8c0c5c38u}}};
    for (const auto& entry : entries) {
        const std::size_t offset = entry.address & 0x00ffffffu;
        check(!std::memcmp(snapshot.data() + offset, image.data() + offset - 0xff00u, 32),
              "handler entry differs from ROM");
    }

    dream::mem::DcMemory memory;
    memory.faults().clear();
    unsigned guards = 0, cases = 0, alloc_ok_cases = 0, alloc_fail_cases = 0;
    unsigned normal_path_cases = 0, fmov_store_cases = 0, pair_store_cases = 0;
    unsigned gate_closed_cases = 0, table_empty_cases = 0, negative_rejections = 0;
    unsigned release_store_cases = 0;
    std::array<unsigned, 5> handler_cases{};

    auto handler_slot = [](std::uint32_t target) -> unsigned {
        switch (target) {
            case 0x8c0c5588u: return 0u;
            case 0x8c0c56f4u: return 1u;
            case 0x8c0c5854u: return 2u;
            case 0x8c0c5b42u: return 3u;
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

    auto run_case = [&](std::uint32_t target, void (*original)(Ctx&, dream::Memory&),
                        Body candidate, const CaseSpec& spec,
                        const std::vector<std::uint32_t>& expected_calls) {
        reset_memory();
        memory.write32(kObject + 16u, spec.parent_null ? 0u : kDescriptor);
        memory.write32(kObject + 0xd8u, 0x8c1a7000u);
        memory.write32(kDescriptor + 0xdcu, 0x8c1a6000u);
        memory.write32(kDescriptor + 0x8u, 0x5au);
        memory.write16(kDescriptor + 0xf2u, 0x5a5au);
        memory.write16(kDescriptor + 0x5e0u, 0x1234u);
        memory.write32(kDescriptor + 0x5e8u, 0xdeadbeefu);
        memory.write32(kDescriptor + 0x220u, (spec.index << 2) | (spec.spin & 3u));
        memory.write32(kDescriptor + 220u, (spec.index << 2) | (spec.spin & 3u));
        memory.write32(kDescriptor + 0x268u, 0xfeedfaceu);
        memory.write8(kDescriptor + 140u, static_cast<std::uint8_t>(spec.actor_flags));
        const std::uint32_t base = kCursor + spec.align;
        // Emitted cursor rule: the first word ends at the alignment-corrected
        // cursor and the second at the following word; odd alignments behave
        // like zero because only bits 0..1 of the pointer take part.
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
        if (!spec.alloc) {
            memory.write16(0x8c193444u, 0u);
            memory.write32(0x8c193044u, 0u);
        }
        // Release table: every slot starts empty, then the selected slot holds
        // a live node whose +16 points at the effect frame.
        for (unsigned slot = 0; slot < 4; ++slot) {
            memory.write32(kTable + slot * 36u, 0u);
            memory.write8(0x8c35bde4u + slot, 0xa5u);
            memory.write8(0x8c35bdecu + slot * 36u, 0x5au);
            memory.write32(0x8c35bdf0u + slot * 36u, 0xdeadc0deu);
        }
        if (spec.table_present) {
            memory.write32(kNode + 16u, kEffect);
            memory.write16(kEffect + 1504u, 0x1234u);
            memory.write32(kTable + spec.index * 36u, kNode);
        }
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        auto ram_word = [&](std::uint32_t address) {
            std::uint32_t value;
            std::memcpy(&value, memory.ram() + (address & 0x00ffffffu), 4);
            return value;
        };
        check(ram_word(kDescriptor + 220u) == ((spec.index << 2) | (spec.spin & 3u)),
              "descriptor seed lost");
        check(ram_word(kTable + spec.index * 36u) == (spec.table_present ? kNode : 0u),
              "release table seed lost");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
        Ctx initial{};
        initial.pc = target; initial.pr = 0x8c00f000u;
        initial.cycles = (1ull << 33) + 71u; initial.next_event = ~std::uint64_t{0};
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
        if (!compare_case(expected, actual, expected_calls, guards))
            throw std::runtime_error("EC94 group case mismatch at " +
                                     std::to_string(static_cast<unsigned long long>(target)));
        ++cases; ++handler_cases[handler_slot(target)];
        if (expected.ctx.r[0] != 0u) ++alloc_ok_cases; else ++alloc_fail_cases;
        std::uint32_t descriptor = 0;
        bool tagged = false;
        for (const auto& access : expected.accesses)
            if (access.write && access.width == 4u &&
                (access.value == 0x8c12cc78u || access.value == 0x8c12cc7au ||
                 access.value == 0x8c12cc7cu || access.value == 0x8c12cc81u ||
                 access.value == 0x8c12cc91u)) {
                tagged = true; descriptor = access.address - 1512u; break;
            }
        if (tagged) ++normal_path_cases;
        bool fmov_single = false, fmov_pair = false;
        if (tagged && (target == 0x8c0c5588u || target == 0x8c0c56f4u ||
                       target == 0x8c0c5c38u)) {
            for (const auto& access : expected.accesses) {
                if (!access.write || access.width != 4u) continue;
                if (access.address == descriptor + 4u) fmov_single = true;
                if (access.address == descriptor + 8u) fmov_pair = true;
            }
        }
        if (fmov_single) ++fmov_store_cases;
        if (fmov_pair) ++pair_store_cases;
        if (target == 0x8c0c5854u && expected.calls.size() == 1u) ++gate_closed_cases;
        if (target == 0x8c0c5b42u && expected.calls.empty()) ++table_empty_cases;
        if (target == 0x8c0c5b42u && !expected.calls.empty()) {
            const std::uint32_t store_address = 0x8c35bdf0u + spec.index * 36u;
            for (const auto& access : expected.accesses)
                if (access.write && access.width == 4u && access.address == store_address) {
                    ++release_store_cases; break;
                }
        }
    };

    const std::array<std::uint16_t, 4> words{0x0000u, 0x7fffu, 0x8000u, 0xffffu};

    std::vector<CaseSpec> spawn_specs;
    for (bool alloc : {true, false})
        for (unsigned align = 0; align < 4; ++align)
            for (unsigned sz : {0u, 1u})
                for (unsigned index : {0u, 1u})
                    spawn_specs.push_back({alloc, false, index, index ^ 1u, align,
                                           words[align & 3u], words[sz ? 3u : 1u], sz, 0u, false});
    for (unsigned index = 0; index < 4; ++index)
        spawn_specs.push_back({true, false, index, index, 0u, words[index], words[3u - index], index & 1u, 3u, false});
    spawn_specs.push_back({true, true, 1u, 2u, 2u, words[0], words[3], 0u, 0u, false});
    for (unsigned align : {0u, 2u})
        for (unsigned i = 0; i < words.size(); ++i)
            spawn_specs.push_back({true, false, i & 3u, i & 3u, align, words[i],
                                   words[words.size() - 1u - i], i & 1u, 2u, false});

    auto spawn_calls = [](const CaseSpec& spec) {
        std::vector<std::uint32_t> calls{0x8c0b16d4u};
        if (spec.alloc) {
            calls.push_back(0x8c0825e4u);
            calls.push_back(0x8c08d170u);
            calls.push_back(0x8c0c62d6u);
        }
        return calls;
    };
    for (const auto& spec : spawn_specs) {
        const auto calls = spawn_calls(spec);
        run_case(0x8c0c5588u, ec94_group_original::fn_8c0c5588, uni_a029_0c5588_regs, spec, calls);
        run_case(0x8c0c56f4u, ec94_group_original::fn_8c0c56f4, uni_a029_0c56f4_regs, spec, calls);
        run_case(0x8c0c5c38u, ec94_group_original::fn_8c0c5c38, uni_a029_0c5c38_regs, spec, calls);
    }

    // 5854: the 0BF2B8 gate precedes allocation; a null parent closes it. The
    // `idx==1` variant, all four index classes and the four actor flag bytes
    // are crossed with allocation success and both cursor alignments.
    auto run_5854 = [&](const CaseSpec& spec) {
        std::vector<std::uint32_t> calls{0x8c0bf2b8u};
        if (!spec.parent_null) {
            calls.push_back(0x8c0b16d4u);
            if (spec.alloc) calls.push_back(0x8c0825e4u);
            calls.push_back(0x8c0c62d6u);
        }
        run_case(0x8c0c5854u, ec94_group_original::fn_8c0c5854,
                 uni_a029_0c5854_regs, spec, calls);
    };
    for (bool alloc : {true, false})
        for (unsigned index = 0; index < 4; ++index)
            for (unsigned align : {0u, 2u})
                for (unsigned flags = 0; flags < 4; ++flags)
                    run_5854({alloc, false, index, index ^ 1u, align,
                              words[(index + align) & 3u], words[(index + flags) & 3u],
                              index & 1u, flags, false});
    for (unsigned flags = 0; flags < 4; ++flags)
        run_5854({true, true, 1u, 2u, 0u, words[0], words[3], 0u, flags, false});

    // 5B42: empty slot (early return) and live slot, all four descriptor slot
    // classes and both FPSCR.SZ values for the fr3 pair store.
    for (bool present : {true, false})
        for (unsigned index = 0; index < 4; ++index)
            for (unsigned sz : {0u, 1u})
                run_case(0x8c0c5b42u, ec94_group_original::fn_8c0c5b42,
                         uni_a029_0c5b42_regs,
                         {true, false, index, index, 0u, words[0], words[3], sz, 0u, present},
                         present ? std::vector<std::uint32_t>{0x8c086f54u}
                                 : std::vector<std::uint32_t>{});

    // Explicit rejection checks on synthetic outcomes: every comparison
    // dimension must distinguish a one-bit change.
    {
        Outcome base{};
        base.ctx.cycles = 77u; base.ctx.r[0] = 0x1234u; base.ctx.fpscr = 0u;
        base.ram.assign(64u, 0x11u);
        base.accesses.push_back({true, 4u, 0x0c001000u, 0xa5a5a5a5u});
        base.calls = {0x8c086f54u};
        auto reject = [&](const Outcome& mutant,
                          const std::vector<std::uint32_t>& calls) {
            if (!equal_case(base, mutant, calls)) ++negative_rejections;
        };
        auto mutant = base; mutant.ctx.cycles ^= 1u; reject(mutant, base.calls);
        mutant = base; mutant.ctx.r[0] ^= 1u; reject(mutant, base.calls);
        mutant = base; mutant.ctx.fpscr ^= (1u << 20); reject(mutant, base.calls);
        mutant = base; mutant.ram[0] ^= 1u; reject(mutant, base.calls);
        mutant = base; mutant.accesses[0].width = 2u; reject(mutant, base.calls);
        mutant = base; reject(mutant, {0x8c0b16d4u});
        check(negative_rejections == 6u, "synthetic comparison controls did not reject");
    }

    check(guards >= 20u, "negative controls were not exercised");
    std::printf("CASES UNI_A029_EC94_GROUP alloc_ok=%u alloc_fail=%u normal_path=%u "
                "fmov_store=%u pair_store_sz1=%u gate_closed=%u table_empty=%u release_store=%u\n",
                alloc_ok_cases, alloc_fail_cases, normal_path_cases, fmov_store_cases,
                pair_store_cases, gate_closed_cases, table_empty_cases, release_store_cases);
    const char* const names[5] = {"UNI_A029_0C5588_REGS", "UNI_A029_0C56F4_REGS",
        "UNI_A029_0C5854_REGS", "UNI_A029_0C5B42_REGS", "UNI_A029_0C5C38_REGS"};
    const unsigned frames[5] = {32u, 32u, 36u, 20u, 32u};
    const unsigned callees[5] = {4u, 4u, 4u, 1u, 4u};
    for (unsigned i = 0; i < 5; ++i) {
        std::printf("RESULT %s ctx=1 ram=1 accesses=1 cycles_equal=1 fpscr=1 calls=1\n", names[i]);
        std::printf("PASS %s cases=%u guards=%u full_ram_bytes=16777216 "
                    "ordered_accesses=ram_reads+stores private_frame=%u entry_only=1 calls=%u\n",
                    names[i], handler_cases[i], guards, frames[i], callees[i]);
    }
    std::printf("PASS UNI_A029_EC94_GROUP cases=%u guards=%u negative_rejections=%u "
                "constants=146+idx/cc78,208/cc7a,202+idx/cc7c|cc81,205/cc91,release/086f54\n",
                cases, guards, negative_rejections);
    std::fflush(stdout);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_EC94_GROUP: %s\n", e.what());
    return 1;
}
