#include <doctest.h>
#include "dream/render/input_menu.h"
#include <cstdlib>
#include <fstream>
#include <tuple>
#include <vector>

// 9.13: el menu como el del port PS2 (dos columnas: acciones y categorias a la izquierda, opciones a la
// derecha). Las pruebas eligen las filas por su nombre, no por cuantas veces se baja.
namespace {
using dream::render::SystemMenu;
using dream::render::SystemSettings;
using dream::render::NetMenuStatus;

void pick(SystemMenu& m, const char* label) {
    INFO("fila: " << label);
    REQUIRE(m.select_label(label));
}
// Desde la columna izquierda, entra a una categoria.
void go(SystemMenu& m, const char* category) {
    pick(m, category);
    REQUIRE(m.activate() == SystemMenu::Action::None);
    REQUIRE(m.right_focus());
}
void draw_ok(const SystemMenu& m) {
    constexpr unsigned width = 640, height = 480;
    std::vector<std::uint32_t> pixels(width * height + 2, 0x12345678u);
    m.draw(pixels.data() + 1, width, width, height);
    CHECK(pixels.front() == 0x12345678u);
    CHECK(pixels.back() == 0x12345678u);
}
}  // namespace

TEST_CASE("the left column has RESUME, the categories (as in the PS2 port) and RESTART / QUIT") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    CHECK(menu.current_label() == "RESUME");
    for (const char* c : {"VIDEO", "ON-SCREEN INFO", "TRAINING", "PRACTICE", "GAME", "CONTROLS", "SYSTEM", "NETPLAY", "REPLAYS",
                          "RESTART GAME", "QUIT GAME"})
        CHECK(menu.select_label(c));
    CHECK_FALSE(menu.select_label("CHEATS"));  // ahora GAME
    menu.open(SystemSettings{});
    CHECK(menu.activate() == SystemMenu::Action::Close);  // RESUME
    // Las lineas no se eligen: de RESUME se baja directo a VIDEO, y hacia arriba se da la vuelta a QUIT GAME.
    menu.open(SystemSettings{});
    menu.move(1);
    CHECK(menu.current_label() == "VIDEO");
    menu.move(-2);
    CHECK(menu.current_label() == "QUIT GAME");
    draw_ok(menu);
}

TEST_CASE("right opens a category, left on a row without value goes back, Esc too") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    pick(menu, "TRAINING");
    CHECK(menu.adjust(-1) == SystemMenu::Action::None);  // izquierda en la columna izquierda: nada
    CHECK_FALSE(menu.right_focus());
    CHECK(menu.adjust(1) == SystemMenu::Action::None);   // derecha: entra
    CHECK(menu.right_focus());
    CHECK(menu.current_label() == "FRAME METER");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // con valor: lo cambia
    CHECK(menu.settings().frame_meter);
    pick(menu, "PAUSE");
    CHECK(menu.adjust(-1) == SystemMenu::Action::None);  // sin valor: vuelve
    CHECK_FALSE(menu.right_focus());
    CHECK(menu.current_label() == "TRAINING");           // en la categoria de la que salio
    menu.adjust(1);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "TRAINING");
    CHECK(menu.back() == SystemMenu::Action::Close);
}

TEST_CASE("TRAINING: meter position, speed, pause and one frame on, as in the PS2 port (9.13)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "TRAINING");
    pick(menu, "METER POSITION");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().meter_top);
    pick(menu, "SPEED");
    CHECK(menu.settings().speed == 100u);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().speed == 75u);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().speed == 25u);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().speed == 100u);
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().speed == 25u);
    pick(menu, "PAUSE");
    CHECK(menu.activate() == SystemMenu::Action::Pause);
    pick(menu, "ONE FRAME ON");
    CHECK(menu.activate() == SystemMenu::Action::FrameStep);
    draw_ok(menu);
}

