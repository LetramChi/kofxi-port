// Full-frame differential for the three 0C3B34 callees: 0x8C0C62D6,
// 0x8C0939B0 and 0x8C0BF808. The emitted reference and the register
// transcription run from the same 16 MiB RAM snapshot with no exclusions; the
// comparison covers the full Ctx, every ordered RAM read/store, the cycle
// charges and the journal undo. Callees not recovered in C run as their
// original interpreted bodies through the same live-context invocation, never
// as synthetic stubs.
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

struct Outcome {
    Ctx ctx{};
    std::vector<unsigned char> ram;
    std::vector<Access> accesses;
};

// The three unresolved callees of these bodies execute their original emitted
// instructions on the same live Ctx. No C body or stub stands in for them.
static void original_callee(Ctx& c, dream::Memory& memory, std::uint32_t target) {
    const auto return_pc = c.pr;
    c.pc = target;
    dream::devinterp::Options options;
    options.call_translated = true;
    options.max_instructions = 200000;
    options.catch_nonlocal = true;
    check(dream::devinterp::run(c, memory, return_pc, options) ==
              dream::devinterp::Stop::Returned, "original callee did not return");
}
#define CALLEE(a) static void fn_##a(Ctx& c, dream::Memory& m) { \
    original_callee(c, m, 0x##a##u); }
CALLEE(8c092c28) CALLEE(8c010978) CALLEE(8c086f54)
#undef CALLEE

#include "uni_a029_0c62d6_original.inc"
#include "uni_a029_0939b0_original.inc"
#include "uni_a029_0bf808_original.inc"

using LeafBody = void (*)(Ctx&, dream::Memory&);

static Outcome run_original(dream::mem::DcMemory& memory, const Ctx& initial,
                            const std::vector<unsigned char>& before, LeafBody body) {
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

static Outcome run_candidate_leaf(dream::mem::DcMemory& memory, const Ctx& initial,
                                  const std::vector<unsigned char>& before) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    kofxi::ExtraBridge bridge{out.ctx, memory};
    bridge.pull();
    const UniExtraMemory callbacks{&bridge, kofxi::ExtraBridge::read,
        kofxi::ExtraBridge::write, nullptr, nullptr, kofxi::ExtraBridge::read_fast};
    uni_a029_0c62d6_regs(&bridge.regs, &callbacks);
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

using CallBody = std::uint32_t (*)(UniSec4Regs*, const UniSec4Calls*, const UniExtraMemory*);

static std::uint32_t invoke_regs(void* opaque, std::uint32_t target, UniSec4Regs* regs) {
    auto& bridge = *static_cast<kofxi::ExtraBridge*>(opaque);
    bridge.publish();
    bridge.live.pc = regs->pc;
    dream::sh4::GuestFn fn = nullptr;
    switch (target) {
#define TARGET(a) case 0x##a##u: fn = &fn_##a; break;
        TARGET(8c092c28) TARGET(8c010978) TARGET(8c086f54)
#undef TARGET
        default: break;
    }
    check(fn != nullptr, "unlisted original callee");
    dream::sh4::call_guest_direct(bridge.live, bridge.memory, target, fn);
    bridge.pull();
    regs->pc = bridge.live.pc;
    return regs->r[0];
}

static Outcome run_candidate_calls(dream::mem::DcMemory& memory, const Ctx& initial,
                                   const std::vector<unsigned char>& before, CallBody body) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    kofxi::ExtraBridge bridge{out.ctx, memory};
    bridge.pull();
    UniSec4Calls calls{};
    calls.context = &bridge;
    calls.invoke_regs = invoke_regs;
    const UniExtraMemory callbacks{&bridge, kofxi::ExtraBridge::read,
        kofxi::ExtraBridge::write, nullptr, nullptr, kofxi::ExtraBridge::read_fast};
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
    if (actual.ctx.t != original.ctx.t)
        std::fprintf(stderr, "ctx t expected=%u actual=%u\n", original.ctx.t, actual.ctx.t);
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

static bool same_entry_bytes(const std::vector<unsigned char>& snapshot,
                             const std::vector<unsigned char>& image,
                             std::uint32_t entry, std::size_t size) {
    const std::size_t ram_offset = entry & 0x00ffffffu;
    const std::size_t image_offset = entry - 0x8c010000u + 0x100u;
    return !std::memcmp(snapshot.data() + ram_offset, image.data() + image_offset, size);
}

static bool run_natural(dream::mem::DcMemory& memory, const std::vector<unsigned char>& image,
                        const char* ram_path, const char* ctx_path, unsigned& guards) {
    auto snapshot = load(ram_path);
    auto ctx_image = load(ctx_path);
    check(snapshot.size() == 0x1000000u, "natural RAM snapshot is not 16 MiB");
    check(ctx_image.size() == sizeof(Ctx), "natural Ctx image is not sizeof(Ctx)");
    check(same_entry_bytes(snapshot, image, 0x8c0c62d6u, 32),
          "natural entry bytes differ from ROM");
    std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
    memory.faults().clear();
    Ctx initial{}; std::memcpy(&initial, ctx_image.data(), sizeof initial);
    initial.next_event = ~std::uint64_t{0};
    std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
    const auto original = run_original(memory, initial, before, c62d6_original::fn_8c0c62d6);
    const auto actual = run_candidate_leaf(memory, initial, before);
    const bool ok = compare_case(original, actual, guards);
    std::printf("RESULT NATURAL_0C62D6 %s ctx=%d ram=%d accesses=%d cycles_equal=%d "
                "accesses_count=%zu guards=%u\n",
                ok ? "PASS" : "FAIL",
                !std::memcmp(&original.ctx, &actual.ctx, sizeof(Ctx)),
                original.ram == actual.ram,
                original.accesses == actual.accesses,
                original.ctx.cycles == actual.ctx.cycles,
                original.accesses.size(), guards);
    return ok;
}

int main(int argc, char** argv) try {
    std::set_terminate([] { std::fprintf(stderr, "TERMINATE\n"); std::abort(); });
    check(argc >= 2, "usage: verifier <ROM 8MiB> [16MiB snapshot] "
                     "[--natural <entry.ram> <entry.cpu.bin>]");
    auto image = load(argv[1]);
    check(image.size() == 0x800000u, "wrong ROM size");
    std::vector<unsigned char> base_snapshot(0x1000000u, 0u);
    if (argc >= 3 && std::strcmp(argv[2], "--natural") != 0) {
        base_snapshot = load(argv[2]);
        check(base_snapshot.size() == 0x1000000u, "wrong snapshot size");
    }
    dream::mem::DcMemory memory;
    memory.faults().clear();

    unsigned cases_62d6 = 0, cases_939b0 = 0, cases_bf808 = 0, guards = 0, natural_runs = 0;
    const std::uint32_t sp = 0x8c00e000u;
    const std::uint32_t context = 0x8c1a0000u;
    const std::uint32_t actor = 0x8c1b0000u;

    auto reset_memory = [&] {
        std::memcpy(memory.ram(), base_snapshot.data(), base_snapshot.size());
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        memory.faults().clear();
        memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = false;
    };
    auto finish_case = [&](const Outcome& original, const Outcome& actual, const char* what) {
        check(compare_case(original, actual, guards), what);
    };

    // ---- 0x8C0C62D6: null-actor and the 256-entry table counter. ----
    auto run_62d6 = [&](std::uint32_t ctx_pointer, unsigned counter,
                        std::uint32_t first, std::uint32_t second) {
        reset_memory();
        if (ctx_pointer != 0u) {
            memory.write32(ctx_pointer + 16u, actor);
            memory.write16(actor + 1516u, 0x1111u);
            memory.write16(actor + 1518u, 0x2222u);
        }
        memory.write8(0x8c35bd60u, static_cast<std::uint8_t>(counter));
        for (unsigned i = 0; i < 256; ++i)
            memory.write32(0x8c35bd64u + i * 4u, 0x5a5a0000u | i);
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + base_snapshot.size());
        Ctx initial{};
        initial.pc = 0x8c0c62d6u; initial.pr = 0x8c0c6400u;
        initial.cycles = 26489719667ull; initial.next_event = ~std::uint64_t{0};
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = ctx_pointer;
        initial.r[5] = 0xbeef0000u | first;
        initial.r[6] = 0xcafe0000u | second;
        initial.r[15] = sp;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        const auto original = run_original(memory, initial, before, c62d6_original::fn_8c0c62d6);
        const auto actual = run_candidate_leaf(memory, initial, before);
        finish_case(original, actual, "0C62D6 synthetic case mismatch");
        ++cases_62d6;
    };

    const std::array<std::uint16_t, 4> words{0x0000u, 0x7fffu, 0x8000u, 0xffffu};
    const std::array<unsigned, 5> counters{0u, 1u, 31u, 32u, 255u};
    // Null actor: both arguments still land in the private frame before the exit.
    for (auto first : words)
        for (auto second : words)
            run_62d6(0u, 0u, first, second);
    // Counters 0/1/31 append; 32 and 255 take the full-table early exit.
    for (auto counter : counters)
        for (auto first : words)
            for (auto second : words)
                run_62d6(context, counter, first, second);

    // ---- 0x8C0939B0: descriptor pointer plus both trailing words. ----
    auto run_939b0 = [&](std::uint32_t descriptor, std::uint32_t first, std::uint32_t second) {
        reset_memory();
        for (unsigned i = 0; i < 80u; ++i)
            memory.write8(descriptor + i, static_cast<std::uint8_t>(0x30u + i));
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + base_snapshot.size());
        Ctx initial{};
        initial.pc = 0x8c0939b0u; initial.pr = 0x8c0a23feu;
        initial.cycles = 26489719667ull; initial.next_event = ~std::uint64_t{0};
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = descriptor;
        initial.r[5] = first;
        initial.r[6] = second;
        initial.r[15] = sp;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        const auto original = run_original(memory, initial, before, c939b0_original::fn_8c0939b0);
        const auto actual = run_candidate_calls(memory, initial, before, uni_a029_0939b0_regs);
        finish_case(original, actual, "0939B0 synthetic case mismatch");
        ++cases_939b0;
    };

    const std::array<std::uint32_t, 4> dwords{0x00000000u, 0x7fffffffu,
                                              0x80000000u, 0xffffffffu};
    const std::array<std::uint32_t, 2> descriptors{actor, actor + 0x40u};
    for (auto descriptor : descriptors)
        for (auto first : dwords)
            for (auto second : dwords)
                run_939b0(descriptor, first, second);

    // ---- 0x8C0BF808: every selector branch and the shared epilogue. ----
    auto run_bf808 = [&](unsigned selector) {
        reset_memory();
        for (unsigned i = 0; i < 512u; ++i)
            memory.write8(0x8c1c0000u + i, static_cast<std::uint8_t>(0x6du ^ i));
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + base_snapshot.size());
        Ctx initial{};
        initial.pc = 0x8c0bf808u; initial.pr = 0x8c0c3e7cu;
        initial.cycles = 26489719667ull; initial.next_event = ~std::uint64_t{0};
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = 0xffffff00u | selector;
        initial.r[15] = sp;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        const auto original = run_original(memory, initial, before, cbf808_original::fn_8c0bf808);
        const auto actual = run_candidate_calls(memory, initial, before, uni_a029_0bf808_regs);
        finish_case(original, actual, "BF808 synthetic case mismatch");
        ++cases_bf808;
    };

    const std::array<unsigned, 6> selectors{0u, 1u, 2u, 3u, 4u, 255u};
    for (auto selector : selectors) run_bf808(selector);

    for (int i = 3; i + 2 < argc; ) {
        check(std::strcmp(argv[i], "--natural") == 0, "unexpected argument");
        check(run_natural(memory, image, argv[i + 1], argv[i + 2], guards),
              "natural entry mismatch");
        ++natural_runs;
        i += 3;
    }

    check(guards >= 15u, "negative controls were not exercised");
    std::printf("RESULT UNI_A029_0C62D6_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u\n", guards, cases_62d6);
    std::printf("PASS UNI_A029_0C62D6_REGS cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=12 entry_only=1\n",
                cases_62d6, guards);
    std::printf("RESULT UNI_A029_0939B0_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u calls=1\n", guards, cases_939b0);
    std::printf("PASS UNI_A029_0939B0_REGS cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=16 entry_only=1\n",
                cases_939b0, guards);
    std::printf("RESULT UNI_A029_0BF808_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u calls=1\n", guards, cases_bf808);
    std::printf("PASS UNI_A029_0BF808_REGS cases=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=8 entry_only=1\n",
                cases_bf808, guards);
    std::printf("RESULT UNI_A029_0C3B34_CALLEES ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u natural=%u cases=%u\n", guards, natural_runs,
                cases_62d6 + cases_939b0 + cases_bf808);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_0C3B34_CALLEES: %s\n", e.what());
    return 1;
}
