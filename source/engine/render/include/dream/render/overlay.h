// Text drawn over the frame: the on-screen frame-rate counter, and anything else a development
// build wants to say without a console.
//
// Device-independent on purpose, like the rest of this layer. Stamping pixels into an RGBA buffer
// needs no Vulkan, so the glyphs are unit-tested on every CI runner instead of being judged by
// squinting at a screenshot. It also means the counter appears in screenshots and frame captures,
// which is what you want in a bug report: the picture says how fast it was going.
//
// The font is 5x7 in a 6x8 cell, upper case and digits only, which is what a counter needs and
// what the period's own hardware would have had.
#pragma once

#include <cstdint>
#include <string_view>

namespace dream::render {

constexpr unsigned kGlyphWidth = 5, kGlyphHeight = 7;
constexpr unsigned kCellWidth = 6, kCellHeight = 8;  // one pixel of gap, right and below

struct TextStyle {
    std::uint32_t fg = 0xFFFFFFFFu;  // RGBA, red in the low byte, as the framebuffer holds it
    std::uint32_t bg = 0xC0000000u;  // drawn behind the text so it reads over any picture
    unsigned scale = 2;              // whole-pixel scaling; the counter is unreadable at 1 on a
                                     // 1280x960 window and silly at 4 on a 640x480 one
    // 0.9.17: minusculas propias (las del port PS2: 5x7 con una octava fila para las colas de g, j, p, q, y,
    // dentro del espacio de la celda). Sin esto, como siempre, todo en mayusculas.
    bool mixed_case = false;
};

// Pixels a string occupies, including the cell gap after the last glyph.
unsigned text_width(std::string_view text, unsigned scale);
unsigned text_height(unsigned scale);

// Fills a rectangle, clipped to the buffer. `pitch` is pixels per row.
void fill_rect(std::uint32_t* rgba, unsigned pitch, unsigned width, unsigned height, int x, int y,
               int w, int h, std::uint32_t colour);

// Draws `text` with its top-left corner at (x, y), clipped to the buffer. Characters the font does
// not carry are drawn as a blank cell rather than dropped, so a string's width never depends on
// what is in it. Lower case is folded to upper unless the style asks for mixed case.
void draw_text(std::uint32_t* rgba, unsigned pitch, unsigned width, unsigned height, int x, int y,
               std::string_view text, const TextStyle& style = {});

// Capa de texto nitido (KOF XI, fase 10.3). Entre begin_layer() y end_layer(), fill_rect() y
// draw_text() no tocan el buffer que reciben: dibujan en `layer`, una imagen RGBA premultiplicada de
// layer_w x layer_h (la resolucion a la que la ventana muestra el cuadro), convirtiendo las
// coordenadas del cuadro (frame_w x frame_h, las que siguen usando los menus) a las de la capa. Cada
// pixel de la fuente queda como un bloque entero de la capa, asi que el texto se ve nitido a cualquier
// tamano de ventana y no lo suaviza el filtro de la imagen. Con layer == nullptr no se dibuja nada:
// solo se calcula la huella de lo que se dibujaria, para no volver a dibujar ni subir a la GPU una
// capa que no cambio. end_layer() devuelve esa huella.
void begin_layer(std::uint32_t* layer, unsigned layer_w, unsigned layer_h, unsigned frame_w,
                 unsigned frame_h);
// 9.13: dentro de una capa abierta, desde ahora el cuadro (frame_w x frame_h) se dibuja en el rectangulo
// de la capa que empieza en (origin_x, origin_y) y mide used_w x used_h. Sirve para que el menu use toda la
// ventana a su resolucion (1:1) y lo demas siga sobre el cuadro 4:3 del juego.
void set_layer_view(int origin_x, int origin_y, unsigned used_w, unsigned used_h, unsigned frame_w, unsigned frame_h);
std::uint64_t end_layer();

}  // namespace dream::render