TEST_CASE("TRAINING: meter and hitboxes; PRACTICE: JOIN P2, CONTROL, DUMMY and RECORDING pages, fight helpers") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "TRAINING");
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // FRAME METER
    CHECK(menu.settings().frame_meter);
    pick(menu, "HITBOXES");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().hitboxes);
    CHECK_FALSE(menu.select_label("JOIN P2"));  // 9.13: en PRACTICE
    CHECK(menu.back() == SystemMenu::Action::None);
    go(menu, "PRACTICE");
    CHECK(menu.current_label() == "JOIN P2");
    CHECK(menu.activate() == SystemMenu::Action::JoinP2);
    pick(menu, "CONTROL");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_swap);
    pick(menu, "DUMMY");
    CHECK(menu.activate() == SystemMenu::Action::None);  // pagina del muneco
    CHECK(menu.current_label() == "DUMMY");
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // OFF -> P1 -> P2
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_side == 2u);
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_side == 1u);
    pick(menu, "GUARD");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_guard == 2u);
    pick(menu, "GUARD TYPE");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_guard_type == 1u);
    pick(menu, "STANCE");
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);  // da la vuelta: JUMP BACK
    CHECK(menu.settings().dummy_stance == 4u);
    pick(menu, "REVERSAL");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_reversal == 1u);
    pick(menu, "REV TIMING");
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_offset == -1);
    draw_ok(menu);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve a TRAINING, en DUMMY
    CHECK(menu.current_label() == "DUMMY");
    pick(menu, "RECORDING");
    CHECK(menu.adjust(1) == SystemMenu::Action::None);  // derecha tambien abre la pagina
    CHECK(menu.current_label() == "SLOT");
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // SLOT 1 -> 2
    CHECK(menu.settings().rec_slot == 1u);
    pick(menu, "REC TYPE");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_type == 1u);
    pick(menu, "COUNTDOWN");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_countdown == 4u);
    pick(menu, "ALIGN");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_align == 1u);
    pick(menu, "PLAYBACK");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_playback == 1u);
    pick(menu, "RECORD");
    CHECK(menu.activate() == SystemMenu::Action::RecRecord);
    pick(menu, "PLAY");
    CHECK(menu.activate() == SystemMenu::Action::RecPlay);
    pick(menu, "CLEAR SLOT");
    CHECK(menu.activate() == SystemMenu::Action::None);  // pide confirmar
    CHECK(menu.current_label() == "REALLY CLEAR?");
    CHECK(menu.activate() == SystemMenu::Action::RecClear);
    draw_ok(menu);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve a PRACTICE, en RECORDING
    CHECK(menu.current_label() == "RECORDING");
    pick(menu, "P1 LIFE");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_health[0]);
    CHECK_FALSE(menu.select_label("TIME STOP"));  // 9.13: en GAME
    CHECK(menu.back() == SystemMenu::Action::None);
    go(menu, "GAME");  // las reglas de la partida (antes CHEATS)
    pick(menu, "TIME STOP");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_time_stop);
    pick(menu, "ALL BOSSES");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().unlock_bosses);
    pick(menu, "SAME CHARS");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().same_chars);
    pick(menu, "ROUND TIME");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_round_time == 10);
    CHECK_FALSE(menu.settings().cheat_time_stop);  // ROUND TIME y TIME STOP se excluyen (entre paginas)
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::Close);
}

TEST_CASE("restart and quit both require confirmation; the startup menu can launch") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    pick(menu, "RESTART GAME");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "REALLY RESTART?");
    CHECK(menu.activate() == SystemMenu::Action::Reset);
    pick(menu, "QUIT GAME");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Exit);
    menu.activate();  // arma QUIT
    menu.move(-1);    // moverse desarma
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.open(SystemSettings{}, true);  // el lanzador: START GAME arriba, sin RESTART
    CHECK(menu.current_label() == "START GAME");
    CHECK_FALSE(menu.select_label("RESTART GAME"));
    pick(menu, "START GAME");
    CHECK(menu.activate() == SystemMenu::Action::Launch);
}

TEST_CASE("SYSTEM: the graphics card cycles auto, integrated and dedicated, and is used at the next start") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "SYSTEM");
    pick(menu, "GRAPHICS CARD");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().gpu == 1);
    menu.adjust(1);
    CHECK(menu.settings().gpu == 2);
    menu.adjust(1);
    CHECK(menu.settings().gpu == 0);
    draw_ok(menu);
}

#ifdef KOFXI_WINDOWS_UI
TEST_CASE("VIDEO: full screen requests one toggle without rewriting game settings") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "VIDEO");
    CHECK(menu.current_label() == "FULL SCREEN");
    CHECK(menu.adjust(1) == SystemMenu::Action::ToggleFullscreen);
    CHECK(menu.adjust(-1) == SystemMenu::Action::ToggleFullscreen);
    CHECK(menu.activate() == SystemMenu::Action::ToggleFullscreen);
    CHECK_FALSE(menu.dirty());
}

TEST_CASE("VIDEO: window shape 16:9 by default, toggles to 4:3 and back (9.9.3)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    CHECK(menu.settings().window_wide);
    go(menu, "VIDEO");
    pick(menu, "WINDOW SHAPE");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().window_wide);
    CHECK(menu.dirty());
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().window_wide);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // Enter tambien
    CHECK_FALSE(menu.settings().window_wide);
    draw_ok(menu);
}

TEST_CASE("VIDEO: overlay image goes through kofxi.png, the built-in art and the other .png files (9.13)") {
    SystemMenu menu;
    menu.set_overlay_images({"kofxi.png", "mine.png"});
    menu.open(SystemSettings{});
    go(menu, "VIDEO");
    pick(menu, "OVERLAY IMAGE");
    CHECK(menu.settings().overlay_image.empty());  // el PNG del perfil
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().overlay_image == "builtin");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().overlay_image == "mine.png");  // kofxi.png no se repite
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().overlay_image.empty());
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().overlay_image == "mine.png");
    pick(menu, "P1 / P2 LABELS");
    CHECK(menu.settings().overlay_labels);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().overlay_labels);
    draw_ok(menu);
}
#endif

