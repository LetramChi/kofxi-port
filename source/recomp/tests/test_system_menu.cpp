#include <doctest.h>
#include "dream/render/input_menu.h"
#include <cstdlib>
#include <fstream>
#include <vector>

TEST_CASE("the home menu offers Resume, System, Controllers, On-screen info, Training, Cheats, Netplay, Reset and Exit") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    CHECK(menu.activate() == SystemMenu::Action::Close);  // RESUME GAME
    menu.open(SystemSettings{});
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);  // SYSTEM
    CHECK(menu.back() == SystemMenu::Action::None);      // vuelve a SYSTEM
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::Controllers);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);  // ON-SCREEN INFO
    CHECK(menu.back() == SystemMenu::Action::None);      // vuelve al inicio, en ON-SCREEN INFO
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);  // TRAINING: primero FRAME METER
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().frame_meter);
    menu.move(1);  // HITBOXES
    CHECK_FALSE(menu.settings().hitboxes);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().hitboxes);
    menu.move(1);  // JOIN P2: une al jugador 2
    CHECK(menu.activate() == SystemMenu::Action::JoinP2);
    menu.move(1);  // CONTROL: NORMAL -> SWAP
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_swap);
    menu.move(1);  // DUMMY >: pagina del muneco
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // DUMMY: OFF -> P1 -> P2
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_side == 2u);
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_side == 1u);
    menu.move(1);  // GUARD: NO -> ALWAYS -> AFTER 1ST HIT
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_guard == 2u);
    menu.move(1);  // GUARD TYPE: STAND -> CROUCH
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_guard_type == 1u);
    menu.move(1);  // STANCE: STAND -> JUMP BACK (hacia la izquierda da la vuelta)
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().dummy_stance == 4u);
    menu.move(1);  // REVERSAL: OFF -> AFTER BLOCK
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_reversal == 1u);
    menu.move(1);  // REV TIMING: 0 -> -1
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_offset == -1);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve a TRAINING, en DUMMY
    menu.move(1);  // RECORDING >
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // SLOT 1 -> 2
    CHECK(menu.settings().rec_slot == 1u);
    menu.move(1);  // REC TYPE: NORMAL -> REVERSAL
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_type == 1u);
    menu.move(1);  // COUNTDOWN: 3 -> 4
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_countdown == 4u);
    menu.move(1);  // ALIGN: AUTO -> GO
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_align == 1u);
    menu.move(1);  // PLAYBACK: ONCE -> REPEAT
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().rec_playback == 1u);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::RecRecord);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::RecPlay);
    menu.move(1);  // CLEAR SLOT pide confirmar
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::RecClear);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve a TRAINING, en RECORDING
    menu.move(2);  // CPU STOP, P1 LIFE
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_health[0]);
    menu.move(6);  // P2 LIFE, P1/P2 SUPER, P1/P2 TAG, TIME STOP
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_time_stop);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve al inicio, en TRAINING
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);  // CHEATS: reglas de la partida
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().unlock_bosses);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().same_chars);
    menu.move(4);  // LDM ANY CHAR, STAGE, VS LIMIT, ROUND TIME
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().cheat_round_time == 10);
    CHECK_FALSE(menu.settings().cheat_time_stop);  // ROUND TIME y TIME STOP se excluyen (entre paginas)
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve a CHEATS
    CHECK(menu.back() == SystemMenu::Action::Close);
}

TEST_CASE("reset and exit both require confirmation; the startup menu can launch") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(8);  // RESET GAME (ON-SCREEN INFO, TRAINING, CHEATS, NETPLAY y REPLAYS van antes)
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Reset);
    menu.move(1);  // EXIT GAME
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Exit);
    menu.activate();          // arma EXIT
    menu.move(-1);            // moverse desarma
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(2);  // da la vuelta a RESUME y baja a SYSTEM
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::Close);
    menu.open(SystemSettings{}, true);
    menu.move(1);
    menu.activate();  // SYSTEM
    CHECK(menu.activate() == SystemMenu::Action::Launch);
}

TEST_CASE("the GPU choice cycles auto, integrated and dedicated") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(1);
    menu.activate();  // SYSTEM
    // DISPLAY MODE y WINDOW (solo Windows), SCALE, FILTER, TEXTURES, PRESENT, INPUT LAG, RUN-AHEAD, GPU.
#ifdef KOFXI_WINDOWS_UI
    menu.move(8);
