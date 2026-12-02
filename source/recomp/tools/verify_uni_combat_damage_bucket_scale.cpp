// Compare the original SH-4 receiver bucket selector with its C recovery from
// a captured live entry state. The guest returns its multiplier in FR0.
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
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("unexpected Sec4 bridge in bucket-scale verifier");
}

static std::vector<std::uint8_t> load_bytes(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error(std::string("cannot read ") + path);
    return {std::istreambuf_iterator<char>(file), {}};
}

static std::string load_text(const char* path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error(std::string("cannot read ") + path);
    return {std::istreambuf_iterator<char>(file), {}};
}

static std::uint32_t json_number(const std::string& json, const char* key) {
    const std::regex pattern(std::string("\\\"") + key + "\\\"\\s*:\\s*(\\d+)");
    std::smatch match;
    if (!std::regex_search(json, match, pattern))
        throw std::runtime_error(std::string("missing JSON number: ") + key);
    return static_cast<std::uint32_t>(std::stoul(match[1].str()));
}

static std::vector<std::uint32_t> json_registers(const std::string& json) {
    const auto key = json.find("\"r\"");
    const auto begin = key == std::string::npos ? key : json.find('[', key);
    const auto end = begin == std::string::npos ? begin : json.find(']', begin);
    if (end == std::string::npos) throw std::runtime_error("missing context.r array");
    const auto text = json.substr(begin + 1, end - begin - 1);
    const std::regex number("\\d+");
    std::vector<std::uint32_t> values;
    for (auto it = std::sregex_iterator(text.begin(), text.end(), number);
         it != std::sregex_iterator(); ++it)
        values.push_back(static_cast<std::uint32_t>(std::stoul((*it)[0].str())));
    if (values.size() != 16) throw std::runtime_error("context.r must have 16 registers");
    return values;
}

static std::uint32_t bits(float value) {
    std::uint32_t result;
    std::memcpy(&result, &value, sizeof result);
    return result;
}

static void write_float(dream::mem::DcMemory& memory, std::uint32_t address,
    float value) {
    std::uint32_t raw;
    std::memcpy(&raw, &value, sizeof raw);
    hal_mem_set_ram(memory.ram());
    hal_mem_write32(address, raw);
}