TEST_CASE("0.9.27 CONTROLS: PLAYER and DEVICE first, then what is done with them, as in the PS2 port") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    dream::render::CtlMenuStatus cs;
    cs.pad[1] = "Xbox 360 Controller";  // solo P2 tiene mando
    cs.deadzone = 25;
    menu.set_ctl_status(cs);
    go(menu, "CONTROLS");
    CHECK(menu.current_label() == "PLAYER");
    CHECK(menu.ctl_player() == 0);
    CHECK(menu.ctl_device() == 0);  // P1 sin mando: teclado
    CHECK(menu.adjust(1) == SystemMenu::Action::None);
    CHECK(menu.ctl_player() == 1);
    CHECK(menu.ctl_device() == 1);  // P2: su mando
    pick(menu, "DEVICE");
    menu.adjust(1);
    CHECK(menu.ctl_device() == 0);
    pick(menu, "CHANGE KEYS");
    CHECK(menu.activate() == SystemMenu::Action::Controllers);
    pick(menu, "QUICK REMAP");
    CHECK(menu.activate() == SystemMenu::Action::CtlRemap);
    pick(menu, "DEAD ZONE");
    CHECK(menu.adjust(1) == SystemMenu::Action::CtlBindings);
    CHECK(menu.ctl_deadzone() == 30);
    CHECK_FALSE(menu.select_label("TRIGGER RAMP"));  // no sirve en KOF XI: fuera del menu
    pick(menu, "SWAP CONTROLLERS");
    CHECK(menu.activate() == SystemMenu::Action::CtlSwap);
    CHECK(menu.select_label("MENU BUTTON"));
    CHECK(menu.select_label("OPPOSITE DIRECTIONS"));
    pick(menu, "TEST CONTROLLER");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.pad_test_open());
    CHECK(menu.pad_test_player() == 1);  // el jugador elegido arriba
    draw_ok(menu);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "TEST CONTROLLER");
    // QUICK REMAP (pantalla de prueba con el remapeo) vuelve a CONTROLS, en QUICK REMAP.
    menu.open_pad_test(1);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "QUICK REMAP");
    draw_ok(menu);
}

TEST_CASE("ON-SCREEN INFO: players, team names and input history") {
    SystemSettings st;
    CHECK(st.players_state() == 2);  // por defecto nombre + marcador, como antes
    st.set_players_state(1);
    CHECK(st.net_show_names);
    CHECK_FALSE(st.net_show_score);
    st.set_players_state(0);
    CHECK_FALSE(st.net_show_names);
    CHECK(st.players_state() == 0);
    SystemSettings legacy;  // un archivo viejo con nombres apagados y marcador encendido
    legacy.net_show_names = false;
    legacy.net_show_score = true;
    CHECK(legacy.players_state() == 0);
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "ON-SCREEN INFO");
    CHECK(menu.current_label() == "PLAYERS");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().players_state() == 0);  // 2 -> 0
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().players_state() == 1);
    pick(menu, "TEAM NAMES");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().team_names);
    pick(menu, "INPUT HISTORY");
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().input_history);
    CHECK_FALSE(menu.select_label("COMBO DAMAGE"));  // siempre visible en este port (9.9.3)
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "ON-SCREEN INFO");
    draw_ok(menu);
}

TEST_CASE("launcher draws into a bounded frame") {
    constexpr unsigned width = 640, height = 480;
    std::vector<std::uint32_t> pixels(width * height + 2, 0x12345678u);
    SystemMenu menu;
    menu.open(SystemSettings{}, true);
    menu.draw(pixels.data() + 1, width, width, height);
    CHECK(pixels.front() == 0x12345678u);
    CHECK(pixels.back() == 0x12345678u);
    if (const auto* path = std::getenv("KOFXI_MENU_TEST_IMAGE")) {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n640 480\n255\n";
        for (unsigned i = 1; i <= width * height; ++i) {
            const char rgb[] = {static_cast<char>(pixels[i]), static_cast<char>(pixels[i] >> 8),
                                static_cast<char>(pixels[i] >> 16)};
            out.write(rgb, 3);
        }
        REQUIRE(out.good());
    }
}

