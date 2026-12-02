// Registros de la placa Atomiswave en area 0 (0x00600000..0x006007FF, se repiten cada 0x800).
// Modelo de Flycast core/hw/naomi/atomiswave.cpp (readMem_A0_006/writeMem_A0_006, GPL-2.0):
//   0x280 r  0000dcba  monedas: a/b = 1P/2P (JAMMA), c/d = 3P/4P, activas en BAJO
//   0x284 r/w          tipos de dispositivo maple de los buses 2 y 3 (ddcc0000); solo escribe 0xF0
//   0x288 r=0 / w=nop  ("Dolphin Blue" segun Flycast)
//   0x28C r/w          salida digital (lamparas / force feedback); solo se guarda
//   otras lecturas -> 0xFF (Flycast: "Unhandled read")
// Timing de moneda como Flycast: el pulso de una moneda dura como mucho 100 ms de CPU desde la
// primera lectura con la ficha pulsada (ggx15 necesita 4-5 lecturas pero no mas de una moneda por
// pulsacion); soltar la ficha rearma.
// NO se reproduce el "salto de la prueba de RAM" (la primera lectura de 0x280 devuelve 0 para
// engañar a la BIOS): aqui no hay BIOS, y ese 0 llegaria al juego como dos monedas.
// `first_read_zero` lo activa (tests).
#pragma once

#include <array>
#include <cstdint>
#include <functional>

#include "dream/runtime/mem/dc_memory.h"

namespace kofxi {

class AwBoard final : public dream::mem::MmioHandler {
public:
    static constexpr std::uint32_t kBase = 0x00600000u, kEnd = 0x00600800u;
    static constexpr std::uint64_t kCoinPulseCycles = 200'000'000ull / 10;  // 100 ms

    using CoinFn = std::function<std::uint8_t()>;  // bit i = chute i pulsada
    using NowFn = std::function<std::uint64_t()>;  // ciclos SH-4

    AwBoard(CoinFn coins, NowFn now, bool first_read_zero = false)
        : coins_(std::move(coins)), now_(std::move(now)), skip_pending_(first_read_zero) {}

    std::uint32_t read(std::uint32_t addr, unsigned size) override;
    void write(std::uint32_t addr, std::uint32_t value, unsigned size) override;

    std::uint8_t maple_devs() const noexcept { return maple_devs_; }
    std::uint8_t digital_output() const noexcept { return output_; }
    std::uint64_t coin_reads = 0, coin_pulses = 0, unhandled_reads = 0, unhandled_writes = 0;

private:
    CoinFn coins_;
    NowFn now_;
    bool skip_pending_;
    std::array<std::uint64_t, 4> chute_time_{};
    std::uint8_t maple_devs_ = 0, output_ = 0;
};

}  // namespace kofxi
