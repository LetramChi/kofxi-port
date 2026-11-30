#include "dream/runtime/mem/dc_memory.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
std::uint64_t hash = 0xcbf29ce484222325ULL;
void mix(std::uint64_t value) {
    for (unsigned i = 0; i != 8; ++i) { hash ^= value & 255; hash *= 0x100000001b3ULL; value >>= 8; }
}
void bytes(const unsigned char* data, std::size_t size) {
    for (std::size_t i = 0; i != size; ++i) { hash ^= data[i]; hash *= 0x100000001b3ULL; }
}
struct Recorder : dream::mem::MmioHandler {
    unsigned writes = 0;
    std::uint32_t read(std::uint32_t address, unsigned size) override { mix(address); mix(size); return 0x12345678; }
    void write(std::uint32_t address, std::uint32_t value, unsigned size) override {
        mix(0xface); mix(address); mix(value); mix(size); ++writes;
    }
};
}
int main() {
    using dream::mem::DcMemory;
    constexpr std::array<std::uint32_t, 16> bases{
        0x0c000000,0x0d000000,0x0e000000,0x0f000000,
        0x8c000000,0x8d000000,0x8e000000,0x8f000000,
        0xac000000,0xad000000,0xae000000,0xaf000000,
        0xcc000000,0xcd000000,0xce000000,0xcf000000};
    for (unsigned mode = 0; mode != 8; ++mode) {
        hash = 0xcbf29ce484222325ULL;
        DcMemory memory;
        Recorder device;
        memory.map_mmio(0x01000000, 0x01001000, &device);
        memory.map_p4(0xff800000, 0xff801000, &device);
        memory.map_p4(0xec000000, 0xec001000, &device);
        unsigned observations = 0, watches = 0, accesses = 0;
        memory.on_device_access = [&] { mix(0xdead); ++accesses; };
        if (mode == 1 || mode == 5) memory.on_ram_write = [&](auto address, auto value, auto size) {
            std::uint32_t previous = 0;
            std::memcpy(&previous, memory.ram() + (address & 0xffffffu), size);
            mix(0xbeef); mix(address); mix(value); mix(size); mix(previous); ++observations;
        };
        memory.journaling = mode == 2 || mode == 5;
        memory.hash_writes = mode == 3 || mode == 5;
        if (mode == 4 || mode == 5 || mode == 6) {
            memory.watch_lo = mode == 6 ? 1 : 0x0c000000;
            memory.watch_hi = mode == 6 ? 0 : 0x10000000;
            memory.on_watch_write = [&](auto address, auto value, auto size) {
                mix(0xcafe); mix(address); mix(value); mix(size); ++watches;
            };
        }
        if (mode == 7) memory.on_ram_read = [&](auto address, auto value, auto size) {
            mix(0xabcd); mix(address); mix(value); mix(size);
        };
        std::uint32_t random = 0x72b94213;
        for (unsigned i = 0; i != 16384; ++i) {
            random ^= random << 13; random ^= random >> 17; random ^= random << 5;
            auto offset = random & 0xfffffcu;
            if (i < 4) offset = std::array<std::uint32_t,4>{0,1,0xfffffc,0xfffff8}[i];
            auto address = bases[i % bases.size()] + offset;
            memory.write32(address, random);
            if (memory.read32(address) != random) throw std::runtime_error("RAM roundtrip");
        }
        bytes(memory.ram(), DcMemory::kRamSize);
        mix(memory.write_hash); mix(memory.writes_hashed);
        for (const auto& record : memory.journal) {
            mix(record.addr); mix(record.old_value); mix(record.new_value); mix(record.size);
        }
        if (memory.journaling) {
            const auto records = memory.journal;
            memory.undo_journal();
            bytes(memory.ram(), DcMemory::kRamSize);
            memory.journal = records;
            memory.redo_journal();
            bytes(memory.ram(), DcMemory::kRamSize);
        }
        for (auto address : {0xa4000010u,0xa5000010u,0xa0800010u,0xa0200010u,0x7c000010u,
                             0x01000010u,0xff800010u,0xec000010u}) {
            memory.write32(address, 0x76543210);
            mix(memory.read32(address));
        }
        // UTLB and CCN paths must keep masks, invalidation, and the P4 exclusion.
        for (unsigned slot = 0; slot != 64; ++slot) {
            auto address = 0xf6000000u + slot * 256;
            auto data = 0xf7000000u + slot * 256;
            memory.write32(address, 0xe4000100u + slot * 0x1000);
            memory.write32(data, 0x0c0001f0u + slot * 0x1000);
            mix(memory.read32(address)); mix(memory.read32(data));
        }
        for (unsigned offset = 0; offset != 64; offset += 4) {
            memory.write32(0xff000000u + offset, offset == 16 ? 4 : 0x12345678);
            mix(memory.read32(0xff000000u + offset));
        }
        if (device.writes != 3) throw std::runtime_error("MMIO/P4 dispatch");
        mix(observations); mix(watches); mix(accesses);
        mix(memory.faults().total()); mix(memory.write_hash); mix(memory.writes_hashed);
        bytes(memory.vram(), DcMemory::kVramSize);
        bytes(memory.aram(), DcMemory::kAramSize);
        std::printf("mode=%u digest=%016llx observer=%u watch=%u device=%u\n", mode,
            static_cast<unsigned long long>(hash), observations, watches, device.writes);
    }
    std::puts("PASS: 131072 RAM stores, aliases/mirrors, safe unaligned and boundary stores, observers, journal undo/redo, hash/watch, MMIO, P4, UTLB and CCN. Compare digests with pre-change executable; no claim of global SH-4 alignment/MMU fidelity.");
}