TEST_CASE("the mouse highlights the row under the pointer, in either column") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    constexpr unsigned width = 640, height = 480;
    std::vector<std::uint32_t> pixels(width * height);
    menu.draw(pixels.data(), width, width, height);
    CHECK_FALSE(menu.select_at(1, 1));  // fuera de las filas
    // Recorre el menu buscando la fila SYSTEM de la izquierda y una opcion de la derecha.
    bool left = false;
    for (int y = 0; y < static_cast<int>(height) && !left; y += 2)
        for (int x = 0; x < static_cast<int>(width) / 3 && !left; x += 4)
            if (menu.select_at(x, y) && menu.current_label() == "SYSTEM") left = true;
    CHECK(left);
    CHECK_FALSE(menu.right_focus());
    menu.draw(pixels.data(), width, width, height);  // a la derecha, SYSTEM en gris
    menu.activate();
    menu.draw(pixels.data(), width, width, height);
    bool right = false;
    for (int y = 0; y < static_cast<int>(height) && !right; y += 2)
        for (int x = static_cast<int>(width) / 2; x < static_cast<int>(width) && !right; x += 4)
            if (menu.select_at(x, y) && menu.current_label() == "MASTER VOLUME") right = true;
    CHECK(right);
    CHECK(menu.right_focus());
    // Un clic en la columna izquierda con el foco a la derecha vuelve a ella.
    for (int y = 0; y < static_cast<int>(height); y += 2)
        if (menu.select_at(90, y) && menu.current_label() == "VIDEO") break;
    CHECK_FALSE(menu.right_focus());
    CHECK(menu.current_label() == "VIDEO");
}

TEST_CASE("0.9.27 netplay: CREATE MATCH, JOIN MATCH, the waiting room and cancelling") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "NETPLAY");
    CHECK(menu.current_label() == "NAME");
    CHECK_FALSE(menu.select_label("MODE"));  // el rol ya no es un valor: son tres filas
    pick(menu, "CREATE MATCH");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_host);
    CHECK(menu.current_label() == "CREATE MATCH");  // el cursor queda en la accion
    pick(menu, "INPUT DELAY");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // AUTO -> AUTO LOW (0.9.17)
    CHECK(menu.settings().net_delay == dream::render::kNetDelayAutoLow);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // AUTO LOW -> 0
    CHECK(menu.settings().net_delay == 0);
    menu.adjust(1);
    menu.adjust(1);
    menu.adjust(1);
    CHECK(menu.settings().net_delay == 3);
    CHECK_FALSE(menu.select_label("MAX ROLLBACK"));  // en ADVANCED
    pick(menu, "ADVANCED");
    CHECK(menu.activate() == SystemMenu::Action::None);
    pick(menu, "MAX ROLLBACK");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_window == 7);
    CHECK(menu.select_label("ROUTER PORT"));
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "ADVANCED");
    pick(menu, "CREATE MATCH");
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    // Sala de espera: el codigo grande y COPY CODE AGAIN.
    NetMenuStatus st;
    st.state = 1;
    st.line1 = "WAITING FOR PLAYER 2";
    st.code = "K7Q29XM";
    st.code_copied = true;
    st.lan = "192.168.1.20";
    st.set_text = "FT5";
    menu.set_net_status(st);
    CHECK(menu.current_label() == "COPY CODE AGAIN");
    CHECK(menu.activate() == SystemMenu::Action::NetCopyCode);
    pick(menu, "CANCEL MATCH");
    draw_ok(menu);
    CHECK(menu.activate() == SystemMenu::Action::NetCancel);
    menu.set_net_status(NetMenuStatus{});  // cancelada: de vuelta en CREATE MATCH, en la accion
    CHECK(menu.current_label() == "CREATE MATCH");
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "CREATE MATCH");  // la fila de NETPLAY
    // Invitado: sin IP no conecta; la IP se teclea en su fila.
    pick(menu, "JOIN MATCH");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().net_host);
    CHECK(menu.wants_discovery());
    pick(menu, "HOST IP / CODE");
    menu.type_text("192.168.1.55\b");
    CHECK(menu.settings().net_address == "192.168.1.5");
    pick(menu, "CONNECT");
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    st = NetMenuStatus{};
    st.state = 1;
    menu.set_net_status(st);
    CHECK(menu.current_label() == "CANCEL");
    CHECK(menu.activate() == SystemMenu::Action::NetCancel);
    st = NetMenuStatus{};
    st.line1 = "COULD NOT CONNECT:";
    st.line2 = "NO ANSWER FROM THE HOST";
    menu.set_net_status(st);
    CHECK(menu.current_label() == "CONNECT");  // para intentar otra vez
    draw_ok(menu);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::Close);
}

