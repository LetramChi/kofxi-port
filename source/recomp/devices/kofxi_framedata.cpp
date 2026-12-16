// Registro de cuadros: ver kofxi_framedata.h.
//
// Datos del juego usados (investigacion en docs/research/runtime/):
//   tabla de objetos          0x8C217FD0, 12 punteros (versus.cpp, active_object)
//   descriptor del objeto     +0xDC: bit 0x100 jugador / 0x200 CPU, lado = bits 0..1, miembro = bits 4..5
//   miembro activo del equipo equipo + 0x53 (equipo = 0x8C27CB54 + lado * 0x1F8)
//   accion actual / anterior  +0xEC / +0xEE (u16)
//   cuadro de animacion       +0x2A4 (10 bits), temporizador de estado +0x29C
//   cajas                     7 x 10 bytes desde +0x314, box_id en el byte 4 (P1+0x318, watchpoint)
//   cajas vivas               +0x39E bits 0..5; la septima con +0x283 bit 4
//   pausa por impacto         +0x57D, cuenta regresiva por personaje (registro del 5-dic-2026, prueba 2)
//   categoria de cada caja    tabla del motor en 0x8C12C114 (256 bytes, indice = box_id); las
//                             categorias 8, 9, 10 y 15..18 pueden iniciar un contacto
//                             (attack-box-active-frames-2026-10-20.md)
//   acciones                  universal-actions-headless-2026-11-12.md y la sesion del 5-dic-2026:
//                             0..7 neutro, 8..38 saltos, carrera, dash y rodada (27/28), 39..53 guardia,
//                             88..292 golpes (menos 256/263 inicio de ronda y 270 burla), 296..399
//                             reacciones a golpe
// Las fases son una primera aproximacion: el CSV guarda los datos crudos para corregirlas.
#include "kofxi_framedata.h"

#include <chrono>
#include <cstring>
#include <mutex>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <system_error>

std::uint32_t kofxi_match_signature(const unsigned char* ram);
const char* kofxi_char_name(unsigned id);

namespace {

constexpr std::uint32_t kObjTable = 0x217FD0u;
constexpr std::uint32_t kTeam = 0x27CB54u, kStride = 0x1F8u, kPoint = 0x53u;
constexpr std::uint32_t kBoxCategory = 0x12C114u;
constexpr std::uint32_t kSceneFight = 0x0303u;
constexpr std::uint32_t kRamMask = 0xFFFFFFu;
constexpr unsigned kWaitMax = 180;  // cuadros que se espera a que los dos queden libres

unsigned r8(const unsigned char* ram, std::uint32_t at) { return ram[at & kRamMask]; }
unsigned r16(const unsigned char* ram, std::uint32_t at) { return r8(ram, at) | (r8(ram, at + 1) << 8); }
std::uint32_t r32(const unsigned char* ram, std::uint32_t at) {
    return static_cast<std::uint32_t>(r16(ram, at)) | (static_cast<std::uint32_t>(r16(ram, at + 2)) << 16);
}
bool pointer(std::uint32_t p, std::uint32_t size) { return p >= 0x8C000000u && p <= 0x8D000000u - size; }

bool offensive_category(unsigned c) { return c == 8 || c == 9 || c == 10 || (c >= 15 && c <= 18); }

// 0.9.15: proyectiles. El creador de proyectiles (0x8C0B13FC, docs/research/runtime/f4-projectile-allocation-body-
// 2026-10-10.md) anota cada uno en 8 plazas por lado: equipo + 0x100 + plaza * 4 (0x8C27CC54 + lado * 0x1F8) guarda la
// tarea de control y su +16 el objeto, de 0x60C bytes y con la misma disposicion que un personaje (cajas en +0x314,
// vivas en +0x39E, posicion en +0/+2, orientacion en +0x8C). Una plaza libre queda en 0.
constexpr std::uint32_t kProjectileSlots = 0x100u;
std::uint32_t projectile_object(const unsigned char* ram, unsigned side, unsigned slot) {
    const std::uint32_t ctl = r32(ram, kTeam + side * kStride + kProjectileSlots + slot * 4u);
    if (!pointer(ctl, 0x20)) return 0;
    const std::uint32_t obj = r32(ram, (ctl & kRamMask) + 16u);
    return pointer(obj, 0x60C) ? obj : 0;
}
// Si una caja viva del objeto puede golpear.
bool object_attacks(const unsigned char* ram, std::uint32_t off) {
    const unsigned live = r8(ram, off + 0x39E) & 0x3Fu;
    for (unsigned b = 0; b < 6; ++b)
        if (((live >> b) & 1u) && b != 4 && offensive_category(r8(ram, kBoxCategory + r8(ram, off + 0x314 + b * 10 + 4))))
            return true;
    return false;
}

}  // namespace

