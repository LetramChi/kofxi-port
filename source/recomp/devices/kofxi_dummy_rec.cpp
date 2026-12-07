// Grabacion y reproduccion del muneco: ver kofxi_dummy_rec.h.
#include "kofxi_dummy_rec.h"

#include <algorithm>

namespace {
constexpr std::uint16_t kLeft = 1u << 6, kRight = 1u << 7;
constexpr std::uint16_t kKeep = 0x0737u;  // C B A, arriba, abajo, Z Y X (sin izquierda/derecha, START ni moneda)
bool in_hit(unsigned action) { return action >= 296 && action < 400; }
bool in_guard(unsigned action) { return action >= 39 && action <= 53; }
bool actionable(const FdActor& a) { return a.action <= 38 && !a.attack_box; }
bool rival_right_of(const FdActor& me, const FdActor& op) {
    const int dx = me.x - op.x;
    return dx < 0 || (dx == 0 && me.facing == 2);
}
}  // namespace

std::uint16_t DummyRec::to_rel(std::uint16_t a, bool rival_right) {
    std::uint16_t r = a & kKeep;
    if (a & kLeft) r |= rival_right ? kBack : kFwd;
    if (a & kRight) r |= rival_right ? kFwd : kBack;
    return r;
}

std::uint16_t DummyRec::to_abs(std::uint16_t r, bool rival_right) {
    std::uint16_t a = r & kKeep;
    if (r & kBack) a |= rival_right ? kLeft : kRight;
    if (r & kFwd) a |= rival_right ? kRight : kLeft;
    return a;
}

unsigned DummyRec::first_button(const std::vector<std::uint16_t>& s) {
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] & kAttackButtons) return static_cast<unsigned>(i);
    return 0;
}

void DummyRec::configure(const RecConfig& c) {
    const bool side_changed = c.side != c_.side;
    c_ = c;
    if (c_.slot >= kSlots) c_.slot = 0;
    if (c_.countdown > 5) c_.countdown = 5;
    c_.offset = std::clamp(c_.offset, -5, 5);
    if (!c_.allowed || side_changed) {
        if (state_ == RecState::Recording) stop_record();
        state_ = RecState::Idle;
        trk_on_ = false;
        tap_pending_ = false;
        want_play_ = false;
    }
}

bool DummyRec::hotkey(bool pressed, bool fight) {
    const bool live = c_.allowed && c_.hotkey && fight;
    const bool edge = pressed && !prev_pressed_;
    prev_pressed_ = pressed;
    if (!live) {
        tap_pending_ = false;
        return false;
    }
    if (edge) {
        if (tap_pending_ && tap_age_ < kTapWindow) {
            tap_pending_ = false;
            double_tap();
        } else {
            tap_pending_ = true;
            tap_age_ = 0;
        }
    } else if (tap_pending_ && ++tap_age_ >= kTapWindow) {
        tap_pending_ = false;
        single_tap();
    }
    return true;
}

void DummyRec::start_record() {
    rec_.clear();
    rec_reversal_ = c_.rec_type == 1;
    go_seen_ = false;
    rec_go_ = 0;
    if (rec_reversal_) {
        cd_left_ = c_.countdown * 60u;
        if (cd_left_ == 0) {  // sin cuenta: GO es ahora
            go_seen_ = true;
            state_ = RecState::Recording;
        } else {
            state_ = RecState::Countdown;
        }
    } else {
        state_ = RecState::Recording;
    }
}

void DummyRec::single_tap() {
    switch (state_) {
        case RecState::Idle: want_play_ = true; break;
        case RecState::Armed: start_record(); break;
        case RecState::Countdown: state_ = RecState::Armed; rec_.clear(); break;  // cuenta cortada: sin grabar
        case RecState::Recording: stop_record(); break;
        case RecState::Playing: state_ = RecState::Idle; break;
    }
}

void DummyRec::double_tap() {
    if (state_ == RecState::Armed || state_ == RecState::Countdown) {
        state_ = RecState::Idle;
        rec_.clear();
    } else if (state_ == RecState::Recording) {
        rec_.clear();  // cancelar sin guardar
        state_ = RecState::Idle;
    } else {
        state_ = RecState::Armed;
        trk_on_ = false;
    }
}

