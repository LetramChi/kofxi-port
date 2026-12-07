// Pruebas del muneco de practica (TRAINING > DUMMY) sin el juego: se arman los dos personajes a mano.
#include "kofxi_dummy.h"

#include <cstdio>
#include <vector>

std::uint32_t kofxi_match_signature(const unsigned char*) { return 0x0303u; }
const char* kofxi_char_name(unsigned) { return ""; }

namespace {
int g_fail = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FALLA: %s\n", what);
        ++g_fail;
    }
}

FdActor actor(int x, unsigned action) {
    FdActor a;
    a.valid = true;
    a.x = x;
    a.action = action;
    return a;
}

DummyConfig cfg(DummyGuard g, unsigned sides = 2) {
    DummyConfig c;
    c.sides = sides;
    c.guard = g;
    c.allowed = true;
    return c;
}
}  // namespace

int main() {
    std::uint16_t d[2];
    // 1. SIEMPRE: el rival (P1, a la izquierda) ataca cerca -> P2 mantiene derecha (atras).
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::Always));
        FdActor a[2] = {actor(100, 0), actor(200, 0)};
        l.step(a, true, d);
        check(d[1] == 0 && d[0] == 0, "sin ataque no toca el control");
        a[0].action = 92;
        a[0].attack_box = true;
        l.step(a, true, d);
        check(d[1] == kDummyRight, "siempre: atras al ver el golpe");
        check(d[0] == 0, "P1 no es muneco");
        // Cruce: el rival paso al otro lado -> atras cambia.
        a[0].x = 300;
        l.step(a, true, d);
        check(d[1] == kDummyLeft, "cruce: atras es la izquierda");
        // Lejos y en arranque sin caja: no se cubre (no camina hacia atras de gusto).
        a[0].x = 900;
        a[0].action = 0;
        a[0].attack_box = false;
        l.step(a, true, d);
        a[0].action = 95;
        l.step(a, true, d);
        check(d[1] == 0, "golpe lejano en arranque: no se cubre");
    }
    // 2. DESPUES DEL 1er GOLPE: el primero entra, luego se cubre; tras un rato tranquilo vuelve a dejar entrar.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::AfterFirst));
        FdActor a[2] = {actor(100, 92), actor(200, 0)};
        l.step(a, true, d);
        check(d[1] == 0, "1er golpe: no se cubre");
        a[1].action = 300;  // golpeado
        a[1].hitstop = 8;
        l.step(a, true, d);
        a[1].hitstop = 0;
        a[1].action = 0;  // se solto
        a[0].action = 93;
        l.step(a, true, d);
        check(d[1] == kDummyRight, "despues del 1er golpe: se cubre");
        a[0].action = 0;
        for (unsigned i = 0; i < DummyLogic::kShotTail + DummyLogic::kQuiet + 1; ++i) l.step(a, true, d);
        a[0].action = 92;
        l.step(a, true, d);
        check(d[1] == 0, "tras un rato tranquilo vuelve a dejar entrar el 1er golpe");
    }
    // 3. Aviso de hueco: golpe, 3 cuadros libres y bloqueo -> GAP 3.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::AfterFirst));
        FdActor a[2] = {actor(100, 92), actor(200, 300)};
        a[1].hitstop = 8;
        l.step(a, true, d);
        a[1].hitstop = 0;
        l.step(a, true, d);  // sigue aturdido
        a[1].action = 0;
        for (int i = 0; i < 3; ++i) l.step(a, true, d);
        a[1].action = 40;  // guardia
        a[1].hitstop = 8;  // contacto en bloqueo
        l.step(a, true, d);
        check(l.view().gap[1] && l.view().gap_frames[1] == 3, "hueco de 3 cuadros");
        check(!l.view().gap[0], "sin aviso en P1");
    }
    // 4. Combo real: golpe tras golpe sin soltarse -> sin aviso.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::Always));
        FdActor a[2] = {actor(100, 92), actor(200, 300)};
        for (int i = 0; i < 20; ++i) {
            a[1].hitstop = (i % 10 == 0) ? 8u : 0u;
            l.step(a, true, d);
        }
        check(!l.view().gap[1], "combo real: sin aviso");
    }
    // 5. Lado de CPU: avisa y no toca el control.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::Always));
        FdActor a[2] = {actor(100, 92), actor(200, 0)};
        a[1].cpu = true;
        l.step(a, true, d);
        check(d[1] == 0 && l.view().cpu_side[1], "CPU: aviso y sin control");
    }
    // 6. Proyectil: golpe sin caja lejos; al terminar sigue cubriendose hasta que llega.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::Always));
        FdActor a[2] = {actor(100, 189), actor(600, 0)};
        for (int i = 0; i < 20; ++i) l.step(a, true, d);
        a[0].action = 0;
        l.step(a, true, d);
        check(d[1] == kDummyRight, "proyectil en el aire: se cubre");
        a[1].action = 40;
        a[1].hitstop = 8;
        l.step(a, true, d);
        a[1].action = 0;
        a[1].hitstop = 0;
        l.step(a, true, d);
        check(d[1] == 0, "proyectil bloqueado: deja de cubrirse");
    }
    // 7. Guardia agachada y postura.
    {
        DummyLogic l;
        DummyConfig c = cfg(DummyGuard::Always, 1);
        c.crouch_guard = true;
        c.stance = 2;
        l.configure(c);
        FdActor a[2] = {actor(300, 0), actor(200, 0)};
        l.step(a, true, d);
        check(d[0] == kDummyUp, "postura saltando sin ataque");
        a[1].action = 92;
        l.step(a, true, d);
        check(d[0] == (kDummyRight | kDummyDown), "guardia agachada (P1 a la derecha del rival)");
    }
    // 8. Sin pelea o sin permiso (red / repeticion): nada.
    {
        DummyLogic l;
        DummyConfig c = cfg(DummyGuard::Always, 3);
        c.allowed = false;
        l.configure(c);
        FdActor a[2] = {actor(100, 92), actor(200, 92)};
        l.step(a, true, d);
        check(d[0] == 0 && d[1] == 0, "sin permiso no toca el control");
    }
    // 9. AL AZAR: en muchos golpes se cubre de algunos y no de otros.
    {
        DummyLogic l;
        l.configure(cfg(DummyGuard::Random));
        FdActor a[2] = {actor(100, 0), actor(200, 0)};
        unsigned yes = 0, n = 0;
        for (int i = 0; i < 200; ++i) {
            a[0].action = 0;
            l.step(a, true, d);
            a[0].action = 92;
            l.step(a, true, d);
            ++n;
            if (d[1]) ++yes;
        }
        check(yes > n / 4 && yes < n * 3 / 4, "al azar: mas o menos la mitad");
    }
    // 10. Salto adelante y atras respecto al rival.
    {
        DummyLogic l;
        DummyConfig c = cfg(DummyGuard::Off, 2);
        c.stance = 3;
        l.configure(c);
        FdActor a[2] = {actor(100, 0), actor(200, 0)};  // rival a la izquierda de P2
        l.step(a, true, d);
        check(d[1] == (kDummyUp | kDummyLeft), "salto adelante = hacia el rival");
        c.stance = 4;
        l.configure(c);
        l.step(a, true, d);
        check(d[1] == (kDummyUp | kDummyRight), "salto atras = alejandose");
    }
    // 11. JOIN P2: moneda y despues START.
    {
        bool coin = false, start = false, order = true;
        for (unsigned i = 0; i < 70; ++i) {
            const std::uint16_t b = kofxi_dummy_join_bits(i);
            if (b & (1u << 11)) coin = true;
            if (b & (1u << 3)) { start = true; if (!coin) order = false; }
        }
        check(coin && start && order, "join: moneda antes que START");
    }
    // 12. Grabacion: relativo al rival (adelante/atras) y vuelta.
    {
        check(DummyRec::to_rel(kDummyLeft, true) == DummyRec::kBack, "izquierda con rival a la derecha = atras");
        check(DummyRec::to_abs(DummyRec::kBack, false) == kDummyRight, "atras con rival a la izquierda = derecha");
        check(DummyRec::to_rel(1u << 3, true) == 0, "START no se graba");
    }
    // 13. Atajo: doble toque arma, toque graba, toque para y guarda (recortando lo vacio); toque reproduce.
    {
        DummyRec r;
        RecConfig rc;
        rc.allowed = true;
        rc.side = 1;
        r.configure(rc);
        FdActor a[2] = {actor(100, 0), actor(200, 0)};  // rival a la izquierda de P2
        std::uint16_t in[2] = {0, 0};
        auto tick = [&](bool sel) { r.hotkey(sel, true); r.step(a, true, in); };
        tick(true); tick(false); tick(true); tick(false);  // doble toque
        check(r.state() == RecState::Armed && r.wants_swap(), "doble toque: listo para grabar, tu mando a P2");
        tick(true);
        for (unsigned i = 0; i < DummyRec::kTapWindow + 1; ++i) tick(false);
        check(r.state() == RecState::Recording, "toque: graba");
        for (int i = 0; i < 5; ++i) tick(false);
        in[1] = kDummyLeft;
        for (int i = 0; i < 3; ++i) tick(false);
        in[1] = 1u << 2;
        tick(false);
        in[1] = 0;
        for (int i = 0; i < 4; ++i) tick(false);
        tick(true);
        for (unsigned i = 0; i < DummyRec::kTapWindow + 1; ++i) tick(false);
        check(r.state() == RecState::Idle, "toque: para");
        check(r.slots[0].frames.size() == 4 && r.slots[0].frames[0] == DummyRec::kFwd &&
                  r.slots[0].frames[3] == (1u << 2) && !r.slots[0].reversal,
              "guardado NORMAL recortado: 3 adelante + A");
        a[1].x = 50;
        tick(true);
        for (unsigned i = 0; i < DummyRec::kTapWindow; ++i) tick(false);
        r.hotkey(false, true);
        r.step(a, true, in);
        check(r.overriding() && r.output() == kDummyRight, "reproduce adelante del otro lado = derecha");
    }
    // 14. Grabacion REVERSAL (ALIGN AUTO): backdash hecho tarde, despues de GO; el ancla es el segundo atras.
    {
        check(DummyRec::anchor_of({DummyRec::kBack, 0, 0, DummyRec::kBack, DummyRec::kBack, 0}) == 3, "ancla: segundo atras");
        check(DummyRec::anchor_of({DummyRec::kFwd, kDummyDown, 0x24, 0x24, 0x24}) == 2, "ancla: el boton del especial");
        DummyRec r;
        RecConfig rc;
        rc.allowed = true;
        rc.side = 1;
        rc.rec_type = 1;
        rc.countdown = 1;
        r.configure(rc);
        FdActor a[2] = {actor(100, 0), actor(200, 0)};
        std::uint16_t in[2] = {0, 0};
        auto tick = [&] { r.hotkey(false, true); r.step(a, true, in); };
        r.cmd_record();
        r.hotkey(true, true); r.step(a, true, in);
        for (unsigned i = 0; i < DummyRec::kTapWindow + 1; ++i) tick();
        check(r.state() == RecState::Countdown, "REVERSAL: cuenta regresiva");
        while (r.state() == RecState::Countdown) tick();
        for (int i = 0; i < 7; ++i) tick();  // reaccion humana despues de GO
        in[1] = kDummyRight; tick();          // atras (rival a la izquierda)
        in[1] = 0; tick(); tick();
        in[1] = kDummyRight; tick(); tick();
        in[1] = 0;
        for (int i = 0; i < 5; ++i) tick();
        r.cmd_stop();
        const auto& sl = r.slots[0];
        check(sl.reversal && sl.go == 3 && sl.frames.size() == 5 && sl.frames[0] == DummyRec::kBack &&
                  sl.frames[1] == 0 && sl.frames[3] == DummyRec::kBack,
              "casilla REVERSAL: sin la espera, ancla en el segundo atras");
    }
    // 15. Bloqueo con GUARD ALWAYS: 41 es aturdimiento, 40 (pose) ya es libre. Primera vez: movimiento completo
    //     al quedar libre (tarde, pero sale). Segunda vez: el ancla cae en el primer cuadro libre (F1).
    {
        DummyRec r;
        RecConfig rc;
        rc.allowed = true;
        rc.side = 1;
        rc.reversal = 1;
        r.configure(rc);
        r.slots[0].frames = {DummyRec::kBack, 0, 0, DummyRec::kBack, DummyRec::kBack};
        r.slots[0].reversal = true;
        r.slots[0].go = 3;
        FdActor a[2] = {actor(100, 92), actor(200, 39)};
        std::uint16_t in[2] = {0, 0};
        for (int round = 0; round < 2; ++round) {
            a[1].action = 39; a[1].hitstop = 0;
            r.step(a, true, in);
            std::vector<std::uint16_t> outs;
            a[1].action = 39; a[1].hitstop = 8;  // contacto (todavia en la pose; 41 llega un cuadro despues)
            for (int i = 0; i < 12; ++i) {       // 12 pasos de bloqueo (los primeros con pausa)
                if (i == 1) a[1].action = 41;
                if (i == 4) a[1].hitstop = 0;
                r.step(a, true, in);
                outs.push_back(r.overriding() ? r.output() : 0xFFFFu);
            }
            a[1].action = round == 0 ? 40 : 37;  // libre (pose de guardia) / sale el backdash
            r.step(a, true, in);
            if (round == 0) {
                check(outs[11] == 0xFFFFu, "primera vez: sigue en guardia durante el bloqueo");
                check(r.overriding() && r.output() == 0, "primera vez: un cuadro neutro (suelta la guardia)");
                r.step(a, true, in);
                check(r.overriding() && r.output() == kDummyRight, "primera vez: despues el movimiento");
                for (int i = 0; i < 3; ++i) r.step(a, true, in);
                a[1].action = 37;
                r.step(a, true, in);
                check(r.rev_result() == RevResult::Ok && r.rev_late() == 6, "primera vez: neutro + movimiento (F6)");
            } else {
                check(outs[5] == 0xFFFFu && outs[6] == 0 && outs[7] == 0 && outs[8] == kDummyRight && outs[9] == 0 &&
                          outs[11] == kDummyRight,
                      "segunda vez: parte previa al final del bloqueo, ancla en el ultimo paso");
                check(r.rev_result() == RevResult::Ok && r.rev_late() == 1, "segunda vez: REVERSAL F1");
                a[1].y = -20;     // en el aire (backdash)
                a[1].hitstop = 0;
                r.step(a, true, in);
                a[1].hitstop = 6;  // le pega el bajo encima
                r.step(a, true, in);
                check(r.rev_result() == RevResult::AirReset, "golpe en el aire tras el backdash: AIR RESET");
                a[1].y = 0;
            }
            a[1].action = 0;
            for (int i = 0; i < 10; ++i) r.step(a, true, in);
        }
    }
    // 16. WAKEUP: se dispara al levantarse (accion 298), no en el golpe que lo boto.
    {
        DummyRec r;
        RecConfig rc;
        rc.allowed = true;
        rc.side = 1;
        rc.reversal = 3;
        r.configure(rc);
        r.slots[0].frames = {static_cast<std::uint16_t>(1u << 2)};
        r.slots[0].reversal = true;
        r.slots[0].go = 0;
        FdActor a[2] = {actor(100, 92), actor(200, 300)};
        a[1].hitstop = 8;
        std::uint16_t in[2] = {0, 0};
        r.step(a, true, in);
        a[1].hitstop = 0;
        a[1].action = 335;
        for (int i = 0; i < 5; ++i) { r.step(a, true, in); check(!r.overriding(), "en el suelo no hace nada"); }
        a[1].action = DummyRec::kWakeAction;
        for (int i = 0; i < 20; ++i) r.step(a, true, in);
        a[1].action = 0;
        r.step(a, true, in);  // primera vez: un cuadro neutro
        r.step(a, true, in);
        check(r.overriding() && r.output() == (1u << 2), "WAKEUP: boton al levantarse");
        a[1].action = 150;
        r.step(a, true, in);
        check(r.rev_result() == RevResult::Ok, "resultado: REVERSAL");
    }
    if (g_fail) return 1;
    std::printf("muneco: todas las pruebas pasan\n");
    return 0;
}