// ---------------------------------------------------------------- lectura y clasificacion

FdActor kofxi_fd_read_actor(const unsigned char* ram, unsigned side) {
    FdActor a;
    if (!ram || side > 1) return a;
    const unsigned point = r8(ram, kTeam + side * kStride + kPoint);
    for (unsigned i = 0; i < 12; ++i) {
        const std::uint32_t p = r32(ram, kObjTable + 4 * i);
        if (!pointer(p, 0x600)) continue;
        const std::uint32_t off = p & kRamMask;
        const std::uint32_t desc = r32(ram, off + 0xDC);
        if (!(desc & 0x300u) || (desc & 3u) != side || ((desc >> 4) & 3u) != point) continue;
        a.valid = true;
        a.object = p;
        a.cpu = (desc & 0x200u) != 0;
        a.char_id = r8(ram, off + 0xEA);
        a.action = r16(ram, off + 0xEC);
        a.prev_action = r16(ram, off + 0xEE);
        a.anim = r16(ram, off + 0x2A4) & 0x3FFu;
        a.timer = r16(ram, off + 0x29C);
        a.mask = (r8(ram, off + 0x39E) & 0x3Fu) | (((r8(ram, off + 0x283) >> 4) & 1u) << 6);
        a.contact = r8(ram, off + 0x2B0);
        a.stun_timer = r16(ram, off + 0x582);
        a.hitstop = r8(ram, off + 0x57D);
        a.x = static_cast<std::int16_t>(r16(ram, off));
        a.y = static_cast<std::int16_t>(r16(ram, off + 2));
        a.facing = r8(ram, off + 0x8C);
        a.collision_off = (r8(ram, off + 0x283) & 0x10u) != 0;
        for (unsigned b = 0; b < 7; ++b) {
            const std::uint32_t bo = off + 0x314 + b * 10;
            a.box_x[b] = static_cast<std::int16_t>(r16(ram, bo));
            a.box_y[b] = static_cast<std::int16_t>(r16(ram, bo + 2));
            a.box_w[b] = r8(ram, bo + 7);
            a.box_h[b] = r8(ram, bo + 8);
            a.box_id[b] = r8(ram, off + 0x314 + b * 10 + 4);
            a.box_cat[b] = r8(ram, kBoxCategory + a.box_id[b]);
            if (((a.mask >> b) & 1u) && offensive_category(a.box_cat[b])) a.attack_box = true;
        }
        // 0.9.15 (como el port PS2): un proyectil suyo con caja de ataque viva cuenta como su ataque (antes el
        // medidor mostraba el golpe sin caja de ataque en cada proyectil).
        if (!a.attack_box)
            for (unsigned slot = 0; slot < 8 && !a.attack_box; ++slot)
                if (const std::uint32_t obj = projectile_object(ram, side, slot); obj && object_attacks(ram, obj & kRamMask))
                    a.attack_box = a.projectile = true;
        if (point < 3) {
            const unsigned hp = r16(ram, kTeam + side * kStride + 0x150 + point * 0x20 + 4);
            a.health = hp <= 127u ? hp : 0u;
        }
        break;
    }
    return a;
}

// Rangos corregidos con la sesion del 5-dic-2026 (6 personajes contra la CPU): 27/28 son la rodada (sin
// caja de ataque, 28 cuadros), 39..53 llevan cajas de guardia (categoria 6), 256/263 aparecen en los dos
// lados al empezar la ronda y 293..295 no son golpes.
bool kofxi_fd_is_round_pose(unsigned action) { return action == 256 || action == 263 || action == 270; }

bool kofxi_fd_is_attack_action(unsigned action) {
    return action >= 88 && action <= 292 && action != 256 && action != 263 && action != 270;
}

FdPhase kofxi_fd_classify(const FdActor& a, bool had_active) {
    if (!a.valid) return FdPhase::None;
    const unsigned act = a.action;
    // 0.9.15 (como el port PS2): presentacion y victoria del round sin fase; el medidor no arranca con ellas.
    if (kofxi_fd_is_round_pose(act)) return FdPhase::None;
    if (kofxi_fd_is_attack_action(act)) {
        if (a.attack_box) return FdPhase::Active;
        return had_active ? FdPhase::Recovery : FdPhase::Startup;
    }
    // Un proyectil que vuela mientras su dueno ya se mueve libre no es del dueno.
    if (a.attack_box && !a.projectile) return FdPhase::Active;  // una accion fuera de la lista con caja de ataque
    if (act <= 7) return FdPhase::Free;
    if (act >= 8 && act <= 38) return FdPhase::Move;
    if (act >= 39 && act <= 53) return FdPhase::Guard;
    if (act >= 296 && act < 400) return FdPhase::Hit;
    return FdPhase::Other;
}

