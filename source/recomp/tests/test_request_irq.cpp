// Directed interrupt coverage for the request adapters.
//
// The bare Ctx harnesses cannot cover interrupt delivery: with no hooks installed their
// deliver_irq only rewrites next_event. This test installs a real System (INTC, scheduler and
// hooks), registers a handler for the INTEVT vector, raises a VBlank-in IRL and moves the clock
// past the line, so the *entry poll* of 0x8C05567C delivers the interrupt while the function runs
// and the handler unwinds through RTE (System::on_poll calls the handler as a nested call and its
// RTE returns into C++). Later polls inside the function's callees are not what this covers.
//
// Each configuration gets its own System and runs on that System's own ctx: the device callbacks
// and the scheduler read System::ctx, so a local Ctx would leave the devices watching a different
// clock than the code under test. The oracle is the interpreted original under the *same*
// interrupt, not a no-interrupt run: the delivery legitimately changes the state the real callees
// see.
#include <doctest.h>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
#include "dream/runtime/sh4/abi.h"
#include "dream/runtime/sh4/ops.h"
#include "dream/runtime/system.h"

#include "../devices/uni_request_abi.h"

#ifndef KOFXI_DEFAULT_DECRYPTED_DIR
#define KOFXI_DEFAULT_DECRYPTED_DIR "decrypted"
#endif

namespace {
using dream::sh4::Ctx;
using dream::Memory;

constexpr std::uint32_t kVbr = 0x8C00F400u;
constexpr std::uint32_t kVblankIn = 0xA05F6930u;  // Holly raise: write 8 -> IRL9
constexpr std::uint32_t kHollyAck = 0xA05F6900u;
constexpr std::uint32_t kIntEvt = 0xFF000028u;

struct Access {
    bool write;
    unsigned width;
    std::uint32_t address;
    std::uint32_t value;
    bool operator==(const Access&) const = default;
};

unsigned g_deliveries = 0;
bool g_ack_seen = false;

void request_irq_handler(Ctx& c, Memory& m) {
    using namespace dream::sh4;
    ++g_deliveries;
    c.r[0] = 0xBA4Cu;  // bank 1 r0: must not leak into the interrupted code
    if (m.read32(kIntEvt) == 0x320u) {
        m.write32(kHollyAck, 0x8u);  // acknowledge VBlank-in, like a real handler
        g_ack_seen = true;
    }
    c.cycles += 50;
    (void)rte(c, m);
}

// The interpreter runs the real callees of the send (0x8C01BB58, 0x8C0320DC), so the payload
// image has to be in RAM exactly as the standalone harness loads it.
void load_payload(dream::mem::DcMemory& memory) {
    const char* directory = std::getenv("KOFXI_DECRYPTED_DIR");
    const std::string path = std::string(directory && *directory ? directory
                                                                : KOFXI_DEFAULT_DECRYPTED_DIR) +
                             "/ax3201p01.fmem1.dec";
    std::ifstream input(path, std::ios::binary);
    REQUIRE_MESSAGE(input, "missing payload image " << path);
    const std::vector<char> image{std::istreambuf_iterator<char>(input), {}};
    REQUIRE(image.size() >= 0xC0000u);
    REQUIRE(image.size() <= dream::mem::DcMemory::kRamSize - 0xFF00u);
    std::memcpy(memory.ram() + 0xFF00u, image.data(), image.size());
}

struct SendFixture {
    std::uint32_t system = 0x8C36A000u;
    std::uint32_t base = 0x8C36A800u;
    std::uint32_t resource = 0x8C36D000u;
    std::uint32_t parameter = 0x8C36D100u;

    void build(dream::mem::DcMemory& memory) const {
        std::memset(memory.ram() + 0x36A000u, 0, 0x4000u);
        memory.write32(0x8C13E044u, system);
        memory.write32(system + 8u, base);
        memory.write32(system + 12u, 1u);       // one queued entry
        memory.write32(system + 24u, 1u);
        memory.write32(system + 40u, 0x11u);    // the success-path bump counter
        memory.write32(system + 44u, 0x22u);
        memory.write32(system + 48u, resource);
        memory.write32(system + 116u, 2u);      // bypasses 0x8C0320DC's device branch
        memory.write32(system + 152u, parameter);
        memory.write32(system + 160u, parameter);
        memory.write32(resource, 0x4B4C424Du);  // the KLBM signature 0x031F78 checks
        memory.write32(resource + 8u, 0u);
        memory.write32(parameter, 0x34333231u);
    }
};

// Bridge that dispatches the send's three call sites through the guest, like the runtime wiring.
struct SendBridge {
    Ctx* live = nullptr;
    Memory* memory = nullptr;
    unsigned transfers = 0u, seconds = 0u, reports = 0u;

