#!/usr/bin/env python3
"""
verify_full_chain.py — Verificación end-to-end del modelo de animación:

  actionID --(runtime +0x3F8)--> entrada de Sec4 --(bytecode 0xA001)--> animID
  animID --> Sec10 tabla[animID+1] --> registros (frame_id, dur, tile, hitboxes)

Compara los frame_id del modelo contra los animFrame observados en runtime
para cada episodio de acción del framecap (Oswald y Ash).
"""
import json
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile, parse_animation_table  # noqa: E402

CAP = ROOT / "memorysnapshots" / "sessions" / "framecap_20260408_201428"
PAGE = 4096

PLAYER_BASES = {
    "P1s0": 0x19885C, "P1s1": 0x199660, "P1s2": 0x19A464,
    "P2s0": 0x19B2AC, "P2s1": 0x19C0B0, "P2s2": 0x19CEB4,
}
CHARS = {
    "Ash":    {"uni": "0004_0000.UNI", "sec4": 0xD00660, "sec4_size": 4736},
    "Oswald": {"uni": "0006_0001.UNI", "sec4": 0xB39400, "sec4_size": 6592},
    "Shen":   {"uni": "0008_0002.UNI", "sec4": 0x9C2F80, "sec4_size": 4192},
}
OFF_actionID, OFF_animFrame, OFF_p3F8 = 0x0EC, 0x2A4, 0x3F8


def sh4(v):
    return (v & 0x1FFFFFFF) - 0x0C000000 if (v >> 24) in (0x8C, 0xAC) else None


def parse_sec4(s4):
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offs = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    return count, offs


def entry_animids(s4, offs, idx):
    off = offs[idx]
    end = offs[idx + 1] if idx + 1 < len(offs) else len(s4)
    out = []
    i = off
    while i + 4 <= end:
        w = struct.unpack_from("<H", s4, i)[0]
        if w == 0xA001:
            out.append(struct.unpack_from("<H", s4, i + 2)[0])
            i += 4
        else:
            i += 2
    return out


_ANIM_CACHE = {}


def parse_anim(s10, table, k):
    """Frame_ids del modelo para el animID ``k`` (parser = runtime).

    Desde el arreglo del 2026-10-19 (ver
    ``docs/research/animation/sec10-segmentacion-parser-vs-runtime-2026-10-19.md``)
    la frontera de registro la da ``parse_animation_table``, no una firma de
    bytes: el modelo de este verificador ya no pierde frames.
    """
    cache = _ANIM_CACHE.get(id(s10))
    if cache is None:
        cache = {a.anim_id: a for a in parse_animation_table(s10)}
        _ANIM_CACHE[id(s10)] = cache
    anim = cache.get(k)
    if anim is None:
        return []
    return [{"dur": r.duration, "flags": r.flags,
             "frame_id": r.frame_id, "fid_flags": r.fid_flags,
             "tile": r.tile_ref} for r in anim.records]





def main():
    unis = {}
    sec4_meta = {}
    for name, info in CHARS.items():
        uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / info["uni"]).read_bytes())
        unis[name] = uni
        sec4_meta[name] = parse_sec4(uni.sections[4].data)

    # --- replay framecap: recolectar (char, act) -> (sec4_entry, animFrames) ---
    watch = set()
    for b in PLAYER_BASES.values():
        for p in range(b // PAGE, (b + 0x420) // PAGE + 1):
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
    episodes = defaultdict(lambda: {"frames": set(), "entries": set()})
    for _ in range(frame_count):
        h = f.read(6)
        if len(h) < 6:
            break
        frame_no, nch = struct.unpack("<IH", h)
        for _ in range(nch):
            pidx = struct.unpack("<H", f.read(2))[0]
            if pidx in watch:
                pages[pidx] = bytearray(f.read(PAGE))
            else:
                f.seek(PAGE, 1)
        for slot, base in PLAYER_BASES.items():
            act = struct.unpack("<H", rd(base + OFF_actionID, 2))[0]
            af = struct.unpack("<H", rd(base + OFF_animFrame, 2))[0] & 0xFFF
            p4 = sh4(struct.unpack("<I", rd(base + OFF_p3F8, 4))[0])
            if p4 is None:
                continue
            for cname, info in CHARS.items():
                if info["sec4"] <= p4 < info["sec4"] + info["sec4_size"]:
                    rel = p4 - info["sec4"]
                    count, offs = sec4_meta[cname]
                    # entrada cuyo inicio <= rel < siguiente
                    ent = None
                    for i in range(count):
                        e = offs[i + 1] if i + 1 < count else len(unis[cname].sections[4].data)
                        if offs[i] <= rel < e:
                            ent = i
                            break
                    if ent is not None:
                        key = (cname, act)
                        episodes[key]["frames"].add(af)
                        episodes[key]["entries"].add(ent)
                    break
    f.close()

    # --- verificar cadena ---
    print(f"{'char':7s} {'act':>4} {'sec4_ent':>8} {'animIDs':<16} veredicto")
    ok = bad = 0
    rows = []
    for (cname, act), info in sorted(episodes.items()):
        uni = unis[cname]
        s4 = uni.sections[4].data
        s10 = uni.sections[10].data
        table = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(0x1004 // 4)]
        count, offs = sec4_meta[cname]
        model = set()
        aid_all = []
        for ent in sorted(info["entries"]):
            aids = entry_animids(s4, offs, ent)
            aid_all += aids
            for aid in aids:
                model.update(r["frame_id"] for r in parse_anim(s10, table, aid))
        rt = info["frames"]
        missing = rt - model
        verdict = "OK" if not missing else f"faltan {sorted(missing)[:8]}"
        if not missing:
            ok += 1
        else:
            bad += 1
        rows.append(f"{cname:7s} {act:>4} {str(sorted(info['entries'])):>8} "
                    f"{str(aid_all)[:16]:<16} rt={sorted(rt)[:10]} model={sorted(model)[:12]} {verdict}")
    for r in rows:
        print(r)
    print(f"\nTOTAL: {ok} OK / {bad} con faltantes / {ok + bad} episodios")


if __name__ == "__main__":
    main()
