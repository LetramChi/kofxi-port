#!/usr/bin/env python3
"""Compara los .UNI de KOF XI PS2 (SLPS-25660) contra los de Atomiswave.

Reproduce las cifras de docs/plans/plan-port-ps2-uni.md:
  1. identidad por sección (AW vs PL y AW vs PLA),
  2. Sec22: mismos tiles 8x8, AW en orden Morton, PS2 lineal,
  3. Sec11: descriptores PS2 como "runs" verticales vs rejilla AW,
  4. Sec10: animaciones AW idénticas en PS2 + animaciones nuevas,
  5. opcodes A0xx de Sec4 que solo usan los personajes exclusivos de PS2.

Uso: python scripts/ps2/compare_ps2_uni.py [--aw fs_extracted] [--ps2 ps2_extracted/DATA]
"""
from __future__ import annotations

import argparse
from collections import Counter
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import (UNIFile, decode_tile_8x8, get_tile_refs,  # noqa: E402
                            parse_animation_table)
from audit_sec4_opcodes import parse_sec4_entries  # noqa: E402

LOGIC_SECTIONS = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 17, 18, 19, 20)
PS2_ONLY = range(0x29, 0x30)


def sections(data: bytes) -> dict[int, bytes]:
    n = struct.unpack_from("<I", data, 0)[0]
    table = []
    for i in range(n - 1):
        v = struct.unpack_from("<I", data, 8 + 4 * i)[0]
        if v == 0xFFFFFFFF:
            break
        table.append((v >> 24, v & 0xFFFFFF))
    table.sort(key=lambda e: e[1])
    out = {}
    for i, (sid, off) in enumerate(table):
        end = table[i + 1][1] if i + 1 < len(table) else len(data)
        out[sid] = data[off:end]
    return out


def trimmed(b: bytes) -> bytes:
    return b.rstrip(b"\xff\x00")


def tile_linear(buf: bytes, i: int) -> tuple:
    g = [[0] * 8 for _ in range(8)]
    for n in range(64):
        b = buf[i * 32 + n // 2]
        g[n // 8][n % 8] = b & 0xF if n % 2 == 0 else b >> 4
    return tuple(map(tuple, g))


def tile_morton(buf: bytes, i: int) -> tuple:
    return tuple(map(tuple, decode_tile_8x8(buf, i)))


def ps2_desc_grid(desc: bytes) -> dict:
    """Sec11 PS2: header u8[4] + registros u16[4] (tile, largo, col, fila)."""
    grid = {}
    for pos in range(4, len(desc) - 7, 8):
        tile, run, x, y = struct.unpack_from("<4H", desc, pos)
        for k in range(run):
            grid[(x, y + k)] = tile + k
    return grid


def aw_desc_grid(td) -> dict:
    u32 = td.format_byte1 in (0x00, 0x05, 0x07, 0x09)
    step = 4 if u32 else 2
    refs = get_tile_refs(td)
    grid, ri = {}, 0
    for col in range(td.width_units):
        mask = int.from_bytes(td.header[8 + col * step:8 + (col + 1) * step], "little")
        for row in range(td.height_units):
            if mask >> row & 1:
                if ri < len(refs):
                    grid[(col, row)] = refs[ri]
                ri += 1
    return grid


def anim_key(r) -> tuple:
    return (r.duration, r.flags, r.state, r.flags2, r.hitbox_mask, r.tile_ref,
            r.frame_id, r.xflags, r.extra,
            tuple((h.half_width, h.box_id, h.half_height, h.y_offset, h.extra1, h.extra2)
                  for h in r.hitboxes))


def find_ps2(ps2: Path, variant: str, cid: int) -> Path | None:
    for folder in (variant, variant + "2"):
        p = ps2 / folder / f"{cid:04X}.UNI"
        if p.exists():
            return p
    return None


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--aw", default=ROOT / "fs_extracted", type=Path)
    ap.add_argument("--ps2", default=ROOT / "ps2_extracted" / "DATA", type=Path)
    args = ap.parse_args()

    aw_files = {int(p.name[5:9], 16): p for p in sorted(args.aw.glob("*.UNI"))}
    ident = {"PL": Counter(), "PLA": Counter()}
    total = Counter()
    tiles = Counter()
    descs = Counter()
    anims = Counter()

    for cid, aw_path in aw_files.items():
        aw_raw = aw_path.read_bytes()
        aw = sections(aw_raw)
        for variant in ("PL", "PLA"):
            p = find_ps2(args.ps2, variant, cid)
            if p is None:
                continue
            ps = sections(p.read_bytes())
            for s in LOGIC_SECTIONS:
                if s in aw and s in ps:
                    if variant == "PL":
                        total[s] += 1
                    ident[variant][s] += trimmed(aw[s]) == trimmed(ps[s])
            if variant == "PLA" and 10 in aw and 10 in ps:
                a = {x.anim_id: x for x in parse_animation_table(aw[10])}
                b = {x.anim_id: x for x in parse_animation_table(ps[10])}
                anims["aw"] += len(a)
                anims["same"] += sum(1 for k in a if k in b and
                                     [anim_key(r) for r in a[k].records] ==
                                     [anim_key(r) for r in b[k].records])
                anims["new"] += len(set(b) - set(a))
            if variant != "PL":
                continue
            a22, b22 = aw[22], ps[22]
            at = [tile_morton(a22, i) for i in range(len(a22) // 32)]
            bt = [tile_linear(b22, i) for i in range(len(b22) // 32)]
            known = set(at)
            tiles["total"] += len(bt)
            tiles["same"] += sum(1 for x, y in zip(at, bt) if x == y)
            tiles["known"] += sum(1 for y in bt if y in known)
            tds = {t.index: t for t in UNIFile.parse(aw_raw).tile_descriptors}
            s11 = ps[11]
            cnt = struct.unpack_from("<I", s11, 0)[0]
            offs = list(struct.unpack_from(f"<{cnt}I", s11, 4)) + [len(s11)]
            for i in range(cnt):
                descs["total"] += 1
                if i in tds and aw_desc_grid(tds[i]) == ps2_desc_grid(s11[offs[i]:offs[i + 1]]):
                    descs["same"] += 1

    print("== Identidad de secciones lógicas (bytes, sin padding final)")
    print("sec  AW=PL  AW=PLA  total")
    for s in sorted(total):
        print(f"{s:3d}  {ident['PL'][s]:5d}  {ident['PLA'][s]:6d}  {total[s]:5d}")
    print(f"\n== Sec22 tiles PS2(lineal) == AW(Morton) en el mismo índice: "
          f"{tiles['same']}/{tiles['total']}; presentes en algún índice AW: {tiles['known']}")
    print(f"== Sec11 descriptores con rejilla idéntica: {descs['same']}/{descs['total']}")
    print(f"== Sec10 animaciones AW idénticas en PLA: {anims['same']}/{anims['aw']}"
          f" (+{anims['new']} nuevas en PS2)")

    def opcodes(paths):
        c = Counter()
        for p in paths:
            data = sections(p.read_bytes()).get(4, b"")
            for words in parse_sec4_entries(data):
                c.update(w for w in words if w >> 8 == 0xA0)
        return c
    aw_ops = opcodes(aw_files.values())
    new_ops = opcodes([p for cid in PS2_ONLY for v in ("PL", "PLA")
                       if (p := find_ps2(args.ps2, v, cid))])
    only = sorted(set(new_ops) - set(aw_ops))
    print("== Palabras A0xx en Sec4 de personajes solo-PS2 y nunca en AW:",
          " ".join(f"{o:#06x}" for o in only))


if __name__ == "__main__":
    main()
