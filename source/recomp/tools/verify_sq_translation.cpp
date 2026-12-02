// Preserve the current SQ-only UTLB model. Run before and after the cache patch,
// compare transcript digests, and retain the pre-change verifier executable.
#include "dream/runtime/mem/dc_memory.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

namespace {
using dream::mem::DcMemory;
std::uint64_t digest = 0xcbf29ce484222325ULL;
unsigned flushes = 0, successes = 0, misses = 0, multiples = 0;
void mix(std::uint64_t value) {
    for (unsigned i = 0; i != 8; ++i) { digest ^= value & 255; digest *= 0x100000001b3ULL; value >>= 8; }
}
struct Device : dream::mem::MmioHandler {
    unsigned bursts = 0;
    std::uint32_t last_address = 0;
    std::uint32_t read(std::uint32_t address, unsigned size) override { mix(address); mix(size); return 0; }
    void write(std::uint32_t address, std::uint32_t value, unsigned size) override { mix(address); mix(value); mix(size); }
    void write_burst(std::uint32_t address, const std::uint32_t* words) override {
        ++bursts; last_address = address; mix(0xbabe); mix(address);
        for (unsigned i = 0; i != 8; ++i) mix(words[i]);
    }
};
constexpr std::array<std::uint32_t,4> masks{0x3ff,0xfff,0xffff,0xfffff};
constexpr std::array<std::uint32_t,4> sizes{0,0x10,0x80,0x90};
void entry(DcMemory& memory, unsigned slot, std::uint32_t va, std::uint32_t pa,
           unsigned size, unsigned asid, bool shared = false, bool valid = true) {
    memory.write32(0xf6000000u + slot * 256, (va & ~masks[size]) | (asid & 255) | (valid ? 0x100 : 0));
    memory.write32(0xf7000000u + slot * 256, (pa & 0x1ffffc00u & ~masks[size]) |
        sizes[size] | (valid ? 0x100 : 0) | (shared ? 2 : 0));
}
int flush(DcMemory& memory, std::uint32_t address, int expected = -1) {
    int status = 0;
    ++flushes; mix(0xf1); mix(address);
    try { memory.sq_flush(address); }
    catch (const std::runtime_error& error) {
        const std::string message = error.what();
        if (message == "UTLB miss for store queue") status = 1;
        else if (message == "multiple UTLB matches for store queue") status = 2;
        else throw;
    }
    if (expected != -1 && status != expected) throw std::runtime_error("unexpected SQ outcome");
    mix(status);
    if (!status) ++successes;
    else if (status == 1) ++misses;
    else ++multiples;
    return status;
}
void queues(DcMemory& memory, std::uint32_t seed) {
    for (unsigned i = 0; i != 16; ++i) memory.sq_write32(0xe0000000u + i * 4, seed + i);
}
}

