#include "host_sampler.h"
#include <cstdlib>
#include <cstdio>

#if defined(_WIN32) && defined(_M_X64)
#include <windows.h>
#include <atomic>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Sample { std::uint64_t microseconds, frame, rip; };
struct FrameTime { std::uint64_t frame, cycles, nanoseconds; };
struct Sampler {
    std::atomic<bool> stopping{false};
    std::atomic<std::uint64_t> frame{0};
    std::thread worker;
    HANDLE main_thread = nullptr;
    std::string output;
    std::vector<Sample> samples;
    std::string frame_output;
    std::vector<FrameTime> frame_times;
    std::chrono::steady_clock::time_point frame_started;
    std::uint64_t errors = 0;
    bool high_resolution_timer = false;
    ~Sampler() {
        stopping.store(true);
        if (worker.joinable()) worker.join();
        if (main_thread) CloseHandle(main_thread);
    }
} sampler;

void csv_string(FILE* file, const char* value) {
    std::fputc('"', file);
    for (; *value; ++value) {
        if (*value == '"') std::fputc('"', file);
        std::fputc(*value, file);
    }
    std::fputc('"', file);
}
}

void kofxi_host_sample_start() {
    if (const char* frames = std::getenv("KOFXI_HOST_FRAME_TIMES"); frames && *frames) {
        sampler.frame_output = frames;
        sampler.frame_times.reserve(8192);
        sampler.frame_started = std::chrono::steady_clock::now();
    }
    const char* path = std::getenv("KOFXI_HOST_SAMPLES");
    if (!path || !*path) return;
    sampler.output = path;
    sampler.samples.reserve(250000); // all allocation happens before suspending the guest
    sampler.main_thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT,
                                     FALSE, GetCurrentThreadId());
    if (!sampler.main_thread) {
        std::fprintf(stderr, "host sampler: OpenThread failed: %lu\n", GetLastError());
        return;
    }
    sampler.worker = std::thread([] {
        HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr,
            CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        sampler.high_resolution_timer = timer != nullptr;
        const auto start = std::chrono::steady_clock::now();
        std::uint32_t random = 0x6d2b79f5u;
        while (!sampler.stopping.load(std::memory_order_acquire) && sampler.samples.size() < 250000) {
            random ^= random << 13; random ^= random >> 17; random ^= random << 5;
            const auto delay_us = 2000u + random % 2001u;
            if (timer) {
                LARGE_INTEGER due;
                due.QuadPart = -static_cast<LONGLONG>(delay_us) * 10;
                if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
                    WaitForSingleObject(timer, INFINITE);
                else std::this_thread::sleep_for(std::chrono::microseconds(delay_us));
            } else std::this_thread::sleep_for(std::chrono::microseconds(delay_us));
            if (sampler.stopping.load(std::memory_order_acquire)) break;
            CONTEXT context{};
            context.ContextFlags = CONTEXT_CONTROL;
            bool captured = false;
            std::uint64_t frame = 0;
            // Do not allocate, format, lock or inspect guest data while the main thread is paused.
            if (SuspendThread(sampler.main_thread) != DWORD(-1)) {
                captured = GetThreadContext(sampler.main_thread, &context) != FALSE;
                frame = sampler.frame.load(std::memory_order_acquire);
                if (ResumeThread(sampler.main_thread) == DWORD(-1)) {
                    // An unbalanced suspension must never be silently left in a playable process.
                    TerminateProcess(GetCurrentProcess(), 3);
                }
            }
            if (!captured) { ++sampler.errors; continue; }
            auto us = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - start).count();
            sampler.samples.push_back({static_cast<std::uint64_t>(us),
                frame, context.Rip});
        }
        if (timer) CloseHandle(timer);
    });
}

void kofxi_host_sample_frame(std::uint64_t frame) {
    // One atomic store per frame, outside instruction and memory-access hot paths.
    sampler.frame.store(frame, std::memory_order_release);
}

void kofxi_host_frame_time(std::uint64_t frame, std::uint64_t cycles) {
    if (sampler.frame_output.empty() || sampler.frame_times.size() >= 1000001) return;
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - sampler.frame_started).count();
    sampler.frame_times.push_back({frame, cycles, static_cast<std::uint64_t>(elapsed)});
}