void DummyRec::cmd_record() {
    if (state_ == RecState::Recording || state_ == RecState::Countdown) return;
    state_ = RecState::Armed;
    trk_on_ = false;
}
void DummyRec::cmd_play() {
    if (state_ == RecState::Armed || state_ == RecState::Countdown || state_ == RecState::Recording) return;
    want_play_ = true;
}
void DummyRec::cmd_stop() {
    if (state_ == RecState::Recording) stop_record();
    state_ = RecState::Idle;
    want_play_ = false;
}
void DummyRec::cmd_clear() {
    slots[c_.slot].clear();
    dirty = true;
}

void DummyRec::after_load() {
    if (state_ == RecState::Playing) state_ = RecState::Idle;
    trk_on_ = false;
    rev_play_ = false;
    want_play_ = false;
    watch_ = 0;
    prev_hitstop_ = 0;
    prev_action_ = 0;
}

void DummyRec::stop_record() {
    Slot& s = slots[c_.slot];
    if (rec_reversal_) {
        if (!go_seen_) {  // parado antes de GO: no se guarda
            rec_.clear();
            state_ = RecState::Idle;
            return;
        }
        std::size_t anchor = rec_go_;
        if (c_.align == 0) {
            std::size_t first = 0;
            while (first < rec_.size() && rec_[first] == 0) ++first;
            if (first == rec_.size()) {  // no se hizo nada
                rec_.clear();
                state_ = RecState::Idle;
                return;
            }
            std::vector<std::uint16_t> tail(rec_.begin() + static_cast<std::ptrdiff_t>(first), rec_.end());
            anchor = first + anchor_of(tail);
        }
        anchor = std::min(anchor, rec_.size() - 1);
        std::size_t b = anchor > kPreMax ? anchor - kPreMax : 0;
        while (b < anchor && rec_[b] == 0) ++b;  // lo que no hace nada al principio no hace falta
        std::size_t e = rec_.size();
        while (e > anchor + 1 && rec_[e - 1] == 0) --e;
        s.frames.assign(rec_.begin() + static_cast<std::ptrdiff_t>(b), rec_.begin() + static_cast<std::ptrdiff_t>(e));
        s.go = static_cast<unsigned>(anchor - b);
        s.reversal = true;
    } else {
        std::size_t b = 0, e = rec_.size();
        while (b < e && rec_[b] == 0) ++b;
        while (e > b && rec_[e - 1] == 0) --e;
        s.frames.assign(rec_.begin() + static_cast<std::ptrdiff_t>(b), rec_.begin() + static_cast<std::ptrdiff_t>(e));
        s.reversal = false;
        s.go = first_button(s.frames);
    }
    rec_.clear();
    dirty = true;
    state_ = RecState::Idle;
}

unsigned DummyRec::pick_slot(bool reversal) {
    // Para REVERSAL se prefieren las casillas REVERSAL; si no hay ninguna sirven las NORMAL (como antes).
    unsigned full[kSlots], n = 0;
    for (unsigned i = 0; i < kSlots; ++i)
        if (!slots[i].empty() && (!reversal || slots[i].reversal)) full[n++] = i;
    if (c_.playback < 2) {
        if (!reversal || slots[c_.slot].reversal || n == 0) return c_.slot;
        return full[0];
    }
    if (!n) return c_.slot;
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return full[rng_ % n];
}

void DummyRec::start_play(unsigned from, bool once) {
    play_slot_ = pick_slot(false);
    const auto& sl = slots[play_slot_].frames;
    if (sl.empty()) {
        state_ = RecState::Idle;
        return;
    }
    play_idx_ = std::min<unsigned>(from, static_cast<unsigned>(sl.size()) - 1);
    play_once_ = once;
    state_ = RecState::Playing;
}

bool DummyRec::rev_enabled(unsigned kind) const {
    return c_.reversal == 4 || c_.reversal == kind;
}

unsigned DummyRec::anchor_of(const std::vector<std::uint16_t>& f) {
    unsigned anchor = 0, quiet = 0;
    std::uint16_t prev = 0;
    for (std::size_t i = 0; i < f.size(); ++i) {
        if (f[i] & ~prev) anchor = static_cast<unsigned>(i);  // pulsacion nueva
        quiet = f[i] == 0 ? quiet + 1 : 0;
        if (quiet >= kGap) break;
        prev = f[i];
    }
    return anchor;
}

