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
#include "uni_extra_e_original.inc"

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) { std::abort(); }
using dream::sh4::Ctx;
struct Access {
    bool write;
    unsigned width;
    std::uint32_t pc, address, value;
    bool operator==(const Access&) const = default;
};
struct Device final : dream::mem::MmioHandler {
    std::array<std::uint8_t, 4096> bytes{};
    std::function<void(bool, unsigned, std::uint32_t, std::uint32_t)> observe = [](bool, unsigned, auto, auto) {};
    std::uint32_t read(std::uint32_t a, unsigned n) override {
        std::uint32_t v = 0; std::memcpy(&v, bytes.data() + (a & 4095), n);
        observe(false, n * 8, a, v); return v;
    }
    void write(std::uint32_t a, std::uint32_t v, unsigned n) override {
        observe(true, n * 8, a, v); std::memcpy(bytes.data() + (a & 4095), &v, n);
    }
};
static void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

int main(int argc, char** argv) try {
    const bool quick = argc == 3 && std::strcmp(argv[2], "--quick") == 0;
    require(argc == 2 || quick, "usage: verifier <fmem1.dec> [--quick]");
    std::ifstream file(argv[1], std::ios::binary);
    const std::vector<char> image(std::istreambuf_iterator<char>(file), {});
    require(image.size() == 8388608, "invalid ROM size");
    dream::mem::DcMemory m;
    std::memcpy(m.ram() + 0xff00, image.data(), image.size());
    Device device; m.map_mmio(0x01000000, 0x01001000, &device);
    m.watch_lo = 0x0c900000; m.watch_hi = 0x0c901000;
    std::uint32_t rng = 0x8c084c86;
    auto next = [&]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; };

    // Exhaust all u16 values. Compare the complete helper Ctx, a mathematical
    // u8.8 oracle, and instruction interpretation (simple precision only).
    unsigned operands = 0;
    std::puts("Checking helper operands..."); std::fflush(stdout);
    for (std::uint32_t value = 0; value < (quick ? 16u : 65536u); ++value) {
        Ctx initial{}; initial.pc = 0x8c095110; initial.pr = 0x8c00f000;
        initial.next_event = ~0ull; initial.cycles = (1ull << 33) + 71;
        initial.r[15] = 0x8c900800; initial.r[4] = value;
        auto expected = initial, actual = initial, interpreted = initial;
        std::array<std::uint8_t, 32> before{}, after{};
        std::memcpy(before.data(), m.ram() + 0x9007e0, before.size());
        extra_e_original::fn_8c095110(expected, m);
        std::memcpy(after.data(), m.ram() + 0x9007e0, after.size());
        std::memcpy(m.ram() + 0x9007e0, before.data(), before.size());
        kofxi::call_extra_u8_8_to_float(actual, m);
        require(!std::memcmp(&expected, &actual, sizeof(actual)), "helper u16 Ctx mismatch");
        require(!std::memcmp(after.data(), m.ram() + 0x9007e0, after.size()), "helper u16 stack mismatch");
        require(actual.fr[0] == static_cast<float>(value) / 256.0f, "helper u8.8 mathematical mismatch");
        std::memcpy(m.ram() + 0x9007e0, before.data(), before.size());
        dream::devinterp::Options options; options.call_translated = false; options.max_instructions = 100;
        require(dream::devinterp::run(interpreted, m, initial.pr, options) == dream::devinterp::Stop::Returned,
                "helper interpreter did not return");
        require(interpreted.pc == 0x8c095146, "helper interpreter return site mismatch");
        interpreted.pc = actual.pc;
        require(!std::memcmp(&interpreted, &actual, sizeof(actual)), "helper instruction Ctx mismatch");
        require(!std::memcmp(after.data(), m.ram() + 0x9007e0, after.size()), "helper instruction stack mismatch");
        ++operands;
    }
    std::printf("PASS: %u u16 helper cases against emitted body, instructions and u8.8 oracle; complete Ctx and 32-byte stack window.\n", operands);
    std::fflush(stdout);

    unsigned cases = 0, mutations = 0;
    for (bool helper : {false, true})
    for (unsigned flags = 0; flags < (quick ? 4u : 32u); ++flags)
    for (auto mode : {0u, 1u, 2u, 3u, 0x101u, 0xffffff02u})
    for (unsigned devices = 0; devices < (quick ? 1u : 8u); ++devices)
    for (unsigned placement = 0; placement < 3; ++placement)
    for (bool fast : {false, true}) {
        m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
        m.set_fast_main_ram(fast ? m.ram() : nullptr);
        for (unsigned i = 0; i < 4096; ++i) m.ram()[0x900000 + i] = static_cast<std::uint8_t>(next());
        for (auto& b : device.bytes) b = static_cast<std::uint8_t>(next());
        Ctx initial{};
        auto* bytes = reinterpret_cast<unsigned char*>(&initial);
        for (unsigned i = 0; i < sizeof(initial); ++i) bytes[i] = static_cast<unsigned char>(next());
        initial.pc = helper ? 0x8c095110 : 0x8c084c86; initial.pr = 0x8c00f000;
        initial.next_event = ~0ull; initial.cycles = (1ull << 33) + 71; initial.t &= 1;
        initial.fpscr = ((flags & 1) ? dream::sh4::FPSCR_PR : 0) |
            ((flags & 2) ? dream::sh4::FPSCR_SZ : 0) | ((flags & 4) ? dream::sh4::FPSCR_FR : 0) | (flags >> 3);
        const auto alias = (flags & 8) ? 0xac900000u : 0x8c900000u;
        initial.r[15] = ((devices & 1) ? 0x01000000u : alias) + 0x800;
        initial.r[4] = helper ? next() : placement == 2 ? initial.r[15] - 16u : ((devices & 2) ? 0x01000000u : alias) + 0x400;
        initial.r[5] = placement == 1 ? initial.r[15] - 32u : ((devices & 4) ? 0x01000000u : alias) + 0x100;
        initial.r[6] = mode;
        // Directed literal patterns include zero, infinity and NaN; no claim
        // about SH-4 legality of PR=1 or exception flags follows from this.
        const std::uint32_t literals[] = {0x43800000, 0, 0x7f800000, 0x7fc01234, 0x80000000, 0x3f800000};
        m.write32(0x8c09514c, literals[cases % 6]);
        const std::vector<std::uint8_t> pristine(m.ram(), m.ram() + dream::mem::DcMemory::kRamSize);
        const auto device_before = device.bytes;
        Ctx expected{};
        std::vector<Access> expected_accesses;
        std::vector<std::array<unsigned char, sizeof(Ctx)>> expected_contexts;
        std::vector<std::uint8_t> expected_ram;
        std::array<std::uint8_t, 4096> expected_device{};
        std::vector<std::uint64_t> expected_calls;
        for (bool adapted : {false, true}) {
            m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
            std::memcpy(m.ram(), pristine.data(), pristine.size()); device.bytes = device_before;
            m.read_instruction_pc = 0; m.write_instruction_pc = 0;
            auto c = initial;
            std::vector<Access> accesses;
            std::vector<std::array<unsigned char, sizeof(Ctx)>> contexts;
            std::vector<std::uint64_t> calls;
            bool mutated = false;
            auto record = [&](bool write, unsigned width, std::uint32_t address, std::uint32_t value) {
                accesses.push_back({write, width, write ? m.write_instruction_pc : m.read_instruction_pc, address, value});
                contexts.emplace_back(); std::memcpy(contexts.back().data(), &c, sizeof(c));
                // Mutate FPU state during the first half of a pair transfer:
                // the already captured second half must not change with it.
                if (placement == 1 && !mutated && write && width == 32 && m.write_instruction_pc == 0) {
                    mutated = true;
                    const std::uint32_t bits = 0x7fc05a5a;
                    std::memcpy(&c.fr[1], &bits, 4); std::memcpy(&c.xf[3], &bits, 4);
                    c.fpscr ^= dream::sh4::FPSCR_SZ;
                }
            };
            device.observe = record;
            m.on_ram_read = [&](auto a, auto v, unsigned n) { record(false, n * 8, a, static_cast<std::uint32_t>(v)); };
            m.on_watch_write = [&](auto a, auto v, unsigned n) { record(true, n * 8, a, v & (n == 1 ? 255u : n == 2 ? 65535u : ~0u)); };
            dream::sh4::guest_call_hook = [&](auto& x, auto&, auto target) {
                calls.insert(calls.end(), {target, x.pc, x.pr, x.r[15], x.r[4], x.cycles});
            };
            if (adapted) {
                if (helper) kofxi::call_extra_u8_8_to_float(c, m);
                else kofxi::call_extra_aux_operand_float(c, m);
            } else {
                if (helper) extra_e_original::fn_8c095110(c, m);
                else extra_e_original::fn_8c084c86(c, m);
            }
            dream::sh4::guest_call_hook = {};
            if (!adapted) {
                expected = c; expected_accesses = accesses; expected_contexts = contexts;
                expected_ram.assign(m.ram(), m.ram() + dream::mem::DcMemory::kRamSize);
                expected_device = device.bytes; expected_calls = calls;
            } else {
                if (std::memcmp(&c, &expected, sizeof(c)) || accesses != expected_accesses || contexts != expected_contexts ||
                    expected_device != device.bytes || expected_calls != calls || std::memcmp(expected_ram.data(), m.ram(), expected_ram.size())) {
                    std::fprintf(stderr, "E differential helper=%u flags=%u mode=%08x devices=%u placement=%u fast=%u accesses=%zu/%zu\n",
                        helper, flags, mode, devices, placement, fast, accesses.size(), expected_accesses.size());
                    throw std::runtime_error("E/helper register/memory differential failed");
                }
                if (mutated) ++mutations;
            }
        }
        ++cases;
    }
    m.on_ram_read = {}; m.on_watch_write = {}; device.observe = [](bool, unsigned, auto, auto) {};
    std::printf("PASS: %u E/helper full-Ctx, per-access Ctx, ordered-access, 16 MiB RAM/MMIO and call-hook cases; %u FPU observer mutations. %s Runtime acceptance and independent CPU equivalence excluded.\n", cases, mutations,
        quick ? "QUICK SUBSET: PR/SZ, RAM only, fast reads on/off, stack overlap and altered literals; no full FR/RM or mixed-device coverage." :
                "PR/SZ/FR, all RM bits, fast reads on/off, P1/P2, stack overlap and altered literals.");
} catch (const std::exception& error) {
    dream::sh4::guest_call_hook = {};
    std::fprintf(stderr, "FAIL: %s\n", error.what()); return 1;
}
