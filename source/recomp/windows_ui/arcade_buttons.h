#pragma once

namespace kofxi::desktop {

// Keep the two slots independent. Back is decided on release so a menu chord never inserts a coin.
struct ArcadeButtons {
    enum class Button { Back, Shoulder, Start };
    enum class Action { None, System };
    bool back = false, shoulder = false, start = false;
    bool used = false, block_shoulder = false, block_start = false, allow_tap = false;
    unsigned queued = 0, pulse = 0, gap = 0;

    Action change(Button key, bool down, bool playing) {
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
        used = true;
        block_shoulder = shoulder;
        block_start = start;
        // Leave Back+Start to the frontend. Consume the coin tap so releasing the
        // exit chord cannot add a credit when the frontend leaves the game running.
        return shoulder && !start ? Action::System : Action::None;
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