TEST_CASE("during a netplay session the left column hides training, game and restart; leaving asks twice") {
    SystemMenu menu;
    NetMenuStatus st;
    st.state = 2;
    menu.set_net_status(st);
    menu.open(SystemSettings{});
    // 0.9.26: en partida F1 abre ya en NETPLAY, en la primera fila (SAY); BACK vuelve a la columna izquierda.
    CHECK(menu.right_focus());
    CHECK(menu.current_label() == "SAY");
    CHECK_FALSE(menu.select_label("BACK TO SELECT"));  // solo el anfitrion
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK_FALSE(menu.right_focus());
    CHECK_FALSE(menu.select_label("TRAINING"));
    CHECK_FALSE(menu.select_label("PRACTICE"));
    CHECK_FALSE(menu.select_label("GAME"));
    CHECK_FALSE(menu.select_label("RESTART GAME"));
    CHECK_FALSE(menu.select_label("REPLAYS"));
    go(menu, "NETPLAY");
    pick(menu, "LEAVE NETPLAY");
    CHECK(menu.activate() == SystemMenu::Action::None);  // primera pulsacion arma
    CHECK(menu.activate() == SystemMenu::Action::NetLeave);
    CHECK(menu.back() == SystemMenu::Action::None);
    pick(menu, "QUIT GAME");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Exit);
    go(menu, "SYSTEM");
    CHECK_FALSE(menu.select_label("BOARD TEST"));
}

TEST_CASE("netplay page draws into a bounded frame") {
    constexpr unsigned width = 640, height = 480;
    std::vector<std::uint32_t> pixels(width * height + 2, 0x12345678u);
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    s.net_address = "192.168.100.10";
    menu.open(s);
    go(menu, "NETPLAY");
    NetMenuStatus st;
    st.line1 = "COULD NOT CONNECT:";
    st.line2 = "EL ANFITRION NO RESPONDE EN 192.168.100.10:7000";
    menu.set_net_status(st);
    menu.draw(pixels.data() + 1, width, width, height);
    CHECK(pixels.front() == 0x12345678u);
    CHECK(pixels.back() == 0x12345678u);
    if (const auto* path = std::getenv("KOFXI_NETPLAY_TEST_IMAGE")) {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n640 480\n255\n";
        for (unsigned i = 1; i <= width * height; ++i) {
            const char rgb[] = {static_cast<char>(pixels[i]), static_cast<char>(pixels[i] >> 8),
                                static_cast<char>(pixels[i] >> 16)};
            out.write(rgb, 3);
        }
    }
}

TEST_CASE("host ip can be entered with arrows only") {
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    menu.open(s);
    go(menu, "NETPLAY");
    pick(menu, "JOIN MATCH");
    menu.activate();
    pick(menu, "HOST IP / CODE");
    CHECK(menu.activate() == SystemMenu::Action::None);  // entra a editar: 192.168.1.1
    CHECK(menu.settings().net_address == "192.168.1.1");
    menu.adjust(1);   // agrega un caracter (copia el anterior)
    menu.move(-1);    // sube: 1 -> 2
    CHECK(menu.settings().net_address == "192.168.1.12");
    menu.move(2);     // baja dos: 2 -> 0
    menu.adjust(-1);
    menu.move(1);     // 1 -> 0 (baja)
    CHECK(menu.settings().net_address == "192.168.1.00");
    menu.move(1);     // 0 -> espacio (borrar)
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // ENTER termina y limpia
    CHECK(menu.settings().net_address == "192.168.1.0");
}

// Fase 10.5: con flechas tambien se escriben las letras del codigo de partida.
TEST_CASE("a match code can be entered with arrows only") {
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    s.net_address = "9";
    menu.open(s);
    go(menu, "NETPLAY");
    pick(menu, "JOIN MATCH");
    menu.activate();
    pick(menu, "HOST IP / CODE");
    menu.activate();
    menu.move(-2);    // sube: 9 -> . -> A
    CHECK(menu.settings().net_address == "A");
    menu.move(-10);   // A -> L (sin I)
    CHECK(menu.settings().net_address == "L");
}

// Fase 11: REPLAYS lista las repeticiones de 10 en 10; Enter elige una.
TEST_CASE("replays page lists entries by pages and returns the picked index") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    std::vector<SystemMenu::ReplayRow> rows(13);
    for (int i = 0; i < 13; ++i) rows[static_cast<std::size_t>(i)].label = "R" + std::to_string(i);
    menu.set_replays(rows);
    go(menu, "REPLAYS");
    CHECK(menu.replays_page_open());
    CHECK(menu.current_label() == "R0");  // el cursor entra en la primera repeticion
    pick(menu, "R2");
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 2);
    menu.adjust(1);  // pagina 2: R10..R12
    CHECK(menu.current_label() == "R10");
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 10);
    menu.adjust(-1);  // pagina 1
    CHECK(menu.adjust(-1) == SystemMenu::Action::None);  // en la primera pagina, izquierda vuelve
    CHECK_FALSE(menu.replays_page_open());
    CHECK(menu.current_label() == "REPLAYS");
    go(menu, "REPLAYS");
    pick(menu, "SAVE REPLAYS");
    CHECK_FALSE(menu.settings().save_replays);  // 0.9.16: apagado por defecto
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().save_replays);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().save_replays);
    pick(menu, "REPLAY INFO");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // izquierda/derecha cambian el ajuste, no la pagina
    CHECK(menu.settings().replay_info);
    draw_ok(menu);
    // Al terminar una repeticion se vuelve a la lista con el cursor en ella.
    menu.open_replays(12);
    CHECK(menu.replays_page_open());
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 12);
    SystemMenu empty;  // sin repeticiones: un aviso bajo las dos filas
    empty.open(SystemSettings{});
    go(empty, "REPLAYS");
    CHECK(empty.current_label() == "SAVE REPLAYS");
    draw_ok(empty);
}

