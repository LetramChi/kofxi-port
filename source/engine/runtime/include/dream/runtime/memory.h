// Guest memory interface used by emitted code (docs/emitter-design.md).
//
// Emitted functions receive a Memory& and call these accessors with guest virtual addresses.
// The full Dreamcast map (RAM mirrors, VRAM views, MMIO dispatch, store queues) is WP2.1; the
// BareMemory implementation below is the harness's RAM-only substitute and traps on anything else.
#pragma once

#include <cstdint>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

namespace dream {

class Memory {
public:
    // Scoped instruction tag for UNI consumers; never changes the guest CPU context.
    std::uint32_t read_instruction_pc = 0;
    struct ReadPcScope {
        Memory& memory;
        std::uint32_t previous;
        ReadPcScope(Memory& m, std::uint32_t pc) : memory(m), previous(m.read_instruction_pc) {
            m.read_instruction_pc = pc;
        }
        ~ReadPcScope() { memory.read_instruction_pc = previous; }
    };
    // 0.9.28: the tagged reads and the 8/16-bit stores take the same direct main-RAM path as
    // write32_at while fast_write_ram_ is armed (no read or store observer, journal, hash or
    // watch: DcMemory::enable_fast_writes()). Then the PC tag has no reader and a RAM access has
    // no side effect, so the result is byte for byte the one of the virtual path. Everything
    // else (devices, store queue, registers, observed runs) keeps the original path.
    std::uint8_t read8_at(std::uint32_t pc, std::uint32_t addr) {
        if (fast_write_ram_ && is_main_ram(addr)) return fast_write_ram_[addr & 0x00FFFFFFu];
        ReadPcScope scope(*this,pc); return read8(addr);
    }
    std::uint16_t read16_at(std::uint32_t pc, std::uint32_t addr) {
        if (fast_write_ram_ && is_main_ram(addr)) {
            std::uint16_t value;
            std::memcpy(&value, fast_write_ram_ + (addr & 0x00FFFFFFu), sizeof value);
            return value;
        }
        ReadPcScope scope(*this,pc); return read16(addr);
    }
    std::uint32_t read32_at(std::uint32_t pc, std::uint32_t addr) {
        if (fast_write_ram_ && is_main_ram(addr)) {
            std::uint32_t value;
            std::memcpy(&value, fast_write_ram_ + (addr & 0x00FFFFFFu), sizeof value);
            return value;
        }
        ReadPcScope scope(*this,pc); return read32(addr);
    }
    std::uint64_t read64_at(std::uint32_t pc, std::uint32_t addr) {
        ReadPcScope scope(*this,pc); return read64(addr);
    }
    // Exact store PC; scoped independently from read tags.
    std::uint32_t write_instruction_pc = 0;
    struct WritePcScope {
        Memory& memory; std::uint32_t previous;
        WritePcScope(Memory& m, std::uint32_t pc) : memory(m), previous(m.write_instruction_pc) { m.write_instruction_pc = pc; }
        ~WritePcScope() { memory.write_instruction_pc = previous; }
    };
    void write8_at(std::uint32_t pc, std::uint32_t addr, std::uint8_t value) {
        if (fast_write_ram_ && is_main_ram(addr)) {  // 0.9.28, as write32_at
            fast_write_ram_[addr & 0x00FFFFFFu] = value;
            return;
        }
        WritePcScope scope(*this, pc); write8(addr, value);
    }
    void write16_at(std::uint32_t pc, std::uint32_t addr, std::uint16_t value) {
        if (fast_write_ram_ && is_main_ram(addr)) {  // 0.9.28, as write32_at
            std::memcpy(fast_write_ram_ + (addr & 0x00FFFFFFu), &value, sizeof value);
            return;
        }
        WritePcScope scope(*this, pc); write16(addr, value);
    }
    void write32_at(std::uint32_t pc, std::uint32_t addr, std::uint32_t value) {
        // The common main-RAM store takes the same direct path as a fast read: no virtual
        // dispatch and no store-PC scope. DcMemory arms fast_write_ram_ only while no store
        // observer, journal, hash or watch is active, so every observable store still reaches
        // write32() with its side effects. Device, store-queue and register stores miss the
        // region test and keep the original path.
        if (fast_write_ram_ && is_main_ram(addr)) {
            std::memcpy(fast_write_ram_ + (addr & 0x00FFFFFFu), &value, sizeof value);
            return;
        }
        WritePcScope scope(*this, pc); write32(addr, value);
    }
    void write64_at(std::uint32_t pc, std::uint32_t addr, std::uint64_t value) {
        WritePcScope scope(*this, pc); write64(addr, value);
    }
    virtual ~Memory() = default;
    virtual std::uint8_t read8(std::uint32_t addr) = 0;
    virtual std::uint16_t read16(std::uint32_t addr) = 0;
    virtual std::uint32_t read32(std::uint32_t addr) = 0;
    virtual std::uint64_t read64(std::uint32_t addr) = 0;
    virtual void write8(std::uint32_t addr, std::uint8_t v) = 0;
    virtual void write16(std::uint32_t addr, std::uint16_t v) = 0;
    virtual void write32(std::uint32_t addr, std::uint32_t v) = 0;
    virtual void write64(std::uint32_t addr, std::uint64_t v) = 0;
    // Store queue: writes to 0xE0000000..0xE3FFFFFF buffer in the SQ; PREF flushes 32 bytes.
    virtual void sq_write32(std::uint32_t addr, std::uint32_t v) = 0;
    virtual void sq_flush(std::uint32_t addr) = 0;