void DummyRec::step(const FdActor a[2], bool fight, const std::uint16_t in[2]) {
    override_ = false;
    out_ = 0;
    if (result_ttl_ && --result_ttl_ == 0) result_ = RevResult::None;
    if (!fight || !c_.allowed) {
        if (state_ == RecState::Recording) stop_record();
        if (state_ == RecState::Playing || state_ == RecState::Countdown) state_ = RecState::Idle;
        trk_on_ = false;
        rev_play_ = false;
        want_play_ = false;
        prev_hitstop_ = 0;
        return;
    }
    const unsigned s = c_.side & 1u;
    const FdActor& me = a[s];
    const FdActor& op = a[s ^ 1u];
    if (!me.valid || !op.valid) return;
    const bool rr = rival_right_of(me, op);

    const bool contact = (prev_hitstop_ == 0 && me.hitstop > 0) || (in_hit(me.action) && !in_hit(prev_action_));
    const bool wake_start = me.action == kWakeAction && prev_action_ != kWakeAction;
    prev_hitstop_ = me.hitstop;
    prev_action_ = me.action;

    if (want_play_) {
        want_play_ = false;
        rev_play_ = false;
        start_play(0, c_.playback == 0 || c_.playback == 2);
    }

    // ---- REVERSAL: despues de salir, si le pegan: en el aire (salio a tiempo) o en el suelo (tarde) ----
    if (watch_) {
        --watch_;
        if (contact) {
            const int dy = me.y - ground_y_;
            result_ = (dy > 2 || dy < -2) ? RevResult::AirReset : RevResult::HitGround;
            result_ttl_ = 150;
            watch_ = 0;
        }
    }

    // ---- REVERSAL: disparo ----
    const bool busy = state_ == RecState::Armed || state_ == RecState::Countdown || state_ == RecState::Recording ||
                      (state_ == RecState::Playing && !rev_play_);
    if (c_.reversal && !busy && (contact || wake_start)) {
        if (trk_on_ && trk_ta_ >= 0) {  // le pegaron antes de que saliera el anterior
            result_ = RevResult::Missed;
            result_ttl_ = 90;
        }
        if (state_ == RecState::Playing) state_ = RecState::Idle;  // el reversal en curso se corta
        rev_play_ = false;
        // Bloqueo: en el cuadro del contacto puede seguir en la pose de guardia (39/40/47/48) un cuadro antes de 41/49.
        const unsigned kind = wake_start ? 3u : in_guard(me.action) ? 1u : 2u;
        // Un golpe que bota no dispara AFTER HIT al caer: manda el levantarse (si se pidio).
        trk_on_ = rev_enabled(kind);
        if (trk_on_) {
            trk_kind_ = kind;
            trk_key_ = (kind << 28) | ((kind == 3 ? 0u : op.action & 0xFFFu) << 12) | (me.action & 0xFFFu);
            trk_slot_ = pick_slot(true);
            trk_t_ = 0;
            trk_D_ = -1;
            trk_ta_ = -1;
            trk_stun_ = false;
            trk_lead_ = false;
            const auto it = learned_.find(trk_key_);
            trk_L_ = it != learned_.end() ? it->second : -1;
            if (slots[trk_slot_].empty()) trk_on_ = false;
        }
    } else if (!c_.reversal) {
        trk_on_ = false;
    }

    // ---- REVERSAL: medir cuando queda libre y si salio ----
    if (trk_on_) {
        if (stunned(me.action) || me.hitstop > 0) trk_stun_ = true;
        // Libre: solo despues de haberlo visto aturdido (el cambio a 41/49 puede llegar un cuadro tarde).
        if (trk_D_ < 0 && trk_t_ > 0 && trk_stun_ && !stunned(me.action) && me.hitstop == 0) {
            trk_D_ = trk_t_;
            learned_[trk_key_] = trk_t_;
            ground_y_ = me.y;
        }
        if (trk_ta_ >= 0 && trk_D_ >= 0 && trk_t_ > trk_ta_) {
            const bool out = kofxi_fd_is_attack_action(me.action) || me.attack_box || (me.action >= 8 && me.action <= 38);
            if (out) {
                result_ = RevResult::Ok;
                late_ = trk_ta_ - (trk_D_ - 1) + 1;  // 1 = primer cuadro libre
                res_action_ = me.action;
                result_ttl_ = 120;
                trk_on_ = false;
                watch_ = 40;
            } else if (trk_t_ > std::max(trk_ta_, trk_D_) + static_cast<int>(kCheck)) {
                result_ = RevResult::Missed;
                result_ttl_ = 120;
                trk_on_ = false;
            }
        }
        if (trk_t_ > 900) trk_on_ = false;
    }
    struct Tick {  // el contador de pasos avanza al salir, pase lo que pase
        bool& on; int& t;
        ~Tick() { if (on) ++t; }
    } tick{trk_on_, trk_t_};

    switch (state_) {
        case RecState::Armed:
            return;
        case RecState::Countdown:
            rec_.push_back(to_rel(in[s], rr));
            if (rec_.size() > kPreMax + 1) rec_.erase(rec_.begin());
            if (--cd_left_ == 0) {
                go_seen_ = true;
                rec_go_ = static_cast<unsigned>(rec_.size());
                state_ = RecState::Recording;
            }
            return;
        case RecState::Recording:
            if (rec_reversal_ && !go_seen_) {
                go_seen_ = true;
                rec_go_ = static_cast<unsigned>(rec_.size());
            }
            rec_.push_back(to_rel(in[s], rr));
            if (rec_.size() >= kMaxFrames) stop_record();
            return;
        case RecState::Playing: {
            const auto& sl = slots[play_slot_].frames;
            if (play_idx_ >= sl.size()) {
                state_ = RecState::Idle;
                rev_play_ = false;
                return;
            }
            override_ = true;
            out_ = to_abs(sl[play_idx_], rr);
            if (++play_idx_ >= sl.size()) {
                if (play_once_) { state_ = RecState::Idle; rev_play_ = false; }
                else start_play(0, false);
            }
            return;
        }
        case RecState::Idle: break;
    }

    // ---- REVERSAL: entregar el movimiento ----
    if (!trk_on_ || trk_ta_ >= 0) return;
    const Slot& sl = slots[trk_slot_];
    if (sl.empty()) {
        trk_on_ = false;
        return;
    }
    const int g = static_cast<int>(std::min<std::size_t>(sl.go, sl.frames.size() - 1));
    const auto play_from = [&](int idx) {
        play_slot_ = trk_slot_;
        play_idx_ = static_cast<unsigned>(idx);
        play_once_ = true;
        rev_play_ = true;
        state_ = RecState::Playing;
        override_ = true;
        out_ = to_abs(sl.frames[play_idx_], rr);
        if (++play_idx_ >= sl.frames.size()) { state_ = RecState::Idle; rev_play_ = false; }
    };
    if (trk_D_ >= 0) {
        // Ya esta libre y no se habia entregado (primera vez, o duro menos de lo aprendido): el movimiento
        // completo desde ahora. Antes, un cuadro en neutro: con GUARD el muneco venia manteniendo atras, y sin
        // soltarlo el primer atras del backdash no cuenta como pulsacion nueva.
        if (!trk_lead_) {
            trk_lead_ = true;
            override_ = true;
            out_ = 0;
            return;
        }
        trk_ta_ = trk_t_ + g;
        play_from(0);
        return;
    }
    if (trk_L_ < 0) return;  // sin aprender: sigue en guardia hasta quedar libre
    // Aprendido: lo que se entrega en un paso lo lee el juego en el siguiente, asi que el ancla va en el paso
    // L-1 (+ajuste) y la parte previa justo antes. Hasta entonces el muneco sigue como estaba (en guardia).
    const int idx = g - ((trk_L_ - 1 + c_.offset) - trk_t_);
    if (idx >= g) {
        trk_ta_ = trk_t_;
        play_from(g);
    } else if (idx >= 0) {
        override_ = true;
        out_ = to_abs(sl.frames[static_cast<std::size_t>(idx)], rr);
    } else if (idx >= -2) {
        // Dos cuadros en neutro antes de la parte previa: suelta la guardia para que la primera pulsacion sea nueva.
        override_ = true;
        out_ = 0;
    }
}
