// The binding screen: what it shows, what the keys do, and how it draws.
//
// Device-independent, so the navigation and the rebinding state machine are unit-tested without a
// window. The caller feeds it presses and captured inputs; it owns the Bindings and says when they
// need saving.
//
// The look is a white card with an orange banner and black type, which is of the period without
// reproducing anyone's mark. Hand-drawn rather than built on a general widget toolkit because the
// screen is a fixed list of nineteen rows, and a toolkit would mean a vendored dependency and an
// ADR for something that fits in a few hundred lines.
#pragma once

#include <array>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "dream/render/input.h"

namespace dream::render {

// An orange, a white and a near-black that reads as ink rather than as a hole in the card. A
// palette and a layout are not anybody's property; a logo is, so this screen carries none.
// Paleta del menu: variables (no constantes) para poder cambiar el tema en vivo (despues de la 9.11).
// kUiOrange = acento (titulo, cursor, avisos); kUiWhite = texto sobre el acento; kUiCard = fondo de la
// tarjeta (con alfa: la tarjeta puede dejar ver el juego); kUiInk = texto; kUiGrey = texto secundario
// y lineas. Tema "clasico oscuro" (despues de la 9.11): el naranja de siempre sobre una tarjeta carbon al
// 85% que deja ver el juego, con letras claras.
inline std::uint32_t kUiOrange = 0xFF2D8BEEu;  // RGBA, red in the low byte
// SystemSettings::net_delay: el retraso sale del ping. Al empezar lo elige el anfitrion; desde la 0.9.17
// cada lado lo vuelve a calcular para su control al empezar cada pelea y en cada KO (AUTO hasta 6
// cuadros, AUTO LOW hasta 2: menos retraso, mas correcciones).
constexpr unsigned kNetDelayAuto = 7;
constexpr unsigned kNetDelayAutoLow = 8;
constexpr bool net_delay_is_auto(unsigned d) { return d == kNetDelayAuto || d == kNetDelayAutoLow; }
inline std::uint32_t kUiWhite = 0xFFFFFFFFu;
inline std::uint32_t kUiCard = 0xD91E1818u;   // carbon (24, 24, 30) al 85%
inline std::uint32_t kUiInk = 0xFFECECECu;
inline std::uint32_t kUiGrey = 0xFF968C8Cu;
inline std::uint32_t kUiShade = 0x80000000u;  // oscurece el juego detras de la tarjeta (menos que antes: se ve)

class InputMenu {
public:
    // OpenPadTest / QuickRemap: abrir TEST CONTROLLER para el jugador elegido (fase 10.4), con el
    // remapeo rapido empezado en el segundo caso.
    enum class Action { None, Close, Save, OpenPadTest, QuickRemap, SwapPads };  // SwapPads: 0.9.25

    // `devices` es window.devices(): KEYBOARD y luego el mando de P1 y el de P2 ("" si no tiene). Si el jugador tiene
    // mando, DEVICE empieza en el mando (fase 10.5).
    void open(const Bindings& b, const std::vector<std::string>& devices = {});
    // 0.9.25: despues de SWAP CONTROLLERS o de conectar o desconectar un mando con la pantalla abierta.
    void set_devices(const std::vector<std::string>& devices);
    void close() { open_ = false; }
    bool is_open() const noexcept { return open_; }

    // Which device's bindings are being edited. Both are always live in play; this is the list the
    // screen shows.
    unsigned device() const noexcept { return device_; }
    unsigned player() const noexcept { return player_; }
    void set_player(unsigned p) noexcept {
        player_ = p > 1 ? 1 : p;
        device_ = pad_connected_[player_] ? 1 : 0;
    }
    void set_device(unsigned d) noexcept { device_ = d ? 1u : 0u; }  // 0.9.27: lo elige CONTROLS
    // Deja el cursor en TEST CONTROLLER o en QUICK REMAP (al volver de esa pantalla).
    void focus_quick_rows(bool remap) noexcept { row_ = remap ? kRemapRow : kTestRow; }

    const Bindings& bindings() const noexcept { return bindings_; }
    bool dirty() const noexcept { return dirty_; }
    void mark_saved() noexcept { dirty_ = false; }

    // True while the screen is waiting for a physical input to bind.
    bool awaiting() const noexcept { return awaiting_; }

    // Navigation. `devices` is how many device rows exist, so the device selector can wrap.
    void move(int delta);
    void adjust(int delta, unsigned device_count);  // left/right on the current row
    Action activate();                              // return/A on the current row
    void back();                                    // escape/B

    // The result of a capture the caller ran on our behalf.
    void apply_capture(const Binding& b, bool cancelled);

    void draw(std::uint32_t* rgba, unsigned pitch, unsigned width, unsigned height,
              const std::vector<std::string>& devices) const;

private:
    // Filas de arriba (con TEST CONTROLLER y QUICK REMAP a mano, fase 10.5), una por control, y abajo
    // RESET y BACK.
    enum Row : int { kPlayerRow = 0, kDeviceRow, kSwapRow, kDeadzoneRow, kRampRow, kTestRow, kRemapRow, kFirstBinding };
    int binding_count() const {
        int n = 0;
        for (unsigned i = 0; i < kPadControlCount; ++i)
            if (pad_control_menu_visible(static_cast<PadControl>(i))) ++n;
        return n;
    }
    int row_count() const { return kFirstBinding + binding_count() + 2; }
    int test_row() const { return kTestRow; }
    int remap_row() const { return kRemapRow; }
    int reset_row() const { return kFirstBinding + binding_count(); }
    int close_row() const { return reset_row() + 1; }
    bool on_binding(int row, PadControl& out) const;

