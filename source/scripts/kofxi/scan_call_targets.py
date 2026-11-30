#!/usr/bin/env python3
"""Escanea la imagen de KOF XI buscando direcciones usadas como puntero a función.

Paso 2 de docs/plans/plan_port_multiplataforma.md. El despachador estático
necesita el conjunto de direcciones que el juego puede invocar por valor, y ese
conjunto NO es el de funciones que Ghidra reconoce: hay funciones alcanzables
solo por tablas de punteros que el análisis no detectó (`0x8C010C74` y
`0x8C010C8A` son dos casos verificados).

Clasifica cada destino en tres cubos, con la confianza de las convenciones:

  known      (A) ya es entry de una función en Ghidra
  probable   (M) no lo es, pero está precedido por `rts`/`rte` + delay slot,
                 o sea la función anterior termina justo antes: pinta de entry
  unclear    (B) el resto: salto interno, tabla de switch, o un dato que
                 casualmente cae en el rango de código

Solo `known` se puede despachar hoy. `probable` es trabajo de análisis: hay que
crear la función en Ghidra y levantarla antes de que el despachador la pueda
resolver. `unclear` no va al despachador: los saltos internos se resuelven como
`switch` dentro de su función.

Salida: JSON en docs/decomp/kofxi/call_targets.json (se versiona: es el
resultado de un análisis, no un dump crudo del decompilador).
"""

import argparse
import json
import struct
from collections import Counter
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]

DEFAULT_IMAGE = REPO / "decrypted" / "ax3201p01.fmem1.dec"
DEFAULT_SYMBOLS = REPO / "docs" / "decomp" / "kofxi" / "ghidra_symbols.json"
DEFAULT_OUT = REPO / "docs" / "decomp" / "kofxi" / "call_targets.json"

# Base de la imagen completa: file+0x100 se carga en 0x8C010000.
IMAGE_BASE = 0x8C00FF00
HEADER_SIZE = 0x100

# Instrucciones SH-4 que terminan una función (seguidas de su delay slot).
SH4_RTS = 0x000B
SH4_RTE = 0x002B

# Stubs SH-4 que startup_install_vectors escribe en RAM baja. No son funciones
# del binario, pero el juego los guarda como punteros: *0x8C1164C8 = 0x8C000000
# es el valor por defecto de un puntero global a función. Ver
# docs/decomp/kofxi/startup.md.
LOW_RAM_STUBS = {
    0x8C000000: "stub_halt",
    0x8C000010: "stub_rte",
    0x8C000018: "stub_rts",
}


def load_header(image: bytes) -> dict:
    """Campos de la cabecera SYSTEM_X_APP que definen el rango cargado."""
    def u32(off):
        return struct.unpack_from("<I", image, off)[0]

    return {
        "src_offset": u32(0x60),
        "destination": u32(0x64),
        "length": u32(0x68),
        "entry": u32(0x6C),
    }


def scan(image: bytes, entries: set, code_end: int) -> dict:
    """Recorre los slots de 4 bytes alineados buscando punteros al código."""
    header = load_header(image)
    code_beg = header["destination"]
    loaded_end = code_beg + header["length"]

    def halfword(addr):
        off = addr - IMAGE_BASE
        if 0 <= off < len(image) - 1:
            return struct.unpack_from("<H", image, off)[0]
        return None

    known, probable, unclear = {}, {}, {}
    runs, current = [], []

    limit = loaded_end - IMAGE_BASE
    for off in range(HEADER_SIZE, limit - 3, 4):
        value = struct.unpack_from("<I", image, off)[0]
        slot = IMAGE_BASE + off

        if not (code_beg <= value < code_end) or value % 2:
            if current:
                runs.append(current)
                current = []
            continue

        current.append(slot)
        if value in entries:
            known.setdefault(value, []).append(slot)
        elif halfword(value - 4) in (SH4_RTS, SH4_RTE):
            probable.setdefault(value, []).append(slot)
        else:
            unclear.setdefault(value, []).append(slot)

    if current:
        runs.append(current)

    return {
        "header": {k: f"0x{v:08X}" for k, v in header.items()},
        "code_range": [f"0x{code_beg:08X}", f"0x{code_end:08X}"],
        "runs": runs,
        "known": known,
        "probable": probable,
        "unclear": unclear,
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--image", type=Path, default=DEFAULT_IMAGE)
    ap.add_argument("--symbols", type=Path, default=DEFAULT_SYMBOLS)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()

    if not args.image.exists():
        print(f"falta la imagen descifrada: {args.image}")
        print("  (no está en git; ver docs/decomp/REPRODUCIR.md)")
        return 1

    image = args.image.read_bytes()
    symbols = json.loads(args.symbols.read_text())
    funcs = {int(f["addr"], 16): f["name"] for f in symbols["functions"]}
    entries = set(funcs)

    # El código termina donde empiezan los punteros del linker (0x8C108B68); la
    # última función reconocida está en 0x8C108B48. Se deriva en vez de
    # hardcodearlo para que siga valiendo si Ghidra encuentra más funciones.
    code_end = max(entries) + 0x20

    result = scan(image, entries, code_end)

    dist = Counter(len(r) for r in result["runs"])
    tables = [r for r in result["runs"] if len(r) >= 4]

    # Lo que el despachador puede resolver hoy: entries conocidos + los stubs
    # de RAM baja. Las `probable` necesitan análisis antes.
    callable_now = {f"0x{a:08X}": funcs[a] for a in sorted(result["known"])}
    for addr, name in sorted(LOW_RAM_STUBS.items()):
        callable_now[f"0x{addr:08X}"] = name

    out = {
        "_comment": "Generado por scripts/kofxi/scan_call_targets.py. No editar a mano.",
        "header": result["header"],
        "code_range": result["code_range"],
        "summary": {
            "ghidra_functions": len(entries),
            "known_targets": len(result["known"]),
            "probable_new_entries": len(result["probable"]),
            "unclear_targets": len(result["unclear"]),
            "pointer_tables_ge4": len(tables),
            "low_ram_stubs": len(LOW_RAM_STUBS),
            "callable_set_size": len(callable_now),
        },
        "callable": callable_now,
        "probable_new_entries": {
            f"0x{a:08X}": [f"0x{s:08X}" for s in slots]
            for a, slots in sorted(result["probable"].items())
        },
        "unclear_targets": {
            f"0x{a:08X}": [f"0x{s:08X}" for s in slots]
            for a, slots in sorted(result["unclear"].items())
        },
    }

    args.out.write_text(json.dumps(out, indent=1) + "\n")

    s = out["summary"]
    print(f"funciones reconocidas por Ghidra        : {s['ghidra_functions']}")
    print(f"destinos que ya son entry conocido      : {s['known_targets']}")
    print(f"entries probables sin reconocer (conf M): {s['probable_new_entries']}")
    print(f"destinos sin clasificar (conf B)        : {s['unclear_targets']}")
    print(f"tablas de punteros (rachas >= 4)        : {s['pointer_tables_ge4']}")
    print(f"conjunto invocable hoy (known + stubs)  : {s['callable_set_size']}")
    print(f"-> {args.out.relative_to(REPO)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
