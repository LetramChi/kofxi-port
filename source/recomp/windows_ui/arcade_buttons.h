#pragma once

namespace kofxi::desktop {

// Keep the two slots independent. Back is decided on release so a menu chord never inserts a coin.
struct ArcadeButtons {
    enum class Button { Back, Shoulder, Start };
    enum class Action { None, System };
    bool back = false, shoulder = false, start = false;
    bool used = false, block_shoulder = false, block_start = false, allow_tap = false;
    unsigned queued = 0, pulse = 0, gap = 0;

    // menu (0.9.17): 0 solo Guide (Select + RB no abre nada: RB sigue siendo del juego y Select una moneda), 1 Select +
    // RB, 2 Select + Start. Select + Start sin abrir el menu queda para el frontend (salir), sin moneda.
    Action change(Button key, bool down, bool playing, unsigned menu = 1) {
        bool& held = key == Button::Back ? back : key == Button::Shoulder ? shoulder : start;
        if (held == down) return Action::None;
        held = down;
        if (!down) {
            if (key == Button::Back) {
                if (!used && allow_tap && playing && queued < 16) ++queued;
                used = false;
                allow_tap = false;
            } else if (key == Button::Shoulder) block_shoulder = false;
            else block_start = false;
            return Action::None;
        }
        if (key == Button::Back) {
            used = false;
            allow_tap = playing;
        }
        if (!back || used || (!shoulder && !start)) return Action::None;
        const bool shoulder_chord = shoulder && !start && menu == 1;
        if (!shoulder_chord && !start) return Action::None;  // Select + RB sin ese atajo: nada especial
        used = true;
        block_shoulder = shoulder_chord;
        block_start = start;
        // Back+Start is left to the frontend unless it is the menu chord. Consume the coin tap so releasing the
        // exit chord cannot add a credit when the frontend leaves the game running.
        if (shoulder_chord) return Action::System;
        return start && !shoulder && menu == 2 ? Action::System : Action::None;
    }

    bool coin(bool playing) {
        if (!playing) { queued = pulse = gap = 0; return false; }
        if (gap) { --gap; return false; }
        if (!pulse && queued) { --queued; pulse = 4; }
        if (!pulse) return false;
        if (!--pulse) gap = 3;
        return true;
    }
};
}  // namespace kofxi::desktop
