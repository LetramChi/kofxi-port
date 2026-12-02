// Guion de pulsaciones "boton@frame[,boton@frame...]" (cada una se mantiene 8 frames), la misma
// sintaxis que --press de dream-recomp, para el jugador 2 (KOFXI_PRESS_P2). Devuelve el estado de
// botones DC activo en bajo (el que consume AwPad). Nombres canonicos:
//   lp       = light punch  = boton fisico 1 = A del juego (DC A, bit 2)
//   hp       = heavy punch  = boton fisico 2 = C del juego (DC B, bit 1)
//   blowback = blowback     = boton fisico 3 = E del juego (DC C, bit 0)
//   lk       = light kick   = boton fisico 4 = B del juego (DC X, bit 10)
//   hk       = heavy kick   = boton fisico 5 = D del juego (DC Y, bit 9)
//   coin     = moneda       = DC D, bit 11 (no va por maple)
//   start up down left right service test
// Los nombres a/b/c/x/y/z/d eran del adaptador Dreamcast y quedan fuera de este parser.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace kofxi {

class ButtonScript {
public:
    static constexpr std::uint64_t kHoldFrames = 8;
    ButtonScript() = default;
    explicit ButtonScript(const std::string& spec) { parse(spec); }

    static std::uint16_t bit_for(const std::string& name) noexcept {
        static const struct {
            const char* n;
            std::uint16_t bit;
        } kNames[] = {{"blowback", 1u << 0}, {"hp", 1u << 1}, {"lp", 1u << 2},
                      {"start", 1u << 3},   {"up", 1u << 4},  {"down", 1u << 5},
                      {"left", 1u << 6},    {"right", 1u << 7},
                      {"hk", 1u << 9},      {"lk", 1u << 10}, {"coin", 1u << 11},
                      {"service", 1u << 12}, {"test", 1u << 13},
                      {"light_punch", 1u << 2}, {"heavy_punch", 1u << 1},
                      {"light_kick", 1u << 10}, {"heavy_kick", 1u << 9}};
        for (const auto& k : kNames)
            if (name == k.n)
                return k.bit;
        return 0;
    }

    void parse(const std::string& spec) {
        std::string rest = spec;
        while (!rest.empty()) {
            const std::size_t comma = rest.find(',');
            const std::string one = rest.substr(0, comma);
            rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
            const std::size_t at = one.find('@');
            if (at == std::string::npos)
                continue;
            const std::uint16_t bit = bit_for(one.substr(0, at));
            if (bit)
                events_.push_back({std::strtoull(one.c_str() + at + 1, nullptr, 0), bit});
        }
    }
    bool empty() const noexcept { return events_.empty(); }

    // Botones DC activos en bajo en `frame`.
    std::uint16_t buttons_at(std::uint64_t frame) const noexcept {
        std::uint16_t held = 0;
        for (const auto& [start, bit] : events_)
            if (frame >= start && frame < start + kHoldFrames)
                held |= bit;
        return static_cast<std::uint16_t>(0xFFFFu & ~held);
    }

private:
    std::vector<std::pair<std::uint64_t, std::uint16_t>> events_;
};

}  // namespace kofxi
