#!/usr/bin/env python3
"""Aplica el overlay de revancha a runtime/boot/boot_main.cpp.

El parche 0074 se aplicaba con `patch`, pero BSD patch (macOS) rechazaba todos
los hunks. Este script hace las mismas seis ediciones con anclas únicas y es
idempotente. Se ejecuta sobre la copia del staging de CMake, nunca sobre el
submódulo.
"""
from __future__ import annotations

import sys
from pathlib import Path

INCLUDE_ANCHOR = '#include "kofxi_cheats.h"\n'
INCLUDE_LINE = '#include "kofxi_rematch.h"\n'
GLOBALS = (
    "\n"
    "// Texto que el runtime de dispositivos publica para el menú de revancha (0x0308). Se copia y se\n"
    "// dibuja sobre el frame solo en la build con ventana; en headless el string no se muestra.\n"
    "std::string g_rematch_overlay;\n"
    'void rematch_overlay_sink(const char* text) { g_rematch_overlay = text ? text : ""; }\n'
)
PRESENT_OLD = "            if (show_fps || menu.is_open() || system.is_open())\n"
PRESENT_NEW = (
    "            if (show_fps || menu.is_open() || system.is_open() || !g_rematch_overlay.empty())\n"
)
DRAW_ANCHOR = (
    "                                     if (show_fps)\n"
    "                                         draw_counter(px, w, h);\n"
)
DRAW_CALL = (
    "                                     if (!g_rematch_overlay.empty())\n"
    "                                         draw_rematch_overlay(px, w, h);\n"
)
SCREENSHOT_ANCHOR = "    void screenshot() {\n"
METHOD = '''    // Menú mínimo de revancha: una línea con las opciones, dibujada por el host sobre el frame.
    // No ocupa RAM del guest ni espacio del ejecutable; solo existe en la build con ventana.
    void draw_rematch_overlay(std::uint32_t* px, std::uint32_t w, std::uint32_t h) {
        if (g_rematch_overlay.empty())
            return;
        dream::render::TextStyle style;
        style.scale = std::max(2u, 2u * (w / kGuestWidth));
        style.fg = 0xFFFFFFFFu;
        style.bg = 0xC0000000u;
        const int margin = static_cast<int>(4 * style.scale);
        const unsigned text_w = dream::render::text_width(g_rematch_overlay, style.scale);
        const unsigned text_h = dream::render::text_height(style.scale);
        dream::render::fill_rect(px, w, w, h, margin - 4, margin - 4,
                                 static_cast<int>(text_w + 8), static_cast<int>(text_h + 8),
                                 0xC0000000u);
        dream::render::draw_text(px, w, w, h, margin, margin, g_rematch_overlay, style);
    }

'''
REGISTER_ANCHOR = (
    "    kofxi_register_devices(sys);  // KOF XI: AW cartridge + G1 GD-DMA, mapped before the G1 stub\n"
)
REGISTER_LINE = (
    "    kofxi::set_rematch_overlay_sink(rematch_overlay_sink);  // menú de revancha en ventana\n"
)
VBLANK_ANCHOR = "        kofxi_direct_entry_vblank(sys);\n"
VBLANK_LINE = (
    "        // Menú de revancha (M1): votos/fichas/timeout una vez por vblank.\n"
    "        kofxi::rematch_menu_vblank(sys.spg.frames(), sys.memory);\n"
)


def replace_once(text: str, old: str, new: str) -> tuple[str, bool]:
    count = text.count(old)
    if count == 0:
        return text, False
    if count != 1:
        raise SystemExit(f"error: ancla repetida {count} veces: {old!r}")
    return text.replace(old, new, 1), True


def main() -> int:
    if len(sys.argv) != 2:
        print("uso: apply_rematch_overlay.py <ruta/boot_main.cpp>", file=sys.stderr)
        return 2
    path = Path(sys.argv[1])
    text = path.read_text(encoding="utf-8")

    if "g_rematch_overlay" in text:
        print(f"overlay de revancha ya presente en {path}")
        return 0

    if INCLUDE_LINE not in text:
        text, ok = replace_once(text, INCLUDE_ANCHOR, INCLUDE_ANCHOR + INCLUDE_LINE + GLOBALS)
        if not ok:
            print(f"error: no encuentro el ancla {INCLUDE_ANCHOR!r}", file=sys.stderr)
            return 1
    elif "std::string g_rematch_overlay;" not in text:
        text, ok = replace_once(text, INCLUDE_LINE, INCLUDE_LINE + GLOBALS)
        if not ok:
            print("error: no encuentro el include de rematch", file=sys.stderr)
            return 1

    text, ok = replace_once(text, PRESENT_OLD, PRESENT_NEW)
    if not ok:
        print(f"error: no encuentro el ancla {PRESENT_OLD!r}", file=sys.stderr)
        return 1

    text, ok = replace_once(text, DRAW_ANCHOR, DRAW_ANCHOR + DRAW_CALL)
    if not ok:
        print(f"error: no encuentro el ancla de draw_counter", file=sys.stderr)
        return 1

    text, ok = replace_once(text, SCREENSHOT_ANCHOR, METHOD + SCREENSHOT_ANCHOR)
    if not ok:
        print(f"error: no encuentro el ancla {SCREENSHOT_ANCHOR!r}", file=sys.stderr)
        return 1

    text, ok = replace_once(text, REGISTER_ANCHOR, REGISTER_ANCHOR + REGISTER_LINE)
    if not ok:
        print(f"error: no encuentro el ancla de kofxi_register_devices", file=sys.stderr)
        return 1

    text, ok = replace_once(text, VBLANK_ANCHOR, VBLANK_ANCHOR + VBLANK_LINE)
    if not ok:
        print(f"error: no encuentro el ancla de kofxi_direct_entry_vblank", file=sys.stderr)
        return 1

    path.write_text(text, encoding="utf-8", newline="\n")
    print(f"overlay de revancha aplicado a {path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
