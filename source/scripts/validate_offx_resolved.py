#!/usr/bin/env python3
import sys

sys.path.insert(0, "/home/tortita/Coding/kofxi_aw_modding/src")
from pal_uni_parser import UNIFile, parse_animation_table

ASH_UNI = "/home/tortita/Coding/kofxi_aw_modding/rom_samples/personajes/0004_0000.UNI"
CAPTURES = [
    "/home/tortita/Coding/kofxi_aw_modding/rom_samples/offset_capture_ash_20260820.tsv",
    "/home/tortita/Coding/kofxi_aw_modding/rom_samples/offset_capture_ash_facing_20260821.tsv",
]

data = open(ASH_UNI, "rb").read()
uni = UNIFile.parse(data)
sec10 = uni.sections[10]

anims = parse_animation_table(sec10.data)
print(f"{len(anims)} animaciones parseadas")

# frame_id -> set of (draw_x-1024) values seen across all records
frame_id_to_xoff = {}
for anim in anims:
    for rec in anim.records:
        xoff = rec.tile_ref - 1024
        frame_id_to_xoff.setdefault(rec.frame_id, set()).add(xoff)

print(f"{len(frame_id_to_xoff)} frame_id distintos con draw_x conocido\n")

rows = []
for path in CAPTURES:
    for line in open(path):
        parts = line.strip().split("\t")
        if len(parts) < 5:
            continue
        action = int(parts[1].split("=")[1])
        animidx = int(parts[2].split("=")[1])
        offx = int(parts[3].split("=")[1])
        rows.append((action, animidx, offx))

seen = {}
for action, animidx, offx in rows:
    seen[(action, animidx)] = offx

print(f"{len(seen)} pares (action, animIdx) unicos capturados\n")

matches = 0
mismatches = 0
missing = 0
for (action, animidx), offx in sorted(seen.items(), key=lambda kv: kv[0][1]):
    candidates = frame_id_to_xoff.get(animidx)
    if candidates is None:
        print(f"action={action:3d} animIdx={animidx:4d}  offX_runtime={offx:4d}  -> frame_id NO ENCONTRADO en Sec10")
        missing += 1
        continue
    ok = offx in candidates
    marker = "OK" if ok else "MISMATCH"
    if ok:
        matches += 1
    else:
        mismatches += 1
    print(f"action={action:3d} animIdx={animidx:4d}  offX_runtime={offx:4d}  draw_x-1024_candidatos={sorted(candidates)}  {marker}")

print(f"\n=== resumen: {matches} match, {mismatches} mismatch, {missing} frame_id no encontrado (de {len(seen)}) ===")
