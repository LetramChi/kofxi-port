#!/usr/bin/env python3
"""
KOF XI Sprite Viewer — Web-based viewer for PAL+UNI character data.

Usage:
    python src/sprite_viewer.py [fs_extracted_dir] [host] [port]

Runs a local HTTP server for the viewer.
"""

import os
import sys
import json
import glob
import io
import base64
import struct
import socket
from http.server import HTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import webbrowser

from pal_uni_parser import (
    PALFile, UNIFile, Palette, TileDescriptor,
    load_character, render_sprite, get_tile_refs,
    decode_tile_8x8,
)

# ---------------------------------------------------------------------------
# Character name table (KOF XI roster order by char_index)
# ---------------------------------------------------------------------------
CHAR_NAMES = {
    0x00: "Ash Crimson",
    0x01: "Oswald",
    0x02: "Shen Woo",
    0x03: "Elisabeth Blanctorche",
    0x04: "Duo Lon",
    0x05: "Benimaru Nikaido",
    0x06: "Terry Bogard",
    0x07: "Kim Kaphwan",
    0x08: "Duck King",
    0x09: "Ryo Sakazaki",
    0x0A: "Yuri Sakazaki",
    0x0B: "King",
    0x0C: "B. Jenet",
    0x0D: "Gato",
    0x0E: "Tizoc / The Griffon",
    0x0F: "Ralf Jones",
    0x10: "Clark Still",
    0x11: "Whip",
    0x12: "Athena Asamiya",
    0x13: "Kensou",
    0x14: "Momoko",
    0x15: "Vanessa",
    0x16: "Blue Mary",
    0x17: "Ramon",
    0x18: "Malin",
    0x19: "Kasumi Todoh",
    0x1A: "Eiji Kisaragi",
    0x1B: "K'",
    0x1C: "Kula Diamond",
    0x1D: "Maxima",
    0x1E: "Kyo Kusanagi",
    0x1F: "Iori Yagami",
    0x20: "Shingo Yabuki",
    0x21: "Gai Tendo",
    0x22: "Hayate",
    0x23: "Adel Bernstein",
    0x24: "Silber",
    0x25: "Jyazu",
    0x26: "Shion",
    0x27: "Magaki",
}

# ---------------------------------------------------------------------------
# Globals
# ---------------------------------------------------------------------------
FS_DIR = "fs_extracted"
char_cache = {}


def get_char_pairs():
    """Scan fs_extracted for PAL+UNI pairs and return list of (char_idx_hex, pal_path, uni_path)."""
    pairs = []
    pal_files = sorted(glob.glob(os.path.join(FS_DIR, "*.PAL")))
    for pal_path in pal_files:
        basename = os.path.basename(pal_path)
        # filename format: NNNN_XXXX.PAL where XXXX is hex char index
        parts = basename.replace(".PAL", "").split("_")
        if len(parts) != 2:
            continue
        file_idx = int(parts[0])
        char_hex = parts[1]
        # UNI file is file_idx + 1
        uni_name = "%04d_%s.UNI" % (file_idx + 1, char_hex)
        uni_path = os.path.join(FS_DIR, uni_name)
        if os.path.exists(uni_path):
            pairs.append((char_hex, pal_path, uni_path))
    return pairs


def get_character(char_hex):
    """Load character data (cached)."""
    if char_hex not in char_cache:
        pairs = get_char_pairs()
        for ch, pp, up in pairs:
            if ch == char_hex:
                char_cache[char_hex] = load_character(pp, up, int(char_hex, 16))
                break
    return char_cache.get(char_hex)


def sprite_to_base64(td, pixel_data, palette):
    """Render sprite as base64-encoded PNG."""
    img = render_sprite(td, pixel_data, palette)
    if img is None:
        return None
    buf = io.BytesIO()
    img.save(buf, format="PNG")
    return base64.b64encode(buf.getvalue()).decode("ascii")


