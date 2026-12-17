// 0.9.19: limpieza de direcciones opuestas (CONTROLS > OPPOSITE DIRECTIONS).
#include <doctest.h>

#include "../../engine/render/include/dream/render/socd.h"

using namespace dream::render;

namespace {
constexpr std::uint16_t U = 1u << 4, D = 1u << 5, L = 1u << 6, R = 1u << 7, A = 1u << 2;
}

TEST_CASE("neutral cancels both axes and keeps the buttons") {
    SocdState s;
    CHECK(socd_clean(L | R | A, kSocdNeutral, s) == A);
    CHECK(socd_clean(U | D | R, kSocdNeutral, s) == R);
    CHECK(socd_clean(U | R, kSocdNeutral, s) == (U | R));
}

TEST_CASE("up priority: left + right neutral, up + down is up") {
    SocdState s;
    CHECK(socd_clean(U | D, kSocdUpPriority, s) == U);
    CHECK(socd_clean(L | R | D, kSocdUpPriority, s) == D);
    CHECK(socd_clean(U | D | L | R, kSocdUpPriority, s) == U);
}

TEST_CASE("last input wins while both are held, and lets go cleanly") {
    SocdState s;
    CHECK(socd_clean(L, kSocdLastInput, s) == L);
    CHECK(socd_clean(L | R, kSocdLastInput, s) == R);  // derecha llego despues
    CHECK(socd_clean(L | R, kSocdLastInput, s) == R);  // sigue mientras se mantienen
    CHECK(socd_clean(L | R, kSocdLastInput, s) == R);  // leer dos veces el mismo frame no cambia nada
    CHECK(socd_clean(L, kSocdLastInput, s) == L);      // se solto derecha
    CHECK(socd_clean(L | R, kSocdLastInput, s) == R);
    CHECK(socd_clean(R, kSocdLastInput, s) == R);
    CHECK(socd_clean(L | R, kSocdLastInput, s) == L);  // ahora izquierda es la nueva
    CHECK(socd_clean(0, kSocdLastInput, s) == 0);
    CHECK(socd_clean(L | R, kSocdLastInput, s) == 0);  // las dos en el mismo frame: neutral
    CHECK(socd_clean(U, kSocdLastInput, s) == U);
    CHECK(socd_clean(U | D, kSocdLastInput, s) == D);
}

TEST_CASE("off passes opposite directions through") {
    SocdState s;
    CHECK(socd_clean(L | R | U | D, kSocdOff, s) == (L | R | U | D));
}