#else
    menu.move(6);
#endif
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().gpu == 1);
    menu.adjust(1);
    CHECK(menu.settings().gpu == 2);
    menu.adjust(1);
    CHECK(menu.settings().gpu == 0);
}

#ifdef KOFXI_WINDOWS_UI
TEST_CASE("display controls request one toggle without rewriting game settings") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(1);
    menu.activate();  // SYSTEM: DISPLAY MODE es la primera fila
    CHECK(menu.adjust(1) == SystemMenu::Action::ToggleFullscreen);
    CHECK(menu.adjust(-1) == SystemMenu::Action::ToggleFullscreen);
    CHECK(menu.activate() == SystemMenu::Action::ToggleFullscreen);
    CHECK_FALSE(menu.dirty());
}

TEST_CASE("window shape: 16:9 by default, toggles to 4:3 and back (9.9.3)") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    CHECK(menu.settings().window_wide);
    menu.move(1);
    menu.activate();  // SYSTEM
    menu.move(1);     // WINDOW, justo bajo DISPLAY MODE
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().window_wide);
    CHECK(menu.dirty());
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().window_wide);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // Enter tambien
    CHECK_FALSE(menu.settings().window_wide);
    std::vector<std::uint32_t> px(640 * 480);
    menu.draw(px.data(), 640, 640, 480);
}
#endif

TEST_CASE("info panels: TEAM NAMES can be turned off (9.9.3)") {
    using namespace dream::render;
    SystemMenu menu;
    SystemSettings st;
    CHECK(st.team_names);
    menu.open(st);
    std::vector<SystemMenu::ReplayRow> rows(1);
    rows[0].label = "R0";
    menu.set_replays(rows);
    menu.move(3);  // ON-SCREEN INFO
    menu.activate();
    menu.move(3);  // FRAME ART, PLAYERS, P2 NAME, TEAM NAMES
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().team_names);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().team_names);
    std::vector<std::uint32_t> px(640 * 480);
    menu.draw(px.data(), 640, 640, 480);
}

TEST_CASE("info panels: PLAYERS cycles OFF, NAME, NAME + SCORE and keeps the old settings in step (9.9.3)") {
    using namespace dream::render;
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
    menu.move(3);     // ON-SCREEN INFO, en el inicio
    CHECK(menu.activate() == SystemMenu::Action::None);  // abre la pagina; el cursor parte en FRAME ART
    menu.move(1);     // PLAYERS
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().players_state() == 0);  // 2 -> 0
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().players_state() == 1);
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().players_state() == 0);
    CHECK(menu.back() == SystemMenu::Action::None);  // vuelve al inicio, con el cursor en ON-SCREEN INFO
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.settings().players_state() == 0);
    std::vector<std::uint32_t> px(640 * 480);
    menu.draw(px.data(), 640, 640, 480);
}

TEST_CASE("launcher draws into a bounded frame") {
    using namespace dream::render;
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

TEST_CASE("netplay page: host waits, join needs an address, connecting can be cancelled") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(6);  // NETPLAY
    CHECK(menu.activate() == SystemMenu::Action::None);
    // Anfitrion: NAME, MODE, INPUT DELAY, MAX ROLLBACK, OVERLAY, TEST CONTROLLER, WAIT FOR PLAYER 2, BACK.
    menu.move(2);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // AUTO -> 0
    CHECK(menu.settings().net_delay == 0);
    menu.adjust(1);
    menu.adjust(1);
    menu.adjust(1);
    CHECK(menu.settings().net_delay == 3);
    menu.move(1);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_window == 7);
    menu.move(3);
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    // Invitado: sin IP no conecta; la IP se teclea en su fila.
    menu.move(-5);  // MODE
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().net_host);
    menu.move(1);  // HOST IP / CODE
    menu.type_text("192.168.1.55\b");
    CHECK(menu.settings().net_address == "192.168.1.5");
    menu.move(3);  // OVERLAY, TEST CONTROLLER, CONNECT
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    NetMenuStatus st;
    st.state = 1;
    menu.set_net_status(st);  // al cambiar de estado el cursor vuelve a la primera fila
    menu.move(2);              // OVERLAY, TEST CONTROLLER, CANCEL
    CHECK(menu.activate() == SystemMenu::Action::NetCancel);
    CHECK(menu.back() == SystemMenu::Action::None);
    CHECK(menu.back() == SystemMenu::Action::Close);
}

