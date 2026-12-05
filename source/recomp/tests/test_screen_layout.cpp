#include "dream/render/screen_layout.h"
#include <doctest.h>

using dream::render::compute_screen_layout;

namespace {
struct Case { unsigned w, h; int game_w, panel_w; bool panels; };
}

TEST_CASE("screen layout: 4:3 game and side panels for common windows and monitors (9.9.3)") {
    const Case cases[] = {
        {1280, 720, 960, 160, true},     // ventana 16:9
        {1920, 1080, 1440, 240, true},   // full HD
        {2560, 1440, 1920, 320, true},   // 1440p
        {3840, 2160, 2880, 480, true},   // 4K
        {1366, 768, 1024, 171, true},    // portatil comun
        {1920, 1200, 1600, 160, true},   // 16:10: el marco se recorta, la franja visible es menor
        {2560, 1080, 1440, 240, true},   // 21:9: sobra negro afuera, los paneles pegados al juego
        {3440, 1440, 1920, 320, true},
        {3840, 1080, 1440, 240, true},   // 32:9
        {1600, 1200, 1600, 0, false},    // 4:3: sin franjas
        {1280, 1024, 1280, 0, false},    // 5:4: sin franjas
        {800, 450, 600, 100, false},     // franja de 100 px: no alcanza, la info va sobre el juego
        {960, 540, 720, 120, true},      // justo el minimo
        {960, 720, 960, 0, false},       // ventana WINDOW 4:3: sin franjas, sin paneles ni historial
    };
    for (const Case& c : cases) {
        CAPTURE(c.w);
        CAPTURE(c.h);
        const auto l = compute_screen_layout(c.w, c.h);
        CHECK(l.game_w == c.game_w);
        CHECK(l.game_w * 3 == l.game_h * 4);  // siempre 4:3
        CHECK(l.panel_w == c.panel_w);
        CHECK(l.panels == c.panels);
        // El cuadro queda centrado y los paneles pegados a el, sin salirse de la ventana.
        CHECK(l.game_x + l.game_w + (l.game_x) >= static_cast<int>(c.w) - 1);
        CHECK(l.left_x >= 0);
        CHECK(l.right_x + l.panel_w <= static_cast<int>(c.w));
        CHECK(l.left_x + l.panel_w == l.game_x);
        CHECK(l.right_x == l.game_x + l.game_w);
        // Con WINDOW 4:3 nunca hay paneles.
    }
    const auto none = compute_screen_layout(0, 0);
    CHECK_FALSE(none.panels);
}

TEST_CASE("history row: boxes fill the panel width, letters fit with a margin, largest scale that fits (9.9.3)") {
    using dream::render::history_row_layout;
    using dream::render::panel_text_scale;
    CHECK(panel_text_scale(120) == 1);
    CHECK(panel_text_scale(160) == 1);
    CHECK(panel_text_scale(240) == 2);
    CHECK(panel_text_scale(320) == 3);
    CHECK(panel_text_scale(480) == 4);
    for (int pw : {120, 160, 171, 240, 320, 480}) {
        CAPTURE(pw);
        const int s = panel_text_scale(pw);
        const int inner = pw - 4 * s;
        const auto l = history_row_layout(inner, s);
        CHECK(l.fits);
        const int used = l.slots_x + 5 * l.button_w + 2 * l.meta_w + 6 * l.gap;
        CHECK(used <= inner - 20 * s);                 // nunca pisa el contador
        CHECK(inner - 20 * s - used < 9 * s);          // y no deja un hueco grande
        CHECK(l.label_s >= 1);
        CHECK(l.label_s <= s);
        CHECK(5 * l.label_s + 2 * l.label_s <= l.button_w);
        CHECK(11 * l.label_s + 2 * l.label_s <= l.meta_w);
    }
    // La columna sobre el juego (repeticiones en 4:3 ventana) usa el ancho de siempre: 115 escalas.
    const auto g = history_row_layout(115, 1);
    CHECK(g.fits);
}
