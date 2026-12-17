// 0.9.19: SOCD (Simultaneous Opposite Cardinal Directions). Un control tipo hitbox o un teclado puede mandar
// izquierda + derecha o arriba + abajo a la vez, algo que una palanca de arcade no puede. Se limpia aqui, antes de que
// el input llegue al juego, a la red o a una repeticion: cada PC usa su propio ajuste y la simulacion no cambia.
//   0 NEUTRAL     las dos opuestas se anulan (como una palanca), en los dos ejes
//   1 UP PRIORITY izquierda + derecha neutral; arriba + abajo = arriba (la convencion de los hitbox)
//   2 LAST INPUT  gana la ultima apretada; si llegan en el mismo frame, neutral
//   3 OFF         pasan las dos, como antes de 0.9.19
// Los bits son los del mando Maple: arriba 4, abajo 5, izquierda 6, derecha 7, activos en alto aqui.
#pragma once

#include <cstdint>

namespace dream::render {

enum : unsigned { kSocdNeutral = 0, kSocdUpPriority = 1, kSocdLastInput = 2, kSocdOff = 3, kSocdModes = 4 };

struct SocdState {
    std::uint16_t prev = 0;  // direcciones apretadas en la lectura anterior (sin limpiar)
    std::uint16_t win = 0;   // en LAST INPUT, la direccion que gano en cada eje mientras siguen las dos
};

namespace socd_detail {
inline std::uint16_t axis(std::uint16_t held, std::uint16_t a, std::uint16_t b, unsigned mode, bool prefer_a,
                          SocdState& s) {
    const std::uint16_t both = static_cast<std::uint16_t>(a | b);
    if ((held & both) != both) {
        s.win = static_cast<std::uint16_t>(s.win & ~both);
        return held;
    }
    std::uint16_t keep = 0;
    if (prefer_a) keep = a;
    else if (mode == kSocdLastInput) {
        const bool a_new = !(s.prev & a), b_new = !(s.prev & b);
        if (a_new && !b_new) keep = a;
        else if (b_new && !a_new) keep = b;
        else if (a_new && b_new) keep = 0;  // el mismo frame: neutral
        else keep = static_cast<std::uint16_t>(s.win & both);
        s.win = static_cast<std::uint16_t>((s.win & ~both) | keep);
    }
    return static_cast<std::uint16_t>((held & ~both) | keep);
}
}  // namespace socd_detail

// held: botones activos en alto. Devuelve los mismos botones con las direcciones limpias.
inline std::uint16_t socd_clean(std::uint16_t held, unsigned mode, SocdState& s) {
    constexpr std::uint16_t kUp = 1u << 4, kDown = 1u << 5, kLeft = 1u << 6, kRight = 1u << 7;
    constexpr std::uint16_t kDirs = kUp | kDown | kLeft | kRight;
    if (mode >= kSocdOff) {
        s.prev = static_cast<std::uint16_t>(held & kDirs);
        s.win = 0;
        return held;
    }
    std::uint16_t out = socd_detail::axis(held, kLeft, kRight, mode, false, s);
    out = socd_detail::axis(out, kUp, kDown, mode, mode == kSocdUpPriority, s);
    s.prev = static_cast<std::uint16_t>(held & kDirs);
    return out;
}

}  // namespace dream::render