TEST_CASE("during a netplay session the home menu hides cheats and reset; leaving asks twice") {
    using namespace dream::render;
    SystemMenu menu;
    NetMenuStatus st;
    st.state = 2;
    menu.set_net_status(st);
    menu.open(SystemSettings{});
    menu.move(1);  // NETPLAY
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(3);  // YOUR INPUT DELAY, OVERLAY, TEST CONTROLLER, LEAVE
    CHECK(menu.activate() == SystemMenu::Action::None);  // LEAVE: primera pulsacion arma
    CHECK(menu.activate() == SystemMenu::Action::NetLeave);
    CHECK(menu.back() == SystemMenu::Action::None);
    menu.move(4);  // RESUME, NETPLAY, SYSTEM, CONTROLLERS, ON-SCREEN INFO, EXIT: de NETPLAY a EXIT
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Exit);
}

TEST_CASE("netplay page draws into a bounded frame") {
    using namespace dream::render;
    constexpr unsigned width = 640, height = 480;
    std::vector<std::uint32_t> pixels(width * height + 2, 0x12345678u);
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    s.net_address = "192.168.100.10";
    menu.open(s);
    menu.move(6);  // NETPLAY
    menu.activate();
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
    using namespace dream::render;
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    menu.open(s);
    menu.move(6);  // NETPLAY
    menu.activate();  // NETPLAY
    menu.move(2);     // NAME, MODE, HOST IP / CODE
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
    using namespace dream::render;
    SystemMenu menu;
    SystemSettings s;
    s.net_host = false;
    s.net_address = "9";
    menu.open(s);
    menu.move(6);  // NETPLAY
    menu.activate();  // NETPLAY
    menu.move(2);     // HOST IP / CODE
    menu.activate();
    menu.move(-2);    // sube: 9 -> . -> A
    CHECK(menu.settings().net_address == "A");
    menu.move(-10);   // A -> L (sin I)
    CHECK(menu.settings().net_address == "L");
}

// Fase 11: REPLAYS lista las repeticiones de 10 en 10; Enter elige una y Esc vuelve a la fila REPLAYS.
TEST_CASE("replays page lists entries by pages and returns the picked index") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    std::vector<SystemMenu::ReplayRow> rows(13);
    for (int i = 0; i < 13; ++i) rows[static_cast<std::size_t>(i)].label = "R" + std::to_string(i);
    menu.set_replays(rows);
    menu.move(7);  // REPLAYS
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.replays_page_open());
    menu.move(2);
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 2);
    menu.adjust(1);  // pagina 2: R10..R12
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 10);
    menu.move(4);  // (OVERLAY) BACK: vuelve a la portada, con el cursor en REPLAYS
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK_FALSE(menu.replays_page_open());
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.replays_page_open());
    // 9.9: SAVE REPLAYS es la primera fila (el cursor entra en la primera repeticion).
    menu.move(-1);
    CHECK(menu.settings().save_replays);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().save_replays);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().save_replays);
    // Al terminar una repeticion se vuelve a la lista con el cursor en ella.
    menu.open_replays(12);
    CHECK(menu.replays_page_open());
    CHECK(menu.activate() == SystemMenu::Action::ReplayPlay);
    CHECK(menu.replay_pick() == 12);
    // En red no aparece.
    SystemMenu net;
    NetMenuStatus st;
    st.state = 2;
    net.set_net_status(st);
    net.open(SystemSettings{});
    net.move(5);  // RESUME, NETPLAY, SYSTEM, CONTROLLERS, ON-SCREEN INFO, EXIT
    CHECK(net.activate() == SystemMenu::Action::None);  // EXIT se arma, no hay REPLAYS
}

TEST_CASE("system page: BOARD TEST asks twice, sits above BACK and hides during netplay (9.9.1)") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(1);
    menu.activate();  // SYSTEM
    menu.move(-2);    // de la primera fila da la vuelta a BACK y sube a BOARD TEST
    CHECK(menu.activate() == SystemMenu::Action::None);  // primera pulsacion: arma
    CHECK(menu.activate() == SystemMenu::Action::BoardTest);
    menu.move(1);  // BACK
    CHECK(menu.activate() == SystemMenu::Action::None);

    SystemMenu net;
    NetMenuStatus st;
    st.state = 2;
    net.set_net_status(st);
    net.open(SystemSettings{});
    net.move(2);       // RESUME, NETPLAY, SYSTEM
    net.activate();
    net.move(-2);      // BACK y la fila anterior: FPS/VOLUMEN, no BOARD TEST
    CHECK(net.activate() != SystemMenu::Action::BoardTest);
}

