#include "kofxi_replay.h"
#include "aw_flash.h"

#include <cstring>
#include <filesystem>

namespace kofxi {

void AmdFlash::sector_of(std::uint32_t addr, std::uint32_t& start, std::uint32_t& len) noexcept {
    addr &= kSize - 1;
    if (addr < 0x10000u) {
        start = 0, len = 0x10000;  // SA0
    } else if (addr < 0x18000u) {
        start = 0x10000, len = 0x8000;  // SA1
    } else if (addr < 0x1A000u) {
        start = 0x18000, len = 0x2000;  // SA2
    } else if (addr < 0x1C000u) {
        start = 0x1A000, len = 0x2000;  // SA3 (protegido)
    } else {
        start = 0x1C000, len = 0x4000;  // SA4
    }
}

bool AmdFlash::load() {
    if (path_.empty())
        return false;
    std::FILE* f = std::fopen(path_.c_str(), "rb");
    if (!f)
        return false;
    std::array<std::uint8_t, kSize> tmp;
    const std::size_t n = std::fread(tmp.data(), 1, kSize, f);
    std::uint8_t extra;
    const bool exact = n == kSize && std::fread(&extra, 1, 1, f) == 0;
    std::fclose(f);
    if (!exact)
        return false;
    data_ = tmp;
    dirty_ = false;
    return true;
}

bool AmdFlash::flush() {
    if (!dirty_ || path_.empty())
        return true;
    // Fase 11: durante una repeticion la flash tiene la memoria de otra partida; no se escribe.
    if (kofxi_replay_flash_suspended())
        return true;
    // Escritura a un temporal y renombrado: un corte a mitad no deja una imagen truncada.
    const std::string tmp = path_ + ".tmp";
    std::FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f)
        return false;
    const bool ok = std::fwrite(data_.data(), 1, kSize, f) == kSize;
    std::fclose(f);
    if (!ok)
        return false;
    // std::rename() de la CRT no reemplaza un destino existente en Windows (falla);
    // std::filesystem::rename usa MoveFileEx(REPLACE_EXISTING) y si reemplaza.
    std::error_code ec;
    std::filesystem::rename(tmp, path_, ec);
    if (ec)
        return false;
    dirty_ = false;
    unflushed_ = 0;
    ++stats.flushes;
    return true;
}

void AmdFlash::log(const char* what, std::uint32_t addr, std::uint32_t v) {
    if (trace_)
        std::fprintf(trace_, "flash %s addr=%05x val=%x pc=%08x\n", what, addr, v, pc_ ? pc_() : 0u);
}

void AmdFlash::start_op(Busy kind, std::uint32_t addr, std::uint8_t value) {
    busy_kind_ = kind;
    busy_addr_ = addr;
    busy_value_ = value;
    busy_left_ = busy_reads_;
    toggle_ = false;
    state_ = State::Read;
    if (busy_left_ == 0)
        complete_op();
}

void AmdFlash::complete_op() {
    const Busy kind = busy_kind_;
    busy_kind_ = Busy::None;
    switch (kind) {
        case Busy::Program:
            data_[busy_addr_] &= busy_value_;  // la flash solo baja bits
            dirty_ = true;
            // Volcado periodico: un registro grande se programa byte a byte.
            if (++unflushed_ >= 4096)
                flush();
            break;
        case Busy::SectorErase: {
            std::uint32_t s, l;
            sector_of(busy_addr_, s, l);
            std::memset(&data_[s], 0xFF, l);
            dirty_ = true;
            flush();
            break;
        }
        case Busy::ChipErase: {
            std::uint8_t keep[0x2000];
            std::memcpy(keep, &data_[0x1A000], sizeof keep);
            data_.fill(0xFF);
            std::memcpy(&data_[0x1A000], keep, sizeof keep);
            dirty_ = true;
            flush();
            break;
        }
        case Busy::None:
            break;
    }
}