TEST_CASE("system page: BOARD TEST asks twice and hides during netplay (9.9.1)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "SYSTEM");
    pick(menu, "BOARD TEST");
    CHECK(menu.activate() == SystemMenu::Action::None);  // primera pulsacion: arma
    CHECK(menu.activate() == SystemMenu::Action::BoardTest);
}

TEST_CASE("left column: UPDATE appears with a newer version, asks twice, and falls back to the download page (9.9.1)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.set_version("9.9.1", "9.9.2");
    menu.set_update_state(true, "", false, false);
    pick(menu, "UPDATE GAME");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Update);
    draw_ok(menu);
    menu.set_update_state(true, "DOWNLOADING V9.9.2... 40%", true, false);  // ocupada: la fila se oculta
    CHECK_FALSE(menu.select_label("UPDATE GAME"));
    SystemMenu b;
    b.open(SystemSettings{});
    b.set_version("9.9.1", "9.9.2");
    b.set_update_state(true, "UPDATE FAILED: X", false, true);  // fallo: abre la pagina, sin confirmar
    pick(b, "DOWNLOAD PAGE");
    CHECK(b.activate() == SystemMenu::Action::OpenDownloadPage);
    SystemMenu c;  // sin version nueva: no hay fila
    c.open(SystemSettings{});
    CHECK_FALSE(c.select_label("UPDATE GAME"));
}

TEST_CASE("netplay: WATCH A MATCH asks for the host IP; each page picks its role (9.9.2, 0.9.27)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "NETPLAY");
    pick(menu, "WATCH A MATCH (BETA)");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().net_host);
    CHECK(menu.settings().net_watch);
    CHECK_FALSE(menu.wants_discovery());
    pick(menu, "HOST IP / CODE");
    menu.type_text("10.0.0.7");
    CHECK(menu.settings().net_address == "10.0.0.7");
    pick(menu, "WATCH THE MATCH");
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    NetMenuStatus st;
    st.state = 1;
    st.watching = true;
    menu.set_net_status(st);
    CHECK(menu.current_label() == "STOP WATCHING");
    CHECK(menu.activate() == SystemMenu::Action::NetCancel);
    menu.set_net_status(NetMenuStatus{});
    CHECK(menu.current_label() == "WATCH THE MATCH");
    CHECK(menu.back() == SystemMenu::Action::None);
    pick(menu, "CREATE MATCH");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // derecha tambien entra
    CHECK(menu.settings().net_host);
    CHECK_FALSE(menu.settings().net_watch);
}

TEST_CASE("NETPLAY > NETPLAY INFO: stats detail, spectator count and live info") {
    SystemMenu net;
    NetMenuStatus st;
    st.state = 2;
    net.set_net_status(st);
    net.open(SystemSettings{});
    CHECK(net.right_focus());  // 0.9.26: ya en NETPLAY
    pick(net, "NETPLAY INFO");
    CHECK(net.activate() == SystemMenu::Action::None);
    CHECK(net.current_label() == "STATS DETAIL");
    CHECK_FALSE(net.settings().net_full_stats);
    CHECK(net.activate() == SystemMenu::Action::Changed);
    CHECK(net.settings().net_full_stats);
    pick(net, "SPECTATOR COUNT");
    CHECK(net.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(net.settings().show_watchers);
    pick(net, "LIVE INFO");  // el mismo ajuste que REPLAY INFO
    CHECK(net.activate() == SystemMenu::Action::Changed);
    CHECK(net.settings().replay_info);
    CHECK(net.back() == SystemMenu::Action::None);  // vuelve a NETPLAY, en NETPLAY INFO
    CHECK(net.current_label() == "NETPLAY INFO");
    CHECK(net.dirty());
    draw_ok(net);
}

TEST_CASE("P2 NAME (offline) is edited in ON-SCREEN INFO with the pad or the keyboard (9.9.3)") {
    SystemSettings st;
    st.net_name = "PABLO";
    SystemMenu menu;
    menu.open(st);
    go(menu, "ON-SCREEN INFO");
    pick(menu, "P2 NAME");
    CHECK(menu.on_text_row());
    menu.type_text("rival");
    CHECK(menu.settings().p2_name == "RIVAL");
    CHECK(menu.settings().net_name == "PABLO");  // NAME de NETPLAY no se toca
    menu.type_text("\b\b\b\b\b");
    CHECK(menu.settings().p2_name.empty());
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.text_editing());
    CHECK(menu.settings().p2_name == "A");
    menu.move(-1);  // ARRIBA avanza: A -> B
    CHECK(menu.settings().p2_name == "B");
    draw_ok(menu);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.text_editing());
    CHECK(menu.settings().p2_name == "B");
}

