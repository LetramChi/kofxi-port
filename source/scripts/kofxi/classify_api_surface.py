#!/usr/bin/env python3
"""Clasifica la superficie de API: lo que la lógica del juego llama fuera de su banda.

Paso 1 del camino a la meta en docs/research/2026-09-28-handoff-ps2.md. La
pregunta es si las funciones de plataforma que el juego llama directamente
forman una API reemplazable (HLE) o si hay que emular el hardware.

Categorías:

  gfx       registros PVR/TA/SPG, FIFO del TA, VRAM, PVR-DMA, ch2-DMA
  audio     AICA (registros y RAM), G2-DMA, CRI ADX/ADXT/ADXF, AIFF/WAVE
  input     Maple
  storage   placa del cart (EPR/MPR), GD/G1, flash, SRAM de backup, CRI cvFs
  system    interrupciones de Holly y periféricos internos del SH-4 (TMU,
            DMAC, caché), registro de handlers
  math      matemática en FPU (matrices, vectores, trigonometría): software
            portable, pero usa idioms de la FPU del SH-4 (`ftrv`, `fipr`,
            pares `fmov` con FPSCR.SZ, pila de matrices sobre GBR) que hay
            que traducir con cuidado
  debug     salida por el puerto serie del SH-4 (SCIF). Es incidental: no se
            propaga a quien la llama, o todo lo que imprime un error saldría
            como plataforma
  libc      `libc_*` y helpers de compilador ya identificados (runtime)
  software  sin ninguna evidencia de plataforma: candidata a portable tal cual

Señales, en orden de fuerza. La primera que da resultado fija `kind`:

  direct      la función carga de sus pools (`mov.l @(disp,PC)`) una
              dirección de hardware. Rangos estrictos: una constante física
              baja como 0x00800000 suele ser una máscara, 0xA0000000 exacto
              es la base P2 para punteros sin caché (no flash), y las
              máscaras de bits altos (0xFF000000, 0xFFFF0000) no cuentan.
  name        nombre de módulo en Ghidra (`gfx_`, `cart_io_`, `timer_`,
              `registry_`), rango de módulo documentado (KNOWN_MODULES),
              función documentada (KNOWN_FUNCTIONS) o cadenas propias de CRI.
  fpu         ≥ MATH_FPU_RATIO de instrucciones FPU, o `ftrv`/`fipr` → math.
  globals     comparte globales en RAM (literales 0x8C1xxxxx–0x8CFxxxxx) con
              funciones ya etiquetadas por direct, name o transitive, en la
              API o en su vecindad. Mayoría de votos, y solo cuentan globales
              usados por ≤ GLOBAL_MAX_USERS funciones, para descartar los
              genéricos (heap, contadores).
  transitive  sus callees fuera de la banda de juego tocan hardware o tienen
              etiqueta direct/name (hasta TRANSITIVE_DEPTH niveles; incluye
              `jmp @Rn` por pool, los saltos de cola). Es un envoltorio: para HLE, la línea de corte
              está en ella o más abajo.
  neighbor    las funciones etiquetadas más cercanas por debajo y por encima,
              dentro de NEIGHBOR_SPAN bytes, coinciden. Las unidades de
              compilación son contiguas.
  critical_section  accede a SR (`stc SR,Rn` / `ldc Rm,SR`) para enmascarar
              interrupciones. Dice que la función está acoplada a
              interrupciones (en un port, un mutex), pero no de qué dominio es
              (un driver de sonido o de input también las usa). Por eso es la
              última señal y no propaga etiquetas.

Cada fila lleva además `critical_section: true/false`, sea cual sea la
categoría.

Muchas funciones de la API no tocan registros: el código de dibujo arma
listas de display en RAM que el driver manda al TA por DMA. Por eso
"software" **no** significa "portable" hasta revisarla; significa "sin
evidencia".

Límites: las llamadas indirectas no se siguen (la huella es una cota
inferior), y la partición de funciones es la de propagate_ps2_pairs.py.
**Input es un hueco conocido:** el driver de Maple accede a sus registros
a través de una tabla de direcciones en datos (0x8C10ACA8) y se alcanza por
llamadas indirectas, así que ninguna señal lo ve. Solo cuentan como input
las funciones que la documentación ya identificó.

Salida: docs/decomp/kofxi/api_surface.json (se versiona).
"""