std::uint8_t AmdFlash::read8(std::uint32_t addr) {
    addr &= kSize - 1;
    if (busy_kind_ != Busy::None) {
        ++stats.status_reads;
        if (busy_left_ > 0) {
            --busy_left_;
            toggle_ = !toggle_;
            std::uint8_t v = toggle_ ? 0x40 : 0x00;  // DQ6
            if (busy_kind_ == Busy::Program)
                v |= (~busy_value_) & 0x80;  // DQ7 = complemento
            else
                v |= 0x08;  // DQ3: temporizador de borrado vencido; DQ7 = 0
            return v;
        }
        complete_op();
    }
    if (state_ == State::Autoselect) {
        switch (addr & 3u) {
            case 0: return kManufacturer;
            case 1: return kDeviceId;
            case 2: return protected_sector(addr) ? 1 : 0;
            default: return 0;
        }
    }
    return data_[addr];
}

void AmdFlash::write8(std::uint32_t addr, std::uint8_t v) {
    addr &= kSize - 1;
    if (busy_kind_ != Busy::None)
        complete_op();  // el juego siguio sin sondear: se termina la operacion pendiente
    if (v == 0xF0) {    // reset: en cualquier estado
        if (state_ != State::Read)
            ++stats.resets;
        state_ = State::Read;
        flush();
        return;
    }
    auto bad = [&](const char* w) {
        ++stats.bad_sequences;
        log(w, addr, v);
        state_ = State::Read;
    };
    switch (state_) {
        case State::Read:
        case State::Autoselect:
            if (v == 0xAA && is_555(addr))
                state_ = State::Unlock1;
            else if (state_ == State::Read)
                log("ignored", addr, v);  // escritura suelta en modo lectura
            break;
        case State::Unlock1:
            if (v == 0x55 && is_2aa(addr))
                state_ = State::Unlock2;
            else
                bad("bad-unlock2");
            break;
        case State::Unlock2:
            if (!is_555(addr)) {
                bad("bad-cmd-addr");
            } else if (v == 0xA0) {
                state_ = State::Program;
            } else if (v == 0x80) {
                state_ = State::Erase0;
            } else if (v == 0x90) {
                state_ = State::Autoselect;
                ++stats.autoselects;
            } else {
                bad("bad-cmd");
            }
            break;
        case State::Program:
            if (protected_sector(addr)) {
                ++stats.protected_ops;
                log("program-protected", addr, v);
                state_ = State::Read;
            } else {
                ++stats.programs;
                start_op(Busy::Program, addr, v);
            }
            break;
        case State::Erase0:
            if (v == 0xAA && is_555(addr))
                state_ = State::Erase1;
            else
                bad("bad-erase1");
            break;
        case State::Erase1:
            if (v == 0x55 && is_2aa(addr))
                state_ = State::Erase2;
            else
                bad("bad-erase2");
            break;
        case State::Erase2:
            if (v == 0x30) {
                if (protected_sector(addr)) {
                    ++stats.protected_ops;
                    log("erase-protected", addr, v);
                    state_ = State::Read;
                } else {
                    ++stats.sector_erases;
                    log("sector-erase", addr, v);
                    start_op(Busy::SectorErase, addr, v);
                }
            } else if (v == 0x10 && is_555(addr)) {
                ++stats.chip_erases;
                log("chip-erase", addr, v);
                start_op(Busy::ChipErase, addr, v);
            } else {
                bad("bad-erase-cmd");
            }
            break;
    }
}

std::uint32_t AwFlashDevice::read(std::uint32_t addr, unsigned size) {
    std::uint32_t v = 0;
    for (unsigned i = 0; i < size; ++i)
        v |= static_cast<std::uint32_t>(chip_.read8(addr + i)) << (8 * i);
    return v;
}

void AwFlashDevice::write(std::uint32_t addr, std::uint32_t value, unsigned size) {
    if (size != 1) {
        if (++chip_.stats.wide_writes <= 16)
            chip_.log(size == 2 ? "wide16" : "wide32", addr, value);
        return;
    }
    chip_.write8(addr, static_cast<std::uint8_t>(value));
}

}  // namespace kofxi
