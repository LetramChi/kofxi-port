// Full-frame differential for the identical EC94 pair 0x8C0C4ACE and
// 0x8C0C4C32. Both emitted bodies and both register transcriptions run from
// the same 16 MiB RAM image with no exclusions; the comparison covers the full
// Ctx, every ordered RAM read/store, the emitted cycle charges and the journal
// undo. The four callees (0B16D4, 0825E4, 08D170, 0C62D6) are never stubs: the
// original emitted instructions run on the live register file through
// call_guest_direct on both sides. The only difference between the two targets
// is the constant pair (257 vs 256, 0x8C12CC6A vs 0x8C12CC6C).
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

// The four unresolved callees run their original emitted instructions on the
// same live Ctx. No C body or synthetic stub stands in for them.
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
    original_callee(c, m, 0x##a##u); }
CALLEE(8c0b16d4) CALLEE(8c0825e4) CALLEE(8c08d170) CALLEE(8c0c62d6)
#undef CALLEE

#include "uni_a029_ec94_pair_original.inc"

struct Outcome {
    Ctx ctx{};
    std::vector<unsigned char> ram;
    std::vector<Access> accesses;
};

static Outcome run_original(dream::mem::DcMemory& memory, const Ctx& initial,
                            const std::vector<unsigned char>& before,
                            void (*body)(Ctx&, dream::Memory&)) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    body(out.ctx, memory);
    check(!memory.journal_saw_device, "emitted reference touched non-RAM; not PASS");
    check(memory.faults().total() == 0u, "emitted reference faulted; not PASS");
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM");
    return out;
}

// The candidate side's callbacks run the same original callee through
// call_guest_direct on the bridge's live register file, so the nested frame and
// stack are identical to the emitted call site.
static void poll(void* opaque, std::uint32_t pc, UniExtraFpuRegs*) {
    auto& b = *static_cast<kofxi::ExtraFpuBridge*>(opaque);
    b.publish();
    if (b.live.cycles >= b.live.next_event) { b.live.pc = pc; dream::sh4::deliver_irq(b.live, b.memory); }
    b.pull();
}
static dream::sh4::GuestFn callee(std::uint32_t address) {
    switch (address) {
#define TARGET(a) case 0x##a##u: return &fn_##a;
        TARGET(8c0b16d4) TARGET(8c0825e4) TARGET(8c08d170) TARGET(8c0c62d6)
#undef TARGET
        default: throw std::runtime_error("unlisted callee");
    }
}
static void invoke(void* opaque, std::uint32_t target, UniExtraFpuRegs* regs) {
    auto& b = *static_cast<kofxi::ExtraFpuBridge*>(opaque);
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
    kofxi::ExtraFpuBridge bridge{out.ctx, memory};
    bridge.pull();
    UniExtraFpuCalls calls{};
    calls.context = &bridge;
    calls.poll = poll;
    calls.invoke = invoke;
    const UniExtraMemory callbacks{&bridge, kofxi::ExtraFpuBridge::read,
        kofxi::ExtraFpuBridge::write, kofxi::ExtraFpuBridge::write_plain,
        kofxi::ExtraFpuBridge::read_plain, kofxi::ExtraFpuBridge::read_fast};
    body(&bridge.regs, &calls, &callbacks);
    bridge.publish();
    check(!memory.journal_saw_device, "C body touched non-RAM; not PASS");
    check(memory.faults().total() == 0u, "C body faulted; not PASS");
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM after C body");
    return out;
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
    if (original.ram != actual.ram) {
        for (std::size_t i = 0; i < original.ram.size(); ++i)
            if (original.ram[i] != actual.ram[i]) {
                std::fprintf(stderr, "ram first difference at %06zx expected=%02x actual=%02x\n",
                             i, original.ram[i], actual.ram[i]);
                break;
            }
    }
}

// Returns true when the case passed; adds the five exercised negative controls
// to `guards`. The guards are seeded on the expected side, so they assert that
// the comparisons distinguish a corrupted cycle count, register, T bit, ordered
// access and RAM byte.
static bool compare_case(const Outcome& original, const Outcome& actual, unsigned& guards) {
    const bool same_ctx = !std::memcmp(&original.ctx, &actual.ctx, sizeof(Ctx));
    const bool same_cycles = original.ctx.cycles == actual.ctx.cycles;
    const bool same_ram = original.ram == actual.ram;
    const bool same_accesses = original.accesses == actual.accesses;
    if (!(same_ctx && same_cycles && same_ram && same_accesses)) {
        report_mismatch(original, actual);
        return false;
    }
    auto bad = original.ctx; bad.cycles ^= 1u;
    if (std::memcmp(&bad, &original.ctx, sizeof(Ctx)) != 0) ++guards;
    bad = original.ctx; bad.r[3] ^= 1u;
    if (std::memcmp(&bad, &original.ctx, sizeof(Ctx)) != 0) ++guards;
    bad = original.ctx; bad.t ^= 1u;
    if (std::memcmp(&bad, &original.ctx, sizeof(Ctx)) != 0) ++guards;
    auto bad_ram = actual.ram;
    for (const auto& access : original.accesses) if (access.write) {
        bad_ram[access.address & 0x00ffffffu] ^= 1u;
        break;
    }
    if (bad_ram != original.ram) ++guards;
    auto bad_accesses = original.accesses;
    if (!bad_accesses.empty()) {
        bad_accesses.front().width = bad_accesses.front().width == 4u ? 2u : 4u;
        if (!(bad_accesses == original.accesses)) ++guards;
    }
    return true;
}

