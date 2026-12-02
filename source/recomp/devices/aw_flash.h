// Flash AMD de 1 Mbit de la BIOS Atomiswave (area 0, 0x00000000..0x0001FFFF; el juego la ve en
// 0xA0000000). Sectores de arranque arriba: 64K + 32K + 8K + 8K(protegido) + 16K. Es la memoria
// donde KOF XI guarda su "backup" (particiones GAME/USER, ver docs/decomp/bios/rom_regions.md).
//
// Referencia de comportamiento: Flycast core/hw/flashrom/flashrom.cpp (DCFlashChip::Write/Read8,
// GPL-2.0). Diferencias deliberadas (ver docs/research/2026-09-29-fase2-placa-io.md):
//   - Flycast, en Atomiswave, crea la flash con write_protect_size = 1 MB y compara direcciones
//     < 0x20000 contra ese limite, asi que en la practica NINGUNA escritura/borrado surte efecto.
//     Aqui la flash es escribible (excepto el sector SA3 0x1A000, que Flycast tambien protege) y
//     persiste en un archivo.
//   - Autoselect persiste hasta el comando de reset (en Flycast se consume tras una lectura).
//   - Toggle bits / data polling: durante una operacion las N primeras lecturas devuelven estado
//     (DQ7 = ~bit7 del dato al programar, 0 al borrar; DQ6 alterna; DQ5 = 0; DQ3 = 1 al borrar);
//     luego la operacion se completa. N = busy_reads (defecto 3).
#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>

#include "dream/runtime/mem/dc_memory.h"

namespace kofxi {

class AmdFlash {
public:
    static constexpr std::uint32_t kSize = 0x20000;
    static constexpr std::uint8_t kManufacturer = 0x04, kDeviceId = 0xB0;  // Flycast Read8
    enum class State : std::uint8_t {
        Read, Unlock1, Unlock2, Program, Erase0, Erase1, Erase2, Autoselect
    };
    struct Stats {
        std::uint64_t programs = 0, sector_erases = 0, chip_erases = 0, autoselects = 0,
                      resets = 0, bad_sequences = 0, protected_ops = 0, status_reads = 0,
                      flushes = 0, wide_writes = 0;
    };

    explicit AmdFlash(unsigned busy_reads = 3) : busy_reads_(busy_reads) { data_.fill(0xFF); }
    ~AmdFlash() { flush(); }

    // Persistencia: sin ruta, solo memoria. load() devuelve false si el archivo falta o no mide
    // kSize (el contenido queda como estaba). flush() escribe si hay cambios pendientes.
    void set_path(std::string p) { path_ = std::move(p); }
    bool load();
    bool flush();
    void set_trace(std::FILE* f) { trace_ = f; }
    // Origen de los accesos (PC del guest) para las trazas; opcional.
    void set_pc_source(std::function<std::uint32_t()> f) { pc_ = std::move(f); }

    std::uint8_t read8(std::uint32_t addr);
    void write8(std::uint32_t addr, std::uint8_t value);

    State state() const noexcept { return state_; }
    bool busy() const noexcept { return busy_kind_ != Busy::None; }
    const std::uint8_t* data() const noexcept { return data_.data(); }
    std::uint8_t* data() noexcept { return data_.data(); }
    void mark_dirty() noexcept { dirty_ = true; }
    Stats stats;

    // Sector (inicio, longitud) que contiene addr; fuera de rango -> longitud 0.
    static void sector_of(std::uint32_t addr, std::uint32_t& start, std::uint32_t& len) noexcept;
    static bool protected_sector(std::uint32_t addr) noexcept {
        return (addr & 0x1E000u) == 0x1A000u;  // SA3, factory (Flycast)
    }

public:
    void log(const char* what, std::uint32_t addr, std::uint32_t v);

private:
    enum class Busy : std::uint8_t { None, Program, SectorErase, ChipErase };
    static bool is_555(std::uint32_t a) noexcept {
        return (a & 0x7FFu) == 0x555u || (a & 0xFFFu) == 0xAAAu;
    }
    static bool is_2aa(std::uint32_t a) noexcept {
        return (a & 0x7FFu) == 0x2AAu || (a & 0xFFFu) == 0x555u;
    }
    void start_op(Busy kind, std::uint32_t addr, std::uint8_t value);
    void complete_op();

    std::array<std::uint8_t, kSize> data_;
    std::string path_;
    std::FILE* trace_ = nullptr;
    std::function<std::uint32_t()> pc_;
    unsigned busy_reads_;
    State state_ = State::Read;
    Busy busy_kind_ = Busy::None;
    std::uint32_t busy_addr_ = 0;
    std::uint8_t busy_value_ = 0;
    unsigned busy_left_ = 0;
    bool toggle_ = false;
    bool dirty_ = false;
    std::uint32_t unflushed_ = 0;
};

// El chip en el bus: registrado con DcMemory::map_mmio(0, kSize) (requiere el parche 0003, que
// deja a los manejadores MMIO tapar la ROM de area 0). Accesos anchos: las lecturas se componen
// byte a byte; las escrituras de 2/4 bytes se ignoran (como Flycast).
class AwFlashDevice final : public dream::mem::MmioHandler {
public:
    static constexpr std::uint32_t kBase = 0x00000000u, kEnd = AmdFlash::kSize;
    explicit AwFlashDevice(AmdFlash& chip) : chip_(chip) {}
    std::uint32_t read(std::uint32_t addr, unsigned size) override;
    void write(std::uint32_t addr, std::uint32_t value, unsigned size) override;

private:
    AmdFlash& chip_;
};

}  // namespace kofxi