void kofxi_host_sample_stop() {
    if (sampler.worker.joinable()) {
        sampler.stopping.store(true, std::memory_order_release);
        sampler.worker.join();
    }
    if (!sampler.frame_output.empty()) {
        std::FILE* file = std::fopen(sampler.frame_output.c_str(), "w");
        if (file) {
            std::fprintf(file, "frame,cycles,host_nanoseconds\n");
            for (const auto& time : sampler.frame_times)
                std::fprintf(file, "%llu,%llu,%llu\n",
                    static_cast<unsigned long long>(time.frame),
                    static_cast<unsigned long long>(time.cycles),
                    static_cast<unsigned long long>(time.nanoseconds));
            const bool failed = std::ferror(file) != 0;
            const bool close_failed = std::fclose(file) != 0;
            std::printf("host frame times: frames=%zu write_error=%u output=%s\n",
                sampler.frame_times.size(), failed || close_failed ? 1u : 0u, sampler.frame_output.c_str());
        } else std::fprintf(stderr, "host frame times: cannot write %s\n", sampler.frame_output.c_str());
    }
    if (sampler.output.empty() || sampler.samples.empty()) return;
    std::FILE* file = std::fopen(sampler.output.c_str(), "w");
    if (!file) {
        std::fprintf(stderr, "host sampler: cannot write %s\n", sampler.output.c_str());
        return;
    }
    std::fprintf(file, "microseconds,frame,rip,module_base,module\n");
    for (const auto& sample : sampler.samples) {
        HMODULE module = nullptr;
        char path[32768]{};
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                              GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                              reinterpret_cast<LPCSTR>(sample.rip), &module))
            GetModuleFileNameA(module, path, sizeof(path));
        std::fprintf(file, "%llu,%llu,%llx,%llx,",
            static_cast<unsigned long long>(sample.microseconds),
            static_cast<unsigned long long>(sample.frame),
            static_cast<unsigned long long>(sample.rip),
            static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(module)));
        csv_string(file, path);
        std::fputc('\n', file);
    }
    std::fclose(file);
    std::printf("host sampler: samples=%zu errors=%llu high_resolution_timer=%u output=%s\n",
        sampler.samples.size(), static_cast<unsigned long long>(sampler.errors),
        sampler.high_resolution_timer ? 1u : 0u, sampler.output.c_str());
}
#else
// El muestreo de PC es especifico de Windows x64 (suspende el hilo y lee RIP). El tiempo
// por frame no necesita nada de eso: es un reloj y un CSV, y sirve igual en macOS/Linux
// para ver p99 y para saber en que frame se cae el ritmo.
#include <chrono>
#include <string>
#include <vector>
namespace {
struct FrameTime {
    std::uint64_t frame, cycles, nanoseconds;
};
struct FrameTimes {
    std::string output;
    std::vector<FrameTime> frames;
    std::chrono::steady_clock::time_point started;
} frame_times;
}  // namespace

void kofxi_host_sample_start() {
    if (const char* path = std::getenv("KOFXI_HOST_FRAME_TIMES"); path && *path) {
        frame_times.output = path;
        frame_times.frames.reserve(8192);
        frame_times.started = std::chrono::steady_clock::now();
    }
    if (std::getenv("KOFXI_HOST_SAMPLES"))
        std::fprintf(stderr,
                     "host sampler: PC sampling is Windows x64 only; "
                     "KOFXI_HOST_FRAME_TIMES still records per-frame times here\n");
}

void kofxi_host_sample_frame(std::uint64_t) {}

void kofxi_host_frame_time(std::uint64_t frame, std::uint64_t cycles) {
    if (frame_times.output.empty() || frame_times.frames.size() >= 1000001)
        return;
    auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - frame_times.started).count();
    frame_times.frames.push_back({frame, cycles, static_cast<std::uint64_t>(elapsed)});
}

void kofxi_host_sample_stop() {
    if (frame_times.output.empty())
        return;
    std::FILE* file = std::fopen(frame_times.output.c_str(), "w");
    if (!file) {
        std::fprintf(stderr, "host frame times: cannot write %s\n", frame_times.output.c_str());
        return;
    }
    std::fprintf(file, "frame,cycles,host_nanoseconds\n");
    for (const auto& time : frame_times.frames)
        std::fprintf(file, "%llu,%llu,%llu\n",
                     static_cast<unsigned long long>(time.frame),
                     static_cast<unsigned long long>(time.cycles),
                     static_cast<unsigned long long>(time.nanoseconds));
    const bool failed = std::ferror(file) != 0;
    const bool close_failed = std::fclose(file) != 0;
    std::printf("host frame times: frames=%zu write_error=%u output=%s\n",
                frame_times.frames.size(), failed || close_failed ? 1u : 0u,
                frame_times.output.c_str());
}
#endif
