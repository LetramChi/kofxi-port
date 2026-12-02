// A diagnostic SQ observer must not replace, duplicate, or modify delivery.
#include "dream/runtime/mem/dc_memory.h"
#include <cstdio>
#include <stdexcept>

int main() {
    dream::mem::DcMemory memory;
    unsigned observed = 0;
    memory.set_qacr(0, 0x0C);
    memory.on_sq_flush = [&](std::uint32_t address, std::uint32_t dest,
                             const std::uint32_t* words) {
        if (address != 0xE0000000u || dest != 0x0C000000u || words[3] != 0xFFFFFFFFu)
            throw std::runtime_error("incorrect SQ trace");
        ++observed;
    };
    for (unsigned i = 0; i < 8; ++i) memory.sq_write32(0xE0000000u + i * 4, i == 3 ? ~0u : i);
    memory.sq_flush(0xE0000000u);
    if (observed != 1 || memory.read32(0x8C00000Cu) != 0xFFFFFFFFu)
        throw std::runtime_error("observer changed delivery");
    memory.on_sq_flush = {};
    memory.sq_write32(0xE000000Cu, 42);
    memory.sq_flush(0xE0000000u);
    if (observed != 1 || memory.read32(0x8C00000Cu) != 42)
        throw std::runtime_error("disabled observer changed delivery");
    struct Device : dream::mem::MmioHandler {
        unsigned bursts = 0;
        std::uint32_t read(std::uint32_t, unsigned) override { return 0; }
        void write(std::uint32_t, std::uint32_t, unsigned) override {
            throw std::runtime_error("burst decomposed into scalar writes");
        }
        void write_burst(std::uint32_t dest, const std::uint32_t* words) override {
            if (dest != 0x10000020u || words[3] != 17)
                throw std::runtime_error("incorrect MMIO burst");
            ++bursts;
        }
    } device;
    memory.map_mmio(0x10000000u, 0x10000100u, &device);
    memory.set_qacr(1, 0x10);
    memory.on_sq_flush = [&](std::uint32_t address, std::uint32_t dest,
                             const std::uint32_t* words) {
        if (address != 0xE0000020u || dest != 0x10000020u || words[3] != 17)
            throw std::runtime_error("incorrect SQ1 trace");
        ++observed;
    };
    memory.sq_write32(0xE000002Cu, 17);
    memory.sq_flush(0xE0000020u);
    if (observed != 2 || device.bursts != 1)
        throw std::runtime_error("observer duplicated MMIO delivery");
    memory.write32(0xFF000010u, 1);  // AT on, no UTLB entry: must fail before observing.
    bool missed = false;
    try { memory.sq_flush(0xE0000020u); }
    catch (const std::runtime_error&) { missed = true; }
    if (!missed || observed != 2 || device.bursts != 1)
        throw std::runtime_error("observer hid a translation failure");
    std::puts("PASS: SQ0 RAM, SQ1 MMIO, disabled observer and translation failure preserve delivery");
}
