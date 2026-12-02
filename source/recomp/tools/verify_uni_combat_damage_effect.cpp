// Differentially execute the complete SH-4 damage calculator and its C lift
// from a live 0x8C0A52CA entry snapshot, reconstructing the containing frame.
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
    throw std::runtime_error("unexpected Sec4 bridge in damage-effect verifier");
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

struct DamageArgs {
    std::uint32_t selector, flags, record, receiver_selector;
    std::uint32_t parameter_selector, parameter_flags, record_index, category;
};

static DamageArgs recover_outer_frame(dream::mem::DcMemory& memory,
    std::uint32_t helper_sp, std::uint32_t& entry_sp, std::uint32_t& saved_pr) {
    hal_mem_set_ram(memory.ram());
    // The bucket helper is called with the calculator's frame SP unchanged.
    // 0x8C0A5378 entry SP is 40 bytes above that frame pointer.
    const std::uint32_t frame = helper_sp;
    entry_sp = frame + 40u;
    saved_pr = hal_mem_read32(frame + 36u);
    DamageArgs args{};
    args.selector = hal_mem_read32(frame + 32u);
    args.flags = hal_mem_read16(frame + 30u);
    args.record = hal_mem_read32(frame + 24u);
    args.receiver_selector = hal_mem_read32(frame + 20u);
    args.parameter_selector = hal_mem_read32(entry_sp);
    args.parameter_flags = hal_mem_read32(entry_sp + 4u);
    args.record_index = hal_mem_read32(entry_sp + 8u);
    args.category = hal_mem_read32(entry_sp + 12u);
    return args;
}

static std::uint32_t run_sh4(dream::mem::DcMemory& memory, std::uint32_t entry_sp,
    std::uint32_t pr, std::uint32_t fpscr, const DamageArgs& args,
    std::uint64_t* cycles) {
    dream::sh4::Ctx ctx{};
    ctx.pc = 0x8C0A5378u;
    ctx.pr = pr;
    ctx.fpscr = fpscr;
    ctx.r[15] = entry_sp;
    ctx.r[4] = args.selector;
    ctx.r[5] = args.flags;
    ctx.r[6] = args.record;
    ctx.r[7] = args.receiver_selector;
    ctx.next_event = ~0ull;
    dream::devinterp::Options options;
    options.call_translated = false;
    options.max_instructions = 100000;
    if (dream::devinterp::run(ctx, memory, pr, options) !=
        dream::devinterp::Stop::Returned)
        throw std::runtime_error("original damage-effect calculator did not return");
    *cycles = ctx.cycles;
    return ctx.r[0];
}

static std::uint32_t run_c(dream::mem::DcMemory& memory, const DamageArgs& args, std::uint32_t* cycles) {
    hal_mem_set_ram(memory.ram());
    return static_cast<std::uint32_t>(uni_combat_compute_damage_effect_timed(
        args.selector, args.flags, args.record, args.receiver_selector,
        args.parameter_selector, args.parameter_flags, args.record_index,
        args.category, cycles));
}

static void install_stack_args(dream::mem::DcMemory& memory, std::uint32_t entry_sp,
    const DamageArgs& args) {
    hal_mem_set_ram(memory.ram());
    hal_mem_write32(entry_sp, args.parameter_selector);
    hal_mem_write32(entry_sp + 4u, args.parameter_flags);
    hal_mem_write32(entry_sp + 8u, args.record_index);
    hal_mem_write32(entry_sp + 12u, args.category);
}

