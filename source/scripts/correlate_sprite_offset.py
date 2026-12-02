#!/usr/bin/env python3
"""
correlate_sprite_offset.py — Objetivo A del plan Flycast: localizar dónde el
archivo UNI codifica el offset de dibujo del sprite (spriteOffsetX/Y del
runtime, +0x2A8/+0x2AA), para anclar los sprites pixel-perfect en el viewer.

Usa el anim_log YA capturado (Oswald) como ground truth:
  (frame_id = animFrameIndex) -> (spriteOffsetX, spriteOffsetY)
y lo correlaciona contra el header del TileDescriptor[frame_id] (Sección 11),
que describe el layout/posición del sprite.

No requiere el emulador: trabaja sobre datos existentes.
"""
import argparse
import json
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

DEFAULT_LOG = ROOT / "memorysnapshots" / "sessions" / "anim_20260408_192027" / "anim_log.ndjson"
DEFAULT_UNI = ROOT / "rom_samples" / "personajes" / "0006_0001.UNI"   # Oswald = charID 0x01


def load_ground_truth(path):
    """frame_id -> (offX, offY) usando el valor más frecuente por frame.

    Acepta tanto el formato viejo (`animFrame`) como el v3 (`frame_id`)."""
    by_af = defaultdict(list)
    for line in open(path):
        r = json.loads(line)
        fid = r.get("frame_id", r.get("animFrame"))
        by_af[fid].append((r["spriteOffsetX"], r["spriteOffsetY"]))
    return {af: Counter(v).most_common(1)[0][0] for af, v in by_af.items()}


def s8(b):
    return b - 256 if b >= 128 else b


def correlate(gt, tds, getter, label):
    """Para cada (posición, interpretación, factor) cuenta matches con offX/offY."""
    # candidatos de transformación: valor crudo del campo -> offset runtime
    factors = [("v", lambda v: v), ("-v", lambda v: -v),
               ("2v", lambda v: 2 * v), ("-2v", lambda v: -2 * v),
               ("v/2", lambda v: v // 2 if v % 2 == 0 else None)]
    best = []  # (matches, total, pos, kind, factor_name, axis)
    # tamaño del campo a inspeccionar
    sample = getter(tds[0])
    n = len(sample)
    for axis, idx in (("X", 0), ("Y", 1)):
        for kind, width in (("s8", 1), ("s16", 2)):
            for pos in range(0, n - width + 1):
                for fname, fn in factors:
                    hits = total = 0
                    for fid, off in gt.items():
                        if not (0 <= fid < len(tds)):
                            continue
                        raw = getter(tds[fid])
                        if pos + width > len(raw):
                            continue
                        if kind == "s8":
                            val = s8(raw[pos])
                        else:
                            val = struct.unpack_from("<h", raw, pos)[0]
                        tv = fn(val)
                        if tv is None:
                            continue
                        total += 1
                        if tv == off[idx]:
                            hits += 1
                    if total >= len(gt) * 0.5 and hits >= total * 0.7:
                        best.append((hits, total, pos, kind, fname, axis))
    best.sort(reverse=True)
    print(f"\n=== {label} ===")
    if not best:
        print("  sin correlación fuerte")
    for hits, total, pos, kind, fname, axis in best[:8]:
        print(f"  off{axis}: header[{pos}] {kind} × «{fname}» → {hits}/{total} "
              f"({100*hits/total:.0f}%)")
    return best


def main():
    ap = argparse.ArgumentParser(description="Correlaciona spriteOffsetX/Y con el UNI")
    ap.add_argument("--log", default=str(DEFAULT_LOG),
                    help="NDJSON de captura (anim_log viejo o capture v3)")
    ap.add_argument("--uni", default=str(DEFAULT_UNI),
                    help="archivo .UNI del personaje capturado")
    args = ap.parse_args()

    gt = load_ground_truth(args.log)
    print(f"ground truth: {len(gt)} frame_ids con spriteOffset  ({Path(args.log).name})")
    uni = UNIFile.parse(Path(args.uni).read_bytes())
    tds = uni.tile_descriptors
    print(f"UNI {Path(args.uni).name}: {len(tds)} TileDescriptors")

    # cobertura: cuántos frame_ids caen dentro del rango de TDs
    inrange = [f for f in gt if 0 <= f < len(tds)]
    print(f"frame_ids dentro de rango de TDs: {len(inrange)}/{len(gt)}")

    # candidato 1: header de 28 bytes del TileDescriptor
    correlate(gt, tds, lambda td: td.header, "TileDescriptor.header (28B)")

    # candidato 2: ¿offset derivado de width/height units? + ajuste fino
    print("\n=== offY vs -hu*8 y offX vs -wu*8 (buscar el ajuste) ===")
    print(f"  {'fid':>4} {'off':>12} {'wu':>3} {'hu':>3} {'offX+wu*4':>9} {'offY+hu*8':>9}")
    for fid in sorted(inrange):
        td = tds[fid]
        ox, oy = gt[fid]
        print(f"  {fid:>4} {str((ox,oy)):>12} {td.width_units:>3} {td.height_units:>3} "
              f"{ox + td.width_units*4:>9} {oy + td.height_units*8:>9}")

    # dump crudo del header del TD para los frame_ids con offset conocido
    print("\n=== dump TD.header (s16 LE | BE) de frame_ids clave ===")
    for fid in (0, 3, 4, 33, 63, 76, 102, 193):
        if fid >= len(tds):
            continue
        h = tds[fid].header
        le = [struct.unpack_from("<h", h, p)[0] for p in range(0, len(h)-1, 2)]
        print(f"  fid {fid:3d} off={gt.get(fid)}  hdr_s16_LE={le}")


if __name__ == "__main__":
    main()
