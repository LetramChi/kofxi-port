#include "dream/render/input_menu.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "dream/render/overlay.h"

namespace dream::render {
namespace {
// 0.9.20: frases de QUICK MESSAGE (para el mando).
constexpr const char* kPhraseDirs[8] = {"UP", "UP-RIGHT", "RIGHT", "DOWN-RIGHT", "DOWN", "DOWN-LEFT", "LEFT", "UP-LEFT"};
constexpr const char* kWheelButtons[] = {"SELECT", "R3", "L3", "OFF"};  // 0.9.24
using u32 = std::uint32_t;
}

void InputMenu::open(const Bindings& b, const std::vector<std::string>& devices) {
    bindings_ = b;
    player_ = 0;
    set_devices(devices);
    device_ = pad_connected_[0] ? 1 : 0;
    open_ = true;
    awaiting_ = false;
    dirty_ = false;
    row_ = kFirstBinding;  // 0.9.27: solo los botones (PLAYER, DEVICE y lo demas estan en CONTROLS)
}

void InputMenu::set_devices(const std::vector<std::string>& devices) {
    // devices[0] es el teclado; devices[1] y [2], los mandos de P1 y P2 ("" si ese jugador no tiene).
    pad_connected_[0] = devices.size() > 1 && !devices[1].empty();
    pad_connected_[1] = devices.size() > 2 && !devices[2].empty();
}

DeviceBindings& InputMenu::editing() {
    return player_ == 0 ? (device_ == 0 ? bindings_.keyboard : bindings_.gamepad)
                        : (device_ == 0 ? bindings_.keyboard2 : bindings_.gamepad2);
}

namespace {
// Orden de los botones en CONTROLLERS: START y COIN, los cinco botones de la placa A..E, las
// direcciones y el resto. Es solo el orden en pantalla: el archivo guarda cada control por su
// nombre, asi que las configuraciones guardadas no cambian. Los controles ocultos (gatillos y
// stick) van al final y pad_control_menu_visible los salta.
constexpr PadControl kMenuOrder[] = {
    PadControl::Start, PadControl::Coin,
    PadControl::A,     PadControl::X,    PadControl::B,    PadControl::Y,     PadControl::C,
    PadControl::Up,    PadControl::Down, PadControl::Left, PadControl::Right,
    PadControl::Service, PadControl::Test,
    PadControl::TrainRec, PadControl::TrainPoint,
    PadControl::LeftTrigger, PadControl::RightTrigger, PadControl::StickUp, PadControl::StickDown,
    PadControl::StickLeft, PadControl::StickRight,
};
static_assert(sizeof kMenuOrder / sizeof kMenuOrder[0] == kPadControlCount,
              "every PadControl needs a place in the CONTROLLERS order");
// Una linea separa los grupos: despues de COIN, de E y de RIGHT.
bool ends_group(PadControl c) {
    return c == PadControl::Coin || c == PadControl::C || c == PadControl::Right || c == PadControl::Test;
}
}  // namespace

const DeviceBindings& InputMenu::editing() const {
    return player_ == 0 ? (device_ == 0 ? bindings_.keyboard : bindings_.gamepad)
                        : (device_ == 0 ? bindings_.keyboard2 : bindings_.gamepad2);
}

bool InputMenu::on_binding(int row, PadControl& out) const {
    if (row < kFirstBinding || row >= reset_row())
        return false;
    int n = row - kFirstBinding;
    for (const PadControl c : kMenuOrder) {
        if (!pad_control_menu_visible(c)) continue;
        if (n-- == 0) {
            out = c;
            return true;
        }
    }
    return false;
}

void InputMenu::move(int delta) {
    if (awaiting_)
        return;  // the screen is modal while it waits: moving would bind the wrong row
    // 0.9.27: las filas de arriba (PLAYER ... QUICK REMAP) pasaron a CONTROLS: aqui solo los botones, RESET y BACK.
    const int n = row_count() - kFirstBinding;
    row_ = kFirstBinding + ((row_ - kFirstBinding + delta % n + n) % n);
}

void InputMenu::adjust(int delta, unsigned device_count) {
    (void)device_count;
    if (awaiting_ || delta == 0)
        return;
    if (row_ == kDeviceRow) {
        const int n = 2;
        device_ = static_cast<unsigned>((static_cast<int>(device_) + delta % n + n) % n);
    } else if (row_ == kPlayerRow) {
        player_ = static_cast<unsigned>((static_cast<int>(player_) + delta % 2 + 2) % 2);
        device_ = pad_connected_[player_] ? 1 : 0;  // el mando del jugador, si lo tiene
    } else if (row_ == kDeadzoneRow) {
        bindings_.deadzone_percent = std::clamp(bindings_.deadzone_percent + delta * 5, 0, 90);
        dirty_ = true;
    } else if (row_ == kRampRow) {
        bindings_.trigger_ramp = !bindings_.trigger_ramp;
        dirty_ = true;
    }
}

InputMenu::Action InputMenu::activate() {
    if (awaiting_)
        return Action::None;
    if (row_ == close_row())
        return Action::Close;
    if (row_ == test_row())
        return Action::OpenPadTest;
    if (row_ == remap_row())
        return Action::QuickRemap;
    if (row_ == kSwapRow)
        return Action::SwapPads;
    if (row_ == reset_row()) {
        // Only this device's set, so resetting the keyboard cannot silently discard a pad layout
        // somebody spent longer on.
        const Bindings d = Bindings::defaults();
        editing() = player_ == 0 ? (device_ == 0 ? d.keyboard : d.gamepad)
                                 : (device_ == 0 ? d.keyboard2 : d.gamepad2);
        dirty_ = true;
        return Action::Save;
    }
    if (row_ == kRampRow) {
        bindings_.trigger_ramp = !bindings_.trigger_ramp;
        dirty_ = true;
        return Action::Save;
    }
    PadControl c{};
    if (on_binding(row_, c)) {
        awaiting_ = true;
        return Action::None;
    }
    return Action::None;
}

void InputMenu::back() {
    if (awaiting_)
        awaiting_ = false;  // one escape leaves the capture, a second leaves the screen
    else
        open_ = false;
}

void InputMenu::apply_capture(const Binding& b, bool cancelled) {
    if (!awaiting_)
        return;
    awaiting_ = false;
    if (cancelled)
        return;
    PadControl c{};
    if (!on_binding(row_, c))
        return;
    // A physical input bound to two controls at once means pressing it does both, which reads as a
    // broken pad. The older binding gives way, and the row it came from is left unbound and
    // visibly so, rather than the new binding being refused with no explanation.
    DeviceBindings& d = editing();
    // Una captura vacia (Supr) deja la fila sin asignar; no hay otra fila que liberar.
    if (b.bound())
        for (unsigned i = 0; i < kPadControlCount; ++i)
            if (d.b[i] == b)
                d.b[i] = Binding{};
    d[c] = b;
    dirty_ = true;
}

// --- the system screen ----------------------------------------------------------------------

bool SystemMenu::update_row_visible() const {
    return !newer_.empty() && net_.state == 0 && !launcher_ && !update_busy_;
}


// MODE de NETPLAY: HOST -> JOIN -> WATCH (espectador, 9.9.2) -> HOST.
void SystemMenu::cycle_net_mode(int step) {
    int mode = settings_.net_host ? 0 : settings_.net_watch ? 2 : 1;
    mode = (mode + (step < 0 ? 2 : 1)) % 3;
    settings_.net_host = mode == 0;
    settings_.net_watch = mode == 2;
}

std::vector<int> SystemMenu::rows_of(Page page) const {
    // 9.13: el menu como el del port PS2. El inicio es la columna izquierda: acciones arriba y abajo, y
    // en medio las categorias (VIDEO, ON-SCREEN INFO, TRAINING, GAME, CONTROLS, SYSTEM, que son las
    // mismas del port PS2, y NETPLAY y REPLAYS, propias de este port). Las demas paginas son la
    // columna derecha. Sin filas BACK: se vuelve con Esc, B o izquierda.
    if (page == kHomePage) {
        std::vector<int> rows;
        rows.push_back(launcher_ ? kStartRow : kResumeRow);
        rows.push_back(kGapRow);
        // En una partida en red: sin entrenamiento, trucos ni reinicio (desincronizarian al otro lado).
        if (net_.state == 2) {
            rows.insert(rows.end(), {kVideoRow, kInfoRow, kControllersRow, kSystemRow, kNetplayRow, kGapRow2, kExitRow});
            return rows;
        }
        rows.insert(rows.end(), {kVideoRow, kInfoRow, kTrainingRow, kPracticeRow, kCheatsRow, kControllersRow, kSystemRow, kNetplayRow});
        if (net_.state == 0) rows.push_back(kReplaysRow);
        rows.push_back(kGapRow2);
        if (net_.state == 0 && update_row_visible()) rows.push_back(kUpdateRow);  // 9.9.1: actualizar desde GitHub
        if (!launcher_) rows.push_back(kResetRow);
        rows.push_back(kExitRow);
        return rows;
    }
    if (page == kVideoPage) {
        std::vector<int> rows{
#ifdef KOFXI_WINDOWS_UI
            kDisplayModeRow, kWindowShapeRow, kOverlayRow, kOvlImageRow, kOvlLabelsRow, kGapRow,
#endif
            kScaleRow, kFilterRow, kTspFilterRow};
        return rows;
    }
    if (page == kControlsPage) {
        // 0.9.27 (como el port PS2): primero para quien (PLAYER) y con que (DEVICE), y lo que se hace con eso; despues
        // DEAD ZONE (todos los mandos), lo comun y SWAP aparte.
        return {kCtlPlayerRow, kCtlDeviceRow, kCtlKeysRow, kCtlRemapRow, kCtlTestRow, kGapRow,
                kCtlDeadzoneRow, kCtlMenuButtonRow, kCtlSocdRow, kGapRow2, kCtlSwapRow};
        // TRIGGER RAMP no va (0.9.27): era del motor (gatillos de juegos de manejo); en KOF XI los botones son
        // apretado o suelto y el gatillo cuenta al primer movimiento, con o sin rampa. Queda en el archivo.
    }
    if (page == kReplaysPage) {
        std::vector<int> rows{kReplaySaveRow, kOvlReplayInfoRow, kGapRow};
        const int first = replay_page_ * kReplaysPerPage;
        for (int i = 0; i < kReplaysPerPage && first + i < static_cast<int>(replays_.size()); ++i)
            rows.push_back(kReplay0 + i);
        if (replays_.empty()) rows.pop_back();
        return rows;
    }
    if (page == kPadTestPage) return {};
    if (page == kOverlayPage)
        // COMBO DAMAGE no va: en este port es parte del juego y siempre se ve (9.9.3).
        return {kOvlPlayersRow, kOvlP2NameRow, kOvlTeamsRow, kOvlInputsRow, kGapRow, kOvlStatsRow};
    if (page == kReportPage)  // 0.9.28: SYSTEM > REPORT A PROBLEM (los pasos los dibuja draw bajo las filas)
        return {kReportIssueRow, kReportFolderRow, kReportCopyRow};
    if (page == kBoardPage)  // 0.9.25: GAME > ARCADE BOARD
        return {kFreePlayRow, kBoardAttractRow, kBoardStereoRow, kBoardCreditsRow, kBoardCoinsRow, kBoardGamesRow};
    if (page == kPhrasesPage)  // 0.9.24: NETPLAY > QUICK CHAT MESSAGES
        return {kPhrase0Row, kPhrase0Row + 1, kPhrase0Row + 2, kPhrase0Row + 3, kPhrase0Row + 4, kPhrase0Row + 5,
                kPhrase0Row + 6, kPhrase7Row, kGapRow, kPhrasesResetRow};
    if (page == kNetInfoPage)
        // Solo de la partida en red: detalle de la linea de red, espectadores y el cartel al mirar en vivo.
        return {kOvlFullRow, kOvlWatchersRow, kOvlChatRow, kOvlReplayInfoRow, kGapRow, kOvlStreamRow};
    if (page == kTrainingPage)
        // 9.13: como TRAINING del port PS2: herramientas para mirar el juego en cualquier modo sin red (arcade, versus,
        // repeticiones). El medidor y las cajas tambien al ver una repeticion.
        return {kOvlMeterRow, kTrainMeterPosRow, kTrainHitboxRow, kTrainBoxSyncRow, kTrainSpeedRow, kTrainPauseRow,
                kTrainStepRow};
    if (page == kPracticePage) {
        // PRACTICE (propio de este port): el muneco, la grabacion y las ayudas de pelea. Al ver una repeticion,
        // arriba TAKE OVER.
        std::vector<int> rows;
        if (replay_state_ == 1) rows = {kTakeSideRow, kTakeOtherRow, kGapRow3};
        else if (replay_state_ == 2) rows = {kTakeRetryRow, kTakeResumeRow, kTakeStopRow, kGapRow3};
        const std::vector<int> base = {kTrainJoinRow, kTrainSwapRow, kTrainDummyPageRow, kTrainRecPageRow, kGapRow,
            kCheatCpuStop, kCheatP1Life, kCheatP2Life, kCheatP1Super, kCheatP2Super, kCheatP1Tag, kCheatP2Tag};
        rows.insert(rows.end(), base.begin(), base.end());
        return rows;
    }
    if (page == kDummyPage)
        return {kTrainDummyRow, kTrainGuardRow, kTrainGuardTypeRow, kTrainStanceRow, kTrainReversalRow, kTrainRevTimingRow};
    if (page == kRecordPage)
        return {kRecSlotRow, kRecTypeRow, kRecCountdownRow, kRecAlignRow, kRecPlaybackRow, kGapRow, kRecRecordRow,
                kRecPlayRow, kRecClearRow};
    if (page == kNetplayPage) {
        // TEST CONTROLLER tambien mientras se espera al rival y durante la partida (fase 9.4).
        if (net_.state == 1) {  // 0.9.27: sala de espera (el panel con el codigo lo dibuja draw)
            std::vector<int> r;
            if (!net_.code.empty() && !net_.watching) r.push_back(kNetCopyCodeRow);
            r.insert(r.end(), {kNetStartRow, kGapRow, kNetOverlayRow, kNetPadTestRow});
            return r;
        }
        if (net_.state == 2) {
            std::vector<int> r{kNetChatRow, kNetQuickRow, kNetWheelRow, kNetPhrasesRow, kGapRow3, kNetDelayRow, kGapRow, kNetOverlayRow, kNetPadTestRow, kGapRow2};
            if (net_.can_back_select) r.push_back(kNetBackSelectRow);  // 0.9.26 (0.9.26.1: los dos jugadores)
            r.push_back(kNetLeaveRow);
            return r;
        }
        // 0.9.27: sin red, el nombre y las tres maneras de jugar en red, cada una con su pagina.
        return {kNetNameRow, kNetCreateRow, kNetJoinRow, kNetWatchRow, kGapRow, kNetChatSetRow, kNetOverlayRow, kNetPadTestRow};
    }
    if (page == kNetHostPage) return {kNetSetRow, kNetDelayRow, kNetStartRow, kGapRow, kNetAdvRow};
    if (page == kNetAdvPage) return {kNetWindowRow, kNetUpnpRow};
    if (page == kNetChatPage) return {kNetWheelRow, kNetPhrasesRow};
    if (page == kNetJoinPage || page == kNetWatchPage) {
        std::vector<int> rows;
        // Unirse: las partidas que esperan en la red local, el codigo o la IP y las recientes. El retraso lo elige
        // el anfitrion.
        if (page == kNetJoinPage)
            for (std::size_t i = 0; i < net_.found.size() && i < 4; ++i) rows.push_back(kNetFound0 + static_cast<int>(i));
        rows.push_back(kNetAddressRow);
        if (!settings_.net_recent.empty()) rows.push_back(kNetRecentRow);
        rows.push_back(kNetStartRow);
        if (page == kNetJoinPage) {
            rows.push_back(kGapRow);
            rows.push_back(kNetUpnpRow);
        }
        return rows;
    }
    if (page == kCheatsPage)
        // GAME: las reglas de la partida (las ayudas de pelea estan en TRAINING).
        return {kBoardPageRow, kUnlockBossesRow, kSameCharsRow, kCheatLdmAny, kStageRow, kVsLimitRow, kCheatRoundTime,
                kCheatTimeStop, kCheatSelectTime, kCheatJudge};
    // SYSTEM: lo que no es imagen ni controles (como SYSTEM en el port PS2).
    std::vector<int> rows{kLatencyRow, kRunAheadRow, kPresentRow, kGpuRow, kVolumeRow};
    // 0.9.19: COPY REPORT, para pegar en un reporte de error (tambien en red). 0.9.28: REPORT A PROBLEM, con su pagina.
    rows.push_back(kCopyReportRow);
    // 9.9.1: el menu TEST de la placa sin tecla asignada (TEST ya no tiene tecla de fabrica). Sin red.
    if (net_.state == 0 && !launcher_) {
        rows.push_back(kGapRow);
        rows.push_back(kBoardTestRow);
    }
    return rows;
}

SystemMenu::Page SystemMenu::page_of_home_row(int id) const {
    switch (id) {
        case kVideoRow: return kVideoPage;
        case kInfoRow: return kOverlayPage;
        case kTrainingRow: return kTrainingPage;
        case kPracticeRow: return kPracticePage;
        case kCheatsRow: return kCheatsPage;
        case kControllersRow: return kControlsPage;
        case kSystemRow: return kSystemPage;
        case kNetplayRow: return kNetplayPage;
        case kReplaysRow: return kReplaysPage;
        default: return kHomePage;
    }
}

int SystemMenu::home_row_of(Page page) const {
    switch (page) {
        case kVideoPage: return kVideoRow;
        case kOverlayPage: return kInfoRow;
        case kTrainingPage: return kTrainingRow;
        case kPracticePage: case kDummyPage: case kRecordPage: return kPracticeRow;
        case kCheatsPage: case kBoardPage: return kCheatsRow;
        case kControlsPage: return kControllersRow;
        case kSystemPage: case kReportPage: return kSystemRow;
        case kNetplayPage: case kNetInfoPage: case kPhrasesPage: case kNetHostPage: case kNetJoinPage: case kNetWatchPage:
        case kNetAdvPage: case kNetChatPage: return kNetplayRow;
        case kReplaysPage: return kReplaysRow;
        case kPadTestPage: return pad_test_from_controllers_ || pad_test_from_controls_ ? kControllersRow : kNetplayRow;
        default: return -1;
    }
}

// 9.13: lo que muestra cada fila (etiqueta, valor, tecla del programa) en las dos columnas.
SystemMenu::Entry SystemMenu::describe(int id) const {
    Entry e;
    auto onoff = [](bool v) { return std::string(v ? "ON" : "OFF"); };
    auto val = [&](const std::string& label, const std::string& value, const char* key = "") {
        e.label = label;
        e.value = value;
        e.key = key;
        e.has_value = true;
    };
    auto act = [&](const std::string& label, const std::string& value = {}, const char* key = "") {
        e.label = label;
        e.value = value;
        e.key = key;
    };
    auto edited = [&](const std::string& text, std::size_t cursor, char blank) {
        std::string shown;
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i] == ' ' ? blank : text[i];
            shown += i == cursor ? std::string("(") + c + ")" : std::string(1, c);
        }
        return shown;
    };
    if (id >= kPhrase0Row && id <= kPhrase7Row) {  // 0.9.24: una frase rapida, con cursor al estar en la fila
        const unsigned i = static_cast<unsigned>(id - kPhrase0Row);
        const bool here = page_ == kPhrasesPage && current_row() == id;
        const bool blank = here && phrase_blank_ == id && settings_.net_phrases[i].empty();
        val(kPhraseDirs[i], blank ? "_" : quick_phrase(settings_, i) + (here ? "_" : ""));
        return e;
    }
    switch (id) {
        // --- columna izquierda ---
        case kStartRow: act("START GAME"); break;
        case kResumeRow: act("RESUME", {}, "F1"); break;
        case kVideoRow: act("VIDEO"); break;
        case kInfoRow: act("ON-SCREEN INFO"); break;
        case kTrainingRow: act("TRAINING"); break;
        case kPracticeRow: act("PRACTICE"); break;
        case kCheatsRow: act("GAME"); break;
        case kControllersRow: act("CONTROLS"); break;
        case kSystemRow: act("SYSTEM"); break;
        case kNetplayRow: act("NETPLAY", net_.state == 2 ? "ONLINE" : net_.state == 1 ? "WAITING" : ""); break;
        case kReplaysRow: act("REPLAYS"); break;
        case kUpdateRow: {
            std::string ver = "V" + newer_;
            if (ver.size() > 12) ver = ver.substr(0, 12);
            const bool page = update_failed_ || !update_can_;
            act(page ? "DOWNLOAD PAGE" : armed_ == kUpdateRow ? "REALLY UPDATE?" : "UPDATE GAME", page ? ver : "");
            break;
        }
        case kResetRow: act(armed_ == kResetRow ? "REALLY RESTART?" : "RESTART GAME"); break;
        case kExitRow: act(armed_ == kExitRow ? "REALLY QUIT?" : "QUIT GAME"); break;
        // --- VIDEO ---
        case kDisplayModeRow: val("FULL SCREEN", onoff(fullscreen_), "F11"); break;
        case kWindowShapeRow: val("WINDOW SHAPE", settings_.window_wide ? "16:9" : "4:3"); break;
        case kOverlayRow: val("OVERLAY BESIDE THE PICTURE", onoff(settings_.overlay)); break;
        case kOvlImageRow:
            val("OVERLAY IMAGE", settings_.overlay_image.empty() ? "KOFXI.PNG"
                                 : settings_.overlay_image == "builtin" ? "BUILT-IN" : settings_.overlay_image);
            break;
        case kOvlLabelsRow: val("P1 / P2 LABELS", onoff(settings_.overlay_labels)); break;
        case kScaleRow: {
            static const char* const kRes[] = {"1X (480P)", "2X (960P)", "3X (1440P)"};
            val("RESOLUTION", kRes[std::clamp(settings_.scale, 1u, 3u) - 1]);
            e.restart = true;
            break;
        }
        case kFilterRow:
            val("PICTURE LOOK", settings_.crt ? "CRT" : settings_.sharp_plus ? "SHARP+" : settings_.smooth ? "SMOOTH" : "SHARP", "F2");
            break;
        case kTspFilterRow: val("TEXTURES", settings_.bilinear ? "BILINEAR" : "POINT"); break;
        // --- ON-SCREEN INFO ---
        case kOvlPlayersRow: {
            static const char* const kPlayers[] = {"OFF", "NAME", "NAME + SCORE"};
            val("PLAYERS", kPlayers[std::min(settings_.players_state(), 2u)]);
            break;
        }
        case kOvlP2NameRow:
            act("P2 NAME", name_edit_ && name_p2_ ? edited(settings_.p2_name, name_cursor_, '_')
                           : settings_.p2_name.empty() ? "PLAYER 2" : settings_.p2_name);
            break;
        case kOvlTeamsRow: val("TEAM NAMES", onoff(settings_.team_names)); break;
        case kOvlInputsRow: val("INPUT HISTORY", onoff(settings_.input_history), "F3"); break;
        case kOvlComboRow: val("COMBO DAMAGE", onoff(settings_.combo_damage)); break;
        case kOvlStatsRow: val("FPS + STATS", onoff(settings_.show_fps)); break;
        case kOvlFullRow: val("STATS DETAIL", settings_.net_full_stats ? "FULL" : "SIMPLE"); break;
        case kOvlWatchersRow: val("SPECTATOR COUNT", onoff(settings_.show_watchers)); break;
        case kOvlStreamRow: val("STREAM FILES", onoff(settings_.stream_files)); break;
        case kOvlChatRow: val("CHAT", onoff(settings_.net_chat)); break;
        case kOvlReplayInfoRow: val(page_ == kReplaysPage ? "REPLAY INFO" : "LIVE INFO", onoff(settings_.replay_info)); break;
        // --- TRAINING ---
        case kOvlMeterRow: val("FRAME METER", onoff(settings_.frame_meter), "F6"); break;
        case kTrainHitboxRow: val("HITBOXES", onoff(settings_.hitboxes), "F7"); break;
        case kTrainBoxSyncRow: val("BOXES WITH PICTURE", onoff(settings_.hitbox_sync)); break;
        case kTrainMeterPosRow: val("METER POSITION", settings_.meter_top ? "TOP" : "BOTTOM"); break;
        case kTrainSpeedRow: val("SPEED", std::to_string(settings_.speed) + "%"); break;
        case kTrainPauseRow: act("PAUSE", paused_ ? "PAUSED" : "", "F10"); break;
        case kTrainStepRow: act("ONE FRAME ON", {}, "F12"); break;
        case kTakeSideRow: val("TAKE OVER", settings_.take_side ? "P2" : "P1"); break;
        case kTakeOtherRow: {
            static const char* const kOther[] = {"REPLAY", "DUMMY", "2ND PAD"};
            val("OTHER SIDE", kOther[std::min(settings_.take_other, 2u)]);
            break;
        }
        case kTakeRetryRow: act("RETRY", {}, "F8"); break;
        case kTakeResumeRow: act("BACK TO REPLAY"); break;
        case kTakeStopRow: act("EXIT REPLAY"); break;
        case kTrainJoinRow: act("JOIN P2"); break;
        case kTrainSwapRow: val("CONTROL", settings_.dummy_swap ? "SWAP: YOU ARE P2" : "NORMAL"); break;
        case kTrainDummyPageRow: {
            static const char* const kSide[] = {"OFF", "P1", "P2", "BOTH"};
            act("DUMMY", std::string(kSide[std::min(settings_.dummy_side, 3u)]) + " >");
            break;
        }
        case kTrainRecPageRow: act("RECORDING", "SLOT " + std::to_string(std::min(settings_.rec_slot, 3u) + 1) + " >"); break;
        case kCheatCpuStop: val("CPU STOP", onoff(settings_.cheat_cpu_stop)); break;
        case kCheatP1Life: case kCheatP2Life: {
            static const char* const kLife[] = {"NORMAL", "INFINITE", "1 HIT"};
            val(id == kCheatP1Life ? "P1 LIFE" : "P2 LIFE", kLife[life_state(id == kCheatP1Life ? 0 : 1)]);
            break;
        }
        case kCheatP1Super: val("P1 SUPER 224", onoff(settings_.cheat_super[0])); break;
        case kCheatP2Super: val("P2 SUPER 224", onoff(settings_.cheat_super[1])); break;
        case kCheatP1Tag: val("P1 TAG 224", onoff(settings_.cheat_tag[0])); break;
        case kCheatP2Tag: val("P2 TAG 224", onoff(settings_.cheat_tag[1])); break;
        case kCheatTimeStop: val("TIME STOP", onoff(settings_.cheat_time_stop)); break;
        // --- TRAINING > DUMMY / RECORDING ---
        case kTrainDummyRow: {
            static const char* const kSide[] = {"OFF", "P1", "P2", "BOTH"};
            val("DUMMY", kSide[std::min(settings_.dummy_side, 3u)]);
            break;
        }
        case kTrainGuardRow: {
            static const char* const kGuard[] = {"NO", "ALWAYS", "AFTER 1ST HIT", "RANDOM"};
            val("GUARD", kGuard[std::min(settings_.dummy_guard, 3u)]);
            break;
        }
        case kTrainGuardTypeRow: val("GUARD TYPE", settings_.dummy_guard_type ? "CROUCH" : "STAND"); break;
        case kTrainStanceRow: {
            static const char* const kStance[] = {"STAND", "CROUCH", "JUMP", "JUMP FWD", "JUMP BACK"};
            val("STANCE", kStance[std::min(settings_.dummy_stance, 4u)]);
            break;
        }
        case kTrainReversalRow: {
            static const char* const kRev[] = {"OFF", "AFTER BLOCK", "AFTER HIT", "WAKEUP", "ALL"};
            val("REVERSAL", kRev[std::min(settings_.rec_reversal, 4u)]);
            break;
        }
        case kTrainRevTimingRow: {
            const int o = std::clamp(settings_.rec_offset, -5, 5);
            val("REV TIMING", o == 0 ? std::string("0 F") : std::string(o > 0 ? "+" : "") + std::to_string(o) + " F");
            break;
        }
        case kRecSlotRow: {
            const unsigned slot = std::min(settings_.rec_slot, 3u);
            const unsigned n = rec_slots_[slot];
            char len[24];
            std::snprintf(len, sizeof len, "%u.%uS", n / 60u, (n % 60u) * 10u / 60u);
            val("SLOT", std::to_string(slot + 1) + (n ? std::string(rec_types_[slot] ? "  REV " : "  ") + len : std::string("  EMPTY")));
            break;
        }
        case kRecTypeRow: val("REC TYPE", settings_.rec_type ? "REVERSAL" : "NORMAL"); break;
        case kRecCountdownRow: val("COUNTDOWN", std::to_string(std::min(settings_.rec_countdown, 5u)) + " S"); break;
        case kRecAlignRow: val("ALIGN", settings_.rec_align ? "GO (AS RECORDED)" : "AUTO (LAST PRESS)"); break;
        case kRecPlaybackRow: {
            static const char* const kPlay[] = {"ONCE", "REPEAT", "RANDOM SLOT", "RANDOM REPEAT"};
            val("PLAYBACK", kPlay[std::min(settings_.rec_playback, 3u)]);
            break;
        }
        case kRecRecordRow: act("RECORD", {}, "F4"); break;
        case kRecPlayRow: act("PLAY", rec_slots_[std::min(settings_.rec_slot, 3u)] ? "" : "SLOT EMPTY", "F4"); break;
        case kRecClearRow: act(armed_ == kRecClearRow ? "REALLY CLEAR?" : "CLEAR SLOT"); break;
        // --- GAME ---
        case kFreePlayRow: val("FREE PLAY", onoff(settings_.free_play)); break;
        case kBoardPageRow: act("ARCADE BOARD", ">"); break;
        case kBoardAttractRow: val("ATTRACT SOUND", settings_.board_known ? onoff(settings_.board_attract_sound) : "-"); break;
        case kBoardStereoRow: val("AUDIO", settings_.board_known ? (settings_.board_stereo ? "STEREO" : "MONO") : "-"); break;
        case kBoardCreditsRow:
            val("CREDITS", !settings_.board_known ? "-" : settings_.free_play ? "FREE PLAY" : std::to_string(settings_.board_credits));
            break;
        case kBoardCoinsRow: val("COINS IN", settings_.board_known ? std::to_string(settings_.board_coins) : "-"); break;
        case kBoardGamesRow: val("GAMES PLAYED", settings_.board_known ? std::to_string(settings_.board_games) : "-"); break;
        case kUnlockBossesRow: val("ALL BOSSES", onoff(settings_.unlock_bosses)); break;
        case kSameCharsRow: val("SAME CHARS", onoff(settings_.same_chars)); break;
        case kCheatLdmAny: val("LDM ANY CHAR", onoff(settings_.cheat_ldm_any)); break;
        case kStageRow: {
            static const char* const kStages[] = {"00 CAMBODIA", "01 JAPAN", "02 AMERICA", "03 RUSSIAN",
                                                  "04 SOUTH", "05 ITALY", "06 SPAIN", "07 BOSS1", "08 BOSS2"};
            const unsigned st = std::min(settings_.cheat_stage, 9u);
            val("STAGE", st == 0 ? std::string("AUTO") : std::string(kStages[st - 1]));
            break;
        }
        case kVsLimitRow: {
            static const char* const kLimits[] = {"AUTO", "NONE", "10 WINS", "20 WINS", "30 WINS", "EVENT (1)"};
            val("VS LIMIT", kLimits[std::min(settings_.cheat_vs_limit, 5u)]);
            break;
        }
        case kCheatRoundTime:
            val("ROUND TIME", settings_.cheat_round_time == 0 ? std::string("OFF") : std::to_string(settings_.cheat_round_time) + " S");
            break;
        case kCheatSelectTime: val("SELECT TIME", settings_.cheat_select_free ? "INFINITE" : "NORMAL"); break;
        case kCheatJudge: {
            static const char* const kJudge[] = {"OFF", "P1 WIN", "DRAW", "P2 WIN"};
            val("JUDGEMENT", kJudge[std::min(settings_.cheat_judge, 3u)]);
            break;
        }
        // --- CONTROLS ---
        case kCtlKeysRow: act("CHANGE KEYS", ">"); break;
        case kCtlTestRow: act("TEST CONTROLLER"); break;
        case kCtlMenuButtonRow: {
            static const char* const kMenuButton[] = {"GUIDE", "SELECT + RB", "SELECT + START"};
            val("MENU BUTTON", kMenuButton[std::min(settings_.menu_button, 2u)]);
            break;
        }
        case kCtlSocdRow: {
            static const char* const kSocd[] = {"NEUTRAL", "UP PRIORITY", "LAST INPUT", "OFF"};
            val("OPPOSITE DIRECTIONS", kSocd[std::min(settings_.socd, 3u)]);
            break;
        }
        // --- SYSTEM ---
        case kLatencyRow: val("LATENCY MODE", settings_.low_latency ? "LOW" : "CLASSIC"); break;
        case kRunAheadRow: val("RUN-AHEAD", settings_.run_ahead == 2 ? "AUTO" : settings_.run_ahead ? "1 FRAME" : "OFF"); break;
        case kPresentRow: {
            static const char* const kPresent[] = {"VSYNC", "IMMEDIATE", "MAILBOX"};
            val("PRESENT", kPresent[std::min(settings_.present, 2u)]);
            break;
        }
        case kGpuRow: {
            static const char* const kGpu[] = {"AUTO", "INTEGRATED", "DEDICATED"};
            val("GRAPHICS CARD", kGpu[std::min(settings_.gpu, 2u)]);
            e.restart = true;
            break;
        }
        case kVolumeRow:
            val("MASTER VOLUME", settings_.master_volume == 0 ? std::string("MUTE")
                                 : std::to_string(std::min(settings_.master_volume, 10u) * 10) + "%", "F9");
            break;
        case kBoardTestRow: act(armed_ == kBoardTestRow ? "REALLY OPEN IT?" : "BOARD TEST"); break;
        case kCopyReportRow: act("REPORT A PROBLEM", ">"); break;
        case kReportIssueRow: act("OPEN ISSUE PAGE"); break;
        case kReportFolderRow: act("OPEN LOGS FOLDER"); break;
        case kReportCopyRow: act("COPY REPORT AGAIN"); break;
        // --- NETPLAY ---
        case kNetNameRow:
            act("NAME", name_edit_ && !name_p2_ ? edited(settings_.net_name, name_cursor_, '_')
                        : settings_.net_name.empty() ? "TYPE YOUR NAME" : settings_.net_name);
            break;
        case kNetModeRow:
            val("MODE", settings_.net_host ? "HOST (PLAYER 1)" : settings_.net_watch ? "WATCH (BETA)" : "JOIN (PLAYER 2)");
            break;
        case kNetFound0: case kNetFound1: case kNetFound2: case kNetFound3: {
            const auto i = static_cast<std::size_t>(id - kNetFound0);
            if (i >= net_.found.size()) break;
            const auto& f = net_.found[i];
            std::string name;
            for (char c : f.name) {
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
                if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == ' ' || c == '.' || c == '|')
                    name += c;
                if (name.size() >= 24) break;
            }
            if (name.empty()) name = "KOF XI";
            const std::size_t room = f.compatible ? 20 : 12;
            if (name.size() > room) name = name.substr(0, room);
            while (!name.empty() && name.back() == ' ') name.pop_back();
            act(name, f.compatible ? f.address : f.address + " OTHER VER");
            break;
        }
        case kNetAddressRow: {
            std::string shown;
            if (ip_edit_) shown = edited(settings_.net_address, ip_cursor_, '-');
            else shown = settings_.net_address.empty() ? (current_row() == kNetAddressRow ? "TYPE IT OR PRESS ENTER" : "IP OR INTERNET CODE")
                                                       : settings_.net_address;
            act("HOST IP / CODE", shown);
            break;
        }
        case kNetRecentRow: {
            if (settings_.net_recent.empty()) break;
            const std::size_t r = std::min(recent_, settings_.net_recent.size() - 1);
            std::string who = r < settings_.net_recent_names.size() ? settings_.net_recent_names[r] : std::string();
            if (who.size() > 10) who = who.substr(0, 10);
            while (!who.empty() && who.back() == ' ') who.pop_back();
            val("RECENT", (who.empty() ? std::string() : who + " ") + settings_.net_recent[r]);
            break;
        }
        case kNetDelayRow:
            if (net_.state == 2)
                val("YOUR INPUT DELAY", net_.delay < 0 ? std::string("-")
                                                        : std::to_string(net_.delay) + (net_.delay_auto ? " (AUTO)" : ""));
            else
                val("INPUT DELAY", settings_.net_delay == kNetDelayAuto      ? std::string("AUTO")
                                   : settings_.net_delay == kNetDelayAutoLow ? std::string("AUTO LOW")
                                                                             : std::to_string(settings_.net_delay));
            break;
        case kNetWindowRow: val("MAX ROLLBACK", std::to_string(settings_.net_window)); break;
        case kNetSetRow:
            val("SET", settings_.net_set == 3 ? "FT3" : settings_.net_set == 5 ? "FT5" : settings_.net_set == 10 ? "FT10" : "CASUAL");
            break;
        case kNetUpnpRow: val("ROUTER PORT", settings_.net_upnp ? "AUTO" : "OFF"); break;
        case kNetWheelRow: val("QUICK CHAT BUTTON", kWheelButtons[settings_.net_wheel % 4]); break;
        case kNetChatRow: act("SAY", chat_text_.empty() ? "TYPE A MESSAGE" : chat_text_ + "_"); break;
        case kNetQuickRow: val("QUICK MESSAGE", quick_phrase(settings_, quick_ % 8)); break;
        case kNetPhrasesRow: act("QUICK CHAT MESSAGES", ">"); break;
        case kPhrasesResetRow: act(armed_ == kPhrasesResetRow ? "REALLY RESET?" : "RESET MESSAGES"); break;
        case kNetOverlayRow: act("NETPLAY INFO", ">"); break;
        case kNetPadTestRow: act("TEST CONTROLLER"); break;
        case kNetStartRow:
            act(net_.state == 1 ? (net_.watching ? "STOP WATCHING" : settings_.net_host ? "CANCEL MATCH" : "CANCEL")
                : settings_.net_host ? "CREATE MATCH" : settings_.net_watch ? "WATCH THE MATCH" : "CONNECT");
            break;
        // 0.9.27
        case kNetCreateRow: act("CREATE MATCH", ">"); break;
        case kNetJoinRow: act("JOIN MATCH", ">"); break;
        case kNetWatchRow: act("WATCH A MATCH (BETA)", ">"); break;
        case kNetAdvRow: act("ADVANCED", ">"); break;
        case kNetChatSetRow: act("CHAT SETTINGS", ">"); break;
        case kNetCopyCodeRow: act("COPY CODE AGAIN"); break;
        case kCtlPlayerRow: val("PLAYER", ctl_player_ == 0 ? "1" : "2"); break;
        case kCtlDeviceRow: {
            const std::string pad = ctl_.pad[ctl_player_];
            std::string shown = ctl_device_ == 0 ? std::string("KEYBOARD") : pad.empty() ? std::string("CONTROLLER (NOT CONNECTED)") : pad;
            for (auto& c : shown)
                if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
            if (shown.size() > 26) shown = shown.substr(0, 26);
            val("DEVICE", shown);
            break;
        }
        case kCtlRemapRow: act("QUICK REMAP"); break;
        case kCtlDeadzoneRow: val("DEAD ZONE", std::to_string(ctl_.deadzone) + "%"); break;
        case kCtlRampRow: val("TRIGGER RAMP", onoff(ctl_.ramp)); break;
        case kCtlSwapRow: act("SWAP CONTROLLERS", "P1 <> P2"); break;
        case kNetLeaveRow: act(armed_ == kNetLeaveRow ? "REALLY LEAVE?" : "LEAVE NETPLAY"); break;
        case kNetBackSelectRow: act(armed_ == kNetBackSelectRow ? "REALLY GO BACK?" : "BACK TO SELECT"); break;
        // --- REPLAYS ---
        case kReplaySaveRow: val("SAVE REPLAYS", onoff(settings_.save_replays)); break;
        default:
            if (id >= kReplay0 && id <= kReplay9) {
                const int i = replay_page_ * kReplaysPerPage + (id - kReplay0);
                if (i < static_cast<int>(replays_.size())) act(replays_[static_cast<std::size_t>(i)].label,
                                                               replays_[static_cast<std::size_t>(i)].value);
            }
            break;
    }
    return e;
}

