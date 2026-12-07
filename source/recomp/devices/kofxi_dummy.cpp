// Muneco de practica: ver kofxi_dummy.h.
#include "kofxi_dummy.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <mutex>

std::uint32_t kofxi_match_signature(const unsigned char* ram);

namespace {

constexpr std::uint32_t kSceneFight = 0x0303u;

bool in_hit(unsigned action) { return action >= 296 && action < 400; }
bool in_guard(unsigned action) { return action >= 39 && action <= 53; }
bool actionable(const FdActor& a) {  // neutro o movimiento: puede cubrirse
    return a.action <= 38 && !a.attack_box;
}

}  // namespace

void DummyLogic::configure(const DummyConfig& c) {
    const bool changed = c.sides != c_.sides || c.guard != c_.guard;
    c_ = c;
    if (changed) reset();
}

void DummyLogic::reset() {
    for (auto& s : s_) s = Side{};
    v_ = DummyView{};
}

bool DummyLogic::random_guard() {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return (rng_ >> 7) & 1u;
}

void DummyLogic::step(const FdActor a[2], bool fight, std::uint16_t dirs[2]) {
    dirs[0] = dirs[1] = 0;
    if (!fight || !c_.allowed || !c_.sides) {
        if (!fight) reset();
        v_.cpu_side[0] = v_.cpu_side[1] = false;
        return;
    }
    for (unsigned d = 0; d < 2; ++d) {
        Side& s = s_[d];
        const FdActor& me = a[d];
        const FdActor& op = a[d ^ 1];
        v_.cpu_side[d] = false;
        if (s.gap_ttl && --s.gap_ttl == 0) v_.gap[d] = false;
        if (!((c_.sides >> d) & 1u) || !me.valid || !op.valid) {
            s.prev_hitstop = me.hitstop;
            continue;
        }
        if (me.cpu) {
            v_.cpu_side[d] = true;
            s.prev_hitstop = me.hitstop;
            continue;
        }
        const bool contact = s.prev_hitstop == 0 && me.hitstop > 0;  // le llego un golpe o lo bloqueo
        s.prev_hitstop = me.hitstop;

        // Ataque del rival: golpe en curso, o el rastro de uno sin caja (proyectil que sigue en el aire).
        const bool op_attack = kofxi_fd_is_attack_action(op.action) || op.attack_box;
        if (op_attack) {
            if (op.action != s.opp_action) {  // golpe nuevo (o cancelacion)
                if (s.opp_action && !s.opp_box && s.opp_len >= kShotMin) s.tail = kShotTail;
                s.opp_action = op.action;
                s.opp_box = false;
                s.opp_len = 0;
                s.roll = random_guard();
            }
            ++s.opp_len;
            if (op.attack_box) s.opp_box = true;
        } else if (s.opp_action) {
            if (!s.opp_box && s.opp_len >= kShotMin) s.tail = kShotTail;
            s.opp_action = 0;
            s.opp_box = false;
            s.opp_len = 0;
        }
        if (contact) s.tail = 0;  // el proyectil ya llego
        else if (s.tail && !op_attack) --s.tail;
        const int dx = me.x - op.x;
        const unsigned dist = static_cast<unsigned>(dx < 0 ? -dx : dx);
        const bool threat = (op_attack && (op.attack_box || dist < kNear)) || s.tail > 0;

        // Estado del muneco: golpeado, bloqueando o libre.
        const bool hit = in_hit(me.action);
        const bool guarding = in_guard(me.action);
        if (hit) s.armed = true;
        if (actionable(me) && !threat) {
            if (++s.quiet >= kQuiet) s.armed = false;
        } else {
            s.quiet = 0;
        }

        // Aviso de hueco: bloqueo despues de un golpe sin haberse soltado del todo.
        if (hit) {
            s.combo = true;
            s.free = 0;
        } else if (s.combo) {
            if (me.hitstop == 0) ++s.free;
            if (contact && guarding) {
                if (c_.guard != DummyGuard::Off) {
                    v_.gap[d] = true;
                    v_.gap_frames[d] = s.free;
                    s.gap_ttl = kGapShow;
                }
                s.combo = false;
            } else if (s.free > kComboWindow) {
                s.combo = false;
            }
        }

        bool guard = false;
        switch (c_.guard) {
            case DummyGuard::Off: break;
            case DummyGuard::Always: guard = threat; break;
            case DummyGuard::AfterFirst: guard = threat && s.armed; break;
            case DummyGuard::Random: guard = threat && s.roll; break;
        }
        std::uint16_t out = 0;
        // Atras = alejarse del rival (en cruce cuenta la posicion, no hacia donde mira); adelante, acercarse.
        const bool rival_right = dx < 0 || (dx == 0 && me.facing == 2);
        const std::uint16_t back = rival_right ? kDummyLeft : kDummyRight;
        const std::uint16_t fwd = rival_right ? kDummyRight : kDummyLeft;
        if (guard) {
            out = back;
            if (c_.crouch_guard) out |= kDummyDown;
        } else if (c_.stance == 1) {
            out = kDummyDown;
        } else if (c_.stance == 2) {
            out = kDummyUp;
        } else if (c_.stance == 3) {
            out = kDummyUp | fwd;
        } else if (c_.stance == 4) {
            out = kDummyUp | back;
        }
        dirs[d] = out;
    }
}

