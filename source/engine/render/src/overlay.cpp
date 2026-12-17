#include "dream/render/overlay.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>

namespace dream::render {
namespace {

using u32 = std::uint32_t;

// The glyphs are written out as pictures rather than as hex, because a font typed as numbers is a
// font nobody can check. Seven rows of five, '#' set and '.' clear, in ASCII order from space.
// Everything above 'Z' folds to upper case or draws blank.
struct Glyph {
    char ch;
    const char* rows[kGlyphHeight];
};

constexpr Glyph kFont[] = {
    {' ', {".....", ".....", ".....", ".....", ".....", ".....", "....."}},
    {'!', {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."}},
    {'%', {"##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##"}},
    {'\'', {"..#..", "..#..", ".#...", ".....", ".....", ".....", "....."}},  // K' (despues de la 9.11)
    {'(', {"..#..", ".#...", "#....", "#....", "#....", ".#...", "..#.."}},
    {')', {"..#..", "...#.", "....#", "....#", "....#", "...#.", "..#.."}},
    {'+', {".....", "..#..", "..#..", "#####", "..#..", "..#..", "....."}},
    {',', {".....", ".....", ".....", ".....", ".##..", ".##..", ".#..."}},
    {'-', {".....", ".....", ".....", "#####", ".....", ".....", "....."}},
    {'.', {".....", ".....", ".....", ".....", ".....", ".##..", ".##.."}},
    {'/', {"....#", "...#.", "...#.", "..#..", ".#...", ".#...", "#...."}},
    {'0', {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."}},
    {'1', {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'2', {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"}},
    {'3', {"#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."}},
    {'4', {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."}},
    {'5', {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."}},
    {'6', {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."}},
    {'7', {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."}},
    {'8', {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."}},
    {'9', {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."}},
    {':', {".....", ".##..", ".##..", ".....", ".##..", ".##..", "....."}},
    {'<', {"...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#."}},
    {'=', {".....", ".....", "#####", ".....", "#####", ".....", "....."}},
    {'>', {".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#..."}},
    {'?', {".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."}},  // 0.9.20: chat
    {'A', {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'B', {"####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."}},
    {'C', {".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."}},
    {'D', {"###..", "#..#.", "#...#", "#...#", "#...#", "#..#.", "###.."}},
    {'E', {"#####", "#....", "#....", "####.", "#....", "#....", "#####"}},
    {'F', {"#####", "#....", "#....", "####.", "#....", "#....", "#...."}},
    {'G', {".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"}},
    {'H', {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"}},
    {'I', {".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."}},
    {'J', {"....#", "....#", "....#", "....#", "#...#", "#...#", ".###."}},
    {'K', {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"}},
    {'L', {"#....", "#....", "#....", "#....", "#....", "#....", "#####"}},
    {'M', {"#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#", "#...#"}},
    {'N', {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"}},
    {'O', {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'P', {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."}},
    {'Q', {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"}},
    {'R', {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"}},
    {'S', {".####", "#....", "#....", ".###.", "....#", "....#", "####."}},
    {'T', {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
    {'U', {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."}},
    {'V', {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."}},
    {'W', {"#...#", "#...#", "#...#", "#...#", "#.#.#", "##.##", "#...#"}},
    {'X', {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"}},
    {'Y', {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."}},
    {'Z', {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"}},
    // Barra para los nombres de jugador "EQUIPO | NOMBRE" (kofxi, fase 9.4b).
    {'|', {"..#..", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."}},
};

// 0.9.17: minusculas (las del port PS2, kofxi-ps2-port engine/host/quickmenu.cpp): siete filas como las
// mayusculas y una octava para las colas, que cae en el espacio de la celda (kCellHeight = 8).
struct LowerGlyph {
    char ch;
    const char* rows[kCellHeight];
};
constexpr LowerGlyph kLower[] = {
    {'a', {".....", ".....", ".###.", "....#", ".####", "#...#", ".####", "....."}},
    {'b', {"#....", "#....", "#.##.", "##..#", "#...#", "#...#", "####.", "....."}},
    {'c', {".....", ".....", ".###.", "#....", "#....", "#...#", ".###.", "....."}},
    {'d', {"....#", "....#", ".##.#", "#..##", "#...#", "#...#", ".####", "....."}},
    {'e', {".....", ".....", ".###.", "#...#", "#####", "#....", ".###.", "....."}},
    {'f', {"..##.", ".#..#", ".#...", "###..", ".#...", ".#...", ".#...", "....."}},
    {'g', {".....", ".....", ".####", "#...#", "#...#", ".####", "....#", ".###."}},
    {'h', {"#....", "#....", "#.##.", "##..#", "#...#", "#...#", "#...#", "....."}},
    {'i', {"..#..", ".....", ".##..", "..#..", "..#..", "..#..", ".###.", "....."}},
    {'j', {"...#.", ".....", "..##.", "...#.", "...#.", "...#.", "#..#.", ".##.."}},
    {'k', {"#....", "#....", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "....."}},
    {'l', {".##..", "..#..", "..#..", "..#..", "..#..", "..#..", ".###.", "....."}},
    {'m', {".....", ".....", "##.#.", "#.#.#", "#.#.#", "#.#.#", "#.#.#", "....."}},
    {'n', {".....", ".....", "#.##.", "##..#", "#...#", "#...#", "#...#", "....."}},
    {'o', {".....", ".....", ".###.", "#...#", "#...#", "#...#", ".###.", "....."}},
    {'p', {".....", ".....", "####.", "#...#", "#...#", "####.", "#....", "#...."}},
    {'q', {".....", ".....", ".####", "#...#", "#...#", ".####", "....#", "....#"}},
    {'r', {".....", ".....", "#.##.", "##..#", "#....", "#....", "#....", "....."}},
    {'s', {".....", ".....", ".###.", "#....", ".###.", "....#", "####.", "....."}},
    {'t', {".#...", ".#...", "###..", ".#...", ".#...", ".#..#", "..##.", "....."}},
    {'u', {".....", ".....", "#...#", "#...#", "#...#", "#..##", ".##.#", "....."}},
    {'v', {".....", ".....", "#...#", "#...#", "#...#", ".#.#.", "..#..", "....."}},
    {'w', {".....", ".....", "#...#", "#...#", "#.#.#", "#.#.#", ".#.#.", "....."}},
    {'x', {".....", ".....", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "....."}},
    {'y', {".....", ".....", "#...#", "#...#", "#...#", ".####", "....#", ".###."}},
    {'z', {".....", ".....", "#####", "...#.", "..#..", ".#...", "#####", "....."}},
};

const LowerGlyph* find_lower(char c, bool mixed_case) {
    if (!mixed_case || c < 'a' || c > 'z') return nullptr;
    return &kLower[c - 'a'];
}

const Glyph* find_glyph(char c) {
    const char up = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    for (const Glyph& g : kFont)
        if (g.ch == up)
            return &g;
    return nullptr;
}

// src over dst, both RGBA with red in the low byte. The background is drawn at less than full
// alpha so the picture underneath still shows; the glyphs themselves are opaque.
u32 blend(u32 dst, u32 src) {
    const u32 a = (src >> 24) & 0xFFu;
    if (a == 0)
        return dst;
    if (a == 0xFF)
        return src;
    u32 out = 0xFF000000u;
    for (unsigned i = 0; i < 3; ++i) {
        const u32 s = (src >> (8 * i)) & 0xFFu, d = (dst >> (8 * i)) & 0xFFu;
        // Rounded rather than truncated, so a 50% grey over black is 128 and not 127: the tests
        // compare exact values and a half-pixel bias is the kind of thing that drifts unnoticed.
        const u32 v = (s * a + d * (255u - a) + 127u) / 255u;
        out |= v << (8 * i);
    }
    return out;
}

// Capa de texto nitido (KOF XI, fase 10.3).
struct Layer {
    bool on = false;
    u32* buf = nullptr;  // nullptr: solo la huella
    int w = 0, h = 0;
    float fx = 1.0f, fy = 1.0f;  // pixeles de la capa por pixel del cuadro
    int ox = 0, oy = 0;          // 9.13: donde empieza el cuadro dentro de la capa (set_layer_view)
    std::uint64_t hash = 0;
};
Layer g_layer;

void mix(std::uint64_t v) {
    // FNV-1a de 64 bits, byte a byte.
    for (int i = 0; i < 8; ++i) {
        g_layer.hash ^= (v >> (8 * i)) & 0xFFu;
        g_layer.hash *= 1099511628211ull;
    }
}

int to_x(int v) { return g_layer.ox + static_cast<int>(std::lround(static_cast<float>(v) * g_layer.fx)); }
int to_y(int v) { return g_layer.oy + static_cast<int>(std::lround(static_cast<float>(v) * g_layer.fy)); }

// Rectangulo en coordenadas de la capa: colour (alfa normal) sobre la capa (premultiplicada).
void layer_rect(int x, int y, int w, int h, u32 colour) {
    const u32 a = (colour >> 24) & 0xFFu;
    if (!g_layer.buf || w <= 0 || h <= 0 || a == 0) return;
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(g_layer.w, x + w), y1 = std::min(g_layer.h, y + h);
    u32 sp = a << 24;
    for (unsigned i = 0; i < 3; ++i) sp |= ((((colour >> (8 * i)) & 0xFFu) * a + 127u) / 255u) << (8 * i);
    for (int py = y0; py < y1; ++py) {
        u32* row = g_layer.buf + static_cast<std::size_t>(py) * static_cast<std::size_t>(g_layer.w);
        for (int px = x0; px < x1; ++px) {
            if (a == 0xFFu) {
                row[px] = sp;
                continue;
            }
            const u32 d = row[px];
            u32 out = 0;
            for (unsigned i = 0; i < 4; ++i) {
                const u32 dc = (d >> (8 * i)) & 0xFFu, sc = (sp >> (8 * i)) & 0xFFu;
                out |= std::min(255u, sc + (dc * (255u - a) + 127u) / 255u) << (8 * i);
            }
            row[px] = out;
        }
    }
}

}  // namespace

void begin_layer(u32* layer, unsigned layer_w, unsigned layer_h, unsigned frame_w, unsigned frame_h) {
    g_layer = Layer{};
    g_layer.on = true;
    g_layer.buf = layer;
    g_layer.w = static_cast<int>(layer_w);
    g_layer.h = static_cast<int>(layer_h);
    g_layer.fx = frame_w ? static_cast<float>(layer_w) / static_cast<float>(frame_w) : 1.0f;
    g_layer.fy = frame_h ? static_cast<float>(layer_h) / static_cast<float>(frame_h) : 1.0f;
    g_layer.hash = 1469598103934665603ull;
    mix(layer_w);
    mix(layer_h);
    mix(frame_w);
    mix(frame_h);
}

void set_layer_view(int origin_x, int origin_y, unsigned used_w, unsigned used_h, unsigned frame_w, unsigned frame_h) {
    g_layer.ox = origin_x;
    g_layer.oy = origin_y;
    g_layer.fx = frame_w ? static_cast<float>(used_w) / static_cast<float>(frame_w) : 1.0f;
    g_layer.fy = frame_h ? static_cast<float>(used_h) / static_cast<float>(frame_h) : 1.0f;
    mix(static_cast<std::uint64_t>(origin_x) << 32 | static_cast<std::uint32_t>(origin_y));
    mix(used_w);
    mix(used_h);
    mix(frame_w);
    mix(frame_h);
}

std::uint64_t end_layer() {
    g_layer.on = false;
    g_layer.buf = nullptr;
    return g_layer.hash;
}

unsigned text_width(std::string_view text, unsigned scale) {
    if (scale == 0)
        return 0;
    return static_cast<unsigned>(text.size()) * kCellWidth * scale;
}

unsigned text_height(unsigned scale) {
    return kCellHeight * scale;
}

void fill_rect(u32* rgba, unsigned pitch, unsigned width, unsigned height, int x, int y, int w,
               int h, u32 colour) {
    if (g_layer.on) {
        if (w <= 0 || h <= 0) return;
        mix(1);
        mix(static_cast<std::uint32_t>(x) | (static_cast<std::uint64_t>(static_cast<std::uint32_t>(y)) << 32));
        mix(static_cast<std::uint32_t>(w) | (static_cast<std::uint64_t>(static_cast<std::uint32_t>(h)) << 32));
        mix(colour);
        const int lx = to_x(x), ly = to_y(y);
        layer_rect(lx, ly, to_x(x + w) - lx, to_y(y + h) - ly, colour);
        return;
    }
    if (!rgba || w <= 0 || h <= 0)
        return;
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(width), x + w);
    const int y1 = std::min(static_cast<int>(height), y + h);
    for (int py = y0; py < y1; ++py)
        for (int px = x0; px < x1; ++px) {
            u32& d = rgba[static_cast<std::size_t>(py) * pitch + static_cast<std::size_t>(px)];
            d = blend(d, colour);
        }
}

void draw_text(u32* rgba, unsigned pitch, unsigned width, unsigned height, int x, int y,
               std::string_view text, const TextStyle& style) {
    if (g_layer.on) {
        if (style.scale == 0 || text.empty()) return;
        mix(2);
        mix(static_cast<std::uint32_t>(x) | (static_cast<std::uint64_t>(static_cast<std::uint32_t>(y)) << 32));
        mix(style.fg | (static_cast<std::uint64_t>(style.bg) << 32));
        mix(style.scale | (style.mixed_case ? 0x100u : 0u));
        for (char c : text) mix(static_cast<unsigned char>(c));
        if (!g_layer.buf) return;
        const int s = static_cast<int>(style.scale);
        if (style.bg) {
            const int bx = to_x(x - s), by = to_y(y - s);
            layer_rect(bx, by, to_x(x - s + static_cast<int>(text_width(text, style.scale)) + s) - bx,
                       to_y(y - s + static_cast<int>(text_height(style.scale)) + s) - by, style.bg);
        }
        // Cada pixel de la fuente, un bloque entero de la capa: el texto queda nitido. La posicion de
        // cada letra sigue la del cuadro (el largo del texto no cambia); solo el bloque se redondea.
        const int unit = std::max(1, static_cast<int>(std::lround(static_cast<float>(s) * g_layer.fy)));
        int pen = x;
        for (const char c : text) {
            if (const LowerGlyph* lg = find_lower(c, style.mixed_case)) {
                const int gx = to_x(pen), gy = to_y(y);
                for (unsigned row = 0; row < kCellHeight; ++row)
                    for (unsigned col = 0; col < kGlyphWidth; ++col)
                        if (lg->rows[row][col] == '#')
                            layer_rect(gx + static_cast<int>(col) * unit, gy + static_cast<int>(row) * unit, unit,
                                       unit, style.fg);
            } else if (const Glyph* g = find_glyph(c)) {
                const int gx = to_x(pen), gy = to_y(y);
                for (unsigned row = 0; row < kGlyphHeight; ++row)
                    for (unsigned col = 0; col < kGlyphWidth; ++col)
                        if (g->rows[row][col] == '#')
                            layer_rect(gx + static_cast<int>(col) * unit, gy + static_cast<int>(row) * unit, unit,
                                       unit, style.fg);
            }
            pen += static_cast<int>(kCellWidth) * s;
        }
        return;
    }
    if (!rgba || style.scale == 0 || text.empty())
        return;
    const int s = static_cast<int>(style.scale);
    if (style.bg) {
        // A one-pixel margin all round, so the text is never flush against its own panel edge.
        fill_rect(rgba, pitch, width, height, x - s, y - s,
                  static_cast<int>(text_width(text, style.scale)) + s,
                  static_cast<int>(text_height(style.scale)) + s, style.bg);
    }
    int pen = x;
    for (const char c : text) {
        if (const LowerGlyph* lg = find_lower(c, style.mixed_case)) {
            for (unsigned row = 0; row < kCellHeight; ++row)
                for (unsigned col = 0; col < kGlyphWidth; ++col)
                    if (lg->rows[row][col] == '#')
                        fill_rect(rgba, pitch, width, height, pen + static_cast<int>(col) * s,
                                  y + static_cast<int>(row) * s, s, s, style.fg);
            pen += static_cast<int>(kCellWidth) * s;
            continue;
        }
        const Glyph* g = find_glyph(c);
        if (g) {
            for (unsigned row = 0; row < kGlyphHeight; ++row)
                for (unsigned col = 0; col < kGlyphWidth; ++col) {
                    if (g->rows[row][col] != '#')
                        continue;
                    fill_rect(rgba, pitch, width, height, pen + static_cast<int>(col) * s,
                              y + static_cast<int>(row) * s, s, s, style.fg);
                }
        }
        pen += static_cast<int>(kCellWidth) * s;
    }
}

}  // namespace dream::render