    void dispatch(std::uint32_t target) {
        dream::sh4::call_guest_indirect(*live, *memory, target);
    }
    void transfer() { ++transfers; dispatch(0x8C01BB58u); }
    void second() { ++seconds; dispatch(0x8C0320DCu); }
    void report() { ++reports; dispatch(0x8C0336A8u); }
};

struct RunResult {
    Ctx ctx{};
    std::vector<std::uint8_t> ram;
    std::vector<Access> trace;
    unsigned deliveries = 0u;
    bool ack_seen = false;
    bool contract = false;
};

// One run of 0x8C05567C under its own freshly installed System, with VBlank-in raised past the
// line and the handler above acknowledging and returning by RTE.
RunResult run_send(bool adapted) {
    using namespace dream::sh4;
    RunResult result;
    dream::System sys;
    sys.install();
    load_payload(sys.memory);
    sys.memory.watch_lo = 0x0C000000u;
    sys.memory.watch_hi = 0x0D000000u;
    const FunctionEntry handlers[] = {{kVbr + 0x600u, request_irq_handler}};
    register_functions(handlers, 1);

    const SendFixture fixture;
    fixture.build(sys.memory);
    sys.memory.write32(kVblankIn, 0x8u);  // raise VBlank-in -> IRL9
    auto reads = [&](std::uint32_t a, std::uint64_t v, unsigned n) {
        if (a >= 0x8C130000u) result.trace.push_back({false, n * 8u, a, static_cast<std::uint32_t>(v)});
    };
    auto writes = [&](std::uint32_t a, std::uint32_t v, unsigned n) {
        if (a >= 0x8C130000u)
            result.trace.push_back({true, n * 8u, a, v & (n == 1 ? 255u : n == 2 ? 65535u : ~0u)});
    };
    auto& c = sys.ctx;
    c.pc = 0x8C05567Cu;
    c.pr = 0x8C00F000u;
    c.r[15] = 0x8C00E000u;
    c.vbr = kVbr;
    write_sr(c, 0x40000000u);  // MD, IMASK 0, BL clear
    c.cycles = sys.spg.line_cycles() * 261u;
    c.next_event = c.cycles;   // the first poll must deliver
    const std::vector<std::uint8_t> initial(sys.memory.ram(),
        sys.memory.ram() + dream::mem::DcMemory::kRamSize);
    g_deliveries = 0;
    g_ack_seen = false;
    sys.memory.on_ram_read = reads;
    sys.memory.on_watch_write = writes;
    if (adapted) {
        SendBridge bridge{&c, &sys.memory, 0u, 0u, 0u};
        kofxi::call_request_send(c, sys.memory, bridge);
        result.contract = bridge.transfers == 1u && bridge.seconds == 1u && bridge.reports == 0u;
    } else {
        dream::devinterp::Options options;
        options.call_translated = false;
        options.max_instructions = 15000u;
        result.contract =
            dream::devinterp::run(c, sys.memory, c.pr, options) == dream::devinterp::Stop::Returned;
    }
    sys.memory.on_ram_read = {};
    sys.memory.on_watch_write = {};
    result.deliveries = g_deliveries;
    result.ack_seen = g_ack_seen;
    result.ctx = sys.ctx;
    result.ram.assign(sys.memory.ram(), sys.memory.ram() + dream::mem::DcMemory::kRamSize);
    // The private stack window differs by construction; compare the rest.
    std::memcpy(result.ram.data() + 0xD000u, initial.data() + 0xD000u, 0x1000u);
    set_hooks(nullptr);
    register_functions(nullptr, 0);
    return result;
}
}  // namespace

TEST_CASE("send adapter: an interrupt delivered at its poll matches the original") {
    // Necesita la imagen del juego (tu ROM descifrada); sin ella (GitHub Actions) se salta.
    {
        const char* directory = std::getenv("KOFXI_DECRYPTED_DIR");
        const std::string path = std::string(directory && *directory ? directory : KOFXI_DEFAULT_DECRYPTED_DIR) +
                                 "/ax3201p01.fmem1.dec";
        if (!std::ifstream(path, std::ios::binary)) {
            MESSAGE("sin la imagen del juego (" << path << "): prueba saltada");
            return;
        }
    }
    const RunResult original = run_send(false);
    const RunResult adapted = run_send(true);

    // The interrupt was really delivered inside both runs, through their own entry poll, and the
    // handler acknowledged the source in both.
    CHECK(original.deliveries >= 1u);
    CHECK(adapted.deliveries >= 1u);
    CHECK(original.ack_seen);
    CHECK(adapted.ack_seen);
    CHECK(original.contract);
    CHECK(adapted.contract);

    CHECK(adapted.ctx.r[0] == original.ctx.r[0]);
    CHECK(adapted.ctx.cycles == original.ctx.cycles);
    CHECK(dream::sh4::read_sr(adapted.ctx) == dream::sh4::read_sr(original.ctx));
    for (unsigned i = 0; i != 16u; ++i)
        if (adapted.ctx.r[i] != original.ctx.r[i])
            FAIL("r" << i << " adapter=" << std::hex << adapted.ctx.r[i] << " original=" << original.ctx.r[i]);
    for (unsigned i = 0; i != 8u; ++i)
        if (adapted.ctx.r_bank[i] != original.ctx.r_bank[i])
            FAIL("r_bank" << i << " adapter=" << std::hex << adapted.ctx.r_bank[i]
                          << " original=" << original.ctx.r_bank[i]);
    unsigned differences = 0u;
    for (std::size_t offset = 0; offset != original.ram.size(); ++offset) {
        if (adapted.ram[offset] == original.ram[offset])
            continue;
        const auto address = static_cast<std::uint32_t>(0x8C000000u + offset);
        if (differences < 8u)
            MESSAGE("RAM 0x" << std::hex << address << ": adapter=" << std::dec
                             << int(adapted.ram[offset]) << " original=" << int(original.ram[offset]));
        ++differences;
    }
    CHECK(differences == 0u);
    CHECK(adapted.trace == original.trace);
}
