#include "aw_cart.h"

#include <algorithm>
#include <cstring>

namespace kofxi {

AwCart::AwCart(const RomImage& rom, std::FILE* trace) : rom_(rom), trace_(trace) {
    // Flycast AWCartridge::Init: mpr_offset = decrypt16(0x58/2) | decrypt16(0x5A/2) << 16
    mpr_offset_ = static_cast<std::uint32_t>(word(0x58 / 2)) |
                  (static_cast<std::uint32_t>(word(0x5A / 2)) << 16);
    if (trace_)
        std::fprintf(trace_, "AWCART init rom_size=%08x mpr_offset=%08x\n", rom_.size(), mpr_offset_);
}

AwCart::~AwCart() {
    if (!trace_)
        return;
    std::fprintf(trace_,
                 "AWCART summary dmas=%llu bytes=%llu past_end=%llu bank3=%llu pio_reads=%llu "
                 "unhandled_r=%llu unhandled_w=%llu\n",
                 (unsigned long long)dma_starts, (unsigned long long)dma_bytes,
                 (unsigned long long)dma_past_end, (unsigned long long)bank3_dmas,
                 (unsigned long long)pio_reads, (unsigned long long)unhandled_reads,
                 (unsigned long long)unhandled_writes);
    for (const auto& [addr, n] : unhandled_)
        std::fprintf(trace_, "AWCART unhandled addr=%08x count=%llu\n", addr, (unsigned long long)n);
    static const char* names[] = {"EPR", "MPR_RECORD", "MPR_FILE"};
    for (const auto& [key, s] : seen_) {
        std::uint32_t local = 0;
        const std::string where = rom_.locate(key.second, &local);
        std::fprintf(trace_, "AWCART seen mode=%s dma=%08x count=%llu bytes=%llu a=%u b=%08x %s+%08x\n",
                     names[key.first], key.second, (unsigned long long)s.count,
                     (unsigned long long)s.bytes, s.a, s.b, where.c_str(), local);
    }
}

std::uint16_t AwCart::word(std::uint32_t idx) const {
    // Flycast: ((u16*)RomPtr)[address % (RomSize / 2)]
    const std::uint32_t words = rom_.size() / 2;
    return words ? rom_.read16((idx % words) * 2) : std::uint16_t{0};
}

void AwCart::log_unhandled(bool write, std::uint32_t addr, unsigned size, std::uint32_t data) {
    (write ? unhandled_writes : unhandled_reads)++;
    ++unhandled_[addr];
    if (trace_ && unhandled_[addr] == 1)
        std::fprintf(trace_, "AWCART unhandled %s addr=%08x size=%u data=%x\n", write ? "write" : "read",
                     addr, size, data);
}

std::uint32_t AwCart::read(std::uint32_t addr, unsigned size) {
    if (addr == kPioData) {
        // Flycast lee RomPtr en bruto (cifrado). Aqui solo hay datos descifrados: ver la nota de
        // resultados. El juego solo la lee en el arranque (sondeo de banco).
        ++pio_reads;
        std::uint32_t roffset = epr_offset_ & 0x3FFFFFFu;
        if (roffset >= mpr_offset_ / 2)
            roffset += mpr_bank_ * 0x4000000u;
        const std::uint32_t v = (rom_.size() > roffset * 2u) ? rom_.read16(roffset * 2u) : 0u;
        if (trace_ && pio_reads <= 20)
            std::fprintf(trace_, "AWCART pio_read epr=%08x bank=%u -> %04x\n", epr_offset_, mpr_bank_, v);
        return v;
    }
    log_unhandled(false, addr, size, 0);
    return 0xFFFFu;
}

void AwCart::write(std::uint32_t addr, std::uint32_t data, unsigned size) {
    switch (addr) {
        case kEprOffsetH:
            epr_offset_ = (epr_offset_ & 0x0000FFFFu) | ((data & 0xFFFFu) << 16);
            recalc(Mode::Epr);
            break;
        case kEprOffsetL:
            epr_offset_ = (epr_offset_ & 0xFFFF0000u) | (data & 0xFFFFu);
            recalc(Mode::Epr);
            break;
        case kMprRecordIndex:
            mpr_record_index_ = static_cast<std::uint16_t>(data);
            recalc(Mode::MprRecord);
            break;
        case kMprFirstFileIndex:
            mpr_first_file_index_ = static_cast<std::uint16_t>(data);
            recalc(Mode::MprFile);
            break;
        case kMprFileOffsetH:
            mpr_file_offset_ = (mpr_file_offset_ & 0x0000FFFFu) | ((data & 0xFFFFu) << 16);
            recalc(Mode::MprFile);
            break;
        case kMprFileOffsetL:
            mpr_file_offset_ = (mpr_file_offset_ & 0xFFFF0000u) | (data & 0xFFFFu);
            recalc(Mode::MprFile);
            break;
        case kPioData:
            // Escritura a la placa (programacion CFI: no soportada). Con epr_offset == 0x7FFFFF
            // selecciona el banco de mask ROM. NO recalcula el DMA (igual que Flycast).
            if (epr_offset_ == 0x7FFFFFu) {
                mpr_bank_ = data & 3u;
                if (trace_)
                    std::fprintf(trace_, "AWCART bank=%u\n", mpr_bank_);
            }
            break;
        default:
            log_unhandled(true, addr, size, data);
            break;
    }
}

void AwCart::recalc(Mode mode) {
    mode_ = mode;
    switch (mode) {
        case Mode::Epr:
            dma_offset_ = epr_offset_ * 2u;
            dma_limit_ = mpr_offset_;
            break;
        case Mode::MprRecord:
            dma_offset_ = mpr_offset_ + static_cast<std::uint32_t>(mpr_record_index_) * 0x40u;
            dma_limit_ = std::min<std::uint32_t>(0x8000000u, rom_.size());
            break;
        case Mode::MprFile: {
            const std::uint32_t filedata_offs =
                (mpr_bank_ * kBankStride + mpr_offset_ + static_cast<std::uint32_t>(mpr_first_file_index_) * 0x40u + 8u) / 2u;
            dma_offset_ = static_cast<std::uint32_t>(word(filedata_offs)) |
                          (static_cast<std::uint32_t>(word(filedata_offs + 1)) << 16);
            dma_offset_ = (mpr_offset_ + dma_offset_ + mpr_file_offset_ * 2u) & 0x7FFFFFFu;
            dma_limit_ = std::min<std::uint32_t>(0x8000000u, rom_.size());
            break;
        }
    }
    if (dma_offset_ >= mpr_offset_) {
        const std::uint32_t bank_base = mpr_bank_ * kBankStride;
        dma_offset_ += bank_base;
        dma_limit_ = std::min<std::uint32_t>(dma_limit_ + bank_base, rom_.size());
    }
}

void AwCart::dma_begin(std::uint32_t dest, std::uint32_t len) {
    ++dma_starts;
    dma_start_offset_ = dma_offset_;
    if (mpr_bank_ == 3)
        ++bank3_dmas;
    auto& s = seen_[{static_cast<int>(mode_), dma_offset_}];
    ++s.count;
    s.bytes += len;
    if (mode_ == Mode::MprRecord)
        s.a = mpr_record_index_;
    else if (mode_ == Mode::MprFile) {
        s.a = mpr_first_file_index_;
        s.b = mpr_file_offset_;
    } else
        s.b = epr_offset_;
    if (trace_ && dma_starts <= 400)
        std::fprintf(trace_, "AWCART dma #%llu mode=%d dma=%08x limit=%08x bank=%u dest=%08x len=%x rec=%u first=%u foff=%08x epr=%08x\n",
                     (unsigned long long)dma_starts, static_cast<int>(mode_), dma_offset_, dma_limit_,
                     mpr_bank_, dest, len, mpr_record_index_, mpr_first_file_index_, mpr_file_offset_,
                     epr_offset_);
}

std::uint32_t AwCart::dma_read(std::uint8_t* dst, std::uint32_t want) {
    // Flycast GetDmaPtr: size = min(size, 32, dma_limit - dma_offset). Con dma_offset > limit
    // Flycast desborda (u32) y lee basura envuelta; aqui es "fin de ROM" (0 bytes).
    const std::uint32_t room = dma_offset_ < dma_limit_ ? dma_limit_ - dma_offset_ : 0u;
    const std::uint32_t size = std::min({want, 32u, room}) & ~1u;
    if (size == 0) {
        ++dma_past_end;
        if (trace_ && dma_past_end <= 20)
            std::fprintf(trace_, "AWCART dma past end dma=%08x limit=%08x bank=%u\n", dma_offset_,
                         dma_limit_, mpr_bank_);
        return 0;
    }
    const std::uint32_t w0 = dma_offset_ / 2u;
    for (std::uint32_t i = 0; i < size / 2u; ++i) {
        const std::uint16_t v = word(w0 + i);
        dst[2 * i] = static_cast<std::uint8_t>(v & 0xFF);
        dst[2 * i + 1] = static_cast<std::uint8_t>(v >> 8);
    }
    dma_offset_ += size;  // AdvancePtr
    dma_bytes += size;
    return size;
}

}  // namespace kofxi
