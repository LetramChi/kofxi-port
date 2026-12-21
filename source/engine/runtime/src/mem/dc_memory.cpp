#include "dream/runtime/mem/dc_memory.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <new>
#include <type_traits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {
// Diagnostic only, off unless DREAM_WRITE32_STATS is set. Classifies every 32-bit guest store
// so a profile of DcMemory::write32 can be split into the fast RAM leaf and the deliberate slow
// paths (store queue, MMIO, registers, observed RAM). Counters only: no behavior changes.
struct Write32Stats {
    std::uint64_t total = 0, leaf = 0, slow = 0;
    std::uint64_t sq = 0, utlb_addr = 0, utlb_data = 0, utlb_assoc = 0;
    std::uint64_t ccn = 0, ram_observed = 0, ocram = 0, vram = 0;
    std::uint64_t bytes_area0 = 0, device = 0, unmapped = 0, other = 0;
};
Write32Stats g_write32_stats;
bool g_write32_stats_on = false;
bool g_write32_stats_init = false;

void write32_stats_init() {
    if (g_write32_stats_init)
        return;
    g_write32_stats_init = true;
    const char* v = std::getenv("DREAM_WRITE32_STATS");
    if (v && *v && *v != '0') {
        g_write32_stats_on = true;
        std::atexit([] {
            const Write32Stats& s = g_write32_stats;
            std::fprintf(stderr,
                         "write32 stats: total=%llu leaf=%llu slow=%llu\n"
                         "  slow: sq=%llu utlb_addr=%llu utlb_data=%llu utlb_assoc=%llu "
                         "ccn=%llu\n"
                         "  slow: ram_observed=%llu ocram=%llu vram=%llu bytes_area0=%llu "
                         "device=%llu unmapped=%llu other=%llu\n",
                         (unsigned long long)s.total, (unsigned long long)s.leaf,
                         (unsigned long long)s.slow, (unsigned long long)s.sq,
                         (unsigned long long)s.utlb_addr, (unsigned long long)s.utlb_data,
                         (unsigned long long)s.utlb_assoc, (unsigned long long)s.ccn,
                         (unsigned long long)s.ram_observed, (unsigned long long)s.ocram,
                         (unsigned long long)s.vram, (unsigned long long)s.bytes_area0,
                         (unsigned long long)s.device, (unsigned long long)s.unmapped,
                         (unsigned long long)s.other);
        });
    }
}
}  // namespace

namespace dream::mem {

// ---- FaultLog ----------------------------------------------------------------------------------

void FaultLog::record(std::uint32_t addr, unsigned size, bool write) {
    ++total_;
    const std::uint64_t key =
        (static_cast<std::uint64_t>(addr) << 8) | (size << 1) | (write ? 1u : 0u);
    auto it = map_.find(key);
    if (it != map_.end()) {
        ++it->second.count;
        return;
    }
    if (map_.size() >= kMaxUnique) {
        ++dropped_;
        return;
    }
    map_.emplace(key, FaultRecord{addr, size, write, 1});
}

std::vector<FaultRecord> FaultLog::records() const {
    std::vector<FaultRecord> out;
    out.reserve(map_.size());
    for (const auto& [k, r] : map_) out.push_back(r);
    std::sort(out.begin(), out.end(), [](const FaultRecord& a, const FaultRecord& b) {
        return a.addr != b.addr ? a.addr < b.addr : a.write < b.write;
    });
    return out;
}

std::string FaultLog::format() const {
    std::string s;
    char buf[96];
    for (const auto& r : records()) {
        std::snprintf(buf, sizeof buf, "0x%08x %s%u x%llu\n", r.addr, r.write ? "w" : "r", r.size,
                      static_cast<unsigned long long>(r.count));
        s += buf;
    }
    if (dropped_) {
        std::snprintf(buf, sizeof buf, "(%llu more unique faults not recorded)\n",
                      static_cast<unsigned long long>(dropped_));
        s += buf;
    }
    return s;
}

void FaultLog::clear() {
    map_.clear();
    total_ = dropped_ = 0;
}

// ---- DcMemory ----------------------------------------------------------------------------------

DcMemory::TrackedPtr DcMemory::alloc_tracked(std::size_t bytes) {
#ifdef _WIN32
    if (!std::getenv("KOFXI_NO_WRITE_WATCH")) {
        if (void* p = VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH,
                                   PAGE_READWRITE))
            return TrackedPtr(static_cast<std::uint8_t*>(p), TrackedFree{true});  // ya en cero
    }
#endif
    auto* p = static_cast<std::uint8_t*>(std::calloc(bytes, 1));
    if (!p) throw std::bad_alloc();
    return TrackedPtr(p, TrackedFree{false});
}