// ---------------------------------------------------------------- seguimiento de golpes

std::string FdMoveReport::text() const {
    char buf[96];
    std::string s = "P" + std::to_string(side + 1) + " ";
    const char* name = kofxi_char_name(char_id);
    s += (name && *name) ? name : ("personaje " + std::to_string(char_id));
    // Arranque con la convencion de KOF (wiki.hardedge.org, dreamcancel): el cuadro del primer activo.
    s += "  accion " + std::to_string(action) + ": arranque ";
    if (!active.empty()) {
        s += std::to_string(startup + 1) + "  activo ";
        for (std::size_t i = 0; i < active.size(); ++i) {
            if (i) s += "(" + std::to_string(gaps[i - 1]) + ")";
            s += std::to_string(active[i]);
        }
    } else {
        s += "-  sin caja de ataque (" + std::to_string(startup) + " cuadros)";
    }
    unsigned total = startup + recovery;
    for (unsigned v : active) total += v;
    for (unsigned v : gaps) total += v;
    s += "  recuperacion " + std::to_string(recovery) + "  total " + std::to_string(total);
    if (pause) s += "  (pausa " + std::to_string(pause) + ")";
    if (cancelled) s += "  (cancelado)";
    if (result == 'H') s += "  | golpe, rival aturdido " + std::to_string(stun);
    else if (result == 'G') s += "  | bloqueo, rival aturdido " + std::to_string(stun);
    else s += "  | al aire";
    if (has_adv) {
        std::snprintf(buf, sizeof buf, "  ventaja %+d", adv);
        s += buf;
    } else if (result != '-') {
        s += "  ventaja --";
    }
    return s;
}

void FdTracker::reset() {
    mv_[0] = Move{};
    mv_[1] = Move{};
    prev_hitstop_[0] = prev_hitstop_[1] = 0;
    fz_[0] = fz_[1] = false;
}

// ---------------------------------------------------------------- visor de cajas

FdBoxView kofxi_fd_boxes(const FdActor a[2], int cam_x, int cam_y) {
    FdBoxView v;
    v.visible = true;
    for (unsigned s = 0; s < 2; ++s) {
        const FdActor& p = a[s];
        if (!p.valid) continue;
        const int f = p.facing == 0 ? -1 : 1;
        const int ox = p.x - cam_x, oy = p.y - cam_y;
        v.pivot[s] = true;
        v.pivot_x[s] = static_cast<short>(ox);
        v.pivot_y[s] = static_cast<short>(oy);
        for (unsigned b = 0; b < 7; ++b) {
            FdBoxKind kind;
            if (b == 6) {
                if (p.collision_off) continue;  // como el visor de PCSX2: el bit 4 apaga la caja de empuje
                kind = FdBoxKind::Push;
            } else {
                if (!((p.mask >> b) & 1u)) continue;
                const unsigned c = p.box_cat[b];
                if (b == 4) kind = FdBoxKind::Throw;  // la caja 4 es siempre la de agarre
                else if (offensive_category(c)) kind = FdBoxKind::Attack;
                else if (c == 6) kind = FdBoxKind::Guard;  // guardia por cercania (box_id 0x1C-0x1E)
                else kind = FdBoxKind::Hurt;
            }
            if (p.box_w[b] == 0 && p.box_h[b] == 0) continue;
            const int cx = ox + p.box_x[b] * 2 * f, cy = oy - p.box_y[b] * 2;
            const int hw = static_cast<int>(p.box_w[b]) * 2, hh = static_cast<int>(p.box_h[b]) * 2;
            FdBox& out = v.box[s][v.count[s]++];
            out.x0 = static_cast<short>(cx - hw);
            out.x1 = static_cast<short>(cx + hw);
            out.y0 = static_cast<short>(cy - hh);
            out.y1 = static_cast<short>(cy + hh);
            out.kind = kind;
        }
    }
    return v;
}