# ---------------------------------------------------------------------------
# HTTP Handler
# ---------------------------------------------------------------------------
class ViewerHandler(BaseHTTPRequestHandler):

    def log_message(self, format, *args):
        pass  # Suppress request logging

    def _json(self, obj, status=200):
        body = json.dumps(obj).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _png(self, data):
        self.send_response(200)
        self.send_header("Content-Type", "image/png")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def _html(self, html):
        body = html.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def _static(self, filepath):
        """Serve a file from the static/ directory."""
        ext_map = {
            ".html": "text/html; charset=utf-8",
            ".css": "text/css; charset=utf-8",
            ".js": "application/javascript; charset=utf-8",
            ".png": "image/png",
            ".svg": "image/svg+xml",
        }
        ext = os.path.splitext(filepath)[1].lower()
        content_type = ext_map.get(ext, "application/octet-stream")

        static_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "static")
        # Sanitize: resolve and ensure path stays inside static_dir
        full_path = os.path.realpath(os.path.join(static_dir, filepath))
        if not full_path.startswith(os.path.realpath(static_dir)):
            self.send_response(403)
            self.end_headers()
            return
        if not os.path.isfile(full_path):
            self.send_response(404)
            self.end_headers()
            return

        with open(full_path, "rb") as f:
            data = f.read()
        self.send_response(200)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        parsed = urlparse(self.path)
        path = parsed.path
        params = parse_qs(parsed.query)

        if path == "/":
            self._static("index.html")

        elif path.startswith("/static/"):
            self._static(path[len("/static/"):])

        elif path == "/api/characters":
            pairs = get_char_pairs()
            chars = []
            for ch, pp, up in pairs:
                idx = int(ch, 16)
                name = CHAR_NAMES.get(idx, "Character 0x%s" % ch.upper())
                chars.append({"hex": ch, "index": idx, "name": name})
            self._json(chars)

        elif path == "/api/character_info":
            ch = params.get("char", [None])[0]
            if not ch:
                self._json({"error": "Missing char param"}, 400)
                return
            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = char.uni_file
            info = {
                "char_hex": ch,
                "char_index": char.char_index,
                "name": CHAR_NAMES.get(char.char_index, "Unknown"),
                "num_palettes": len(char.pal_file.palettes),
                "num_tiles": len(uni.tile_descriptors),
                "num_frames": len(uni.frame_offsets),
                "sections": {str(sid): {"offset": s.offset, "size": s.size}
                             for sid, s in sorted(uni.sections.items())},
                "tiles_summary": [
                    {
                        "index": td.index,
                        "wu": td.width_units,
                        "hu": td.height_units,
                        "fmt0": td.format_byte0,
                        "fmt1": td.format_byte1,
                        "num_refs": len(get_tile_refs(td)),
                    }
                    for td in uni.tile_descriptors
                ],
            }
            self._json(info)

        elif path == "/api/sprite":
            ch = params.get("char", [None])[0]
            td_idx = int(params.get("td", ["0"])[0])
            pal_param = params.get("pal", ["auto"])[0]
            scale = int(params.get("scale", ["2"])[0])
            scale = max(1, min(scale, 8))

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            uni = char.uni_file
            if td_idx < 0 or td_idx >= len(uni.tile_descriptors):
                self._json({"error": "Invalid tile descriptor index"}, 400)
                return

            td = uni.tile_descriptors[td_idx]
            # Use fmt0 as default palette when pal=auto
            if pal_param == "auto":
                pal_idx = td.format_byte0
            else:
                pal_idx = int(pal_param)
            if pal_idx < 0 or pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0

            s22 = uni.sections.get(22)
            if not s22:
                self._json({"error": "No pixel data section"}, 500)
                return

            img = render_sprite(td, s22.data, char.pal_file.palettes[pal_idx])
            if img is None:
                self._json({"error": "Could not render sprite"}, 500)
                return

            if scale > 1:
                from PIL import Image
                img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)

            buf = io.BytesIO()
            img.save(buf, format="PNG")
            self._png(buf.getvalue())

        elif path == "/api/sprite_sheet":
            ch = params.get("char", [None])[0]
            pal_param = params.get("pal", ["auto"])[0]
            start = int(params.get("start", ["0"])[0])
            count = int(params.get("count", ["50"])[0])
            count = min(count, 200)

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return

            uni = char.uni_file
            s22 = uni.sections.get(22)
            if not s22:
                self._json({"error": "No pixel data"}, 500)
                return

            # Parse palette param: "auto" uses per-TD fmt0, number uses fixed palette
            use_auto_pal = (pal_param == "auto")
            if not use_auto_pal:
                fixed_pal_idx = int(pal_param)
                if fixed_pal_idx >= len(char.pal_file.palettes):
                    fixed_pal_idx = 0

            tds = uni.tile_descriptors[start:start + count]
            sprites = []
            for td in tds:
                if use_auto_pal:
                    pi = td.format_byte0 if td.format_byte0 < len(char.pal_file.palettes) else 0
                else:
                    pi = fixed_pal_idx
                pal = char.pal_file.palettes[pi]
                b64 = sprite_to_base64(td, s22.data, pal)
                sprites.append({
                    "index": td.index,
                    "wu": td.width_units,
                    "hu": td.height_units,
                    "fmt1": td.format_byte1,
                    "image": b64,
                })
            self._json({"sprites": sprites, "total": len(uni.tile_descriptors)})

        elif path == "/api/palette_preview":
            ch = params.get("char", [None])[0]
            pal_idx = int(params.get("pal", ["0"])[0])

            char = get_character(ch)
            if not char:
                self._json({"error": "Character not found"}, 404)
                return
            if pal_idx >= len(char.pal_file.palettes):
                pal_idx = 0

            colors = char.pal_file.palettes[pal_idx].to_rgba()
            hex_colors = []
            for r, g, b, a in colors:
                if a == 0:
                    hex_colors.append("transparent")
                else:
                    hex_colors.append("#%02x%02x%02x" % (r, g, b))
            self._json({"palette_index": pal_idx, "colors": hex_colors})

        else:
            self.send_response(404)
            self.end_headers()



# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def main():
    global FS_DIR

    if len(sys.argv) > 1:
        FS_DIR = sys.argv[1]

    if not os.path.isdir(FS_DIR):
        print("Error: Directory '%s' not found." % FS_DIR)
        print("Usage: python src/sprite_viewer.py [fs_extracted_dir] [host] [port]")
        sys.exit(1)

    pairs = get_char_pairs()
    print("Found %d character pairs in %s" % (len(pairs), FS_DIR))

    host = sys.argv[2] if len(sys.argv) > 2 else os.environ.get("KOFXI_HOST", "0.0.0.0")
    port = int(sys.argv[3]) if len(sys.argv) > 3 else 8271
    server = HTTPServer((host, port), ViewerHandler)
    server.socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    url = "http://%s:%d" % (host, port)
    print("Starting viewer at %s" % url)
    print("Press Ctrl+C to stop.\n")

    open_browser = os.environ.get("KOFXI_OPEN_BROWSER", "0").lower() in ("1", "true", "yes")
    if open_browser:
        open_url = "http://127.0.0.1:%d" % port if host == "0.0.0.0" else url
        try:
            webbrowser.open(open_url)
        except Exception:
            pass

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nStopping.")
        server.server_close()


if __name__ == "__main__":
    main()
