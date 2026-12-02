#!/usr/bin/env python3
"""Empareja funciones SH-4 (Atomiswave) con sus gemelas MIPS (PS2) por cadenas.

Tarea D de docs/decomp/README.md § Segunda fuente. No necesita Ghidra ni
flycast: lee las dos imágenes y el inventario de funciones SH-4 ya exportado.

Método:

  1. SH-4: cada `mov.l @(disp,PC),Rn` (0xDnXX) carga un literal de pool. Si
     el literal apunta a una cadena C dentro de la imagen, el sitio de la
     instrucción es una referencia a esa cadena.
  2. MIPS: cada `lui rt,hi` seguido (en la misma función, dentro de una
     ventana corta) de `addiu`/`ori` con base `rt` arma una dirección. Si
     apunta a una cadena C, el sitio del `addiu` es una referencia.
  3. Cada referencia se asigna a la función que la contiene: en SH-4, la
     entry más cercana por debajo entre las de Ghidra (ghidra_symbols.json)
     y las `probable_new_entries` de call_targets.json, que Ghidra aún no
     creó, y los prólogos `sts.l pr,@-r15` (con sus `mov.l rN,@-r15`
     previos), que cubren funciones llamadas solo por `bsr`/`jsr` directos
     que ningún inventario tiene (sin ellos, las `cvFs*` de CRI salen
     fusionadas en una sola función); en MIPS,
     el inicio más cercano por debajo entre destinos de `jal` y prólogos
     `addiu sp,sp,-N` (el ELF no tiene símbolos).
  4. Se intersecta por **contenido** de la cadena, no por dirección. Una
     cadena es *única* si en cada binario la referencia exactamente una
     función. Las cadenas únicas proponen pares, y el par se queda solo si
     es **mutuamente exclusivo**: la función SH-4 no apunta a otra MIPS
     por ninguna cadena única, y al revés.

Confianza (convención del repo):

  A  ≥2 cadenas únicas y exclusividad mutua
  M  1 cadena única y exclusividad mutua
  B  las cadenas únicas apuntan a más de un candidato (va a `ambiguous`)

Lo que NO resuelve: funciones sin cadenas, cadenas que solo se alcanzan por
tablas de punteros en datos (se cuentan en `stats`, no se siguen) y funciones
que no están en ninguno de los dos inventarios SH-4 (la referencia cae en la
función anterior; `sh4_site_distance` lo delata cuando es grande).
`sh4_entry_source` dice de qué inventario sale la entry SH-4: `ghidra`,
`probable` (call_targets.json) o `prologue` (heurística). Con las dos
últimas, la función todavía no existe en Ghidra.

Salida: esta etapa solo imprime estadísticas (o escribe donde diga `--out`).
docs/decomp/kofxi/ps2_pairs.json lo genera propagate_ps2_pairs.py, que la
llama y agrega los pares por call graph. Se citan como mucho 60 caracteres de
cada cadena usada como evidencia.
"""

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import struct
from collections import defaultdict
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]

DEFAULT_SH4_IMAGE = REPO / "decrypted" / "ax3201p01.fmem1.dec"
DEFAULT_SH4_SYMBOLS = REPO / "docs" / "decomp" / "kofxi" / "ghidra_symbols.json"
DEFAULT_SH4_CALL_TARGETS = REPO / "docs" / "decomp" / "kofxi" / "call_targets.json"
DEFAULT_MIPS_ELF = REPO / "ps2_extracted" / "SLPS_256.60"
DEFAULT_OUT = REPO / "docs" / "decomp" / "kofxi" / "ps2_pairs.json"

# SH-4: file+0x100 se carga en 0x8C010000 (igual que scan_call_targets.py).
SH4_IMAGE_BASE = 0x8C00FF00

MIPS_LUI_WINDOW = 24          # instrucciones entre lui y su addiu/ori
MIN_STRING_LEN = 4
MAX_STRING_LEN = 256
EVIDENCE_CHARS = 60

MIPS_JR_RA = 0x03E00008


# ---------------------------------------------------------------------------
# Cadenas
# ---------------------------------------------------------------------------

