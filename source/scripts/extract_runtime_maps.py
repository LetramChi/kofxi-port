#!/usr/bin/env python3
"""
extract_runtime_maps.py — Replay del framecap para extraer mapeos empíricos:

  1. (char, actionID) -> entrada de Sección 4 (vía player+0x3F8)
  2. (char, actionID) -> offsets target en Sección 18 (vía +0x208 y +0x250)
  3. (char, actionID) -> offset registro Sección 19 (vía +0x200)

Salida: memorysnapshots/sessions/framecap_20260408_201428/runtime_maps.json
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
# Bloques UNI en RAM (uni_ram_analysis.md): rangos de secciones relevantes
CHARS = {
    "Ash":    {"uni": "0004_0000.UNI", "sec4": (0xD00660, 0xD018E0),
               "sec18": (0xD8F200, 0xD92200), "sec19": (0xD92200, 0xD92B40)},
    "Oswald": {"uni": "0006_0001.UNI", "sec4": (0xB39400, 0xB3ADC0),
               "sec18": (0xBF7120, 0xBFA180), "sec19": (0xBFA180, 0xBFA680)},
    "Shen":   {"uni": "0008_0002.UNI", "sec4": (0x9C2F80, 0x9C3FE0),
               "sec18": (0xA41A00, 0xA44AE0), "sec19": (0xA44AE0, 0xA44FA0)},
}


def sh4(v):
    return (v & 0x1FFFFFFF) - 0x0C000000 if (v >> 24) in (0x8C, 0xAC) else None


def main():
    sec4_offsets = {}
    for name, info in CHARS.items():
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / info["uni"]).read_bytes())
        s4 = uni.sections[4].data
        count = struct.unpack_from("<H", s4, 0)[0]
        base = 2 + count * 2
        offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
        sec4_offsets[name] = (offs, len(s4))

    watch = set()
    for b in PLAYER_BASES.values():
        for p in range(b // PAGE, (b + 0x500) // PAGE + 1):
            watch.add(p)
    base_ram = (CAP / "frame_base.bin").read_bytes()
    pages = {p: bytearray(base_ram[p * PAGE:(p + 1) * PAGE]) for p in watch}

    def rd(addr, n):
        p, o = addr // PAGE, addr % PAGE
        if o + n <= PAGE:
            return bytes(pages[p][o:o + n])
        return bytes(pages[p][o:]) + bytes(pages[p + 1][:o + n - PAGE])

    f = open(CAP / "deltas.bin", "rb")
    _, _, _, _, frame_count = struct.unpack("<4sIIII", f.read(20))

    act_entry = defaultdict(set)    # (char, act) -> sec4 entry idx
    act_s18 = defaultdict(set)      # (char, act) -> rel offsets sec18 (+0x208)
    act_s18b = defaultdict(set)     # (char, act) -> rel offsets sec18 (+0x250)
    act_s19 = defaultdict(set)      # (char, act) -> rel offset sec19

    for _ in range(frame_count):
        h = f.read(6)
        if len(h) < 6:
            break
        _, nch = struct.unpack("<IH", h)
        for _ in range(nch):
            pidx = struct.unpack("<H", f.read(2))[0]
            if pidx in watch:
                pages[pidx] = bytearray(f.read(PAGE))
            else:
                f.seek(PAGE, 1)
        for slot, base in PLAYER_BASES.items():
            act = struct.unpack("<H", rd(base + 0x0EC, 2))[0]
            p3f8 = sh4(struct.unpack("<I", rd(base + 0x3F8, 4))[0])
            p208 = sh4(struct.unpack("<I", rd(base + 0x208, 4))[0])
            p250 = sh4(struct.unpack("<I", rd(base + 0x250, 4))[0])
            p200 = sh4(struct.unpack("<I", rd(base + 0x200, 4))[0])
            for cname, info in CHARS.items():
                lo4, hi4 = info["sec4"]
                lo18, hi18 = info["sec18"]
                lo19, hi19 = info["sec19"]
                if p3f8 is not None and lo4 <= p3f8 < hi4:
                    rel = p3f8 - lo4
                    offs, s4len = sec4_offsets[cname]
                    for i in range(len(offs)):
                        e = offs[i + 1] if i + 1 < len(offs) else s4len
                        if offs[i] <= rel < e:
                            act_entry[(cname, act)].add(i)
                            break
                if p208 is not None and lo18 <= p208 < hi18:
                    act_s18[(cname, act)].add(p208 - lo18)
                if p250 is not None and lo18 <= p250 < hi18:
                    act_s18b[(cname, act)].add(p250 - lo18)
                if p200 is not None and lo19 <= p200 < hi19:
                    act_s19[(cname, act)].add(p200 - lo19)
    f.close()

    out = {
        "act_to_sec4_entry": {f"{c}:{a}": sorted(v) for (c, a), v in sorted(act_entry.items())},
        "act_to_sec18_p208": {f"{c}:{a}": sorted(v) for (c, a), v in sorted(act_s18.items())},
        "act_to_sec18_p250": {f"{c}:{a}": sorted(v) for (c, a), v in sorted(act_s18b.items())},
        "act_to_sec19_off": {f"{c}:{a}": sorted(v) for (c, a), v in sorted(act_s19.items())},
    }
    dest = CAP / "runtime_maps.json"
    dest.write_text(json.dumps(out, indent=1))
    print(f"Guardado {dest}")
    print(f"pares act->sec4: {len(act_entry)}, act->sec18(208): {len(act_s18)}, "
          f"act->sec18(250): {len(act_s18b)}, act->sec19: {len(act_s19)}")
    # vista rápida del mapeo act->entry por personaje
    for cname in CHARS:
        pairs = sorted((a, sorted(v)) for (c, a), v in act_entry.items() if c == cname)
        print(f"\n{cname}: " + ", ".join(f"{a}->{v[0] if len(v)==1 else v}" for a, v in pairs))


if __name__ == "__main__":
    main()
