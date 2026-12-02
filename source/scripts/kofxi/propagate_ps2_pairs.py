#!/usr/bin/env python3
"""Propaga los pares SH-4 ↔ MIPS por el call graph y mide la frontera.

Segunda etapa después de pair_ps2_strings.py, y la que escribe
docs/decomp/kofxi/ps2_pairs.json: recalcula los pares por cadenas (medio
segundo), los usa como semillas y los extiende por llamadas. No necesita
Ghidra ni flycast.

Call graph:

  SH-4  `bsr disp` y `jsr @Rn` cuando Rn se cargó poco antes con un
        `mov.l @(disp,PC),Rn`. `jmp` no cuenta: sobre todo es switch o salto
        interno. El barrido lineal también decodifica pools de literales, así
        que un destino solo se suma a los inicios de función (Ghidra +
        probable + prólogos) con evidencia: está precedido por `rts`/`rte`
        (más delay slot y relleno `nop`) o lo llaman ≥2 sitios. Sin ese
        filtro se parten funciones reales en fragmentos.
  MIPS  `jal` dentro de la región de código (hasta el último `jr ra`; en este
        ELF, 0x359C88). Sus destinos se suman a los inicios.

Propagación, iterada hasta el punto fijo. Para cada par (a, b):

  1. Callees: entre los callees sin emparejar de a y de b, cada x vota por
     el y más parecido y viceversa. La distancia combina el grado de entrada
     (|ln(callers(x)/callers(y))|, la huella más estable entre los dos
     compiladores) y la posición relativa en la lista. Solo cuentan las
     **mejores coincidencias mutuas** con razón de grados dentro de
     MAX_INDEG_RATIO. No se exige el mismo orden ni la misma cantidad: el
     inlining y los helpers de compilador (división y `movmem` en SH-4,
     soft-float de `double` en el EE) solo existen de un lado.
  2. Callers: si a y b tienen exactamente un caller sin emparejar cada uno,
     se votan entre sí.
  3. Conjunto de llamadas (hacia arriba y hacia los costados): una función
     SH-4 sin emparejar c y una MIPS d son candidatas si llaman a callees ya
     emparejados en común. Se exigen ≥CALLSET_MIN_SHARED en común, Jaccard
     ≥CALLSET_MIN_JACCARD sobre sus callees emparejados, mejor coincidencia
     mutua y que la segunda opción comparta estrictamente menos. Sin esta
     vía, la propagación solo baja desde las semillas (directores de alto
     nivel) y muere en las utilidades.

Los votos de 1 y 2 se suman sobre todos los pares padre. Un candidato (x, y) se
acepta si tiene ≥MIN_VOTES votos, le saca al menos el doble a cualquier
alternativa para x o para y, y los grados de salida son compatibles.
Iterado hasta el punto fijo.

Confianza de los pares por call graph (la validación de abajo la mide):

  M  ≥3 votos, o ≥3 callees emparejados en común (vía 3)
  B  2 votos, o 2 callees en común

Validación (`validation` en el JSON):

  - hold-out: se esconde la mitad de los pares por cadenas, se propaga desde
    la otra mitad y se cuenta cuántos escondidos se recuperan bien, mal o no
    se recuperan (5 particiones con semilla fija);
  - orden local: fracción de pares cuyo siguiente par por dirección SH-4 es
    también el siguiente, o casi, en MIPS. El azar da ~0.

Frontera: bytes y funciones SH-4 con gemela, por región de 64 KiB (tamaño
de función = distancia a la siguiente entry, así que incluye pools de
literales; es aproximado).
"""

from __future__ import annotations

import argparse
import bisect
import json
import math
import random
import struct
from collections import Counter, defaultdict
from pathlib import Path

try:
    from scripts.kofxi import pair_ps2_strings as ps
except ImportError:                                # ejecutado como script
    import pair_ps2_strings as ps

REPO = ps.REPO
DEFAULT_OUT = ps.DEFAULT_OUT