def read_c_string(buf: bytes, off: int) -> bytes | None:
    """Devuelve la cadena C en `off` si parece texto; None si no."""
    if not 0 <= off < len(buf):
        return None
    end = buf.find(b"\x00", off, off + MAX_STRING_LEN + 1)
    if end < 0:
        return None
    raw = buf[off:end]
    if len(raw) < MIN_STRING_LEN:
        return None
    try:
        text = raw.decode("cp932")
    except UnicodeDecodeError:
        return None
    if not all(c.isprintable() or c in "\t\n\r" for c in text):
        return None
    if sum(c.isalpha() for c in text) < 2:
        return None
    return raw


# ---------------------------------------------------------------------------
# SH-4
# ---------------------------------------------------------------------------

def sh4_header(image: bytes) -> tuple[int, int]:
    dest, length = struct.unpack_from("<II", image, 0x64)
    return dest, dest + length


def sh4_movl_target(pc: int, insn: int) -> int | None:
    """Dirección del literal que carga `mov.l @(disp,PC),Rn`, o None."""
    if insn >> 12 != 0xD:
        return None
    return (pc & ~3) + 4 + (insn & 0xFF) * 4


def sh4_prologue_starts(image: bytes) -> set[int]:
    """Entradas por prólogo: `sts.l pr,@-r15` y los `mov.l rN,@-r15` previos.

    Solo cubre funciones no hoja; las hojas no guardan PR."""
    beg, end = sh4_header(image)

    def hw(addr: int) -> int:
        return struct.unpack_from("<H", image, addr - SH4_IMAGE_BASE)[0]

    starts = set()
    for pc in range(beg, end - 1, 2):
        if hw(pc) != 0x4F22:                       # sts.l pr, @-r15
            continue
        start = pc
        while start - 2 >= beg and hw(start - 2) & 0xFF0F == 0x2F06:
            start -= 2                             # mov.l rN, @-r15
        starts.add(start)
    return starts


def sh4_string_refs(image: bytes) -> list[tuple[int, bytes]]:
    """[(sitio de la instrucción, cadena)] para todo mov.l que apunte a texto."""
    beg, end = sh4_header(image)

    def off(addr: int) -> int:
        return addr - SH4_IMAGE_BASE

    refs = []
    for pc in range(beg, end - 1, 2):
        insn = struct.unpack_from("<H", image, off(pc))[0]
        lit = sh4_movl_target(pc, insn)
        if lit is None or not beg <= lit <= end - 4:
            continue
        value = struct.unpack_from("<I", image, off(lit))[0]
        if not beg <= value < end:
            continue
        s = read_c_string(image, off(value))
        if s is not None:
            refs.append((pc, s))
    return refs


# ---------------------------------------------------------------------------
# MIPS
# ---------------------------------------------------------------------------

def mips_segment(elf: bytes) -> tuple[int, int, int]:
    """(vaddr, file offset, filesz) del primer PT_LOAD con datos."""
    phoff, = struct.unpack_from("<I", elf, 0x1C)
    phentsize, phnum = struct.unpack_from("<HH", elf, 0x2A)
    for i in range(phnum):
        p_type, p_off, p_vaddr, _, p_filesz = struct.unpack_from(
            "<IIIII", elf, phoff + i * phentsize)
        if p_type == 1 and p_filesz:
            return p_vaddr, p_off, p_filesz
    raise ValueError("ELF sin segmento PT_LOAD con datos")


def mips_function_starts(words: list[int], vaddr: int) -> list[int]:
    """Inicios de función: prólogos `addiu sp,sp,-N` y destinos de `jal` creíbles."""
    end = vaddr + 4 * len(words)
    starts = {vaddr}
    prologues = set()
    for i, w in enumerate(words):
        if w & 0xFFFF8000 == 0x27BD8000:          # addiu sp, sp, -N
            prologues.add(vaddr + 4 * i)
    starts |= prologues
    for w in words:
        if w >> 26 != 0x03:                        # jal
            continue
        target = (w & 0x03FFFFFF) << 2 | (vaddr & 0xF0000000)
        if not vaddr <= target < end:
            continue
        idx = (target - vaddr) // 4
        # Un jal suelto en datos inventaría funciones: se acepta el destino
        # solo si es prólogo o si justo antes termina otra función.
        if target in prologues or (idx >= 2 and words[idx - 2] == MIPS_JR_RA):
            starts.add(target)
    return sorted(starts)


