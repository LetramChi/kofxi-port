#include "dream/runtime/mem/dc_memory.h"
#include <array>
#include <cstdio>

struct Device final : dream::mem::MmioHandler {
    unsigned reads = 0;
    std::uint32_t read(std::uint32_t, unsigned) override {
        ++reads;
        return 0x12345678u;
    }
    void write(std::uint32_t, std::uint32_t, unsigned) override {}
};

int main() {
    dream::mem::DcMemory memory;
    Device device;
    memory.set_fast_main_ram(memory.ram());
    unsigned cases = 0;
    for (std::uint32_t base : {0x0c000000u, 0x0d000000u, 0x0e000000u, 0x0f000000u,
                              0x8c000000u, 0x8d000000u, 0x8e000000u, 0x8f000000u,
                              0xac000000u, 0xad000000u, 0xae000000u, 0xaf000000u,
                              0xcc000000u, 0xcd000000u, 0xce000000u, 0xcf000000u,
                              0xec000000u, 0xed000000u, 0xee000000u, 0xef000000u,
                              0xfc000000u, 0xfd000000u, 0xfe000000u, 0xff000000u}) {
        const bool p4 = (base & 0xe0000000u) == 0xe0000000u;
        if (p4) memory.map_p4(base, base + 0x1000u, &device);
        memory.write64(0x8c000080u, 0xdeadbeefcafebabeull);
        const auto address = base + 0x80u;
        auto check = [&](auto slow, auto fast, unsigned width) {
            ++cases;
            if (slow != fast) {
                std::fprintf(stderr, "FAIL address=%08x width=%u slow=%llx fast=%llx\n",
                             address, width, static_cast<unsigned long long>(slow),
                             static_cast<unsigned long long>(fast));
                return false;
            }
            return true;
        };
        if (!check(memory.read8(address), memory.read8_fast(address), 8) ||
            !check(memory.read16(address), memory.read16_fast(address), 16) ||
            !check(memory.read32(address), memory.read32_fast(address), 32) ||
            !check(memory.read64(address), memory.read64_fast(address), 64)) return 1;
    }
    // Eight P4 regions, two reads of each width; read64 dispatches two u32 reads.
    if (device.reads != 80u) return 2;
    std::printf("PASS: %u cases, 16 RAM aliases and 8 P4 regions, four widths; 80 device reads\n", cases);
}