TEST_CASE("home: UPDATE appears with a newer version, asks twice, and falls back to the download page (9.9.1)") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.set_version("9.9.1", "9.9.2");
    menu.set_update_state(true, "", false, false);
    menu.move(8);  // RESUME, SYSTEM, CONTROLLERS, ON-SCREEN INFO, TRAINING, CHEATS, NETPLAY, REPLAYS, UPDATE
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::Update);
    menu.set_update_state(true, "DOWNLOADING V9.9.2... 40%", true, false);  // ocupada: la fila se oculta
    menu.move(0);
    CHECK(menu.activate() != SystemMenu::Action::Update);
    SystemMenu b;
    b.open(SystemSettings{});
    b.set_version("9.9.1", "9.9.2");
    b.set_update_state(true, "UPDATE FAILED: X", false, true);  // fallo: abre la pagina, sin confirmar
    b.move(8);
    CHECK(b.activate() == SystemMenu::Action::OpenDownloadPage);
    SystemMenu c;  // sin version nueva: no hay fila, RESET sigue en su lugar
    c.open(SystemSettings{});
    c.move(8);
    CHECK(c.activate() == SystemMenu::Action::None);
    CHECK(c.activate() == SystemMenu::Action::Reset);
}

TEST_CASE("netplay: MODE cycles HOST, JOIN and WATCH, and WATCH asks for the host IP (9.9.2)") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(6);  // NETPLAY
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(1);  // MODE
    CHECK(menu.settings().net_host);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // JOIN
    CHECK_FALSE(menu.settings().net_host);
    CHECK_FALSE(menu.settings().net_watch);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // WATCH
    CHECK_FALSE(menu.settings().net_host);
    CHECK(menu.settings().net_watch);
    // WATCH: NAME, MODE, HOST IP / CODE, OVERLAY, TEST CONTROLLER, WATCH THE MATCH, BACK.
    menu.move(1);
    menu.type_text("10.0.0.7");
    CHECK(menu.settings().net_address == "10.0.0.7");
    menu.move(3);
    CHECK(menu.activate() == SystemMenu::Action::NetStart);
    // Mientras mira, la fila de abajo corta (STOP WATCHING).
    NetMenuStatus st;
    st.state = 1;
    st.watching = true;
    menu.set_net_status(st);
    menu.move(2);  // OVERLAY, TEST CONTROLLER, STOP WATCHING
    CHECK(menu.activate() == SystemMenu::Action::NetCancel);
    // De WATCH se vuelve a HOST, y hacia atras de HOST a WATCH.
    st = NetMenuStatus{};
    menu.set_net_status(st);
    menu.move(1);  // MODE
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_host);
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK(menu.settings().net_watch);
}