from __future__ import annotations

import argparse
import json
import struct
from collections import Counter, defaultdict
from pathlib import Path

try:
    from scripts.kofxi import pair_ps2_strings as ps
    from scripts.kofxi import propagate_ps2_pairs as pp
except ImportError:                                # ejecutado como script
    import pair_ps2_strings as ps
    import propagate_ps2_pairs as pp

REPO = ps.REPO
DEFAULT_OUT = REPO / "docs" / "decomp" / "kofxi" / "api_surface.json"
DEFAULT_PAIRS = REPO / "docs" / "decomp" / "kofxi" / "ps2_pairs.json"

TRANSITIVE_DEPTH = 6
GLOBAL_MAX_USERS = 24
MATH_FPU_RATIO = 0.40
NEIGHBOR_SPAN = 0x1000
RAM_DATA = (0x8C100000, 0x8D000000)
# Funciones cuya categoría ya está en la documentación del repo.
KNOWN_FUNCTIONS = {
    0x8C01BAE0: "input",    # docs/decomp/kofxi/README.md, "lectura/dispatch de input"
    0x8C0F91BC: "input",    # idem
}
# Rangos de módulo con frontera documentada: (categoría, inicio, fin excl.).
KNOWN_MODULES = [
    ("storage", 0x8C03E410, 0x8C03FBFA),   # cart_io; docs/decomp/kofxi/cart_io.md
]
NAME_PREFIX = {"gfx_": "gfx", "cart_io_": "storage", "timer_": "system",
               "registry_": "system", "irq_": "system", "libc_": "libc"}

# (categoría, subsistema, inicio, fin exclusivo). Direcciones P2 (0xA...) y
# sus alias físicos/P1 se normalizan con & 0x1FFFFFFF antes de comparar.
HW_RANGES = [
    ("gfx", "PVR core/SPG", 0x005F8000, 0x005FA000),
    ("gfx", "PVR-DMA", 0x005F7C00, 0x005F7D00),
    ("gfx", "ch2-DMA (TA)", 0x005F6800, 0x005F6820),
    ("gfx", "TA FIFO", 0x10000000, 0x14000000),
    ("gfx", "VRAM", 0x04000000, 0x06000000),
    ("audio", "G2-DMA (AICA)", 0x005F7800, 0x005F7900),
    ("audio", "AICA regs", 0x00700000, 0x00710000),
    ("audio", "AICA RAM", 0x00800000, 0x00A00000),
    ("input", "Maple", 0x005F6C00, 0x005F6D00),
    ("storage", "cart EPR/MPR", 0x005F7000, 0x005F7100),
    ("storage", "GD/G1", 0x005F7400, 0x005F7500),
    ("storage", "flash", 0x00000000, 0x00020000),
    ("storage", "SRAM backup", 0x00200000, 0x00220000),
    ("system", "Holly IRQ", 0x005F6900, 0x005F6A00),
]
SH4_ONCHIP = [
    ("system", "SH-4 CCN", 0xFF000000, 0xFF100000),
    ("system", "SH-4 BSC", 0xFF800000, 0xFF900000),
    ("system", "SH-4 DMAC", 0xFFA00000, 0xFFB00000),
    ("system", "SH-4 CPG/WDT", 0xFFC00000, 0xFFD00000),
    ("system", "SH-4 TMU/RTC", 0xFFD80000, 0xFFE00000),
    ("debug", "SH-4 SCIF", 0xFFE80000, 0xFFF00000),
]
PRIORITY = ["gfx", "audio", "input", "storage", "system", "debug"]
# Categorías que no se heredan (transitive/globals/neighbor): describen la
# función, no el dominio de quien la usa.
NON_PROPAGATING = {"math", "debug", "libc"}


