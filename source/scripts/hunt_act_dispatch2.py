#!/usr/bin/env python3
"""
hunt_act_dispatch2.py — Búsqueda rápida de la tabla actionID -> entrada Sec4
sobre el ARCHIVO UNI COMPLETO (y el ejecutable), anclando por el par más
distintivo y verificando el resto.

Codificaciones probadas por valor:
  idx      = índice de entrada
  idx2     = índice × 2
  rawoff   = offs[entry] - base   (u16 tal como está en la tabla de Sec4)
  absoff   = offs[entry]          (offset dentro de Sec4)
  fileoff  = offset absoluto en el archivo
"""
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

CAP = ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428"
FILES = {"Ash": "0004_0000.UNI", "Oswald": "0006_0001.UNI", "Shen": "0008_0002.UNI"}
EXE = ROOT / "rom_samples" / "ejecutable" / "ax3201p01.fmem1.dec_original"


def hunt(raw, pairs, enc_fn, stride, width, tolerance=0.9):
    """pairs: [(act, value)]. Busca h tal que raw[h + act*stride] == value."""
    # ancla: el par con el valor más alto (más distintivo)
    a0, v0 = max(pairs, key=lambda p: p[1])
    pat = struct.pack("<B", v0) if width == 1 else struct.pack("<H", v0)
    hits = []
    start = 0
    need = len(pairs)
    while True:
        pos = raw.find(pat, start)
        if pos < 0:
            break
        start = pos + 1
        h = pos - a0 * stride
        if h < 0:
            continue
        ok = 0
        for a, v in pairs:
            p = h + a * stride
            if p + width > len(raw):
                break
            got = raw[p] if width == 1 else struct.unpack_from("<H", raw, p)[0]
            if got == v:
                ok += 1
        if ok >= need * tolerance:
            hits.append((h, ok))
    return hits


def main():
    maps = json.loads((CAP / "runtime_maps.json").read_text())
    a2e = maps["act_to_sec4_entry"]

    for cname, fn in FILES.items():
        raw = (ROOT / "rom_samples" / "personajes" / fn).read_bytes()
        uni = UNIFile.parse(raw)
        s4sec = uni.sections[4]
        s4 = s4sec.data
        count = struct.unpack_from("<H", s4, 0)[0]
        base = 2 + count * 2
        offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]

        pairs = []
        for key, entries in a2e.items():
            c, a = key.split(":")
            if c == cname and len(entries) == 1:
                pairs.append((int(a), entries[0]))
        print(f"\n=== {cname}: {len(pairs)} pares ===")

        encodings = {
            "idx":     lambda e: e,
            "idx2":    lambda e: e * 2,
            "rawoff":  lambda e: offs[e] - base,
            "absoff":  lambda e: offs[e],
            "fileoff": lambda e: s4sec.offset + offs[e],
        }
        for ename, fn_e in encodings.items():
            for stride in (1, 2, 4):
                for width in (1, 2):
                    vals = [(a, fn_e(e)) for a, e in pairs]
                    if width == 1 and any(v > 255 for _, v in vals):
                        continue
                    hits = hunt(raw, vals, fn_e, stride, width)
                    for h, ok in hits[:3]:
                        sec = next((sid for sid, s in uni.sections.items()
                                    if s.offset <= h < s.offset + s.size), "hdr")
                        print(f"  {ename} stride={stride} w={width}: file+0x{h:06X} "
                              f"(sec {sec}, sec_rel +0x{h - (uni.sections[sec].offset if sec != 'hdr' else 0):05X}) {ok}/{len(vals)}")

    # también en el ejecutable (solo Oswald que tiene más pares)
    if EXE.exists():
        exe = EXE.read_bytes()
        raw = (ROOT / "rom_samples" / "personajes" / FILES["Oswald"]).read_bytes()
        uni = UNIFile.parse(raw)
        s4 = uni.sections[4].data
        count = struct.unpack_from("<H", s4, 0)[0]
        base = 2 + count * 2
        offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
        pairs = []
        for key, entries in a2e.items():
            c, a = key.split(":")
            if c == "Oswald" and len(entries) == 1:
                pairs.append((int(a), entries[0]))
        print(f"\n=== EXE (pares de Oswald) ===")
        for ename, fn_e in {"idx": lambda e: e, "idx2": lambda e: e * 2,
                            "rawoff": lambda e: offs[e] - base}.items():
            for stride in (1, 2, 4):
                for width in (1, 2):
                    vals = [(a, fn_e(e)) for a, e in pairs]
                    if width == 1 and any(v > 255 for _, v in vals):
                        continue
                    hits = hunt(exe, vals, fn_e, stride, width)
                    for h, ok in hits[:3]:
                        print(f"  {ename} stride={stride} w={width}: exe+0x{h:06X} {ok}/{len(vals)}")


if __name__ == "__main__":
    main()