TEST_CASE("the menu reopens on the page and row where it was closed") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "PRACTICE");
    pick(menu, "JOIN P2");
    menu.close();
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::JoinP2);  // sigue en PRACTICE, en la misma fila
    pick(menu, "RECORDING");
    CHECK(menu.activate() == SystemMenu::Action::None);
    pick(menu, "RECORD");
    menu.close();
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::RecRecord);  // reabre dentro de RECORDING
    menu.close(false);                                  // reinicio: vuelve al inicio
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::Close);   // RESUME
}

TEST_CASE("PRACTICE shows TAKE OVER rows while a replay plays") {
    SystemMenu menu;
    menu.set_replay_state(1);
    menu.open(SystemSettings{});
    go(menu, "PRACTICE");
    CHECK(menu.current_label() == "TAKE OVER");
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // P1 -> P2
    CHECK(menu.settings().take_side == 1u);
    CHECK(menu.activate() == SystemMenu::Action::TakeOver);
    pick(menu, "OTHER SIDE");
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // REPLAY -> DUMMY
    CHECK(menu.settings().take_other == 1u);
    menu.close(false);
    menu.set_replay_state(2);
    menu.open(menu.settings());
    go(menu, "PRACTICE");
    CHECK(menu.activate() == SystemMenu::Action::TakeRetry);
    pick(menu, "BACK TO REPLAY");
    CHECK(menu.activate() == SystemMenu::Action::TakeResume);
    pick(menu, "EXIT REPLAY");
    CHECK(menu.activate() == SystemMenu::Action::ReplayStop);
    draw_ok(menu);
}

TEST_CASE("9.13: the menu panel keeps one size on every page") {
    constexpr unsigned width = 1920, height = 1080;
    auto bounds = [&](const SystemMenu& m) {
        std::vector<std::uint32_t> px(width * height, 0x12345678u);
        m.draw(px.data(), width, width, height);
        const std::uint32_t outside = px[0];  // fuera del panel (oscurecido)
        unsigned x0 = 0;
        while (x0 < width && px[(height / 2) * width + x0] == outside) ++x0;
        int top = -1, bottom = -1;
        for (unsigned y = 0; y < height; ++y)
            if (px[y * width + x0] != outside) { if (top < 0) top = static_cast<int>(y); bottom = static_cast<int>(y); }
        return std::tuple<unsigned, int, int>{x0, top, bottom};
    };
    SystemMenu menu;
    menu.set_replay_state(2);
    menu.open(SystemSettings{});
    const auto home = bounds(menu);
    CHECK(std::get<1>(home) > 0);
    CHECK(std::get<2>(home) < static_cast<int>(height) - 1);
    for (const char* c : {"VIDEO", "ON-SCREEN INFO", "TRAINING", "PRACTICE", "GAME", "CONTROLS", "SYSTEM", "NETPLAY", "REPLAYS"}) {
        INFO("seccion: " << c);
        go(menu, c);
        CHECK(bounds(menu) == home);
        menu.back();
    }
}

TEST_CASE("9.13: a long page scrolls so the chosen row is always drawn (as in zn-fighters)") {
    constexpr unsigned width = 1920, height = 1080;
    std::vector<std::uint32_t> px(width * height, 0u);
    SystemMenu menu;
    menu.set_replay_state(2);  // PRACTICE con TAKE OVER: la pagina mas larga
    menu.open(SystemSettings{});
    go(menu, "PRACTICE");
    pick(menu, "P2 TAG 224");
    menu.draw(px.data(), width, width, height);
    bool found = false;  // la fila elegida se dibuja y el mouse la encuentra
    for (int y = 0; y < static_cast<int>(height) && !found; y += 4)
        for (int x = 600; x < 1400 && !found; x += 40)
            if (menu.select_at(x, y) && menu.current_label() == "P2 TAG 224") found = true;
    CHECK(found);
    pick(menu, "RETRY");  // vuelve arriba
    menu.draw(px.data(), width, width, height);
    found = false;
    for (int y = 0; y < static_cast<int>(height) && !found; y += 4)
        for (int x = 600; x < 1400 && !found; x += 40)
            if (menu.select_at(x, y) && menu.current_label() == "RETRY") found = true;
    CHECK(found);
}