def mips_string_refs(elf: bytes, starts: list[int] | None = None
                     ) -> list[tuple[int, bytes]]:
    """[(sitio del addiu/ori, cadena)] para cada lui+addiu/ori que apunte a texto."""
    vaddr, foff, size = mips_segment(elf)
    seg = elf[foff:foff + size]
    words = list(struct.unpack_from(f"<{size // 4}I", seg))
    if starts is None:
        starts = mips_function_starts(words, vaddr)
    start_set = set(starts)

    refs = []
    lui: dict[int, tuple[int, int]] = {}           # reg -> (índice, hi)
    for i, w in enumerate(words):
        pc = vaddr + 4 * i
        if pc in start_set:
            lui.clear()
        op = w >> 26
        rs = (w >> 21) & 31
        rt = (w >> 16) & 31
        imm = w & 0xFFFF
        if op == 0x0F:                             # lui rt, imm
            lui[rt] = (i, imm)
            continue
        if op in (0x09, 0x0D) and rs in lui:       # addiu / ori rt, rs, imm
            at, hi = lui[rs]
            if i - at <= MIPS_LUI_WINDOW:
                lo = imm - 0x10000 if op == 0x09 and imm & 0x8000 else imm
                addr = ((hi << 16) + lo) & 0xFFFFFFFF
                if vaddr <= addr < vaddr + size:
                    s = read_c_string(seg, addr - vaddr)
                    if s is not None:
                        refs.append((pc, s))
        # Cualquier escritura a un registro invalida su lui pendiente.
        dest = None
        if op == 0x00:
            dest = (w >> 11) & 31                  # tipo R: rd
        elif op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
                    0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x37):
            dest = rt                              # tipo I que escribe rt
        elif op == 0x03:
            dest = 31                              # jal escribe ra
        if dest is not None and dest in lui and not (op == 0x0F):
            del lui[dest]
    return refs


# ---------------------------------------------------------------------------
# Emparejamiento
# ---------------------------------------------------------------------------

def containing(starts: list[int], site: int) -> int | None:
    i = bisect.bisect_right(starts, site) - 1
    return starts[i] if i >= 0 else None


def group_by_string(refs, starts):
    """cadena -> {función: [sitios]}"""
    out: dict[bytes, dict[int, list[int]]] = defaultdict(lambda: defaultdict(list))
    for site, s in refs:
        fn = containing(starts, site)
        if fn is not None:
            out[s][fn].append(site)
    return out


def pair(sh4_by_str, mips_by_str):
    shared = set(sh4_by_str) & set(mips_by_str)
    unique = {s for s in shared
              if len(sh4_by_str[s]) == 1 and len(mips_by_str[s]) == 1}

    votes: dict[tuple[int, int], list[bytes]] = defaultdict(list)
    for s in unique:
        a = next(iter(sh4_by_str[s]))
        b = next(iter(mips_by_str[s]))
        votes[(a, b)].append(s)

    sh4_partners = defaultdict(set)
    mips_partners = defaultdict(set)
    for a, b in votes:
        sh4_partners[a].add(b)
        mips_partners[b].add(a)

    pairs, ambiguous = [], []
    for (a, b), strs in votes.items():
        exclusive = len(sh4_partners[a]) == 1 and len(mips_partners[b]) == 1
        conf = ("A" if len(strs) >= 2 else "M") if exclusive else "B"
        (pairs if exclusive else ambiguous).append((a, b, conf, sorted(strs)))
    return shared, unique, pairs, ambiguous


def evidence(strs: list[bytes]) -> list[str]:
    return [s.decode("cp932")[:EVIDENCE_CHARS] for s in strs]


def md5(data: bytes) -> str:
    return hashlib.md5(data).hexdigest()