void DcMemory::TrackedFree::operator()(std::uint8_t* p) const noexcept {
#ifdef _WIN32
    if (virt) {
        VirtualFree(p, 0, MEM_RELEASE);
        return;
    }
#endif
    std::free(p);
}

DcMemory::DcMemory()
    : ram_(alloc_tracked(kRamSize)),
      vram_(alloc_tracked(kVramSize)),
      aram_(alloc_tracked(kAramSize)),
      bios_(new std::uint8_t[kBiosSize]()),
      flash_(new std::uint8_t[kFlashSize]()),
      ocram_(new std::uint8_t[kOcramSize]()) {
    write32_stats_init();
    set_fast_main_ram(ram_.get());
}

void DcMemory::enable_fast_writes() noexcept {
    // 0.9.28: also no read observer, since read*_at take this pointer too.
    set_fast_write_ram((!on_ram_write && !on_ram_read && !journaling && !tracing_writes()) ? ram_.get()
                                                                          : nullptr);
}

void DcMemory::map_mmio(std::uint32_t lo, std::uint32_t hi, MmioHandler* h) {
    phys_mmio_.push_back({lo, hi, h});
}

void DcMemory::map_p4(std::uint32_t lo, std::uint32_t hi, MmioHandler* h) {
    p4_mmio_.push_back({lo, hi, h});
}

MmioHandler* DcMemory::find(const std::vector<Range>& t, std::uint32_t a) const noexcept {
    for (const auto& r : t)
        if (a >= r.lo && a < r.hi)
            return r.h;
    return nullptr;
}

// Same interleave as the hardware's 64-bit bus and Flycast's pvr_map32 (GPL-2.0, ADR 1): bank 0
// words go to even 64-bit slots, bank 1 words to odd ones.
std::uint32_t DcMemory::vram_map32(std::uint32_t offset32) noexcept {
    constexpr std::uint32_t kBankBit = 0x400000u;
    constexpr std::uint32_t kStaticBits = (kVramSize - 1) - (kBankBit * 2 - 1) + 3;
    constexpr std::uint32_t kOffsetBits = (kBankBit - 1) & ~3u;
    const std::uint32_t bank = (offset32 & kBankBit) / kBankBit;
    std::uint32_t rv = offset32 & kStaticBits;
    rv |= (offset32 & kOffsetBits) * 2;
    rv |= bank * 4;
    return rv;
}