// ---------------------------------------------------------------- juego

namespace {
std::mutex g_m;
DummyLogic g_logic;
DummyConfig g_cfg;
DummyView g_view;
std::uint16_t g_dirs[2] = {0, 0};
bool g_on[2] = {false, false};
bool g_swap = false;
DummyRec g_rec;
RecConfig g_rec_cfg;
std::string g_rec_dir;
// JOIN P2: cuadros desde que se pidio (0 = nada). Moneda 6 cuadros, pausa, START 6 cuadros.
unsigned g_join = 0;
constexpr unsigned kJoinCoin = 1, kJoinCoinEnd = 7, kJoinStart = 40, kJoinStartEnd = 46, kJoinEnd = 60;
constexpr std::uint16_t kDcStart = 1u << 3, kDcCoin = 1u << 11;
}  // namespace

std::uint16_t kofxi_dummy_join_bits(unsigned step) {
    if (step >= kJoinCoin && step < kJoinCoinEnd) return kDcCoin;
    if (step >= kJoinStart && step < kJoinStartEnd) return kDcStart;
    return 0;
}

void kofxi_dummy_join_p2() {
    std::lock_guard<std::mutex> lk(g_m);
    g_join = 1;
}

bool kofxi_dummy_swap() {
    std::lock_guard<std::mutex> lk(g_m);
    return g_swap || g_rec.wants_swap();
}

