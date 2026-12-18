// 0.9.25: mandos estables (dream::render::PadSlots), sin SDL ni mandos de verdad.
#include "dream/render/pad_slots.h"

#include "doctest.h"

using dream::render::PadSlots;
using Pad = PadSlots::Pad;

TEST_CASE("pad slots: the first two pads take P1 and P2 in order") {
    PadSlots s;
    auto a = s.assign({{"A", 1}, {"B", 2}});
    CHECK(a[0] == 0);
    CHECK(a[1] == 1);
    CHECK(s.changes()[0] == PadSlots::Change::Connected);
    CHECK(s.changes()[1] == PadSlots::Change::Connected);
}

TEST_CASE("pad slots: P1 unplugged leaves P2 where it is, and P1 comes back to P1") {
    PadSlots s;
    s.assign({{"A", 1}, {"B", 2}});
    auto a = s.assign({{"B", 2}});  // antes: B pasaba a P1
    CHECK(a[0] == PadSlots::kNone);
    CHECK(a[1] == 0);
    CHECK(s.changes()[0] == PadSlots::Change::Disconnected);
    CHECK(s.changes()[1] == PadSlots::Change::None);
    a = s.assign({{"B", 2}, {"A", 7}});  // A vuelve con otro numero de conexion, al final de la lista
    CHECK(a[0] == 1);
    CHECK(a[1] == 0);
    CHECK(s.changes()[0] == PadSlots::Change::Reconnected);
}

TEST_CASE("pad slots: one pad that drops and comes back stays P1") {
    PadSlots s;
    s.assign({{"A", 1}});
    s.assign({});
    auto a = s.assign({{"A", 3}});
    CHECK(a[0] == 0);
    CHECK(a[1] == PadSlots::kNone);
    CHECK(s.changes()[0] == PadSlots::Change::Reconnected);
}

TEST_CASE("pad slots: another pad takes the first free slot, even a reserved one") {
    PadSlots s;
    s.assign({{"A", 1}});  // un solo mando, P1
    s.assign({});
    auto a = s.assign({{"C", 4}});  // otro mando (bateria): sigue siendo P1, el que se juega en red
    CHECK(a[0] == 0);
    CHECK(a[1] == PadSlots::kNone);
    CHECK(s.changes()[0] == PadSlots::Change::Connected);
    a = s.assign({{"C", 4}, {"A", 5}});  // vuelve A: P1 esta ocupado, va a P2
    CHECK(a[0] == 0);
    CHECK(a[1] == 1);

    PadSlots t;
    t.assign({{"A", 1}, {"B", 2}});
    t.assign({{"B", 2}});
    a = t.assign({{"B", 2}, {"C", 9}});  // B no se mueve; C toma P1
    CHECK(a[0] == 1);
    CHECK(a[1] == 0);
}

TEST_CASE("pad slots: two identical pads without serial keep their slots while connected") {
    PadSlots s;
    s.assign({{"X", 1}, {"X", 2}});
    auto a = s.assign({{"X", 2}});  // se va el de P1
    CHECK(a[0] == PadSlots::kNone);
    CHECK(a[1] == 0);
    a = s.assign({{"X", 2}, {"X", 6}});
    CHECK(a[0] == 1);
    CHECK(a[1] == 0);
}

TEST_CASE("pad slots: SWAP CONTROLLERS swaps the players and survives a reconnection") {
    PadSlots s;
    s.assign({{"A", 1}, {"B", 2}});
    s.swap();
    auto a = s.assign({{"A", 1}, {"B", 2}});
    CHECK(a[0] == 1);
    CHECK(a[1] == 0);
    s.assign({{"B", 2}});
    a = s.assign({{"B", 2}, {"A", 8}});
    CHECK(a[0] == 0);
    CHECK(a[1] == 1);  // A vuelve a P2, donde lo dejo el cambio
}

#include "dream/render/input_menu.h"

TEST_CASE("CONTROLLERS: SWAP CONTROLLERS row, and a player without a gamepad starts on the keyboard") {
    using dream::render::InputMenu;
    InputMenu m;
    m.open(dream::render::Bindings::defaults(), {"KEYBOARD", "", "PAD B"});  // P1 sin mando, P2 con mando
    CHECK(m.device() == 0);
    m.set_player(1);
    CHECK(m.device() == 1);
    m.set_player(0);
    m.focus_quick_rows(false);  // TEST CONTROLLER
    m.move(-3);                 // TRIGGER RAMP, DEAD ZONE, SWAP CONTROLLERS
    CHECK(m.activate() == InputMenu::Action::SwapPads);
    m.set_devices({"KEYBOARD", "PAD B", ""});
    m.set_player(0);
    CHECK(m.device() == 1);
}
