// Measure the host cost of the runtime's non-local return: the C++ throw of
// dream::sh4::NonLocalReturn from the runtime's own sh4::nonlocal_return, caught where
// sh4::run_guest catches it. This is a standalone measurement tool; it links dream::runtime
// but never touches the game binary or the recompiled guest, so it cannot change guest state.
//
//   measure_nonlocal_cost [--repetitions R] [--iterations N] [--depth D]...
//
// Reports, per host stack depth, the wall-clock nanoseconds of one normal return and of one
// throw + unwind, plus the marginal cost of the exception. Depth stands in for the number of
// ordinary host frames between the throw site (a translated function) and run_guest's catch.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <type_traits>
#include <vector>

#include "dream/runtime/memory.h"
#include "dream/runtime/sh4/abi.h"

#if defined(_MSC_VER)
#define KOFXI_NOINLINE __declspec(noinline)
#else
#define KOFXI_NOINLINE __attribute__((noinline))
#endif

namespace {

using dream::BareMemory;
using dream::Memory;
using dream::sh4::Ctx;
using dream::sh4::NonLocalReturn;
using Clock = std::chrono::steady_clock;

// The throw target the measured runtime uses: the resumed task's SPC (see system.cpp on_rte).
constexpr std::uint32_t kThrowPc = 0x8c03c6d4u;

std::uint32_t g_sink = 0;

// A chain of ordinary host frames. Each frame returns a value so the compiler cannot turn the
// recursion into a loop, which would collapse the unwinding distance the throw has to walk.
KOFXI_NOINLINE int normal_depth(Ctx& c, Memory& m, int remaining) {
    if (remaining <= 0)
        return static_cast<int>(c.pc);
    const int below = normal_depth(c, m, remaining - 1);
    return below + 1;
}

KOFXI_NOINLINE int throw_depth(Ctx& c, Memory& m, int remaining) {
    if (remaining <= 0)
        dream::sh4::nonlocal_return(c, m, kThrowPc);  // [[noreturn]]: throws NonLocalReturn
    const int below = throw_depth(c, m, remaining - 1);
    return below + 1;
}

struct Result {
    double normal_ns;
    double throw_ns;
};

Result measure_once(int depth, std::uint64_t iterations) {
    Ctx c{};
    BareMemory memory;
    Result r{0.0, 0.0};

    // The throw cost grows with depth, so divide the sample count by the depth to keep every
    // sample about equally long instead of letting the deepest one dominate the run.
    const std::uint64_t divisor = depth > 1 ? static_cast<std::uint64_t>(depth) : 1u;
    std::uint64_t per_depth = iterations / divisor;
    if (per_depth < 1000)
        per_depth = 1000;

    // Normal return: the baseline call-chain cost with no exception.
    const auto n0 = Clock::now();
    for (std::uint64_t i = 0; i < per_depth; ++i)
        g_sink += static_cast<std::uint32_t>(normal_depth(c, memory, depth));
    const auto n1 = Clock::now();
    r.normal_ns = std::chrono::duration<double, std::nano>(n1 - n0).count() /
                  static_cast<double>(per_depth);

    // Throw + unwind, caught exactly as run_guest_impl catches it.
    const auto t0 = Clock::now();
    for (std::uint64_t i = 0; i < per_depth; ++i) {
        try {
            g_sink += static_cast<std::uint32_t>(throw_depth(c, memory, depth));
        } catch (const NonLocalReturn& n) {
            g_sink += n.pc;
        }
    }
    const auto t1 = Clock::now();
    r.throw_ns = std::chrono::duration<double, std::nano>(t1 - t0).count() /
                 static_cast<double>(per_depth);
    return r;
}

double median(std::vector<double> values) {
    for (std::size_t i = 0; i < values.size(); ++i)
        for (std::size_t j = i + 1; j < values.size(); ++j)
            if (values[j] < values[i]) {
                const double tmp = values[i];
                values[i] = values[j];
                values[j] = tmp;
            }
    const std::size_t mid = values.size() / 2;
    return values.size() % 2 ? values[mid] : (values[mid - 1] + values[mid]) / 2.0;
}

}  // namespace

int main(int argc, char** argv) {
    std::uint64_t iterations = 200'000;
    int repetitions = 5;
    std::vector<int> depths{0, 1, 8, 32, 128, 512};

    for (int i = 1; i < argc; ++i) {
        const auto expect = [&](const char* flag) -> const char* {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "%s needs a value\n", flag);
                std::exit(2);
            }
            return argv[++i];
        };
        if (std::strcmp(argv[i], "--iterations") == 0)
            iterations = std::strtoull(expect("--iterations"), nullptr, 10);
        else if (std::strcmp(argv[i], "--repetitions") == 0)
            repetitions = std::atoi(expect("--repetitions"));
        else if (std::strcmp(argv[i], "--depth") == 0)
            depths = {std::atoi(expect("--depth"))};
        else {
            std::fprintf(stderr, "unknown argument %s\n", argv[i]);
            return 2;
        }
    }
    if (iterations == 0 || repetitions <= 0 || depths.empty()) {
        std::fprintf(stderr, "iterations, repetitions and depths must be positive\n");
        return 2;
    }

#if defined(_MSC_VER)
    std::printf("compiler: MSVC %d (toolset %u)\n", static_cast<int>(_MSC_VER),
                static_cast<unsigned>(_MSC_FULL_VER));
#else
    std::printf("compiler: non-MSVC %s\n", __VERSION__);
#endif
    std::printf("type NonLocalReturn: %zu bytes, trivially destructible: %d\n",
                sizeof(NonLocalReturn), static_cast<int>(std::is_trivially_destructible_v<NonLocalReturn>));
    std::printf("base iterations per sample: %llu (divided by depth), repetitions: %d\n",
                static_cast<unsigned long long>(iterations), repetitions);
    std::printf("%-8s %12s %12s %12s\n", "depth", "normal_ns", "throw_ns", "marginal_ns");

    for (const int depth : depths) {
        std::vector<double> normals;
        std::vector<double> throws;
        for (int r = 0; r < repetitions + 1; ++r) {
            const Result sample = measure_once(depth, iterations);
            if (r == 0)
                continue;  // first pass warms the branch predictors and the unwind tables
            normals.push_back(sample.normal_ns);
            throws.push_back(sample.throw_ns);
        }
        const double n = median(normals);
        const double t = median(throws);
        std::printf("%-8d %12.2f %12.2f %12.2f\n", depth, n, t, t - n);
    }
    std::printf("sink %u\n", g_sink);
    return 0;
}