// 9.13: lo que hace la fila resaltada (abajo del menu), en una o dos lineas.
std::string SystemMenu::help_of(int id) const {
    if (name_edit_) return "UP / DOWN: LETTER. LEFT / RIGHT: MOVE. TYPE IT, OR ENTER WHEN DONE.";
    if (ip_edit_) return "UP / DOWN: CHANGE. LEFT / RIGHT: MOVE. TYPE IT, OR ENTER WHEN DONE.";
    if (id >= kPhrase0Row && id <= kPhrase7Row)
        return "TYPE THE MESSAGE (UP TO 16). BACKSPACE DELETES, ENTER CLEARS IT. EMPTY: THE ORIGINAL ONE.";
    switch (id) {
        case kNetPhrasesRow: return "THE EIGHT MESSAGES OF THE QUICK CHAT WHEEL AND QUICK MESSAGE, ONE PER STICK DIRECTION.";
        case kPhrasesResetRow: return "PUTS BACK THE ORIGINAL EIGHT MESSAGES.";
        case kStartRow: return "STARTS THE GAME.";
        case kResumeRow: return "BACK TO THE GAME.";
        case kVideoRow: return "FULL SCREEN, WINDOW, THE OVERLAY BESIDE THE PICTURE, RESOLUTION AND LOOK.";
        case kInfoRow: return "WHAT THE PORT SHOWS OVER THE GAME: PLAYERS, TEAMS, INPUT HISTORY, COMBO DAMAGE.";
        case kTrainingRow: return "FRAME METER, HITBOXES, SLOW MOTION AND PAUSE, IN ANY MODE. OFFLINE AND REPLAYS.";
        case kPracticeRow: return "THE DUMMY, RECORDING AND FIGHT HELPERS (LIFE, SUPER, TAG, CPU STOP). OFFLINE ONLY.";
        case kCheatsRow: return "RULES OF THE MATCH: BOSSES, STAGE, TIMERS, JUDGEMENT. OFFLINE ONLY.";
        case kControllersRow: return "KEYS AND BUTTONS OF THE KEYBOARD AND THE CONTROLLERS.";
        case kSystemRow: return "LATENCY MODE, RUN-AHEAD, PRESENT MODE, GRAPHICS CARD, VOLUME AND THE BOARD'S TEST MENU.";
        case kNetplayRow: return "PLAY OR WATCH ONLINE: HOST, JOIN WITH AN IP OR CODE, OR WATCH.";
        case kReplaysRow: return "THE RECORDED FIGHTS, NEWEST FIRST.";
        case kUpdateRow:
            return update_failed_ || !update_can_ ? "OPENS THE DOWNLOAD PAGE ON GITHUB."
                   : armed_ == kUpdateRow ? "ENTER AGAIN: DOWNLOADS AND INSTALLS IT, THEN THE GAME STARTS AGAIN."
                                          : "DOWNLOADS THE NEW VERSION FROM GITHUB AND INSTALLS IT.";
        case kResetRow:
            return armed_ == kResetRow ? "ENTER AGAIN: THE GAME STARTS AGAIN FROM THE BOOT. ANYTHING ELSE: NO."
                                       : "STARTS THE GAME AGAIN FROM THE BOOT.";
        case kExitRow:
            return armed_ == kExitRow ? "ENTER AGAIN: THE GAME ENDS. ANYTHING ELSE: NO." : "ENDS THE GAME.";
        case kDisplayModeRow: return "FULL SCREEN OR A WINDOW.";
        case kWindowShapeRow: return "16:9: THE GAME WITH THE OVERLAY AND THE PANELS BESIDE IT. 4:3: ONLY THE GAME, ALSO IN FULL SCREEN.";
        case kOverlayRow: return "THE ART BESIDE THE PICTURE, WITH EACH PLAYER, TEAM AND INPUT HISTORY ON IT (WINDOW SHAPE 16:9).";
        case kOvlImageRow: return "KOFXI.PNG (OVERLAYS FOLDER), THE PORT'S BUILT-IN ART, OR ANY OTHER .PNG OF THE OVERLAYS FOLDER.";
        case kOvlLabelsRow: return "P1 AND P2 AT THE TOP OF THE OVERLAY, IN THE PLAYERS' COLOURS.";
        case kScaleRow: return "THE RESOLUTION THE GAME IS DRAWN AT. USED THE NEXT TIME THE GAME STARTS.";
        case kFilterRow: return "SHARP: PIXELS AS PIXELS. SHARP+: WHOLE PIXELS. SMOOTH: SOFT. CRT: A TUBE SCREEN'S LINES.";
        case kTspFilterRow: return "HOW THE GAME'S TEXTURES ARE FILTERED.";
        case kOvlPlayersRow: return "PLAYER NAMES, AND THE SCORE, ON THE SIDES.";
        case kOvlP2NameRow: return "PLAYER 2'S NAME WITHOUT NETPLAY. TYPE IT, OR ENTER FOR THE CONTROLLER.";
        case kOvlTeamsRow: return "EACH TEAM'S CHARACTERS ON THE SIDES.";
        case kOvlInputsRow: return "EACH PLAYER'S DIRECTIONS AND BUTTONS, WITH HOW MANY FRAMES EACH LASTED.";
        case kOvlComboRow: return "THE DAMAGE OF THE COMBO UNDER THE ATTACKER'S HIT COMBO.";
        case kOvlStatsRow: return "FRAMES PER SECOND AND, IN NETPLAY, THE CONNECTION.";
        case kOvlFullRow: return "SIMPLE: PING. FULL: ALSO ITS VARIATION AND THE ROLLBACK.";
        case kOvlWatchersRow: return "HOW MANY ARE WATCHING YOUR MATCH.";
        case kOvlStreamRow: return "WRITES THE NAMES AND THE SCORE TO TEXT FILES IN THE STREAM FOLDER, FOR OBS.";
        case kOvlChatRow: return "SHOWS THE OTHER PLAYER'S MESSAGES AND YOURS. OFF: THEY ARE NOT SHOWN.";
        case kOvlReplayInfoRow: return "THE REPLAY / LIVE LINE WITH NAMES, TIME AND HELP.";
        case kOvlMeterRow: return "ONE CELL PER FRAME FOR EACH PLAYER: STARTUP, ACTIVE, RECOVERY, AND THE ADVANTAGE. OFFLINE AND REPLAYS.";
        case kTrainHitboxRow: return "THE COLLISION BOXES OF THE FIGHTERS AND THEIR PROJECTILES. OFFLINE AND REPLAYS.";
        case kTrainBoxSyncRow: return "ON: THE BOXES MATCH THE PICTURE. OFF: AS THE GAME HAS THEM, ONE FRAME AHEAD.";
        case kTakeSideRow: case kTakeOtherRow: return "TAKE CONTROL OF THE REPLAY HERE (ENTER). TRAINING POINT (L3 / F8) TOO.";
        case kTakeRetryRow: return "BACK TO THE TAKE OVER POINT.";
        case kTakeResumeRow: return "THE REPLAY GOES ON FROM WHERE YOU TOOK IT.";
        case kTakeStopRow: return "ENDS THE REPLAY.";
        case kTrainMeterPosRow: return "BOTTOM: UNDER THE FIGHTERS, OVER THE POWER GAUGES. TOP: UNDER THE LIFE BARS.";
        case kTrainSpeedRow: return "SLOW MOTION: 100% IS THE GAME'S OWN SPEED. THE SOUND SLOWS DOWN WITH IT. OFFLINE, THIS RUN ONLY.";
        case kTrainPauseRow: return "STOPS THE GAME WITH NO MENU OVER IT, TO LOOK AT THE BOXES AND THE METER. F10 AGAIN GOES ON.";
        case kTrainStepRow: return "PAUSES THE GAME, THEN ONE FRAME EACH TIME (F12 HELD: ONE AFTER ANOTHER). F10 GOES ON.";
        case kTrainJoinRow: return "ADDS P2 AS A PLAYER (COIN AND START), WITHOUT A SECOND CONTROLLER.";
        case kTrainSwapRow: return "SWAP: YOUR CONTROLLER MOVES P2. P1 STAYS STILL.";
        case kTrainDummyPageRow: return "THE DUMMY: SIDE, GUARD, STANCE AND REVERSAL.";
        case kTrainRecPageRow: return "RECORD THE DUMMY AND PLAY IT BACK. TRAINING REC/PLAY (R3 / F4): TWICE ARMS, ONCE RECORDS OR PLAYS.";
        case kCheatCpuStop: return "THE CPU STANDS STILL.";
        case kCheatP1Life: case kCheatP2Life: return "NORMAL, INFINITE OR DIES IN ONE HIT.";
        case kCheatP1Super: case kCheatP2Super: return "THE POWER GAUGE ALWAYS FULL.";
        case kCheatP1Tag: case kCheatP2Tag: return "THE SKILL GAUGE ALWAYS FULL.";
        case kCheatTimeStop: return "THE ROUND CLOCK STANDS STILL.";
        case kTrainDummyRow: return "WHICH SIDE IS THE DUMMY. THAT SIDE MUST BE A PLAYER, NOT THE CPU.";
        case kTrainGuardRow: return "AFTER 1ST HIT: IF THE DUMMY BLOCKS THE NEXT HIT, THE COMBO HAD A GAP (SHOWN IN FRAMES).";
        case kTrainGuardTypeRow: return "STAND OR CROUCH GUARD.";
        case kTrainStanceRow: return "WHAT THE DUMMY DOES. A DIRECTION HELD ON ITS CONTROLLER WINS.";
        case kTrainReversalRow: return "PLAYS THE RECORDING SLOT AS SOON AS THE DUMMY CAN ACT. AFTER BLOCK IS EXPERIMENTAL.";
        case kTrainRevTimingRow: return "+ LATER, - EARLIER, IN FRAMES.";
        case kRecSlotRow: return "4 SLOTS, KEPT IN SAVES/TRAINING.";
        case kRecTypeRow: case kRecCountdownRow: return "REVERSAL: 3 2 1 GO, AND WHAT YOU HOLD BEFORE GO LANDS IN THE REVERSAL WINDOW.";
        case kRecAlignRow: return "AUTO: YOUR LAST PRESS LANDS ON FRAME 1. GO: PLAYED EXACTLY AS RECORDED.";
        case kRecPlaybackRow: return "ONCE, REPEAT, OR A RANDOM SLOT.";
        case kRecRecordRow: return "YOU MOVE THE DUMMY. TRAINING REC/PLAY STOPS IT.";
        case kRecPlayRow: return "THE DUMMY PLAYS THE SLOT.";
        case kRecClearRow: return armed_ == kRecClearRow ? "ENTER AGAIN: THE SLOT IS EMPTIED." : "EMPTIES THE SLOT.";
        case kFreePlayRow: return "NO COINS: START PLAYS. SAVED IN THE BOARD, AS FREE PLAY IN ITS TEST MENU. NOT IN NETPLAY (ARCADE RULES THERE).";
        case kBoardPageRow: return "THE ARCADE BOARD'S OWN SETTINGS (AS IN ITS TEST MENU), SAVED IN ITS BACKUP. NOT IN NETPLAY.";
        case kBoardAttractRow: return "SOUND DURING THE DEMO SCREENS. SAVED IN THE BOARD; MAY NEED A RESTART.";
        case kBoardStereoRow: return "STEREO OR MONO, AS IN THE BOARD'S SYSTEM SETTINGS. SAVED IN THE BOARD; APPLIES ON THE NEXT START.";
        case kBoardCreditsRow: return "CREDITS ON THE BOARD NOW.";
        case kBoardCoinsRow: return "COINS INSERTED, FROM THE BOARD'S BOOKKEEPING (TEST MENU > BOOKKEEPING CLEARS IT).";
        case kBoardGamesRow: return "GAMES STARTED, FROM THE BOARD'S BOOKKEEPING.";
        case kUnlockBossesRow: return "THE BOSSES ON THE CHARACTER SELECT.";
        case kSameCharsRow: return "BOTH TEAMS CAN PICK THE SAME CHARACTERS.";
        case kCheatLdmAny: return "LEADER DESPERATION MOVE WITH ANY CHARACTER, NOT ONLY THE LEADER.";
        case kStageRow: return "THE STAGE OF EVERY FIGHT.";
        case kVsLimitRow: return "HOW MANY VERSUS FIGHTS IN A ROW.";
        case kCheatRoundTime: return "THE MOST TIME A ROUND CAN HAVE.";
        case kCheatSelectTime: return "INFINITE TIME TO PICK THE CHARACTERS, THE LEADER AND THE ORDER.";
        case kCheatJudge: return "WHO WINS WHEN THE TIME RUNS OUT.";
        case kCtlKeysRow: return "EVERY BUTTON OF THE GAME WITH THIS PLAYER'S KEYS OR CONTROLLER BUTTONS.";
        case kCtlTestRow: case kNetPadTestRow: return "WHAT REACHES THE GAME FROM YOUR CONTROLLER. HOLD ESC TO LEAVE.";
        case kCtlMenuButtonRow: return "HOW A CONTROLLER OPENS THIS MENU. GUIDE ALWAYS WORKS; SELECT + RB OR SELECT + START ADD A CHORD.";
        case kCtlSocdRow:
            switch (std::min(settings_.socd, 3u)) {
                case 0: return "LEFT + RIGHT OR UP + DOWN HELD TOGETHER CANCEL OUT, AS ON AN ARCADE STICK.";
                case 1: return "LEFT + RIGHT CANCEL OUT; UP + DOWN GIVES UP (THE USUAL HITBOX RULE).";
                case 2: return "WHEN OPPOSITE DIRECTIONS ARE HELD, THE LAST ONE PRESSED WINS.";
                default: return "OPPOSITE DIRECTIONS REACH THE GAME AS THEY ARE (LEAVE IT TO YOUR CONTROLLER).";
            }
        case kLatencyRow: return "LOW: THE CONTROLLERS ARE READ RIGHT BEFORE EACH FRAME, UP TO A FRAME (16 MS) LESS THAN CLASSIC. CLASSIC: READ EARLIER, AS BEFORE.";
        case kRunAheadRow: return "1 FRAME: ONE FRAME LESS OF DELAY OFFLINE, AT THE COST OF MORE CPU. AUTO: TURNS ON ONLY IF THIS PC HAS ROOM.";
        case kPresentRow: return "VSYNC: NO TEARING. IMMEDIATE AND MAILBOX: LESS DELAY.";
        case kGpuRow: return "ON PCS WITH TWO: AUTO AND DEDICATED USE THE FAST ONE. USED THE NEXT TIME THE GAME STARTS.";
        case kVolumeRow: return "THE GAME'S VOLUME. F9 MUTES IT.";
        case kCopyReportRow: return "SOMETHING WRONG OR SLOW? MAKES A REPORT FOR THE DEVELOPERS AND SHOWS WHERE TO SEND IT.";
        case kReportIssueRow: return "OPENS A NEW ISSUE ON GITHUB IN YOUR BROWSER (FREE ACCOUNT NEEDED). PASTE THE REPORT THERE.";
        case kReportFolderRow: return "OPENS THE FOLDER WITH REPORT.TXT AND THE LOGS, TO ATTACH THEM TO THE ISSUE.";
        case kReportCopyRow: return "COPIES THE REPORT AGAIN, WITH WHAT HAPPENED SINCE.";
        case kBoardTestRow:
            return armed_ == kBoardTestRow ? "ENTER AGAIN: OPENS THE ATOMISWAVE TEST MENU." : "THE ATOMISWAVE BOARD'S TEST MENU.";
        case kNetNameRow: return "YOUR NAME FOR THE OTHER PLAYER. TYPE IT, OR ENTER FOR THE CONTROLLER.";
        case kNetModeRow: return "HOST (YOU ARE P1), JOIN (P2) OR WATCH A MATCH.";
        case kNetAddressRow: return "THE HOST'S CODE OR IP. TYPE IT, PASTE IT WITH CTRL+V, OR PRESS ENTER TO CHOOSE IT WITH THE CONTROLLER.";
        case kNetRecentRow: return "THE LAST HOSTS YOU JOINED. ENTER CONNECTS.";
        case kNetDelayRow: return net_.state == 2 ? "ONLY YOUR SIDE. BEST BETWEEN ROUNDS." : "FRAMES OF DELAY. AUTO GOES BY THE PING.";
        case kNetWindowRow: return "THE MOST FRAMES THE GAME CAN GO BACK.";
        case kNetSetRow: return "CASUAL KEEPS THE SCORE WITH NO END. FT3 / FT5 / FT10: FIRST TO THAT MANY WINS TAKES THE SET, THEN A NEW ONE STARTS.";
        case kNetUpnpRow: return "AUTO: OVER THE INTERNET, ASKS YOUR ROUTER TO OPEN THE GAME'S PORT (UPNP / NAT-PMP) AND CLOSES IT AFTERWARDS.";
        case kNetWheelRow: return "HOLD IT DURING THE MATCH, POINT THE STICK AT A MESSAGE AND LET GO TO SEND. IN THE MATCH IT IS NOT A COIN.";
        case kNetChatRow: return "TYPE ON THE KEYBOARD AND PRESS ENTER TO SEND. DURING THE MATCH, T OR TAB OPENS A CHAT LINE OVER THE GAME.";
        case kNetQuickRow: return "LEFT / RIGHT CHOOSE A MESSAGE, ENTER OR A SENDS IT.";
        case kNetOverlayRow: return "WHAT YOU SEE DURING NETPLAY.";
        case kNetStartRow:
            return net_.state == 1 ? (settings_.net_host ? "CLOSES THE MATCH: NOBODY CAN JOIN IT ANY MORE." : "STOPS TRYING.")
                   : settings_.net_host ? "OPENS YOUR MATCH AND GIVES YOU A CODE TO SHARE. YOU ARE PLAYER 1."
                   : settings_.net_watch ? "WATCHES THE MATCH OF THAT HOST (CODE OR IP)."
                                         : "JOINS THE MATCH OF THAT HOST (CODE OR IP). YOU ARE PLAYER 2.";
        case kNetCreateRow: return "YOU HOST THE MATCH (PLAYER 1): CHOOSE THE SET AND GET A CODE TO SHARE.";
        case kNetJoinRow: return "JOIN A FRIEND'S MATCH (PLAYER 2) WITH THEIR CODE, THEIR IP OR FROM YOUR NETWORK.";
        case kNetWatchRow: return "WATCH A MATCH WITHOUT PLAYING, WITH THE HOST'S CODE OR IP.";
        case kNetAdvRow: return "MAX ROLLBACK AND ROUTER PORT. THE DEFAULTS ARE FINE FOR MOST PLAYERS.";
        case kNetChatSetRow: return "THE QUICK CHAT BUTTON AND YOUR QUICK MESSAGES.";
        case kNetCopyCodeRow: return "COPIES THE CODE AGAIN, TO PASTE IT IN WHATSAPP OR DISCORD.";
        case kCtlPlayerRow: return "WHICH PLAYER THE LINES BELOW ARE FOR. EACH PLAYER HAS A CONTROLLER AND KEYS OF THEIR OWN.";
        case kCtlDeviceRow: return "KEYBOARD: THIS PLAYER'S KEYS. CONTROLLER: THE BUTTONS OF THIS PLAYER'S CONTROLLER.";
        case kCtlRemapRow: return "ASKS FOR THE BUTTONS ONE AFTER THE OTHER: A, B, C, D, E, START, COIN. HOLD ESC TO STOP.";
        case kCtlDeadzoneRow: return "HOW FAR A STICK MUST MOVE BEFORE IT COUNTS. ALL CONTROLLERS.";
        case kCtlRampRow: return "ANALOG TRIGGERS AS BUTTONS: ON PRESSES THEM A LITTLE EARLIER. ALL CONTROLLERS.";
        case kCtlSwapRow: return "PLAYER 1'S CONTROLLER BECOMES PLAYER 2'S AND THE OTHER WAY ROUND.";
        case kNetLeaveRow: return armed_ == kNetLeaveRow ? "ENTER AGAIN: LEAVES AND RESTARTS OFFLINE." : "LEAVES AND RESTARTS OFFLINE.";
        case kNetBackSelectRow:
            return armed_ == kNetBackSelectRow ? "ENTER AGAIN: BOTH PLAYERS GO BACK TO CHARACTER SELECT. ANYTHING ELSE: NO."
                                               : "BOTH PLAYERS PICK AGAIN. ONLY BEFORE THE FIGHT STARTS. THE SET SCORE STAYS.";
        case kReplaySaveRow: return "EVERY FIGHT IS SAVED BY ITSELF (OFFLINE AND NETPLAY).";
        default:
            if (id >= kNetFound0 && id <= kNetFound3) return "A MATCH WAITING ON YOUR NETWORK. ENTER JOINS IT.";
            if (id >= kReplay0 && id <= kReplay9) {
                const int i = replay_page_ * kReplaysPerPage + (id - kReplay0);
                if (!replay_note_.empty()) return replay_note_;
                if (i < static_cast<int>(replays_.size())) {
                    const auto& r = replays_[static_cast<std::size_t>(i)];
                    std::string t = "P1 " + r.team1 + "   P2 " + r.team2;
                    if (r.winner == 1 || r.winner == 2) t += "   WINNER: P" + std::to_string(r.winner);
                    return t;
                }
            }
            return {};
    }
}

