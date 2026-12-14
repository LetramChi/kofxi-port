#include "dream/render/input.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace dream::render {
namespace {

struct Entry {
    PadControl c;
    const char* key;    // in the file
    const char* label;  // in the UI
};

// The file keys are a promise: change one and everybody's binding for it silently reverts.
constexpr Entry kEntries[] = {
    {PadControl::A, "a", "LP (A)"},
    {PadControl::B, "b", "HP (C)"},
    {PadControl::X, "x", "LK (B)"},
    {PadControl::Y, "y", "HK (D)"},
    {PadControl::Start, "start", "START"},
    {PadControl::Up, "dpad_up", "D-PAD UP"},
    {PadControl::Down, "dpad_down", "D-PAD DOWN"},
    {PadControl::Left, "dpad_left", "D-PAD LEFT"},
    {PadControl::Right, "dpad_right", "D-PAD RIGHT"},
    {PadControl::LeftTrigger, "ltrigger", "L TRIGGER"},
    {PadControl::RightTrigger, "rtrigger", "R TRIGGER"},
    {PadControl::StickUp, "stick_up", "STICK UP"},
    {PadControl::StickDown, "stick_down", "STICK DOWN"},
    {PadControl::StickLeft, "stick_left", "STICK LEFT"},
    {PadControl::StickRight, "stick_right", "STICK RIGHT"},
    {PadControl::C, "c", "BLOWBACK (E)"},
    {PadControl::Coin, "coin", "COIN"},
    {PadControl::Service, "service", "SERVICE"},
    {PadControl::Test, "test", "TEST"},
    {PadControl::TrainRec, "train_rec", "TRAINING REC/PLAY"},
    {PadControl::TrainPoint, "train_point", "TRAINING POINT"},
};
static_assert(sizeof kEntries / sizeof kEntries[0] == kPadControlCount,
              "every PadControl needs a file key and a label");

std::string trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return std::string(s);
}

std::string upper(std::string s) {
    for (char& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}

}  // namespace

bool pad_control_menu_visible(PadControl c) noexcept {
    switch (c) {
        case PadControl::LeftTrigger:
        case PadControl::RightTrigger:
        case PadControl::StickUp:
        case PadControl::StickDown:
        case PadControl::StickLeft:
        case PadControl::StickRight:
            return false;
        default:
            return true;
    }
}

const char* pad_control_label(PadControl c) {
    return kEntries[static_cast<unsigned>(c)].label;
}

const char* pad_control_key(PadControl c) {
    return kEntries[static_cast<unsigned>(c)].key;
}

bool pad_control_from_key(std::string_view key, PadControl& out) {
    for (const Entry& e : kEntries) {
        if (key == e.key) {
            out = e.c;
            return true;
        }
    }
    return false;
}

std::string Binding::text() const {
    switch (source) {
        case BindSource::Key:
            return "key:" + code;
        case BindSource::Button:
            return "button:" + code;
        case BindSource::Axis:
            return "axis:" + code + (sign < 0 ? "-" : "+");
        case BindSource::None:
            break;
    }
    return {};
}

bool Binding::parse(std::string_view text, Binding& out) {
    const auto colon = text.find(':');
    if (colon == std::string_view::npos)
        return false;
    const std::string_view kind = text.substr(0, colon);
    std::string code(text.substr(colon + 1));
    if (code.empty())
        return false;
    out = Binding{};
    if (kind == "key") {
        out.source = BindSource::Key;
    } else if (kind == "button") {
        out.source = BindSource::Button;
    } else if (kind == "axis") {
        out.source = BindSource::Axis;
        // The sign is the last character, and it is required: an axis without a half is ambiguous
        // and guessing "+" would bind the wrong direction half the time.
        if (code.back() == '-') {
            out.sign = -1;
        } else if (code.back() == '+') {
            out.sign = 1;
        } else {
            return false;
        }
        code.pop_back();
        if (code.empty())
            return false;
    } else {
        return false;
    }
    out.code = code;
    return true;
}

std::string Binding::label() const {
    if (!bound())
        return "--";
    if (source == BindSource::Axis)
        return upper(code) + (sign < 0 ? " -" : " +");
    return upper(code);
}

