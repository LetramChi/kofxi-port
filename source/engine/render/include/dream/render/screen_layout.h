// Geometria de la pantalla (9.9.3): donde cae el cuadro 4:3 del juego dentro de la ventana y cuanto
// ancho queda libre a cada lado para los paneles de informacion. Pura (sin Vulkan ni SDL), para
// probarla con una lista de resoluciones en vez de juzgarla a ojo.
//
// Sigue la misma regla que el presentador y el marco (overlay): el cuadro 4:3 se ajusta a la altura
// siempre que quepa, y el PNG del marco (1920x1080, con el hueco 4:3 al centro) se escala igual, asi que
// cada franja del marco mide 240/1080 de la altura. En un monitor mas ancho que 16:9 el resto queda negro;
// en uno mas angosto el marco se recorta y la franja visible es menor.
#pragma once

#include <algorithm>
#include <cmath>

namespace dream::render {

struct ScreenLayout {
    int game_x = 0, game_y = 0, game_w = 0, game_h = 0;  // el cuadro 4:3
    int panel_w = 0;                                       // ancho usable de cada franja
    int left_x = 0, right_x = 0;                           // donde empieza cada panel (alto: toda la ventana)
    bool panels = false;                                   // hay sitio para los paneles
};

// Franja minima para que un panel sea legible; con menos, la informacion vuelve a ir sobre el juego.
constexpr int kMinPanelWidth = 120;
// Franja del marco en el PNG de referencia: 240 px de 1920x1080 a cada lado del hueco 4:3.
constexpr double kArtBandOfHeight = 240.0 / 1080.0;

// Los paneles dependen solo del espacio (9.9.3): con WINDOW 4:3 en pantalla completa las franjas negras
// tambien los llevan, sin marco detras. WINDOW decide la forma de la ventana y si se dibuja el marco.
inline ScreenLayout compute_screen_layout(unsigned window_w, unsigned window_h) {
    ScreenLayout l;
    if (window_w == 0 || window_h == 0) return l;
    const double w = window_w, h = window_h;
    const double game_h = std::min(h, w * 0.75);
    const double game_w = game_h * 4.0 / 3.0;
    l.game_w = static_cast<int>(std::lround(game_w));
    l.game_h = static_cast<int>(std::lround(game_h));
    l.game_x = std::max(0, (static_cast<int>(window_w) - l.game_w) / 2);
    l.game_y = std::max(0, (static_cast<int>(window_h) - l.game_h) / 2);
    const int art_band = static_cast<int>(std::lround(game_h * kArtBandOfHeight));
    l.panel_w = std::max(0, std::min(l.game_x, art_band));
    l.left_x = l.game_x - l.panel_w;
    l.right_x = l.game_x + l.game_w;
    l.panels = l.panel_w >= kMinPanelWidth;
    return l;
}

// Una fila del historial de botones (9.9.3), en pixeles desde el borde izquierdo de la fila: numero,
// flecha, casillas A-E, ST y CO, y a la derecha los cuadros. Las casillas se reparten todo el ancho libre
// (ST y CO 1.6 veces una de boton), asi en una franja ancha no queda un hueco antes del contador.
struct HistoryRowLayout {
    int arrow_x = 0, slots_x = 0;  // flecha y primera casilla
    int button_w = 0, meta_w = 0;  // ancho de cada casilla A-E y de ST / CO
    int gap = 0;                   // espacio entre casillas
    int box_h = 0;                 // alto de las casillas (el texto de 7 filas queda centrado)
    int label_s = 0;               // escala de las letras dentro de las casillas (con margen alrededor)
    bool fits = false;             // las letras caben en sus casillas
};

inline HistoryRowLayout history_row_layout(int inner, int s) {
    HistoryRowLayout l;
    if (s <= 0 || inner <= 0) return l;
    l.arrow_x = 8 * s;
    l.slots_x = 17 * s;
    l.gap = s;
    l.box_h = 9 * s;
    const int right = inner - 20 * s;  // contador de hasta 3 cifras (18) y un margen (2)
    const double unit = (right - l.slots_x - 6.0 * s) / (5.0 + 2.0 * 1.6);
    if (unit <= 0) return l;
    l.button_w = static_cast<int>(unit);
    l.meta_w = static_cast<int>(unit * 1.6);
    l.fits = l.button_w >= 6 * s && l.meta_w >= 11 * s;  // "A" mide 5, "ST" 11 (en pixeles de la fuente)
    // Letras de las casillas: la escala mas grande (hasta la de la fila) que deja al menos una escala de
    // margen a cada lado en la casilla mas justa. Todas iguales, para que A y ST se vean del mismo tamano.
    for (int ls = s; ls >= 1; --ls) {
        if (5 * ls + 2 * ls <= l.button_w && 11 * ls + 2 * ls <= l.meta_w && 7 * ls + 2 * ls <= l.box_h) {
            l.label_s = ls;
            break;
        }
    }
    if (l.label_s == 0) l.label_s = 1;
    return l;
}

// Escala del texto de un panel lateral de `panel_w` pixeles: la mas grande con la que la fila del
// historial cabe entera (margen de 2 escalas a cada lado). 160 px -> 1, 240 -> 2, 320 -> 3, 480 -> 4.
inline int panel_text_scale(int panel_w) {
    for (int s = 8; s > 1; --s)
        if (history_row_layout(panel_w - 4 * s, s).fits) return s;
    return 1;
}

}  // namespace dream::render