unsigned SystemMenu::life_state(unsigned side) const {
    if (settings_.cheat_health[side]) return 1;
    return (side == 0 ? settings_.cheat_p1_ko : settings_.cheat_p2_ko) ? 2u : 0u;
}

void SystemMenu::set_life_state(unsigned side, unsigned state) {
    settings_.cheat_health[side] = state == 1;
    (side == 0 ? settings_.cheat_p1_ko : settings_.cheat_p2_ko) = state == 2;
}

void SystemMenu::enforce_exclusions(int changed_row) {
    switch (changed_row) {
        case kCheatTimeStop:
            if (settings_.cheat_time_stop) settings_.cheat_round_time = 0;
            break;
        case kCheatRoundTime:
            if (settings_.cheat_round_time != 0) settings_.cheat_time_stop = false;
            break;
        default:
            break;
    }
}

void SystemMenu::open(const SystemSettings& settings, bool launcher) {
    ip_edit_ = false;
    name_edit_ = false;
    settings_ = settings;
    open_ = true;
    dirty_ = false;
    launcher_ = launcher;
    page_ = kHomePage;
    row_ = 0;
    armed_ = -1;
    // Vuelve a la pagina donde se cerro, si sigue teniendo sentido: no en el lanzador, no en la prueba de
    // controles (se abre desde otro lado) y no si cambio el estado de la red (cambian las filas).
    const int p = resume_page_;
    const bool same_net = resume_net_ == net_.state;
    if (!launcher && same_net && p != kHomePage && p != kPadTestPage &&
        !(p == kOverlayPage && overlay_from_replays_ && net_.state != 0)) {
        page_ = static_cast<Page>(p);
        const int n = static_cast<int>(visible_rows().size());
        row_ = n > 0 ? std::clamp(resume_row_, 0, n - 1) : 0;
        if (n == 0) { page_ = kHomePage; row_ = 0; }
    }
    // 0.9.26: en una partida en red F1 abre siempre en NETPLAY, en la primera fila (chat, delay, BACK TO SELECT...).
    if (!launcher && net_.state == 2) {
        page_ = kNetplayPage;
        row_ = 0;
    }
}