void kofxi_fd_object_boxes(const unsigned char* ram, int cam_x, int cam_y, FdBoxView& v) {
    if (!ram) return;
    for (unsigned side = 0; side < 2; ++side)
        for (unsigned slot = 0; slot < 8; ++slot) {
            const std::uint32_t obj = projectile_object(ram, side, slot);
            if (!obj) continue;
            const std::uint32_t off = obj & kRamMask;
            const unsigned live = r8(ram, off + 0x39E) & 0x3Fu;
            if (!live) continue;
            const unsigned flags = r8(ram, off + 0x8C);
            const int fx = (flags & 2u) ? 1 : -1, fy = (flags & 1u) ? 1 : -1;  // como un personaje: 2 mira a la derecha
            const int ox = static_cast<std::int16_t>(r16(ram, off)) - cam_x;
            const int oy = static_cast<std::int16_t>(r16(ram, off + 2)) - cam_y;
            bool drew = false;
            for (unsigned b = 0; b < 6 && v.more < kFdMoreBoxes; ++b) {
                if (!((live >> b) & 1u)) continue;
                const std::uint32_t bo = off + 0x314 + b * 10;
                const unsigned w = r8(ram, bo + 7), h = r8(ram, bo + 8);
                if (w == 0 && h == 0) continue;
                const unsigned c = r8(ram, kBoxCategory + r8(ram, bo + 4));
                const FdBoxKind kind = b == 4 ? FdBoxKind::Throw
                                       : offensive_category(c) ? FdBoxKind::Attack
                                       : c == 6 ? FdBoxKind::Guard : FdBoxKind::Hurt;
                const int cx = ox + static_cast<std::int16_t>(r16(ram, bo)) * 2 * fx;
                const int cy = oy + static_cast<std::int16_t>(r16(ram, bo + 2)) * 2 * fy;
                FdBox& out = v.more_box[v.more++];
                out.x0 = static_cast<short>(cx - static_cast<int>(w) * 2);
                out.x1 = static_cast<short>(cx + static_cast<int>(w) * 2);
                out.y0 = static_cast<short>(cy - static_cast<int>(h) * 2);
                out.y1 = static_cast<short>(cy + static_cast<int>(h) * 2);
                out.kind = kind;
                drew = true;
            }
            if (drew && v.more_pivots < kFdMorePivots) {
                v.more_px[v.more_pivots] = static_cast<short>(ox);
                v.more_py[v.more_pivots++] = static_cast<short>(oy);
            }
        }
}

// ---------------------------------------------------------------- medidor en pantalla

