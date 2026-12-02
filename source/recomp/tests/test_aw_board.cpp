// Registros de placa AW (0x600280..) y mando AW por maple.
#include <cstdint>

#include "aw_board.h"
#include "aw_input.h"
#include "aw_pad.h"
#include "doctest.h"
#include "dream/runtime/system.h"

using kofxi::AwBoard;
using kofxi::AwPad;
using kofxi::ButtonScript;
using namespace dream::maple;

namespace {
struct BoardRig {
    std::uint8_t coins = 0;
    std::uint64_t now = 1000;
    AwBoard board{[this] { return coins; }, [this] { return now; }};
    std::uint32_t r(std::uint32_t off, unsigned sz = 1) { return board.read(AwBoard::kBase + off, sz); }
};
}  // namespace

TEST_CASE("awboard: sin monedas 0x600280 lee 0xF (activas en bajo)") {
    BoardRig b;
    CHECK(b.r(0x280) == 0xF);
    b.coins = 1;  // 1P
    CHECK(b.r(0x280) == 0xE);
    b.coins = 2;  // 2P
    CHECK(b.r(0x280) == 0xD);
    b.coins = 4 | 8;  // 3P y 4P (placa de expansion)
    CHECK(b.r(0x280) == 0x3);
    b.coins = 0xF;
    CHECK(b.r(0x280) == 0x0);
}

TEST_CASE("awboard: el pulso de moneda dura 100 ms de CPU aunque siga pulsada; soltar rearma") {
    BoardRig b;
    b.coins = 1;
    b.now = 1000;
    CHECK(b.r(0x280) == 0xE);
    b.now = 1000 + AwBoard::kCoinPulseCycles - 1;
    CHECK(b.r(0x280) == 0xE);  // todavia dentro de la ventana
    b.now = 1000 + AwBoard::kCoinPulseCycles;
    CHECK(b.r(0x280) == 0xF);  // pasaron 100 ms: la ficha ya "cayo"
    b.now += 5'000'000;
    CHECK(b.r(0x280) == 0xF);  // sigue pulsada pero no cuenta otra moneda
    b.coins = 0;
    CHECK(b.r(0x280) == 0xF);
    b.coins = 1;
    b.now += 10;
    CHECK(b.r(0x280) == 0xE);  // nueva pulsacion = nueva moneda
    CHECK(b.board.coin_pulses == 2);
}

TEST_CASE("awboard: 100 ms a 200 MHz son 20 000 000 ciclos") {
    static_assert(AwBoard::kCoinPulseCycles == 20'000'000ull);
    BoardRig b;
    b.coins = 1;
    b.now = 5;
    CHECK(b.r(0x280) == 0xE);
    b.now = 5 + 19'999'999;
    CHECK(b.r(0x280) == 0xE);
    b.now = 5 + 20'000'000;
    CHECK(b.r(0x280) == 0xF);
}

TEST_CASE("awboard: las fichas 1P y 2P son independientes") {
    BoardRig b;
    b.coins = 1;
    b.now = 100;
    CHECK(b.r(0x280) == 0xE);
    b.now = 100 + AwBoard::kCoinPulseCycles + 5;
    b.coins = 3;  // 2P se suma tarde: su ventana empieza ahora
    CHECK(b.r(0x280) == 0xD);  // 1P ya agoto la suya, 2P (bit1) activa
}

TEST_CASE("awboard: salto de la prueba de RAM opcional (primera lectura = 0)") {
    std::uint8_t coins = 0;
    AwBoard b([&] { return coins; }, [] { return std::uint64_t{5}; }, true);
    CHECK(b.read(AwBoard::kBase + 0x280, 1) == 0);
    CHECK(b.read(AwBoard::kBase + 0x280, 1) == 0xF);
}

