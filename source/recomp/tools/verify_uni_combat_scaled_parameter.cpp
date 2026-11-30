// Compare the original SH-4 helper 0x8C0A500C with its C recovery from a live
// entry snapshot, including its selected record and descriptor flags.
#include "dream/runtime/devinterp/interpreter.h"
#include "dream/runtime/mem/dc_memory.h"
extern "C" {
#include "hal_mem.h"
#include "uni.h"
}
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" std::uint32_t uni_extern_8c079a54(std::uint32_t) {
    throw std::runtime_error("unexpected Sec4 bridge in scaled-parameter verifier");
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

static std::uint32_t run_sh4(dream::mem::DcMemory& memory,
    std::uint32_t sp, std::uint32_t pr, const std::vector<std::uint32_t>& regs) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0A500Cu;
    ctx.pr = pr;
    ctx.r[15] = sp;
    ctx.r[4] = regs[4]; ctx.r[5] = regs[5];
    ctx.r[6] = regs[6]; ctx.r[7] = regs[7];
    ctx.next_event = ~0ull;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 100000;
    if (dream::devinterp::run(ctx, memory, pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original SH-4 helper did not return");
    return ctx.r[0];
}

static std::uint32_t run_c(dream::mem::DcMemory& memory,
    const std::vector<std::uint32_t>& regs) {
    hal_mem_set_ram(memory.ram());
    return uni_combat_scaled_parameter(regs[4], regs[5], regs[6], regs[7]);
}

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: verify_uni_combat_scaled_parameter entry.ram entry.json\n");
        return 2;
    }
    const auto snapshot = load_bytes(argv[1]);
    const auto json = load_text(argv[2]);
    if (snapshot.size() != dream::mem::DcMemory::kRamSize)
        throw std::runtime_error("expected a 16 MiB entry snapshot");
    const auto regs = json_registers(json);
    const auto sp = json_number(json, "entry_sp");
    const auto pr = json_number(json, "pr");
    constexpr std::uint32_t scale_bits[] = {1u, 4u, 0x800u, 0x04000000u};
    std::vector<std::uint32_t> flag_cases;
    for (unsigned combo = 0; combo != 16; ++combo) {
        std::uint32_t flags = 0;
        for (unsigned bit = 0; bit != 4; ++bit)
            if (combo & (1u << bit)) flags |= scale_bits[bit];
        flag_cases.push_back(flags);
    }
    flag_cases.insert(flag_cases.end(), {2u, 0x80000000u, 0xFFFFFFFFu});
    flag_cases.insert(flag_cases.end(), {2u, 0x80000000u});
    constexpr std::uint32_t categories[] = {0u, 1u, 2u, 3u, 4u, 255u};
    unsigned passed = 0;
    std::uint32_t captured_result = 0;
    std::vector<std::string> failures;
    for (std::uint32_t category : categories) for (std::uint32_t flags : flag_cases) {
        auto args = regs;
        args[5] = flags;
        args[7] = category;
        dream::mem::DcMemory original, lifted;
        std::memcpy(original.ram(), snapshot.data(), snapshot.size());
        std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
        const auto expected = run_sh4(original, sp, pr, args);
        const auto actual = run_c(lifted, args);
        if (expected != actual) {
            failures.push_back("r0 differs for flags=" + std::to_string(flags) +
                " category=" + std::to_string(category) + ": SH4=" +
                std::to_string(expected) + " C=" + std::to_string(actual));
        }
        if (std::memcmp(original.ram(), lifted.ram(), snapshot.size()) != 0) {
            // The guest call tree's saved PR, local frames and nested reader
            // frames are private; C locals live on the host stack.
            const auto stack_begin = static_cast<std::size_t>((sp - 0x100u) & 0xFFFFFFu);
            const auto stack_end = static_cast<std::size_t>(sp & 0xFFFFFFu);
            for (std::size_t i = 0; i != snapshot.size(); ++i) {
                if (i >= stack_begin && i < stack_end) continue;
                if (original.ram()[i] != lifted.ram()[i]) {
                    char message[192];
                    std::snprintf(message, sizeof message,
                        "RAM differs for flags=0x%08x category=%u at 0x%06zx: SH4=%02x C=%02x",
                        flags, category, i, original.ram()[i], lifted.ram()[i]);
                    failures.emplace_back(message);
                    break;
                }
            }
        }
        if (passed == 0) captured_result = expected;
        ++passed;
    }
    if (!failures.empty()) {
        for (const auto& failure : failures)
            std::fprintf(stderr, "verify_uni_combat_scaled_parameter: %s\n",
                         failure.c_str());
        return 1;
    }
    std::printf("uni_combat_scaled_parameter: PASS (%u flag/category cases; captured r0=%u; return and external RAM equal)\n",
                passed, captured_result);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_combat_scaled_parameter: %s\n", error.what());
    return 1;
}
