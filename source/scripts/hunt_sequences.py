#!/usr/bin/env python3
"""
hunt_sequences.py — Busca dónde están codificadas las secuencias de frames
de animación dentro del UNI de Oswald, usando como ground truth los rangos
action->animFrame observados en runtime (anim_log.ndjson).

Estrategia: para cada sección del UNI, buscar progresiones de los valores
objetivo (como u8, en orden, con stride acotado entre valores consecutivos).
"""
import json
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

OSWALD_UNI = ROOT / "rom_samples" / "personajes" / "0006_0001.UNI"
ANIM_LOG = ROOT / "memorysnapshots" / "sessions" / "anim_20260408_192027" / "anim_log.ndjson"

# Secuencias objetivo (action -> frames completos asumiendo rango continuo)
TARGETS = {
    2: list(range(63, 69)),       # walk forward 63-68
    107: list(range(235, 243)),   # 235-242
    90: list(range(193, 198)),    # 193-197
    93: list(range(211, 216)),    # 211-215
    12: list(range(78, 83)),      # 78-82
    47: list(range(102, 105)),    # 102-104
    1: list(range(33, 36)),       # walk back 33-35
}


def hunt_u8_progression(data, target, max_stride=8):
    """Busca target (lista de u8) en orden con separación <= max_stride bytes.
    Devuelve lista de (start_pos, positions)."""
    hits = []
    first = target[0]
    n = len(data)
    for pos in range(n):
        if data[pos] != first:
            continue
        positions = [pos]
        cur = pos
        ok = True
        for val in target[1:]:
            found = -1
            for d in range(1, max_stride + 1):
                if cur + d < n and data[cur + d] == val:
                    found = cur + d
                    break
            if found < 0:
                ok = False
                break
            positions.append(found)
            cur = found
        if ok:
            hits.append((pos, positions))
    return hits


def hexdump(data, start, length=48):
    out = []
    for base in range(start, min(start + length, len(data)), 16):
        chunk = data[base:base + 16]
        out.append(f"    +{base:05X}: " + " ".join(f"{b:02X}" for b in chunk))
    return "\n".join(out)


def main():
    uni = UNIFile.parse(OSWALD_UNI.read_bytes())
    print("Secciones:", {sid: s.size for sid, s in sorted(uni.sections.items())})

    for act, target in sorted(TARGETS.items()):
        print(f"\n### action {act}: buscando secuencia {target}")
        for sid in sorted(uni.sections):
            if sid in (13, 15, 22, 11):  # sprites/píxeles: irrelevantes
                continue
            data = uni.sections[sid].data
            hits = hunt_u8_progression(data, target)
            for pos, positions in hits[:4]:
                strides = [positions[i + 1] - positions[i] for i in range(len(positions) - 1)]
                print(f"  Sec {sid:2d} @ +0x{pos:05X} strides={strides}")
                print(hexdump(data, max(0, pos - 8), 64))


if __name__ == "__main__":
    main()