namespace {
constexpr std::uint32_t kRecMagic = 0x4352584Bu;  // "KXRC"
std::string slot_path(unsigned i) { return g_rec_dir + "/slot" + std::to_string(i + 1) + ".krec"; }
void save_slots() {
    if (g_rec_dir.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(g_rec_dir, ec);
    for (unsigned i = 0; i < DummyRec::kSlots; ++i) {
        const auto& sl = g_rec.slots[i];
        if (sl.empty()) {
            std::filesystem::remove(slot_path(i), ec);
            continue;
        }
        std::FILE* f = std::fopen(slot_path(i).c_str(), "wb");
        if (!f) continue;
        // v2: magia, version, cuadros, tipo (0 NORMAL, 1 REVERSAL), indice de GO.
        const std::uint32_t head[5] = {kRecMagic, 2u, static_cast<std::uint32_t>(sl.frames.size()),
                                       sl.reversal ? 1u : 0u, sl.go};
        std::fwrite(head, sizeof head, 1, f);
        std::fwrite(sl.frames.data(), sizeof(std::uint16_t), sl.frames.size(), f);
        std::fclose(f);
    }
}
}  // namespace

void kofxi_dummy_rec_dir(const std::string& dir) {
    std::lock_guard<std::mutex> lk(g_m);
    g_rec_dir = dir;
    for (unsigned i = 0; i < DummyRec::kSlots; ++i) {
        auto& sl = g_rec.slots[i];
        sl.clear();
        std::FILE* f = std::fopen(slot_path(i).c_str(), "rb");
        if (!f) continue;
        std::uint32_t head[3] = {0, 0, 0};
        if (std::fread(head, sizeof head, 1, f) == 1 && head[0] == kRecMagic && (head[1] == 1u || head[1] == 2u) &&
            head[2] <= DummyRec::kMaxFrames) {
            std::uint32_t extra[2] = {0, 0};
            const bool ok = head[1] == 1u || std::fread(extra, sizeof extra, 1, f) == 1;
            sl.frames.resize(head[2]);
            if (!ok || std::fread(sl.frames.data(), sizeof(std::uint16_t), head[2], f) != head[2]) {
                sl.clear();
            } else {
                sl.reversal = head[1] == 2u && extra[0] == 1u;
                sl.go = head[1] == 2u ? std::min<std::uint32_t>(extra[1], head[2] ? head[2] - 1 : 0)
                                      : DummyRec::first_button(sl.frames);
            }
        }
        std::fclose(f);
    }
}

void kofxi_dummy_rec_configure(const RecConfig& c) {
    std::lock_guard<std::mutex> lk(g_m);
    g_rec_cfg = c;
}

void kofxi_dummy_hotkey(const unsigned char* ram, bool pressed) {
    std::lock_guard<std::mutex> lk(g_m);
    RecConfig rc = g_rec_cfg;
    rc.allowed = rc.allowed && ram != nullptr;
    g_rec.configure(rc);
    const bool fight = ram && (kofxi_match_signature(ram) & 0xFFFFu) == kSceneFight;
    g_rec.hotkey(pressed, fight);
    if (g_rec.dirty) {
        g_rec.dirty = false;
        save_slots();
    }
}

void kofxi_dummy_after_load() {
    std::lock_guard<std::mutex> lk(g_m);
    g_rec.after_load();
    g_logic.reset();
    g_dirs[0] = g_dirs[1] = 0;
}

void kofxi_dummy_rec_cmd(RecCmd cmd) {
    std::lock_guard<std::mutex> lk(g_m);
    switch (cmd) {
        case RecCmd::Record: g_rec.cmd_record(); break;
        case RecCmd::Play: g_rec.cmd_play(); break;
        case RecCmd::Stop: g_rec.cmd_stop(); break;
        case RecCmd::Clear: g_rec.cmd_clear(); break;
    }
    if (g_rec.dirty) {
        g_rec.dirty = false;
        save_slots();
    }
}

std::array<unsigned, DummyRec::kSlots> kofxi_dummy_rec_lengths() {
    std::lock_guard<std::mutex> lk(g_m);
    std::array<unsigned, DummyRec::kSlots> n{};
    for (unsigned i = 0; i < DummyRec::kSlots; ++i) n[i] = static_cast<unsigned>(g_rec.slots[i].frames.size());
    return n;
}

std::array<bool, DummyRec::kSlots> kofxi_dummy_rec_types() {
    std::lock_guard<std::mutex> lk(g_m);
    std::array<bool, DummyRec::kSlots> t{};
    for (unsigned i = 0; i < DummyRec::kSlots; ++i) t[i] = g_rec.slots[i].reversal;
    return t;
}

void kofxi_dummy_configure(const DummyConfig& c) {
    std::lock_guard<std::mutex> lk(g_m);
    g_cfg = c;
}

void kofxi_dummy_frame(const unsigned char* ram, std::uint16_t p1_in, std::uint16_t p2_in) {
    std::lock_guard<std::mutex> lk(g_m);
    {
        // Grabacion y reproduccion (independiente de DUMMY: puede grabar aunque el muneco no bloquee).
        RecConfig rc = g_rec_cfg;
        rc.allowed = rc.allowed && ram != nullptr;
        g_rec.configure(rc);
        const bool fight = ram && (kofxi_match_signature(ram) & 0xFFFFu) == kSceneFight;
        FdActor ra[2];
        if (ram) {
            ra[0] = kofxi_fd_read_actor(ram, 0);
            ra[1] = kofxi_fd_read_actor(ram, 1);
        }
        const std::uint16_t in[2] = {static_cast<std::uint16_t>(~p1_in), static_cast<std::uint16_t>(~p2_in)};
        g_rec.step(ra, fight, in);
        if (g_rec.dirty) {
            g_rec.dirty = false;
            save_slots();
        }
    }
    g_logic.configure(g_cfg);
    g_on[0] = ram && g_cfg.allowed && (g_cfg.sides & 1u);
    g_on[1] = ram && g_cfg.allowed && (g_cfg.sides & 2u);
    g_swap = ram && g_cfg.allowed && g_cfg.swap;
    if (g_join) {  // avanza solo sin red ni repeticion; si no, se cancela
        g_join = (ram && g_cfg.allowed && g_join < kJoinEnd) ? g_join + 1 : 0;
    }
    if (!ram || (!g_on[0] && !g_on[1])) {
        g_dirs[0] = g_dirs[1] = 0;
        g_logic.reset();
        g_view = DummyView{};
    } else {
        const bool fight = (kofxi_match_signature(ram) & 0xFFFFu) == kSceneFight;
        FdActor a[2] = {kofxi_fd_read_actor(ram, 0), kofxi_fd_read_actor(ram, 1)};
        g_logic.step(a, fight, g_dirs);
        g_view = g_logic.view();
    }
    g_view.rec = g_rec.state();
    g_view.rec_frames = g_rec.rec_frames();
    g_view.rec_slot = g_rec.state() == RecState::Playing ? g_rec.play_slot() : g_rec_cfg.slot;
    g_view.rec_side = g_rec.side();
    g_view.rec_reversal = g_rec.recording_reversal();
    g_view.countdown = g_rec.countdown_left();
    g_view.since_go = g_rec.since_go();
    g_view.rev = g_rec.rev_result();
    g_view.rev_late = g_rec.rev_late();
    g_view.rev_action = g_rec.rev_action();
}

std::uint16_t kofxi_dummy_apply(unsigned side, std::uint16_t buttons) {
    if (side > 1) return buttons;
    std::lock_guard<std::mutex> lk(g_m);
    if (side == 1 && g_join) buttons = static_cast<std::uint16_t>(buttons & ~kofxi_dummy_join_bits(g_join));
    if (g_rec.overriding() && side == g_rec.side()) return static_cast<std::uint16_t>(~g_rec.output());
    if (!g_on[side]) return buttons;
    const std::uint16_t held = static_cast<std::uint16_t>(~buttons);
    if (held & kDummyDirs) return buttons;  // el jugador manda
    return static_cast<std::uint16_t>(buttons & ~g_dirs[side]);
}

DummyView kofxi_dummy_view() {
    std::lock_guard<std::mutex> lk(g_m);
    return g_view;
}
