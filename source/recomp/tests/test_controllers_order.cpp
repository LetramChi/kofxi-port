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
        // 0.9.27: CHANGE KEYS abre en el primer boton (START)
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
    // Fila 0 de la lista de controles: START (0.9.27: CHANGE KEYS abre ahi).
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

// Fase 10.5: con mando conectado DEVICE empieza en el mando del jugador (el teclado queda despues);
// sin mando, en el teclado. 0.9.27: abre en el primer boton, y arriba no se puede llegar a otras filas.
TEST_CASE("CHANGE KEYS starts on the player's gamepad and on the first button") {
    InputMenu m;
    m.open(Bindings::defaults(), {"KEYBOARD", "PAD UNO"});
    CHECK(m.device() == 1);
    m.activate();
    CHECK(m.awaiting());  // START pide una tecla
    m.apply_capture(Binding{}, true);
    for (int i = 0; i < 40; ++i) m.move(-1);  // da la vuelta sin pasar por filas de arriba
    CHECK(m.activate() != InputMenu::Action::QuickRemap);
    m.set_player(1);  // P2 sin mando
    CHECK(m.device() == 0);
    InputMenu k;
    k.open(Bindings::defaults());
    CHECK(k.device() == 0);
}