SH4_RTS, SH4_RTE, SH4_NOP = 0x000B, 0x002B, 0x0009
SH4_LOAD_TO_CALL = 40          # bytes entre el mov.l y el jsr
MAX_INDEG_RATIO = 1.6          # callers(x)/callers(y) aceptable
POSITION_WEIGHT = 0.5          # peso de la posición relativa en la distancia
MIN_VOTES = 2
CALLSET_MIN_SHARED = 2
CALLSET_MIN_JACCARD = 0.5
LOCAL_ORDER_WINDOW = 0x4000    # salto máximo en MIPS para "siguiente, o casi"
# Banda de lógica del juego que sale de la medición de frontera (ver
# docs/research/2026-09-28-handoff-ps2.md). Se usa para la superficie de API.
GAME_BAND = (0x8C060000, 0x8C0E0000)
API_TOP = 40
HOLDOUT_SPLITS = 5
HOLDOUT_SEED = 1234


# ---------------------------------------------------------------------------
# Call graphs
# ---------------------------------------------------------------------------

def sh4_calls(image: bytes, code_end: int) -> list[tuple[int, int]]:
    """[(sitio, destino)] de `bsr` y de `jsr @Rn` con Rn de un literal."""
    beg, end = ps.sh4_header(image)

    def hw(addr):
        return struct.unpack_from("<H", image, addr - ps.SH4_IMAGE_BASE)[0]

    calls, loaded = [], {}
    for pc in range(beg, code_end - 1, 2):
        w = hw(pc)
        if w >> 12 == 0xB:                                     # bsr
            d = w & 0xFFF
            d = d - 0x1000 if d & 0x800 else d
            calls.append((pc, pc + 4 + d * 2))
        elif w >> 12 == 0xD:                                   # mov.l @(d,PC),Rn
            lit = ps.sh4_movl_target(pc, w)
            if beg <= lit <= end - 4:
                value = struct.unpack_from("<I", image, lit - ps.SH4_IMAGE_BASE)[0]
                loaded[(w >> 8) & 15] = (pc, value)
        elif w & 0xF0FF == 0x400B:                             # jsr @Rn
            reg = (w >> 8) & 15
            if reg in loaded and pc - loaded[reg][0] <= SH4_LOAD_TO_CALL:
                calls.append((pc, loaded[reg][1]))
    return [(s, t) for s, t in calls if beg <= t < code_end and t % 2 == 0]


def sh4_credible_targets(image: bytes, calls, known: set[int]) -> set[int]:
    """Destinos de llamada con evidencia de ser entry (ver docstring)."""
    def hw(addr):
        return struct.unpack_from("<H", image, addr - ps.SH4_IMAGE_BASE)[0]

    sites = defaultdict(set)
    for site, target in calls:
        sites[target].add(site)
    out = set()
    for target, from_sites in sites.items():
        if target in known or len(from_sites) >= 2:
            out.add(target)
            continue
        back = target - 4                          # rts ; delay ; [nop]* ; target
        for _ in range(8):
            if hw(back) in (SH4_RTS, SH4_RTE):
                out.add(target)
                break
            if hw(back + 2) != SH4_NOP and back != target - 4:
                break
            back -= 2
    return out


def mips_code_end(words: list[int], vaddr: int) -> int:
    """Fin del código: el último `jr ra` más su delay slot.

    No sirve el último prólogo: en este ELF hay dos `addiu sp,sp,-N`
    falsos dentro de los datos (0x3C81A4 y 0x3CAA18)."""
    last = max(i for i, w in enumerate(words) if w == ps.MIPS_JR_RA)
    return vaddr + 4 * (last + 2)