    Bindings bindings_{};
    DeviceBindings& editing();
    const DeviceBindings& editing() const;

    bool open_ = false;
    bool awaiting_ = false;
    bool dirty_ = false;
    unsigned device_ = 0;  // 0 is the keyboard; anything else is the player's gamepad set
    unsigned player_ = 0;
    bool pad_connected_[2] = {false, false};
    int row_ = kFirstBinding;
    mutable int scroll_ = 0;  // 9.13: primera fila visible (la lista se desplaza, como en el menu)
};


// The main menu, system settings and cheats. Same card and keys as the binding
// screen, with its own rows. Kept apart from InputMenu because a binding row is a capture state
// machine and these rows are plain choices.
struct SystemSettings {
    unsigned scale = 1;     // 1..3, applied on the next launch
    bool smooth = false;    // magnify with bilinear rather than showing pixels as pixels
    bool sharp_plus = false;  // SHARP+: whole-number scale, only the remainder smoothed (fase 10.3)
    bool crt = false;         // CRT (0.9.15): scanlines and a light mask, as in the KOF XI PS2 port
    // Guest texture filtering. true keeps the TSP FilterMode the game asks for; false forces
    // nearest-neighbour in the host sampler (the Dreamcast port's bilinear-off look) without
    // touching guest code or state.
    bool bilinear = true;
    unsigned present = 0;   // 0 vsync, 1 immediate, 2 mailbox
    unsigned gpu = 0;       // 0 auto, 1 integrada, 2 dedicada; se aplica al proximo inicio
    unsigned master_volume = 10;  // volumen general del host, 0 (mudo) a 10; curva cuadratica
    bool show_fps = false;
    // Orden de cuadro de baja latencia (fase 9.5): el cuadro se presenta apenas el juego lo termina y la
    // espera del ritmo va antes de leer los controles. false: el orden clasico (esperar, presentar, leer).
    bool low_latency = true;
    // Run-ahead sin red (fase 9.6): 0 apagado, 1-2 cuadros. KOF XI dibuja un golpe 2 cuadros despues
    // de leerlo (el port ya muestra cada dibujo al instante, sin el cuadro extra del doble bufer de la
    // placa); cada cuadro de run-ahead quita uno (cuesta emular ese cuadro de mas en cada cuadro).
    unsigned run_ahead = 0;
    // Marco PNG (overlay) en pantalla completa. overlay_set: el ajuste se guardo alguna vez desde el
    // menu y manda sobre mostrar_overlay del perfil.
    bool overlay = true;
    bool overlay_set = false;
    // Forma de la ventana (9.9.3): true = 16:9, con el juego 4:3 al centro y el marco (overlay) a los
    // lados; false = 4:3, el cuadro del juego solo. Es la forma con que se abre la ventana y a la que
    // vuelve al salir de pantalla completa; arrastrar el borde la cambia a mano sin tocar este ajuste.
    bool window_wide = true;
    // Desbloquea todos los luchadores (time release + jefes), como el port AllFighters de Darksoft.
    // Se aplica en el runtime del juego; off por defecto.
    bool unlock_bosses = false;
    bool free_play = false;          // 0.9.24: GAME > FREE PLAY (la placa en juego libre, solo sin red)
    // 0.9.25 (S1): GAME > ARCADE BOARD. Reflejan la placa (respaldo SXA_SYSTEM_SETTING); no van al archivo: el port
    // los carga del juego al abrir el menu y, al cambiarlos, los escribe en la RAM y en el respaldo de la placa.
    bool board_attract_sound = true;  // advertise 0
    bool board_stereo = true;         // audio 1
    bool board_known = false;         // los valores de arriba vienen de la placa (el juego ya cargo su respaldo)
    // 0.9.25 (S3): contadores de la placa (SX_CREDIT y la contabilidad SX_BOOKKEEP), solo para mostrar.
    unsigned board_credits = 0, board_coins = 0, board_games = 0;
    // Etapa forzada: 0 = automatica, 1..9 = 00_CAMBODIA .. 08_BOSS2 (byte 0x8C2179A0).
    unsigned cheat_stage = 0;
    // Límite de victorias del versus (byte 0x8C369E13): 0 = el de los ajustes del juego, 1..5 = SIN LIMITE, 10, 20, 30
    // o EVENT (código 4 de VS MODE: tras cada victoria se dispara el «límite alcanzado»).
    unsigned cheat_vs_limit = 0;
    // Permite repetir un personaje dentro del equipo (flag de debug PS SAME del juego).
    bool same_chars = false;
    // Cheats de entrenamiento: opt-in y off por defecto. Se aplican en el runtime una vez por
    // frame; no forman parte de la aceptación del port.
    bool cheat_health[2] = {false, false};    bool cheat_super[2] = {false, false};
    bool cheat_tag[2] = {false, false};
    bool cheat_p2_ko = false;
    bool cheat_p1_ko = false;  // con cheat_p2_ko forma ONE HIT KILL: OFF / P1 / P2 / BOTH
    // 0.9.17: con que se abre el menu desde el mando, ademas de Guide (que siempre lo abre): 0 solo GUIDE, 1 SELECT
    // + RB (el de antes), 2 SELECT + START (como el port PS2).
    unsigned menu_button = 0;
    // 0.9.19: direcciones opuestas a la vez (socd.h): 0 NEUTRAL, 1 UP PRIORITY, 2 LAST INPUT, 3 OFF.
    unsigned socd = 0;
    unsigned cheat_judge = 0;        // judgement fijo: 0 off, 1 gana P1 (+90), 2 empate (0), 3 gana P2 (-90)
    unsigned cheat_round_time = 0;   // tope del reloj de ronda en segundos; 0 = sin tope
    bool cheat_time_stop = false;    // reloj de ronda congelado (flag de debug Time Stop)
    bool cheat_select_free = false;  // seleccion de personajes, lider y orden sin limite de tiempo
    bool cheat_ldm_any = false;      // LDM con cualquier personaje, no solo el líder (flag L CMD FREE)
    bool cheat_cpu_stop = false;     // la CPU no hace nada (flag de debug Seq Stop)
    // NETPLAY (fase 9.3): lo ultimo que se uso, para no escribirlo cada vez.
    bool net_host = true;            // anfitrion (jugador 1) o invitado (jugador 2)
    bool net_watch = false;          // con net_host apagado: mirar como espectador (9.9.2) en vez de jugar
    std::string net_address;         // IP del anfitrion, para unirse
    unsigned net_delay = kNetDelayAuto;  // retraso de entrada: 0..6, o automatico segun el ping (anfitrion)
    unsigned net_set = 0;            // 0.9.20: set que propone el anfitrion: 0 casual, 3, 5 o 10 (first to)
    bool net_upnp = true;            // 0.9.21: pedir al router que abra el puerto (NAT-PMP / UPnP) al jugar por internet
    unsigned net_wheel = 0;          // 0.9.24: boton de la rueda de frases en red: 0 SELECT, 1 R3, 2 L3, 3 OFF
    // 0.9.24: las 8 frases rapidas (rueda del mando y QUICK MESSAGE), arriba y en sentido horario. Vacia: la de
    // fabrica (quick_phrase). En el archivo: net_phrases=GG|NICE|... (8 campos).
    std::array<std::string, 8> net_phrases{};
    bool net_chat = true;            // 0.9.20: mostrar el chat de la partida
    unsigned net_window = 6;         // rollback maximo en cuadros, 4..8 (lo decide el anfitrion)
    std::vector<std::string> net_recent;  // ultimas IPs a las que se unio (hasta 5, la mas nueva primero)
    std::vector<std::string> net_recent_names;  // nombre del rival de cada IP reciente (puede ir vacio)
    // Nombre del jugador en red (fase 9.4): hasta 24 caracteres A-Z 0-9 espacio - . | (boot_main pone
    // el del PC si esta vacio).
    std::string net_name;
    std::string update_skip;  // 0.9.26: version nueva que el jugador eligio no instalar (SKIP THIS VERSION); config
    std::string p2_name;          // 9.9.3: nombre del jugador 2 sin red (vacio: PLAYER 2)
    // Overlay de la partida en red (fase 9.4b), como las opciones de Fightcade: nombres, marcador y el
    // detalle de la linea de FPS y red (que se enciende con show_fps / F10).
    bool net_show_names = true;   // F7
    bool net_show_score = true;
    bool net_full_stats = false;  // segunda linea: variacion del ping y rollback
    bool combo_damage = true;     // dano del combo bajo HIT COMBO (fase 10.3): parte del juego, siempre visible
    bool save_replays = false;    // SAVE REPLAYS (9.9; apagado por defecto desde 0.9.16): graba cada pelea en replays/ (sin red y en red)
    // 9.9.2: lo que se ve encima al mirar una repeticion o una partida en vivo, y el aviso de quien mira.
    bool show_watchers = true;    // "N WATCHING" / "<NOMBRE> IS WATCHING" para los jugadores
    bool stream_files = false;    // 0.9.26: nombres y marcador en la carpeta stream/ (archivos de texto para OBS)
    bool replay_info = false;     // (apagado por defecto desde 0.9.16) linea REPLAY/LIVE con nombres, tiempo y ayuda (OUT OF SYNC se ve igual)
    bool input_history = true;    // cuadro de direcciones y botones de cada jugador
    // Medidor de cuadros (despues de la 9.11): arranque, activo, recuperacion y ventaja abajo, como el de
    // Street Fighter 6. Solo sin red y al ver una repeticion.
    bool frame_meter = false;
    // Visor de cajas (TRAINING > HITBOXES): ataque, cuerpo, guardia, agarre y empuje sobre el juego. Solo sin
    // red y al ver una repeticion.
    bool hitboxes = false;
    // 0.9.15 (como el port PS2): TRAINING > BOXES WITH PICTURE. Encendido, las cajas van un cuadro atras, el que se
    // ve; apagado, como las deja el juego al final del cuadro (un cuadro adelante de la imagen). Se guarda.
    bool hitbox_sync = true;
    // 9.13 (como el port PS2): TRAINING > METER POSITION, abajo (sobre las barras de poder) o arriba (bajo las
    // de vida). Se guarda.
    bool meter_top = false;
    // TRAINING > SPEED: 100, 75, 50 o 25 %, solo sin red y solo en esta corrida (no se guarda).
    unsigned speed = 100;
    // Muneco de practica (TRAINING > DUMMY): lado (0 apagado, 1 P1, 2 P2, 3 ambos), guardia (0 no, 1 siempre,
    // 2 despues del 1er golpe, 3 al azar), tipo de guardia (0 de pie, 1 agachado) y postura (0 de pie,
    // 1 agachado, 2 saltando). Solo sin red; se maneja simulando el control de ese lado.
    unsigned dummy_side = 0;
    unsigned dummy_guard = 0;
    unsigned dummy_guard_type = 0;
    unsigned dummy_stance = 0;   // 0 de pie, 1 agachado, 2 salto, 3 salto adelante, 4 salto atras
    bool dummy_swap = false;     // CONTROL SWAP: tu mando maneja a P2
    // Grabacion (TRAINING > RECORDING): casilla 0..3, reproduccion (0 una vez, 1 repetir, 2 al azar,
    // 3 al azar repitiendo), REVERSAL (0 no, 1 tras bloquear, 2 tras un golpe, 3 los dos) y atajo de seleccion.
    unsigned rec_slot = 0;
    unsigned rec_playback = 0;
    unsigned rec_reversal = 0;   // 0 no, 1 tras bloquear, 2 tras un golpe, 3 al levantarse, 4 todo
    bool rec_hotkey = true;
    unsigned rec_type = 0;       // tipo de la proxima grabacion: 0 NORMAL, 1 REVERSAL (cuenta 3, 2, 1, GO)
    unsigned rec_countdown = 3;  // segundos de cuenta (0..5)
    int rec_offset = 0;          // ajuste fino del reversal en cuadros (-5..5)
    unsigned rec_align = 0;      // REVERSAL: 0 AUTO (ancla = ultima pulsacion), 1 GO (como se grabo)
    unsigned take_side = 0;      // TAKE OVER: lado que toma el jugador (0 P1, 1 P2)
    unsigned take_other = 0;     // TAKE OVER: otro lado (0 sigue la repeticion, 1 muneco, 2 segundo mando)
    // 9.9.3: los tres personajes de cada equipo en los paneles laterales (solo con WINDOW 16:9).
    bool team_names = true;
    // 9.13: arte del overlay (VIDEO > OVERLAY IMAGE): vacio = el PNG del perfil (overlays/kofxi.png),
    // "builtin" = el arte que dibuja el port (como en el port PS2), o el nombre de un .png de overlays/.
    std::string overlay_image;
    bool overlay_labels = true;  // P1 / P2 arriba de cada lado del overlay
    // PLAYERS (9.9.3): nombre y marcador son una sola seccion con tres estados: 0 apagado, 1 nombre,
    // 2 nombre + marcador. Se guardan como los dos ajustes de siempre (net_show_names / net_show_score).
    unsigned players_state() const noexcept { return !net_show_names ? 0u : net_show_score ? 2u : 1u; }
    void set_players_state(unsigned state) noexcept {
        net_show_names = state != 0;
        net_show_score = state == 2;
    }
};

// 0.9.24: frases rapidas. Hasta kQuickPhraseMax caracteres (tienen que caber en la rueda), en mayusculas.
constexpr unsigned kQuickPhraseMax = 16;
inline const char* default_quick_phrase(unsigned i) {
    static constexpr const char* kDefault[8] = {"ONE MORE?", "NICE", "THANKS", "WAIT", "BACK TO SELECT?", "LAG?", "SORRY", "GG"};
    return kDefault[i % 8];
}
inline std::string quick_phrase(const SystemSettings& s, unsigned i) {
    return s.net_phrases[i % 8].empty() ? default_quick_phrase(i) : s.net_phrases[i % 8];
}


// Partida encontrada en la red local (boot_main la busca mientras NETPLAY esta abierto en JOIN).
struct NetFoundHost {
    std::string name, address;
    bool compatible = true;
};

// Lo que el menu muestra de la red; lo llena el anfitrion de la ventana (boot_main).
struct NetMenuStatus {
    int state = 0;           // 0 sin red, 1 conectando, 2 en partida
    bool can_back_select = false;  // 0.9.26: en partida, el anfitrion puede pedir BACK TO SELECT
    bool watching = false;   // con state 1: mirando como espectador (9.9.2)
    int delay = -1;          // en partida: retraso del control propio (fase 10.3), se cambia desde el menu
    bool delay_auto = false; // 0.9.17: ese retraso lo ajusta el ping (hasta que se cambia a mano)
    std::string line1, line2, line3;
    std::vector<NetFoundHost> found;  // hasta 4
    // 0.9.27: sala de espera del anfitrion (state 1): el codigo de internet (vacio si aun no hay), la IP de la red
    // local y el set elegido, en un panel grande en NETPLAY.
    std::string code, lan, set_text;
    bool code_copied = false;
};

// 0.9.27: lo que muestra CONTROLS de los mandos (lo da boot_main en cada cuadro): el nombre del mando de cada jugador
// ("" sin mando), y DEAD ZONE y TRIGGER RAMP, que valen para todos los mandos.
struct CtlMenuStatus {
    std::string pad[2];
    int deadzone = 0;
    bool ramp = false;
};

class SystemMenu {
public:
    enum class Action { None, Changed, Exit, Close, Launch, Reset, Controllers, ToggleFullscreen,
                        NetStart, NetCancel, NetLeave, NetDelay, BackToControllers, ReplayPlay, BoardTest, Update,
                        OpenDownloadPage, JoinP2, RecRecord, RecPlay, RecClear,
                        TakeOver, TakeRetry, TakeResume, ReplayStop,
                        Pause, FrameStep,  // 9.13: TRAINING > PAUSE / ONE FRAME ON
                        CopyReport,        // 0.9.19: SYSTEM > COPY REPORT
                        ChatSend,          // 0.9.20: NETPLAY > SAY / QUICK MESSAGE (el texto: take_chat())
                        NetBackSelect,     // 0.9.26: NETPLAY > BACK TO SELECT
                        NetCopyCode,       // 0.9.27: sala de espera > COPY CODE AGAIN
                        CtlRemap,          // 0.9.27: CONTROLS > QUICK REMAP (para ctl_player())
                        CtlSwap,           // 0.9.27: CONTROLS > SWAP CONTROLLERS
                        CtlBindings,       // 0.9.27: CONTROLS > DEAD ZONE / TRIGGER RAMP cambiaron (ctl_deadzone/ramp)
                        ReportIssue,       // 0.9.28: REPORT A PROBLEM > OPEN ISSUE PAGE
                        ReportFolder };    // 0.9.28: REPORT A PROBLEM > OPEN LOGS FOLDER
    // Pagina REPLAYS (fase 11): una fila por repeticion, de 10 en 10.
    struct ReplayRow {
        std::string label, value, team1, team2;
        int winner = 0;  // 0.9.16: 1 o 2 (0: no se sabe)
    };
    void set_replays(std::vector<ReplayRow> rows) {
        replays_ = std::move(rows);
        const int pages = replay_pages();
        if (replay_page_ >= pages) replay_page_ = pages - 1;
        if (replay_page_ < 0) replay_page_ = 0;
    }
    int replay_pick() const noexcept { return replay_pick_; }
    void set_replay_note(std::string note) { replay_note_ = std::move(note); }
    bool replays_page_open() const noexcept { return open_ && page_ == kReplaysPage; }
    // Al terminar una repeticion (9.9): vuelve a la lista, con el cursor en la que se vio.
    void open_replays(int pick);
    // En partida: retraso pedido para el control propio (Action::NetDelay).
    int net_session_delay() const noexcept { return net_.delay; }