def is_high_mask(value: int) -> bool:
    """0xFF000000, 0xFFFF0000...: máscaras de bits altos, no registros."""
    inv = ~value & 0xFFFFFFFF
    return value != 0 and inv & (inv + 1) == 0


def hw_of(value: int) -> tuple[str, str] | None:
    """(categoría, subsistema) si `value` es una dirección de hardware."""
    if is_high_mask(value):
        return None
    for cat, sub, lo, hi in SH4_ONCHIP:
        if lo <= value < hi:
            return cat, sub
    if value in (0x10000000, 0x10800000, 0x11000000):
        return "gfx", "TA FIFO"                    # destinos físicos del ch2-DMA
    if value >> 29 != 5 or value == 0xA0000000:    # solo P2 (0xA0000000-0xBFFFFFFF)
        return None
    phys = value & 0x1FFFFFFF
    for cat, sub, lo, hi in HW_RANGES:
        if lo <= phys < hi:
            return cat, sub
    return None


def pool_slots(image: bytes, code_end: int) -> set[int]:
    """Medias palabras que algún `mov.l`/`mov.w @(disp,PC)` usa como literal.

    Los cuerpos de función incluyen sus pools; sin excluirlos, un dato con
    forma de `stc SR` o de `mov.l` contamina las señales."""
    beg, end = ps.sh4_header(image)
    slots = set()
    for pc in range(beg, code_end - 1, 2):
        w = struct.unpack_from("<H", image, pc - ps.SH4_IMAGE_BASE)[0]
        if w >> 12 == 0xD:                               # mov.l
            lit = ps.sh4_movl_target(pc, w)
            slots.update((lit, lit + 2))
        elif w >> 12 == 0x9:                             # mov.w
            slots.add(pc + 4 + (w & 0xFF) * 2)
    return slots


def insn_features(image: bytes, start: int, end: int, pools: set[int]) -> dict:
    n = fpu = vec = sr = 0
    for pc in range(start, max(end, start + 2) - 1, 2):
        if pc in pools:
            continue
        w = struct.unpack_from("<H", image, pc - ps.SH4_IMAGE_BASE)[0]
        n += 1
        if w >> 12 == 0xF:
            fpu += 1
        if w & 0xF3FF == 0xF1FD or w & 0xF0FF == 0xF0ED:   # ftrv / fipr
            vec += 1
        if w & 0xF0FF in (0x400E, 0x0002):                  # ldc Rm,SR / stc SR,Rn
            sr += 1
    return {"n": max(n, 1), "fpu": fpu, "vec": vec, "sr": sr}


def function_literals(image: bytes, start: int, end: int, pools: set[int]) -> list[int]:
    """Valores cargados por `mov.l @(disp,PC)` entre start y end."""
    beg, img_end = ps.sh4_header(image)
    out = []
    for pc in range(start, end - 1, 2):
        if pc in pools:
            continue
        w = struct.unpack_from("<H", image, pc - ps.SH4_IMAGE_BASE)[0]
        lit = ps.sh4_movl_target(pc, w)
        if lit is not None and beg <= lit <= img_end - 4:
            out.append(struct.unpack_from("<I", image, lit - ps.SH4_IMAGE_BASE)[0])
    return out


def classify(footprint: Counter) -> str | None:
    for cat in PRIORITY:
        if any(c == cat for c, _ in footprint):
            return cat
    return None


def classify_name(name: str | None, strings: set[str], addr: int = 0) -> str | None:
    if addr in KNOWN_FUNCTIONS:
        return KNOWN_FUNCTIONS[addr]
    for cat, lo, hi in KNOWN_MODULES:
        if lo <= addr < hi:
            return cat
    for prefix, cat in NAME_PREFIX.items():
        if name and name.startswith(prefix):
            return cat
    low = " ".join(strings).lower()
    if "cvfs" in low:
        return "storage"
    if any(k in low for k in ("adx", "aiff", "wave")):
        return "audio"
    return None


