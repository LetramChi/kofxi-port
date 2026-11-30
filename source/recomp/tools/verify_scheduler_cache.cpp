// Compare cached scheduler against the pinned, unmodified upstream implementation.
#define sched reference_sched
#include "../../third_party/dream-recomp/runtime/include/dream/runtime/sched/scheduler.h"
#undef sched
#include "dream/runtime/sched/scheduler.h"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <tuple>
#include <vector>

template<class Scheduler> struct World {
    Scheduler scheduler;
    using Event = std::tuple<unsigned, std::uint64_t, std::uint64_t>;
    std::vector<Event> trace;
    std::array<unsigned, 16> budget{};
    bool throw_next = false;
    World() {
        for (unsigned id = 0; id != budget.size(); ++id) {
            scheduler.add(std::to_string(id), [this, id](auto now, auto late) {
                trace.emplace_back(id, now, late);
                if (throw_next) { throw_next = false; throw 17; }
                if (budget[id]) {
                    --budget[id];
                    scheduler.request(id, budget[id] % 5); // includes same-deadline rearm
                    if (budget[id] % 3 == 0) scheduler.cancel((id + 1) % 16);
                    if (budget[id] % 7 == 0) scheduler.request((id + 2) % 16, 2);
                    if (budget[id] % 5 == 0) scheduler.advance_to(now + 1);
                }
            });
        }
    }
};
int main() {
    World<dream::reference_sched::Scheduler> reference;
    World<dream::sched::Scheduler> candidate;
    std::uint64_t random = 0x123456789abcdef0ULL;
    auto next = [&] { random ^= random << 13; random ^= random >> 7; random ^= random << 17; return random; };
    auto check = [&](unsigned step) {
        bool equal = reference.scheduler.now() == candidate.scheduler.now() &&
            reference.scheduler.next_deadline() == candidate.scheduler.next_deadline() &&
            reference.trace == candidate.trace && reference.budget == candidate.budget;
        for (unsigned id = 0; id != 16; ++id)
            equal &= reference.scheduler.deadline(id) == candidate.scheduler.deadline(id) &&
                reference.scheduler.armed(id) == candidate.scheduler.armed(id);
        if (!equal) { std::fprintf(stderr, "FAIL at operation %u\n", step); throw std::runtime_error("scheduler divergence"); }
        reference.trace.clear(); candidate.trace.clear();
    };
    // Explicit ties, cancellation of the minimum, moving it later, and exception unwinding.
    for (unsigned id = 0; id != 16; ++id) {
        reference.scheduler.request(id, 10); candidate.scheduler.request(id, 10);
    }
    reference.scheduler.cancel(0); candidate.scheduler.cancel(0);
    reference.scheduler.request(1, 20); candidate.scheduler.request(1, 20);
    reference.throw_next = candidate.throw_next = true;
    try { reference.scheduler.advance_to(10); } catch (int) {}
    try { candidate.scheduler.advance_to(10); } catch (int) {}
    check(0);
    constexpr unsigned operations = 1000000;
    for (unsigned step = 1; step <= operations; ++step) {
        auto value = next(); unsigned id = (value >> 8) % 16;
        switch (value % 7) {
        case 0: case 1: {
            auto delay = (value >> 16) % 100;
            reference.scheduler.request(id, delay); candidate.scheduler.request(id, delay);
            break;
        }
        case 2: reference.scheduler.cancel(id); candidate.scheduler.cancel(id); break;
        case 3: reference.budget[id] = candidate.budget[id] = (value >> 24) % 12; break;
        default: {
            auto now = reference.scheduler.now();
            auto target = value % 7 == 6 && now > 3 ? now - 3 : now + ((value >> 32) % 30);
            reference.scheduler.advance_to(target); candidate.scheduler.advance_to(target);
        }
        }
        check(step);
    }
    reference.scheduler.advance_to(~std::uint64_t{0} - 1000);
    candidate.scheduler.advance_to(~std::uint64_t{0} - 1000);
    check(operations + 1);
    for (unsigned id = 0; id != 16; ++id) {
        reference.budget[id] = candidate.budget[id] = 0;
        reference.scheduler.request(id, 2000 + id); candidate.scheduler.request(id, 2000 + id);
    }
    reference.scheduler.advance_to(~std::uint64_t{0});
    candidate.scheduler.advance_to(~std::uint64_t{0});
    check(operations + 2);
    std::printf("PASS: %u operations plus wrap boundaries against pinned upstream; deadlines, clock, armed flags, ordered callbacks, rearming, reentry, cancellation, ties and exception resume.\n", operations);
}