    void open(const SystemSettings& settings, bool launcher = false);
    // Version en la barra de la portada del menu y aviso de version nueva (fase 10.5). Vacio: nada.
    void set_version(const std::string& version, const std::string& newer = {}) {
        version_ = version;
        newer_ = newer;
    }
    // Actualizacion automatica (9.9.1). can: el release trae el zip y SHA256.txt (si no, solo se ofrece
    // abrir la pagina). line: progreso o error, en el pie de la portada. busy: descargando/instalando
    // (la fila se oculta). failed: la fila pasa a abrir la pagina de descarga.
    void set_update_state(bool can, const std::string& line, bool busy, bool failed) {
        update_can_ = can;
        update_line_ = line;
        update_busy_ = busy;
        update_failed_ = failed;
    }
    void set_net_status(const NetMenuStatus& s) {
        // Al cambiar de estado cambian las filas de NETPLAY: el cursor vuelve a la primera.
        // 0.9.27: al crear, unirse o mirar se pasa a NETPLAY (sala de espera o partida); si se cancela o falla, se
        // vuelve a la pagina del rol, en la fila de la accion, para intentar otra vez.
        if (s.state != net_.state && is_net_page(page_) && page_ != kNetInfoPage && page_ != kPhrasesPage) {
            const int before = net_.state;
            armed_ = -1;
            net_ = s;
            row_ = 0;
            page_ = kNetplayPage;
            if (s.state == 0 && before == 1) {
                page_ = settings_.net_host ? kNetHostPage : settings_.net_watch ? kNetWatchPage : kNetJoinPage;
                const auto r = visible_rows();
                for (std::size_t i = 0; i < r.size(); ++i)
                    if (r[i] == kNetStartRow) row_ = static_cast<int>(i);
            }
            return;
        }
        // Si aparecen o desaparecen partidas en la lista, el cursor sigue en la misma fila.
        const auto before = visible_rows();
        const int id = row_ >= 0 && row_ < static_cast<int>(before.size()) ? before[static_cast<std::size_t>(row_)] : -1;
        net_ = s;
        if (page_ == kNetJoinPage && id >= 0) {
            const auto after = visible_rows();
            for (std::size_t i = 0; i < after.size(); ++i)
                if (after[i] == id) row_ = static_cast<int>(i);
            if (row_ >= static_cast<int>(after.size())) row_ = static_cast<int>(after.size()) - 1;
        }
    }
    // Texto tecleado (Window::typed()): cuenta en las filas NAME y HOST IP de NETPLAY.
    void type_text(const std::string& text);
    // El cursor esta en una fila de texto (NAME): las letras tecleadas no deben activar la fila
    // (la Z del teclado tambien es el boton A del menu).
    bool on_text_row() const;
    // Editando un texto con mando o flechas (NAME o HOST IP).
    bool text_editing() const noexcept { return ip_edit_ || name_edit_; }
    // 0.9.20: chat. focus_chat deja el cursor en NETPLAY > SAY (solo en partida); take_chat entrega lo que se
    // mando con Action::ChatSend.
    bool focus_chat();
    std::string take_chat() { std::string t; t.swap(chat_out_); return t; }
    // NETPLAY abierto en JOIN y sin conectar: boot_main busca partidas en la red local.
    // Pantalla CONTROLLER TEST (NETPLAY): boot_main le pasa en cada cuadro los botones del jugador 1
    // como los ve la placa (activos en bajo), que es justo lo que viaja en la partida en red.
    bool pad_test_open() const noexcept { return open_ && page_ == kPadTestPage; }
    // TEST CONTROLLER abierto desde CONTROLLERS para P1 o P2 (fase 10.4). Al salir, back() devuelve
    // Action::BackToControllers para que el llamador vuelva a abrir esa pantalla.
    void open_pad_test(unsigned player) {
        page_ = kPadTestPage;
        pad_test_player_ = player > 1 ? 1 : player;
        pad_test_from_controllers_ = true;
        row_ = 0;
    }
    unsigned pad_test_player() const noexcept { return page_ == kPadTestPage ? pad_test_player_ : 0; }
    void set_pad_test(std::uint16_t buttons) noexcept { pad_test_ = buttons; }
    // Remapeo rapido dentro de CONTROLLER TEST (fase 9.4): boot_main lo maneja (captura la entrada con
    // la ventana) y le dice al menu que paso mostrar. step -1: sin remapeo; 0..6: A, B, C, D, E,
    // START, COIN. done: texto del ultimo resultado ("A LP: KEY Z").
    void set_remap(int step, const std::string& last) { remap_step_ = step; remap_last_ = last; }
    // Cuadros grabados en cada casilla, para TRAINING > RECORDING (los da el juego antes de abrir).
    void set_rec_slots(const std::array<unsigned, 4>& frames) { rec_slots_ = frames; }
    void set_rec_types(const std::array<bool, 4>& reversal) { rec_types_ = reversal; }
    // 0 sin repeticion, 1 viendo una repeticion, 2 en TAKE OVER (TRAINING muestra las filas de TAKE OVER).
    void set_replay_state(int st) { replay_state_ = st; }
    void set_remap_hold(float progress) noexcept { remap_hold_ = progress; }
    bool wants_discovery() const noexcept { return open_ && page_ == kNetJoinPage && net_.state == 0; }
    // 0.9.27: CONTROLS. El jugador y el dispositivo elegidos arriba (CHANGE KEYS, QUICK REMAP y TEST CONTROLLER son
    // para ellos) y los ajustes de los mandos.
    void set_ctl_status(const CtlMenuStatus& s) {
        const bool had = !ctl_.pad[ctl_player_].empty();
        ctl_ = s;
        if (!ctl_device_set_ || had != !ctl_.pad[ctl_player_].empty()) ctl_device_ = ctl_.pad[ctl_player_].empty() ? 0u : 1u;
    }
    unsigned ctl_player() const noexcept { return ctl_player_; }
    unsigned ctl_device() const noexcept { return ctl_device_; }
    int ctl_deadzone() const noexcept { return ctl_.deadzone; }
    bool ctl_ramp() const noexcept { return ctl_.ramp; }
    // Al cerrar recuerda la pagina y la fila: F2 vuelve a abrir ahi (despues de la 9.11). remember=false
    // (reinicio del juego) vuelve a abrir en el inicio.
    void close(bool remember = true) {
        if (open_) {
            resume_page_ = remember ? page_ : kHomePage;
            resume_row_ = remember ? row_ : 0;
            resume_net_ = net_.state;
        } else if (!remember) {
            resume_page_ = kHomePage;
            resume_row_ = 0;
        }
        open_ = false;
    }
    bool is_open() const noexcept { return open_; }