namespace {
// Tambien las letras del codigo de partida por internet (fase 10.2; sin I ni O, que no se usan).
constexpr char kIpChars[] = "0123456789.ABCDEFGHJKLMNPQRSTUVWXYZ ";
// Todos: con flechas se llega a cada letra del codigo y al espacio (borrar). Antes eran 12 fijos.
constexpr int kIpCount = static_cast<int>(sizeof kIpChars) - 1;
// NAME: espacio primero (borra), letras, numeros, guion y punto.
constexpr char kNameChars[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.|";
constexpr int kNameCount = static_cast<int>(sizeof kNameChars) - 1;
constexpr std::size_t kNameMax = 24;  // fase 9.4b (antes 12)
bool name_char(char& c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '.' || c == '|';
}
}  // namespace

void SystemMenu::name_edit_end() {
    name_edit_ = false;
    auto& n = name_ref();
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    dirty_ = true;
}

bool SystemMenu::focus_chat() {
    if (!open_ || net_.state != 2) return false;
    page_ = kNetplayPage;
    armed_ = -1;
    const auto rows = visible_rows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i] == kNetChatRow) { row_ = static_cast<int>(i); return true; }
    return false;
}

bool SystemMenu::on_text_row() const {
    if (open_ && page_ == kPhrasesPage) return current_row() >= kPhrase0Row && current_row() <= kPhrase7Row;  // 0.9.24
    if (open_ && page_ == kOverlayPage) return current_row() == kOvlP2NameRow;
    if (open_ && page_ == kNetplayPage && net_.state == 2) return current_row() == kNetChatRow;
    if (!open_ || !(page_ == kNetplayPage || page_ == kNetJoinPage || page_ == kNetWatchPage) || net_.state != 0) return false;
    const auto rows = visible_rows();
    return row_ >= 0 && row_ < static_cast<int>(rows.size()) &&
           (rows[static_cast<std::size_t>(row_)] == kNetNameRow || rows[static_cast<std::size_t>(row_)] == kNetAddressRow);
}

void SystemMenu::ip_edit_end() {
    ip_edit_ = false;
    std::string clean;
    for (char c : settings_.net_address)
        if (c != ' ') clean += c;
    settings_.net_address = clean;
    dirty_ = true;
}

void SystemMenu::move(int delta) {
    if (!open_ || delta == 0 || page_ == kPadTestPage)
        return;
    if (name_edit_) {
        auto& n = name_ref();
        if (name_cursor_ >= n.size()) n.resize(name_cursor_ + 1, ' ');
        int at = 0;
        for (int i = 0; i < kNameCount; ++i)
            if (kNameChars[i] == n[name_cursor_]) at = i;
        at = ((at - delta) % kNameCount + kNameCount) % kNameCount;  // ARRIBA avanza en el alfabeto
        n[name_cursor_] = kNameChars[at];
        dirty_ = true;
        return;
    }
    if (ip_edit_) {
        auto& a = settings_.net_address;
        if (ip_cursor_ >= a.size()) a.resize(ip_cursor_ + 1, '0');
        int at = 0;
        for (int i = 0; i < kIpCount; ++i)
            if (kIpChars[i] == a[ip_cursor_]) at = i;
        at = ((at - delta) % kIpCount + kIpCount) % kIpCount;  // ARRIBA sube el digito
        a[ip_cursor_] = kIpChars[at];
        dirty_ = true;
        return;
    }
    armed_ = -1;
    const auto rows = visible_rows();
    const int n = static_cast<int>(rows.size());
    if (n == 0)
        return;
    // 9.13: las lineas separadoras no se eligen; da la vuelta en los extremos.
    const int step = delta < 0 ? -1 : 1;
    for (int k = 0; k < std::abs(delta); ++k) {
        int r = row_;
        for (int guard = 0; guard < n; ++guard) {
            r = (r + step + n) % n;
            if (!is_gap(rows[static_cast<std::size_t>(r)])) break;
        }
        row_ = r;
    }
}