def mips_calls(words: list[int], vaddr: int, code_end: int) -> list[tuple[int, int]]:
    out = []
    for i in range((code_end - vaddr) // 4):
        w = words[i]
        if w >> 26 == 0x03:
            target = (w & 0x03FFFFFF) << 2 | (vaddr & 0xF0000000)
            if vaddr <= target < code_end:
                out.append((vaddr + 4 * i, target))
    return out


class Graph:
    """Funciones (inicios ordenados), callees en orden y callers."""

    def __init__(self, starts, calls, new_starts=None):
        extra = {t for _, t in calls} if new_starts is None else new_starts
        self.starts = sorted(set(starts) | extra)
        self.callees = defaultdict(list)
        self.callers = defaultdict(set)
        for site, target in sorted(calls):
            fn = ps.containing(self.starts, site)
            if fn is None:
                continue
            if target not in self.callees[fn]:
                self.callees[fn].append(target)
            self.callers[target].add(fn)

    def containing(self, addr):
        return ps.containing(self.starts, addr)

    def size(self, fn):
        i = bisect.bisect_right(self.starts, fn)
        return (self.starts[i] - fn) if i < len(self.starts) else 0

    def seq(self, fn):
        return list(self.callees.get(fn, ()))

    def indeg(self, fn):
        return max(1, len(self.callers.get(fn, ())))


# ---------------------------------------------------------------------------
# Propagación
# ---------------------------------------------------------------------------

def degree_ok(ga, gb, a, b):
    da, db = len(ga.seq(a)), len(gb.seq(b))
    return abs(da - db) <= max(2, max(da, db) // 2)


def callee_votes(ga, gb, xs, ys):
    """Mejores coincidencias mutuas entre dos listas de callees sin emparejar."""
    if not xs or not ys:
        return []

    def dist(i, x, j, y):
        r = math.log(ga.indeg(x) / gb.indeg(y))
        if abs(r) > math.log(MAX_INDEG_RATIO):
            return None
        pos = abs(i / len(xs) - j / len(ys))
        return abs(r) + POSITION_WEIGHT * pos

    best_x, best_y = {}, {}
    for i, x in enumerate(xs):
        for j, y in enumerate(ys):
            d = dist(i, x, j, y)
            if d is None:
                continue
            if x not in best_x or d < best_x[x][0]:
                best_x[x] = (d, y)
            if y not in best_y or d < best_y[y][0]:
                best_y[y] = (d, x)
    return [(x, y) for x, (_, y) in best_x.items() if best_y.get(y, (0, None))[1] == x]


def callset_matches(ga, gb, fwd, rev):
    """Vía 3: pares por callees emparejados en común. [(x, y, compartidos)]"""
    def paired_a(c):
        return {fwd[x] for x in ga.seq(c) if x in fwd}

    def paired_b(d):
        return {y for y in gb.seq(d) if y in rev}

    def best(sig, candidates, other_sig):
        scored = []
        for cand in candidates:
            osig = other_sig(cand)
            shared = len(sig & osig)
            if shared:
                scored.append((shared, shared / len(sig | osig), cand))
        scored.sort(reverse=True)
        if not scored:
            return None
        shared, jac, cand = scored[0]
        if shared < CALLSET_MIN_SHARED or jac < CALLSET_MIN_JACCARD:
            return None
        if len(scored) > 1 and scored[1][0] >= shared:
            return None
        return cand, shared

    out = []
    for c in ga.starts:
        if c in fwd:
            continue
        sig = paired_a(c)
        if len(sig) < CALLSET_MIN_SHARED:
            continue
        cands = {d for y in sig for d in gb.callers.get(y, ()) if d not in rev}
        hit = best(sig, cands, paired_b)
        if hit is None:
            continue
        d, shared = hit
        # Mutua: desde d, la mejor SH-4 tiene que ser c.
        sig_d = {fwd_rev for fwd_rev in (rev[y] for y in paired_b(d))}
        cands_d = {c2 for x in sig_d for c2 in ga.callers.get(x, ()) if c2 not in fwd}
        back = best(sig_d, cands_d, lambda c2: {x for x in ga.seq(c2) if x in fwd})
        if back and back[0] == c:
            out.append((c, d, shared))
    return out


def propagate(ga: Graph, gb: Graph, seeds: dict[int, int]):
    """Extiende `seeds` (sh4 -> mips). Devuelve {sh4: (mips, votos, vías)}."""
    fwd = dict(seeds)
    rev = {b: a for a, b in fwd.items()}
    found = {}
    while True:
        votes = defaultdict(set)              # (x, y) -> {(vía, padre)}
        for a, b in list(fwd.items()):
            xs = [x for x in ga.seq(a) if x not in fwd]
            ys = [y for y in gb.seq(b) if y not in rev]
            for x, y in callee_votes(ga, gb, xs, ys):
                votes[(x, y)].add(("callee", a))
            ca = [c for c in ga.callers.get(a, ()) if c not in fwd]
            cb = [c for c in gb.callers.get(b, ()) if c not in rev]
            if len(ca) == 1 and len(cb) == 1:
                votes[(ca[0], cb[0])].add(("caller", a))

        best_for_x, best_for_y = defaultdict(int), defaultdict(int)
        for (x, y), v in votes.items():
            best_for_x[x] = max(best_for_x[x], len(v))
            best_for_y[y] = max(best_for_y[y], len(v))
        new = []
        for (x, y), v in votes.items():
            n = len(v)
            if n < MIN_VOTES:
                continue
            rival = max([len(w) for (x2, y2), w in votes.items()
                         if (x2 == x) != (y2 == y)] or [0])
            if n < 2 * rival or not degree_ok(ga, gb, x, y):
                continue
            new.append((x, y, v))
        # Dos candidatos nuevos pueden reclamar el mismo nodo: gana el de
        # más votos y el otro espera a la siguiente vuelta.
        new.sort(key=lambda t: -len(t[2]))
        taken_x, taken_y, accepted = set(), set(), []
        for x, y, v in new:
            if x in taken_x or y in taken_y:
                continue
            taken_x.add(x)
            taken_y.add(y)
            accepted.append((x, y, v))
        for x, y, v in accepted:
            fwd[x], rev[y] = y, x
            found[x] = (y, len(v), sorted({kind for kind, _ in v}))
        grown = 0
        for x, y, shared in callset_matches(ga, gb, fwd, rev):
            if x in fwd or y in rev:
                continue
            fwd[x], rev[y] = y, x
            found[x] = (y, shared, ["callset"])
            grown += 1
        if not accepted and not grown:
            return found


# ---------------------------------------------------------------------------
# Validación y frontera
# ---------------------------------------------------------------------------

def holdout(ga, gb, string_pairs):
    items = sorted(string_pairs.items())
    rng = random.Random(HOLDOUT_SEED)
    tot = Counter(correct=0, wrong=0, missed=0)
    for _ in range(HOLDOUT_SPLITS):
        rng.shuffle(items)
        half = len(items) // 2
        seeds, hidden = dict(items[:half]), dict(items[half:])
        found = propagate(ga, gb, seeds)
        got_rev = {y: x for x, (y, _, _) in found.items()}
        for a, b in hidden.items():
            if a in found:
                tot["correct" if found[a][0] == b else "wrong"] += 1
            elif b in got_rev:
                tot["wrong"] += 1
            else:
                tot["missed"] += 1
        tot["hidden"] += len(hidden)
        tot["proposed"] += len(found)
    judged = tot["correct"] + tot["wrong"]
    tot_d = dict(tot)
    tot_d["precision_on_hidden"] = round(tot["correct"] / judged, 3) if judged else None
    return tot_d


def local_order(pairs):
    """Fracción de pares consecutivos (por SH-4) que avanzan poco en MIPS."""
    seq = sorted(pairs.items())
    ok = sum(1 for (_, b0), (_, b1) in zip(seq, seq[1:])
             if 0 < b1 - b0 <= LOCAL_ORDER_WINDOW)
    return round(ok / max(1, len(seq) - 1), 3)


def api_surface(ga, paired_sh4):
    """Funciones fuera de GAME_BAND llamadas directamente desde dentro."""
    lo, hi = GAME_BAND
    callers = defaultdict(set)
    for fn, callees in ga.callees.items():
        if lo <= fn < hi:
            for c in callees:
                if not lo <= c < hi:
                    callers[c].add(fn)
    by_band = Counter("plataforma" if c < lo else "runtime" for c in callers)
    top = sorted(callers.items(), key=lambda kv: -len(kv[1]))[:API_TOP]
    return {
        "game_band": [f"0x{lo:08X}", f"0x{hi:08X}"],
        "distinct_callees": len(callers),
        "by_band": dict(by_band),
        "top": [{"addr_sh4": f"0x{c:08X}", "game_callers": len(v),
                 "has_ps2_twin": c in paired_sh4} for c, v in top],
    }


def boundary(ga, paired):
    regions = defaultdict(lambda: Counter())
    for fn in ga.starts:
        size = ga.size(fn)
        key = f"0x{fn & ~0xFFFF:08X}"
        r = regions[key]
        r["functions"] += 1
        r["bytes"] += size
        if fn in paired:
            r["paired_functions"] += 1
            r["paired_bytes"] += size
    total = Counter()
    for r in regions.values():
        total.update(r)
    rows = {k: dict(v) for k, v in sorted(regions.items())}
    total = dict(total)
    total["paired_bytes_pct"] = round(100 * total["paired_bytes"] / total["bytes"], 2)
    total["paired_functions_pct"] = round(
        100 * total["paired_functions"] / total["functions"], 2)
    return total, rows


# ---------------------------------------------------------------------------

def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sh4-image", type=Path, default=ps.DEFAULT_SH4_IMAGE)
    ap.add_argument("--sh4-symbols", type=Path, default=ps.DEFAULT_SH4_SYMBOLS)
    ap.add_argument("--sh4-call-targets", type=Path, default=ps.DEFAULT_SH4_CALL_TARGETS)
    ap.add_argument("--mips-elf", type=Path, default=ps.DEFAULT_MIPS_ELF)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--no-validation", action="store_true")
    args = ap.parse_args()

    for p, hint in ((args.sh4_image, "docs/decomp/REPRODUCIR.md"),
                    (args.mips_elf, "docs/plans/plan-port-ps2-uni.md § 0")):
        if not p.exists():
            print(f"falta {p} (no está en git; ver {hint})")
            return 1

    strings = ps.compute(args.sh4_image, args.sh4_symbols,
                         args.sh4_call_targets, args.mips_elf)
    sh4, words, vaddr = strings["sh4_image"], strings["mips_words"], strings["mips_vaddr"]

    sh4_code_end = max(strings["sh4_names"]) + 0x20
    calls_a = sh4_calls(sh4, sh4_code_end)
    ga = Graph(strings["sh4_starts"], calls_a,
               sh4_credible_targets(sh4, calls_a, set(strings["sh4_starts"])))
    m_end = mips_code_end(words, vaddr)
    gb = Graph([s for s in strings["mips_starts"] if s < m_end],
               mips_calls(words, vaddr, m_end))

    # Las semillas se reubican en la partición refinada por los destinos de
    # llamada: un par por cadenas cuya función SH-4 quedó partida en dos se
    # asigna a la mitad que contiene las referencias.
    seeds = {}
    for row in strings["rows"]:
        a = ga.containing(int(row["addr_sh4"], 16) + row["sh4_site_distance"])
        b = int(row["addr_mips"], 16)
        seeds[a] = b
    found = propagate(ga, gb, seeds)

    rows = [dict(r, addr_sh4=f"0x{ga.containing(int(r['addr_sh4'], 16) + r['sh4_site_distance']):08X}")
            for r in strings["rows"]]
    for a, (b, n, kinds) in sorted(found.items()):
        rows.append({
            "addr_sh4": f"0x{a:08X}",
            "name_sh4": strings["sh4_names"].get(a),
            "sh4_entry_source": strings["entry_source"](a),
            "addr_mips": f"0x{b:08X}",
            "confidence": "M" if n >= 3 else "B",
            "evidence": {"method": "callgraph", "votes": n, "via": kinds},
        })

    paired = {int(r["addr_sh4"], 16): int(r["addr_mips"], 16) for r in rows}
    total, regions = boundary(ga, paired)
    conf = Counter((r["evidence"]["method"], r["confidence"]) for r in rows)

    validation = None
    if not args.no_validation:
        validation = {
            "holdout": holdout(ga, gb, seeds),
            "local_order_strings": local_order(seeds),
            "local_order_callgraph": local_order({a: b for a, (b, _, _) in found.items()}),
            "local_order_callgraph_M": local_order(
                {a: b for a, (b, n, _) in found.items() if n >= 3}),
            "local_order_callgraph_B": local_order(
                {a: b for a, (b, n, _) in found.items() if n < 3}),
        }

    out = {
        "generated_by": "scripts/kofxi/propagate_ps2_pairs.py "
                        "(cadenas: pair_ps2_strings.py)",
        "inputs": strings["inputs"] | {
            "sh4_functions_after_call_targets": len(ga.starts),
            "mips_functions_after_call_targets": len(gb.starts),
            "mips_code_end": f"0x{m_end:08X}",
            "max_indeg_ratio": MAX_INDEG_RATIO,
            "min_votes": MIN_VOTES,
        },
        "stats": strings["stats"] | {
            "callgraph_pairs": len(found),
            "by_method_confidence": {f"{m}:{c}": n for (m, c), n in sorted(conf.items())},
            "total_pairs": len(rows),
        },
        "validation": validation,
        "boundary": {"total": total, "by_region": regions,
                     "api_surface": api_surface(ga, paired)},
        "pairs": sorted(rows, key=lambda r: r["addr_sh4"]),
        "ambiguous": strings["ambiguous_rows"],
    }
    args.out.write_text(json.dumps(out, indent=2, ensure_ascii=False) + "\n")
    print(json.dumps({k: out[k] for k in ("stats", "validation")}, indent=2))
    print(json.dumps(out["boundary"]["total"], indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