Bindings Bindings::defaults() {
    Bindings k;
    auto key = [](const char* name) { return Binding{BindSource::Key, name, 1}; };
    // KOF XI (9.11): disposicion oficial del arcade en dos filas, A C E arriba y B D abajo
    // (A LP, C HP, E; B LK, D HK). Teclado: A S D arriba y Z X abajo; mando: X Y RB arriba y A B abajo.
    k.keyboard[PadControl::A] = key("A");
    k.keyboard[PadControl::B] = key("S");
    k.keyboard[PadControl::C] = key("D");
    k.keyboard[PadControl::Coin] = key("5");
#ifndef KOFXI_WINDOWS_UI
    k.keyboard[PadControl::Service] = key("F2");
    k.keyboard[PadControl::Test] = key("F3");
#endif
    // KOF XI (9.9.1): TEST y SERVICE de la placa quedan sin asignar de fabrica (un toque sin querer
    // en plena pelea abria el menu de la placa y reiniciaba el juego). Se asignan en Controllers, y
    // F2 > System > BOARD TEST entra sin tecla.
    // Despues de la 9.11: acciones de TRAINING, fuera de los botones del juego (F5/F6, R3/L3).
    // 9.13: las teclas F son las del port PS2 (F5 guarda el punto, F8 vuelve a el; F6 es el medidor). La
    // grabacion queda en F4 y TRAINING POINT, en el teclado, son F5/F8 (en el mando sigue L3).
    k.keyboard[PadControl::TrainRec] = key("F4");
    k.keyboard[PadControl::X] = key("Z");
    k.keyboard[PadControl::Y] = key("X");
    k.keyboard[PadControl::Start] = key("Return");
    k.keyboard[PadControl::Up] = key("Up");
    k.keyboard[PadControl::Down] = key("Down");
    k.keyboard[PadControl::Left] = key("Left");
    k.keyboard[PadControl::Right] = key("Right");
    k.keyboard[PadControl::LeftTrigger] = key("Q");
    k.keyboard[PadControl::RightTrigger] = key("W");
    // The d-pad drives the stick as well, which is what the launcher did before there were
    // bindings: a title that steers with the stick and ignores the d-pad is otherwise unplayable
    // from a keyboard. Visible in the UI as a real binding rather than hidden in the launcher.
    k.keyboard[PadControl::StickUp] = key("Up");
    k.keyboard[PadControl::StickDown] = key("Down");
    k.keyboard[PadControl::StickLeft] = key("Left");
    k.keyboard[PadControl::StickRight] = key("Right");

    auto btn = [](const char* name) { return Binding{BindSource::Button, name, 1}; };
    auto axis = [](const char* name, int sign) { return Binding{BindSource::Axis, name, sign}; };
    // SDL's own gamepad names, so any pad it recognises works on first plug-in with no UI visit.
    // The Dreamcast's A and B sit where a modern pad's A and B do; X and Y likewise.
    k.gamepad[PadControl::A] = btn("x");
    k.gamepad[PadControl::B] = btn("y");
    k.gamepad[PadControl::C] = btn("rightshoulder");
    k.gamepad[PadControl::Coin] = btn("leftshoulder");
#ifndef KOFXI_WINDOWS_UI
    k.gamepad[PadControl::Service] = btn("leftstick");
    k.gamepad[PadControl::Test] = btn("rightstick");
#endif
    k.gamepad[PadControl::TrainRec] = btn("rightstick");
    k.gamepad[PadControl::TrainPoint] = btn("leftstick");
    k.gamepad[PadControl::X] = btn("a");
    k.gamepad[PadControl::Y] = btn("b");
    k.gamepad[PadControl::Start] = btn("start");
    k.gamepad[PadControl::Up] = btn("dpup");
    k.gamepad[PadControl::Down] = btn("dpdown");
    k.gamepad[PadControl::Left] = btn("dpleft");
    k.gamepad[PadControl::Right] = btn("dpright");
    k.gamepad[PadControl::LeftTrigger] = axis("lefttrigger", 1);
    k.gamepad[PadControl::RightTrigger] = axis("righttrigger", 1);
    k.gamepad[PadControl::StickUp] = axis("lefty", -1);
    k.gamepad[PadControl::StickDown] = axis("lefty", 1);
    k.gamepad[PadControl::StickLeft] = axis("leftx", -1);
    k.gamepad[PadControl::StickRight] = axis("leftx", 1);
    k.keyboard2[PadControl::Up] = key("I");
    k.keyboard2[PadControl::Down] = key("K");
    k.keyboard2[PadControl::Left] = key("J");
    k.keyboard2[PadControl::Right] = key("L");
    k.keyboard2[PadControl::A] = key("U");
    k.keyboard2[PadControl::B] = key("O");
    k.keyboard2[PadControl::C] = key("P");
    k.keyboard2[PadControl::X] = key("N");
    k.keyboard2[PadControl::Y] = key("M");
    k.keyboard2[PadControl::Start] = key("2");
    k.keyboard2[PadControl::Coin] = key("6");
#ifndef KOFXI_WINDOWS_UI
    k.keyboard2[PadControl::Service] = key("F4");
    k.keyboard2[PadControl::Test] = key("F5");
#endif
    k.gamepad2 = k.gamepad;
    return k;
}