    // Emitted code uses this direct path for the common main-RAM case; device and other regions
    // retain the normal virtual dispatch and all of its side effects.
    void set_fast_main_ram(std::uint8_t* ram) noexcept { fast_main_ram_ = ram; }
    // Points at main RAM only while the fast store is safe. DcMemory::enable_fast_writes()
    // clears it whenever a store observer, journal, hash or watch is armed, which keeps
    // --write-hash, --write-log and DREAM_WATCH_WRITE byte for byte as they were.
    void set_fast_write_ram(std::uint8_t* ram) noexcept { fast_write_ram_ = ram; }
    std::uint8_t read8_fast(std::uint32_t addr) {
        return fast_main_ram_ && is_main_ram(addr) ? fast_main_ram_[addr & 0x00FFFFFFu] : read8(addr);
    }
    std::uint16_t read16_fast(std::uint32_t addr) {
        if (!fast_main_ram_ || !is_main_ram(addr)) return read16(addr);
        std::uint16_t value;
        std::memcpy(&value, fast_main_ram_ + (addr & 0x00FFFFFFu), sizeof value);
        return value;
    }
    std::uint32_t read32_fast(std::uint32_t addr) {
        if (!fast_main_ram_ || !is_main_ram(addr)) return read32(addr);
        std::uint32_t value;
        std::memcpy(&value, fast_main_ram_ + (addr & 0x00FFFFFFu), sizeof value);
        return value;
    }
    std::uint64_t read64_fast(std::uint32_t addr) {
        if (!fast_main_ram_ || !is_main_ram(addr)) return read64(addr);
        std::uint64_t value;
        std::memcpy(&value, fast_main_ram_ + (addr & 0x00FFFFFFu), sizeof value);
        return value;
    }

private:
    static bool is_main_ram(std::uint32_t addr) noexcept {
        return (addr & 0xE0000000u) != 0xE0000000u &&
               (addr & 0x1C000000u) == 0x0C000000u;
    }
    std::uint8_t* fast_main_ram_ = nullptr;
    std::uint8_t* fast_write_ram_ = nullptr;
};

// 16 MB of main RAM at every alias of area 3 (0x0C000000 physical), nothing else. Accesses outside
// RAM throw, which is what the harness wants: a translated test program touching MMIO is a bug.
class BareMemory final : public Memory {
public:
    static constexpr std::uint32_t kRamSize = 16u * 1024 * 1024;

    BareMemory() : ram_(new std::uint8_t[kRamSize]()) {}

    std::uint8_t* ram() noexcept { return ram_.get(); }

    std::uint8_t read8(std::uint32_t a) override { return ram_[idx(a)]; }
    std::uint16_t read16(std::uint32_t a) override {
        std::uint16_t v;
        std::memcpy(&v, ram_.get() + idx(a), 2);
        return v;
    }
    std::uint32_t read32(std::uint32_t a) override {
        std::uint32_t v;
        std::memcpy(&v, ram_.get() + idx(a), 4);
        return v;
    }
    std::uint64_t read64(std::uint32_t a) override {
        std::uint64_t v;
        std::memcpy(&v, ram_.get() + idx(a), 8);
        return v;
    }
    void write8(std::uint32_t a, std::uint8_t v) override { ram_[idx(a)] = v; }
    void write16(std::uint32_t a, std::uint16_t v) override {
        std::memcpy(ram_.get() + idx(a), &v, 2);
    }
    void write32(std::uint32_t a, std::uint32_t v) override {
        std::memcpy(ram_.get() + idx(a), &v, 4);
    }
    void write64(std::uint32_t a, std::uint64_t v) override {
        std::memcpy(ram_.get() + idx(a), &v, 8);
    }
    void sq_write32(std::uint32_t a, std::uint32_t v) override { sq_[(a >> 2) & 15] = v; }
    void sq_flush(std::uint32_t) override {}  // no QACR mapping in the bare harness

private:
    std::uint32_t idx(std::uint32_t a) const {
        // Any P0/P1/P2/P3 alias of area 3 lands in RAM; RAM itself is mirrored across the 64 MB
        // area.
        if (((a & 0x1C000000u) != 0x0C000000u)) {
            char buf[64];
            std::snprintf(buf, sizeof buf, "BareMemory: access outside RAM at 0x%08x", a);
            throw std::out_of_range(buf);
        }
        return a & (kRamSize - 1);
    }

    std::unique_ptr<std::uint8_t[]> ram_;
    std::uint32_t sq_[16]{};
};

}  // namespace dream