TEST_CASE("0.9.24: QUICK CHAT MESSAGES are typed per direction and RESET MESSAGES puts the originals back") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    go(menu, "NETPLAY");
    pick(menu, "CHAT SETTINGS");
    CHECK(menu.activate() == SystemMenu::Action::None);
    pick(menu, "QUICK CHAT MESSAGES");
    CHECK(menu.activate() == SystemMenu::Action::None);  // abre la pagina, en UP
    CHECK(menu.current_label() == "UP");
    CHECK(menu.on_text_row());
    CHECK(dream::render::quick_phrase(menu.settings(), 0) == "ONE MORE?");
    // Sin texto propio se escribe sobre la de fabrica: retroceso la acorta.
    menu.type_text("\b\b\b\b\b\b\b\b\b");
    menu.type_text("rematch?");
    CHECK(menu.settings().net_phrases[0] == "REMATCH?");
    // ENTER la vacia para escribir otra; hasta 16 letras, sin '|'.
    menu.move(1);
    CHECK(menu.current_label() == "UP-RIGHT");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    menu.type_text("what a comeback|!!!!!");
    CHECK(menu.settings().net_phrases[1] == "WHAT A COMEBACK!");
    draw_ok(menu);
    // La de fabrica escrita igual queda como "sin cambio".
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    menu.type_text("THANKS");
    CHECK(menu.settings().net_phrases[2].empty());
    CHECK(dream::render::quick_phrase(menu.settings(), 2) == "THANKS");
    pick(menu, "RESET MESSAGES");
    CHECK(menu.activate() == SystemMenu::Action::None);  // pide confirmar
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_phrases[0].empty());
    CHECK(menu.settings().net_phrases[1].empty());
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "QUICK CHAT MESSAGES");
    CHECK(menu.dirty());
}

TEST_CASE("0.9.25: GAME > ARCADE BOARD holds free play and, once the board is known, attract sound and audio") {
    SystemMenu menu;
    SystemSettings s;
    menu.open(s);
    go(menu, "GAME");
    pick(menu, "ARCADE BOARD");
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "FREE PLAY");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().free_play);
    menu.move(1);
    CHECK(menu.current_label() == "ATTRACT SOUND");
    menu.activate();  // sin datos de la placa no cambia
    CHECK(menu.settings().board_attract_sound);
    draw_ok(menu);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.current_label() == "ARCADE BOARD");

    SystemMenu known;
    s.board_known = true;
    known.open(s);
    go(known, "GAME");
    pick(known, "ARCADE BOARD");
    known.activate();
    pick(known, "AUDIO");
    known.activate();
    CHECK_FALSE(known.settings().board_stereo);
    pick(known, "ATTRACT SOUND");
    known.activate();
    CHECK_FALSE(known.settings().board_attract_sound);
}

TEST_CASE("0.9.26: the host gets BACK TO SELECT in NETPLAY; it asks twice") {
    SystemMenu menu;
    NetMenuStatus st;
    st.state = 2;
    st.can_back_select = true;
    menu.set_net_status(st);
    menu.open(SystemSettings{});
    CHECK(menu.right_focus());
    pick(menu, "BACK TO SELECT");
    CHECK(menu.activate() == SystemMenu::Action::None);  // primera pulsacion arma
    CHECK(menu.current_label() == "REALLY GO BACK?");
    CHECK(menu.activate() == SystemMenu::Action::NetBackSelect);
    // Cerrado en otra pagina, vuelve a abrir en NETPLAY igual.
    CHECK(menu.back() == SystemMenu::Action::None);
    go(menu, "SYSTEM");
    menu.close();
    menu.open(SystemSettings{});
    CHECK(menu.right_focus());
    CHECK(menu.current_label() == "SAY");
    draw_ok(menu);
}

TEST_CASE("SYSTEM > REPORT A PROBLEM makes the report, opens its page with the steps and goes back to its row (0.9.28)") {
    SystemMenu menu;
    menu.open(SystemSettings{});
    REQUIRE(menu.select_label("SYSTEM"));
    menu.adjust(1);
    REQUIRE(menu.select_label("REPORT A PROBLEM"));
    CHECK(menu.activate() == SystemMenu::Action::CopyReport);
    menu.set_report_state(true, true);
    CHECK(menu.current_label() == "OPEN ISSUE PAGE");
    draw_ok(menu);
    CHECK(menu.activate() == SystemMenu::Action::ReportIssue);
    REQUIRE(menu.select_label("OPEN LOGS FOLDER"));
    CHECK(menu.activate() == SystemMenu::Action::ReportFolder);
    REQUIRE(menu.select_label("COPY REPORT AGAIN"));
    CHECK(menu.activate() == SystemMenu::Action::CopyReport);
    menu.back();
    CHECK(menu.current_label() == "REPORT A PROBLEM");
    // Flecha derecha sobre la fila tambien la abre (como ARCADE BOARD).
    CHECK(menu.adjust(1) == SystemMenu::Action::CopyReport);
    CHECK(menu.current_label() == "OPEN ISSUE PAGE");
}