DcMemory::Target DcMemory::resolve(std::uint32_t a, unsigned size, bool write) {
    Target t;
    // P4: store queues, then the on-chip module registers.
    if ((a & 0xE0000000u) == 0xE0000000u) {
        if (a < 0xE4000000u) {
            t.kind = Target::kBytes;
            t.bytes = reinterpret_cast<std::uint8_t*>(&sq_[(a >> 5) & 1][0]) + (a & 0x1Cu);
            return t;
        }
        if (MmioHandler* h = find(p4_mmio_, a)) {
            t.kind = Target::kMmio;
            if (on_device_access)
                on_device_access();
            t.mmio = h;
            t.mmio_addr = a;
            return t;
        }
        if (on_unmapped)
            on_unmapped(a, size, write);
        faults_.record(a, size, write);
        return t;
    }
    // Operand cache as RAM (CCR.ORA): 8 KB in two 4 KB halves selected by bit 13, mirrored over
    // 0x7C000000-0x7FFFFFFF (SH7750 hardware manual, cache chapter).
    if ((a & 0xFC000000u) == 0x7C000000u) {
        t.kind = Target::kBytes;
        t.bytes = ocram_.get() + (((a >> 13) & 1u) << 12) + (a & 0xFFFu);
        return t;
    }
    const std::uint32_t phys = a & 0x1FFFFFFFu;
    switch (phys >> 26) {
        case 0: {  // area 0: ROM, flash, registers, sound RAM
            const std::uint32_t off = phys & 0x03FFFFFFu;
            // KOF XI: a device mapped with map_mmio() over the boot ROM window (the Atomiswave
            // BIOS flash, 0x00000000..0x0001FFFF) takes precedence over the plain bytes.
            if (off < 0x00020000u && !phys_mmio_.empty())
                if (MmioHandler* h = find(phys_mmio_, off)) {
                    t.kind = Target::kMmio;
                    if (on_device_access)
                        on_device_access();
                    t.mmio = h;
                    t.mmio_addr = off;
                    return t;
                }
            if (off < 0x00200000u) {
                t.kind = Target::kBytes;
                t.bytes = bios_.get() + off;
                return t;
            }
            if (off < 0x00400000u) {
                t.kind = Target::kBytes;
                t.bytes = flash_.get() + (off & (kFlashSize - 1));
                return t;
            }
            if (off >= 0x00800000u && off < 0x01000000u) {
                t.kind = Target::kBytes;
                t.bytes = aram_.get() + (off & (kAramSize - 1));
                return t;
            }
            break;  // registers: table below
        }
        case 1: {  // area 1: VRAM, 64-bit view at +0x0000000, 32-bit view at +0x1000000, mirrors
            const std::uint32_t off = phys & 0x007FFFFFu;
            t.kind = Target::kBytes;
            t.bytes = vram_.get() + ((phys & 0x01000000u) ? vram_map32(off) : off);
            return t;
        }
        case 3: {  // area 3: main RAM and its three mirrors
            t.kind = Target::kBytes;
            t.bytes = ram_.get() + (phys & (kRamSize - 1));
            return t;
        }
        default:
            break;
    }
    if (MmioHandler* h = find(phys_mmio_, phys)) {
        t.kind = Target::kMmio;
        if (on_device_access)
            on_device_access();
        t.mmio = h;
        t.mmio_addr = phys;
        return t;
    }
    if (on_unmapped)
        on_unmapped(a, size, write);
    faults_.record(a, size, write);
    return t;
}

template <typename T>
T DcMemory::load(std::uint32_t a) {
    // Guest code reads main RAM far more often than any other region. Avoid constructing a
    // Target and walking the full address map when this is one of the P0/P1/P2/P3 RAM aliases.
    if ((a & 0xE0000000u) != 0xE0000000u && (a & 0x1C000000u) == 0x0C000000u) {
        T v;
        std::memcpy(&v, ram_.get() + (a & (kRamSize - 1)), sizeof(T));
        if (on_ram_read)
            on_ram_read(a, static_cast<std::uint64_t>(v), sizeof(T));
        return v;
    }
    const Target t = resolve(a, sizeof(T), false);
    if (t.kind == Target::kBytes) {
        T v;
        std::memcpy(&v, t.bytes, sizeof(T));
        return v;
    }
    if (t.kind == Target::kMmio) {
        // Reading a device is not free either: a status register that clears on read, or a FIFO,
        // changes state, and a replay would read it a second time. Conservative, and the count of
        // skipped calls says how much it costs.
        if (journaling)
            journal_saw_device = true;
        return static_cast<T>(t.mmio->read(t.mmio_addr, sizeof(T)));
    }
    return T{};
}

template <typename T>
void DcMemory::store(std::uint32_t a, T v) {
    if (on_ram_write && (a & 0xE0000000u) != 0xE0000000u &&
        (a & 0x1C000000u) == 0x0C000000u)
        on_ram_write(a, static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<T>>(v)), sizeof(T));
    // The normal play path has no write journal, hash or watch. Keep those development paths on
    // resolve(), while letting ordinary RAM writes skip its address-map dispatch.
    if ((a & 0xE0000000u) != 0xE0000000u && (a & 0x1C000000u) == 0x0C000000u &&
        !journaling && !tracing_writes()) {
        std::memcpy(ram_.get() + (a & (kRamSize - 1)), &v, sizeof(T));
        return;
    }
    const Target t = resolve(a, sizeof(T), true);
    if (t.kind == Target::kBytes) {
        if (journaling) {
            std::uint64_t old = 0;
            std::memcpy(&old, t.bytes, sizeof(T));
            journal.push_back({a, old,
                               static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<T>>(v)),
                               sizeof(T)});
        }
        std::memcpy(t.bytes, &v, sizeof(T));
        note_ram_write(a, static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<T>>(v)),
                       sizeof(T));
        return;
    }
    if (t.kind == Target::kMmio) {
        // A device write has effects outside memory: it cannot be put back, and repeating it would
        // tell the device twice. Note it and let the caller abandon the comparison.
        if (journaling)
            journal_saw_device = true;
        if (on_mmio_write)
            on_mmio_write(a, static_cast<std::uint32_t>(v), sizeof(T));
        t.mmio->write(t.mmio_addr, static_cast<std::uint32_t>(v), sizeof(T));
    }
}

