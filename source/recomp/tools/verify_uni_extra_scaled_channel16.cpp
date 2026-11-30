// Differential against original ROM instructions, not a mirror of the C body.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "../devices/uni_extra_abi.h"
extern "C" {
#include "uni.h"
#include "hal_mem.h"
}
#include <array>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <vector>

struct Access {
    bool write;
    unsigned width;
    std::uint32_t address, value;
    bool operator==(const Access&) const = default;
};
static std::vector<Access> trace;
struct TaggedAccess {
    bool write;
    unsigned width;
    std::uint32_t pc, address, value;
    bool operator==(const TaggedAccess&) const = default;
};
struct TestDevice final : dream::mem::MmioHandler {
    std::array<std::uint8_t, 256> bytes{};
    std::function<void(bool, unsigned, std::uint32_t, std::uint32_t)> observe;
    std::uint32_t read(std::uint32_t address, unsigned size) override {
        std::uint32_t value = 0;
        std::memcpy(&value, bytes.data() + (address & 255u), size);
        observe(false, size * 8u, address, value);
        return value;
    }
    void write(std::uint32_t address, std::uint32_t value, unsigned size) override {
        observe(true, size * 8u, address, value);
        std::memcpy(bytes.data() + (address & 255u), &value, size);
    }
};
extern "C" void hal_mem_trace_read(std::uint8_t width, std::uint32_t address, std::uint32_t value) {
    trace.push_back({false, width, address, value});
}
extern "C" void hal_mem_trace_write(std::uint8_t width, std::uint32_t address, std::uint32_t value) {
    trace.push_back({true, width, address, value});
}
extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("unexpected guest bridge");
}