TEST_CASE("awboard: 0x284, 0x288, 0x28C y lecturas no manejadas") {
    BoardRig b;
    b.board.write(AwBoard::kBase + 0x284, 0xA5, 1);
    CHECK(b.r(0x284) == 0xA0);  // solo la parte alta
    b.board.write(AwBoard::kBase + 0x288, 0x77, 1);
    CHECK(b.r(0x288) == 0);
    b.board.write(AwBoard::kBase + 0x28C, 0x5A, 1);
    CHECK(b.r(0x28C) == 0x5A);
    CHECK(b.board.digital_output() == 0x5A);
    CHECK(b.r(0x000) == 0xFF);
    CHECK(b.r(0x004) == 0xFF);
    CHECK(b.r(0x123) == 0xFF);
    // se repite cada 0x800
    b.coins = 1;
    CHECK(b.board.read(0x00600000 + 0x800 + 0x280, 1) == 0xE);
    CHECK(b.board.read(0x00600000 + 0x680, 1) == 0xFF);  // 0x680 no es un alias de 0x280
}

TEST_CASE("awboard: en el bus, 0x600280 y el vacio G2-ext") {
    dream::System sys;
    std::uint8_t coins = 2;
    AwBoard board([&] { return coins; }, [&] { return sys.sched.now(); });
    dream::mem::NullRegion g2;
    sys.memory.map_mmio(AwBoard::kBase, AwBoard::kEnd, &board);
    sys.memory.map_mmio(0x01000000u, 0x02000000u, &g2);
    CHECK(sys.memory.read8(0xA0600280u) == 0xD);
    CHECK(sys.memory.read8(0xA0600000u) == 0xFF);
    CHECK(sys.memory.read32(0xA1000400u) == 0);
    CHECK(sys.memory.faults().total() == 0);
}

TEST_CASE("awpad: correspondencia DC -> AW igual que awave_button_mapping de Flycast") {
    const std::uint16_t none = 0xFFFF;
    CHECK(kofxi::dc_to_aw_buttons(none) == 0xFFFF);
    auto only = [](unsigned dc_bit) { return static_cast<std::uint16_t>(0xFFFF & ~(1u << dc_bit)); };
    CHECK(kofxi::dc_to_aw_buttons(only(0)) == 0xFFFE);   // C -> BTN2 (bit0)
    CHECK(kofxi::dc_to_aw_buttons(only(1)) == 0xFFFD);   // B -> BTN1
    CHECK(kofxi::dc_to_aw_buttons(only(2)) == 0xFFFB);   // A -> BTN0
    CHECK(kofxi::dc_to_aw_buttons(only(3)) == 0xFFF7);   // Start
    CHECK(kofxi::dc_to_aw_buttons(only(4)) == 0xFFEF);   // Up
    CHECK(kofxi::dc_to_aw_buttons(only(7)) == 0xFF7F);   // Right
    CHECK(kofxi::dc_to_aw_buttons(only(10)) == 0xFBFF);  // X -> BTN3 (bit10)
    CHECK(kofxi::dc_to_aw_buttons(only(9)) == 0xFDFF);   // Y -> BTN4 (bit9)
    CHECK(kofxi::dc_to_aw_buttons(only(8)) == 0xFDFF);   // Z -> BTN4
    CHECK(kofxi::dc_to_aw_buttons(only(11)) == 0xFFFF);  // D = moneda: no llega por maple
    CHECK(kofxi::dc_to_aw_buttons(only(12)) == 0xDFFF);  // Up2 -> SERVICE (bit13)
    CHECK(kofxi::dc_to_aw_buttons(only(13)) == 0xBFFF);  // Down2 -> TEST (bit14)
}

TEST_CASE("awpad: direcciones opuestas se anulan") {
    const std::uint16_t ud = static_cast<std::uint16_t>(0xFFFF & ~((1u << 4) | (1u << 5)));
    const std::uint16_t lr = static_cast<std::uint16_t>(0xFFFF & ~((1u << 6) | (1u << 7)));
    CHECK(kofxi::dc_to_aw_buttons(ud) == 0xFFFF);
    CHECK(kofxi::dc_to_aw_buttons(lr) == 0xFFFF);
    const std::uint16_t ul = static_cast<std::uint16_t>(0xFFFF & ~((1u << 4) | (1u << 6)));
    CHECK(kofxi::dc_to_aw_buttons(ul) == 0xFFAF);
}

