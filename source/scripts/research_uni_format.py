#!/usr/bin/env python3
"""
research_uni_format.py — Verificación de hipótesis sobre el formato UNI (animaciones).

Hipótesis a verificar:
  H1: La tabla de offsets de la Sección 10 se indexa directamente con animFrame
      (runtime). Determinar la convención correcta de la tabla (¿byte 0 o byte 4?).
  H2: La Sección 4 contiene "scripts" de animación por acción (bytecode con
      opcodes u16 0xA0xx). El opcode 0xA001 lleva un argumento u16 = índice de
      frame en Sección 10. Cada entrada de la Sección 4 = una animación/acción.

Ground truth: memorysnapshots/sessions/anim_20260408_192027/anim_log.ndjson
  (captura Flycast de Oswald: action, animFrame, hitboxes runtime por frame)

Uso:
  python scripts/research_uni_format.py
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
ASH_UNI = ROOT / "rom_samples" / "personajes" / "0004_0000.UNI"
SHEN_UNI = ROOT / "rom_samples" / "personajes" / "0008_0002.UNI"
ANIM_LOG = ROOT / "memorysnapshots" / "sessions" / "anim_20260408_192027" / "anim_log.ndjson"


def load_uni(path):
    return UNIFile.parse(path.read_bytes())


def sec(uni, sid):
    return uni.sections[sid].data


# ---------------------------------------------------------------------------
# H1 — convención de la tabla de offsets de Sección 10
# ---------------------------------------------------------------------------

def analyze_sec10_table(name, s10):
    first = struct.unpack_from("<I", s10, 0)[0]
    print(f"\n=== {name}: Sección 10 ({len(s10)} bytes) ===")
    print(f"  u32[0] = 0x{first:X} ({first})  -> count si /4 = {first // 4}")
    # Dump primeros 16 u32
    vals = struct.unpack_from("<16I", s10, 0)
    print("  primeros u32:", " ".join(f"{v:06X}" for v in vals))
    # ¿Los u32 son monótonos crecientes desde byte 0 o desde byte 4?
    def monotonic(start, count):
        prev = -1
        ok = 0
        for i in range(count):
            v = struct.unpack_from("<I", s10, start + i * 4)[0]
            if v >= prev:
                ok += 1
            prev = v
        return ok
    n = first // 4
    print(f"  monotonia desde byte 0 (n={n}): {monotonic(0, n)}/{n}")
    print(f"  monotonia desde byte 4 (n={n - 1}): {monotonic(4, n - 1)}/{n - 1}")
    return first


def check_runtime_offset_pairs():
    """Pares (animFrame -> offset Sec10) observados en framecap (uni_ram_analysis.md §9)."""
    pairs = {
        "Ash": [(7, 0x01378), (62, 0x024AC), (3, 0x011D8), (72, 0x02928), (71, 0x028D4)],
        "Shen Woo": [(41, 0x01B4C), (137, 0x04E8E)],
    }
    unis = {"Ash": load_uni(ASH_UNI), "Shen Woo": load_uni(SHEN_UNI)}
    print("\n=== H1: verificación animFrame -> offset (evidencia framecap) ===")
    for who, plist in pairs.items():
        s10 = sec(unis[who], 10)
        for idx, expected in plist:
            at0 = struct.unpack_from("<I", s10, idx * 4)[0]
            at4 = struct.unpack_from("<I", s10, 4 + idx * 4)[0]
            print(f"  {who:9s} animFrame={idx:4d} esperado=0x{expected:05X}  "
                  f"tabla[idx] desde byte0=0x{at0:05X} {'OK' if at0 == expected else '--'}  "
                  f"desde byte4=0x{at4:05X} {'OK' if at4 == expected else '--'}")


# ---------------------------------------------------------------------------
# Ground truth desde anim_log.ndjson (Oswald)
# ---------------------------------------------------------------------------

def load_anim_log():
    actions = defaultdict(set)   # action -> set(animFrame)
    frames = []                  # registros completos
    with open(ANIM_LOG) as f:
        for line in f:
            rec = json.loads(line)
            actions[rec["action"]].add(rec["animFrame"])
            frames.append(rec)
    return actions, frames


def verify_hitbox_indexing(frames, s10):
    """Compara hitboxes runtime contra el header del frame Sec10[animFrame].

    Convención probada: tabla de offsets desde byte 0, índice directo.
    El hitbox UNI (6B) -> runtime: posY = y_center*2, w = collision_half_w,
    h = collision_half_h, boxID directo.
    """
    print("\n=== H1b: hitboxes runtime vs Sec10[animFrame] (Oswald) ===")
    match, mismatch, skipped = 0, 0, 0
    mismatch_examples = []
    # Usar el ÚLTIMO tick de cada animFrame (el runtime escribe hitboxes con lag
    # y son sticky entre frames).
    last_by_af = {}
    for rec in frames:
        last_by_af[rec["animFrame"]] = rec
    for af, rec in sorted(last_by_af.items()):
        off = struct.unpack_from("<I", s10, af * 4)[0]
        if off + 32 > len(s10):
            skipped += 1
            continue
        hdr = s10[off:off + 32]
        uni_hbs = [hdr[20:26], hdr[26:32]]
        # runtime: hitboxes con boxID != 0 en slots 1-5 (slot 6 = collision)
        rt = [h for h in rec["hitboxes"] if h["boxID"] != 0 and h["slot"] != 6]
        uni_set = set()
        for hb in uni_hbs:
            if hb[1] != 0:
                uni_set.add((hb[1], hb[2] * 2, hb[4], hb[5]))  # (boxID, posY, h, w)
        rt_set = {(h["boxID"], h["posY"], h["height"], h["width"]) for h in rt}
        if not uni_set and not rt_set:
            skipped += 1
            continue
        # match parcial: interseccion no vacia y uni ⊆ rt (runtime es sticky)
        if uni_set and uni_set <= rt_set:
            match += 1
        elif uni_set & rt_set:
            match += 1
        else:
            mismatch += 1
            if len(mismatch_examples) < 5:
                mismatch_examples.append((af, rec["action"], sorted(uni_set), sorted(rt_set)))
    print(f"  animFrames únicos verificados: match={match} mismatch={mismatch} skipped={skipped}")
    for af, act, u, r in mismatch_examples:
        print(f"    MISMATCH animFrame={af} action={act}\n      UNI: {u}\n      RT : {r}")


# ---------------------------------------------------------------------------
# H2 — Sección 4 como scripts de animación
# ---------------------------------------------------------------------------

def parse_sec4_entries(s4):
    """Sección 4: count(u16) + offset_table(u16[count]) + bloques.

    Los offsets son RELATIVOS AL FIN DE LA TABLA (base = 2 + count*2).
    Evidencia: Ash action=0 (idle) apunta en runtime a Sec4+0x01AE y
    base + table[0] = 0x1AC + 0x02 = 0x1AE.
    """
    count = struct.unpack_from("<H", s4, 0)[0]
    base = 2 + count * 2
    offsets = [base + struct.unpack_from("<H", s4, 2 + i * 2)[0] for i in range(count)]
    entries = []
    for i, off in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < count else len(s4)
        if end < off:
            end = len(s4)
        entries.append((off, s4[off:end]))
    return count, offsets, entries


def extract_frame_args(block):
    """Extrae argumentos de opcodes 0xA001 (u16 LE) escaneando el stream u16."""
    frames = []
    opcodes = defaultdict(int)
    i = 0
    words = []
    for j in range(0, len(block) - 1, 2):
        words.append(struct.unpack_from("<H", block, j)[0])
    while i < len(words):
        w = words[i]
        if (w >> 8) == 0xA0:
            opcodes[w] += 1
            if w == 0xA001 and i + 1 < len(words):
                frames.append(words[i + 1])
                i += 2
                continue
        i += 1
    return frames, opcodes


def verify_sec4(name, uni, runtime_actions=None):
    s4 = sec(uni, 4)
    count, offsets, entries = parse_sec4_entries(s4)
    print(f"\n=== H2: {name} Sección 4 ({len(s4)} bytes) ===")
    print(f"  count={count}, primeros offsets: {[hex(o) for o in offsets[:10]]}")
    if count > 87:
        print(f"  offset entrada 87 (bench/standby, runtime ~0x960-0x962): {hex(offsets[87])}")
    all_op = defaultdict(int)
    per_action_frames = {}
    for i, (off, block) in enumerate(entries):
        frames, ops = extract_frame_args(block)
        per_action_frames[i] = frames
        for k, v in ops.items():
            all_op[k] += v
    top = sorted(all_op.items(), key=lambda kv: -kv[1])[:15]
    print("  opcodes 0xA0xx más frecuentes:", ", ".join(f"{k:04X}×{v}" for k, v in top))

    if runtime_actions:
        print("\n  Comparación action -> frames (runtime) vs args de 0xA001 (Sec4):")
        print(f"  {'act':>4} {'runtime animFrames':<28} {'Sec4 0xA001 args':<40} match")
        for act in sorted(runtime_actions):
            rt = sorted(runtime_actions[act])
            if act >= count:
                print(f"  {act:>4} {str(_rng(rt)):<28} (fuera de rango, count={count})")
                continue
            s4f = per_action_frames[act]
            rt_set = set(rt)
            s4_set = set(s4f)
            inter = rt_set & s4_set
            verdict = f"{len(inter)}/{len(rt_set)} en común"
            print(f"  {act:>4} {str(_rng(rt)):<28} {str(_rng(sorted(s4_set))[:38]):<40} {verdict}")
    return per_action_frames


def _rng(sorted_vals):
    """Compacta una lista ordenada en rangos legibles."""
    if not sorted_vals:
        return "[]"
    out = []
    start = prev = sorted_vals[0]
    for v in sorted_vals[1:]:
        if v == prev + 1:
            prev = v
            continue
        out.append(f"{start}-{prev}" if start != prev else f"{start}")
        start = prev = v
    out.append(f"{start}-{prev}" if start != prev else f"{start}")
    return "[" + ",".join(out) + "]"


def main():
    oswald = load_uni(OSWALD_UNI)
    s10 = sec(oswald, 10)

    analyze_sec10_table("Oswald", s10)
    analyze_sec10_table("Ash", sec(load_uni(ASH_UNI), 10))
    check_runtime_offset_pairs()

    actions, frames = load_anim_log()
    print("\n=== Ground truth (anim_log Oswald): action -> animFrames ===")
    for act in sorted(actions):
        print(f"  action {act:3d}: {_rng(sorted(actions[act]))}")

    verify_hitbox_indexing(frames, s10)

    verify_sec4("Oswald", oswald, actions)


if __name__ == "__main__":
    main()
