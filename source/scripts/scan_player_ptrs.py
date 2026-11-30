#!/usr/bin/env python3
"""
scan_player_ptrs.py — Escanea los player structs en el framecap buscando
punteros SH-4 que apunten dentro del bloque UNI del personaje, y rastrea
cómo cambian respecto a (actionID, animFrame).

Objetivo: encontrar el campo que apunta a los datos del frame actual
(Sec10) o al secuenciador de animación (Sec3/5/17/18) para decodificar
el mecanismo animID -> frames.
"""
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

CAP = ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428"
PAGE = 4096
STRUCT_SPAN = 0xE04  # stride entre player slots

PLAYER_BASES = {"P1s1": 0x199660, "P2s1": 0x19C0B0}  # slots de Oswald

# Bloque UNI de Oswald en RAM y offsets de sección (de uni_ram_analysis.md)
UNI_LO, UNI_HI = 0xB37D20, 0xBFA740
SECTIONS = [
    (1, 0xB387E0), (2, 0xB38D80), (3, 0xB38E80), (4, 0xB39400), (5, 0xB3ADC0),
    (6, 0xB3B7E0), (7, 0xB3BD80), (8, 0xB3BE40), (9, 0xB3BFE0), (10, 0xB3C040),
    (11, 0xB5B500), (12, 0xB81EA0), (13, 0xB81EC0), (14, 0xBC66C0), (15, 0xBC6820),
    (16, 0xBF6AC0), (17, 0xBF6BA0), (18, 0xBF7120), (19, 0xBFA180), (20, 0xBFA680),
]

OFF_actionID = 0x0EC
OFF_animFrame = 0x2A4


def which_section(addr):
    cur = ("pre", UNI_LO)
    for sid, start in SECTIONS:
        if addr < start:
            break
        cur = (sid, start)
    return cur[0], addr - cur[1]


def main():
    base_ram = (CAP / "frame_base.bin").read_bytes()

    watch_pages = set()
    for base in PLAYER_BASES.values():
        for p in range(base // PAGE, (base + STRUCT_SPAN) // PAGE + 1):
            watch_pages.add(p)
    pages = {p: bytearray(base_ram[p * PAGE:(p + 1) * PAGE]) for p in watch_pages}

    def read_struct(base):
        out = bytearray()
        addr = base
        rem = STRUCT_SPAN
        while rem > 0:
            p, o = addr // PAGE, addr % PAGE
            chunk = min(PAGE - o, rem)
            out += pages[p][o:o + chunk]
            addr += chunk
            rem -= chunk
        return bytes(out)

    f = open(CAP / "deltas.bin", "rb")
    magic, version, page_size, num_pages, frame_count = struct.unpack("<4sIIII", f.read(20))

    # ptr_fields[struct_off] = lista de (frame, act, animFrame, sec, rel)
    ptr_fields = defaultdict(list)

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
        if frame_no % 2:  # muestrear cada 2 frames para acelerar
            continue
        for slot, base in PLAYER_BASES.items():
            s = read_struct(base)
            act = struct.unpack_from("<H", s, OFF_actionID)[0]
            af = s[OFF_animFrame]
            for off in range(0, STRUCT_SPAN - 3, 4):
                v = struct.unpack_from("<I", s, off)[0]
                ram = (v & 0x1FFFFFFF) - 0x0C000000 if (v >> 24) in (0x8C, 0xAC) else None
                if ram is not None and UNI_LO <= ram < UNI_HI:
                    sec, rel = which_section(ram)
                    ptr_fields[off].append((frame_no, act, af, sec, rel))
    f.close()

    print(f"Campos del player struct (stride 0x{STRUCT_SPAN:X}) con punteros al UNI de Oswald:\n")
    for off in sorted(ptr_fields):
        rows = ptr_fields[off]
        secs = defaultdict(int)
        for _, _, _, sec, _ in rows:
            secs[sec] += 1
        uniq = len(set(r[4] for r in rows))
        print(f"+0x{off:03X}: {len(rows)} muestras, secciones={dict(secs)}, targets únicos={uniq}")
        # mostrar algunas muestras con (act, animFrame, rel)
        shown = set()
        cnt = 0
        for frame_no, act, af, sec, rel in rows:
            key = (act, af, sec, rel)
            if key in shown:
                continue
            shown.add(key)
            print(f"    f{frame_no:5d} act={act:3d} af={af:3d} -> Sec{sec} +0x{rel:05X}")
            cnt += 1
            if cnt >= 12:
                break


if __name__ == "__main__":
    main()
