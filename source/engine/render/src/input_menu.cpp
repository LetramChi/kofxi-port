#include "dream/render/input_menu.h"

#include <algorithm>
#include <cstdio>

#include "dream/render/overlay.h"

namespace dream::render {
namespace {
using u32 = std::uint32_t;
}

void InputMenu::open(const Bindings& b, const std::vector<std::string>& devices) {
    bindings_ = b;
    player_ = 0;
    // devices[0] es el teclado; devices[1] y [2], los mandos de P1 y P2 si estan conectados.
    pad_connected_[0] = devices.size() > 1;
    pad_connected_[1] = devices.size() > 2;
    device_ = pad_connected_[0] ? 1 : 0;
    open_ = true;
    awaiting_ = false;
    dirty_ = false;
    row_ = kRemapRow;  // fase 10.5: abrir y Enter configura el mando de una vez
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
    const int n = row_count();
    row_ = (row_ + delta % n + n) % n;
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

void InputMenu::draw(u32* rgba, unsigned pitch, unsigned width, unsigned height,
                     const std::vector<std::string>& devices) const {
    if (!open_ || !rgba || width == 0 || height == 0)
        return;
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    // Everything is proportional to the frame, so the screen looks the same at --scale 1 and 4.
    const unsigned s = std::max(1u, width / 320u);
    const int pad = static_cast<int>(s) * 6;
    const int rows = row_count();
    // Despues de la 9.11 (filas de TRAINING): si no caben, las filas van sin el espacio extra entre ellas.
    const int roomy = static_cast<int>(text_height(s)) + static_cast<int>(s);
    const bool fits = roomy * (rows + 5) + pad * 4 + static_cast<int>(s) * 6 <= h;
    const int line = fits ? roomy : static_cast<int>(text_height(s));

    fill_rect(rgba, pitch, width, height, 0, 0, w, h, kUiShade);

    const int card_w = std::min(w - pad * 2, static_cast<int>(s) * 250);
    const int card_h = std::min(h - pad * 2, line * (rows + 5) + pad * 2 + static_cast<int>(s) * 6);
    const int cx = (w - card_w) / 2, cy = (h - card_h) / 2;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, card_h, kUiCard);

    // The banner. A plain white block marks it and nothing more: an orange band with white type is
    // a palette, which nobody owns, while the console's spiral is a registered trademark and
    // reproducing it in this tool's own UI would be a bad idea however it was drawn.
    const int banner_h = line + pad;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, banner_h, kUiOrange);
    const int mark = banner_h / 3;
    fill_rect(rgba, pitch, width, height, cx + pad, cy + (banner_h - mark) / 2, mark, mark,
              kUiWhite);
    TextStyle banner{kUiWhite, 0, s};
    draw_text(rgba, pitch, width, height, cx + pad + mark + pad, cy + pad / 2, "CONTROLLERS",
              banner);

    const int left = cx + pad;
    const int right = cx + card_w - pad;
    int y = cy + banner_h + pad;

    // One row. The selected row is a full-width orange bar with white type, which is the only
    // strong colour on the card and so reads as the cursor at a glance.
    auto row = [&](int index, const std::string& name, const std::string& value) {
        const bool sel = index == row_;
        if (sel)
            fill_rect(rgba, pitch, width, height, left - static_cast<int>(s) * 2,
                      y - static_cast<int>(s), right - left + static_cast<int>(s) * 4, line,
                      kUiOrange);
        const TextStyle t{sel ? kUiWhite : kUiInk, 0, s};
        draw_text(rgba, pitch, width, height, left, y, name, t);
        if (!value.empty()) {
            const int vx = right - static_cast<int>(text_width(value, s));
            draw_text(rgba, pitch, width, height, vx, y, value, t);
        }
        y += line;
    };

    const std::string device_name =
        device_ == 0 ? std::string("KEYBOARD")
                     : (player_ + 1 < devices.size()
                            ? devices[player_ + 1]
                            : std::string("GAMEPAD ") + (player_ == 0 ? "1" : "2"));
    row(kPlayerRow, "PLAYER", player_ == 0 ? "< 1 >" : "< 2 >");
    row(kDeviceRow, "DEVICE", "< " + device_name + " >");
    row(kDeadzoneRow, "DEAD ZONE", "< " + std::to_string(bindings_.deadzone_percent) + "% >");
    row(kRampRow, "TRIGGER RAMP", bindings_.trigger_ramp ? "< ON >" : "< OFF >");
    // Fase 10.4/10.5: la misma pantalla de NETPLAY > TEST CONTROLLER, para el jugador elegido arriba.
    row(kTestRow, "TEST CONTROLLER", ">");
    row(kRemapRow, "QUICK REMAP", "A-E, START, COIN >");

    y += static_cast<int>(s);
    fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
    y += static_cast<int>(s) * 2;

    int binding_row = kFirstBinding;
    for (const PadControl c : kMenuOrder) {
        if (!pad_control_menu_visible(c)) continue;
        const bool waiting = awaiting_ && binding_row == row_;
        row(binding_row, pad_control_label(c), waiting ? "PRESS ANY INPUT" : editing()[c].label());
        ++binding_row;
        if (ends_group(c)) {
            fill_rect(rgba, pitch, width, height, left, y, right - left, 1, kUiGrey);
            y += static_cast<int>(s);  // fase 10.4: separaciones mas justas para las filas nuevas
        }
    }

    fill_rect(rgba, pitch, width, height, left, y, right - left, 1, kUiGrey);
    y += static_cast<int>(s);
    row(reset_row(), "RESET THIS DEVICE", "");
    row(close_row(), "BACK", "");

