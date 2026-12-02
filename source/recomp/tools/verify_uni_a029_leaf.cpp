#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/devinterp/interpreter.h"
#include "../devices/uni_extra_abi.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <vector>
#include "uni_a029_original.inc"
extern "C" {
#include "hal_mem.h"
}

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { std::abort(); }
using dream::sh4::Ctx;
static void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
struct Access {
    bool write; unsigned width; std::uint32_t pc, address, value;
    bool operator==(const Access&) const = default;
};
struct SemanticAccess {
    bool write; unsigned width; std::uint32_t address, value;
    bool operator==(const SemanticAccess&) const = default;
};
static bool record_semantic = false;
static std::vector<SemanticAccess> semantic_accesses;
static void semantic_access(bool write, unsigned width, std::uint32_t address, std::uint32_t value) {
    const auto offset = address & 0xffffffu;
    if (record_semantic && !(offset >= 0x900ef0u && offset < 0x900f00u))
        semantic_accesses.push_back({write, width, address, value});
}
extern "C" void hal_mem_trace_read(std::uint8_t width, std::uint32_t address, std::uint32_t value) {
    semantic_access(false, width, address, value);
}
extern "C" void hal_mem_trace_write(std::uint8_t width, std::uint32_t address, std::uint32_t value) {
    semantic_access(true, width, address, value);
}
struct Device final : dream::mem::MmioHandler {
    std::array<std::uint8_t, 4096> bytes{};
    std::function<void(bool, unsigned, std::uint32_t, std::uint32_t)> observe = [](bool, unsigned, auto, auto) {};
    std::uint32_t read(std::uint32_t a, unsigned n) override {
        std::uint32_t value = 0; std::memcpy(&value, bytes.data() + (a & 4095), n);
        observe(false, n * 8, a, value); return value;
    }
    void write(std::uint32_t a, std::uint32_t value, unsigned n) override {
        observe(true, n * 8, a, value); std::memcpy(bytes.data() + (a & 4095), &value, n);
    }
};
int main(int argc, char** argv) try {
    check(argc == 2, "usage: verifier <fmem1.dec>");
    std::ifstream file(argv[1], std::ios::binary);
    std::vector<char> image(std::istreambuf_iterator<char>(file), {});
    check(image.size() == 8388608, "invalid ROM size");
    dream::mem::DcMemory m;
    std::memcpy(m.ram() + 0xff00, image.data(), image.size());
    Device device; m.map_mmio(0x01000000, 0x01001000, &device);
    m.watch_lo = 0x0c900000; m.watch_hi = 0x0c901000;
    unsigned gates = 0;
    unsigned semantic_cases = 0, semantic_domain_excluded = 0;
    for (unsigned byte = 0; byte < 256; ++byte)
    for (auto word : {0u, 32u, 0xffffffdfu, 0xffffffffu})
    for (auto pointer : {0u, 0x8c900800u, 0xffffffffu}) {
        std::memset(m.ram() + 0x900000, 0x5a, 4096);
        m.write8(0x8c900381u, static_cast<std::uint8_t>(byte));
        m.write32(0x8c900370u, word); m.write32(0x8c900300u, pointer);
        m.write8(0x8c900801u, 0x80u);
        Ctx initial{}; initial.pc = 0x8c079230; initial.pr = 0x8c00f000;
        initial.next_event = ~0ull; initial.cycles = (1ull << 33) + 71;
        initial.r[15] = 0x8c900f00; initial.r[4] = 0x8c900100;
        for (unsigned i = 0; i < 16; ++i) { initial.fr[i] = .25f * i; initial.xf[i] = -.5f * i; }
        std::array<std::uint8_t, 4096> before{}, expected_bytes{};
        std::memcpy(before.data(), m.ram() + 0x900000, before.size());
        auto expected = initial;
        a029_original::fn_8c079230(expected, m);
        std::memcpy(expected_bytes.data(), m.ram() + 0x900000, expected_bytes.size());
        for (bool instructions : {false, true}) {
            std::memcpy(m.ram() + 0x900000, before.data(), before.size());
            auto actual = initial;
            if (instructions) {
                dream::devinterp::Options options; options.call_translated = false; options.max_instructions = 100;
                check(dream::devinterp::run(actual, m, initial.pr, options) == dream::devinterp::Stop::Returned, "instruction reference failed to return");
                check(actual.pc == 0x8c079292, "instruction return-site mismatch"); actual.pc = expected.pc;
            } else kofxi::call_a029_079230(actual, m);
            check(!std::memcmp(&actual, &expected, sizeof(actual)), "gate matrix complete Ctx mismatch");
            check(!std::memcmp(expected_bytes.data(), m.ram() + 0x900000, expected_bytes.size()), "gate matrix RAM-window mismatch");
        }
        // A wrapped cursor to BIOS address zero is outside the semantic RAM
        // API; the register/live tests above still compare it without omission.
        if ((byte & 8) && (word & 32) && pointer == 0xffffffffu) ++semantic_domain_excluded;
        else {
            std::memcpy(m.ram() + 0x900000, before.data(), before.size());
            m.set_fast_main_ram(nullptr);
            m.on_ram_read = [&](auto a, auto v, unsigned n) { semantic_access(false, n * 8, a, static_cast<std::uint32_t>(v)); };
            m.on_watch_write = [&](auto a, auto v, unsigned n) { semantic_access(true, n * 8, a, v & (n == 1 ? 255u : n == 2 ? 65535u : ~0u)); };
            semantic_accesses.clear(); record_semantic = true;
            auto traced = initial; a029_original::fn_8c079230(traced, m);
            const auto expected_semantic_accesses = semantic_accesses;
            m.on_ram_read = {}; m.on_watch_write = {};
            std::memcpy(m.ram() + 0x900000, before.data(), before.size());
            semantic_accesses.clear();
            hal_mem_set_ram(m.ram());
            check(uni_a029_079230(initial.r[4]) == expected.r[0], "semantic leaf r0 mismatch");
            record_semantic = false;
            check(semantic_accesses == expected_semantic_accesses, "semantic ordered external-access mismatch");
            auto corrupt = semantic_accesses; corrupt.push_back({false, 8, initial.r[4] + 0x281, 0});
            check(corrupt != expected_semantic_accesses, "semantic extra-read guard failed");
            for (unsigned i = 0; i < expected_bytes.size(); ++i) {
                if (i >= 0xef0u && i < 0xf00u) continue; // Explicitly excluded original guest frame.
                check(expected_bytes[i] == m.ram()[0x900000 + i], "semantic leaf RAM-window mismatch");
            }
            ++semantic_cases;
            m.set_fast_main_ram(m.ram());
        }
        const auto cost = (byte & 8) == 0 ? 12u : (word & 32) == 0 ? 17u : pointer ? 42u : 33u;
        check(expected.cycles - initial.cycles == cost, "branch cycle oracle mismatch");
        ++gates;
    }
    std::printf("PASS: %u gate/pointer cases, emitted vs C vs instructions; complete Ctx, 4 KiB RAM window, wrap and branch costs 12/17/33/42.\n", gates);
    std::fflush(stdout);
    std::printf("PASS: %u ordinary-RAM semantic cases, r0, ordered external accesses/extra-read guards and 4 KiB RAM except 16-byte guest frame; domain-excluded=%u BIOS-wrap cases (still tested in register API).\n",
        semantic_cases, semantic_domain_excluded);
    unsigned overlaps = 0;
    for (bool alias : {false, true}) for (bool fast : {false, true})
    for (auto stack_offset : {0xf00u, 0x104u, 0x304u, 0x384u, 0x374u, 0x59cu, 0x308u})
    for (unsigned branch = 0; branch < 4; ++branch)
    for (unsigned stream_kind = 0; stream_kind < 4; ++stream_kind) {
        std::memset(m.ram() + 0x900000, 0x5a, 4096);
        m.set_fast_main_ram(fast ? m.ram() : nullptr);
        const auto base = alias ? 0xac900000u : 0x8c900000u;
        const auto actor = base + 0x100u;
        const std::uint32_t streams[] = {0u, base + 0x800u, actor + 0x203u, actor + 0x1ffu};
        m.write8(actor + 0x281, branch ? 8u : 0u);
        m.write32(actor + 0x270, branch == 1 ? 0u : 32u);
        m.write32(actor + 0x200, branch == 3 ? streams[stream_kind] : 0u);
        m.write8(base + 0x801, 0x80u);
        Ctx initial{}; initial.pc = 0x8c079230; initial.pr = 0x8c00f000;
        initial.next_event = ~0ull; initial.cycles = (1ull << 33) + 71;
        initial.r[15] = base + stack_offset; initial.r[4] = actor;
        std::array<std::uint8_t, 4096> before{}, after{};
        std::memcpy(before.data(), m.ram() + 0x900000, before.size());
        auto expected = initial; a029_original::fn_8c079230(expected, m);
        std::memcpy(after.data(), m.ram() + 0x900000, after.size());
        for (bool instructions : {false, true}) {
            std::memcpy(m.ram() + 0x900000, before.data(), before.size());
            auto actual = initial;
            if (instructions) {
                dream::devinterp::Options options; options.call_translated = false; options.max_instructions = 100;
                check(dream::devinterp::run(actual, m, initial.pr, options) == dream::devinterp::Stop::Returned,
                      "overlap instruction reference failed to return");
                check(actual.pc == 0x8c079292, "overlap RTS site mismatch"); actual.pc = expected.pc;
            } else kofxi::call_a029_079230(actual, m);
            check(!std::memcmp(&actual, &expected, sizeof(actual)), "overlap Ctx mismatch");
            check(!std::memcmp(after.data(), m.ram() + 0x900000, after.size()), "overlap RAM-window mismatch");
        }
        ++overlaps;
    }
    std::printf("PASS: %u actor/stack/pointer overlap cases vs emitted and instructions, full Ctx and 4 KiB RAM window; P1/P2 and fast reads on/off.\n", overlaps);
    std::fflush(stdout);
    unsigned cases = 0, mutations = 0, guards = 0;
    for (bool alias : {false, true}) for (bool fast : {false, true})
    for (unsigned devices = 0; devices < 8; ++devices)
    for (unsigned branch = 0; branch < 4; ++branch)
    for (unsigned mutation = 0; mutation < 3; ++mutation) {
        m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
        std::memset(m.ram() + 0x900000, 0xa5, 4096); device.bytes.fill(0x5a);
        m.set_fast_main_ram(fast ? m.ram() : nullptr);
        const auto base = alias ? 0xac900000u : 0x8c900000u;
        const auto actor = ((devices & 1) ? 0x01000000u : base) + 0x100;
        const auto stack = ((devices & 2) ? 0x01000000u : base) + 0xf00;
        const auto stream = ((devices & 4) ? 0x01000000u : base) + 0x800;
        m.write8(actor + 0x281, branch ? 8 : 0); m.write32(actor + 0x270, branch == 1 ? 0 : 32);
        m.write32(actor + 0x200, branch == 3 ? stream : 0);
        m.write8(stream + 1, 0x81);
        Ctx initial{}; initial.pc = 0x8c079230; initial.pr = 0x8c00f000;
        initial.next_event = ~0ull; initial.cycles = (1ull << 33) + 71;
        initial.r[15] = stack; initial.r[4] = actor;
        for (unsigned i = 0; i < 16; ++i) { initial.r_bank[i & 7] = i * 0x1010101u; initial.fr[i] = .25f * i; }
        const std::vector<std::uint8_t> pristine(m.ram(), m.ram() + dream::mem::DcMemory::kRamSize);
        const auto device_before = device.bytes;
        Ctx expected{}; std::vector<Access> expected_accesses;
        std::vector<std::array<unsigned char, sizeof(Ctx)>> expected_contexts;
        std::vector<std::uint8_t> expected_ram;
        std::array<std::uint8_t, 4096> expected_device{};
        for (bool adapted : {false, true}) {
            m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
            std::memcpy(m.ram(), pristine.data(), pristine.size()); device.bytes = device_before;
            m.read_instruction_pc = 0; m.write_instruction_pc = 0;
            auto c = initial;
            std::vector<Access> accesses; std::vector<std::array<unsigned char, sizeof(Ctx)>> contexts;
            bool mutated = false;
            auto record = [&](bool write, unsigned width, std::uint32_t a, std::uint32_t value) {
                accesses.push_back({write, width, write ? m.write_instruction_pc : m.read_instruction_pc, a, value});
                contexts.emplace_back(); std::memcpy(contexts.back().data(), &c, sizeof(c));
                if (!mutated && mutation && write && m.write_instruction_pc == 0x8c07925c) {
                    mutated = true;
                    if (mutation == 1) { c.r[2] ^= 0x100; c.t ^= 1; c.fpul ^= 0x55aa; }
                    else c.pr = 0x8c00f100;
                }
            };
            device.observe = record;
            m.on_ram_read = [&](auto a, auto v, unsigned n) { record(false, n * 8, a, static_cast<std::uint32_t>(v)); };
            m.on_watch_write = [&](auto a, auto v, unsigned n) { record(true, n * 8, a, v & (n == 1 ? 255u : n == 2 ? 65535u : ~0u)); };
            bool nonlocal = false;
            try {
                if (adapted) kofxi::call_a029_079230(c, m);
                else a029_original::fn_8c079230(c, m);
            } catch (const dream::sh4::NonLocalReturn& jump) {
                check(jump.pc == 0x8c00f100 && c.pc == jump.pc, "wrong nonlocal target"); nonlocal = true;
            }
            check(nonlocal == (mutation == 2 && branch == 3), "nonlocal return not exercised as expected");
            if (!adapted) {
                expected = c; expected_accesses = accesses; expected_contexts = contexts;
                expected_ram.assign(m.ram(), m.ram() + dream::mem::DcMemory::kRamSize); expected_device = device.bytes;
            } else {
                if (std::memcmp(&c, &expected, sizeof(c)) || accesses != expected_accesses || contexts != expected_contexts ||
                    device.bytes != expected_device || std::memcmp(expected_ram.data(), m.ram(), expected_ram.size())) {
                    std::fprintf(stderr, "leaf mismatch alias=%u fast=%u devices=%u branch=%u mutation=%u\n", alias, fast, devices, branch, mutation);
                    throw std::runtime_error("full live-memory differential failed");
                }
                if (mutated) ++mutations;
                // Prove each comparison class notices seeded corruption.
                auto corrupt = c; corrupt.r[0] ^= 1;
                check(std::memcmp(&corrupt, &expected, sizeof(c)) != 0, "Ctx fault guard failed");
                auto bad = accesses; check(!bad.empty(), "empty access trace"); bad[0].value ^= 1;
                check(bad != expected_accesses, "access fault guard failed");
                m.ram()[0x900050] ^= 1;
                check(std::memcmp(expected_ram.data(), m.ram(), expected_ram.size()) != 0, "RAM fault guard failed");
                guards += 3;
            }
        }
        ++cases;
    }
    m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
    std::printf("PASS: %u full-Ctx/per-access-Ctx/16 MiB RAM/MMIO cases; %u observer mutations including PR redirects; %u seeded comparator guards. Fast RAM on/off and P1/P2. IRQ and gameplay acceptance separate.\n", cases, mutations, guards);
} catch (const std::exception& error) {
    std::fprintf(stderr, "FAIL: %s\n", error.what()); return 1;
}