std::string Bindings::to_text() const {
    std::ostringstream o;
    o << "# KOF XI input bindings. Rewritten whenever they change in the UI.\n"
      << "# Physical inputs are SDL's own names, so this file survives an SDL upgrade.\n"
      << "version = 1\n"
      << "deadzone = " << deadzone_percent << "\n"
      << "trigger_ramp = " << (trigger_ramp ? 1 : 0) << "\n";
    auto section = [&o](const char* name, const DeviceBindings& d) {
        o << "\n[" << name << "]\n";
        for (unsigned i = 0; i < kPadControlCount; ++i) {
            const auto c = static_cast<PadControl>(i);
            if (!pad_control_menu_visible(c)) continue;
            o << pad_control_key(c) << " = " << d[c].text() << "\n";
        }
    };
    section("keyboard", keyboard);
    section("gamepad", gamepad);
    section("keyboard2", keyboard2);
    section("gamepad2", gamepad2);
    return o.str();
}

Bindings Bindings::from_text(std::string_view text, std::string* warnings) {
    // Start from the defaults rather than from nothing: a file that sets half the controls leaves
    // the other half working, and a file that is complete nonsense leaves the game playable. A
    // binding UI whose config file can brick the controls is worse than no binding UI.
    Bindings out = Bindings::defaults();
    auto warn = [warnings](const std::string& s) {
        if (warnings)
            *warnings += s + "\n";
    };
    DeviceBindings* current = nullptr;
    std::string line;
    std::istringstream in{std::string(text)};
    unsigned lineno = 0;
    while (std::getline(in, line)) {
        ++lineno;
        const std::string s = trim(line);
        if (s.empty() || s[0] == '#')
            continue;
        if (s.front() == '[' && s.back() == ']') {
            const std::string name = trim(s.substr(1, s.size() - 2));
            if (name == "keyboard")
                current = &out.keyboard;
            else if (name == "gamepad")
                current = &out.gamepad;
            else if (name == "keyboard2")
                current = &out.keyboard2;
            else if (name == "gamepad2")
                current = &out.gamepad2;
            else {
                current = nullptr;
                warn("line " + std::to_string(lineno) + ": unknown section [" + name + "]");
            }
            continue;
        }
        const auto eq = s.find('=');
        if (eq == std::string::npos) {
            warn("line " + std::to_string(lineno) + ": not a setting");
            continue;
        }
        const std::string key = trim(s.substr(0, eq));
        const std::string value = trim(s.substr(eq + 1));
        if (!current) {
            if (key == "deadzone") {
                // Clamped rather than rejected: a nonsensical number should not cost the whole
                // file, and a 100% dead zone would mean a stick that never moves.
                try {
                    out.deadzone_percent = std::clamp(std::stoi(value), 0, 90);
                } catch (...) {
                    warn("line " + std::to_string(lineno) + ": deadzone is not a number: " + value);
                }
            } else if (key == "trigger_ramp") {
                out.trigger_ramp = value != "0";
            } else if (key != "version") {
                warn("line " + std::to_string(lineno) + ": unknown setting " + key);
            }
            continue;
        }
        PadControl c{};
        if (!pad_control_from_key(key, c)) {
            warn("line " + std::to_string(lineno) + ": unknown control " + key);
            continue;
        }
        if (!pad_control_menu_visible(c))
            continue;  // legacy analog control; keep the file clean without a warning
        if (value.empty()) {
            (*current)[c] = Binding{};  // deliberately unbound
            continue;
        }
        Binding b;
        if (!Binding::parse(value, b)) {
            warn("line " + std::to_string(lineno) + ": cannot read binding " + value);
            continue;
        }
        (*current)[c] = b;
    }
    // 9.13: archivos de antes, con las teclas de TRAINING de fabrica en F5/F6 (ahora son del programa).
    auto is_key = [](const Binding& b, const char* name) { return b.source == BindSource::Key && b.code == name; };
    if (is_key(out.keyboard[PadControl::TrainRec], "F5")) out.keyboard[PadControl::TrainRec] = Binding{BindSource::Key, "F4", 1};
    if (is_key(out.keyboard[PadControl::TrainPoint], "F6")) out.keyboard[PadControl::TrainPoint] = Binding{};
    return out;
}

}  // namespace dream::render