void FdMeter::step(const FdPhase ph[2], const bool frozen[2], const std::vector<FdMoveReport>& closed) {
    v_.visible = true;
    for (const FdMoveReport& r : closed) {
        const unsigned s = r.side;
        v_.has_move[s] = true;
        v_.startup[s] = r.active.empty() ? 0u : r.startup + 1;
        v_.active[s] = 0;
        for (unsigned a : r.active) v_.active[s] += a;
        v_.recovery[s] = r.recovery;
        v_.result[s] = r.result;
        v_.has_adv[s] = r.has_adv;
        v_.adv[s] = r.adv;
    }
    const auto busy_side = [](FdPhase p) { return p != FdPhase::Free && p != FdPhase::None; };
    const bool busy = busy_side(ph[0]) || busy_side(ph[1]);
    if (!recording_) {
        if (!busy) return;
        recording_ = true;
        idle_ = 0;
        v_.count = 0;
        for (unsigned s = 0; s < 2; ++s) {
            // Lo del golpe anterior se borra; los golpes de esta secuencia llegan al cerrarse.
            bool keep = false;
            for (const FdMoveReport& r : closed) keep = keep || r.side == s;
            if (!keep) v_.has_move[s] = false;
        }
    }
    if (frozen[0] && frozen[1]) return;  // los dos congelados: el medidor no avanza
    if (v_.count == kFdMeterCells) {      // lleno: corre hacia la izquierda
        for (unsigned s = 0; s < 2; ++s) std::memmove(v_.cell[s], v_.cell[s] + 1, kFdMeterCells - 1);
        --v_.count;
    }
    for (unsigned s = 0; s < 2; ++s) {
        char c = static_cast<char>(ph[s]);
        if (frozen[s] && c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        v_.cell[s][v_.count] = c;
    }
    ++v_.count;
    if (busy) {
        idle_ = 0;
    } else if (++idle_ >= kFdMeterIdle) {
        recording_ = false;
        v_.count = v_.count > idle_ ? v_.count - idle_ : 0;  // sin la cola en neutro
    }
}

void FdTracker::close(unsigned side, std::vector<FdMoveReport>& out) {
    Move& m = mv_[side];
    if (m.atk_free && m.def_free) {
        m.r.has_adv = true;
        m.r.adv = static_cast<int>(m.def_free_at) - static_cast<int>(m.atk_free_at);
        // Al salir del bloqueo hay un cuadro en que solo se puede bloquear (wiki.hardedge.org, KOF XI
        // Advanced System Mechanics): no cuenta como libre. Con eso la ventaja en bloqueo es la de golpe - 1,
        // como en todas las tablas de la wiki.
        if (m.r.result == 'G') --m.r.adv;
    }
    out.push_back(m.r);
    const unsigned t = m.t;
    m = Move{};
    m.t = t;
}

std::vector<FdMoveReport> FdTracker::step(const FdActor a[2], const FdPhase ph[2]) {
    std::vector<FdMoveReport> out;
    bool fz[2], hs_start[2];
    for (unsigned side = 0; side < 2; ++side) {
        fz[side] = frozen(prev_hitstop_[side], a[side].hitstop);
        hs_start[side] = prev_hitstop_[side] == 0 && a[side].hitstop > 0;  // empieza una pausa: hubo contacto
        prev_hitstop_[side] = a[side].hitstop;
        fz_[side] = fz[side];
    }
    for (unsigned side = 0; side < 2; ++side) {
        Move& m = mv_[side];
        ++m.t;
        const FdPhase p = ph[side], d = ph[1 - side];
        const bool atk_frozen = fz[side], def_frozen = fz[1 - side];
        const bool attacking = p == FdPhase::Startup || p == FdPhase::Active || p == FdPhase::Recovery;
        const bool def_stun = d == FdPhase::Hit || d == FdPhase::Guard;

        if (attacking) {
            // Un golpe nuevo: no habia ninguno, o cambio la accion despues de tener caja de ataque y
            // vuelve a empezar sin caja (cancelacion o golpe siguiente de un combo).
            const bool fresh = !m.open || (m.seen_active && a[side].action != m.r.action && p != FdPhase::Active);
            if (fresh) {
                if (m.open) {
                    // Cerrar el anterior en el punto de la cancelacion.
                    if (m.in_active) m.r.active.push_back(m.run);
                    else if (m.seen_active) m.r.recovery = m.run;
                    else m.r.startup = m.run;
                    m.r.cancelled = true;
                    close(side, out);
                } else if (m.waiting) {
                    close(side, out);  // golpe siguiente antes de que el rival quede libre: sin ventaja
                }
                m.open = true;
                m.r = FdMoveReport{};
                m.r.side = side;
                m.r.char_id = a[side].char_id;
                m.r.action = a[side].action;
            }
            // Contacto: empieza la pausa por impacto del rival. Sirve tambien en combos, cuando el rival ya
            // estaba aturdido por el golpe anterior (su reaccion no cambia, pero la pausa vuelve a empezar).
            // Sin pausa (datos viejos) se usa la entrada a la reaccion mientras la caja esta viva.
            const bool contact = hs_start[1 - side] ||
                                 (a[1 - side].hitstop == 0 && p == FdPhase::Active && def_stun && m.r.result == '-');
            if (contact) {
                if (m.r.result == '-') m.r.result = d == FdPhase::Guard ? 'G' : 'H';
                m.def_done = false;  // un golpe de varios impactos vuelve a aturdir
            }
            // Aturdimiento del rival desde el contacto. Contacto: el rival entra en reaccion a golpe, o esta en guardia mientras la caja de ataque esta
            // viva. La guardia por cercania de KOF (se pone en guardia ante el arranque) no cuenta.
            if (m.r.result == '-') {
                // sin contacto todavia
            } else if (def_stun && !m.def_done) {
                if (!def_frozen) ++m.r.stun;
            } else if (m.r.result != '-' && !m.def_done) {
                // El rival salio del aturdimiento mientras el atacante sigue en su golpe.
                m.def_done = true;
                m.def_free = d == FdPhase::Free || d == FdPhase::Move;
                m.def_free_at = m.t;
            }
            if (atk_frozen) {  // congelado: no cuenta para arranque, activo ni recuperacion
                ++m.r.pause;
                continue;
            }
            if (p == FdPhase::Active) {
                if (!m.in_active) {
                    if (!m.seen_active) m.r.startup = m.run;
                    else m.r.gaps.push_back(m.run);
                    m.run = 0;
                    m.in_active = true;
                    m.seen_active = true;
                }
            } else if (m.in_active) {
                m.r.active.push_back(m.run);
                m.run = 0;
                m.in_active = false;
            }
            ++m.run;
            continue;
        }

        if (m.open) {  // termino el golpe
            if (m.in_active) m.r.active.push_back(m.run);
            else if (m.seen_active) m.r.recovery = m.run;
            else m.r.startup = m.run;
            m.open = false;
            m.in_active = false;
            m.run = 0;
            if (m.r.result == '-') {
                close(side, out);  // al aire: no hay ventaja que medir
                continue;
            }
            m.waiting = true;
            m.wait = 0;
            m.atk_free = p == FdPhase::Free || p == FdPhase::Move;
            m.atk_free_at = m.t;
            if (m.def_done) {  // el rival ya habia salido antes
                close(side, out);
                continue;
            }
            if (!def_stun) {  // el rival sale en este mismo cuadro
                m.def_free = d == FdPhase::Free || d == FdPhase::Move;
                m.def_free_at = m.t;
                close(side, out);
                continue;
            }
        }
        if (m.waiting) {
            if (!m.atk_free && (p == FdPhase::Free || p == FdPhase::Move)) {
                m.atk_free = true;
                m.atk_free_at = m.t;
            }
            if (def_stun) {
                if (!def_frozen) ++m.r.stun;
            } else {
                m.def_free = d == FdPhase::Free || d == FdPhase::Move;
                m.def_free_at = m.t;
                close(side, out);
                continue;
            }
            if (++m.wait > kWaitMax) close(side, out);
        }
    }
    return out;
}

// ---------------------------------------------------------------- archivos

namespace {

// Volcado crudo por cuadro (actores-*.bin), para buscar campos que el CSV no tiene (la pausa por impacto):
//   cabecera "KXFD", u32 version (2), u32 largo de cada registro
//   registro: u32 cuadro, u32 objeto P1, u32 objeto P2, 0x600 bytes de cada objeto (0 si no hay),
//             0x3F0 bytes de los dos equipos (0x8C27CB54) y 0x254 bytes de antes de los equipos
//             (0x8C27C900..0x8C27CB53: la camara del visor de cajas esta ahi, 0x8C27CAA8)
constexpr std::uint32_t kDumpObj = 0x600u, kDumpTeams = 2 * kStride;
constexpr std::uint32_t kDumpPre = 0x27C900u, kDumpPreLen = kTeam - kDumpPre;
constexpr std::uint32_t kDumpRecord = 12 + 2 * kDumpObj + kDumpTeams + kDumpPreLen;

struct Log {
    bool enabled = false;
    std::string dir;
    std::FILE* csv = nullptr;
    std::FILE* sum = nullptr;
    std::FILE* bin = nullptr;
    bool in_fight = false;
    unsigned lines = 0;
    FdTracker tracker;
} L;

std::string stamp() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &now);
#else
    localtime_r(&now, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%d-%H%M%S", &tm);
    return buf;
}

void open_files() {
    std::error_code ec;
    std::filesystem::create_directories(L.dir, ec);
    const std::string st = stamp();
    L.csv = std::fopen((L.dir + "/cuadros-" + st + ".csv").c_str(), "w");
    L.sum = std::fopen((L.dir + "/resumen-" + st + ".txt").c_str(), "w");
    L.bin = std::fopen((L.dir + "/actores-" + st + ".bin").c_str(), "wb");
    if (L.bin) {
        const std::uint32_t head[3] = {0x4446584Bu, 2u, kDumpRecord};  // "KXFD"
        std::fwrite(head, sizeof head, 1, L.bin);
    }
    if (L.csv) {
        std::fputs("cuadro", L.csv);
        for (int s = 1; s <= 2; ++s)
            std::fprintf(L.csv,
                         ",p%d_fase,p%d_pj,p%d_accion,p%d_anterior,p%d_anim,p%d_timer,p%d_cajas,p%d_ids,"
                         "p%d_contacto,p%d_t582,p%d_x,p%d_y,p%d_vida,p%d_botones,p%d_pausa",
                         s, s, s, s, s, s, s, s, s, s, s, s, s, s, s);
        std::fputs(",camara_x,camara_y", L.csv);
        std::fputc('\n', L.csv);
    }
    if (L.sum)
        std::fputs("Resumen de golpes (registro de cuadros). Arranque = cuadro del primer activo (como en KOF).\n"
                   "Ventaja: + el atacante actua antes, - el rival actua antes.\n\n",
                   L.sum);
    std::fprintf(stderr, "registro de cuadros: %s/cuadros-%s.csv\n", L.dir.c_str(), st.c_str());
}

void write_side(const FdActor& a, FdPhase p, std::uint16_t held) {
    std::fprintf(L.csv, ",%c,%u,%u,%u,%u,%u,%02X,", static_cast<char>(p), a.char_id, a.action, a.prev_action,
                 a.anim, a.timer, a.mask);
    bool first = true;
    for (unsigned b = 0; b < 7; ++b) {  // solo las cajas vivas: id:categoria
        if (!((a.mask >> b) & 1u)) continue;
        std::fprintf(L.csv, "%s%u=%02X:%u", first ? "" : " ", b, a.box_id[b], a.box_cat[b]);
        first = false;
    }
    std::fprintf(L.csv, ",%u,%u,%d,%d,%u,%04X,%u", a.contact, a.stun_timer, a.x, a.y, a.health, held, a.hitstop);
}

}  // namespace