TEST_CASE("info by context: general info at home, netplay info in NETPLAY, replay info in REPLAYS") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    std::vector<SystemMenu::ReplayRow> rows(2);
    rows[0].label = "R0";
    rows[1].label = "R1";
    menu.set_replays(rows);
    // REPLAYS: REPLAY INFO es una fila directa, despues de las repeticiones.
    menu.move(7);  // REPLAYS
    CHECK(menu.activate() == SystemMenu::Action::None);
    REQUIRE(menu.replays_page_open());
    menu.move(2);  // R0 -> R1 -> REPLAY INFO
    CHECK(menu.settings().replay_info);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // izquierda/derecha cambian el ajuste, no la pagina
    CHECK_FALSE(menu.settings().replay_info);
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK(menu.settings().replay_info);
    CHECK(menu.replays_page_open());
    CHECK(menu.back() == SystemMenu::Action::None);  // al inicio
    // ON-SCREEN INFO (general): sin opciones de red ni de repeticiones.
    menu.open(SystemSettings{});
    menu.move(3);
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(4);  // INPUT HISTORY
    CHECK(menu.adjust(-1) == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.settings().input_history);
    menu.move(2);  // FPS + STATS -> BACK (no hay mas filas)
    CHECK(menu.activate() == SystemMenu::Action::None);  // BACK vuelve al inicio
    // NETPLAY > NETPLAY INFO: STATS DETAIL, SPECTATOR COUNT, LIVE INFO.
    SystemMenu net;
    NetMenuStatus st;
    st.state = 2;
    net.set_net_status(st);
    net.open(SystemSettings{});
    net.move(1);  // NETPLAY
    net.activate();
    net.move(1);  // YOUR INPUT DELAY -> NETPLAY INFO
    CHECK(net.activate() == SystemMenu::Action::None);
    CHECK_FALSE(net.settings().net_full_stats);
    CHECK(net.activate() == SystemMenu::Action::Changed);  // STATS DETAIL
    CHECK(net.settings().net_full_stats);
    net.move(1);  // SPECTATOR COUNT
    CHECK(net.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(net.settings().show_watchers);
    net.move(1);  // LIVE INFO (el mismo ajuste que REPLAY INFO)
    CHECK(net.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(net.settings().replay_info);
    CHECK(net.back() == SystemMenu::Action::None);  // vuelve a NETPLAY, en NETPLAY INFO
    CHECK(net.activate() == SystemMenu::Action::None);  // vuelve a entrar
    CHECK(net.dirty());
    std::vector<std::uint32_t> px(640 * 480);
    net.draw(px.data(), 640, 640, 480);
}

TEST_CASE("system menu: P2 NAME (offline) is edited in ON-SCREEN INFO with the pad or the keyboard (9.9.3)") {
    using namespace dream::render;
    SystemSettings st;
    st.net_name = "PABLO";
    SystemMenu menu;
    menu.open(st);
    menu.move(3);    // ON-SCREEN INFO
    menu.activate();
    menu.move(2);    // FRAME ART -> PLAYERS -> P2 NAME
    CHECK(menu.on_text_row());
    // Teclado: escribe directo, en mayusculas.
    menu.type_text("rival");
    CHECK(menu.settings().p2_name == "RIVAL");
    CHECK(menu.settings().net_name == "PABLO");  // NAME de NETPLAY no se toca
    menu.type_text("\b\b\b\b\b");
    CHECK(menu.settings().p2_name.empty());
    // Mando: ENTER edita, ARRIBA cambia la letra, ENTER termina.
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.text_editing());
    CHECK(menu.settings().p2_name == "A");
    menu.move(-1);  // ARRIBA avanza: A -> B
    CHECK(menu.settings().p2_name == "B");
    CHECK(menu.activate() == SystemMenu::Action::Changed);
    CHECK_FALSE(menu.text_editing());
    CHECK(menu.settings().p2_name == "B");
    CHECK(menu.settings().net_name == "PABLO");
    std::vector<std::uint32_t> px(640 * 480);
    menu.draw(px.data(), 640, 640, 480);
}

TEST_CASE("F2 reopens the menu on the page and row where it was closed") {
    using namespace dream::render;
    SystemMenu menu;
    menu.open(SystemSettings{});
    menu.move(4);                                       // TRAINING
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(2);                                       // JOIN P2
    menu.close();
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::JoinP2);  // sigue en TRAINING, en la misma fila
    menu.move(3);                                       // RECORDING >
    CHECK(menu.activate() == SystemMenu::Action::None);
    menu.move(5);                                       // RECORD
    menu.close();
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::RecRecord);  // reabre dentro de RECORDING
    menu.close(false);                                  // reinicio: vuelve al inicio
    menu.open(menu.settings());
    CHECK(menu.activate() == SystemMenu::Action::Close);   // RESUME GAME
}

TEST_CASE("TRAINING shows TAKE OVER rows while a replay plays") {
    using namespace dream::render;
    SystemMenu menu;
    menu.set_replay_state(1);
    menu.open(SystemSettings{});
    menu.move(4);  // TRAINING
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.adjust(1) == SystemMenu::Action::Changed);  // TAKE OVER: P1 -> P2
    CHECK(menu.settings().take_side == 1u);
    CHECK(menu.activate() == SystemMenu::Action::TakeOver);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::Changed);  // OTHER SIDE: REPLAY -> DUMMY
    CHECK(menu.settings().take_other == 1u);
    menu.close(false);
    menu.set_replay_state(2);
    menu.open(menu.settings());
    menu.move(4);
    CHECK(menu.activate() == SystemMenu::Action::None);
    CHECK(menu.activate() == SystemMenu::Action::TakeRetry);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::TakeResume);
    menu.move(1);
    CHECK(menu.activate() == SystemMenu::Action::ReplayStop);
}
