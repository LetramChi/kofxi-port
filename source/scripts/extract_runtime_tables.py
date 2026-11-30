#!/usr/bin/env python3
"""Extrae del runtime las dos tablas constantes que el Sec4 necesita.

El Sec4 (el script de la acción) se descifra con dos tablas que el juego
construye en RAM y que **no** están en el UNI:

| tabla | dirección | para qué |
|---|---|---|
| handlers | `0x8C12B0B0` | opcode → handler (el handler dice cuántos operandos consume) |
| primaria | `0x8C12A850` | los "extras" del descriptor de cada hitbox |

La primera ya se usa en `src/pal_uni_parser.py` (`_PRIMARY_WIDTH`): el índice
del descriptor (`(word3 >> 12) & 0xF`) elige el ancho de sus extras.

Este script las vuelca a `data/` para poder derivar el mapa
acción → registro **desde los ficheros**, sin depender del runtime.

    python3 scripts/extract_runtime_tables.py --out data
"""
from __future__ import annotations

import argparse
import json
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = 0x8C000000

# Tablas y su tamano (en entradas de 4 bytes).
TABLES = {
    "sec4_handlers": (0x8C12B0B0, 4096),
    "sec4_primary": (0x8C12A850, 4096),
}


def capture(character: str, out_root: Path) -> bytes | None:
    lines = ["version = 1", "seed = 3", "duration_frames = 160",
             "boot_timeout_frames = 40000", "",
             "[p1]", f'team = ["{character}", "terry", "shen-woo"]',
             'order = "ABC"', "leader = 1", "",
             "[p2]", 'team = ["oswald", "gato", "ryo"]', 'order = "ABC"', "leader = 1", "",
             "[[captures]]", "at = 100", 'label = "tablas"']
    out = out_root / character
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    (out / "scenario.toml").write_text("\n".join(lines))
    env = dict(os.environ)
    env["TMPDIR"] = os.path.expanduser("~/.cache/kofxi-tmp")
    proc = subprocess.run(
        [sys.executable, str(ROOT / "scripts/run_recomp_versus.py"), "--headless",
         "--scenario", str(out / "scenario.toml"),
         "--uni-probe", str(ROOT / "fs_extracted/0044_0014.UNI"),
         "--uni-first", "0", "--uni-last", "159", "--out", str(out / "run")],
        cwd=ROOT, capture_output=True, text=True, env=env)
    if proc.returncode != 0:
        print("la ejecución falló", file=sys.stderr)
        return None
    captures = sorted((out / "run").glob("capture-*.ram"))
    if not captures:
        return None
    return captures[0].read_bytes()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--character", default="ash")
    ap.add_argument("--out", type=Path, default=ROOT / "data")
    ap.add_argument("--out-root", type=Path,
                    default=Path("/tmp/opencode/runtime_tables"))
    args = ap.parse_args()
    ram = capture(args.character, args.out_root)
    if ram is None:
        return 1
    args.out.mkdir(parents=True, exist_ok=True)
    summary = {}
    for name, (address, entries) in TABLES.items():
        start = address - BASE
        block = ram[start:start + entries * 4]
        if len(block) < entries * 4:
            print(f"{name}: fuera de la imagen", file=sys.stderr)
            continue
        target = args.out / f"{name}.bin"
        target.write_bytes(block)
        used = sum(1 for i in range(entries)
                   if struct.unpack_from("<I", block, i * 4)[0] != 0)
        summary[name] = {"address": f"0x{address:08X}", "entries": entries,
                         "non_zero": used, "file": target.name}
        print(f"{name}: 0x{address:08X}, {used} entradas con valor -> {target}")
    (args.out / "runtime_tables.json").write_text(json.dumps(summary, indent=2) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