int main() {
    DcMemory memory;
    Device device;
    memory.map_mmio(0x10000000u, 0x14000000u, &device);
    unsigned accesses = 0;
    memory.on_device_access = [&] { ++accesses; mix(0xaced); };
    memory.set_qacr(0, 0x10); memory.set_qacr(1, 0x10);
    queues(memory, 0x12340000);
    memory.write32(0xff000010, 1);
    // A large-page hit must not hide a smaller overlapping page later in that page.
    entry(memory, 0, 0xe0200000, 0x10000000, 3, 7);
    entry(memory, 1, 0xe0201000, 0x10101000, 0, 7);
    memory.write32(0xff000000, 7);
    flush(memory, 0xe0200000, 0);
    flush(memory, 0xe0200020, 0);
    flush(memory, 0xe0201000, 2);
    entry(memory, 1, 0xe0201000, 0x10101000, 0, 7, false, false);
    flush(memory, 0xe0201000, 0);
    // ASID, SV, shared pages and TI invalidation, including repeated misses.
    memory.write32(0xff000000, 8); flush(memory, 0xe0201000, 1);
    flush(memory, 0xe0201000, 1);
    memory.write32(0xff000010, 0x101); flush(memory, 0xe0201000, 0);
    memory.write32(0xff000010, 1); flush(memory, 0xe0201000, 1);
    entry(memory, 0, 0xe0200000, 0x10000000, 3, 7, true);
    flush(memory, 0xe0201000, 0);
    memory.write32(0xff000010, 5); flush(memory, 0xe0201000, 1);
    // Mapped device access can change the mapping after translation but before the burst.
    entry(memory, 0, 0xe0200000, 0x10000000, 0, 8);
    bool remap = true;
    memory.on_device_access = [&] {
        ++accesses; mix(0xaced);
        if (remap) {
            remap = false;
            memory.write32(0xf7000000, 0x10100100);
        }
    };
    flush(memory, 0xe0200000, 0);
    if (device.last_address != 0x10000000) throw std::runtime_error("burst remapped too early");
    flush(memory, 0xe0200000, 0);
    if (device.last_address != 0x10100000) throw std::runtime_error("stale mapping after callback");

    std::uint32_t random = 0x741c29a5;
    auto next = [&] { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return random; };
    for (unsigned transaction = 0; transaction != 12000; ++transaction) {
        auto value = next(); const unsigned size = value & 3, asid = (value >> 8) & 255;
        const auto va = 0xe0000000u | ((value & 0x03ffffffu) & ~masks[size]);
        const auto pa = 0x10000000u | ((next() & 0x00ffffffu) & ~masks[size]);
        // These are the only two slots ever made valid; invalidate before warming the primary.
        entry(memory, 1, va, pa, 0, asid, false, false);
        memory.write32(0xff000010, 1);
        memory.write32(0xff000000, asid);
        entry(memory, 0, va, pa, size, asid);
        queues(memory, value);
        for (unsigned offset = 0; offset != 1024; offset += 32) flush(memory, va + offset, 0);
        memory.write32(0xff000000, asid ^ 255); flush(memory, va, 1);
        memory.write32(0xff000010, 0x101); flush(memory, va + 32, 0);
        memory.write32(0xff000010, 1); flush(memory, va, 1);
        // A valid second entry created after a hit must cause a multiple match.
        memory.write32(0xff000000, asid); flush(memory, va, 0);
        entry(memory, 1, va, pa ^ 0x00100000u, size, asid); flush(memory, va, 2);
        entry(memory, 1, va, pa, size, asid, false, false); flush(memory, va, 0);
        // Update PFN via data array only; update virtual tag/validity via address array only.
        memory.write32(0xf7000000, (pa ^ 0x00100000u) | sizes[size] | 0x100);
        flush(memory, va + 64, 0);
        memory.write32(0xf6000000, va | asid); flush(memory, va, 1);
        memory.write32(0xf6000000, va | asid | 0x100); flush(memory, va, 0);
        // Shared bit bypasses ASID; turning it off must undo that bypass.
        entry(memory, 0, va, pa, size, asid, true);
        memory.write32(0xff000000, asid ^ 255); flush(memory, va, 0);
        entry(memory, 0, va, pa, size, asid); flush(memory, va, 1);
        memory.write32(0xff000010, 5); flush(memory, va, 1);
        // AT off uses QACR instead of any previously cached UTLB translation.
        memory.write32(0xff000010, 0); flush(memory, va, 0);
    }
    // RAM destination with journal, write hash/watch, and no observer changes.
    memory.write32(0xff000010, 1);
    memory.write32(0xff000000, 3);
    entry(memory, 0, 0xe0100000, 0x0c000000, 2, 3);
    memory.journaling = true; memory.hash_writes = true;
    memory.watch_lo = 0x0c000000; memory.watch_hi = 0x0c010000;
    unsigned watched = 0;
    memory.on_watch_write = [&](auto address, auto value, auto size) {
        ++watched; mix(address); mix(value); mix(size);
    };
    for (unsigned offset = 0; offset != 65536; offset += 32) flush(memory, 0xe0100000 + offset, 0);
    for (const auto& record : memory.journal) {
        mix(record.addr); mix(record.old_value); mix(record.new_value); mix(record.size);
    }
    for (unsigned i = 0; i != 65536; ++i) mix(memory.ram()[i]);
    mix(watched); mix(memory.write_hash); mix(memory.writes_hashed);
    mix(memory.journal_saw_device); mix(device.bursts); mix(accesses); mix(memory.faults().total());
    std::printf("flushes=%u success=%u miss=%u multiple=%u bursts=%u accesses=%u watched=%u digest=%016llx\n",
        flushes, successes, misses, multiples, device.bursts, accesses, watched,
        static_cast<unsigned long long>(digest));
    std::puts("PASS: current SQ-only model, all page sizes, warm hits across both queues, overlapping pages, ASID/SV/shared, AT/TI, PFN/tag/validity mutations, remapping callback, RAM journal/hash/watch. Compare with retained pre-cache executable; not global SH-4 MMU validation.");
}
