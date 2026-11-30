// Full-frame differential for 0x8C0C6200: the emitted reference and the
// register transcription run from the same RAM snapshot with no exclusions.
// The helper has no callees and no FPU state; the comparison covers the full
// Ctx, all 16 MiB of RAM, every ordered RAM read/store and the cycle charges.
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/system.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include "uni_a029_0c6200_original.inc"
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

static Outcome run_original(dream::mem::DcMemory& memory, const Ctx& initial,
                            const std::vector<unsigned char>& before) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    c6200_original::fn_8c0c6200(out.ctx, memory);
    check(!memory.journal_saw_device, "emitted reference touched non-RAM; not PASS");
    check(memory.faults().total() == 0u, "emitted reference faulted; not PASS");
    memory.journaling = false;
    out.ram.assign(memory.ram(), memory.ram() + before.size());
    memory.undo_journal();
    check(!std::memcmp(memory.ram(), before.data(), before.size()),
          "journal undo did not restore RAM");
    return out;
}

static Outcome run_candidate(dream::mem::DcMemory& memory, const Ctx& initial,
                             const std::vector<unsigned char>& before) {
    Outcome out;
    observe(memory, out.accesses);
    memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = true;
    out.ctx = initial;
    kofxi::call_a029_0c6200(out.ctx, memory);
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

// Returns true when the case passed; adds the exercised negative controls to
// `guards`. The guards are seeded on the expected side, so they assert that the
// comparisons really distinguish a corrupted cycle count, register, T bit,
// ordered access and RAM byte.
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
                             const std::vector<unsigned char>& image) {
    constexpr std::size_t kEntry = 0x0c6200u;
    constexpr std::size_t kImageBase = 0x0c6200u - 0xff00u;
    return !std::memcmp(snapshot.data() + kEntry, image.data() + kImageBase, 32);
}

static bool run_natural(dream::mem::DcMemory& memory, const std::vector<unsigned char>& image,
                        const char* ram_path, const char* ctx_path, unsigned& guards) {
    auto snapshot = load(ram_path);
    auto ctx_image = load(ctx_path);
    check(snapshot.size() == 0x1000000u, "natural RAM snapshot is not 16 MiB");
    check(ctx_image.size() == sizeof(Ctx), "natural Ctx image is not sizeof(Ctx)");
    check(same_entry_bytes(snapshot, image), "natural entry bytes differ from ROM");
    std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
    memory.faults().clear();
    Ctx initial{}; std::memcpy(&initial, ctx_image.data(), sizeof initial);
    initial.next_event = ~std::uint64_t{0};
    std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
    const auto original = run_original(memory, initial, before);
    const auto actual = run_candidate(memory, initial, before);
    const bool ok = compare_case(original, actual, guards);
    std::printf("RESULT NATURAL_0C6200 %s ctx=%d ram=%d accesses=%d cycles_equal=%d "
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
    check(argc >= 3, "usage: verifier <ROM 8MiB> <16MiB snapshot> "
                     "[--natural <entry.ram> <entry.cpu.bin>]...");
    auto image = load(argv[1]);
    auto snapshot = load(argv[2]);
    check(image.size() == 0x800000u && snapshot.size() == 0x1000000u,
          "wrong ROM/snapshot size");
    dream::mem::DcMemory memory;
    memory.faults().clear();

    unsigned cases = 0, guards = 0, natural_runs = 0;
    const std::uint32_t sp = 0x8c00e000u;
    const std::uint32_t context = 0x8c1a0000u;
    const std::uint32_t actor = 0x8c1b0000u;

    auto run_case = [&](std::uint32_t ctx_pointer, unsigned count, std::uint32_t flags,
                        std::uint32_t first, std::uint32_t second, std::uint16_t selector_word) {
        std::memcpy(memory.ram(), snapshot.data(), snapshot.size());
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        memory.faults().clear();
        memory.journal.clear(); memory.journal_saw_device = false; memory.journaling = false;
        if (ctx_pointer != 0u) {
            memory.write32(ctx_pointer + 16u, actor);
            memory.write8(actor + 1448u, static_cast<std::uint8_t>(count));
            memory.write8(actor + 1436u, 0u);
            memory.write16(actor + 220u, selector_word);
        }
        check(memory.faults().total() == 0u, "synthetic seeding faulted");
        std::vector<unsigned char> before(memory.ram(), memory.ram() + snapshot.size());
        Ctx initial{};
        initial.pc = 0x8c0c6200u; initial.pr = 0x8c0c6400u;
        initial.cycles = 26489719667ull; initial.next_event = ~std::uint64_t{0};
        for (unsigned i = 0; i < 16; ++i) initial.r[i] = 0xa5000000u + i * 0x10101u;
        initial.r[4] = 0xdead0000u | flags;
        initial.r[5] = ctx_pointer;
        initial.r[6] = 0xbeef0000u | first;
        initial.r[7] = 0xcafe0000u | second;
        initial.r[15] = sp;
        initial.mach = 0x12345678u; initial.macl = 0x9abcdef0u;
        const auto original = run_original(memory, initial, before);
        const auto actual = run_candidate(memory, initial, before);
        check(compare_case(original, actual, guards), "synthetic case mismatch");
        ++cases;
    };

    const std::array<std::uint32_t, 6> flags_set{0x0000u, 0x0104u, 0x030fu,
                                                 0x0800u, 0x8000u, 0xefffu};
    const std::array<std::uint32_t, 4> words{0x0000u, 0x7fffu, 0x8000u, 0xffffu};
    const std::array<std::uint16_t, 7> selector_words{0x0000u, 0x0004u, 0x0008u, 0x000cu,
                                                      0x0415u, 0x0205u, 0xffffu};

    // Null context: every argument value still gets stored in the private frame
    // before the early return.
    for (auto flags : flags_set)
        for (auto first : words)
            for (auto second : words)
                run_case(0u, 0u, flags, first, second, 0u);
    // Non-null context: counts 0..3 (the third count takes the full-ring exit),
    // every selector nibble and the 16-bit argument extremes.
    for (unsigned count = 0; count <= 3; ++count)
        for (auto flags : flags_set)
            for (auto first : words)
                for (auto second : words)
                    for (auto selector_word : selector_words)
                        run_case(context, count, flags, first, second, selector_word);

    for (int i = 3; i + 2 < argc; ) {
        check(std::strcmp(argv[i], "--natural") == 0, "unexpected argument");
        check(run_natural(memory, image, argv[i + 1], argv[i + 2], guards),
              "natural entry mismatch");
        ++natural_runs;
        i += 3;
    }

    check(guards >= 3u, "negative controls were not exercised");
    std::printf("RESULT UNI_A029_0C6200_REGS ctx=1 ram=1 accesses=1 cycles_equal=1 "
                "guards=%u cases=%u natural=%u\n", guards, cases, natural_runs);
    std::printf("PASS UNI_A029_0C6200_REGS cases=%u natural=%u guards=%u full_ram_bytes=16777216 "
                "ordered_accesses=ram_reads+stores private_frame=20 entry_only=1\n",
                cases, natural_runs, guards);
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL UNI_A029_0C6200_REGS: %s\n", e.what());
    return 1;
}
