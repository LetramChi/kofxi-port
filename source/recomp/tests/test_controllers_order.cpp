// Orden de los botones en CONTROLLERS (ronda 5): START, COIN, A..E, direcciones y el resto.
// El archivo guarda cada control por nombre, asi que reordenar la pantalla no cambia lo guardado.
#include <vector>

#include "dream/render/input_menu.h"

#include "doctest.h"

using namespace dream::render;

TEST_CASE("CONTROLLERS lists Start, Coin, A-E, directions, then the rest") {
    const std::vector<PadControl> expected = {
        PadControl::Start, PadControl::Coin,
        PadControl::A, PadControl::X, PadControl::B, PadControl::Y, PadControl::C,
        PadControl::Up, PadControl::Down, PadControl::Left, PadControl::Right,
        PadControl::Service, PadControl::Test,
    };
    unsigned n = 0;
    for (const PadControl c : expected) {
        // Cada fila, desde un menu recien abierto, se enlaza a una tecla propia; la tecla debe
        // terminar en el control esperado para esa posicion.
        InputMenu m;
        m.open(Bindings::defaults());
        for (unsigned i = 0; i < n; ++i) m.move(1);
        m.activate();
        REQUIRE(m.awaiting());
        m.apply_capture(Binding{BindSource::Key, "F7", 1}, false);
        CHECK(m.bindings().keyboard[c].text() == "key:F7");
        ++n;
    }
}

// Ronda 6: Supr deja la fila sin asignar. La captura llega vacia y no cancelada; las demas filas
// no se tocan (antes, una captura vacia habria "liberado" todas las filas vacias, que da igual,
// pero una regla explicita evita sorpresas).
TEST_CASE("an empty capture clears only the row being edited") {
    InputMenu m;
    const Bindings d = Bindings::defaults();
    m.open(d);
    // Fila 0 de la lista de controles: START.
    m.activate();
    REQUIRE(m.awaiting());
    m.apply_capture(Binding{}, false);
    CHECK_FALSE(m.awaiting());
    CHECK_FALSE(m.bindings().keyboard[PadControl::Start].bound());
    CHECK(m.bindings().keyboard[PadControl::Start].text().empty());
    CHECK(m.bindings().keyboard[PadControl::Coin] == d.keyboard[PadControl::Coin]);
    CHECK(m.bindings().keyboard[PadControl::Test] == d.keyboard[PadControl::Test]);
    CHECK(m.dirty());
}

TEST_CASE("escape during a capture keeps the old binding") {
    InputMenu m;
    const Bindings d = Bindings::defaults();
    m.open(d);
    m.activate();
    m.apply_capture(Binding{}, true);
    CHECK(m.bindings().keyboard[PadControl::Start] == d.keyboard[PadControl::Start]);
}

TEST_CASE("a cleared row survives the bindings file round trip") {
    Bindings b = Bindings::defaults();
    b.keyboard[PadControl::Test] = Binding{};
    const Bindings back = Bindings::from_text(b.to_text());
    CHECK_FALSE(back.keyboard[PadControl::Test].bound());
    CHECK(back.keyboard[PadControl::Service] == b.keyboard[PadControl::Service]);
}