    const SystemSettings& settings() const noexcept { return settings_; }
    bool dirty() const noexcept { return dirty_; }
    void mark_saved() noexcept { dirty_ = false; }

    void move(int delta);
    Action adjust(int delta);
    Action activate();
    Action back();
    void set_fullscreen(bool enabled) noexcept { fullscreen_ = enabled; }

    void draw(std::uint32_t* rgba, unsigned pitch, unsigned width, unsigned height) const;
    // 9.13 (menu como el del port PS2): dos columnas. A la izquierda las acciones y las categorias; a la
    // derecha las opciones de la categoria. right_focus(): las opciones tienen el foco.
    bool right_focus() const noexcept { return open_ && page_ != kHomePage; }
    // Raton: resalta la fila bajo el puntero (coordenadas del dibujo de draw). false si no hay ninguna.
    bool select_at(int x, int y);
    // Pruebas y atajos: pone el cursor en la fila de esa etiqueta en la pagina abierta.
    bool select_label(const std::string& label);
    std::string current_label() const;
    // Archivos .png de overlays/ para OVERLAY IMAGE (el juego los lista al abrir el menu).
    void set_overlay_images(std::vector<std::string> names) { overlay_images_ = std::move(names); }
    // 9.13: el juego en pausa de TRAINING (F10), para la fila PAUSE.
    void set_paused(bool paused) noexcept { paused_ = paused; }
    // 0.9.28: REPORT A PROBLEM: si el reporte se guardo en logs/report.txt y si se copio (para el panel de pasos).
    void set_report_state(bool saved, bool copied) noexcept { report_saved_ = saved; report_copied_ = copied; }

private:
    enum Page : int { kHomePage, kSystemPage, kCheatsPage, kNetplayPage, kPadTestPage, kOverlayPage, kReplaysPage,
                      kTrainingPage, kNetInfoPage, kDummyPage, kRecordPage,
                      kVideoPage, kControlsPage,
                      kPracticePage, kPhrasesPage, kBoardPage,
                      kNetHostPage, kNetJoinPage, kNetWatchPage, kNetAdvPage, kNetChatPage,
                      kReportPage };  // 0.9.28: SYSTEM > REPORT A PROBLEM  // 0.9.27: NETPLAY por rol  // 9.13: PRACTICE (muneco, grabacion y ayudas; propio de este port)  // 9.13: VIDEO y CONTROLS, como en el port PS2
    static constexpr int kReplaysPerPage = 10;
    int replay_pages() const noexcept {
        return std::max(1, (static_cast<int>(replays_.size()) + kReplaysPerPage - 1) / kReplaysPerPage);
    }
    enum Row : int {
        kStartRow = 0,
        kControllersRow, kSystemRow, kCheatsRow,
        kResumeRow,
        kOverlayRow,
        kGpuRow,
        kUnlockBossesRow,
        kSameCharsRow,
        kStageRow,
        kVsLimitRow,
        kDisplayModeRow,
        kWindowShapeRow,
        kScaleRow,
        kFilterRow,
        kTspFilterRow,
        kPresentRow,
        kLatencyRow,
        kRunAheadRow,
        kFpsRow,
        kVolumeRow,
        kBoardTestRow,
        kUpdateRow,
        kExitRow,
        kResetRow,
        kCloseRow,
        kCheatP1Life,
        kCheatP2Life,
        kCheatP1Super,
        kCheatP2Super,
        kCheatP1Tag,
        kCheatP2Tag,
        kCheatJudge,
        kCheatRoundTime, kCheatSelectTime,
        kCheatTimeStop,
        kCheatLdmAny,
        kCheatCpuStop,
        kNetplayRow,
        kNetModeRow,
        kNetAddressRow,
        kNetDelayRow,
        kNetWindowRow,
        kNetStartRow,
        kNetLeaveRow,
        kNetRecentRow,
        kNetFound0, kNetFound1, kNetFound2, kNetFound3,
        kNetPadTestRow,
        kNetNameRow,
        kNetOverlayRow,
        kOvlPlayersRow,
        kInfoPanelsRow,
        kOvlStatsRow,
        kOvlFullRow,
        kOvlComboRow,
        kOvlWatchersRow,
        kOvlStreamRow,      // 0.9.26: STREAM FILES
        kOvlReplayInfoRow,
        kOvlInputsRow,
        kOvlMeterRow,
        kOvlTeamsRow,
        kOvlP2NameRow,
        kReplaysRow,
        kReplaySaveRow,
        kReplayOverlayRow,
        kReplay0, kReplay1, kReplay2, kReplay3, kReplay4, kReplay5, kReplay6, kReplay7, kReplay8, kReplay9,
        kInfoRow,      // ON-SCREEN INFO en el inicio (despues de la 9.11; antes INFO PANELS dentro de SYSTEM)
        kTrainingRow,  // TRAINING en el inicio
        kTrainHitboxRow,  // TRAINING > HITBOXES (visor de cajas)
        kTrainDummyRow,   // TRAINING > DUMMY
        kTrainGuardRow,   // TRAINING > GUARD
        kTrainGuardTypeRow,  // TRAINING > GUARD TYPE
        kTrainStanceRow,  // TRAINING > STANCE
        kTrainJoinRow,    // TRAINING > JOIN P2 (une al jugador 2)
        kTrainSwapRow,    // TRAINING > CONTROL (NORMAL / SWAP)
        kTrainDummyPageRow,  // TRAINING > DUMMY >
        kTrainRecPageRow,    // TRAINING > RECORDING >
        kTrainReversalRow,   // DUMMY > REVERSAL
        kRecSlotRow, kRecPlaybackRow, kRecRecordRow, kRecPlayRow, kRecClearRow, kRecHotkeyRow,
        kRecTypeRow, kRecCountdownRow, kTrainRevTimingRow, kRecAlignRow,
        kTakeSideRow, kTakeOtherRow, kTakeRetryRow, kTakeResumeRow, kTakeStopRow,
        // 9.13
        kGapRow,         // linea separadora (no se puede elegir); cada una con su id propio abajo
        kGapRow2, kGapRow3,
        kVideoRow,       // VIDEO en el inicio
        kCtlKeysRow,     // CONTROLS > CHANGE KEYS (abre CONTROLLERS)
        kCtlTestRow,     // CONTROLS > TEST CONTROLLER
        kOvlImageRow,    // VIDEO > OVERLAY IMAGE
        kOvlLabelsRow,   // VIDEO > P1 / P2 LABELS
        kTrainMeterPosRow,  // TRAINING > METER POSITION
        kTrainSpeedRow,     // TRAINING > SPEED
        kTrainPauseRow,     // TRAINING > PAUSE (F10)
        kTrainStepRow,      // TRAINING > ONE FRAME ON (F12)
        kPracticeRow,       // PRACTICE en el inicio
        kTrainBoxSyncRow,   // 0.9.15: TRAINING > BOXES WITH PICTURE
        kCtlMenuButtonRow,  // 0.9.17: CONTROLS > MENU BUTTON
        kCtlSocdRow,        // 0.9.19: CONTROLS > OPPOSITE DIRECTIONS (SOCD)
        kCopyReportRow,     // 0.9.19: SYSTEM > COPY REPORT
        kNetSetRow,         // 0.9.20: NETPLAY > SET (CASUAL / FT3 / FT5 / FT10), anfitrion
        kNetChatRow,        // 0.9.20: NETPLAY > SAY (en partida)
        kNetQuickRow,       // 0.9.20: NETPLAY > QUICK MESSAGE (en partida)
        kOvlChatRow,        // 0.9.20: NETPLAY INFO > CHAT
        kNetUpnpRow,        // 0.9.21: NETPLAY > ROUTER PORT (AUTO / OFF)
        kNetWheelRow,       // 0.9.24: NETPLAY > QUICK CHAT BUTTON (SELECT / R3 / L3 / OFF)
        kNetPhrasesRow,     // 0.9.24: NETPLAY > QUICK CHAT MESSAGES (abre la pagina)
        kPhrase0Row,        // 0.9.24: las 8 frases (kPhrase0Row + i)
        kPhrase7Row = kPhrase0Row + 7,
        kPhrasesResetRow,   // 0.9.24: RESET MESSAGES
        kFreePlayRow,       // 0.9.24: GAME > FREE PLAY (desde 0.9.25 en GAME > ARCADE BOARD)
        kBoardPageRow,      // 0.9.25: GAME > ARCADE BOARD (abre la pagina)
        kBoardAttractRow,   // 0.9.25: ATTRACT SOUND
        kBoardStereoRow,    // 0.9.25: AUDIO (STEREO / MONO)
        kBoardCreditsRow,   // 0.9.25 (S3): CREDITS, COINS IN, GAMES PLAYED (solo lectura)
        kBoardCoinsRow,
        kBoardGamesRow,
        kNetBackSelectRow,  // 0.9.26: BACK TO SELECT (en partida)
        // 0.9.27: NETPLAY por rol y CONTROLS como en el port PS2
        kNetCreateRow, kNetJoinRow, kNetWatchRow, kNetAdvRow, kNetChatSetRow, kNetCopyCodeRow,
        kCtlPlayerRow, kCtlDeviceRow, kCtlRemapRow, kCtlDeadzoneRow, kCtlRampRow, kCtlSwapRow,
        // 0.9.28: SYSTEM > REPORT A PROBLEM (la pagina con los pasos)
        kReportIssueRow, kReportFolderRow, kReportCopyRow
    };
    static bool is_net_page(Page p) noexcept {
        return p == kNetplayPage || p == kNetHostPage || p == kNetJoinPage || p == kNetWatchPage || p == kNetAdvPage ||
               p == kNetChatPage || p == kNetInfoPage || p == kPhrasesPage;
    }
    CtlMenuStatus ctl_{};
    unsigned ctl_player_ = 0, ctl_device_ = 0;
    bool ctl_device_set_ = false;  // DEVICE se cambio a mano (si no, sigue al mando conectado)
    std::vector<ReplayRow> replays_;
    int replay_page_ = 0;
    int replay_pick_ = -1;
    bool overlay_from_replays_ = false;  // INFO PANELS abierta desde REPLAYS: BACK vuelve alli
    bool overlay_from_home_ = false;     // ... o desde el inicio (ON-SCREEN INFO)
    std::string replay_note_;