def sh4_jmp_targets(image: bytes, code_end: int) -> list[tuple[int, int]]:
    """`jmp @Rn` con Rn cargado de un literal: saltos de cola (solo huella)."""
    beg, end = ps.sh4_header(image)
    out, loaded = [], {}
    for pc in range(beg, code_end - 1, 2):
        w = struct.unpack_from("<H", image, pc - ps.SH4_IMAGE_BASE)[0]
        if w >> 12 == 0xD:
            lit = ps.sh4_movl_target(pc, w)
            if beg <= lit <= end - 4:
                loaded[(w >> 8) & 15] = (pc, struct.unpack_from(
                    "<I", image, lit - ps.SH4_IMAGE_BASE)[0])
        elif w & 0xF0FF == 0x402B:
            reg = (w >> 8) & 15
            if reg in loaded and pc - loaded[reg][0] <= pp.SH4_LOAD_TO_CALL:
                t = loaded[reg][1]
                if beg <= t < code_end and t % 2 == 0:
                    out.append((pc, t))
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--pairs", type=Path, default=DEFAULT_PAIRS)
    args = ap.parse_args()

    S = ps.compute(ps.DEFAULT_SH4_IMAGE, ps.DEFAULT_SH4_SYMBOLS,
                   ps.DEFAULT_SH4_CALL_TARGETS, ps.DEFAULT_MIPS_ELF)
    image = S["sh4_image"]
    code_end = max(S["sh4_names"]) + 0x20
    calls = pp.sh4_calls(image, code_end)
    ga = pp.Graph(S["sh4_starts"], calls,
                  pp.sh4_credible_targets(image, calls, set(S["sh4_starts"])))
    paired = {int(r["addr_sh4"], 16)
              for r in json.loads(args.pairs.read_text())["pairs"]}
    names = S["sh4_names"]

    refs_by_fn = defaultdict(set)  # noqa: E305
    for site, s in ps.sh4_string_refs(image):
        fn = ga.containing(site)
        if fn is not None:
            refs_by_fn[fn].add(s.decode("cp932"))

    lo, hi = pp.GAME_BAND

    def in_game(a):
        return lo <= a < hi

    pools = pool_slots(image, code_end)
    tails = defaultdict(list)
    for site, t in sh4_jmp_targets(image, code_end):
        fn = ga.containing(site)
        if fn is not None and t != fn:
            tails[fn].append(t)

    literals = {}
    def lits(fn):
        if fn not in literals:
            literals[fn] = function_literals(image, fn, fn + ga.size(fn), pools)
        return literals[fn]

    def direct_fp(fn):
        return Counter(h for h in map(hw_of, lits(fn)) if h)

    def transitive_fp(fn):
        """Huella de hardware y etiquetas fuertes (sin math) bajo `fn`."""
        fp, seen, frontier = Counter(), {fn}, [fn]
        for _ in range(TRANSITIVE_DEPTH):
            nxt = []
            for f in frontier:
                for c in list(ga.callees.get(f, ())) + tails.get(f, []):
                    if c in seen or in_game(c):
                        continue
                    seen.add(c)
                    fp.update({k: v for k, v in direct_fp(c).items()
                               if k[0] not in NON_PROPAGATING})
                    if c in strong and strong[c][0] not in NON_PROPAGATING:
                        fp[(strong[c][0], f"etiqueta de 0x{c:08X}")] += 1
                    nxt.append(c)
            frontier = nxt
        return fp, len(seen) - 1

    def ram_globals(fn):
        return {v & ~3 for v in lits(fn) if RAM_DATA[0] <= v < RAM_DATA[1]}

    game_callers = defaultdict(set)
    for fn, callees in ga.callees.items():
        if in_game(fn):
            for c in callees:
                if not in_game(c):
                    game_callers[c].add(fn)

    # Etiquetas fuertes (direct/name) sobre todo lo que no es banda de juego:
    # alimentan las señales globals y neighbor.
    outside = [f for f in ga.starts if not in_game(f)]
    strong = {}
    feats = {}
    for f in outside:
        feats[f] = insn_features(image, f, f + ga.size(f), pools)
    for f in outside:
        if f in KNOWN_FUNCTIONS:
            strong[f] = (KNOWN_FUNCTIONS[f], "name")
            continue
        cat = classify(direct_fp(f))
        if cat:
            strong[f] = (cat, "direct")
            continue
        cat = classify_name(names.get(f), refs_by_fn.get(f, set()), f)
        if cat:
            strong[f] = (cat, "name")
            continue
        ft = feats[f]
        if ft["vec"] or ft["fpu"] >= MATH_FPU_RATIO * ft["n"]:
            strong[f] = ("math", "fpu")

    # Segunda pasada: la vía transitiva (solo hardware y etiquetas fuertes)
    # también vota en globals. Las etiquetas de globals/neighbor no votan.
    voters = dict(strong)
    for f in outside:
        if f not in voters:
            cat = classify(transitive_fp(f)[0])
            if cat:
                voters[f] = (cat, "transitive")

    users = defaultdict(set)
    for f in outside:
        for g in ram_globals(f):
            users[g].add(f)

    def by_globals(fn):
        votes = Counter()
        for g in ram_globals(fn):
            if len(users[g]) > GLOBAL_MAX_USERS:
                continue
            for u in users[g]:
                if u != fn and u in voters and voters[u][0] not in NON_PROPAGATING:
                    votes[voters[u][0]] += 1
        if not votes:
            return None
        (cat, n), *rest = votes.most_common()
        if rest and rest[0][1] * 2 > n:
            return None
        return cat

    strong_sorted = sorted(strong)

    def by_neighbor(fn):
        import bisect
        i = bisect.bisect_left(strong_sorted, fn)
        below = strong_sorted[i - 1] if i > 0 else None
        above = strong_sorted[i] if i < len(strong_sorted) else None
        if below is None or above is None:
            return None
        if fn - below > NEIGHBOR_SPAN or above - fn > NEIGHBOR_SPAN:
            return None
        if strong[below][0] == strong[above][0] and strong[below][0] not in NON_PROPAGATING:
            return strong[below][0]
        return None

    rows = []
    for fn, callers in game_callers.items():
        band = "plataforma" if fn < lo else "runtime"
        d = direct_fp(fn)
        t, reach = transitive_fp(fn)
        strs = refs_by_fn.get(fn, set())
        if fn in strong:
            cat, kind = strong[fn]
        elif (cat := by_globals(fn)):
            kind = "globals"
        elif (cat := classify(t)):
            kind = "transitive"
        elif (cat := by_neighbor(fn)):
            kind = "neighbor"
        elif feats[fn]["sr"]:
            cat, kind = "system", "critical_section"
        else:
            cat, kind = "software", "none"
        rows.append({
            "addr_sh4": f"0x{fn:08X}",
            "name": names.get(fn),
            "band": band,
            "category": cat,
            "kind": kind,
            "game_callers": len(callers),
            "has_ps2_twin": fn in paired,
            "size": ga.size(fn),
            "critical_section": bool(feats[fn]["sr"]),
            "reach": reach,
            "hw_direct": sorted({f"{c}:{s}" for c, s in d}),
            "hw_transitive": sorted({f"{c}:{s}" for c, s in t} - {f"{c}:{s}" for c, s in d}),
            "strings": sorted(strs)[:4],
        })
    rows.sort(key=lambda r: (r["band"], r["category"], -r["game_callers"]))

    summary = defaultdict(Counter)
    for r in rows:
        summary[r["band"]][f"{r['category']}:{r['kind']}"] += 1
    weight = defaultdict(Counter)
    for r in rows:
        weight[r["band"]][r["category"]] += r["game_callers"]

    out = {
        "generated_by": "scripts/kofxi/classify_api_surface.py",
        "game_band": [f"0x{lo:08X}", f"0x{hi:08X}"],
        "transitive_depth": TRANSITIVE_DEPTH,
        "summary": {b: dict(sorted(c.items())) for b, c in sorted(summary.items())},
        "game_call_edges_by_category": {b: dict(c.most_common()) for b, c in sorted(weight.items())},
        "functions": rows,
    }
    args.out.write_text(json.dumps(out, indent=2, ensure_ascii=False) + "\n")
    print(json.dumps({k: out[k] for k in ("summary", "game_call_edges_by_category")},
                     indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
