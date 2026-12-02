// Logica del SystemMenu parcheado (0071): paginas, exclusiones, vida por lado y filas por modo.
// El menu solo se compila en la build con ventana, asi que este chequeo compila input_menu.cpp
// (con -Werror y los flags del proyecto) y esta prueba aparte: `make recomp-docker-menu-check`.
// `#define private public` solo en esta prueba, para elegir filas sin ventana.
#include <cstdio>
#include <vector>
#define private public
#include "dream/render/input_menu.h"
#undef private
using namespace dream::render;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALLA l.%d: %s\n", __LINE__, #c); ++fails; } } while (0)

static void select_row(SystemMenu& m, int id) {
    const auto rows = m.visible_rows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i] == id) { m.row_ = static_cast<int>(i); return; }
    std::printf("fila %d no visible\n", id); ++fails;
}
static bool has_row(const SystemMenu& m, int id) {
    for (int r : m.visible_rows()) if (r == id) return true;
    return false;
}
int main() {
    // reparto de las filas DEBUG
    unsigned p2 = 0, p3 = 0;
    for (unsigned i = 0; i < kDebugFlagCount; ++i) (kDebugFlags[i].page == 2 ? p2 : p3)++;
    unsigned p4 = 0, p5 = 0;
    for (unsigned i = 0; i < kDebugFlagCount; ++i) { p4 += kDebugFlags[i].page == 4; p5 += kDebugFlags[i].page == 5; }
    p3 -= p4 + p5;                                                     // (p3 contaba todo lo que no es pagina 2)
    CHECK(p2 == 11 && p3 == 12 && p4 == 16 && p5 == 14 && kDebugFlagCount == 53);

    SystemMenu m; SystemSettings s; m.open(s, false);
    // PAGE es la primera fila de TODAS las paginas y cambiar de pagina deja el cursor en ella
    for (int p = 0; p < SystemMenu::kPageCount; ++p) {
        m.page_ = static_cast<SystemMenu::Page>(p);
        CHECK(m.visible_rows().front() == SystemMenu::kPageRow);
    }
    m.page_ = SystemMenu::kSystemPage;
    m.row_ = 0; m.activate();
    CHECK(m.page_ == SystemMenu::kCheatsPage && m.row_ == 0);
    m.adjust(1);
    CHECK(m.page_ == SystemMenu::kDebug1Page && m.row_ == 0);
    for (int i = 0; i < 4; ++i) m.adjust(1);                            // D2, D3, D4, SYSTEM
    CHECK(m.page_ == SystemMenu::kSystemPage && m.row_ == 0);

    // selectores de equipo solo en training
    for (unsigned mode = 0; mode < 3; ++mode) {
        SystemSettings t; t.mode = mode; SystemMenu mm; mm.open(t, false);
        CHECK(has_row(mm, SystemMenu::kP1A) == (mode == 2));
        CHECK(has_row(mm, SystemMenu::kP2C) == (mode == 2));
        CHECK(has_row(mm, SystemMenu::kModeRow));
    }

    // vida por lado: NORMAL -> INFINITE -> 1 HIT -> NORMAL (activate y adjust), siempre excluyente
    m.page_ = SystemMenu::kCheatsPage;
    select_row(m, SystemMenu::kCheatP1Life);
    CHECK(m.life_state(0) == 0);
    m.activate(); CHECK(m.life_state(0) == 1 && m.settings().cheat_health[0] && !m.settings().cheat_p1_ko);
    m.activate(); CHECK(m.life_state(0) == 2 && !m.settings().cheat_health[0] && m.settings().cheat_p1_ko);
    m.activate(); CHECK(m.life_state(0) == 0 && !m.settings().cheat_health[0] && !m.settings().cheat_p1_ko);
    m.adjust(-1); CHECK(m.life_state(0) == 2);
    m.adjust(1);  CHECK(m.life_state(0) == 0);
    select_row(m, SystemMenu::kCheatP2Life);
    m.activate(); m.activate();
    CHECK(m.life_state(1) == 2 && m.settings().cheat_p2_ko && !m.settings().cheat_health[1]);
    CHECK(m.life_state(0) == 0);                                        // el otro lado no se toca

    // TIME STOP y ROUND TIME se excluyen
    select_row(m, SystemMenu::kCheatRoundTime); m.activate();
    CHECK(m.settings().cheat_round_time == 10);
    select_row(m, SystemMenu::kCheatTimeStop); m.activate();
    CHECK(m.settings().cheat_time_stop && m.settings().cheat_round_time == 0);
    select_row(m, SystemMenu::kCheatRoundTime); m.activate();
    CHECK(m.settings().cheat_round_time == 10 && !m.settings().cheat_time_stop);
    select_row(m, SystemMenu::kCheatTimeStop); m.adjust(1);
    CHECK(m.settings().cheat_time_stop && m.settings().cheat_round_time == 0);

    // STAGE: AUTO -> 00 ... 08 -> AUTO (10 estados) en SYSTEM
    m.page_ = SystemMenu::kSystemPage;
    select_row(m, SystemMenu::kStageRow);
    CHECK(m.settings().cheat_stage == 0);
    m.activate(); CHECK(m.settings().cheat_stage == 1);
    for (int i = 0; i < 8; ++i) m.activate();
    CHECK(m.settings().cheat_stage == 9);
    m.activate(); CHECK(m.settings().cheat_stage == 0);
    m.adjust(-1); CHECK(m.settings().cheat_stage == 9);
    m.adjust(1);  CHECK(m.settings().cheat_stage == 0);
    m.page_ = SystemMenu::kCheatsPage;

    // VS LIMIT: AUTO + 5 valores (6 estados)
    m.page_ = SystemMenu::kSystemPage;
    select_row(m, SystemMenu::kVsLimitRow);
    CHECK(m.settings().cheat_vs_limit == 0);
    for (int i = 0; i < 5; ++i) m.activate();
    CHECK(m.settings().cheat_vs_limit == 5);
    m.activate(); CHECK(m.settings().cheat_vs_limit == 0);
    m.adjust(-1); CHECK(m.settings().cheat_vs_limit == 5);
    m.adjust(1);  CHECK(m.settings().cheat_vs_limit == 0);
    m.page_ = SystemMenu::kCheatsPage;

    // JUDGEMENT: OFF -> P1 WIN -> DRAW -> P2 WIN -> OFF
    select_row(m, SystemMenu::kCheatJudge);
    CHECK(m.settings().cheat_judge == 0);
    m.activate(); CHECK(m.settings().cheat_judge == 1);
    m.activate(); CHECK(m.settings().cheat_judge == 2);
    m.activate(); CHECK(m.settings().cheat_judge == 3);   // P2 WIN
    m.activate(); CHECK(m.settings().cheat_judge == 0);
    m.adjust(-1); CHECK(m.settings().cheat_judge == 3);
    m.adjust(1);  CHECK(m.settings().cheat_judge == 0);

    // volumen general: 10 por defecto, de 0 (mudo) a 10, sin dar la vuelta
    m.page_ = SystemMenu::kSystemPage;
    select_row(m, SystemMenu::kVolumeRow);
    CHECK(m.settings().master_volume == 10);
    m.adjust(1); CHECK(m.settings().master_volume == 10);
    for (int i = 0; i < 12; ++i) m.adjust(-1);
    CHECK(m.settings().master_volume == 0);
    m.adjust(1); CHECK(m.settings().master_volume == 1);
    m.page_ = SystemMenu::kCheatsPage;

    // CPU STOP y LDM
    select_row(m, SystemMenu::kCheatCpuStop); m.activate();
    CHECK(m.settings().cheat_cpu_stop);
    select_row(m, SystemMenu::kCheatLdmAny); m.adjust(1);
    CHECK(m.settings().cheat_ldm_any);

    // paginas DEBUG
    m.page_ = SystemMenu::kDebug1Page;
    auto rows = m.visible_rows();
    CHECK(rows.size() == 1 + p2 + 1);
    select_row(m, SystemMenu::kDbgFirst + 0);                           // CP: g0 0x400
    m.activate();
    CHECK(m.settings().dbg[0] == 0x400u);
    m.adjust(-1);
    CHECK(m.settings().dbg[0] == 0u);
    m.page_ = SystemMenu::kDebug2Page;
    rows = m.visible_rows();
    CHECK(rows.size() == 1 + p3 + 1);
    select_row(m, SystemMenu::kDbgFirst + 11);                          // STAGE SELECT: g0 0x100000
    m.activate();
    CHECK(m.settings().dbg[0] == 0x100000u);

    m.page_ = SystemMenu::kDebug3Page;
    CHECK(m.visible_rows().size() == 1 + p4 + 1);
    m.page_ = SystemMenu::kDebug4Page;
    CHECK(m.visible_rows().size() == 1 + p5 + 1);
    CHECK(SystemMenu::kPageCount == 6);

    // RESET GAME pide confirmacion: 1.a pulsacion arma, 2.a confirma; mover el cursor desarma
    m.page_ = SystemMenu::kSystemPage;
    select_row(m, SystemMenu::kResetRow);
    CHECK(m.activate() == SystemMenu::Action::None && m.reset_armed_);
    CHECK(m.activate() == SystemMenu::Action::Reset && !m.reset_armed_);
    CHECK(m.activate() == SystemMenu::Action::None && m.reset_armed_);
    m.move(1);
    CHECK(!m.reset_armed_);

    // draw() en todas las paginas y en los tres modos, sin salirse del buffer
    std::vector<std::uint32_t> px(640 * 480, 0);
    for (unsigned mode = 0; mode < 3; ++mode) {
        m.settings_.mode = mode;
        for (int p = 0; p < SystemMenu::kPageCount; ++p) {
            m.page_ = static_cast<SystemMenu::Page>(p);
            m.row_ = 0;
            m.draw(px.data(), 640, 640, 480);
        }
    }
    std::printf(fails ? "FALLOS: %d\n" : "OK: logica del menu verificada\n", fails);
    return fails;
}