    // Las filas visibles dependen de la página; row_ es el índice dentro de esa lista.
    std::vector<int> visible_rows() const { return rows_of(page_); }
    std::vector<int> rows_of(Page page) const;
    static bool is_gap(int id) noexcept { return id == kGapRow || id == kGapRow2 || id == kGapRow3; }
    Page page_of_home_row(int id) const;  // la pagina que abre una fila del inicio (kHomePage si es una accion)
    int home_row_of(Page page) const;     // la fila del inicio de la que cuelga una pagina
    struct Entry {
        std::string label, value, key;  // key: la tecla del programa para lo mismo (en gris)
        bool restart = false;           // se usa al proximo inicio
        bool has_value = false;         // izquierda/derecha cambian algo
    };
    Entry describe(int id) const;
    std::string help_of(int id) const;
    std::vector<std::string> overlay_images_;
    bool paused_ = false;
    // 0.9.28: REPORT A PROBLEM: el reporte quedo en logs/report.txt / en el portapapeles.
    bool report_saved_ = false, report_copied_ = false;
    mutable std::vector<std::array<int, 5>> hits_;  // x, y, w, h, fila (o -1000 - fila del inicio)
    // 9.13: primera fila visible de la columna derecha cuando la pagina no cabe (scroll, como zn-fighters).
    mutable int scroll_ = 0;
    mutable int scroll_page_ = -1;
    void cycle_net_mode(int step);
    bool update_row_visible() const;
    int current_row() const {
        const auto r = visible_rows();
        return row_ >= 0 && row_ < static_cast<int>(r.size()) ? r[static_cast<std::size_t>(row_)] : -1;
    }
    // Una opcion que se acaba de activar desactiva la que se anula con ella: TIME STOP / ROUND TIME.
    void enforce_exclusions(int changed_row);
    // Vida por lado: 0 normal, 1 infinita, 2 un golpe (excluyentes: un lado no puede tener dos).
    unsigned life_state(unsigned side) const;
    void set_life_state(unsigned side, unsigned state);