void DcMemory::undo_journal() {
    // Newest first, so a location written more than once ends up with what it held at the start.
    for (auto it = journal.rbegin(); it != journal.rend(); ++it) {
        const Target t = resolve(it->addr, it->size, true);
        if (t.kind == Target::kBytes)
            std::memcpy(t.bytes, &it->old_value, it->size);
    }
    journal.clear();
}

void DcMemory::redo_journal() {
    for (const WriteRecord& w : journal) {
        const Target t = resolve(w.addr, w.size, true);
        if (t.kind == Target::kBytes)
            std::memcpy(t.bytes, &w.new_value, w.size);
    }
}

std::uint8_t DcMemory::read8(std::uint32_t a) {
    return load<std::uint8_t>(a);
}
std::uint16_t DcMemory::read16(std::uint32_t a) {
    return load<std::uint16_t>(a);
}
std::uint32_t DcMemory::read32(std::uint32_t a) {
    const unsigned slot = (a >> 8) & 63u;
    if ((a & 0xFF000000u) == 0xF6000000u)
        return utlb_addr_[slot] | ((utlb_data_[slot] & 0x100u)) |
               ((utlb_data_[slot] & 4u) << 7);
    if ((a & 0xFF800000u) == 0xF7000000u)
        return utlb_data_[slot];
    if ((a & 0xFFFFFFC0u) == 0xFF000000u) {  // CCN: MMU and cache control, exception registers
        switch (a & 0x3Cu) {
            case 0x20:
                return tra;
            case 0x24:
                return expevt;
            case 0x28:
                return intevt;
            case 0x38:
                return qacr_[0];
            case 0x3C:
                return qacr_[1];
            default:
                return ccn_[(a >> 2) & 15];
        }
    }
    return load<std::uint32_t>(a);
}
std::uint64_t DcMemory::read64(std::uint32_t a) {
    if ((a & 0xE0000000u) != 0xE0000000u && (a & 0x1C000000u) == 0x0C000000u) {
        std::uint64_t v;
        std::memcpy(&v, ram_.get() + (a & (kRamSize - 1)), sizeof(v));
        if (on_ram_read)
            on_ram_read(a, v, sizeof(v));
        return v;
    }
    const Target t = resolve(a, 8, false);
    if (t.kind == Target::kBytes) {
        std::uint64_t v;
        std::memcpy(&v, t.bytes, 8);
        return v;
    }
    if (t.kind == Target::kMmio)
        return static_cast<std::uint64_t>(t.mmio->read(t.mmio_addr, 4)) |
               (static_cast<std::uint64_t>(t.mmio->read(t.mmio_addr + 4, 4)) << 32);
    return 0;
}
void DcMemory::write8(std::uint32_t a, std::uint8_t v) {
    store<std::uint8_t>(a, v);
}
void DcMemory::write16(std::uint32_t a, std::uint16_t v) {
    store<std::uint16_t>(a, v);
}
void DcMemory::write32(std::uint32_t a, std::uint32_t v) {
    // Ordinary RAM stores need no CCN/UTLB dispatch or slow-path stack frame.
    // Preserve observers, journal, hash and watch through the original path.
    const bool ram_leaf = (a & 0xE0000000u) != 0xE0000000u &&
                          (a & 0x1C000000u) == 0x0C000000u && !on_ram_write &&
                          !journaling && !tracing_writes();
    if (g_write32_stats_on) {
        ++g_write32_stats.total;
        if (ram_leaf)
            ++g_write32_stats.leaf;
        else
            ++g_write32_stats.slow;
    }
    if (ram_leaf) {
        std::memcpy(ram_.get() + (a & (kRamSize - 1)), &v, sizeof(v));
        return;
    }
    write32_slow(a, v);
}
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
void DcMemory::write32_slow(std::uint32_t a, std::uint32_t v) {
    if (g_write32_stats_on) {
        if ((a & 0xFF000000u) == 0xF6000000u) {
            if (a & 0x80u)
                ++g_write32_stats.utlb_assoc;
            else
                ++g_write32_stats.utlb_addr;
        } else if ((a & 0xFF800000u) == 0xF7000000u) {
            ++g_write32_stats.utlb_data;
        } else if ((a & 0xFFFFFFC0u) == 0xFF000000u) {
            ++g_write32_stats.ccn;
        } else if ((a & 0xE0000000u) == 0xE0000000u) {
            if (a < 0xE4000000u)
                ++g_write32_stats.sq;
            else if (!p4_mmio_.empty() && find(p4_mmio_, a))
                ++g_write32_stats.device;
            else
                ++g_write32_stats.unmapped;
        } else if ((a & 0x1C000000u) == 0x0C000000u) {
            ++g_write32_stats.ram_observed;
        } else if ((a & 0xFC000000u) == 0x7C000000u) {
            ++g_write32_stats.ocram;
        } else {
            const std::uint32_t phys = a & 0x1FFFFFFFu;
            if ((phys >> 26) == 1u) {
                ++g_write32_stats.vram;
            } else if ((phys >> 26) == 0u) {
                const std::uint32_t off = phys & 0x03FFFFFFu;
                if (off < 0x00020000u && !phys_mmio_.empty() && find(phys_mmio_, off))
                    ++g_write32_stats.device;
                else if (off < 0x00200000u || off < 0x00400000u ||
                         (off >= 0x00800000u && off < 0x01000000u))
                    ++g_write32_stats.bytes_area0;
                else
                    ++g_write32_stats.ccn;
            } else if (!phys_mmio_.empty() && find(phys_mmio_, phys)) {
                ++g_write32_stats.device;
            } else {
                ++g_write32_stats.unmapped;
            }
        }
    }
    const unsigned slot = (a >> 8) & 63u;
    if ((a & 0xFF000000u) == 0xF6000000u) {
        if (a & 0x80u)
            throw std::runtime_error("UTLB associative write is not implemented");
        sq_translation_valid_ = false;
        utlb_addr_[slot] = v & 0xFFFFFCFFu;
        utlb_data_[slot] = (utlb_data_[slot] & ~0x104u) |
                                (v & 0x100u) | ((v >> 7) & 4u);
        return;
    }
    if ((a & 0xFF800000u) == 0xF7000000u) {
        sq_translation_valid_ = false;
        utlb_data_[slot] = v;
        return;
    }
    if ((a & 0xFFFFFFC0u) == 0xFF000000u) {
        if ((a & 0x3Cu) == 0 || (a & 0x3Cu) == 0x10)
            sq_translation_valid_ = false;  // PTEH ASID or MMUCR AT/SV/TI
        switch (a & 0x3Cu) {
            case 0x20:
                tra = v & 0x3FCu;
                return;
            case 0x24:
                expevt = v & 0xFFFu;
                return;
            case 0x28:
                intevt = v & 0xFFFu;
                return;
            case 0x38:
                set_qacr(0, v);
                return;
            case 0x3C:
                set_qacr(1, v);
                return;
            case 0x10:  // MMUCR.TI invalidates the UTLB and self-clears.
                if (v & 4u)
                    for (auto& entry : utlb_data_) entry &= ~0x100u;
                ccn_[4] = v & ~4u;
                return;
            default:
                ccn_[(a >> 2) & 15] = v;
                return;  // MMUCR, CCR, PTEH/PTEL/TTB/TEA/PTEA: stored, no effect
        }
    }
    store<std::uint32_t>(a, v);
}
void DcMemory::write64(std::uint32_t a, std::uint64_t v) {
    if (on_ram_write && (a & 0xE0000000u) != 0xE0000000u &&
        (a & 0x1C000000u) == 0x0C000000u)
        on_ram_write(a, v, sizeof(v));
    if ((a & 0xE0000000u) != 0xE0000000u && (a & 0x1C000000u) == 0x0C000000u &&
        !journaling && !tracing_writes()) {
        std::memcpy(ram_.get() + (a & (kRamSize - 1)), &v, sizeof(v));
        return;
    }
    const Target t = resolve(a, 8, true);
    if (t.kind == Target::kBytes) {
        const std::uint32_t lo = static_cast<std::uint32_t>(v);
        const std::uint32_t hi = static_cast<std::uint32_t>(v >> 32);
        if (journaling) {
            std::uint32_t old_lo = 0, old_hi = 0;
            std::memcpy(&old_lo, t.bytes, 4);
            std::memcpy(&old_hi, t.bytes + 4, 4);
            journal.push_back({a, old_lo, lo, 4});
            journal.push_back({a + 4, old_hi, hi, 4});
        }
        std::memcpy(t.bytes, &v, 8);
        // Two 4-byte reports, the same split the device path below uses, so a pair written here
        // hashes identically to the same pair written as two stores.
        note_ram_write(a, lo, 4);
        note_ram_write(a + 4, hi, 4);
        return;
    }
    if (t.kind == Target::kMmio) {
        t.mmio->write(t.mmio_addr, static_cast<std::uint32_t>(v), 4);
        t.mmio->write(t.mmio_addr + 4, static_cast<std::uint32_t>(v >> 32), 4);
    }
}

