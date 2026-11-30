// Differential check of 0x8C0B4C86 on a captured entry-state RAM image.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("unexpected Sec4 bridge in contact-pair verifier");
}

static std::vector<std::uint8_t> load(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error(std::string("cannot read ") + path);
    return {std::istreambuf_iterator<char>(file), {}};
}

static std::uint32_t run_sh4(dream::mem::DcMemory& memory,
                             std::uint32_t entry_sp,
                             std::uint32_t attack_box,
                             std::uint32_t defense_box,
                             std::uint64_t* cycles) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0B4C86u;
    ctx.pr = 0x8C00F000u;
    ctx.r[15] = entry_sp;
    ctx.r[4] = attack_box;
    ctx.r[5] = defense_box;
    ctx.next_event = ~0ull;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 10000;
    if (dream::devinterp::run(ctx, memory, ctx.pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original SH-4 function did not return");
    *cycles = ctx.cycles;
    return ctx.r[0];
}

static std::uint32_t run_c(dream::mem::DcMemory& memory,
                           std::uint32_t attack_box,
                           std::uint32_t defense_box) {
    hal_mem_set_ram(memory.ram());
    const auto result = uni_record_contact_pair(attack_box, defense_box);
    return result;
}

int main(int argc, char** argv) try {
    if (argc != 2) {
        std::fprintf(stderr, "usage: verify_uni_contact_pair entry.ram\n");
        return 2;
    }
    const auto initial = load(argv[1]);
    if (initial.size() != dream::mem::DcMemory::kRamSize)
        throw std::runtime_error("expected a 16 MiB entry snapshot");
    constexpr std::uint32_t entry_sp = 0x8C00EEFCu;
    constexpr std::uint32_t attack_box = 0x8C197430u;
    constexpr std::uint32_t defense_box = 0x8C199E8Au;
    unsigned passed = 0;
    for (unsigned variant = 0; variant != 8; ++variant) {
        dream::mem::DcMemory original, lifted;
        std::memcpy(original.ram(), initial.data(), initial.size());
        std::memcpy(lifted.ram(), initial.data(), initial.size());
        // Exercise queue availability and both facing bits independently.
        const auto attack_object = original.read32(0x8C35A9A8u);
        const auto defense_object = original.read32(0x8C35A9D8u);
        for (auto* memory : {&original, &lifted}) {
            memory->write8(attack_object + 0x8Cu, (variant & 2u) ? 2u : 0u);
            memory->write8(defense_object + 0x8Cu, (variant & 4u) ? 2u : 0u);
        }
        if (variant & 1u) {
            const auto queue = 0x8C197430u + 72u;
            original.ram()[queue & 0xFFFFFFu] |= 1u;
            lifted.ram()[queue & 0xFFFFFFu] |= 1u;
        }
        std::uint64_t cycles = 0;
        const auto expected = run_sh4(original, entry_sp, attack_box, defense_box, &cycles);
        const auto actual = run_c(lifted, attack_box, defense_box);
        if (expected != actual)
            throw std::runtime_error("return value differs in variant " + std::to_string(variant));
        if (std::getenv("KOFXI_DIAG_CONTACT_CYCLES"))
            std::printf("{\"variant\":%u,\"queue_busy\":%u,\"attacker_facing\":%u,"
                        "\"defender_facing\":%u,\"original_cycles\":%llu}\n",
                        variant, variant & 1u, (variant & 2u) ? 2u : 0u,
                        (variant & 4u) ? 2u : 0u,
                        static_cast<unsigned long long>(cycles));
        // The interpreter writes the original 24-byte caller ABI frame; C
        // locals live on the host stack, so omit exactly that private guest frame.
        const auto stack_begin = static_cast<std::size_t>((entry_sp - 24u) & 0xFFFFFFu);
        const auto stack_end = static_cast<std::size_t>(entry_sp & 0xFFFFFFu);
        for (std::size_t i = 0; i != initial.size(); ++i) {
            if (i >= stack_begin && i < stack_end) continue;
            if (original.ram()[i] != lifted.ram()[i]) {
                char message[160];
                std::snprintf(message, sizeof message,
                              "RAM differs in variant %u at physical 0x%06zx: SH4=%02x C=%02x",
                              variant, i, original.ram()[i], lifted.ram()[i]);
                throw std::runtime_error(message);
            }
        }
        ++passed;
    }
    std::printf("uni_record_contact_pair: PASS (%u captured-state variants; return and 16 MiB RAM equal)\n",
                passed);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_contact_pair: %s\n", error.what());
    return 1;
}