    // The footer says how to work the screen, because the screen is the only place that says it.
    const TextStyle hint{kUiGrey, 0, s};
    const char* help = awaiting_ ? (device_ == 0 ? "PRESS A KEY, DEL CLEARS, ESC CANCELS"
                                                 : "PRESS A BUTTON, DEL CLEARS, ESC CANCELS")
                                 : "ARROWS MOVE, ENTER BINDS, ESC BACK";
    draw_text(rgba, pitch, width, height, left, cy + card_h - line, help, hint);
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

std::vector<int> SystemMenu::visible_rows() const {
    // Menu principal: RESUME (cursor inicial: Enter vuelve al juego), las tres secciones y,
    // bajo una linea, RESET y EXIT.
    if (page_ == kHomePage) {
        // En una partida en red: sin trucos ni reinicio (desincronizarian al otro lado).
        // Despues de la 9.11: ON-SCREEN INFO y TRAINING en el inicio. En red no hay entrenamiento ni trucos.
        if (net_.state == 2) return {kResumeRow, kNetplayRow, kSystemRow, kControllersRow, kInfoRow, kExitRow};
        if (net_.state != 0)
            return {kResumeRow, kSystemRow, kControllersRow, kInfoRow, kTrainingRow, kCheatsRow, kNetplayRow, kResetRow, kExitRow};
        std::vector<int> rows{kResumeRow, kSystemRow, kControllersRow, kInfoRow, kTrainingRow, kCheatsRow, kNetplayRow, kReplaysRow};
        if (update_row_visible()) rows.push_back(kUpdateRow);  // 9.9.1: actualizar desde GitHub
        rows.push_back(kResetRow);
        rows.push_back(kExitRow);
        return rows;
    }
    if (page_ == kReplaysPage) {
        std::vector<int> rows{kReplaySaveRow};
        const int first = replay_page_ * kReplaysPerPage;
        for (int i = 0; i < kReplaysPerPage && first + i < static_cast<int>(replays_.size()); ++i)
            rows.push_back(kReplay0 + i);
        rows.push_back(kOvlReplayInfoRow);  // REPLAY INFO: fila directa (el mismo ajuste que LIVE INFO en red)
        rows.push_back(kCloseRow);
        return rows;
    }
    if (page_ == kPadTestPage) return {};
    if (page_ == kOverlayPage)
        return {
#ifdef KOFXI_WINDOWS_UI
            kOverlayRow,  // FRAME ART
#endif
            kOvlPlayersRow, kOvlP2NameRow, kOvlTeamsRow, kOvlInputsRow, kOvlStatsRow, kCloseRow};
    if (page_ == kNetInfoPage)
        // Solo de la partida en red: detalle de la linea de red, espectadores y el cartel al mirar en vivo.
        return {kOvlFullRow, kOvlWatchersRow, kOvlReplayInfoRow, kCloseRow};
    if (page_ == kTrainingPage)
        // Herramientas de practica (sin red; el medidor tambien al ver una repeticion). Bajo una linea, las
        // ayudas de pelea que antes estaban en CHEATS.
        {
            std::vector<int> rows;
            if (replay_state_ == 1) rows = {kTakeSideRow, kTakeOtherRow};
            else if (replay_state_ == 2) rows = {kTakeRetryRow, kTakeResumeRow, kTakeStopRow};
            const std::vector<int> base = {kOvlMeterRow, kTrainHitboxRow, kTrainJoinRow, kTrainSwapRow, kTrainDummyPageRow, kTrainRecPageRow,
                kCheatCpuStop, kCheatP1Life, kCheatP2Life, kCheatP1Super, kCheatP2Super,
                kCheatP1Tag, kCheatP2Tag, kCheatTimeStop, kCloseRow};
            rows.insert(rows.end(), base.begin(), base.end());
            return rows;
        }
    if (page_ == kDummyPage)
        return {kTrainDummyRow, kTrainGuardRow, kTrainGuardTypeRow, kTrainStanceRow, kTrainReversalRow,
                kTrainRevTimingRow, kCloseRow};
    if (page_ == kRecordPage)
        return {kRecSlotRow, kRecTypeRow, kRecCountdownRow, kRecAlignRow, kRecPlaybackRow, kRecRecordRow, kRecPlayRow,
                kRecClearRow, kCloseRow};
    if (page_ == kNetplayPage) {
        // TEST CONTROLLER tambien mientras se espera al rival y durante la partida (fase 9.4). OVERLAY
        // en todo momento (fase 9.4b).
        if (net_.state == 1) return {kNetOverlayRow, kNetPadTestRow, kNetStartRow, kCloseRow};
        if (net_.state == 2) return {kNetDelayRow, kNetOverlayRow, kNetPadTestRow, kNetLeaveRow, kCloseRow};
        std::vector<int> rows{kNetNameRow, kNetModeRow};
        if (settings_.net_host) {
            rows.push_back(kNetDelayRow);
            rows.push_back(kNetWindowRow);
        } else {
            // Unirse: las partidas que esperan en la red local, la IP a mano y las recientes. El
            // retraso lo elige el anfitrion.
            if (!settings_.net_watch)
                for (std::size_t i = 0; i < net_.found.size() && i < 4; ++i) rows.push_back(kNetFound0 + static_cast<int>(i));
            rows.push_back(kNetAddressRow);
            if (!settings_.net_recent.empty()) rows.push_back(kNetRecentRow);
        }
        rows.push_back(kNetOverlayRow);
        rows.push_back(kNetPadTestRow);
        rows.push_back(kNetStartRow);
        rows.push_back(kCloseRow);
        return rows;
    }
    if (page_ == kCheatsPage)
        // Arriba las reglas del juego; bajo una linea, los trucos de pelea.
        // Reglas de la partida (las ayudas de pelea pasaron a TRAINING).
        return {kUnlockBossesRow, kSameCharsRow, kCheatLdmAny, kStageRow, kVsLimitRow, kCheatRoundTime,
                kCheatSelectTime, kCheatJudge, kCloseRow};
    std::vector<int> rows{
#ifdef KOFXI_WINDOWS_UI
                          kDisplayModeRow, kWindowShapeRow,
#endif
                          kScaleRow,
                          kFilterRow, kTspFilterRow, kPresentRow, kLatencyRow, kRunAheadRow, kGpuRow,
                          kVolumeRow, kCloseRow};
    // 9.9.1: el menu TEST de la placa sin tecla asignada (TEST ya no tiene tecla de fabrica). Sin red.
    if (net_.state == 0 && !launcher_) rows.insert(rows.end() - 1, kBoardTestRow);
    if (launcher_) rows.insert(rows.begin(), kStartRow);
    return rows;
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

bool SystemMenu::on_text_row() const {
    if (open_ && page_ == kOverlayPage) return current_row() == kOvlP2NameRow;
    if (!open_ || page_ != kNetplayPage || net_.state != 0) return false;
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
    row_ = (row_ + delta % n + n) % n;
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
    if (page_ == kReplaysPage) {  // fase 11: izquierda/derecha cambian de pagina
        const int next = std::clamp(replay_page_ + (delta > 0 ? 1 : -1), 0, replay_pages() - 1);
        if (next != replay_page_) {
            replay_page_ = next;
            row_ = 1;  // primera repeticion de la pagina (la fila 0 es SAVE REPLAYS)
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
    const int step = delta > 0 ? 1 : -1;
    auto cycle = [step](unsigned value, unsigned count) {
        return static_cast<unsigned>((static_cast<int>(value) + step + static_cast<int>(count)) %
                                     static_cast<int>(count));
    };
    switch (id) {
        case kOvlPlayersRow:
            settings_.set_players_state(cycle(settings_.players_state(), 3));
            dirty_ = true;
            return Action::Changed;
        case kOvlStatsRow: settings_.show_fps = !settings_.show_fps; dirty_ = true; return Action::Changed;
        case kOvlFullRow: settings_.net_full_stats = !settings_.net_full_stats; dirty_ = true; return Action::Changed;
        case kOvlComboRow: settings_.combo_damage = !settings_.combo_damage; dirty_ = true; return Action::Changed;
        case kOvlWatchersRow: settings_.show_watchers = !settings_.show_watchers; dirty_ = true; return Action::Changed;
        case kOvlReplayInfoRow: settings_.replay_info = !settings_.replay_info; dirty_ = true; return Action::Changed;
        case kOvlInputsRow: settings_.input_history = !settings_.input_history; dirty_ = true; return Action::Changed;
        case kOvlMeterRow: settings_.frame_meter = !settings_.frame_meter; dirty_ = true; return Action::Changed;
        case kTrainHitboxRow: settings_.hitboxes = !settings_.hitboxes; dirty_ = true; return Action::Changed;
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
            // AUTO, 0, 1, ... 6
            const int idx = settings_.net_delay == kNetDelayAuto ? 0 : static_cast<int>(settings_.net_delay) + 1;
            const int next = std::clamp(idx + step, 0, 7);
            settings_.net_delay = next == 0 ? kNetDelayAuto : static_cast<unsigned>(next - 1);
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
        case kDisplayModeRow: return Action::ToggleFullscreen;
        case kWindowShapeRow:
            settings_.window_wide = !settings_.window_wide;
            break;
        case kScaleRow:
            settings_.scale = static_cast<unsigned>(
                std::clamp(static_cast<int>(settings_.scale) + step, 1, 3));
            break;
        case kFilterRow: {
            // SHARP -> SHARP+ -> SMOOTH (fase 10.3); hacia la izquierda, al reves.
            int f = settings_.sharp_plus ? 1 : settings_.smooth ? 2 : 0;
            f = (f + (step < 0 ? 2 : 1)) % 3;
            settings_.sharp_plus = f == 1;
            settings_.smooth = f == 2;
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
            settings_.run_ahead = settings_.run_ahead ? 0u : 1u;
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
    if (id == kStartRow && launcher_)
        return Action::Launch;
    if (id == kCloseRow)
        return back();
    if (id == kResumeRow)
        return Action::Close;
    if (id == kDisplayModeRow) return Action::ToggleFullscreen;
    if (id == kWindowShapeRow) return adjust(1);
    if (id == kControllersRow)
        return Action::Controllers;
    if (id == kReplaysRow) {
        page_ = kReplaysPage;
        replay_page_ = 0;
        replay_note_.clear();
        row_ = replays_.empty() ? 0 : 1;
        return Action::None;
    }
    if (id == kReplaySaveRow) return adjust(1);
    if (id >= kReplay0 && id <= kReplay9) {
        replay_pick_ = replay_page_ * kReplaysPerPage + (id - kReplay0);
        return Action::ReplayPlay;
    }
    if (id == kSystemRow || id == kCheatsRow || id == kNetplayRow || id == kTrainingRow) {
        page_ = id == kSystemRow ? kSystemPage : id == kCheatsRow ? kCheatsPage
              : id == kTrainingRow ? kTrainingPage : kNetplayPage;
        row_ = 0;
        return Action::None;
    }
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
        id == kOvlWatchersRow || id == kOvlReplayInfoRow || id == kOvlInputsRow || id == kOvlTeamsRow ||
        id == kOvlMeterRow || id == kTrainHitboxRow || id == kTrainDummyRow || id == kTrainGuardRow ||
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
    if (page_ == kPadTestPage && pad_test_from_controllers_) {
        // Abierta desde CONTROLLERS (fase 10.4): se vuelve alli.
        pad_test_from_controllers_ = false;
        pad_test_player_ = 0;
        page_ = kHomePage;
        row_ = 0;
        return Action::BackToControllers;
    }
    if (page_ == kOverlayPage && overlay_from_home_) {
        overlay_from_home_ = false;
        page_ = kHomePage;
        const auto rows = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i] == kInfoRow) row_ = static_cast<int>(i);
        armed_ = -1;
        return Action::None;
    }
    if (page_ == kOverlayPage && overlay_from_replays_) {
        overlay_from_replays_ = false;
        page_ = kReplaysPage;
        const auto rows = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i] == kReplayOverlayRow) row_ = static_cast<int>(i);
        return Action::None;
    }
    if (page_ == kPadTestPage || page_ == kOverlayPage || page_ == kNetInfoPage) {
        const int from = page_ == kPadTestPage ? kNetPadTestRow : kNetOverlayRow;
        page_ = kNetplayPage;
        const auto rows = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i] == from) row_ = static_cast<int>(i);
        return Action::None;
    }
    if (page_ == kDummyPage || page_ == kRecordPage) {  // vuelve a TRAINING, a la fila de la que salio
        const int from = page_ == kDummyPage ? kTrainDummyPageRow : kTrainRecPageRow;
        page_ = kTrainingPage;
        const auto rows = visible_rows();
        row_ = 0;
        for (std::size_t i = 0; i < rows.size(); ++i)
            if (rows[i] == from) row_ = static_cast<int>(i);
        armed_ = -1;
        return Action::None;
    }
    // Vuelve a la fila de la seccion de la que salio.
    const int from = page_ == kSystemPage   ? kSystemRow
                     : page_ == kCheatsPage  ? kCheatsRow
                     : page_ == kTrainingPage ? kTrainingRow
                     : page_ == kReplaysPage ? kReplaysRow
                                             : kNetplayRow;
    page_ = kHomePage;
    const auto rows = visible_rows();
    row_ = 0;
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i] == from) row_ = static_cast<int>(i);
    armed_ = -1;
    return Action::None;
}