namespace {
std::mutex g_meter_m;
bool g_meter_on = false;
bool g_hitbox_on = false;
bool g_hitbox_sync = true;   // 0.9.15: las cajas del cuadro anterior (el que se ve)
FdBoxView g_hitbox_before;   // las leidas en el cuadro anterior
FdBoxView g_hitbox_view;
FdMeter g_meter;
FdMeterView g_meter_view;  // copia publicada para el dibujo
// 0.9.16: vblank del ultimo punto de cuadro. Mientras el juego carga (pantalla NEXT STAGE, reinicio) no pasa por
// el punto de cuadro y lo publicado quedaria congelado en pantalla; el dibujo lo oculta si no es reciente.
std::uint64_t g_view_frame = 0;
bool g_view_any = false;

// Objetos de luchador en la tabla de objetos (como kofxi_replay_fighters_present): sin ellos (intro del
// escenario, carga) no hay nada que medir.
bool fighters_present(const unsigned char* ram) {
    for (unsigned i = 0; i < 12; ++i) {
        const std::uint32_t at = 0x217FD0u + 4 * i;
        const std::uint32_t p = static_cast<std::uint32_t>(ram[at]) | (ram[at + 1] << 8) | (ram[at + 2] << 16) |
                                (static_cast<std::uint32_t>(ram[at + 3]) << 24);
        if ((p >> 24) != 0x8Cu || (p & 0xFFFFFFu) + 0xE0u > 0x1000000u) continue;
        if (ram[(p & 0xFFFFFFu) + 0xDD] & 0x03u) return true;
    }
    return false;
}
}  // namespace

