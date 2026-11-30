#!/usr/bin/env python3
"""
verify_anim_model.py — Verificación del modelo de animación descubierto:

  Sec10 = u32[0] (capacidad=1024) + tabla u32[1..1024] de offsets a ANIMACIONES.
  Animación animID -> tabla[animID + 1].
  Cada animación = secuencia de registros de 20 bytes (uno por frame):
    +0  u8  duration (ticks)
    +1  u8  flags (0x80 = último frame, 0x20 = ?, 0x40 = ?)
    +2  u8  state?
    +4  u16 const 0x0007
    +7  u8  hitbox_flags
    +12 u16 tile_ref (sprite)
    +16 u16 frame_id  <- valor que toma animFrameIndex en runtime
    +18 u16 extra_flags (bit0x01: hitboxes, 0x20: velocidad, etc.)
    [bloques extra de tamaño variable después del registro]

  Cadena: actionID -> Sec4 script (opcode 0xA001 animID) -> Sec10[animID+1].

Verificación contra ground truth runtime (anim_log Oswald + framecap).
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402

# action -> (animIDs de Sec4, set de animFrames observados en runtime)
OSWALD_GT = {
    0: ([0], {0, 1, 2, 3, 4, 5, 25}),
    1: ([1], {33, 34, 35}),
    2: ([2], {63, 64, 65, 66, 67, 68}),
    5: ([21], {94}),
    9: ([3], {76, 77}),
    12: ([9, 10], {78, 79, 80, 81, 82}),
    24: ([22], {86}),
    43: ([45, 46, 47], {109}),
    45: ([51, 52, 53], {112}),
    47: ([68], {102, 103, 104}),
    48: ([64, 65], {105}),
    49: ([66], {105}),
    53: ([70], {105, 112}),
    54: ([73], {113, 114, 115}),
    90: ([110], {193, 194, 196, 197}),
    93: ([113], {211, 213, 214, 215}),
    95: ([115], {224, 226, 227, 229, 230, 231, 232, 233, 234}),
    107: ([7, 8], {235, 236, 237, 238, 240, 241, 242}),
}


def parse_anim(s10, table, k):
    """Parsea la animación k (tabla[k+1]). Devuelve lista de registros."""
    off = table[k + 1]
    end = table[k + 2] if k + 2 < len(table) else len(s10)
    if end <= off:
        return []
    data = s10[off:end]
    records = []
    pos = 0
    while pos + 20 <= len(data):
        rec = data[pos:pos + 20]
        const = struct.unpack_from("<H", rec, 4)[0]
        if const != 7:
            break  # desalineado: registro inválido
        r = {
            "duration": rec[0], "flags": rec[1], "state": rec[2],
            "hb_flags": rec[7],
            "tile_ref": struct.unpack_from("<H", rec, 12)[0],
            "frame_id": struct.unpack_from("<H", rec, 16)[0],
            "xflags": struct.unpack_from("<H", rec, 18)[0],
            "extra": b"",
        }
        pos += 20
        # bloque extra: avanzar hasta el próximo inicio de registro válido
        # (heurística: u16@+4 == 7 con duración razonable)
        ext_start = pos
        while pos + 20 <= len(data):
            if struct.unpack_from("<H", data, pos + 4)[0] == 7 and data[pos] < 0x40:
                break
            pos += 2
        r["extra"] = data[ext_start:pos]
        records.append(r)
        if r["flags"] & 0x80:
            # último frame de la animación
            break
    return records


def main():
    uni = UNIFile.parse((ROOT / "rom_samples" / "personajes" / "0006_0001.UNI").read_bytes())
    s10 = uni.sections[10].data
    cap = struct.unpack_from("<I", s10, 0)[0]
    n_table = 0x1004 // 4  # 1025 u32: [0]=cap, [1..1024]=anims
    table = [struct.unpack_from("<I", s10, i * 4)[0] for i in range(n_table)]
    print(f"Sec10: cap u32[0]={cap} (0x{cap:X}), tabla 1..1024, data desde 0x1004")

    # ¿Cuántas animaciones reales (offsets únicos con datos)?
    uniq = sorted(set(table[1:]))
    print(f"offsets únicos de animación: {len(uniq)}")

    print(f"\n{'act':>4} {'animIDs':<12} {'frame_ids del modelo':<42} runtime  veredicto")
    total_ok = 0
    for act, (anim_ids, rt_frames) in sorted(OSWALD_GT.items()):
        model_frames = set()
        descr = []
        for aid in anim_ids:
            recs = parse_anim(s10, table, aid)
            ids = [r["frame_id"] for r in recs]
            model_frames.update(ids)
            descr.append(f"a{aid}:{ids}")
        ok = rt_frames <= model_frames
        if ok:
            total_ok += 1
        print(f"{act:>4} {str(anim_ids):<12} {'; '.join(descr)[:42]:<42} "
              f"{sorted(rt_frames)} {'✓ CONTENIDO' if ok else '✗ FALTA ' + str(sorted(rt_frames - model_frames))}")
    print(f"\nVeredicto: {total_ok}/{len(OSWALD_GT)} acciones con frames runtime ⊆ modelo")

    # estadísticas globales: cuántas anims tienen registros válidos
    valid = 0
    sizes = []
    for k in range(0, 1024):
        if k + 2 <= len(table) and table[k + 1] != table[k + 2] if k + 2 < len(table) else False:
            pass
        recs = parse_anim(s10, table, k)
        if recs:
            valid += 1
            sizes.append(len(recs))
    import collections
    print(f"\nAnimaciones con registros válidos: {valid}")
    print(f"Frames por animación: min={min(sizes)} max={max(sizes)} "
          f"promedio={sum(sizes)/len(sizes):.1f}")
    print("Distribución:", dict(sorted(collections.Counter(sizes).items())[:20]))


if __name__ == "__main__":
    main()