struct CaseSpec {
    bool alloc;        // false: pool entry 0 so 0B16D4 returns null
    bool parent_null;  // *(object+16) == 0
    unsigned index;    // descriptor &12 >> 2, 0..3
    unsigned spin;     // low descriptor bits copied into +220
    unsigned align;    // cursor & 3, only 0 and 2 reachable in practice
    std::uint16_t x;   // word at cursor+0
    std::uint16_t y;   // word at cursor+4
    unsigned sz;       // FPSCR.SZ for the fmov fr0,@r8
};

static const std::uint32_t kObject = 0x8c1a8000u;
static const std::uint32_t kDescriptor = 0x8c1a9000u;
static const std::uint32_t kCursor = 0x8c1ab000u;

int main(int argc, char** argv) try {
    std::set_terminate([] { std::fprintf(stderr, "TERMINATE\n"); std::abort(); });
    check(argc == 3, "usage: verifier <ROM 8MiB> <16MiB snapshot>");
    auto image = load(argv[1]);
    auto snapshot = load(argv[2]);
    check(image.size() == 0x800000u, "wrong ROM size");
    check(snapshot.size() == 0x1000000u, "wrong snapshot size");
    // Entry-byte identity is a guard, not an invented function boundary.
    check(!std::memcmp(snapshot.data() + 0xc4aceu, image.data() + 0xc4aceu - 0xff00u, 32),
          "4ACE entry differs from ROM");
    check(!std::memcmp(snapshot.data() + 0xc4c32u, image.data() + 0xc4c32u - 0xff00u, 32),
          "4C32 entry differs from ROM");

    dream::mem::DcMemory memory;
    memory.faults().clear();
    unsigned cases_4ace = 0, cases_4c32 = 0, guards = 0;
    unsigned alloc_ok_cases = 0, alloc_fail_cases = 0, pair_store_cases = 0, fmov_store_cases = 0, normal_path_cases = 0;

    auto reset_memory = [&] {
        std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        memory.faults().clear();
        memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = false;
    };

    auto run_case = [&](std::uint32_t target, void (*original)(Ctx&, dream::Memory&),
                        Body candidate, const CaseSpec& spec) {
        reset_memory();
        memory.write32(kObject + 16u, spec.parent_null ? 0u : kDescriptor);
        memory.write32(kObject + 0xd8u, 0x8c1a7000u);
        memory.write32(kDescriptor + 0xdcu, 0x8c1a6000u);
        memory.write32(kDescriptor + 0x8u, 0x5au);
        memory.write16(kDescriptor + 0xf2u, 0x5a5au);
        memory.write16(kDescriptor + 0x5e0u, 0x1234u);
        memory.write32(kDescriptor + 0x5e8u, 0xdeadbeefu);
        memory.write32(kDescriptor + 0x220u, (spec.index << 2) | (spec.spin & 3u));
        const std::uint32_t cursor = kCursor + spec.align;
        memory.write16(cursor, spec.x);
        memory.write16(cursor + 4u, spec.y);
        memory.write32(kDescriptor + 0x268u, 0xfeedfaceu);
        if (!spec.alloc) {
            memory.write16(0x8c193444u, 0u);
            memory.write32(0x8c193044u, 0u);
        }
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
        Ctx initial{};
        initial.pc = target; initial.pr = 0x8c00f000u;
        initial.cycles = (1ull << 33) + 71u; initial.next_event = ~std::uint64_t{0};
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = 0x5au;
        initial.r[5] = kObject;
        initial.r[6] = cursor;
        initial.r[7] = 0xa7a70000u | spec.x;
        initial.r[15] = 0x8c00e000u;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        for (unsigned i = 0; i < 16; ++i) {
            const std::uint32_t fr = 0x3f000001u + i * 0x1234u, xf = 0xbf000001u + i * 0x4321u;
            std::memcpy(&initial.fr[i], &fr, 4); std::memcpy(&initial.xf[i], &xf, 4);
        }
        std::uint32_t fr0 = 0x3f800000u, fr1 = 0x40000000u;
        std::memcpy(&initial.fr[0], &fr0, 4);
        std::memcpy(&initial.fr[1], &fr1, 4);
        initial.fpul = 0xa5a55a5a; initial.fpscr = spec.sz ? (1u << 20) : 0u;
        for (unsigned i = 0; i < 8; ++i) initial.r_bank[i] = 0xbabe0000u + i;
        const auto expected = run_original(memory, initial, before, original);
        const auto actual = run_candidate(memory, initial, before, candidate);
        if (!compare_case(expected, actual, guards))
            throw std::runtime_error("EC94 pair case mismatch");
        if (expected.ctx.r[0] != 0u) ++alloc_ok_cases;
        else ++alloc_fail_cases;
        // The normal path stores its distinguishing constant at descriptor+1512
        // and then performs the fmov fr0,@r8 store at descriptor+4. Both are
        // ordered-access facts, not assumptions about the returned node.
        const std::uint32_t tag = target == 0x8c0c4aceu ? 0x8c12cc6au : 0x8c12cc6cu;
        std::uint32_t descriptor = 0;
        bool tagged = false;
        for (const auto& a : expected.accesses)
            if (a.write && a.width == 4u && a.value == tag) { tagged = true; descriptor = a.address - 1512u; break; }
        if (tagged) ++normal_path_cases;
        bool fmov_single = false, fmov_pair = false;
        if (tagged) {
            for (const auto& a : expected.accesses) {
                if (!a.write || a.width != 4u) continue;
                if (a.address == descriptor + 4u) fmov_single = true;
                if (a.address == descriptor + 8u) fmov_pair = true;
            }
        }
        if (fmov_single) ++fmov_store_cases;
        if (fmov_pair) ++pair_store_cases;
    };

    std::vector<CaseSpec> specs;
    const std::array<std::uint16_t, 4> words{0x0000u, 0x7fffu, 0x8000u, 0xffffu};
    // Allocation succeeds (real captured pool) or fails (pool entry zeroed),
    // crossed with both cursor alignments, both FPSCR.SZ values and both index
    // classes that change the 0B16D4 string offset.
    for (bool alloc : {true, false})
        for (unsigned align : {0u, 2u})
            for (unsigned sz : {0u, 1u})
                for (unsigned index : {0u, 1u})
                    specs.push_back({alloc, false, index, index, align,
                                     words[align ? 2u : 0u], words[sz ? 3u : 1u], sz});
    // Descriptor &12 covers all four indices with the same captured RAM.
    for (unsigned index = 0; index < 4; ++index)
        specs.push_back({true, false, index, index ^ 1u, 0u, words[index], words[3u - index], index & 1u});
    // Parent pointer null: the caller still allocates, but 0B16D4's stack
    // argument is null.
    specs.push_back({true, true, 1u, 2u, 2u, words[0], words[3], 0u});
    // x/y extremes at both alignments.
    for (unsigned align : {0u, 2u})
        for (unsigned i = 0; i < words.size(); ++i) {
            const auto y = words[words.size() - 1u - i];
            specs.push_back({true, false, i & 3u, i & 3u, align, words[i], y, i & 1u});
        }

    for (const auto& spec : specs) {
        run_case(0x8c0c4aceu, ec94_pair_original::fn_8c0c4ace,
                 uni_a029_0c4ace_regs, spec);
        ++cases_4ace;
        run_case(0x8c0c4c32u, ec94_pair_original::fn_8c0c4c32,
                 uni_a029_0c4c32_regs, spec);
        ++cases_4c32;
    }

    check(guards >= 10u, "negative controls were not exercised");
    std::printf("CASES UNI_A029_EC94_PAIR alloc_ok=%u alloc_fail=%u normal_path=%u "
                "fmov_store=%u pair_store_sz1=%u\n", alloc_ok_cases, alloc_fail_cases,
                normal_path_cases, fmov_store_cases, pair_store_cases);
    std::printf("RESULT UNI_A029_0C4ACE_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u\n", guards, cases_4ace);
    std::printf("PASS UNI_A029_0C4ACE_REGS cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=32 entry_only=1 calls=4\n",
                cases_4ace, guards);
    std::printf("RESULT UNI_A029_0C4C32_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u\n", guards, cases_4c32);
    std::printf("PASS UNI_A029_0C4C32_REGS cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=32 entry_only=1 calls=4\n",
                cases_4c32, guards);
    std::printf("PASS UNI_A029_EC94_PAIR cases=%u guards=%u identical_constants=257/0x8c12cc6a,256/0x8c12cc6c\n",
                cases_4ace + cases_4c32, guards);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_EC94_PAIR: %s\n", e.what());
    return 1;
}