void DcMemory::sq_write32(std::uint32_t a, std::uint32_t v) {
    sq_[(a >> 5) & 1][(a >> 2) & 7] = v;
}

// PREF @Rn with Rn in the store-queue area: the 32 bytes of SQ0 or SQ1 (address bit 5) land at
// physical (QACRn.AREA << 26) | (Rn & 0x03FFFFE0); SH7750 manual 4.6 and Flycast storeq.cpp.
void DcMemory::sq_flush(std::uint32_t a) {
    const unsigned n = (a >> 5) & 1;
    std::uint32_t dest = (qacr_[n] << 24) | (a & 0x03FFFFE0u);
    // KOF XI enables MMUCR.AT and programs the UTLB directly. QACR is then ignored.
    // This models SQ translation only, not the general SH-4 virtual address space.
    if (ccn_[4] & 1u) {
        const auto tag = a & ~0x3FFu;
        if (sq_translation_valid_ && sq_translation_tag_ == tag) {
            dest = sq_translation_base_ | (a & 0x3E0u);
        } else {
            static constexpr std::uint32_t masks[] = {0x3FFu, 0xFFFu, 0xFFFFu, 0xFFFFFu};
            bool found = false;
            for (unsigned i = 0; i < 64; ++i) {
                const auto data = utlb_data_[i];
                const auto mask = masks[((data >> 4) & 1u) | ((data >> 6) & 2u)];
                if (!(data & 0x100u) || ((utlb_addr_[i] ^ a) & ~(mask | 0x3FFu)))
                    continue;
                // Shared pages or privileged single-virtual mode ignore ASID.
                if (!(data & 2u) && !(ccn_[4] & 0x100u) &&
                    ((utlb_addr_[i] ^ ccn_[0]) & 0xFFu))
                    continue;
                if (found)
                    throw std::runtime_error("multiple UTLB matches for store queue");
                dest = (data & 0x1FFFFC00u & ~mask) | (a & mask & ~31u);
                found = true;
            }
            if (!found)
                throw std::runtime_error("UTLB miss for store queue");
            // Cache only successful scans. The set of matches is constant inside
            // 1 KiB, the smallest supported page; mutations invalidate above.
            sq_translation_tag_ = tag;
            sq_translation_base_ = dest & ~0x3FFu;
            sq_translation_valid_ = true;
        }
    }
    const std::uint32_t* words = sq_[n];
    if (on_sq_flush)
        on_sq_flush(a, dest, words);
    const Target t = resolve(dest, 4, true);
    if (t.kind == Target::kBytes) {
        if (journaling)
            for (unsigned i = 0; i < 8; ++i) {
                std::uint32_t old = 0;
                std::memcpy(&old, t.bytes + 4 * i, 4);
                journal.push_back({dest + 4 * i, old, words[i], 4});
            }
        std::memcpy(t.bytes, words, 32);
        // A burst into RAM is eight stores as far as anything watching memory is concerned. Until
        // this was here the hash and the watch saw none of them.
        if (tracing_writes())
            for (unsigned i = 0; i < 8; ++i) note_ram_write(dest + 4 * i, words[i], 4);
        return;
    }
    if (t.kind == Target::kMmio) {
        // A burst into a device is how a title hands the graphics hardware a display list. It
        // cannot be taken back and must not be sent twice, so a function that does one cannot be
        // replayed; without this the comparison sends every display list to the Tile Accelerator
        // twice and then blames the emitter for the difference.
        if (journaling)
            journal_saw_device = true;
        t.mmio->write_burst(t.mmio_addr, words);
    }
}

}  // namespace dream::mem