bool kofxi_framedata_current(std::uint64_t now) {
    std::lock_guard<std::mutex> lk(g_meter_m);
    return g_view_any && now >= g_view_frame && now - g_view_frame <= 8;
}

void kofxi_framemeter_enable(bool on) {
    std::lock_guard<std::mutex> lk(g_meter_m);
    if (g_meter_on && !on) g_meter_view = FdMeterView{};
    g_meter_on = on;
}

bool kofxi_framedata_active() {
    std::lock_guard<std::mutex> lk(g_meter_m);
    return L.enabled || g_meter_on || g_hitbox_on;
}

void kofxi_hitbox_sync(bool on) {
    std::lock_guard<std::mutex> lk(g_meter_m);
    g_hitbox_sync = on;
}

void kofxi_hitbox_enable(bool on) {
    std::lock_guard<std::mutex> lk(g_meter_m);
    if (g_hitbox_on && !on) g_hitbox_view = g_hitbox_before = FdBoxView{};
    g_hitbox_on = on;
}

FdBoxView kofxi_hitbox_view() {
    std::lock_guard<std::mutex> lk(g_meter_m);
    return g_hitbox_on ? g_hitbox_view : FdBoxView{};
}

FdMeterView kofxi_framemeter_view() {
    std::lock_guard<std::mutex> lk(g_meter_m);
    return g_meter_on ? g_meter_view : FdMeterView{};
}

void kofxi_framedata_enable(const std::string& dir) {
    L.enabled = true;
    L.dir = dir.empty() ? std::string("logs/cuadros") : dir;
}

bool kofxi_framedata_enabled() { return L.enabled; }