def compute(sh4_image: Path, sh4_symbols: Path, sh4_call_targets: Path,
            mips_elf: Path) -> dict:
    """Etapa de cadenas completa; la usa también propagate_ps2_pairs.py."""
    sh4 = sh4_image.read_bytes()
    elf = mips_elf.read_bytes()
    symbols = json.loads(sh4_symbols.read_text())
    sh4_names = {int(f["addr"], 16): f["name"] for f in symbols["functions"]}
    probable = set()
    if sh4_call_targets.exists():
        targets = json.loads(sh4_call_targets.read_text())
        probable = {int(a, 16) for a in targets["probable_new_entries"]} - set(sh4_names)
    prologue = sh4_prologue_starts(sh4) - set(sh4_names) - probable
    sh4_starts = sorted(set(sh4_names) | probable | prologue)

    vaddr, foff, size = mips_segment(elf)
    words = list(struct.unpack_from(f"<{size // 4}I", elf, foff))
    mips_starts = mips_function_starts(words, vaddr)

    sh4_refs = sh4_string_refs(sh4)
    mips_refs = mips_string_refs(elf, mips_starts)
    sh4_by_str = group_by_string(sh4_refs, sh4_starts)
    mips_by_str = group_by_string(mips_refs, mips_starts)
    shared, unique, pairs, ambiguous = pair(sh4_by_str, mips_by_str)

    def entry_source(a: int) -> str:
        if a in sh4_names:
            return "ghidra"
        if a in probable:
            return "probable"
        if a in prologue:
            return "prologue"
        return "call_target"

    def site_distance(a: int, strs: list[bytes]) -> int:
        return max(site - a for s in strs for site in sh4_by_str[s][a])

    def row(a, b, conf, strs):
        return {
            "addr_sh4": f"0x{a:08X}",
            "name_sh4": sh4_names.get(a),
            "sh4_entry_source": entry_source(a),
            "addr_mips": f"0x{b:08X}",
            "confidence": conf,
            "sh4_site_distance": site_distance(a, strs),
            "evidence": {"method": "strings", "strings": evidence(strs)},
        }

    order = {"A": 0, "M": 1, "B": 2}
    pairs.sort(key=lambda p: (order[p[2]], p[0]))
    ambiguous.sort(key=lambda p: (p[0], p[1]))
    conf_count = {c: sum(1 for p in pairs if p[2] == c) for c in "AM"}

    return {
        "sh4_image": sh4,
        "mips_words": words,
        "mips_vaddr": vaddr,
        "sh4_names": sh4_names,
        "sh4_starts": sh4_starts,
        "mips_starts": mips_starts,
        "entry_source": entry_source,
        "rows": [row(*p) for p in pairs],
        "ambiguous_rows": [row(*p) for p in ambiguous],
        "inputs": {
            "sh4_image_md5": md5(sh4),
            "mips_elf_md5": md5(elf),
            "sh4_functions_ghidra": len(sh4_names),
            "sh4_functions_probable": len(probable),
            "sh4_functions_prologue": len(prologue),
            "mips_function_starts": len(mips_starts),
        },
        "stats": {
            "sh4_string_refs": len(sh4_refs),
            "mips_string_refs": len(mips_refs),
            "sh4_distinct_strings": len(sh4_by_str),
            "mips_distinct_strings": len(mips_by_str),
            "shared_strings": len(shared),
            "unique_shared_strings": len(unique),
            "string_pairs": len(pairs),
            "string_pairs_A": conf_count["A"],
            "string_pairs_M": conf_count["M"],
            "string_ambiguous": len(ambiguous),
        },
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sh4-image", type=Path, default=DEFAULT_SH4_IMAGE)
    ap.add_argument("--sh4-symbols", type=Path, default=DEFAULT_SH4_SYMBOLS)
    ap.add_argument("--sh4-call-targets", type=Path, default=DEFAULT_SH4_CALL_TARGETS)
    ap.add_argument("--mips-elf", type=Path, default=DEFAULT_MIPS_ELF)
    ap.add_argument("--out", type=Path, default=None,
                    help="escribe solo los pares por cadenas aquí; el archivo "
                         "versionado lo genera propagate_ps2_pairs.py")
    args = ap.parse_args()

    for p, hint in ((args.sh4_image, "docs/decomp/REPRODUCIR.md"),
                    (args.mips_elf, "docs/plans/plan-port-ps2-uni.md § 0")):
        if not p.exists():
            print(f"falta {p} (no está en git; ver {hint})")
            return 1

    r = compute(args.sh4_image, args.sh4_symbols, args.sh4_call_targets, args.mips_elf)
    print(json.dumps(r["stats"], indent=2))
    if args.out:
        out = {"generated_by": "scripts/kofxi/pair_ps2_strings.py",
               "inputs": r["inputs"], "stats": r["stats"],
               "pairs": r["rows"], "ambiguous": r["ambiguous_rows"]}
        args.out.write_text(json.dumps(out, indent=2, ensure_ascii=False) + "\n")
        print(f"-> {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