SystemMenu::Action SystemMenu::adjust(int delta) {
    if (!open_ || delta == 0 || page_ == kPadTestPage)
        return Action::None;
    if (page_ == kReplaysPage && current_row() == kReplaySaveRow) {
        settings_.save_replays = !settings_.save_replays;
        dirty_ = true;
        return Action::Changed;
    }
    if (page_ == kReplaysPage && current_row() == kOvlReplayInfoRow) {  // REPLAY INFO
        settings_.replay_info = !settings_.replay_info;
        dirty_ = true;
        return Action::Changed;
    }
    if (page_ == kReplaysPage && delta < 0 && replay_page_ == 0) return back();  // 9.13: izquierda vuelve
    if (page_ == kReplaysPage) {  // fase 11: izquierda/derecha cambian de pagina
        const int next = std::clamp(replay_page_ + (delta > 0 ? 1 : -1), 0, replay_pages() - 1);
        if (next != replay_page_) {
            replay_page_ = next;
            row_ = 3;  // primera repeticion de la pagina (9.13: tras SAVE REPLAYS, REPLAY INFO y la linea)
            replay_note_.clear();
        }
        return Action::None;
    }
    if (name_edit_) {
        auto& n = name_ref();
        if (delta < 0) {
            if (name_cursor_ > 0) --name_cursor_;
        } else if (name_cursor_ + 1 < kNameMax) {
            ++name_cursor_;
            if (name_cursor_ >= n.size()) n.resize(name_cursor_ + 1, ' ');
        }
        dirty_ = true;
        return Action::Changed;
    }
    if (ip_edit_) {
        auto& a = settings_.net_address;
        if (delta < 0) {
            if (ip_cursor_ > 0) --ip_cursor_;
        } else if (ip_cursor_ + 1 < 21) {
            ++ip_cursor_;
            if (ip_cursor_ >= a.size()) a.resize(ip_cursor_ + 1, ip_cursor_ > 0 ? a[ip_cursor_ - 1] : '0');
        }
        dirty_ = true;
        return Action::Changed;
    }
    const auto rows = visible_rows();
    if (rows.empty())
        return Action::None;
    if (row_ < 0 || row_ >= static_cast<int>(rows.size()))
        row_ = 0;
    const int id = rows[static_cast<std::size_t>(row_)];
    // 9.13 (como el port PS2): en la columna izquierda, derecha entra a la categoria; en las opciones,
    // izquierda sobre una fila sin valor vuelve atras y derecha abre las que llevan a otra pagina.
    if (page_ == kHomePage) {
        if (delta > 0 && page_of_home_row(id) != kHomePage) return activate();
        return Action::None;
    }
    if (!describe(id).has_value) {
        if (delta < 0) return back();
        if (id == kTrainDummyPageRow || id == kTrainRecPageRow || id == kNetOverlayRow || id == kNetPhrasesRow || id == kBoardPageRow || id == kCopyReportRow ||
            id == kNetCreateRow || id == kNetJoinRow || id == kNetWatchRow || id == kNetAdvRow || id == kNetChatSetRow || id == kCtlKeysRow)
            return activate();
        return Action::None;
    }
    if (id >= kPhrase0Row && id <= kPhrase7Row) return delta < 0 ? back() : Action::None;  // 0.9.24: se escriben
    // 0.9.27: CONTROLS
    if (id == kCtlPlayerRow) {
        ctl_player_ ^= 1u;
        ctl_device_ = ctl_.pad[ctl_player_].empty() ? 0u : 1u;
        ctl_device_set_ = false;
        return Action::None;
    }
    if (id == kCtlDeviceRow) {
        ctl_device_ ^= 1u;
        ctl_device_set_ = true;
        return Action::None;
    }
    if (id == kCtlDeadzoneRow) {
        ctl_.deadzone = std::clamp(ctl_.deadzone + (delta > 0 ? 5 : -5), 0, 90);
        return Action::CtlBindings;
    }
    if (id == kCtlRampRow) {
        ctl_.ramp = !ctl_.ramp;
        return Action::CtlBindings;
    }
    const int step = delta > 0 ? 1 : -1;
    auto cycle = [step](unsigned value, unsigned count) {
        return static_cast<unsigned>((static_cast<int>(value) + step + static_cast<int>(count)) %
                                     static_cast<int>(count));
    };
    switch (id) {
        case kOvlImageRow: {  // el PNG del perfil, el arte del port y los .png de overlays/
            std::vector<std::string> list{"", "builtin"};
            for (const auto& n : overlay_images_)
                if (n != "kofxi.png") list.push_back(n);
            int at = 0;
            for (std::size_t i = 0; i < list.size(); ++i)
                if (list[i] == settings_.overlay_image) at = static_cast<int>(i);
            const int n = static_cast<int>(list.size());
            settings_.overlay_image = list[static_cast<std::size_t>((at + step + n) % n)];
            dirty_ = true;
            return Action::Changed;
        }
        case kOvlLabelsRow: settings_.overlay_labels = !settings_.overlay_labels; dirty_ = true; return Action::Changed;
        case kOvlPlayersRow:
            settings_.set_players_state(cycle(settings_.players_state(), 3));
            dirty_ = true;
            return Action::Changed;
        case kOvlStatsRow: settings_.show_fps = !settings_.show_fps; dirty_ = true; return Action::Changed;
        case kOvlFullRow: settings_.net_full_stats = !settings_.net_full_stats; dirty_ = true; return Action::Changed;
        case kOvlComboRow: settings_.combo_damage = !settings_.combo_damage; dirty_ = true; return Action::Changed;
        case kOvlWatchersRow: settings_.show_watchers = !settings_.show_watchers; dirty_ = true; return Action::Changed;
        case kOvlStreamRow: settings_.stream_files = !settings_.stream_files; dirty_ = true; return Action::Changed;
        case kOvlChatRow: settings_.net_chat = !settings_.net_chat; dirty_ = true; return Action::Changed;
        case kOvlReplayInfoRow: settings_.replay_info = !settings_.replay_info; dirty_ = true; return Action::Changed;
        case kOvlInputsRow: settings_.input_history = !settings_.input_history; dirty_ = true; return Action::Changed;
        case kOvlMeterRow: settings_.frame_meter = !settings_.frame_meter; dirty_ = true; return Action::Changed;
        case kTrainHitboxRow: settings_.hitboxes = !settings_.hitboxes; dirty_ = true; return Action::Changed;
        case kTrainBoxSyncRow: settings_.hitbox_sync = !settings_.hitbox_sync; dirty_ = true; return Action::Changed;
        case kTrainMeterPosRow: settings_.meter_top = !settings_.meter_top; dirty_ = true; return Action::Changed;
        case kTrainSpeedRow: {
            static const unsigned kSpeeds[] = {100, 75, 50, 25};
            unsigned i = 0;
            while (i < 3 && kSpeeds[i] != settings_.speed) ++i;
            settings_.speed = kSpeeds[(i + (step < 0 ? 3u : 1u)) % 4u];
            dirty_ = true;
            return Action::Changed;
        }
        case kTrainDummyRow: settings_.dummy_side = cycle(std::min(settings_.dummy_side, 3u), 4); dirty_ = true; return Action::Changed;
        case kTrainGuardRow: settings_.dummy_guard = cycle(std::min(settings_.dummy_guard, 3u), 4); dirty_ = true; return Action::Changed;
        case kTrainGuardTypeRow: settings_.dummy_guard_type = cycle(std::min(settings_.dummy_guard_type, 1u), 2); dirty_ = true; return Action::Changed;
        case kTrainStanceRow: settings_.dummy_stance = cycle(std::min(settings_.dummy_stance, 4u), 5); dirty_ = true; return Action::Changed;
        case kTrainSwapRow: settings_.dummy_swap = !settings_.dummy_swap; dirty_ = true; return Action::Changed;
        case kTrainReversalRow: settings_.rec_reversal = cycle(std::min(settings_.rec_reversal, 4u), 5); dirty_ = true; return Action::Changed;
        case kRecTypeRow: settings_.rec_type = cycle(std::min(settings_.rec_type, 1u), 2); dirty_ = true; return Action::Changed;
        case kTakeSideRow: settings_.take_side = cycle(std::min(settings_.take_side, 1u), 2); dirty_ = true; return Action::Changed;
        case kTakeOtherRow: settings_.take_other = cycle(std::min(settings_.take_other, 2u), 3); dirty_ = true; return Action::Changed;
        case kRecAlignRow: settings_.rec_align = cycle(std::min(settings_.rec_align, 1u), 2); dirty_ = true; return Action::Changed;
        case kRecCountdownRow: settings_.rec_countdown = cycle(std::min(settings_.rec_countdown, 5u), 6); dirty_ = true; return Action::Changed;
        case kTrainRevTimingRow:
            settings_.rec_offset = std::clamp(settings_.rec_offset + step, -5, 5);
            dirty_ = true;
            return Action::Changed;
        case kRecSlotRow: settings_.rec_slot = cycle(std::min(settings_.rec_slot, 3u), 4); dirty_ = true; return Action::Changed;
        case kRecPlaybackRow: settings_.rec_playback = cycle(std::min(settings_.rec_playback, 3u), 4); dirty_ = true; return Action::Changed;
        case kRecHotkeyRow: settings_.rec_hotkey = !settings_.rec_hotkey; dirty_ = true; return Action::Changed;
        case kOvlTeamsRow: settings_.team_names = !settings_.team_names; dirty_ = true; return Action::Changed;
        case kNetModeRow: {
            cycle_net_mode(step);
            // Cambian las filas de abajo; el cursor sigue en MODE (desde la fase 10.1 NAME va arriba).
            const auto now = visible_rows();
            row_ = 0;
            for (std::size_t i = 0; i < now.size(); ++i)
                if (now[i] == kNetModeRow) row_ = static_cast<int>(i);
            break;
        }
        case kNetDelayRow: {
            if (net_.state == 2) {
                // En partida (fase 10.3): el retraso del control propio, 0-6. El rival no cambia.
                const int d = std::clamp(net_.delay + step, 0, 6);
                if (net_.delay < 0 || d == net_.delay) return Action::None;
                net_.delay = d;
                return Action::NetDelay;
            }
            // AUTO, AUTO LOW, 0, 1, ... 6
            const int idx = settings_.net_delay == kNetDelayAuto      ? 0
                            : settings_.net_delay == kNetDelayAutoLow ? 1
                                                                      : static_cast<int>(settings_.net_delay) + 2;
            const int next = std::clamp(idx + step, 0, 8);
            settings_.net_delay = next == 0 ? kNetDelayAuto : next == 1 ? kNetDelayAutoLow : static_cast<unsigned>(next - 2);
            break;
        }
        case kNetRecentRow:
            if (!settings_.net_recent.empty()) {
                const auto n = static_cast<int>(settings_.net_recent.size());
                recent_ = static_cast<std::size_t>(((static_cast<int>(recent_) + step) % n + n) % n);
            }
            break;
        case kNetWindowRow:
            settings_.net_window = static_cast<unsigned>(std::clamp(static_cast<int>(settings_.net_window) + step, 4, 8));
            break;
        case kNetSetRow: {
            static const unsigned kSets[] = {0, 3, 5, 10};
            unsigned i = 0;
            for (unsigned k = 0; k < 4; ++k)
                if (kSets[k] == settings_.net_set) i = k;
            settings_.net_set = kSets[cycle(i, 4)];
            break;
        }
        case kNetQuickRow:
            quick_ = cycle(quick_ % 8, 8);
            return Action::None;
        case kNetChatRow: return Action::None;
        case kNetUpnpRow: settings_.net_upnp = !settings_.net_upnp; break;
        case kNetWheelRow: settings_.net_wheel = cycle(settings_.net_wheel % 4, 4); break;
        case kDisplayModeRow: return Action::ToggleFullscreen;
        case kWindowShapeRow:
            settings_.window_wide = !settings_.window_wide;
            break;
        case kScaleRow:
            settings_.scale = static_cast<unsigned>(
                std::clamp(static_cast<int>(settings_.scale) + step, 1, 3));
            break;
        case kFilterRow: {
            // SHARP -> SHARP+ -> SMOOTH (fase 10.3) -> CRT (0.9.15); hacia la izquierda, al reves.
            int f = settings_.crt ? 3 : settings_.sharp_plus ? 1 : settings_.smooth ? 2 : 0;
            f = (f + (step < 0 ? 3 : 1)) % 4;
            settings_.sharp_plus = f == 1;
            settings_.smooth = f == 2;
            settings_.crt = f == 3;
            break;
        }
        case kTspFilterRow:
            settings_.bilinear = !settings_.bilinear;
            break;
        case kLatencyRow:
            settings_.low_latency = !settings_.low_latency;
            break;
        case kRunAheadRow:
            // 9.8: solo OFF y 1. El nivel 2 da tirones entre rounds (la rafaga emula de golpe las cargas
            // del juego); vuelve cuando eso este resuelto.
            // 0.9.23: OFF -> AUTO -> 1 FRAME (0, 2, 1).
            settings_.run_ahead = step >= 0 ? (settings_.run_ahead == 0 ? 2u : settings_.run_ahead == 2 ? 1u : 0u)
                                            : (settings_.run_ahead == 0 ? 1u : settings_.run_ahead == 1 ? 2u : 0u);
            break;
        case kPresentRow:
            settings_.present = cycle(settings_.present, 3);
            break;
        case kGpuRow:
            settings_.gpu = cycle(settings_.gpu, 3);
            break;
        case kOverlayRow:
            settings_.overlay = !settings_.overlay;
            settings_.overlay_set = true;
            break;
        case kFpsRow:
            settings_.show_fps = !settings_.show_fps;
            break;
        case kVolumeRow:
            settings_.master_volume = static_cast<unsigned>(
                std::clamp(static_cast<int>(settings_.master_volume) + step, 0, 10));
            break;
        case kFreePlayRow:
            settings_.free_play = !settings_.free_play;
            break;
        case kBoardAttractRow:
            if (settings_.board_known) settings_.board_attract_sound = !settings_.board_attract_sound;
            break;
        case kBoardStereoRow:
            if (settings_.board_known) settings_.board_stereo = !settings_.board_stereo;
            break;
        case kUnlockBossesRow:
            settings_.unlock_bosses = !settings_.unlock_bosses;
            break;
        case kSameCharsRow:
            settings_.same_chars = !settings_.same_chars;
            break;
        case kStageRow:
            settings_.cheat_stage = cycle(settings_.cheat_stage, 10);
            break;
        case kVsLimitRow:
            settings_.cheat_vs_limit = cycle(settings_.cheat_vs_limit, 6);
            break;
        case kCheatTimeStop:
            settings_.cheat_time_stop = !settings_.cheat_time_stop;
            break;
        case kCheatSelectTime:
            settings_.cheat_select_free = !settings_.cheat_select_free;
            break;
        case kCheatLdmAny:
            settings_.cheat_ldm_any = !settings_.cheat_ldm_any;
            break;
        case kCheatP1Life:
            set_life_state(0, cycle(life_state(0), 3));
            break;
        case kCheatP2Life:
            set_life_state(1, cycle(life_state(1), 3));
            break;
        case kCheatP1Super:
            settings_.cheat_super[0] = !settings_.cheat_super[0];
            break;
        case kCheatP2Super:
            settings_.cheat_super[1] = !settings_.cheat_super[1];
            break;
        case kCheatP1Tag:
            settings_.cheat_tag[0] = !settings_.cheat_tag[0];
            break;
        case kCheatP2Tag:
            settings_.cheat_tag[1] = !settings_.cheat_tag[1];
            break;
        case kCheatCpuStop:
            settings_.cheat_cpu_stop = !settings_.cheat_cpu_stop;
            break;
        case kCheatJudge:
            settings_.cheat_judge = cycle(settings_.cheat_judge, 4);
            break;
        case kCtlMenuButtonRow:
            settings_.menu_button = cycle(std::min(settings_.menu_button, 2u), 3);
            break;
        case kCtlSocdRow:
            settings_.socd = cycle(std::min(settings_.socd, 3u), 4);
            break;
        case kCheatRoundTime: {
            static const unsigned kTimes[] = {0, 10, 20, 30, 60};
            unsigned idx = 0;
            for (unsigned i = 0; i < 5; ++i)
                if (kTimes[i] == settings_.cheat_round_time) idx = i;
            settings_.cheat_round_time = kTimes[cycle(idx, 5)];
            break;
        }
        default:
            return Action::None;
    }
    enforce_exclusions(id);
    dirty_ = true;
    return Action::Changed;
}