    SystemSettings settings_{};
    Page page_ = kHomePage;
    bool open_ = false;
    int resume_page_ = 0, resume_row_ = 0, resume_net_ = 0;  // donde reabrir (ver close)
    std::array<unsigned, 4> rec_slots_{};
    std::array<bool, 4> rec_types_{};
    int replay_state_ = 0;  // cuadros grabados por casilla (TRAINING > RECORDING)
    bool dirty_ = false;
    bool launcher_ = false;
    bool fullscreen_ = false;
    int row_ = 0;
    int armed_ = -1;  // RESET GAME y EXIT GAME piden una segunda pulsacion: la fila armada
    NetMenuStatus net_{};
    // HOST IP con mando o flechas: ENTER entra a editar; ARRIBA/ABAJO cambian el caracter
    // (0-9, punto, espacio = borrar), IZQUIERDA/DERECHA mueven el cursor, ENTER o ESC terminan.
    bool ip_edit_ = false;
    std::size_t ip_cursor_ = 0;
    void ip_edit_end();
    std::size_t recent_ = 0;  // IP reciente que muestra la fila RECENT
    std::uint16_t pad_test_ = 0xFFFFu;
    int remap_step_ = -1;
    std::string remap_last_;
    std::string version_, newer_;
    bool update_can_ = false, update_busy_ = false, update_failed_ = false;
    std::string update_line_;
    unsigned pad_test_player_ = 0;          // jugador que se prueba (desde CONTROLLERS puede ser P2)
    bool pad_test_from_controllers_ = false;
    bool pad_test_from_controls_ = false;  // 9.13: abierta desde CONTROLS > TEST CONTROLLER
    float remap_hold_ = 0;  // 0..1 mientras se mantiene START para empezar el remapeo
    // NAME con mando o flechas: igual que HOST IP, con letras.
    bool name_edit_ = false;
    bool name_p2_ = false;  // se edita P2 NAME (INFO PANELS) en vez de NAME (NETPLAY)
    std::string& name_ref() { return name_p2_ ? settings_.p2_name : settings_.net_name; }
    std::size_t name_cursor_ = 0;
    void name_edit_end();
    std::string chat_text_, chat_out_;  // 0.9.20: lo que se escribe en SAY y lo que sale
    int phrase_blank_ = -1;             // 0.9.24: frase vaciada con ENTER (se ve en blanco hasta escribir)
    unsigned quick_ = 0;                // frase elegida en QUICK MESSAGE
    void draw_pad_test(std::uint32_t* rgba, unsigned pitch, unsigned width, unsigned height) const;
};

}  // namespace dream::render