static void compare_case(const std::vector<std::uint8_t>& snapshot,
    std::uint32_t entry_sp, std::uint32_t pr, std::uint32_t fpscr,
    const DamageArgs& args, bool override_rng = false, std::uint32_t rng_before = 0u) {
    dream::mem::DcMemory original, lifted;
    std::memcpy(original.ram(), snapshot.data(), snapshot.size());
    std::memcpy(lifted.ram(), snapshot.data(), snapshot.size());
    // The snapshot is taken on entry to the bucket helper, after this one LCG
    // call. Rewind it so both executions start at the calculator's true entry.
    constexpr std::uint32_t inverse_multiplier = 0xEEB9EB65u;
    hal_mem_set_ram(original.ram());
    const std::uint32_t post_rng = hal_mem_read32(0x8C1327ECu);
    const std::uint32_t pre_rng = override_rng
        ? rng_before : (post_rng - 0x3039u) * inverse_multiplier;
    hal_mem_write32(0x8C1327ECu, pre_rng);
    hal_mem_set_ram(lifted.ram());
    hal_mem_write32(0x8C1327ECu, pre_rng);
    install_stack_args(original, entry_sp, args);
    install_stack_args(lifted, entry_sp, args);

    std::uint64_t cycles = 0;
    const auto expected = run_sh4(original, entry_sp, pr, fpscr, args, &cycles);
    std::uint32_t modeled_cycles = 0;
    const auto actual = run_c(lifted, args, &modeled_cycles);
    if (std::getenv("KOFXI_DIAG_DAMAGE_CYCLES") && modeled_cycles != cycles)
        throw std::runtime_error("damage cycle model differs: original=" + std::to_string(cycles) + " model=" + std::to_string(modeled_cycles));
    if (std::getenv("KOFXI_DIAG_DAMAGE_CYCLES"))
        std::printf("{\"selector\":%u,\"flags\":%u,\"receiver_selector\":%u,"
                    "\"parameter_selector\":%u,\"parameter_flags\":%u,"
                    "\"record_index\":%u,\"category\":%u,\"rng_before\":%u,"
                    "\"result\":%u,\"original_cycles\":%llu}\n",
                    args.selector, args.flags, args.receiver_selector,
                    args.parameter_selector, args.parameter_flags, args.record_index,
                    args.category, pre_rng, expected,
                    static_cast<unsigned long long>(cycles));
    if (expected != actual) {
        char message[192];
        std::snprintf(message, sizeof message,
            "r0 differs selector=0x%08x flags=0x%08x category=%u SH4=0x%08x C=0x%08x",
            args.selector, args.flags, args.category, expected, actual);
        throw std::runtime_error(message);
    }

    const auto stack_begin = static_cast<std::size_t>((entry_sp - 0x200u) & 0xFFFFFFu);
    const auto stack_end = static_cast<std::size_t>((entry_sp + 16u) & 0xFFFFFFu);
    for (std::size_t i = 0; i != snapshot.size(); ++i) {
        if (i >= stack_begin && i < stack_end) continue;
        if (original.ram()[i] != lifted.ram()[i]) {
            char message[192];
            std::snprintf(message, sizeof message,
                "external RAM differs selector=0x%08x category=%u at 0x%06zx",
                args.selector, args.category, i);
            throw std::runtime_error(message);
        }
    }
}

int main(int argc, char** argv) try {
    if (argc != 3) {
        std::fprintf(stderr, "usage: verify_uni_combat_damage_effect entry.ram entry.json\n");
        return 2;
    }
    const auto snapshot = load_bytes(argv[1]);
    const auto json = load_text(argv[2]);
    if (snapshot.size() != dream::mem::DcMemory::kRamSize)
        throw std::runtime_error("expected a 16 MiB live entry snapshot");
    const auto helper_sp = json_number(json, "entry_sp");
    const auto fpscr = json_number(json, "fpscr");
    const auto registers = json_registers(json);
    (void)registers; // The containing calculator's callee-saved inputs are in its frame.
    dream::mem::DcMemory frame_memory;
    std::memcpy(frame_memory.ram(), snapshot.data(), snapshot.size());
    std::uint32_t entry_sp = 0, pr = 0;
    const auto captured_args = recover_outer_frame(frame_memory, helper_sp, entry_sp, pr);

    unsigned passed = 0;
    constexpr std::uint32_t categories[] = {0u, 1u, 2u, 3u, 4u, 0xFFu};
    constexpr std::uint32_t scale_bits[] = {1u, 4u, 0x800u, 0x04000000u};
    std::vector<std::uint32_t> parameter_flag_cases;
    for (unsigned combo = 0; combo != 16; ++combo) {
        std::uint32_t flags = 0;
        for (unsigned bit = 0; bit != 4; ++bit)
            if (combo & (1u << bit)) flags |= scale_bits[bit];
        parameter_flag_cases.push_back(flags);
    }
    parameter_flag_cases.insert(parameter_flag_cases.end(),
        {2u, 0x80000000u, 0xFFFFFFFFu});
    constexpr std::uint32_t rng_states[] = {0u, 1u, 0x12345678u, 0xFFFFFFFFu};
    // Exercise every supported scale composition against every field-selection
    // category and RNG state from the captured calculator frame, not just
    // one-variable deltas.
    for (const std::uint32_t category : categories)
        for (const std::uint32_t parameter_flags : parameter_flag_cases) {
            for (const std::uint32_t rng_before : rng_states) {
                auto args = captured_args;
                args.category = category;
                args.parameter_flags = parameter_flags;
                compare_case(snapshot, entry_sp, pr, fpscr, args, true, rng_before);
                ++passed;
            }
        }
    {
        auto args = captured_args;
        args.selector ^= 0x100u; // exercise the opposite byte lane
        compare_case(snapshot, entry_sp, pr, fpscr, args);
        ++passed;
    }
    {
        auto args = captured_args;
        args.receiver_selector |= 0x00100000u; // force the original -1 override branch
        compare_case(snapshot, entry_sp, pr, fpscr, args);
        ++passed;
    }
    std::printf("uni_combat_compute_damage_effect: PASS (%u captured-state cases; return and external RAM equal)\n",
                passed);
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "verify_uni_combat_damage_effect: %s\n", error.what());
    return 1;
}
