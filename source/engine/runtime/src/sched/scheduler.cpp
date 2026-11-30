#include "dream/runtime/sched/scheduler.h"

#include <utility>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace dream::sched {
namespace {
struct HostEventTiming {
    std::string name;
    std::uint64_t calls = 0, ns = 0;
    explicit HostEventTiming(std::string label) : name(std::move(label)) {}
};
struct HostSchedulerTiming {
    bool enabled = std::getenv("DREAM_HOST_PROFILE") != nullptr;
    unsigned depth = 0;
    HostEventTiming outer{"advance_outermost"};
    std::vector<std::shared_ptr<HostEventTiming>> events;
    ~HostSchedulerTiming() {
        if (!enabled) return;
        auto print = [](const HostEventTiming& value) {
            std::printf("host scheduler timing: %s calls=%llu ms=%.3f\n",
                value.name.c_str(), static_cast<unsigned long long>(value.calls), value.ns / 1e6);
        };
        print(outer);
        for (const auto& event : events) print(*event);
    }
};
HostSchedulerTiming host_timing;
struct HostEventScope {
    HostEventTiming* timing;
    std::chrono::steady_clock::time_point start;
    explicit HostEventScope(HostEventTiming* value) : timing(value) {
        if (timing) start = std::chrono::steady_clock::now();
    }
    ~HostEventScope() {
        if (!timing) return;
        timing->ns += static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - start).count());
        ++timing->calls;
    }
};
struct HostAdvanceScope {
    bool enabled;
    HostEventScope scope;
    HostAdvanceScope() : enabled(host_timing.enabled),
        scope(enabled && host_timing.depth++ == 0 ? &host_timing.outer : nullptr) {}
    ~HostAdvanceScope() { if (enabled) --host_timing.depth; }
};
} // namespace

int Scheduler::add(std::string name, Callback cb) {
    if (host_timing.enabled) {
        auto timing = std::make_shared<HostEventTiming>(name);
        host_timing.events.push_back(timing);
        cb = [callback = std::move(cb), timing](std::uint64_t now, std::uint64_t late) {
            HostEventScope scope(timing.get());
            callback(now, late);
        };
    }
    events_.push_back(Event{std::move(name), std::move(cb), kNever});
    return static_cast<int>(events_.size() - 1);
}

void Scheduler::request(int id, std::uint64_t cycles) {
    auto& e = events_[static_cast<std::size_t>(id)];
    const auto previous = e.deadline;
    e.deadline = cycles == kNever ? kNever : now_ + cycles;
    if (previous == next_deadline_ && e.deadline > previous)
        deadline_dirty_ = true;
    if (e.deadline < next_deadline_)
        next_deadline_ = e.deadline;
}

std::uint64_t Scheduler::next_deadline() const noexcept {
    if (!deadline_dirty_) return next_deadline_;
    std::uint64_t best = kNever;
    for (const auto& e : events_)
        if (e.deadline < best)
            best = e.deadline;
    next_deadline_ = best;
    deadline_dirty_ = false;
    return best;
}

void Scheduler::advance_to(std::uint64_t target) {
    HostAdvanceScope host_scope;
    if (target < next_deadline()) {
        if (target > now_) now_ = target;
        return;
    }
    for (;;) {
        std::size_t idx = events_.size();
        std::uint64_t best = kNever;
        for (std::size_t i = 0; i < events_.size(); ++i) {
            if (events_[i].deadline < best) {
                best = events_[i].deadline;
                idx = i;
            }
        }
        next_deadline_ = best;
        deadline_dirty_ = false;
        if (idx == events_.size() || best > target)
            break;
        const std::uint64_t late = now_ > best ? now_ - best : 0;
        if (now_ < best)
            now_ = best;
        deadline_dirty_ = true;
        events_[idx].deadline = kNever;  // the callback may re-arm
        events_[idx].cb(now_, late);
    }
    if (target > now_)
        now_ = target;
}

}  // namespace dream::sched