TEST_CASE("awpad: moneda = boton de moneda (DC D)") {
    CHECK(kofxi::dc_coin_pressed(0xFFFF & ~(1u << 11)));
    CHECK_FALSE(kofxi::dc_coin_pressed(0xFFFF));
    CHECK_FALSE(kofxi::dc_coin_pressed(0xFFFF & ~(1u << 2)));
}

TEST_CASE("awpad: tramas maple (DeviceRequest y GetCondition)") {
    std::uint16_t btn = 0xFFFF;
    AwPad pad([&] { return btn; });
    Payload info;
    CHECK(pad.handle(kDeviceRequest, nullptr, 0, info) == kDeviceStatus);
    const auto& b = info.bytes();
    REQUIRE(b.size() == 4 + 12 + 1 + 1 + 30 + 60 + 4);
    auto w = [&](std::size_t i) {
        return std::uint32_t(b[i]) | (b[i + 1] << 8) | (b[i + 2] << 16) | (std::uint32_t(b[i + 3]) << 24);
    };
    CHECK(w(0) == kInput);
    CHECK(w(4) == 0xFF663F00u);
    CHECK(b[16] == 0xFF);
    CHECK(pad.functions() == kInput);

    btn = 0xFFFF & ~(1u << 1);  // B
    Payload cond;
    const std::uint32_t arg = kInput;
    CHECK(pad.handle(kGetCondition, &arg, 1, cond) == kDataTransfer);
    const auto& c = cond.bytes();
    REQUIRE(c.size() == 12);
    CHECK(c[0] == 0x00);
    CHECK(c[3] == 0x01);  // funcion de entrada 0x01000000 (little-endian)
    CHECK(c[4] == 0xFD);  // BTN1 pulsado
    CHECK(c[5] == 0xFF);
    for (int i = 6; i < 12; ++i) CHECK(c[i] == 0x80);
    CHECK(pad.condition_reads == 1);

    Payload bad;
    const std::uint32_t other = kStorage;
    CHECK(pad.handle(kGetCondition, &other, 1, bad) == kUnknownFunction);
    CHECK(pad.handle(kGetCondition, nullptr, 0, bad) == kUnknownFunction);
    CHECK(pad.handle(kDeviceReset, nullptr, 0, bad) == kDeviceReply);
    CHECK(pad.handle(0x77, nullptr, 0, bad) == kUnknownCommand);
}

TEST_CASE("awpad: en el bus maple el Controller original sigue vivo y manda") {
    auto ctl = std::make_unique<Controller>();
    Controller* raw = ctl.get();
    AwPad pad([raw] { return raw->state.buttons; }, std::move(ctl));
    raw->state.buttons = 0xFFFF & ~(1u << 0);  // C: el Controller estandar de dream lo taparia
    Payload cond;
    const std::uint32_t arg = kInput;
    pad.handle(kGetCondition, &arg, 1, cond);
    CHECK(cond.bytes()[4] == 0xFE);
}

TEST_CASE("buttonscript: sintaxis de --press, nombres canonicos y 8 frames") {
    ButtonScript s("start@120,lp@120,coin@10,zz@5,blowback@1");
    CHECK(s.buttons_at(0) == 0xFFFF);
    CHECK(s.buttons_at(1) == static_cast<std::uint16_t>(~(1u << 0)));
    CHECK(s.buttons_at(10) == static_cast<std::uint16_t>(~(1u << 11)));
    CHECK(s.buttons_at(17) == static_cast<std::uint16_t>(~(1u << 11)));
    CHECK(s.buttons_at(18) == 0xFFFF);
    CHECK(s.buttons_at(119) == 0xFFFF);
    CHECK(s.buttons_at(120) == static_cast<std::uint16_t>(~((1u << 3) | (1u << 2))));
    CHECK(s.buttons_at(127) == static_cast<std::uint16_t>(~((1u << 3) | (1u << 2))));
    CHECK(s.buttons_at(128) == 0xFFFF);
    CHECK(ButtonScript("service@1,test@1").buttons_at(1) == static_cast<std::uint16_t>(~((1u << 12) | (1u << 13))));
    CHECK(ButtonScript("hp@1,lk@1,hk@1").buttons_at(1) == static_cast<std::uint16_t>(~((1u << 1) | (1u << 10) | (1u << 9))));
    CHECK(ButtonScript("").empty());
}