SystemMenu::Action SystemMenu::activate() {
    if (!open_)
        return Action::None;
    const auto rows = visible_rows();
    if (rows.empty())
        return Action::None;
    if (row_ < 0 || row_ >= static_cast<int>(rows.size()))
        row_ = 0;
    const int id = rows[static_cast<std::size_t>(row_)];
    if (id == kNetPhrasesRow) {  // 0.9.24
        page_ = kPhrasesPage;
        row_ = 0;
        phrase_blank_ = -1;
        return Action::None;
    }
    if (id >= kPhrase0Row && id <= kPhrase7Row) {  // ENTER vacia la frase para escribir otra
        settings_.net_phrases[static_cast<unsigned>(id - kPhrase0Row)].clear();
        phrase_blank_ = id;
        dirty_ = true;
        return Action::Changed;
    }
    if (id == kPhrasesResetRow) {
        if (armed_ != id) {
            armed_ = id;
            return Action::None;
        }
        armed_ = -1;
        for (auto& p : settings_.net_phrases) p.clear();
        phrase_blank_ = -1;
        dirty_ = true;
        return Action::Changed;
    }
    if (id == kStartRow && launcher_)
        return Action::Launch;
    if (id == kCloseRow)
        return back();
    if (id == kResumeRow)
        return Action::Close;
    if (id == kDisplayModeRow) return Action::ToggleFullscreen;
    if (id == kWindowShapeRow) return adjust(1);
    if (is_gap(id)) return Action::None;
    if (id == kCtlKeysRow) return Action::Controllers;
    if (id == kCtlPlayerRow || id == kCtlDeviceRow || id == kCtlDeadzoneRow || id == kCtlRampRow) return adjust(1);
    if (id == kCtlRemapRow) return Action::CtlRemap;
    if (id == kCtlSwapRow) return Action::CtlSwap;
    if (id == kCtlTestRow) {
        page_ = kPadTestPage;
        pad_test_from_controls_ = true;
        pad_test_player_ = ctl_player_;
        pad_test_ = 0xFFFFu;
        return Action::None;
    }
    if (id == kOvlImageRow || id == kOvlLabelsRow) return adjust(1);
    if (id == kReplaysRow) {
        page_ = kReplaysPage;
        replay_page_ = 0;
        replay_note_.clear();
        row_ = replays_.empty() ? 0 : 3;  // 9.13: SAVE REPLAYS, REPLAY INFO, linea y la primera
        return Action::None;
    }
    if (id == kReplaySaveRow) return adjust(1);
    if (id >= kReplay0 && id <= kReplay9) {
        replay_pick_ = replay_page_ * kReplaysPerPage + (id - kReplay0);
        return Action::ReplayPlay;
    }
    if (page_ == kHomePage && page_of_home_row(id) != kHomePage) {  // una categoria: sus opciones toman el foco
        page_ = page_of_home_row(id);
        overlay_from_replays_ = false;
        overlay_from_home_ = page_ == kOverlayPage;
        row_ = 0;
        armed_ = -1;
        return Action::None;
    }
    // 0.9.27: NETPLAY por rol. Entrar a una pagina elige el rol (lo que antes era MODE).
    if (id == kNetCreateRow || id == kNetJoinRow || id == kNetWatchRow) {
        settings_.net_host = id == kNetCreateRow;
        settings_.net_watch = id == kNetWatchRow;
        dirty_ = true;
        page_ = id == kNetCreateRow ? kNetHostPage : id == kNetJoinRow ? kNetJoinPage : kNetWatchPage;
        row_ = 0;
        if (id == kNetCreateRow) {  // el cursor en CREATE MATCH: lo normal es crear con lo de siempre
            const auto r = visible_rows();
            for (std::size_t i = 0; i < r.size(); ++i)
                if (r[i] == kNetStartRow) row_ = static_cast<int>(i);
        }
        return Action::Changed;
    }
    if (id == kNetAdvRow || id == kNetChatSetRow) {
        page_ = id == kNetAdvRow ? kNetAdvPage : kNetChatPage;
        row_ = 0;
        return Action::None;
    }
    if (id == kNetCopyCodeRow) return Action::NetCopyCode;
    if (id == kNetModeRow) {
        cycle_net_mode(1);
        // El cursor sigue en MODE (desde la fase 10.1 NAME va arriba).
        const auto now = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < now.size(); ++i)
            if (now[i] == kNetModeRow) row_ = static_cast<int>(i);
        dirty_ = true;
        return Action::Changed;
    }
    if (id == kNetStartRow) {
        if (net_.state == 1) return Action::NetCancel;
        if (!settings_.net_host && settings_.net_address.empty()) return Action::None;
        return Action::NetStart;
    }
    if (id == kBoardPageRow) {  // 0.9.25: GAME > ARCADE BOARD
        page_ = kBoardPage;
        row_ = 0;
        return Action::None;
    }
    if (id == kNetOverlayRow) {  // NETPLAY INFO
        page_ = kNetInfoPage;
        row_ = 0;
        return Action::None;
    }
    if (id == kInfoRow) {
        overlay_from_replays_ = false;
        overlay_from_home_ = true;
        page_ = kOverlayPage;
        // Desde REPLAYS el cursor va a lo de las repeticiones; desde NETPLAY, arriba.
        row_ = 0;
        if (overlay_from_replays_) {
            const auto rows = visible_rows();
            for (std::size_t i = 0; i < rows.size(); ++i)
                if (rows[i] == kOvlReplayInfoRow) row_ = static_cast<int>(i);
        }
        return Action::None;
    }
    if (id == kOvlPlayersRow || id == kOvlStatsRow || id == kOvlFullRow || id == kOvlComboRow ||
        id == kOvlWatchersRow || id == kOvlStreamRow || id == kOvlChatRow || id == kOvlReplayInfoRow || id == kOvlInputsRow || id == kOvlTeamsRow ||
        id == kOvlMeterRow || id == kTrainHitboxRow || id == kTrainBoxSyncRow || id == kTrainMeterPosRow || id == kTrainSpeedRow ||
        id == kTrainDummyRow || id == kTrainGuardRow ||
        id == kTrainGuardTypeRow || id == kTrainStanceRow || id == kTrainSwapRow || id == kTrainReversalRow ||
        id == kRecSlotRow || id == kRecPlaybackRow || id == kRecHotkeyRow || id == kRecTypeRow ||
        id == kRecCountdownRow || id == kTrainRevTimingRow || id == kRecAlignRow)
        return adjust(1);
    if (id == kTakeSideRow) return Action::TakeOver;  // ENTER toma el lado elegido (izq./der. lo cambian)
    if (id == kTakeOtherRow) return adjust(1);
    if (id == kTakeRetryRow) return Action::TakeRetry;
    if (id == kTakeResumeRow) return Action::TakeResume;
    if (id == kTakeStopRow) return Action::ReplayStop;
    if (id == kTrainJoinRow) return Action::JoinP2;
    if (id == kTrainPauseRow) return Action::Pause;
    if (id == kCopyReportRow) {  // 0.9.28: guarda y copia el reporte y muestra los pasos
        page_ = kReportPage;
        row_ = 0;
        return Action::CopyReport;
    }
    if (id == kReportCopyRow) return Action::CopyReport;
    if (id == kReportIssueRow) return Action::ReportIssue;
    if (id == kReportFolderRow) return Action::ReportFolder;
    if (id == kTrainStepRow) return Action::FrameStep;
    if (id == kRecRecordRow) return Action::RecRecord;
    if (id == kRecPlayRow) return Action::RecPlay;
    if (id == kRecClearRow) {
        if (armed_ != kRecClearRow) {
            armed_ = kRecClearRow;
            return Action::None;
        }
        armed_ = -1;
        rec_slots_[std::min(settings_.rec_slot, 3u)] = 0;
        return Action::RecClear;
    }
    if (id == kTrainDummyPageRow || id == kTrainRecPageRow) {
        page_ = id == kTrainDummyPageRow ? kDummyPage : kRecordPage;
        row_ = 0;
        armed_ = -1;
        return Action::None;
    }
    if (id == kNetPadTestRow) {
        page_ = kPadTestPage;
        pad_test_ = 0xFFFFu;
        return Action::None;
    }
    if (id == kNetLeaveRow) {
        if (armed_ != id) {
            armed_ = id;
            return Action::None;
        }
        armed_ = -1;
        return Action::NetLeave;
    }
    if (id == kNetBackSelectRow) {  // 0.9.26: dos veces, como LEAVE NETPLAY
        if (armed_ != id) {
            armed_ = id;
            return Action::None;
        }
        armed_ = -1;
        return Action::NetBackSelect;
    }
    if (id >= kNetFound0 && id <= kNetFound3) {
        const auto i = static_cast<std::size_t>(id - kNetFound0);
        if (i >= net_.found.size() || !net_.found[i].compatible) return Action::None;
        settings_.net_address = net_.found[i].address;
        dirty_ = true;
        return Action::NetStart;
    }
    if (id == kNetRecentRow) {
        if (recent_ >= settings_.net_recent.size()) return Action::None;
        settings_.net_address = settings_.net_recent[recent_];
        dirty_ = true;
        return Action::NetStart;
    }
    if (id == kNetNameRow || id == kOvlP2NameRow) {
        if (name_edit_) {
            name_edit_end();
            return Action::Changed;
        }
        name_edit_ = true;
        name_p2_ = id == kOvlP2NameRow;
        auto& n = name_ref();
        if (n.empty()) n = "A";
        name_cursor_ = std::min(n.size() - 1, kNameMax - 1);
        return Action::None;
    }
    if (id == kNetAddressRow) {
        if (ip_edit_) {
            ip_edit_end();
            return Action::Changed;
        }
        ip_edit_ = true;
        if (settings_.net_address.empty()) settings_.net_address = "192.168.1.1";
        ip_cursor_ = settings_.net_address.size() - 1;
        return Action::None;
    }
    if (id == kNetDelayRow || id == kNetWindowRow) return Action::None;
    if (id == kNetSetRow || id == kNetUpnpRow || id == kNetWheelRow) return adjust(1);
    if (id == kNetChatRow) {
        if (chat_text_.empty()) return Action::None;
        chat_out_.swap(chat_text_);
        chat_text_.clear();
        return Action::ChatSend;
    }
    if (id == kNetQuickRow) {
        chat_out_ = quick_phrase(settings_, quick_ % 8);
        return Action::ChatSend;
    }
    if (id == kUpdateRow && (update_failed_ || !update_can_)) {
        armed_ = -1;
        return Action::OpenDownloadPage;
    }
    if (id == kResetRow || id == kExitRow || id == kBoardTestRow || id == kUpdateRow) {
        if (armed_ != id) {
            armed_ = id;  // primera pulsacion: pide confirmar
            return Action::None;
        }
        armed_ = -1;
        return id == kResetRow ? Action::Reset : id == kExitRow ? Action::Exit
             : id == kUpdateRow ? Action::Update : Action::BoardTest;
    }
    armed_ = -1;
    switch (id) {
        case kFreePlayRow: settings_.free_play = !settings_.free_play; break;
        case kBoardAttractRow: if (settings_.board_known) settings_.board_attract_sound = !settings_.board_attract_sound; break;
        case kBoardStereoRow: if (settings_.board_known) settings_.board_stereo = !settings_.board_stereo; break;
        case kUnlockBossesRow: settings_.unlock_bosses = !settings_.unlock_bosses; break;
        case kSameCharsRow: settings_.same_chars = !settings_.same_chars; break;
        case kStageRow: settings_.cheat_stage = (settings_.cheat_stage + 1) % 10; break;
        case kVsLimitRow: settings_.cheat_vs_limit = (settings_.cheat_vs_limit + 1) % 6; break;
        case kCheatTimeStop: settings_.cheat_time_stop = !settings_.cheat_time_stop; break;
        case kCheatSelectTime: settings_.cheat_select_free = !settings_.cheat_select_free; break;
        case kCheatLdmAny: settings_.cheat_ldm_any = !settings_.cheat_ldm_any; break;
        case kCheatP1Life: set_life_state(0, (life_state(0) + 1) % 3); break;
        case kCheatP2Life: set_life_state(1, (life_state(1) + 1) % 3); break;
        case kCheatP1Super: settings_.cheat_super[0] = !settings_.cheat_super[0]; break;
        case kCheatP2Super: settings_.cheat_super[1] = !settings_.cheat_super[1]; break;
        case kCheatP1Tag: settings_.cheat_tag[0] = !settings_.cheat_tag[0]; break;
        case kCheatP2Tag: settings_.cheat_tag[1] = !settings_.cheat_tag[1]; break;
        case kCheatCpuStop: settings_.cheat_cpu_stop = !settings_.cheat_cpu_stop; break;
        case kCheatJudge: settings_.cheat_judge = (settings_.cheat_judge + 1) % 4; break;
        case kCtlMenuButtonRow: settings_.menu_button = (std::min(settings_.menu_button, 2u) + 1) % 3; break;
        case kCtlSocdRow: settings_.socd = (std::min(settings_.socd, 3u) + 1) % 4; break;
        case kCheatRoundTime: {
            static const unsigned kTimes[] = {0, 10, 20, 30, 60};
            unsigned idx = 0;
            for (unsigned i = 0; i < 5; ++i)
                if (kTimes[i] == settings_.cheat_round_time) idx = i;
            settings_.cheat_round_time = kTimes[(idx + 1) % 5];
            break;
        }
        default: return Action::None;
    }
    enforce_exclusions(id);
    dirty_ = true;
    return Action::Changed;
}

void SystemMenu::open_replays(int pick) {
    if (!open_) return;
    page_ = kReplaysPage;
    replay_note_.clear();
    const int n = static_cast<int>(replays_.size());
    if (pick < 0 || pick >= n) pick = 0;
    replay_page_ = n ? pick / kReplaysPerPage : 0;
    row_ = 0;
    const auto rows = visible_rows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i] == kReplay0 + pick % kReplaysPerPage) row_ = static_cast<int>(i);
}

SystemMenu::Action SystemMenu::back() {
    if (!open_) return Action::None;
    if (name_edit_) {
        name_edit_end();
        return Action::Changed;
    }
    if (ip_edit_) {
        ip_edit_end();
        return Action::Changed;
    }
    if (page_ == kHomePage) return Action::Close;
    armed_ = -1;
    auto focus = [&](Page page, int id) {
        page_ = page;
        const auto rows = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i] == id) row_ = static_cast<int>(i);
    };
    if (page_ == kPadTestPage && pad_test_from_controllers_) {
        // 0.9.27: QUICK REMAP (y TEST desde otro lado) vuelven a CONTROLS, en QUICK REMAP.
        pad_test_from_controllers_ = false;
        pad_test_player_ = 0;
        focus(kControlsPage, kCtlRemapRow);
        return Action::None;
    }
    if (page_ == kPadTestPage && pad_test_from_controls_) {
        pad_test_from_controls_ = false;
        focus(kControlsPage, kCtlTestRow);
        return Action::None;
    }
    if (page_ == kPadTestPage) {
        focus(kNetplayPage, kNetPadTestRow);
        return Action::None;
    }
    if (page_ == kNetInfoPage) {
        focus(kNetplayPage, kNetOverlayRow);
        return Action::None;
    }
    if (page_ == kBoardPage) {  // 0.9.25
        focus(kCheatsPage, kBoardPageRow);
        return Action::None;
    }
    if (page_ == kReportPage) {  // 0.9.28
        focus(kSystemPage, kCopyReportRow);
        return Action::None;
    }
    if (page_ == kPhrasesPage) {  // 0.9.24 (0.9.27: sin red, desde CHAT SETTINGS)
        phrase_blank_ = -1;
        if (net_.state == 2) focus(kNetplayPage, kNetPhrasesRow);
        else focus(kNetChatPage, kNetPhrasesRow);
        return Action::None;
    }
    if (page_ == kNetHostPage || page_ == kNetJoinPage || page_ == kNetWatchPage) {  // 0.9.27
        focus(kNetplayPage, page_ == kNetHostPage ? kNetCreateRow : page_ == kNetJoinPage ? kNetJoinRow : kNetWatchRow);
        return Action::None;
    }
    if (page_ == kNetAdvPage) {
        focus(kNetHostPage, kNetAdvRow);
        return Action::None;
    }
    if (page_ == kNetChatPage) {
        focus(kNetplayPage, kNetChatSetRow);
        return Action::None;
    }
    if (page_ == kDummyPage || page_ == kRecordPage) {  // vuelve a PRACTICE, a la fila de la que salio
        focus(kPracticePage, page_ == kDummyPage ? kTrainDummyPageRow : kTrainRecPageRow);
        return Action::None;
    }
    // Una categoria: vuelve a la columna izquierda, en esa categoria.
    overlay_from_home_ = false;
    overlay_from_replays_ = false;
    focus(kHomePage, home_row_of(page_));
    return Action::None;
}

