#!/usr/bin/env python3
"""
trace_framecap_anim.py — Traza el sistema de animación usando el framecap de
4800 frames (RAM completa + deltas por página de 4KB).

Extrae por frame y por player slot: actionID, animFrameIndex, animDataPtr,
ptr3F8/ptr3FC (Sec4) y verifica contra las secciones UNI:

  H3: animDataPtr apunta a la entrada ACTUAL de una "playlist" en la Sección 19
      cuyo byte = animFrame actual (formato: frame, modifier, frame, modifier...).
  H4: el inicio de cada playlist está en la tabla de offsets de la Sección 19
      y su índice es el animID que aparece como arg de 0xA001 en la Sección 4.
"""
import json
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

CAP = ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428"
PAGE = 4096

PLAYER_BASES = {
    "P1s0": 0x19885C, "P1s1": 0x199660, "P1s2": 0x19A464,
    "P2s0": 0x19B2AC, "P2s1": 0x19C0B0, "P2s2": 0x19CEB4,
}

# Bloques UNI en RAM (de docs/architecture/runtime/uni-ram.md)
CHARS = {
    "Ash":    {"uni": "0004_0000.UNI", "sec19": 0xD92200, "sec4": 0xD00660, "sec10": 0xD02620},
    "Oswald": {"uni": "0006_0001.UNI", "sec19": 0xBFA180, "sec4": 0xB39400, "sec10": 0xB3C040},
    "Shen":   {"uni": "0008_0002.UNI", "sec19": 0xA44AE0, "sec4": 0x9C2F80, "sec10": 0x9C4AA0},
}

OFF_actionID = 0x0EC
OFF_animDataPtr = 0x200
OFF_animFrame = 0x2A4
OFF_p3F8 = 0x3F8
OFF_p3FC = 0x3FC


def sh4_to_ram(ptr):
    if ptr == 0:
        return None
    return (ptr & 0x1FFFFFFF) - 0x0C000000


def load_unis():
    out = {}
    for name, info in CHARS.items():
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / info["uni"]).read_bytes())
        out[name] = uni
    return out


def which_char(ram_addr):
    for name, info in CHARS.items():
        if info["sec19"] <= ram_addr < info["sec19"] + 0x4000:
            return name, ram_addr - info["sec19"]
    return None, None


def main():
    unis = load_unis()

    # Páginas que contienen los player structs
    watch_pages = set()
    for base in PLAYER_BASES.values():
        for p in range(base // PAGE, (base + 0x420) // PAGE + 1):
            watch_pages.add(p)
    print(f"Watching {len(watch_pages)} pages: {sorted(hex(p * PAGE) for p in watch_pages)}")

    base_ram = bytearray((CAP / "frame_base.bin").read_bytes())
    pages = {p: bytearray(base_ram[p * PAGE:(p + 1) * PAGE]) for p in watch_pages}

    def read(addr, n):
        p = addr // PAGE
        o = addr % PAGE
        buf = pages.get(p)
        if buf is None:
            return None
        if o + n <= PAGE:
            return bytes(buf[o:o + n])
        nxt = pages.get(p + 1)
        if nxt is None:
            return None
        return bytes(buf[o:]) + bytes(nxt[:o + n - PAGE])

    # Recorrer deltas
    f = open(CAP / "deltas.bin", "rb")
    hdr = f.read(20)
    magic, version, page_size, num_pages, frame_count = struct.unpack("<4sIIII", hdr)
    assert magic == b"FCAP" and page_size == PAGE
    print(f"frames={frame_count}")

    # trace[slot] = lista de (frame, action, animFrame, ptr19_off, char)
    trace = defaultdict(list)
    h3_stats = defaultdict(int)  # delta -> hits  (byte[ptr+delta] == animFrame)
    h3_total = 0

    for _ in range(frame_count):
        fh = f.read(6)
        if len(fh) < 6:
            break
        frame_no, n_changed = struct.unpack("<IH", fh)
        for _ in range(n_changed):
            pidx = struct.unpack("<H", f.read(2))[0]
            if pidx in pages:
                pages[pidx] = bytearray(f.read(PAGE))
            else:
                f.seek(PAGE, 1)

        for slot, base in PLAYER_BASES.items():
            raw = read(base + OFF_actionID, 2)
            act = struct.unpack("<H", raw)[0]
            animFrame = read(base + OFF_animFrame, 1)[0]
            ptr = struct.unpack("<I", read(base + OFF_animDataPtr, 4))[0]
            ram = sh4_to_ram(ptr)
            if ram is None:
                continue
            char, off19 = which_char(ram)
            if char is None:
                continue
            trace[slot].append((frame_no, act, animFrame, off19, char))
            # H3: byte en Sec19[off19+delta] == animFrame?
            s19 = unis[char].sections[19].data
            h3_total += 1
            for delta in (-4, -3, -2, -1, 0, 1, 2, 3, 4):
                idx = off19 + delta
                if 0 <= idx < len(s19) and s19[idx] == animFrame:
                    h3_stats[delta] += 1

    f.close()

    print(f"\n=== H3: byte de Sec19[animDataPtr + delta] == animFrame "
          f"(total muestras {h3_total}) ===")
    for delta in sorted(h3_stats):
        print(f"  delta {delta:+d}: {h3_stats[delta]} ({100.0 * h3_stats[delta] / max(1, h3_total):.1f}%)")

    # Episodios por slot: cambios de action
    print("\n=== Episodios (cambios de action) por slot ===")
    summary = []
    for slot, rows in trace.items():
        episodes = []
        prev_act = None
        for frame_no, act, af, off19, char in rows:
            if act != prev_act:
                episodes.append({"start": frame_no, "act": act, "char": char,
                                 "samples": []})
                prev_act = act
            episodes[-1]["samples"].append((frame_no, af, off19))
        print(f"\n  {slot}: {len(episodes)} episodios")
        for ep in episodes[:80]:
            sam = ep["samples"]
            afs = [s[1] for s in sam]
            offs = [s[2] for s in sam]
            print(f"    f{ep['start']:5d} {ep['char']:7s} act={ep['act']:3d} "
                  f"n={len(sam):4d} animFrames={min(afs)}-{max(afs)} "
                  f"ptr19=0x{min(offs):04X}-0x{max(offs):04X}")
        summary.append((slot, episodes))

    # Guardar trace completo para análisis posterior
    out = {slot: rows for slot, rows in trace.items()}
    with open(ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428" / "anim_trace.json", "w") as fo:
        json.dump(out, fo)
    print("\nTrace guardado en anim_trace.json")


if __name__ == "__main__":
    main()