int main(int argc, char** argv) try {
    if (argc != 2 && !(argc == 3 && (std::strcmp(argv[2], "--reset") == 0 || std::strcmp(argv[2], "--pair") == 0 || std::strcmp(argv[2], "--scale256") == 0 || std::strcmp(argv[2], "--raw") == 0 || std::strcmp(argv[2], "--flag4") == 0)))
        throw std::runtime_error("usage: verifier <fmem1.dec> [--reset|--pair|--scale256|--raw|--flag4]");
    const bool reset = argc == 3 && std::strcmp(argv[2], "--reset") == 0;
    const bool pair = argc == 3 && std::strcmp(argv[2], "--pair") == 0;
    const bool scale256 = argc == 3 && std::strcmp(argv[2], "--scale256") == 0;
    const bool raw = argc == 3 && std::strcmp(argv[2], "--raw") == 0;
    const bool flag4 = argc == 3 && std::strcmp(argv[2], "--flag4") == 0;
    const std::uint32_t entry = raw ? 0x8C0839E8u : flag4 ? 0x8C083CF2u : scale256 ? 0x8C083A70u : pair ? 0x8C083AFCu : reset ? 0x8C083966u : 0x8C083B9Cu;
    const std::uint32_t rts = raw ? 0x8C083A66u : flag4 ? 0x8C083D76u : scale256 ? 0x8C083AF2u : pair ? 0x8C083B92u : reset ? 0x8C0839DEu : 0x8C083C16u;
    const auto semantic = raw ? uni_extra_raw_channel16 : flag4 ? uni_extra_flag4_channel16 : scale256 ? uni_extra_scaled_channel256 : pair ? uni_extra_scaled_pair16 : reset ? uni_extra_reset_channel : uni_extra_scaled_channel16;
    const auto body = raw ? uni_extra_raw_channel16_regs : flag4 ? uni_extra_flag4_channel16_regs : scale256 ? uni_extra_scaled_channel256_regs : pair ? uni_extra_scaled_pair16_regs : reset ? uni_extra_reset_channel_regs : uni_extra_scaled_channel16_regs;
    std::printf("Target: %s\n", raw ? "nibble 2 raw16" : flag4 ? "nibble 7 flag4" : scale256 ? "nibble 3 scaled256" : pair ? "nibble 4 scaled pair16" : reset ? "nibble 1 reset (stream is not dereferenced)" : "nibble 5 scaled16");
    std::ifstream input(argv[1], std::ios::binary);
    std::vector<char> image(std::istreambuf_iterator<char>(input), {});
    if (image.size() < 0xC0000 || image.size() > dream::mem::DcMemory::kRamSize - 0xFF00u)
        throw std::runtime_error("invalid executable image");
    dream::mem::DcMemory memory;
    std::memcpy(memory.ram() + 0xFF00u, image.data(), image.size());
    hal_mem_set_ram(memory.ram());
    memory.watch_lo = 0x0C000000u;
    memory.watch_hi = 0x0D000000u;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 100;
    std::uint64_t cases = 0;
    auto check = [&](std::uint32_t word, std::uint32_t mode, unsigned pattern, std::uint32_t alias,
                     std::uint32_t stream_offset = 0x800u, bool mixed_alias = false,
                     std::uint32_t second = 0x10000u) {
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        constexpr std::uint32_t begin = 0x900000u, size = 0x1000u;
        const std::uint32_t actor = alias + begin;
        const std::uint32_t stream = (mixed_alias ? alias ^ 0x20000000u : alias) + begin + stream_offset;
        std::memset(memory.ram() + begin, static_cast<int>(pattern), size);
        memory.write16(stream, static_cast<std::uint16_t>(word));
        if (pair) memory.write16(stream + 2u, static_cast<std::uint16_t>(second <= 0xFFFFu ? second : pattern * 257u));
        std::array<std::uint8_t, size> before{}, expected_ram{};
        std::memcpy(before.data(), memory.ram() + begin, size);
        auto observed = [](std::uint32_t a) { return (a & 0xFFFFFFu) >= begin && (a & 0xFFFFFFu) < begin + size; };
        trace.clear();
        memory.on_ram_read = [&](std::uint32_t a, std::uint64_t value, unsigned bytes) {
            if (observed(a)) trace.push_back({false, bytes * 8u, a, static_cast<std::uint32_t>(value)});
        };
        memory.on_watch_write = [&](std::uint32_t a, std::uint32_t value, unsigned bytes) {
            if (observed(a)) trace.push_back({true, bytes * 8u, a, value & (bytes == 1 ? 255u : bytes == 2 ? 65535u : ~0u)});
        };
        dream::sh4::Ctx ctx{};
        ctx.pc = entry;
        ctx.pr = 0x8C00F000u;
        ctx.r[15] = 0x8C00E000u;
        ctx.r[4] = stream;
        ctx.r[5] = actor;
        ctx.r[6] = mode;
        ctx.next_event = ~0ull;
        if (dream::devinterp::run(ctx, memory, ctx.pr, options) != dream::devinterp::Stop::Returned)
            throw std::runtime_error("original did not return");
        const auto expected = trace;
        std::memcpy(expected_ram.data(), memory.ram() + begin, size);
        memory.on_ram_read = {};
        memory.on_watch_write = {};
        std::memcpy(memory.ram() + begin, before.data(), size);
        trace.clear();
        const auto result = semantic(stream, actor, mode);
        if (result != ctx.r[0] || trace != expected ||
            std::memcmp(memory.ram() + begin, expected_ram.data(), size)) {
            std::fprintf(stderr, "mismatch word=%04x mode=%08x pattern=%02x alias=%08x offset=%x mixed=%d\n",
                         word, mode, pattern, alias, stream_offset, mixed_alias);
            throw std::runtime_error("scaled channel differential failed");
        }
        ++cases;
    };
    for (std::uint32_t word = 0; word < 65536u; ++word)
        for (std::uint32_t mode : {1u, 2u})
            for (unsigned pattern : {0u, 0x5Au, 0xFFu}) check(word, mode, pattern, 0x8C000000u);
    for (std::uint32_t word : {0u, 1u, 15u, 16u, 0x7FFFu, 0x8000u, 0xFFFEu, 0xFFFFu})
        for (std::uint32_t mode : {0u, 3u, 255u, 0x101u, 0x102u, 0xFFFFFF01u, 0xFFFFFF02u})
            for (unsigned pattern : {0u, 0x5Au, 0xFFu})
                for (std::uint32_t alias : {0x8C000000u, 0xAC000000u}) check(word, mode, pattern, alias);
    // The operand can occupy a destination field. Read-before-write order must
    // survive both direct overlap and distinct virtual aliases of the same RAM.
    // Keep u16 reads aligned: odd-address SH-4 faults are a separate contract.
    for (std::uint32_t offset = 0; offset <= 0x48u; offset += 2u)
        for (std::uint32_t word : {0u, 1u, 0x7FFFu, 0x8000u, 0xFFFFu})
            for (std::uint32_t mode : {0u, 1u, 2u, 3u, 0x101u, 0xFFFFFF02u})
                for (std::uint32_t alias : {0x8C000000u, 0xAC000000u})
                    for (bool mixed : {false, true})
                        check(word, mode, 0xA5u, alias, offset, mixed);
    if (pair) {
        for (std::uint32_t second = 0; second < 65536u; ++second)
            for (std::uint32_t first : {0x7FFFu, 0x8000u})
                for (std::uint32_t mode : {1u, 2u})
                    check(first, mode, 0x5Au, 0x8C000000u, 0x800u, false, second);
        for (std::uint32_t first : {0u, 1u, 0x7FFFu, 0x8000u, 0xFFFFu})
            for (std::uint32_t second : {0u, 1u, 0x7FFFu, 0x8000u, 0xFFFFu})
                for (std::uint32_t mode : {0u, 1u, 2u, 3u, 0x101u, 0xFFFFFF02u})
                    for (std::uint32_t alias : {0x8C000000u, 0xAC000000u})
                        check(first, mode, 0xA5u, alias, 0x800u, false, second);
    }
    std::printf("PASS: %llu cases; all u16 operands in modes 1/2, signed boundaries, low-byte mode aliases, P1/P2 RAM aliases, aligned stream/destination overlap through same and mixed aliases; ordered accesses, r0 and 4096 external RAM bytes. ABI/cycles/stack overlap/MMIO excluded.\n",
                static_cast<unsigned long long>(cases));
    unsigned register_cases = 0;
    std::uint32_t random = 0x18C55AB1u;
    auto next = [&] { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return random; };
    constexpr std::uint32_t fixture = 0x900000u, fixture_size = 0x2000u;
    const auto observed = [](std::uint32_t a) {
        return (a & 0xFFFFFFu) >= fixture && (a & 0xFFFFFFu) < fixture + fixture_size;
    };
    for (unsigned seed = 0; seed != 3; ++seed)
    for (std::uint32_t alias : {0x8C000000u, 0xAC000000u})
    for (std::uint32_t mode : {0u, 1u, 2u, 3u, 255u, 0x101u, 0xFFFFFF02u, 0xFFFFFF00u})
    for (unsigned placement = 0; placement != 3; ++placement)
    for (unsigned operand = 0; operand != 6; ++operand) {
        memory.on_ram_read = {}; memory.on_watch_write = {};
        for (unsigned i = 0; i != fixture_size; ++i) memory.ram()[fixture + i] = static_cast<std::uint8_t>(next());
        dream::sh4::Ctx initial{};
        auto* context_bytes = reinterpret_cast<unsigned char*>(&initial);
        for (unsigned i = 0; i != sizeof(initial); ++i) context_bytes[i] = static_cast<unsigned char>(next());
        initial.pc = entry; initial.pr = 0x8C00F000u;
        initial.cycles = 100u; initial.next_event = ~0ull; initial.t &= 1u;
        initial.r[15] = alias + fixture + 0x1000u + seed * 0x100u;
        initial.r[5] = placement == 0 ? alias + fixture + 0x800u :
                       initial.r[15] - (placement == 1 ? 0x38u : 0x44u);
        initial.r[4] = operand == 0 ? (alias ^ 0x20000000u) + fixture + 0x400u :
                       initial.r[15] - 16u + std::array<unsigned, 5>{0, 4, 6, 8, 12}[operand - 1];
        initial.r[6] = mode;
        memory.write16(initial.r[4], static_cast<std::uint16_t>(next()));
        const auto pristine = std::vector<std::uint8_t>(memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize);
        trace.clear();
        memory.on_ram_read = [&](auto a, auto v, unsigned n) {
            if (observed(a)) trace.push_back({false, n * 8u, a, static_cast<std::uint32_t>(v)});
        };
        memory.on_watch_write = [&](auto a, auto v, unsigned n) {
            if (observed(a)) trace.push_back({true, n * 8u, a, v & (n == 1 ? 255u : n == 2 ? 65535u : ~0u)});
        };
        auto expected = initial;
        if (dream::devinterp::run(expected, memory, initial.pr, options) != dream::devinterp::Stop::Returned)
            throw std::runtime_error("register oracle did not return");
        const auto accesses = trace;
        const auto expected_ram = std::vector<std::uint8_t>(memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize);
        memory.on_ram_read = {}; memory.on_watch_write = {};
        std::memcpy(memory.ram(), pristine.data(), pristine.size());
        auto actual = initial;
        UniSec4Regs regs{};
        std::memcpy(regs.r, actual.r, sizeof(regs.r));
        regs.pr = actual.pr; regs.t = actual.t; regs.mach = actual.mach; regs.macl = actual.macl;
        regs.cycles = static_cast<std::uint32_t>(actual.cycles); regs.pc = actual.pc;
        trace.clear();
        body(&regs, nullptr, nullptr);
        std::memcpy(actual.r, regs.r, sizeof(regs.r));
        actual.pr = regs.pr; actual.t = regs.t; actual.mach = regs.mach; actual.macl = regs.macl;
        actual.cycles = regs.cycles; actual.pc = regs.pc;
        // The interpreter leaves pc at RTS; UniSec4Regs.pc is the return target
        // consumed by the runtime adapter. Check both contracts explicitly.
        if (expected.pc != rts || actual.pc != expected.pr)
            throw std::runtime_error("unexpected return PC contract");
        actual.pc = expected.pc;
        if (std::memcmp(&actual, &expected, sizeof(actual)) || trace != accesses ||
            std::memcmp(memory.ram(), expected_ram.data(), expected_ram.size())) {
            const auto* left = reinterpret_cast<const unsigned char*>(&actual);
            const auto* right = reinterpret_cast<const unsigned char*>(&expected);
            for (unsigned i = 0; i != sizeof(actual); ++i)
                if (left[i] != right[i]) std::fprintf(stderr, "Ctx byte %u: %02x/%02x\n", i, left[i], right[i]);
            std::fprintf(stderr, "accesses %zu/%zu\n", trace.size(), accesses.size());
            for (std::size_t i = 0; i < trace.size() && i < accesses.size(); ++i)
                if (!(trace[i] == accesses[i])) {
                    std::fprintf(stderr, "access %zu: %d/%d %u/%u %08x/%08x %08x/%08x\n", i,
                                 trace[i].write, accesses[i].write, trace[i].width, accesses[i].width,
                                 trace[i].address, accesses[i].address, trace[i].value, accesses[i].value);
                    break;
                }
            for (unsigned i = 0; i != expected_ram.size(); ++i)
                if (memory.ram()[i] != expected_ram[i]) {
                    std::fprintf(stderr, "RAM byte %x: %02x/%02x\n", i, memory.ram()[i], expected_ram[i]);
                    break;
                }
            std::fprintf(stderr, "register mismatch seed=%u mode=%08x placement=%u operand=%u cycles=%llu/%llu\n",
                         seed, mode, placement, operand,
                         static_cast<unsigned long long>(actual.cycles), static_cast<unsigned long long>(expected.cycles));
            throw std::runtime_error("register/stack differential failed");
        }
        ++register_cases;
    }
    std::printf("PASS: %u register/stack cases; Ctx fields and runtime cycles, separately checked RTS-site/return-target PC contracts, all 16 MiB RAM and ordered data accesses including stack. IRQ, MMIO and access-PC tags excluded.\n", register_cases);
    struct PollProbe { unsigned calls = 0; bool valid = true; std::uint32_t entry; } poll_probe{0, true, entry};
    UniSec4Calls calls{};
    calls.context = &poll_probe;
    calls.poll = [](void* opaque, std::uint32_t pc, UniSec4Regs* regs) {
        auto& probe = *static_cast<PollProbe*>(opaque);
        ++probe.calls;
        probe.valid = probe.valid && pc == probe.entry &&
                      regs->r[15] == 0x8C901000u && regs->cycles == 17u;
        regs->r[6] = 1u; // The body must consume the context after the poll.
    };
    UniSec4Regs probe{};
    probe.r[4] = 0x8C900400u; probe.r[5] = 0x8C900800u;
    probe.r[15] = 0x8C901000u; probe.pr = 0x8C00F000u; probe.cycles = 17u;
    hal_mem_write16(probe.r[4], 0x8000u);
    if (pair) hal_mem_write16(probe.r[4] + 2u, 0x8000u);
    body(&probe, &calls, nullptr);
    if (poll_probe.calls != 1 || !poll_probe.valid || probe.cycles != (raw ? 57u : flag4 ? 60u : scale256 ? 58u : pair ? 66u : reset ? 54u : 56u) ||
        probe.pc != probe.pr || hal_mem_read32(probe.r[5] + 32u) != (reset || scale256 || raw || flag4 ? 0u : 0xFFF80000u) ||
        hal_mem_read8(probe.r[5] + 48u) != (flag4 ? 4u : 1u))
        throw std::runtime_error("entry poll callback contract failed");
    std::puts("PASS: entry poll callback occurs once before the stack frame and body consumes post-poll registers; real IRQ delivery remains unverified");
    TestDevice device;
    memory.map_mmio(0x01000000u, 0x01000100u, &device);
    unsigned bridge_cases = 0;
    UniExtraMemory bridge{};
    bridge.context = &memory;
    bridge.read = [](void* opaque, std::uint32_t pc, std::uint32_t address, unsigned width) {
        auto& m = *static_cast<dream::mem::DcMemory*>(opaque);
        if (width == 8) return std::uint32_t(m.read8_at(pc, address));
        if (width == 16) return std::uint32_t(m.read16_at(pc, address));
        return m.read32_at(pc, address);
    };
    bridge.write = [](void* opaque, std::uint32_t pc, std::uint32_t address, std::uint32_t value, unsigned width) {
        auto& m = *static_cast<dream::mem::DcMemory*>(opaque);
        if (width == 8) m.write8_at(pc, address, static_cast<std::uint8_t>(value));
        else if (width == 16) m.write16_at(pc, address, static_cast<std::uint16_t>(value));
        else m.write32_at(pc, address, value);
    };
    for (bool device_stream : {false, true})
    for (bool device_destination : {false, true})
    for (std::uint32_t mode : {0u, 1u, 2u, 3u, 255u, 0x101u, 0xFFFFFF02u, 0xFFFFFF00u})
    for (std::uint32_t word : {0u, 1u, 0x7FFFu, 0x8000u, 0xFFFFu}) {
        memory.on_ram_read = {}; memory.on_watch_write = {};
        device.observe = [](bool, unsigned, auto, auto) {};
        device.bytes.fill(0xA5u);
        std::memset(memory.ram() + fixture, 0x5A, fixture_size);
        dream::sh4::Ctx initial{};
        initial.pc = entry; initial.pr = 0x8C00F000u;
        initial.next_event = ~0ull; initial.cycles = 71u;
        initial.r[15] = 0x8C901000u;
        initial.r[4] = device_stream ? 0x01000080u : 0x8C900400u;
        initial.r[5] = device_destination ? 0x01000000u : 0x8C900800u;
        initial.r[6] = mode;
        memory.write16(initial.r[4], static_cast<std::uint16_t>(word));
        if (pair) memory.write16(initial.r[4] + 2u, static_cast<std::uint16_t>(word ^ 0xFFFFu));
        const auto pristine = std::vector<std::uint8_t>(memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize);
        const auto device_before = device.bytes;
        std::vector<TaggedAccess> tagged;
        auto expected = initial;
        bool native = true;
        auto record = [&](bool write, unsigned width, std::uint32_t address, std::uint32_t value) {
            tagged.push_back({write, width, native ? expected.pc :
                              (write ? memory.write_instruction_pc : memory.read_instruction_pc), address, value});
        };
        device.observe = record;
        memory.on_ram_read = [&](auto address, auto value, unsigned size) {
            if (observed(address)) record(false, size * 8u, address, static_cast<std::uint32_t>(value));
        };
        memory.on_watch_write = [&](auto address, auto value, unsigned size) {
            if (observed(address)) record(true, size * 8u, address, value & (size == 1 ? 255u : ~0u));
        };
        if (dream::devinterp::run(expected, memory, initial.pr, options) != dream::devinterp::Stop::Returned)
            throw std::runtime_error("bridge oracle did not return");
        const auto expected_accesses = tagged;
        const auto expected_device = device.bytes;
        const auto expected_ram = std::vector<std::uint8_t>(memory.ram(), memory.ram() + dream::mem::DcMemory::kRamSize);
        std::memcpy(memory.ram(), pristine.data(), pristine.size());
        device.bytes = device_before;
        native = false; tagged.clear();
        UniSec4Regs regs{};
        std::memcpy(regs.r, initial.r, sizeof(regs.r));
        regs.pr = initial.pr; regs.cycles = static_cast<std::uint32_t>(initial.cycles);
        body(&regs, nullptr, &bridge);
        auto actual = initial;
        std::memcpy(actual.r, regs.r, sizeof(regs.r));
        actual.pr = regs.pr; actual.t = regs.t; actual.mach = regs.mach; actual.macl = regs.macl;
        actual.cycles = regs.cycles;
        if (expected.pc != rts || regs.pc != expected.pr)
            throw std::runtime_error("bridge return PC contract failed");
        actual.pc = expected.pc;
        if (std::memcmp(&actual, &expected, sizeof(actual)) || tagged != expected_accesses ||
            device.bytes != expected_device || std::memcmp(memory.ram(), expected_ram.data(), expected_ram.size())) {
            std::fprintf(stderr, "bridge mismatch stream=%d destination=%d mode=%08x word=%04x\n",
                         device_stream, device_destination, mode, word);
            throw std::runtime_error("memory bridge differential failed");
        }
        if (memory.read_instruction_pc || memory.write_instruction_pc)
            throw std::runtime_error("memory instruction tag scope leaked");
        // Repeat through the live-Ctx adapter, not only the raw C memory API.
        std::memcpy(memory.ram(), pristine.data(), pristine.size());
        device.bytes = device_before; tagged.clear();
        actual = initial;
        if (raw) kofxi::call_extra_raw_channel16(actual, memory);
        else if (flag4) kofxi::call_extra_flag4_channel16(actual, memory);
        else if (scale256) kofxi::call_extra_scaled_channel256(actual, memory);
        else if (pair) kofxi::call_extra_scaled_pair16(actual, memory);
        else if (reset) kofxi::call_extra_reset_channel(actual, memory);
        else kofxi::call_extra_scaled_channel16(actual, memory);
        actual.pc = expected.pc; // Same explicit return-site convention above.
        if (std::memcmp(&actual, &expected, sizeof(actual)) || tagged != expected_accesses ||
            device.bytes != expected_device || std::memcmp(memory.ram(), expected_ram.data(), expected_ram.size()))
            throw std::runtime_error("live adapter memory differential failed");
        if (memory.read_instruction_pc || memory.write_instruction_pc)
            throw std::runtime_error("live adapter memory tag scope leaked");
        ++bridge_cases;
    }
    memory.on_ram_read = {}; memory.on_watch_write = {};
    device.observe = [](bool, unsigned, auto, auto) {};
    std::printf("PASS: %u memory bridge cases; RAM/MMIO operand and destination, ordered instruction-PC-tagged accesses, device state, Ctx/return contracts and 16 MiB RAM. Real IRQ and runtime activation excluded.\n", bridge_cases);
    std::printf("PASS: %u additional live-Ctx adapter RAM/MMIO cases with the same checks\n", bridge_cases);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