void kofxi_framedata_frame(const unsigned char* ram, std::uint64_t frame, const std::uint16_t held[2]) {
    bool meter_on, hitbox_on;
    {
        std::lock_guard<std::mutex> lk(g_meter_m);
        meter_on = g_meter_on;
        hitbox_on = g_hitbox_on;
    }
    if ((!L.enabled && !meter_on && !hitbox_on) || !ram) return;
    {
        std::lock_guard<std::mutex> lk(g_meter_m);
        g_view_frame = frame;
        g_view_any = true;
    }
    const bool fight = (kofxi_match_signature(ram) & 0xFFFFu) == kSceneFight && fighters_present(ram);
    if (!fight) {
        if (L.in_fight && L.sum) {
            std::fputs("-- fin de la pelea --\n\n", L.sum);
            std::fflush(L.sum);
            if (L.bin) std::fflush(L.bin);
        }
        L.in_fight = false;
        L.tracker.reset();
        std::lock_guard<std::mutex> lk(g_meter_m);
        g_meter.out_of_fight();
        g_meter_view.visible = false;
        g_hitbox_view.visible = false;
        g_hitbox_before = FdBoxView{};
        return;
    }
    if (L.enabled && !L.csv && !L.sum) open_files();
    L.in_fight = true;
    FdActor a[2] = {kofxi_fd_read_actor(ram, 0), kofxi_fd_read_actor(ram, 1)};
    FdPhase ph[2];
    for (unsigned s = 0; s < 2; ++s) ph[s] = kofxi_fd_classify(a[s], L.tracker.had_active(s, a[s].action));
    if (L.csv) {
        std::fprintf(L.csv, "%llu", static_cast<unsigned long long>(frame));
        for (unsigned s = 0; s < 2; ++s) write_side(a[s], ph[s], held ? held[s] : 0);
        std::fprintf(L.csv, ",%d,%d\n", static_cast<std::int16_t>(r16(ram, kFdCamera)),
                     static_cast<std::int16_t>(r16(ram, kFdCamera + 2)));
        if (++L.lines % 600 == 0) std::fflush(L.csv);
    }
    if (L.bin) {
        const std::uint32_t head[3] = {static_cast<std::uint32_t>(frame), a[0].object, a[1].object};
        std::fwrite(head, sizeof head, 1, L.bin);
        static const unsigned char zero[kDumpObj] = {};
        for (unsigned s = 0; s < 2; ++s)
            std::fwrite(a[s].valid ? ram + (a[s].object & kRamMask) : zero, kDumpObj, 1, L.bin);
        std::fwrite(ram + kTeam, kDumpTeams, 1, L.bin);
        std::fwrite(ram + kDumpPre, kDumpPreLen, 1, L.bin);
    }
    const std::vector<FdMoveReport> closed = L.tracker.step(a, ph);
    if (L.sum)
        for (const FdMoveReport& r : closed) {
            std::fprintf(L.sum, "[cuadro %llu] %s\n", static_cast<unsigned long long>(frame), r.text().c_str());
            std::fflush(L.sum);
        }
    if (hitbox_on) {
        const int cam_x = static_cast<std::int16_t>(r16(ram, kFdCamera));
        const int cam_y = static_cast<std::int16_t>(r16(ram, kFdCamera + 2));
        FdBoxView bv = kofxi_fd_boxes(a, cam_x, cam_y);
        kofxi_fd_object_boxes(ram, cam_x, cam_y, bv);
        std::lock_guard<std::mutex> lk(g_meter_m);
        // 0.9.15 (como el port PS2): lo leido al final de un cuadro es el estado del cuadro siguiente; con
        // BOXES WITH PICTURE se muestran las del cuadro anterior, que coinciden con lo que se ve.
        g_hitbox_view = g_hitbox_sync ? g_hitbox_before : bv;
        g_hitbox_before = bv;
    }
    // 0.9.15 (como el port PS2): con la presentacion o la victoria del round el medidor empieza de nuevo, asi lo
    // que dejo el round anterior (un KO, la pose del ganador) no queda en pantalla al empezar el siguiente.
    const bool pose = (a[0].valid && kofxi_fd_is_round_pose(a[0].action)) ||
                      (a[1].valid && kofxi_fd_is_round_pose(a[1].action));
    if (meter_on && pose) {
        L.tracker.reset();
        std::lock_guard<std::mutex> lk(g_meter_m);
        g_meter = FdMeter{};
        g_meter_view = g_meter.view();
    } else if (meter_on) {
        const bool fz[2] = {L.tracker.frozen_now(0), L.tracker.frozen_now(1)};
        std::lock_guard<std::mutex> lk(g_meter_m);
        g_meter.step(ph, fz, closed);
        g_meter_view = g_meter.view();
    }
}

void kofxi_framedata_close() {
    if (L.csv) std::fclose(L.csv);
    if (L.sum) std::fclose(L.sum);
    if (L.bin) std::fclose(L.bin);
    L.csv = L.sum = L.bin = nullptr;
}