void SystemMenu::type_text(const std::string& text) {
    if (!open_ || text.empty()) return;
    if (page_ == kPhrasesPage) {  // 0.9.24: QUICK CHAT MESSAGES
        const int id = current_row();
        if (id < kPhrase0Row || id > kPhrase7Row) return;
        const unsigned i = static_cast<unsigned>(id - kPhrase0Row);
        std::string& t = settings_.net_phrases[i];
        // Sin texto propio se escribe sobre la de fabrica (retroceso la acorta), salvo recien vaciada con ENTER.
        if (t.empty() && phrase_blank_ != id) t = default_quick_phrase(i);
        for (char c : text) {
            if (c == '\x16') t.clear();  // Ctrl+V: lo pegado reemplaza la frase
            else if (c == '\b') { if (!t.empty()) t.pop_back(); }
            else if (c >= 32 && c < 127 && c != '|' && t.size() < kQuickPhraseMax && !(c == ' ' && t.empty()))
                t += static_cast<char>(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
        }
        phrase_blank_ = t.empty() ? id : -1;
        if (t == default_quick_phrase(i)) t.clear();
        dirty_ = true;
        return;
    }
    if (page_ == kNetplayPage && net_.state == 2) {  // 0.9.20: SAY
        if (current_row() != kNetChatRow) return;
        for (char c : text) {
            if (c == '\x16') continue;
            if (c == '\b') { if (!chat_text_.empty()) chat_text_.pop_back(); }
            else if (c >= 32 && c < 127 && chat_text_.size() < 100 && !(c == ' ' && chat_text_.empty())) chat_text_ += c;
        }
        return;
    }
    const bool p2_row = page_ == kOverlayPage && current_row() == kOvlP2NameRow;
    if (!p2_row && (!(page_ == kNetplayPage || page_ == kNetJoinPage || page_ == kNetWatchPage) || net_.state != 0)) return;
    if (ip_edit_) ip_edit_end();
    if (name_edit_) name_edit_end();
    const auto rows = visible_rows();
    if (row_ < 0 || row_ >= static_cast<int>(rows.size())) return;
    const int id = rows[static_cast<std::size_t>(row_)];
    if (id == kNetNameRow || id == kOvlP2NameRow) {
        auto& n = id == kOvlP2NameRow ? settings_.p2_name : settings_.net_name;
        for (char c : text) {
            if (c == '\x16') n.clear();  // Ctrl+V: lo pegado reemplaza el nombre
            else if (c == '\b') { if (!n.empty()) n.pop_back(); }
            else if (name_char(c) && n.size() < kNameMax && !(c == ' ' && n.empty())) n += c;
        }
        dirty_ = true;
        return;
    }
    if (id != kNetAddressRow) return;
    for (const char c : text) {
        if (c == '\x16') {
            // Ctrl+V: lo pegado reemplaza la direccion.
            settings_.net_address.clear();
        } else if (c == '\b') {
            if (!settings_.net_address.empty()) settings_.net_address.pop_back();
        } else if (((c >= '0' && c <= '9') || c == '.' || c == ':' || c == '-' || (c >= 'A' && c <= 'Z') ||
                    (c >= 'a' && c <= 'z')) &&
                   settings_.net_address.size() < 21) {
            // Letras: codigo de partida por internet (fase 10.2), siempre en mayusculas.
            settings_.net_address += (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
        }
    }
    dirty_ = true;
}

namespace {
// 9.13: los colores del menu del port PS2 (RGBA, rojo en el byte bajo), los mismos en los dos ports.
constexpr u32 rgba_of(int r, int g, int b, int a) {
    return static_cast<u32>(r) | static_cast<u32>(g) << 8 | static_cast<u32>(b) << 16 | static_cast<u32>(a) << 24;
}
constexpr u32 kMPanel = rgba_of(14, 16, 22, 230), kMFrame = rgba_of(96, 104, 124, 255),
              kMTitle = rgba_of(240, 170, 60, 255), kMText = rgba_of(226, 229, 236, 255),
              kMBar = rgba_of(236, 150, 40, 250), kMBarText = rgba_of(16, 16, 20, 255),
              kMDim = rgba_of(140, 146, 162, 255), kMBarDim = rgba_of(96, 62, 22, 255),
              kMSel = rgba_of(40, 44, 56, 255), kMTag = rgba_of(90, 170, 240, 255), kMOff = rgba_of(70, 74, 88, 255);

// Un texto partido en lineas de a lo mas `chars` letras, por los espacios.
std::vector<std::string> wrap_text(const std::string& text, std::size_t chars) {
    std::vector<std::string> out;
    std::string rest = text;
    while (!rest.empty()) {
        if (rest.size() <= chars) {
            out.push_back(rest);
            break;
        }
        std::size_t cut = rest.rfind(' ', chars);
        if (cut == std::string::npos || cut == 0) cut = chars;
        out.push_back(rest.substr(0, cut));
        rest.erase(0, cut);
        while (!rest.empty() && rest.front() == ' ') rest.erase(0, 1);
    }
    return out;
}

// 9.13: el marco comun del menu (medidas de zn-fighters, colores del port PS2). Lo usan CONTROLLERS y
// CONTROLLER TEST, para que se vean igual que el menu F1: mismo panel, misma escala, mismo encabezado.
namespace {
struct MenuFrame {
    u32* px;
    unsigned pitch, width, height;
    int s, ox, oy, units_w, units_h;
    unsigned us;
    int line;
    static constexpr int kPad = 9, kTop = 34, kRefH = 310, kOptionH = 16, kGap = 8, kDescLines = 2;
    static constexpr int kBody = kRefH - kTop - 2 - 5 - kDescLines * 10 - 4 - 10 - kPad;  // 226
    int u(int v) const { return v * s; }
    void rect(int x, int y, int rw, int rh, u32 c) const { fill_rect(px, pitch, width, height, ox + x, oy + y, rw, rh, c); }
    void text(int x, int y, unsigned sc, const std::string& str, u32 c) const {
        draw_text(px, pitch, width, height, ox + x, oy + y, str, TextStyle{c, 0, sc});
    }
    static int chars(const std::string& str) { return static_cast<int>(str.size()); }
    static std::string fit(const std::string& str, std::size_t max) {
        return str.size() <= max ? str : str.substr(0, max - 3) + "...";
    }
};

MenuFrame begin_frame(u32* px, unsigned pitch, unsigned width, unsigned height, const std::string& corner) {
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    fill_rect(px, pitch, width, height, 0, 0, w, h, kUiShade);
    MenuFrame f{px, pitch, width, height, 1, 0, 0, 620, MenuFrame::kRefH, 1u, 1};
    f.s = std::clamp(std::min(h * 88 / 100 / MenuFrame::kRefH, w * 9 / 10 / 560), 1, 6);  // como SystemMenu::draw
    f.units_w = std::min(620, w * 9 / 10 / f.s);
    f.us = static_cast<unsigned>(f.s);
    f.line = std::max(1, f.s / 2);
    const int pw = f.units_w * f.s, ph = f.units_h * f.s;
    f.ox = std::max(0, (w - pw) / 2);
    f.oy = std::max(0, (h - ph) / 2);
    f.rect(0, 0, pw, ph, kMPanel);
    f.rect(0, ph - f.line, pw, f.line, kMFrame);
    f.rect(0, 0, f.line, ph, kMFrame);
    f.rect(pw - f.line, 0, f.line, ph, kMFrame);
    f.rect(0, 0, pw, f.u(1), kMBar);
    const int pad = MenuFrame::kPad;
    f.text(f.u(pad), f.u(9), 2 * f.us, "KOF XI", kMTitle);
    f.rect(f.u(pad + 6 * 12 + 3), f.u(9 + 6), f.u(2), f.u(2), kMDim);
    f.text(f.u(pad + 6 * 12 + 10), f.u(9), 2 * f.us, "MENU", kMText);
    f.text(f.u(f.units_w - pad - MenuFrame::chars(corner) * 6 + 1), f.u(13), f.us, corner, kMDim);
    f.rect(f.u(pad), f.u(MenuFrame::kTop - 4), f.u(f.units_w - 2 * pad), f.line, kMFrame);
    return f;
}

// Abajo, como en el menu: la descripcion (2 lineas) y las teclas.
void end_frame(const MenuFrame& f, const std::string& help, u32 help_color, const std::string& keys) {
    const int pad = MenuFrame::kPad;
    const int dy = MenuFrame::kTop + MenuFrame::kBody + 2;
    f.rect(f.u(pad), f.u(dy), f.u(f.units_w - 2 * pad), f.line, kMFrame);
    const auto lines = wrap_text(help, static_cast<std::size_t>((f.units_w - 2 * pad) / 6));
    for (int i = 0; i < std::min(MenuFrame::kDescLines, static_cast<int>(lines.size())); ++i)
        f.text(f.u(pad), f.u(dy + 5 + i * 10), f.us, lines[static_cast<std::size_t>(i)], help_color);
    f.text(f.u(pad), f.u(f.units_h - pad - 10), f.us, keys, kMText);
}
}  // namespace

}  // namespace (se cierra para definir InputMenu::draw y se vuelve a abrir despues)

// CONTROLLERS (9.13, con el diseno del menu F1): una lista con los ajustes del jugador y sus botones. Si no
// cabe, se desplaza con la fila elegida (triangulos junto al titulo).
void InputMenu::draw(u32* rgba, unsigned pitch, unsigned width, unsigned height,
                     const std::vector<std::string>& devices) const {
    if (!open_ || !rgba || width == 0 || height == 0)
        return;
    const MenuFrame f = begin_frame(rgba, pitch, width, height, "GAME PAUSED     F1: CLOSE");
    const int pad = MenuFrame::kPad, top = MenuFrame::kTop;
    const int lx = pad + 6, lw = f.units_w - 2 * pad - 6;

    const std::string device_name =
        device_ == 0 ? std::string("KEYBOARD")
                     : (player_ + 1 < devices.size() && !devices[player_ + 1].empty() ? devices[player_ + 1]
                                                                                       : std::string("NO GAMEPAD"));
    f.text(f.u(pad), f.u(top), 2 * f.us, "CONTROLS > CHANGE KEYS", kMTitle);

    // Las filas, con sus separaciones (-1). Cada fila: etiqueta, valor, si el valor cambia con izq./der.
    struct Item { int row; std::string label, value; bool has_value; };
    std::vector<Item> items;
    // 0.9.27: para quien y con que se eligen en CONTROLS (arriba a la derecha se ve cual es).
    int binding_row = kFirstBinding;
    for (const PadControl c : kMenuOrder) {
        if (!pad_control_menu_visible(c)) continue;
        const bool waiting = awaiting_ && binding_row == row_;
        items.push_back({binding_row, pad_control_label(c), waiting ? "PRESS ANY INPUT" : editing()[c].label(), false});
        ++binding_row;
        if (ends_group(c)) items.push_back({-1, "", "", false});
    }
    if (!items.empty() && items.back().row == -1) items.pop_back();
    items.push_back({-1, "", "", false});
    items.push_back({reset_row(), "RESET THIS DEVICE", "", false});
    items.push_back({close_row(), "BACK", "", false});

    const int n = static_cast<int>(items.size());
    int sel = 0;
    for (int i = 0; i < n; ++i)
        if (items[static_cast<std::size_t>(i)].row == row_) sel = i;
    auto item_h = [&](int i) { return items[static_cast<std::size_t>(i)].row == -1 ? MenuFrame::kGap : MenuFrame::kOptionH; };
    const int list_top = top + 22, list_h = MenuFrame::kBody - 22;
    auto fits = [&](int from, int to) {
        int sum = 0;
        for (int i = from; i <= to; ++i) sum += item_h(i);
        return sum <= list_h;
    };
    scroll_ = std::clamp(scroll_, 0, std::max(0, n - 1));
    if (sel < scroll_) scroll_ = sel;
    while (!fits(scroll_, sel)) ++scroll_;
    while (scroll_ > 0 && fits(scroll_ - 1, n - 1)) --scroll_;
    if (scroll_ > 0 && scroll_ < sel && items[static_cast<std::size_t>(scroll_)].row < 0) ++scroll_;

    const int value_end = lx + lw - 4;
    int y = list_top, last = scroll_ - 1;
    for (int i = scroll_; i < n; ++i) {
        if (y - list_top + item_h(i) > list_h) break;
        last = i;
        const Item& it = items[static_cast<std::size_t>(i)];
        if (it.row == -2) {  // 0.9.27: para quien es la lista (no se elige)
            f.text(f.u(lx), f.u(y + 3), f.us, MenuFrame::fit(it.label, 60), kMTitle);
            y += MenuFrame::kOptionH;
            continue;
        }
        if (it.row < 0) {
            f.rect(f.u(lx), f.u(y + MenuFrame::kGap / 2 - 1), f.u(lw), f.line, kMOff);
            y += MenuFrame::kGap;
            continue;
        }
        const bool lit = i == sel;
        const bool waiting = awaiting_ && lit;
        if (lit) {
            f.rect(f.u(lx - 4), f.u(y), f.u(lw + 4), f.u(MenuFrame::kOptionH - 2), kMSel);
            f.rect(f.u(lx - 4), f.u(y), f.u(1), f.u(MenuFrame::kOptionH - 2), kMBar);
        }
        f.text(f.u(lx), f.u(y + 3), f.us, MenuFrame::fit(it.label, 34), kMText);
        std::string v = MenuFrame::fit(it.value, 30);
        if (lit && it.has_value) v = "< " + v + " >";
        else if (lit && !waiting) v += v.empty() ? ">" : "  >";
        if (!v.empty())
            f.text(f.u(value_end - MenuFrame::chars(v) * 6), f.u(y + 3), f.us, v,
                   waiting || (lit && it.has_value) ? kMTitle : kMText);
        y += MenuFrame::kOptionH;
    }
    // Triangulos de scroll junto al titulo (como en el menu).
    auto tri = [&](int x, int ty, bool up) {
        for (int r = 0; r < 4; ++r) {
            const int half = up ? r : 3 - r;
            f.rect(f.u(x + 3 - half), f.u(ty + r), f.u(2 * half + 1), f.u(1), kMDim);
        }
    };
    const int ax = lx + lw - 7;
    if (scroll_ > 0) tri(ax, top + 3, true);
    if (last < n - 1) tri(ax, top + 10, false);
    // Jugador y dispositivo, a la izquierda de los triangulos.
    const std::string who = std::string("PLAYER ") + (player_ == 0 ? "1" : "2") + "  " + MenuFrame::fit(device_name, 24);
    f.text(f.u(ax - 6 - MenuFrame::chars(who) * 6), f.u(top + 4), f.us, who, kMDim);

    std::string help;
    const int r = row_;
    PadControl pc{};
    if (awaiting_) help = device_ == 0 ? "PRESS THE KEY FOR THIS BUTTON. DEL CLEARS IT, ESC CANCELS."
                                       : "PRESS THE GAMEPAD BUTTON FOR THIS ONE. DEL CLEARS IT, ESC CANCELS.";
    else if (r == kPlayerRow) help = "WHICH PLAYER THESE CONTROLS ARE FOR.";
    else if (r == kDeviceRow) help = "THE KEYBOARD OR THIS PLAYER'S GAMEPAD: EACH ONE KEEPS ITS OWN BUTTONS.";
    else if (r == kSwapRow) help = "SWAPS THE P1 AND P2 GAMEPADS. A GAMEPAD THAT RECONNECTS KEEPS ITS PLAYER.";
    else if (r == kDeadzoneRow) help = "HOW FAR THE STICK MOVES BEFORE IT COUNTS AS A DIRECTION.";
    else if (r == kRampRow) help = "ANALOG TRIGGERS PRESS THE BUTTON AT HALF WAY. OFF: ONLY WHEN FULLY PRESSED.";
    else if (r == kTestRow) help = "SEE EVERY BUTTON AS THE GAME GETS IT, FOR THIS PLAYER.";
    else if (r == kRemapRow) help = "PRESS THE BUTTONS A, B, C, D, E, START AND COIN ONE AFTER ANOTHER.";
    else if (r == reset_row()) help = "PUTS BACK THE FACTORY BUTTONS OF THIS DEVICE.";
    else if (r == close_row()) help = "BACK TO THE MENU.";
    else if (on_binding(r, pc)) help = std::string("ENTER, THEN PRESS THE KEY OR BUTTON FOR ") + pad_control_label(pc) + ". DEL CLEARS IT.";
    const std::string keys = awaiting_ ? "PRESS A KEY OR BUTTON   DEL CLEAR   ESC CANCEL"
                                       : "UP/DOWN CHOOSE   LEFT/RIGHT CHANGE   ENTER BIND   ESC BACK";
    end_frame(f, help, awaiting_ ? kMTitle : kMDim, keys);
}

namespace {
}  // namespace

std::string SystemMenu::current_label() const { return describe(current_row()).label; }

bool SystemMenu::select_label(const std::string& label) {
    const auto rows = visible_rows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (!is_gap(rows[i]) && describe(rows[i]).label == label) {
            row_ = static_cast<int>(i);
            armed_ = -1;
            return true;
        }
    return false;
}

bool SystemMenu::select_at(int x, int y) {
    if (!open_ || page_ == kPadTestPage || name_edit_ || ip_edit_) return false;
    for (const auto& h : hits_) {
        if (x < h[0] || x >= h[0] + h[2] || y < h[1] || y >= h[1] + h[3]) continue;
        const int code = h[4];
        if (code <= -1000) {  // una fila de la columna izquierda
            const int index = -1000 - code;
            for (int guard = 0; page_ != kHomePage && guard < 4; ++guard) back();  // 0.9.27: paginas de hasta 3 niveles
            if (index != row_) armed_ = -1;
            row_ = index;
        } else {
            if (code != row_) armed_ = -1;
            row_ = code;
        }
        return true;
    }
    return false;
}

void SystemMenu::draw(u32* rgba, unsigned pitch, unsigned width, unsigned height) const {
    hits_.clear();
    if (!open_ || !rgba || width == 0 || height == 0)
        return;
    if (page_ == kPadTestPage) {
        draw_pad_test(rgba, pitch, width, height);
        return;
    }
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    fill_rect(rgba, pitch, width, height, 0, 0, w, h, kUiShade);

    // La columna izquierda es siempre el inicio; la derecha, la pagina abierta (o, con el foco a la
    // izquierda, la categoria resaltada, en gris).
    SystemMenu home = *this;
    home.page_ = kHomePage;
    const auto left_rows = home.visible_rows();
    int left_sel = -1;
    if (page_ == kHomePage) {
        left_sel = row_;
    } else {
        const int parent = home_row_of(page_);
        for (std::size_t i = 0; i < left_rows.size(); ++i)
            if (left_rows[i] == parent) left_sel = static_cast<int>(i);
    }
    const bool focus_right = page_ != kHomePage;
    Page right_page = page_;
    if (!focus_right) {
        const int id = left_sel >= 0 && left_sel < static_cast<int>(left_rows.size()) ? left_rows[static_cast<std::size_t>(left_sel)] : -1;
        right_page = page_of_home_row(id);
    }
    SystemMenu right = *this;
    right.page_ = right_page;
    const auto right_rows = right_page == kHomePage ? std::vector<int>{} : right.visible_rows();
    const bool preview = !focus_right;  // las opciones solo se ven
    const int right_sel = focus_right ? row_ : -1;

    // Medidas en unidades (s x s pixeles): una letra mide 6 x 8. 9.13: las del menu de zn-fighters (el estandar de
    // los ports): panel de 62 x 31 lineas de 10, filas de 16, columna izquierda de 115. El panel mide siempre lo
    // mismo; si una pagina no cabe, la columna derecha se desplaza (scroll) con la fila elegida.
    constexpr int full_w = 620, ref_h = 310, pad = 9, col_w = 115, row_h = 16, gap_h = 8, top = 34, option_h = 16,
                  opt_gap = 8, desc_lines = 2;
    constexpr int fixed_body = ref_h - top - 2 - 5 - desc_lines * 10 - 4 - 10 - pad;  // 226
    int left_h = 0;
    for (int id : left_rows) left_h += is_gap(id) ? gap_h : row_h;
    const int body = std::max(fixed_body, left_h);  // la fila UPDATE GAME puede alargar la columna izquierda
    const int units_h = ref_h + (body - fixed_body);
    // Escala entera, como zn-fighters: la mayor con la que el panel cabe en el 88 % del alto y el 90 % del ancho.
    const int s = std::clamp(std::min({h * 88 / 100 / ref_h, w * 9 / 10 / 560, h / units_h}), 1, 6);
    const int units_w = std::min(full_w, w * 9 / 10 / s);  // en ventanas angostas el panel se estrecha hasta 560
    const unsigned us = static_cast<unsigned>(s);
    const int pw = units_w * s, ph = units_h * s;
    const int ox = std::max(0, (w - pw) / 2), oy = std::max(0, (h - ph) / 2);
    auto u = [s](int units) { return units * s; };
    auto rect = [&](int x, int y, int rw, int rh, u32 c) { fill_rect(rgba, pitch, width, height, ox + x, oy + y, rw, rh, c); };
    auto text = [&](int x, int y, unsigned scale, const std::string& str, u32 c) {
        draw_text(rgba, pitch, width, height, ox + x, oy + y, str, TextStyle{c, 0, scale});
    };
    auto chars = [](const std::string& str) { return static_cast<int>(str.size()); };
    auto fit = [](const std::string& str, std::size_t max) { return str.size() <= max ? str : str.substr(0, max - 3) + "..."; };
    const int line = std::max(1, s / 2);

    rect(0, 0, pw, ph, kMPanel);
    rect(0, ph - line, pw, line, kMFrame);
    rect(0, 0, line, ph, kMFrame);
    rect(pw - line, 0, line, ph, kMFrame);
    rect(0, 0, pw, u(1), kMBar);  // el acento de arriba

    // Titulo: KOF XI . MENU, y a la derecha la version y la tecla.
    text(u(pad), u(9), 2 * us, "KOF XI", kMTitle);
    rect(u(pad + 6 * 12 + 3), u(9 + 6), u(2), u(2), kMDim);
    text(u(pad + 6 * 12 + 10), u(9), 2 * us, "MENU", kMText);
    {
        std::string corner = net_.state == 2 ? "ONLINE     F1: CLOSE" : "GAME PAUSED     F1: CLOSE";
        if (!version_.empty()) corner = "V" + version_ + "     " + corner;
        text(u(units_w - pad - chars(corner) * 6 + 1), u(13), us, corner, kMDim);
    }
    rect(u(pad), u(top - 4), u(units_w - 2 * pad), line, kMFrame);

    // Columna izquierda: acciones y categorias.
    {
        int y = top;
        for (std::size_t i = 0; i < left_rows.size(); ++i) {
            const int id = left_rows[i];
            if (is_gap(id)) {
                rect(u(pad + 4), u(y + gap_h / 2 - 1), u(col_w - 8), line, kMOff);
                y += gap_h;
                continue;
            }
            const bool lit = static_cast<int>(i) == left_sel;
            if (lit) rect(u(pad), u(y), u(col_w), u(row_h - 2), focus_right ? kMBarDim : kMBar);  // filas de 16
            const u32 color = lit ? (focus_right ? kMText : kMBarText) : kMText;
            const Entry e = (page_ == kHomePage ? *this : home).describe(id);
            text(u(pad + 6), u(y + 4), us, fit(e.label, 17), color);
            const bool category = page_of_home_row(id) != kHomePage;
            if (!e.key.empty()) text(u(pad + col_w - 5 - chars(e.key) * 6), u(y + 4), us, e.key, lit ? color : kMDim);
            else if (lit && category) text(u(pad + col_w - 10), u(y + 4), us, ">", color);
            hits_.push_back({ox + u(pad), oy + u(y), u(col_w), u(row_h - 2), -1000 - static_cast<int>(i)});
            y += row_h;
        }
    }
    rect(u(pad + col_w + 6), u(top), line, u(body - 2), kMOff);

    // Columna derecha: las opciones de la categoria con sus valores.
    const int rx = pad + col_w + 14, rw = units_w - rx - pad;
    if (right_page != kHomePage) {
        const char* name = right_page == kVideoPage      ? "VIDEO"
                           : right_page == kOverlayPage  ? "ON-SCREEN INFO"
                           : right_page == kTrainingPage ? "TRAINING"
                           : right_page == kPracticePage ? "PRACTICE"
                           : right_page == kDummyPage    ? "PRACTICE > DUMMY"
                           : right_page == kRecordPage   ? "PRACTICE > RECORDING"
                           : right_page == kCheatsPage   ? "GAME"
                           : right_page == kControlsPage ? "CONTROLS"
                           : right_page == kSystemPage   ? "SYSTEM"
                           : right_page == kNetInfoPage  ? "NETPLAY > INFO"
                           : right_page == kPhrasesPage  ? "NETPLAY > QUICK CHAT"
                           : right_page == kNetHostPage  ? "CREATE MATCH"
                           : right_page == kNetJoinPage  ? "JOIN MATCH"
                           : right_page == kNetWatchPage ? "WATCH A MATCH"
                           : right_page == kNetAdvPage   ? "CREATE MATCH > ADVANCED"
                           : right_page == kNetChatPage  ? "NETPLAY > CHAT"
                           : right_page == kPhrasesPage  ? "NETPLAY > QUICK CHAT"
                           : right_page == kBoardPage    ? "GAME > ARCADE BOARD"
                           : right_page == kReportPage   ? "SYSTEM > REPORT A PROBLEM"
                           : right_page == kReplaysPage  ? "REPLAYS"
                                                         : "NETPLAY";
        text(u(rx), u(top), 2 * us, name, preview ? kMDim : kMTitle);
        if (right_page == kReplaysPage && replay_pages() > 1) {
            const std::string v = std::to_string(replay_page_ + 1) + " / " + std::to_string(replay_pages());
            text(u(rx + rw - chars(v) * 6), u(top + 4), us, v, kMDim);
        }
        const int value_end = rx + rw - 6 * 4;  // la tecla del programa (F11) va despues del valor
        const int list_top = top + 22, list_h = body - 22;
        if (right_rows.empty() || (right_page == kReplaysPage && replays_.empty())) {
            // REPLAYS sin peleas: un aviso bajo las dos filas.
            if (right_page == kReplaysPage) {
                const int ny = list_top + 2 * option_h + opt_gap + 2;
                text(u(rx), u(ny), us, "NO REPLAYS YET.", preview ? kMDim : kMText);
                text(u(rx), u(ny + 10), us, settings_.save_replays ? "EVERY FIGHT IS SAVED BY ITSELF." : "SAVE REPLAYS IS OFF.", kMDim);
            }
        }
        // Scroll: la primera fila visible sigue a la elegida (sin moverse mientras siga a la vista).
        auto row_height = [&](std::size_t i) { return is_gap(right_rows[i]) ? opt_gap : option_h; };
        const int n = static_cast<int>(right_rows.size());
        int total = 0;
        for (int i = 0; i < n; ++i) total += row_height(static_cast<std::size_t>(i));
        if (scroll_page_ != static_cast<int>(right_page)) { scroll_page_ = static_cast<int>(right_page); scroll_ = 0; }
        if (total <= list_h) scroll_ = 0;
        else {
            const int sel = std::clamp(right_sel, -1, n - 1);
            scroll_ = std::clamp(scroll_, 0, std::max(0, n - 1));
            if (sel >= 0 && sel < scroll_) scroll_ = sel;
            auto fits = [&](int from, int to) {  // filas from..to caben
                int hsum = 0;
                for (int i = from; i <= to; ++i) hsum += row_height(static_cast<std::size_t>(i));
                return hsum <= list_h;
            };
            while (sel >= 0 && !fits(scroll_, sel)) ++scroll_;
            while (scroll_ > 0 && fits(scroll_ - 1, n - 1)) --scroll_;  // sin hueco abajo
            if (scroll_ > 0 && is_gap(right_rows[static_cast<std::size_t>(scroll_)]) && (sel < 0 || sel > scroll_)) ++scroll_;
        }
        int y = list_top;
        int last_shown = scroll_ - 1;
        for (int ii = scroll_; ii < n; ++ii) {
            const std::size_t i = static_cast<std::size_t>(ii);
            if (y - list_top + row_height(i) > list_h) break;
            last_shown = ii;
            const int id = right_rows[i];
            if (is_gap(id)) {
                rect(u(rx), u(y + opt_gap / 2 - 1), u(rw), line, kMOff);
                y += opt_gap;
                continue;
            }
            const bool lit = ii == right_sel;
            if (lit) {
                rect(u(rx - 4), u(y), u(rw + 4), u(option_h - 2), kMSel);
                rect(u(rx - 4), u(y), u(1), u(option_h - 2), kMBar);
            }
            const int ty = y + 3;
            const Entry e = (focus_right ? *this : right).describe(id);
            const u32 color = preview ? kMDim : kMText;
            text(u(rx), u(ty), us, fit(e.label, 34), color);
            if (e.restart) text(u(rx + (std::min(chars(e.label), 34) + 2) * 6), u(ty), us, "RESTART", preview ? kMDim : kMTag);
            if (!e.value.empty()) {
                const std::string v = fit(e.value, 24);
                const std::string shown = lit && e.has_value ? "< " + v + " >" : v + "  ";
                text(u(value_end - chars(shown) * 6), u(ty), us, shown, lit ? kMTitle : color);
            } else if (lit) {
                text(u(value_end - 3 * 6), u(ty), us, ">", kMTitle);
            }
            if (!e.key.empty()) text(u(rx + rw - chars(e.key) * 6), u(ty), us, e.key, kMDim);
            hits_.push_back({ox + u(rx - 4), oy + u(y), u(rw + 4), u(option_h - 2), ii});
            y += option_h;
        }
        // 0.9.27: sala de espera del anfitrion: el codigo para compartir, grande, bajo las filas.
        if (right_page == kNetplayPage && net_.state == 1 && settings_.net_host && !net_.watching) {
            int py = y + 8;
            rect(u(rx), u(py), u(rw), line, kMOff);
            py += 6;
            text(u(rx), u(py), us, "MATCH CREATED - WAITING FOR PLAYER 2", kMTitle);
            py += 13;
            if (!net_.code.empty()) {
                text(u(rx), u(py + 4), us, "CODE", kMDim);
                text(u(rx + 6 * 6), u(py), 2 * us, net_.code, kMText);
                py += 20;
                text(u(rx), u(py), us,
                     net_.code_copied ? "COPIED: PASTE IT IN WHATSAPP OR DISCORD" : "SHARE IT WITH PLAYER 2", kMDim);
                py += 11;
            } else {
                text(u(rx), u(py), us, "GETTING A CODE FOR THE INTERNET...", kMDim);
                py += 11;
            }
            std::string info;
            if (!net_.lan.empty()) info += "ON YOUR NETWORK: " + net_.lan;
            if (!net_.set_text.empty()) info += (info.empty() ? "" : "    ") + std::string("SET: ") + net_.set_text;
            if (!info.empty()) text(u(rx), u(py), us, fit(info, 60), kMDim);
        }
        // 0.9.28: REPORT A PROBLEM: que paso con el reporte y los pasos para mandarlo, bajo las filas.
        if (right_page == kReportPage) {
            int py = y + 8;
            rect(u(rx), u(py), u(rw), line, kMOff);
            py += 6;
            const char* head = report_saved_ && report_copied_ ? "REPORT SAVED AND COPIED"
                               : report_saved_                 ? "REPORT SAVED (COULD NOT COPY IT)"
                               : report_copied_                ? "REPORT COPIED (COULD NOT SAVE IT)"
                                                               : "COULD NOT MAKE THE REPORT";
            text(u(rx), u(py), us, head, kMTitle);
            py += 13;
            const char* steps[] = {
                "1. OPEN ISSUE PAGE: A NEW ISSUE ON GITHUB.",
                report_copied_ ? "2. PASTE THE REPORT IN IT (CTRL+V) AND SAY WHAT HAPPENED."
                               : "2. SAY WHAT HAPPENED AND ATTACH REPORT.TXT.",
                "3. SLOW OR CRASHED? ALSO ATTACH THE TWO .LOG FILES",
                "   FROM OPEN LOGS FOLDER (STARTUP AND LAST SESSION).",
            };
            for (const char* st : steps) {
                text(u(rx), u(py), us, st, kMText);
                py += 11;
            }
            py += 3;
            text(u(rx), u(py), us, "NO PERSONAL DATA: YOUR USER NAME IS REMOVED.", kMDim);
            py += 11;
            text(u(rx), u(py), us, "NO BROWSER HERE? THE FILE IS LOGS/REPORT.TXT.", kMDim);
        }
        // Flechas de scroll junto al titulo de la pagina (triangulos): hay filas arriba / abajo.
        {
            const bool up = scroll_ > 0, down = last_shown < n - 1;
            const bool pager = right_page == kReplaysPage && replay_pages() > 1;
            const int ax = rx + rw - 7 - (pager ? 9 * 6 : 0);
            auto tri = [&](int x, int y, bool point_up) {
                for (int r = 0; r < 4; ++r) {
                    const int half = point_up ? r : 3 - r;
                    rect(u(x + 3 - half), u(y + r), u(2 * half + 1), u(1), kMDim);
                }
            };
            if (up) tri(ax, top + 3, true);
            if (down) tri(ax, top + 10, false);
        }
    }

    // Abajo: lo que hace la fila resaltada (o el estado de la red / la actualizacion) y las teclas.
    const int dy = top + body + 2;
    rect(u(pad), u(dy), u(units_w - 2 * pad), line, kMFrame);
    std::string help;
    u32 help_color = kMDim;
    const int sel_id = focus_right ? current_row()
                       : left_sel >= 0 && left_sel < static_cast<int>(left_rows.size()) ? left_rows[static_cast<std::size_t>(left_sel)] : -1;
    // 0.9.27: en NETPLAY el estado de la red va en la primera linea y la ayuda de la fila debajo (antes el estado la
    // tapaba).
    std::string status;
    if (is_net_page(page_) && page_ != kNetInfoPage && page_ != kPhrasesPage)
        for (const std::string* l : {&net_.line1, &net_.line2, &net_.line3})
            if (!l->empty()) status += (status.empty() ? "" : "  ") + *l;
    if (false) {
    } else if (!focus_right && sel_id == kUpdateRow && !update_line_.empty()) {
        help = update_line_;
        help_color = kMTitle;
    } else {
        help = help_of(sel_id);
        const Entry e = describe(sel_id);
        if (focus_right && e.restart && help.find("NEXT TIME") == std::string::npos)
            help += " USED THE NEXT TIME THE GAME STARTS (RESTART GAME).";
        if (!focus_right && sel_id == kResumeRow && (!newer_.empty() || !update_line_.empty())) {
            help = !update_line_.empty() ? update_line_ : "NEW VERSION V" + newer_ + " ON GITHUB: UPDATE GAME, BELOW.";
            help_color = kMTitle;
        }
    }
    const std::size_t wrap_at = static_cast<std::size_t>((units_w - 2 * pad) / 6);
    int first_help = 0;
    if (!status.empty()) {
        text(u(pad), u(dy + 5), us, fit(status, static_cast<int>(wrap_at)), kMText);
        first_help = 1;
    }
    const auto lines = wrap_text(help, wrap_at);
    for (int i = 0; i + first_help < desc_lines && i < static_cast<int>(lines.size()); ++i)
        text(u(pad), u(dy + 5 + (i + first_help) * 10), us, lines[static_cast<std::size_t>(i)], help_color);
    const Entry cur = describe(sel_id);
    const std::string keys = name_edit_ || ip_edit_ ? "UP/DOWN CHANGE   LEFT/RIGHT MOVE   ENTER DONE   ESC DONE"
                             : !focus_right ? (page_of_home_row(sel_id) != kHomePage
                                                   ? "UP/DOWN CHOOSE   RIGHT / ENTER OPEN   ESC / B CLOSE"
                                                   : "UP/DOWN CHOOSE   ENTER SELECT   ESC / B CLOSE")
                             : cur.has_value ? "UP/DOWN CHOOSE   LEFT/RIGHT CHANGE   ENTER CHANGE   ESC / B BACK"
                                             : "UP/DOWN CHOOSE   ENTER SELECT   LEFT / ESC / B BACK";
    text(u(pad), u(units_h - pad - 10), us, keys, kMText);
}

}  // namespace dream::render

namespace dream::render {

// CONTROLLER TEST: palanca en una cuadricula de 3x3 y los botones de la placa. Se enciende lo que
// llega a la placa del jugador 1 con los controles configurados en CONTROLLERS (teclado o mando),
// que es lo que se envia en red.
void SystemMenu::draw_pad_test(u32* rgba, unsigned pitch, unsigned width, unsigned height) const {
    // Bits de la placa (Maple, activos en bajo).
    constexpr std::uint16_t kBtnC = 1u << 0, kBtnB = 1u << 1, kBtnA = 1u << 2, kBtnStart = 1u << 3,
                            kBtnUp = 1u << 4, kBtnDown = 1u << 5, kBtnLeft = 1u << 6, kBtnRight = 1u << 7,
                            kBtnY = 1u << 9, kBtnX = 1u << 10, kBtnCoin = 1u << 11;
    const std::uint16_t held = static_cast<std::uint16_t>(~pad_test_);
    const auto on = [&](std::uint16_t bit) { return (held & bit) != 0; };

    // 9.13: el mismo marco del menu F1.
    const MenuFrame f = begin_frame(rgba, pitch, width, height,
                                    net_.state == 2 ? "ONLINE     F1: CLOSE" : "GAME PAUSED     F1: CLOSE");
    const int pad = MenuFrame::kPad, top = MenuFrame::kTop;
    const int lx = pad + 6, right = f.units_w - pad - 6;
    f.text(f.u(pad), f.u(top), 2 * f.us,
           pad_test_from_controllers_ || pad_test_from_controls_ ? "CONTROLS > TEST CONTROLLER" : "NETPLAY > TEST CONTROLLER", kMTitle);

    static const char* const kRemapLabels[7] = {"A LP", "B LK", "C HP", "D HK", "E", "START", "COIN"};
    const bool remapping = remap_step_ >= 0 && remap_step_ < 7;
    int y = top + 24;
    if (remapping) {
        f.text(f.u(lx), f.u(y), f.us,
               std::string("PRESS THE BUTTON FOR ") + kRemapLabels[remap_step_] + "  (" +
                   std::to_string(remap_step_ + 1) + "/7)",
               kMTitle);
    } else {
        f.text(f.u(lx), f.u(y), f.us,
               pad_test_from_controllers_ ? (pad_test_player_ == 1 ? "PLAYER 2" : "PLAYER 1")
               : pad_test_from_controls_  ? "PLAYER 1"
                                          : "PLAYER 1, AS NETPLAY SENDS IT",
               kMText);
    }
    if (!remap_last_.empty()) f.text(f.u(lx), f.u(y + 11), f.us, remap_last_, kMDim);
    y += 28;

    // Caja con texto centrado; encendida en naranja.
    auto box = [&](int x, int by, int bw, int bh, const char* label, bool lit) {
        if (lit) {
            f.rect(f.u(x), f.u(by), f.u(bw), f.u(bh), kMBar);
        } else {
            f.rect(f.u(x), f.u(by), f.u(bw), f.u(bh), kMOff);
            f.rect(f.u(x) + f.line, f.u(by) + f.line, f.u(bw) - 2 * f.line, f.u(bh) - 2 * f.line, kMSel);
        }
        if (label && *label) {
            const int tw = MenuFrame::chars(label) * 6 - 1;
            f.text(f.u(x + (bw - tw) / 2), f.u(by + (bh - 7) / 2), f.us, label, lit ? kMBarText : kMText);
        }
    };

    // Palanca: 3x3, la celda de la direccion se enciende (el centro, en reposo).
    constexpr int cell = 30, gapc = 2;
    const int ux = on(kBtnLeft) && !on(kBtnRight) ? 0 : on(kBtnRight) && !on(kBtnLeft) ? 2 : 1;
    const int uy = on(kBtnUp) && !on(kBtnDown) ? 0 : on(kBtnDown) && !on(kBtnUp) ? 2 : 1;
    static const char* const kArrows[3][3] = {{"UL", "U", "UR"}, {"L", "", "R"}, {"DL", "D", "DR"}};
    for (int gy = 0; gy < 3; ++gy)
        for (int gx = 0; gx < 3; ++gx)
            box(lx + gx * (cell + gapc), y + gy * (cell + gapc), cell, cell, kArrows[gy][gx], gx == ux && gy == uy);

    // Botones: A B C D E arriba, START y COIN abajo.
    const int bx0 = lx + 3 * (cell + gapc) + 18;
    const int bw = std::max(cell, (right - bx0 - 4 * 4) / 5);
    struct B { const char* label; std::uint16_t bit; };
    const B topb[] = {{"A LP", kBtnA}, {"B LK", kBtnX}, {"C HP", kBtnB}, {"D HK", kBtnY}, {"E", kBtnC}};
    // Durante el remapeo se enciende el boton que se esta pidiendo.
    for (int i = 0; i < 5; ++i) box(bx0 + i * (bw + 4), y, bw, cell, topb[i].label, on(topb[i].bit) || remap_step_ == i);
    const int wide = bw * 2 + 4;
    box(bx0, y + 2 * (cell + gapc), wide, cell, "START", on(kBtnStart) || remap_step_ == 5);
    box(bx0 + (bw + 4) * 2, y + 2 * (cell + gapc), wide, cell, "COIN", on(kBtnCoin) || remap_step_ == 6);
    // Barra mientras se mantiene START para empezar el remapeo.
    if (remap_step_ < 0 && remap_hold_ > 0)
        f.rect(f.u(bx0), f.u(y + 3 * (cell + gapc)), static_cast<int>(static_cast<float>(f.u(wide)) * std::min(1.0f, remap_hold_)),
               f.u(2), kMBar);
    y += 3 * (cell + gapc) + 8;

    // Avisos utiles antes de conectar.
    if (on(kBtnLeft) && on(kBtnRight)) {
        f.text(f.u(lx), f.u(y), f.us, "LEFT AND RIGHT AT ONCE: THE GAME SEES NEUTRAL", kMTitle);
        y += 11;
    }
    if (on(kBtnUp) && on(kBtnDown)) f.text(f.u(lx), f.u(y), f.us, "UP AND DOWN AT ONCE: THE GAME SEES NEUTRAL", kMTitle);

    end_frame(f,
              remapping ? "A KEY OR A GAMEPAD BUTTON. DEL CLEARS THIS ONE, ESC SKIPS IT."
                        : "EVERY BUTTON LIGHTS UP AS THE GAME GETS IT. HOLD START 2 S FOR A QUICK REMAP.",
              remapping ? kMTitle : kMDim,
              remapping ? "PRESS A KEY OR BUTTON   DEL CLEAR   ESC SKIP" : "HOLD ESC: BACK   F1: CLOSE");
}

}  // namespace dream::render