static float run_sh4(dream::mem::DcMemory& memory, std::uint32_t sp,
    std::uint32_t pr, std::uint32_t fpscr, const std::vector<std::uint32_t>& regs) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0A52CAu;
    ctx.pr = pr;
    ctx.r[15] = sp;
    ctx.r[4] = regs[4];
    ctx.fpscr = fpscr;
    ctx.next_event = ~0ull;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 100000;
    if (dream::devinterp::run(ctx, memory, pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original damage-bucket helper did not return");
    if (std::getenv("KOFXI_DIAG_COMBAT_SCALE_CYCLES")) {
        hal_mem_set_ram(memory.ram());
        const auto modeled = uni_combat_damage_bucket_scale_cycles(regs[4]);
        if (modeled != ctx.cycles)
            throw std::runtime_error("scale cycle model differs: original=" +
                std::to_string(ctx.cycles) + " model=" + std::to_string(modeled));
        std::printf("{\"helper\":\"damage_bucket_scale\",\"selector\":%u,"
                    "\"original_cycles\":%llu,\"modeled_cycles\":%u}\n",
                    regs[4], static_cast<unsigned long long>(ctx.cycles), modeled);
    }
    return ctx.fr[0];
}

static float run_c(dream::mem::DcMemory& memory, std::uint32_t selector) {
    hal_mem_set_ram(memory.ram());
    return uni_combat_damage_bucket_scale(selector);
}

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: verify_uni_combat_damage_bucket_scale entry.ram entry.json\n");
        return 2;
    }
    const auto snapshot = load_bytes(argv[1]);
    const auto json = load_text(argv[2]);
    if (snapshot.size() != dream::mem::DcMemory::kRamSize)
        throw std::runtime_error("expected a 16 MiB entry snapshot");
    const auto captured = json_registers(json);
    const auto sp = json_number(json, "entry_sp");
    const auto pr = json_number(json, "pr");
    const auto fpscr = json_number(json, "fpscr");
    const auto selector = captured[4];
    unsigned passed = 0;
    unsigned boundary_passed = 0;
    for (std::uint32_t row = 0; row != 4; ++row) {
        for (std::uint32_t group = 0; group != 4; ++group) {
            const auto trial_selector = (selector & ~0x3Cu) | (row << 2) | (group << 4);
            dream::mem::DcMemory original, lifted;
            std::memcpy(original.ram(), snapshot.data(), snapshot.size());
            std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
            const auto expected = run_sh4(original, sp, pr, fpscr,
                [&] { auto r = captured; r[4] = trial_selector; return r; }());
            const auto actual = run_c(lifted, trial_selector);
            if (bits(expected) != bits(actual)) {
                const auto frame_sp = (sp - 52u) & 0xFFFFFFu;
                float threshold = 0.0f;
                std::uint32_t table[6]{};
                std::memcpy(&threshold, original.ram() + frame_sp + 28u, sizeof threshold);
                std::memcpy(table, original.ram() + frame_sp + 4u, sizeof table);
                char message[192];
                std::snprintf(message, sizeof message,
                    "FR0 differs selector=0x%08x SH4=0x%08x C=0x%08x threshold=%g tbl=%08x,%08x,%08x",
                    trial_selector, bits(expected), bits(actual), threshold,
                    table[0], table[2], table[4]);
                throw std::runtime_error(message);
            }
            const auto stack_begin = static_cast<std::size_t>((sp - 0x100u) & 0xFFFFFFu);
            const auto stack_end = static_cast<std::size_t>(sp & 0xFFFFFFu);
            for (std::size_t i = 0; i != snapshot.size(); ++i) {
                if (i >= stack_begin && i < stack_end) continue;
                if (original.ram()[i] != lifted.ram()[i]) {
                    char message[160];
                    std::snprintf(message, sizeof message,
                        "RAM differs selector=0x%08x at 0x%06zx", trial_selector, i);
                    throw std::runtime_error(message);
                }
            }
            ++passed;
        }
    }
    // Exercise both sides of all three breakpoints, including the exact
    // integer source values nearest each float threshold. Also replace the
    // runtime table so the comparison proves this is a data-driven lookup.
    struct BucketTable { float points[3]; float scales[3]; };
    const BucketTable tables[] = {
        {{40.0f, 15.0f, 0.0f}, {1.25f, 0.75f, 0.5f}},
        {{25.0f, 5.0f, -10.0f}, {1.5f, 0.625f, 0.25f}},
    };
    const std::int16_t source_values[] = {-12, -11, -1, 0, 1, 5, 6,
        16, 17, 28, 29, 44, 45};
    for (const auto& table : tables) {
        for (std::uint32_t row = 0; row != 4; ++row) {
            for (std::uint32_t group = 0; group != 4; ++group) {
                const auto trial_selector =
                    (selector & ~0x3Cu) | (row << 2) | (group << 4);
                const std::uint32_t mapped_address = 0x8C27CCA0u +
                    row * 0x1F8u + group * 32u + 8u;
                for (const auto source_value : source_values) {
                    dream::mem::DcMemory original, lifted;
                    std::memcpy(original.ram(), snapshot.data(), snapshot.size());
                    std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
                    for (auto* memory : {&original, &lifted}) {
                        hal_mem_set_ram(memory->ram());
                        hal_mem_write16(mapped_address,
                            static_cast<std::uint16_t>(source_value));
                        for (std::uint32_t bucket = 0; bucket != 3; ++bucket) {
                            write_float(*memory, 0x8C111494u + bucket * 8u,
                                table.points[bucket]);
                            write_float(*memory, 0x8C111498u + bucket * 8u,
                                table.scales[bucket]);
                        }
                    }
                    auto regs = captured;
                    regs[4] = trial_selector;
                    const auto expected = run_sh4(original, sp, pr, fpscr, regs);
                    const auto actual = run_c(lifted, trial_selector);
                    if (bits(expected) != bits(actual)) {
                        char message[192];
                        std::snprintf(message, sizeof message,
                            "boundary FR0 differs source=%d selector=0x%08x SH4=0x%08x C=0x%08x",
                            static_cast<int>(source_value), trial_selector,
                            bits(expected), bits(actual));
                        throw std::runtime_error(message);
                    }
                    const auto stack_begin =
                        static_cast<std::size_t>((sp - 0x100u) & 0xFFFFFFu);
                    const auto stack_end = static_cast<std::size_t>(sp & 0xFFFFFFu);
                    for (std::size_t i = 0; i != snapshot.size(); ++i) {
                        if (i >= stack_begin && i < stack_end) continue;
                        if (original.ram()[i] != lifted.ram()[i])
                            throw std::runtime_error(
                                "boundary case external RAM differs from SH-4");
                    }
                    ++boundary_passed;
                }
            }
        }
    }
    std::printf("uni_combat_damage_bucket_scale: PASS (%u captured-state selector cases; FR0 bits and external RAM equal)\n",
                passed);
    std::printf("uni_combat_damage_bucket_scale: PASS (%u runtime-table boundary cases; FR0 bits and external RAM equal)\n",
                boundary_passed);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_combat_damage_bucket_scale: %s\n", error.what());
    return 1;
}