void SystemMenu::type_text(const std::string& text) {
    if (!open_ || text.empty()) return;
    const bool p2_row = page_ == kOverlayPage && current_row() == kOvlP2NameRow;
    if (!p2_row && (page_ != kNetplayPage || net_.state != 0)) return;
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

void SystemMenu::draw(u32* rgba, unsigned pitch, unsigned width, unsigned height) const {
    if (!open_ || !rgba || width == 0 || height == 0)
        return;
    if (page_ == kPadTestPage) {
        draw_pad_test(rgba, pitch, width, height);
        return;
    }
    const auto rows = visible_rows();
    const int row_count = static_cast<int>(rows.size());
    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const unsigned s = std::max(1u, width / 320u);
    const int line = static_cast<int>(text_height(s)) + static_cast<int>(s);
    const int pad = static_cast<int>(s) * 6;

    fill_rect(rgba, pitch, width, height, 0, 0, w, h, kUiShade);

    const int card_w = std::min(w - pad * 2, static_cast<int>(s) * 250);
    const int extra = page_ == kNetplayPage ? 6 : page_ == kReplaysPage ? 4 : 0;  // red: estado; replays: equipos y la linea bajo SAVE REPLAYS
    const int card_h = std::min(h - pad * 2, line * (row_count + 6 + extra) + pad * 2);
    const int cx = (w - card_w) / 2, cy = (h - card_h) / 2;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, card_h, kUiCard);

    const int banner_h = line + pad;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, banner_h, kUiOrange);
    const int mark = banner_h / 3;
    fill_rect(rgba, pitch, width, height, cx + pad, cy + (banner_h - mark) / 2, mark, mark,
              kUiWhite);
    TextStyle banner{kUiWhite, 0, s};
    const char* title = page_ == kHomePage     ? "KOF XI"
                        : page_ == kSystemPage ? "SYSTEM"
                        : page_ == kCheatsPage ? "CHEATS"
                        : page_ == kOverlayPage ? "ON-SCREEN INFO"
                        : page_ == kTrainingPage ? "TRAINING"
                        : page_ == kDummyPage ? "TRAINING > DUMMY"
                        : page_ == kRecordPage ? "TRAINING > RECORDING"
                        : page_ == kNetInfoPage ? "NETPLAY INFO"
                        : page_ == kReplaysPage ? "REPLAYS"
                                               : "NETPLAY";
    draw_text(rgba, pitch, width, height, cx + pad + mark + pad, cy + pad / 2, title, banner);
    if (page_ == kReplaysPage && replay_pages() > 1) {
        const std::string v = std::to_string(replay_page_ + 1) + "/" + std::to_string(replay_pages());
        draw_text(rgba, pitch, width, height, cx + card_w - pad - static_cast<int>(text_width(v, s)), cy + pad / 2,
                  v, banner);
    }
    if (page_ == kHomePage && !version_.empty()) {
        const std::string v = "V" + version_;
        draw_text(rgba, pitch, width, height, cx + card_w - pad - static_cast<int>(text_width(v, s)), cy + pad / 2,
                  v, banner);
    }

    const int left = cx + pad;
    const int right = cx + card_w - pad;
    int y = cy + banner_h + pad;

    const int selected = row_ >= 0 && row_ < row_count ? rows[static_cast<std::size_t>(row_)] : -1;
    auto row = [&](int index, const std::string& name, const std::string& value) {
        const bool sel = index == selected;
        if (sel)
            fill_rect(rgba, pitch, width, height, left - static_cast<int>(s) * 2,
                      y - static_cast<int>(s), right - left + static_cast<int>(s) * 4, line,
                      kUiOrange);
        const TextStyle t{sel ? kUiWhite : kUiInk, 0, s};
        draw_text(rgba, pitch, width, height, left, y, name, t);
        if (!value.empty()) {
            const int vx = right - static_cast<int>(text_width(value, s));
            draw_text(rgba, pitch, width, height, vx, y, value, t);
        }
        y += line;
    };

    static const char* const kPresent[] = {"VSYNC", "IMMEDIATE", "MAILBOX"};
    const unsigned present = std::min(settings_.present, 2u);

    if (page_ == kHomePage) {
        row(kResumeRow, "RESUME GAME", "");
        if (net_.state == 2) row(kNetplayRow, "NETPLAY", "ONLINE >");
        row(kSystemRow, "SYSTEM", ">");
        row(kControllersRow, "CONTROLLERS", ">");
        row(kInfoRow, "ON-SCREEN INFO", ">");
        if (net_.state != 2) {
            row(kTrainingRow, "TRAINING", ">");
            row(kCheatsRow, "CHEATS", ">");
            row(kNetplayRow, "NETPLAY", net_.state == 1 ? "CONNECTING >" : ">");
            if (net_.state == 0) row(kReplaysRow, "REPLAYS", ">");
        }
        if (update_row_visible()) {
            // Etiqueta corta y version a la derecha: una version larga (p. ej. 9.9.2-TEST) no debe pisar el texto.
            std::string ver = "V" + newer_;
            if (ver.size() > 16) ver = ver.substr(0, 16);
            const bool page = update_failed_ || !update_can_;
            row(kUpdateRow, page ? "DOWNLOAD PAGE" : "UPDATE GAME",
                page                   ? ver
                : armed_ == kUpdateRow ? "PRESS AGAIN TO CONFIRM"
                                       : "TO " + ver);
        }

        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;

        if (net_.state != 2)
            row(kResetRow, "RESET GAME", armed_ == kResetRow ? "PRESS AGAIN TO CONFIRM" : "RESTARTS THE ROM");
        row(kExitRow, "EXIT GAME", armed_ == kExitRow ? "PRESS AGAIN TO CONFIRM" : "CLOSES THE GAME");
    } else if (page_ == kNetplayPage) {
        if (net_.state == 0) {
            {
                std::string shown;
                if (name_edit_) {
                    const auto& n = settings_.net_name;
                    for (std::size_t i = 0; i < n.size(); ++i) {
                        const char c = n[i] == ' ' ? '_' : n[i];
                        shown += i == name_cursor_ ? std::string("(") + c + ")" : std::string(1, c);
                    }
                } else {
                    shown = settings_.net_name.empty() ? "TYPE YOUR NAME" : settings_.net_name;
                }
                row(kNetNameRow, "NAME", shown);
            }
            row(kNetModeRow, "MODE", settings_.net_host    ? "< HOST (PLAYER 1) >"
                                     : settings_.net_watch ? "< WATCH (BETA) >"
                                                           : "< JOIN (PLAYER 2) >");
            if (!settings_.net_host) {
                for (std::size_t i = 0; i < net_.found.size() && i < 4 && !settings_.net_watch; ++i) {
                    const auto& f = net_.found[i];
                    std::string name;
                    for (char c : f.name) {
                        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
                        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == ' ' || c == '.' ||
                            c == '|')
                            name += c;
                        if (name.size() >= 24) break;
                    }
                    if (name.empty()) name = "KOF XI";
                    // La IP se ve siempre: dos jugadores pueden llamarse igual. Nombres largos se acortan
                    // para que la fila quepa en la tarjeta.
                    const std::size_t room = f.compatible ? 20 : 12;
                    if (name.size() > room) name = name.substr(0, room);
                    while (!name.empty() && name.back() == ' ') name.pop_back();
                    row(kNetFound0 + static_cast<int>(i), name, f.compatible ? f.address : f.address + " OTHER VER");
                }
                const bool editing = row_ >= 0 && row_ < row_count && rows[static_cast<std::size_t>(row_)] == kNetAddressRow;
                std::string shown;
                if (ip_edit_) {
                    const auto& a = settings_.net_address;
                    for (std::size_t i = 0; i < a.size(); ++i) {
                        const char c = a[i] == ' ' ? '-' : a[i];
                        shown += i == ip_cursor_ ? std::string("(") + c + ")" : std::string(1, c);
                    }
                } else {
                    shown = settings_.net_address.empty() ? (editing ? "TYPE IT OR PRESS ENTER" : "IP OR INTERNET CODE")
                                                          : settings_.net_address;
                }
                row(kNetAddressRow, "HOST IP / CODE", shown);
                if (!settings_.net_recent.empty()) {
                    const std::size_t r = std::min(recent_, settings_.net_recent.size() - 1);
                    std::string who = r < settings_.net_recent_names.size() ? settings_.net_recent_names[r] : std::string();
                    if (who.size() > 10) who = who.substr(0, 10);  // la IP completa siempre cabe
                    while (!who.empty() && who.back() == ' ') who.pop_back();
                    row(kNetRecentRow, "RECENT", "< " + (who.empty() ? std::string() : who + " ") + settings_.net_recent[r] + " >");
                }
            } else {
                row(kNetDelayRow, "INPUT DELAY",
                    settings_.net_delay == kNetDelayAuto ? std::string("< AUTO (PING) >")
                                                         : "< " + std::to_string(settings_.net_delay) + " >");
                row(kNetWindowRow, "MAX ROLLBACK", "< " + std::to_string(settings_.net_window) + " >");
            }
            row(kNetOverlayRow, "NETPLAY INFO", ">");
            row(kNetPadTestRow, "TEST CONTROLLER", ">");
            row(kNetStartRow, settings_.net_host ? "WAIT FOR PLAYER 2" : settings_.net_watch ? "WATCH THE MATCH" : "CONNECT",
                "ENTER");
        } else if (net_.state == 1) {
            row(kNetOverlayRow, "NETPLAY INFO", ">");
            row(kNetPadTestRow, "TEST CONTROLLER", ">");
            row(kNetStartRow, net_.watching ? "STOP WATCHING" : "CANCEL", "ENTER");
        } else {
            row(kNetDelayRow, "YOUR INPUT DELAY", net_.delay < 0 ? std::string("-") : "< " + std::to_string(net_.delay) + " >");
            row(kNetOverlayRow, "NETPLAY INFO", ">");
            row(kNetPadTestRow, "TEST CONTROLLER", ">");
            row(kNetLeaveRow, "LEAVE NETPLAY", armed_ == kNetLeaveRow ? "PRESS AGAIN TO CONFIRM" : "RESTARTS OFFLINE");
        }
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
        const TextStyle info{kUiInk, 0, s};
        y += static_cast<int>(s) * 2;
        for (const std::string* l : {&net_.line1, &net_.line2, &net_.line3}) {
            if (l->empty()) continue;
            // Cortado por palabras al ancho de la tarjeta.
            std::string cur, word;
            auto flush = [&] {
                if (cur.empty()) return;
                draw_text(rgba, pitch, width, height, left, y, cur, info);
                y += line;
                cur.clear();
            };
            for (std::size_t i = 0; i <= l->size(); ++i) {
                const char c = i < l->size() ? (*l)[i] : ' ';
                if (c != ' ') { word += c; continue; }
                if (word.empty()) continue;
                const std::string next = cur.empty() ? word : cur + " " + word;
                if (!cur.empty() && static_cast<int>(text_width(next, s)) > right - left) {
                    flush();
                    cur = word;
                } else {
                    cur = next;
                }
                word.clear();
            }
            flush();
        }
    } else if (page_ == kOverlayPage) {
#ifdef KOFXI_WINDOWS_UI
        row(kOverlayRow, "FRAME ART", settings_.overlay ? "< ON >" : "< OFF >");
#endif
        {
            static const char* const kPlayers[] = {"< OFF >", "< NAME >", "< NAME + SCORE >"};
            row(kOvlPlayersRow, "PLAYERS  (F7)", kPlayers[std::min(settings_.players_state(), 2u)]);
        }
        {
            // Nombre del jugador 2 sin red (en red cada uno usa el suyo). Vacio: el panel dice PLAYER 2.
            std::string shown;
            if (name_edit_ && name_p2_) {
                const auto& n = settings_.p2_name;
                for (std::size_t i = 0; i < n.size(); ++i) {
                    const char c = n[i] == ' ' ? '_' : n[i];
                    shown += i == name_cursor_ ? std::string("(") + c + ")" : std::string(1, c);
                }
            } else {
                shown = settings_.p2_name.empty() ? "PLAYER 2" : settings_.p2_name;
            }
            row(kOvlP2NameRow, "P2 NAME", shown);
        }
        row(kOvlTeamsRow, "TEAM NAMES", settings_.team_names ? "< ON >" : "< OFF >");
        row(kOvlInputsRow, "INPUT HISTORY", settings_.input_history ? "< ON >" : "< OFF >");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kOvlStatsRow, "FPS + STATS  (F10)", settings_.show_fps ? "< ON >" : "< OFF >");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else if (page_ == kNetInfoPage) {
        row(kOvlFullRow, "STATS DETAIL", settings_.net_full_stats ? "< FULL >" : "< SIMPLE >");
        row(kOvlWatchersRow, "SPECTATOR COUNT", settings_.show_watchers ? "< ON >" : "< OFF >");
        row(kOvlReplayInfoRow, "LIVE INFO", settings_.replay_info ? "< ON >" : "< OFF >");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else if (page_ == kReplaysPage) {
        // Fase 11: las peleas grabadas, mas nuevas primero.
        const int first = replay_page_ * kReplaysPerPage;
        row(kReplaySaveRow, "SAVE REPLAYS", settings_.save_replays ? "< ON >" : "< OFF >");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        if (replays_.empty()) {
            draw_text(rgba, pitch, width, height, left, y, "NO REPLAYS YET.", TextStyle{kUiInk, 0, s});
            y += line;
            draw_text(rgba, pitch, width, height, left, y,
                      settings_.save_replays ? "EVERY FIGHT IS SAVED BY ITSELF." : "SAVE REPLAYS IS OFF.",
                      TextStyle{kUiGrey, 0, s});
            y += line;
        }
        for (int i = 0; i < kReplaysPerPage && first + i < static_cast<int>(replays_.size()); ++i) {
            const auto& r = replays_[static_cast<std::size_t>(first + i)];
            row(kReplay0 + i, r.label, r.value);
        }
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kOvlReplayInfoRow, "REPLAY INFO", settings_.replay_info ? "< ON >" : "< OFF >");
        row(kCloseRow, "BACK", "");
        // Equipos de la fila elegida, o un aviso.
        const int sel = current_row();
        if (!replay_note_.empty()) {
            draw_text(rgba, pitch, width, height, left, cy + card_h - line * 3, replay_note_, TextStyle{kUiOrange, 0, s});
        } else if (sel >= kReplay0 && sel <= kReplay9 && first + (sel - kReplay0) < static_cast<int>(replays_.size())) {
            const auto& r = replays_[static_cast<std::size_t>(first + (sel - kReplay0))];
            draw_text(rgba, pitch, width, height, left, cy + card_h - line * 3, "P1 " + r.team1, TextStyle{kUiGrey, 0, s});
            draw_text(rgba, pitch, width, height, left, cy + card_h - line * 2, "P2 " + r.team2, TextStyle{kUiGrey, 0, s});
        }
    } else if (page_ == kCheatsPage) {
        // Reglas de la partida.
        row(kUnlockBossesRow, "ALL BOSSES", settings_.unlock_bosses ? "< ON >" : "< OFF >");
        row(kSameCharsRow, "SAME CHARS", settings_.same_chars ? "< ON >" : "< OFF >");
        row(kCheatLdmAny, "LDM ANY CHAR", settings_.cheat_ldm_any ? "< ON >" : "< OFF >");
        {
            static const char* const kStages[] = {"00 CAMBODIA", "01 JAPAN", "02 AMERICA", "03 RUSSIAN",
                                                  "04 SOUTH", "05 ITALY", "06 SPAIN", "07 BOSS1", "08 BOSS2"};
            const unsigned st = std::min(settings_.cheat_stage, 9u);
            row(kStageRow, "STAGE", st == 0 ? std::string("< AUTO >") : "< " + std::string(kStages[st - 1]) + " >");
        }
        {
            static const char* const kLimits[] = {"< AUTO >", "< NONE >", "< 10 WINS >", "< 20 WINS >", "< 30 WINS >", "< EVENT (1) >"};
            row(kVsLimitRow, "VS LIMIT", kLimits[std::min(settings_.cheat_vs_limit, 5u)]);
        }
        row(kCheatRoundTime, "ROUND TIME",
            settings_.cheat_round_time == 0 ? std::string("< OFF >")
                                            : "< " + std::to_string(settings_.cheat_round_time) + " S >");
        row(kCheatSelectTime, "SELECT TIME", settings_.cheat_select_free ? "< INFINITE >" : "< NORMAL >");
        {
            static const char* const kJudge[] = {"< OFF >", "< P1 WIN >", "< DRAW >", "< P2 WIN >"};
            row(kCheatJudge, "JUDGEMENT", kJudge[std::min(settings_.cheat_judge, 3u)]);
        }
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else if (page_ == kTrainingPage) {
        // Herramientas de practica y, bajo una linea, las ayudas de pelea (antes en CHEATS).
        row(kOvlMeterRow, "FRAME METER", settings_.frame_meter ? "< ON >" : "< OFF >");
        row(kTrainHitboxRow, "HITBOXES", settings_.hitboxes ? "< ON >" : "< OFF >");
        {
            static const char* const kSide[] = {"< OFF >", "< P1 >", "< P2 >", "< BOTH >"};
            static const char* const kGuard[] = {"< NO >", "< ALWAYS >", "< AFTER 1ST HIT >", "< RANDOM >"};
            static const char* const kType[] = {"< STAND >", "< CROUCH >"};
            static const char* const kStance[] = {"< STAND >", "< CROUCH >", "< JUMP >", "< JUMP FWD >", "< JUMP BACK >"};
            if (replay_state_ == 1) {
                static const char* const kOther[] = {"< REPLAY >", "< DUMMY >", "< 2ND PAD >"};
                row(kTakeSideRow, "TAKE OVER", settings_.take_side ? "< P2 >  ENTER" : "< P1 >  ENTER");
                row(kTakeOtherRow, "OTHER SIDE", kOther[std::min(settings_.take_other, 2u)]);
            } else if (replay_state_ == 2) {
                row(kTakeRetryRow, "RETRY", "ENTER");
                row(kTakeResumeRow, "BACK TO REPLAY", "ENTER");
                row(kTakeStopRow, "EXIT REPLAY", "ENTER");
            }
            row(kTrainJoinRow, "JOIN P2", "ENTER");
            row(kTrainSwapRow, "CONTROL", settings_.dummy_swap ? "< SWAP: YOU ARE P2 >" : "< NORMAL >");
            (void)kGuard; (void)kType; (void)kStance;
            const std::string dummy_sum = std::string(kSide[std::min(settings_.dummy_side, 3u)]).substr(2);
            row(kTrainDummyPageRow, "DUMMY", dummy_sum.substr(0, dummy_sum.size() - 2) + "  >");
            row(kTrainRecPageRow, "RECORDING", "SLOT " + std::to_string(std::min(settings_.rec_slot, 3u) + 1) + "  >");
        }
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCheatCpuStop, "CPU STOP", settings_.cheat_cpu_stop ? "< ON >" : "< OFF >");
        static const char* const kLife[] = {"< NORMAL >", "< INFINITE >", "< 1 HIT >"};
        row(kCheatP1Life, "P1 LIFE", kLife[life_state(0)]);
        row(kCheatP2Life, "P2 LIFE", kLife[life_state(1)]);
        row(kCheatP1Super, "P1 SUPER 224", settings_.cheat_super[0] ? "< ON >" : "< OFF >");
        row(kCheatP2Super, "P2 SUPER 224", settings_.cheat_super[1] ? "< ON >" : "< OFF >");
        row(kCheatP1Tag, "P1 TAG 224", settings_.cheat_tag[0] ? "< ON >" : "< OFF >");
        row(kCheatP2Tag, "P2 TAG 224", settings_.cheat_tag[1] ? "< ON >" : "< OFF >");
        row(kCheatTimeStop, "TIME STOP", settings_.cheat_time_stop ? "< ON >" : "< OFF >");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else if (page_ == kDummyPage) {
        static const char* const kSide[] = {"< OFF >", "< P1 >", "< P2 >", "< BOTH >"};
        static const char* const kGuard[] = {"< NO >", "< ALWAYS >", "< AFTER 1ST HIT >", "< RANDOM >"};
        static const char* const kType[] = {"< STAND >", "< CROUCH >"};
        static const char* const kStance[] = {"< STAND >", "< CROUCH >", "< JUMP >", "< JUMP FWD >", "< JUMP BACK >"};
        static const char* const kRev[] = {"< OFF >", "< AFTER BLOCK >", "< AFTER HIT >", "< WAKEUP >", "< ALL >"};
        row(kTrainDummyRow, "DUMMY", kSide[std::min(settings_.dummy_side, 3u)]);
        row(kTrainGuardRow, "GUARD", kGuard[std::min(settings_.dummy_guard, 3u)]);
        row(kTrainGuardTypeRow, "GUARD TYPE", kType[std::min(settings_.dummy_guard_type, 1u)]);
        row(kTrainStanceRow, "STANCE", kStance[std::min(settings_.dummy_stance, 4u)]);
        row(kTrainReversalRow, "REVERSAL", kRev[std::min(settings_.rec_reversal, 4u)]);
        {
            const int o = std::clamp(settings_.rec_offset, -5, 5);
            row(kTrainRevTimingRow, "REV TIMING", o == 0 ? std::string("< 0 F >")
                                                          : "< " + std::string(o > 0 ? "+" : "") + std::to_string(o) + " F >");
        }
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else if (page_ == kRecordPage) {
        static const char* const kPlay[] = {"< ONCE >", "< REPEAT >", "< RANDOM SLOT >", "< RANDOM REPEAT >"};
        const unsigned slot = std::min(settings_.rec_slot, 3u);
        const unsigned n = rec_slots_[slot];
        char len[24];
        std::snprintf(len, sizeof len, "%u.%uS", n / 60u, (n % 60u) * 10u / 60u);
        row(kRecSlotRow, "SLOT", "< " + std::to_string(slot + 1) +
                                     (n ? std::string(rec_types_[slot] ? "  REV " : "  ") + len : std::string("  EMPTY")) + " >");
        row(kRecTypeRow, "REC TYPE", settings_.rec_type ? "< REVERSAL >" : "< NORMAL >");
        row(kRecCountdownRow, "COUNTDOWN", "< " + std::to_string(std::min(settings_.rec_countdown, 5u)) + " S >");
        row(kRecAlignRow, "ALIGN", settings_.rec_align ? "< GO (AS RECORDED) >" : "< AUTO (LAST PRESS) >");
        row(kRecPlaybackRow, "PLAYBACK", kPlay[std::min(settings_.rec_playback, 3u)]);
        row(kRecRecordRow, "RECORD", "ENTER");
        row(kRecPlayRow, "PLAY", n ? "ENTER" : "SLOT EMPTY");
        row(kRecClearRow, "CLEAR SLOT", armed_ == kRecClearRow ? "PRESS AGAIN TO CONFIRM" : "ENTER");
        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;
        row(kCloseRow, "BACK", "");
    } else {
        if (launcher_) row(kStartRow, "START GAME", "ENTER");
#ifdef KOFXI_WINDOWS_UI
        row(kDisplayModeRow, "DISPLAY MODE", fullscreen_ ? "< FULLSCREEN >" : "< WINDOWED >");
        row(kWindowShapeRow, "WINDOW", settings_.window_wide ? "< 16:9 >" : "< 4:3 >");
#endif
        row(kScaleRow, "SCALE", "< " + std::to_string(settings_.scale) + "X >");
        row(kFilterRow, "FILTER", settings_.sharp_plus ? "< SHARP+ >" : settings_.smooth ? "< SMOOTH >" : "< SHARP >");
        row(kTspFilterRow, "TEXTURES", settings_.bilinear ? "< BILINEAR >" : "< POINT >");
        row(kPresentRow, "PRESENT", "< " + std::string(kPresent[present]) + " >");
        row(kLatencyRow, "INPUT LAG", settings_.low_latency ? "< LOW >" : "< CLASSIC >");
        {
            static const char* const kRunAhead[] = {"< OFF >", "< 1 FRAME >", "< 2 FRAMES >"};
            row(kRunAheadRow, "RUN-AHEAD", kRunAhead[std::min(settings_.run_ahead, 1u)]);
        }
        {
            static const char* const kGpu[] = {"< AUTO >", "< INTEGRATED >", "< DEDICATED >"};
            row(kGpuRow, "GPU", kGpu[std::min(settings_.gpu, 2u)]);
        }
        row(kVolumeRow, "MASTER VOLUME",
            settings_.master_volume == 0 ? std::string("< MUTE >")
                                         : "< " + std::to_string(std::min(settings_.master_volume, 10u) * 10) + "% >");

        y += static_cast<int>(s) * 2;
        fill_rect(rgba, pitch, width, height, left, y, right - left, static_cast<int>(s), kUiGrey);
        y += static_cast<int>(s) * 3;

        if (net_.state == 0 && !launcher_)
            row(kBoardTestRow, "BOARD TEST",
                armed_ == kBoardTestRow ? "PRESS AGAIN TO CONFIRM" : "ATOMISWAVE TEST MENU");
        row(kCloseRow, "BACK", "");
    }

    const TextStyle hint{kUiGrey, 0, s};
    draw_text(rgba, pitch, width, height, left, cy + card_h - line,
              page_ == kHomePage ? "ENTER SELECTS, ESC RESUMES"
              : name_edit_ ? "UP/DOWN LETTER, ENTER DONE"
              : page_ == kOverlayPage && current_row() == kOvlP2NameRow ? "OFFLINE ONLY. TYPE IT OR ENTER"
              : page_ == kTrainingPage && (current_row() == kOvlMeterRow || current_row() == kTrainHitboxRow)
                  ? "OFFLINE AND REPLAYS ONLY"
              : page_ == kTrainingPage && (current_row() == kTakeSideRow || current_row() == kTakeOtherRow)
                  ? "TAKE CONTROL HERE. TRAINING POINT (L3/F6) TOO"
              : page_ == kTrainingPage && current_row() == kTakeRetryRow ? "BACK TO THE TAKE OVER POINT"
              : page_ == kDummyPage && current_row() == kTrainDummyRow ? "THAT SIDE MUST BE A PLAYER, NOT CPU"
              : page_ == kDummyPage && current_row() == kTrainReversalRow ? "PLAYS THE SLOT AS SOON AS IT CAN ACT"
              : page_ == kDummyPage ? "OFFLINE ONLY"
              : page_ == kRecordPage && current_row() == kRecAlignRow ? "AUTO: LAST PRESS LANDS ON FRAME 1"
              : page_ == kRecordPage && (current_row() == kRecTypeRow || current_row() == kRecCountdownRow)
                  ? "REVERSAL: 3 2 1 GO, THEN DO THE MOVE"
              : page_ == kDummyPage && current_row() == kTrainRevTimingRow ? "+ LATER, - EARLIER (FRAMES)"
              : page_ == kRecordPage && current_row() == kRecRecordRow ? "YOU MOVE THE DUMMY. SELECT STARTS/STOPS"
              : page_ == kRecordPage ? "TRAINING REC/PLAY (R3/F5): X2 ARM, TAP REC/PLAY"
              : page_ == kTrainingPage && current_row() == kTrainJoinRow ? "ADDS P2 AS A PLAYER (NO 2ND PAD)"
              : page_ == kTrainingPage && current_row() == kTrainSwapRow ? "YOUR PAD MOVES P2. P1 STAYS STILL"
              : page_ == kTrainingPage ? "OFFLINE ONLY"
              : page_ == kOverlayPage ? "IN GAME: F7 PLAYERS, F10 FPS + STATS"
              : page_ == kNetInfoPage ? "WHAT YOU SEE DURING NETPLAY"
              : ip_edit_ ? "UP DOWN CHANGE, LEFT RIGHT MOVE"
              : name_edit_ ? "UP/DOWN LETTER, ENTER DONE"
              : on_text_row() && row_ == 0 ? "NAME: TYPE IT OR ENTER FOR THE PAD"
              : page_ == kNetplayPage && net_.state == 2 && current_row() == kNetDelayRow
                  ? "ONLY YOUR SIDE. BEST BETWEEN ROUNDS"
              : page_ == kNetplayPage && !settings_.net_host && net_.state == 0 ? "IP OR CODE: TYPE IT OR PRESS ENTER"
              : page_ == kReplaysPage ? (replay_pages() > 1 ? "ENTER PLAYS, LEFT/RIGHT CHANGE PAGE" : "ENTER PLAYS, ESC GOES BACK")
                                                                                 : "ARROWS CHANGE, ESC GOES BACK", hint);
    if (page_ == kSystemPage)
        draw_text(rgba, pitch, width, height, left, cy + card_h - line * 2,
                  "SCALE AND GPU APPLY ON NEXT LAUNCH", hint);
    if (page_ == kHomePage && (!newer_.empty() || !update_line_.empty())) {
        // Los errores de actualizacion pueden ser largos: se parten por palabras y crecen hacia arriba (max. 3 lineas).
        const std::string text = !update_line_.empty() ? update_line_ : "NEW VERSION V" + newer_ + " ON GITHUB";
        std::vector<std::string> lines;
        std::string cur, word;
        for (std::size_t i = 0; i <= text.size(); ++i) {
            const char c = i < text.size() ? text[i] : ' ';
            if (c != ' ') { word += c; continue; }
            if (word.empty()) continue;
            const std::string next = cur.empty() ? word : cur + " " + word;
            if (!cur.empty() && static_cast<int>(text_width(next, s)) > right - left) {
                lines.push_back(cur);
                cur = word;
            } else {
                cur = next;
            }
            word.clear();
        }
        if (!cur.empty()) lines.push_back(cur);
        if (lines.size() > 3) lines.erase(lines.begin(), lines.end() - 3);
        int ly = cy + card_h - line * (1 + static_cast<int>(lines.size()));
        for (const auto& l : lines) {
            draw_text(rgba, pitch, width, height, left, ly, l, TextStyle{kUiOrange, 0, s});
            ly += line;
        }
    }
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

    const int w = static_cast<int>(width), h = static_cast<int>(height);
    const unsigned s = std::max(1u, width / 320u);
    const int si = static_cast<int>(s);
    const int line = static_cast<int>(text_height(s)) + si;
    const int pad = si * 6;
    fill_rect(rgba, pitch, width, height, 0, 0, w, h, kUiShade);
    const int card_w = std::min(w - pad * 2, si * 250);
    const int card_h = std::min(h - pad * 2, line * 15 + pad * 2);
    const int cx = (w - card_w) / 2, cy = (h - card_h) / 2;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, card_h, kUiCard);
    const int banner_h = line + pad;
    fill_rect(rgba, pitch, width, height, cx, cy, card_w, banner_h, kUiOrange);
    const int mark = banner_h / 3;
    fill_rect(rgba, pitch, width, height, cx + pad, cy + (banner_h - mark) / 2, mark, mark, kUiWhite);
    draw_text(rgba, pitch, width, height, cx + pad + mark + pad, cy + pad / 2, "CONTROLLER TEST",
              TextStyle{kUiWhite, 0, s});
    const int left = cx + pad, right = cx + card_w - pad;
    int y = cy + banner_h + pad;
    const TextStyle ink{kUiInk, 0, s};
    static const char* const kRemapLabels[7] = {"A LP", "B LK", "C HP", "D HK", "E", "START", "COIN"};
    if (remap_step_ >= 0 && remap_step_ < 7) {
        const std::string ask = std::string("PRESS THE BUTTON FOR ") + kRemapLabels[remap_step_] + "  (" +
                                std::to_string(remap_step_ + 1) + "/7)";
        draw_text(rgba, pitch, width, height, left, y, ask, TextStyle{kUiOrange, 0, s});
    } else {
        draw_text(rgba, pitch, width, height, left, y,
                  pad_test_from_controllers_ ? (pad_test_player_ == 1 ? "PLAYER 2" : "PLAYER 1")
                                             : "PLAYER 1, AS NETPLAY SENDS IT",
                  ink);
    }
    y += line;
    if (!remap_last_.empty()) draw_text(rgba, pitch, width, height, left, y, remap_last_, TextStyle{kUiGrey, 0, s});
    y += line;

    // Caja con texto centrado; encendida en naranja.
    auto box = [&](int x, int by, int bw, int bh, const char* label, bool lit) {
        fill_rect(rgba, pitch, width, height, x, by, bw, bh, lit ? kUiOrange : kUiGrey);
        if (!lit) fill_rect(rgba, pitch, width, height, x + si, by + si, bw - si * 2, bh - si * 2, kUiCard);
        if (label && *label) {
            const int tw = static_cast<int>(text_width(label, s));
            draw_text(rgba, pitch, width, height, x + (bw - tw) / 2, by + (bh - static_cast<int>(text_height(s))) / 2,
                      label, TextStyle{lit ? kUiWhite : kUiInk, 0, s});
        }
    };

    // Palanca: 3x3, la celda de la direccion se enciende (el centro, en reposo).
    const int cell = line * 2;
    const int ux = on(kBtnLeft) && !on(kBtnRight) ? 0 : on(kBtnRight) && !on(kBtnLeft) ? 2 : 1;
    const int uy = on(kBtnUp) && !on(kBtnDown) ? 0 : on(kBtnDown) && !on(kBtnUp) ? 2 : 1;
    static const char* const kArrows[3][3] = {{"UL", "U", "UR"}, {"L", "", "R"}, {"DL", "D", "DR"}};
    for (int gy = 0; gy < 3; ++gy)
        for (int gx = 0; gx < 3; ++gx)
            box(left + gx * (cell + si), y + gy * (cell + si), cell, cell, kArrows[gy][gx], gx == ux && gy == uy);

    // Botones: A B C D E arriba, START y COIN abajo.
    const int bx0 = left + 3 * (cell + si) + pad * 2;
    const int bw = std::max(cell, (right - bx0 - si * 8) / 5);
    struct B { const char* label; std::uint16_t bit; };
    const B top[] = {{"A LP", kBtnA}, {"B LK", kBtnX}, {"C HP", kBtnB}, {"D HK", kBtnY}, {"E", kBtnC}};
    // Durante el remapeo se enciende el boton que se esta pidiendo.
    for (int i = 0; i < 5; ++i) box(bx0 + i * (bw + si * 2), y, bw, cell, top[i].label, on(top[i].bit) || remap_step_ == i);
    box(bx0, y + cell * 2, bw * 2 + si * 2, cell, "START", on(kBtnStart) || remap_step_ == 5);
    box(bx0 + (bw + si * 2) * 2, y + cell * 2, bw * 2 + si * 2, cell, "COIN", on(kBtnCoin) || remap_step_ == 6);
    // Barra mientras se mantiene START para empezar el remapeo.
    if (remap_step_ < 0 && remap_hold_ > 0) {
        const int full = bw * 2 + si * 2;
        fill_rect(rgba, pitch, width, height, bx0, y + cell * 3 + si, static_cast<int>(full * std::min(1.0f, remap_hold_)), si * 2, kUiOrange);
    }
    y += 3 * (cell + si) + line;

    // Avisos utiles antes de conectar.
    const TextStyle warn{kUiOrange, 0, s};
    if (on(kBtnLeft) && on(kBtnRight)) {
        draw_text(rgba, pitch, width, height, left, y, "LEFT AND RIGHT AT ONCE: THE GAME SEES NEUTRAL", warn);
        y += line;
    }
    if (on(kBtnUp) && on(kBtnDown)) {
        draw_text(rgba, pitch, width, height, left, y, "UP AND DOWN AT ONCE: THE GAME SEES NEUTRAL", warn);
        y += line;
    }
    const TextStyle hint{kUiGrey, 0, s};
    if (remap_step_ >= 0) {
        draw_text(rgba, pitch, width, height, left, cy + card_h - line * 2, "KEY OR GAMEPAD BUTTON, DEL CLEARS", hint);
        draw_text(rgba, pitch, width, height, left, cy + card_h - line, "ESC SKIPS THIS ONE", hint);
    } else {
        draw_text(rgba, pitch, width, height, left, cy + card_h - line * 2, "HOLD START 2 S: QUICK REMAP", hint);
        draw_text(rgba, pitch, width, height, left, cy + card_h - line, "HOLD ESC TO GO BACK, F2 CLOSES", hint);
    }
}

}  // namespace dream::render
