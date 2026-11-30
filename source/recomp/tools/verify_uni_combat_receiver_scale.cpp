// Compare the original SH-4 receiver scale helper with its C recovery from a
// captured live entry state. The guest returns its float value in FR0.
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
    throw std::runtime_error("unexpected Sec4 bridge in receiver-scale verifier");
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

static float run_sh4(dream::mem::DcMemory& memory, std::uint32_t sp,
    std::uint32_t pr, std::uint32_t fpscr, const std::vector<std::uint32_t>& regs) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0A522Cu;
    ctx.pr = pr;
    ctx.r[15] = sp;
    ctx.r[4] = regs[4]; ctx.r[5] = regs[5]; ctx.r[6] = regs[6];
    ctx.fpscr = fpscr;
    ctx.next_event = ~0ull;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 100000;
    if (dream::devinterp::run(ctx, memory, pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original receiver-scale helper did not return");
    if (std::getenv("KOFXI_DIAG_COMBAT_SCALE_CYCLES")) {
        hal_mem_set_ram(memory.ram());
        const auto modeled = uni_combat_receiver_scale_cycles(regs[4], regs[5], regs[6]);
        if (modeled != ctx.cycles)
            throw std::runtime_error("scale cycle model differs: original=" +
                std::to_string(ctx.cycles) + " model=" + std::to_string(modeled));
        std::printf("{\"helper\":\"receiver_scale\",\"selector\":%u,"
                    "\"original_cycles\":%llu,\"modeled_cycles\":%u}\n",
                    regs[4], static_cast<unsigned long long>(ctx.cycles), modeled);
    }
    return ctx.fr[0];
}

static float run_c(dream::mem::DcMemory& memory, const std::vector<std::uint32_t>& regs) {
    hal_mem_set_ram(memory.ram());
    return uni_combat_receiver_scale(regs[4], regs[5], regs[6]);
}

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: verify_uni_combat_receiver_scale entry.ram entry.json\n");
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
    for (std::uint32_t class_index = 0; class_index != 4; ++class_index) {
        auto args = captured;
        args[4] = (selector & ~0x0Cu) | (class_index << 2);
        for (std::uint32_t parameter_selector = 0; parameter_selector != 4; ++parameter_selector) {
            args[5] = parameter_selector;
            for (std::uint32_t record_index = 0; record_index != 4; ++record_index) {
                args[6] = record_index;
                dream::mem::DcMemory original, lifted;
                std::memcpy(original.ram(), snapshot.data(), snapshot.size());
                std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
                const auto expected = run_sh4(original, sp, pr, fpscr, args);
                const auto actual = run_c(lifted, args);
                if (bits(expected) != bits(actual)) {
                    char message[192];
                    std::snprintf(message, sizeof message,
                        "FR0 differs selector=0x%08x parameter_selector=%u record=%u SH4=0x%08x C=0x%08x",
                        args[4], parameter_selector, record_index, bits(expected), bits(actual));
                    throw std::runtime_error(message);
                }
                const auto stack_begin = static_cast<std::size_t>((sp - 0x100u) & 0xFFFFFFu);
                const auto stack_end = static_cast<std::size_t>(sp & 0xFFFFFFu);
                for (std::size_t i = 0; i != snapshot.size(); ++i) {
                    if (i >= stack_begin && i < stack_end) continue;
                    if (original.ram()[i] != lifted.ram()[i]) {
                        char message[192];
                        std::snprintf(message, sizeof message,
                            "RAM differs selector=0x%08x parameter_selector=%u record=%u at 0x%06zx",
                            args[4], parameter_selector, record_index, i);
                        throw std::runtime_error(message);
                    }
                }
                ++passed;
            }
        }
    }
    std::printf("uni_combat_receiver_scale: PASS (%u captured-state class/parameter-selector/record cases; FR0 bits and external RAM equal)\n",
                passed);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_combat_receiver_scale: %s\n", error.what());
    return 1;
}
