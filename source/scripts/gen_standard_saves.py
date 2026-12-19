#!/usr/bin/env python3
"""Genera recomp/devices/kofxi_net_saves_data.inc desde recomp/defaults/standard/*.bin (0.9.26.1).

Respaldos de la placa del port: los que se usan siempre en red y en una instalacion nueva. Se guardan como
tramos distintos de 0xFF (el resto de los 128 KB es 0xFF). Uso: python3 scripts/gen_standard_saves.py
"""
import pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "recomp/defaults/standard"
OUT = ROOT / "recomp/devices/kofxi_net_saves_data.inc"
FILES = [("aw_bios_flash.bin", "kAwFlash"), ("console.bin", "kConsole")]

def runs(d):
    out, i = [], 0
    while i < len(d):
        if d[i] == 0xFF:
            i += 1
            continue
        j = i
        while j < len(d) and not (d[j] == 0xFF and d[j:j + 16] == b"\xff" * 16):
            j += 1
        out.append((i, d[i:j]))
        i = j
    return out

lines = ["// Generado por scripts/gen_standard_saves.py desde recomp/defaults/standard/. No editar a mano.", ""]
for name, sym in FILES:
    d = (SRC / name).read_bytes()
    if len(d) != 131072:
        sys.exit(f"{name}: {len(d)} bytes (se esperaban 131072)")
    rs = runs(d)
    blob = b"".join(r[1] for r in rs)
    lines.append(f"// {name}: {len(rs)} tramos, {len(blob)} bytes")
    lines.append(f"const SaveRun {sym}Runs[] = {{" + ", ".join(f"{{0x{o:05X}u, {len(b)}u}}" for o, b in rs) + "};")
    lines.append(f"const unsigned char {sym}Bytes[] = {{")
    for k in range(0, len(blob), 24):
        lines.append("    " + ", ".join(f"0x{x:02X}" for x in blob[k:k + 24]) + ",")
    lines.append("};")
    lines.append("")
OUT.write_text("\n".join(lines))
print(f"escrito {OUT}")
