#!/usr/bin/env python3
"""Compara una traza MMIO de la BIOS (candidata) contra una de referencia.

Candidatas: la del C en host (trace_boot) o la de una BIOS reconstruida
capturada en flycast (scripts/bios/test_relocation.sh).

Ambas trazas son listas de transiciones (accesos consecutivos idénticos ya
colapsados). Se comparan por (op, width, addr, value) y en orden; el número de
repeticiones no se compara porque la duración de los polls depende del timing.

Uso: compare_bios_mmio_trace.py <referencia .jsonl> <candidata .jsonl>
Sale con 0 si son idénticas y con 1 en la primera divergencia (con contexto).
"""

from __future__ import annotations

import argparse
import json
from pathlib import Path

KEY = ("op", "width", "addr", "value")


def load(path: Path) -> list[dict]:
    rows = []
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        row = json.loads(line)
        if "format" in row:  # cabecera de metadatos del fixture
            continue
        rows.append(row)
    return rows


SPG_STATUS = "0xA05F810C"


def vsync_edges(rows: list[dict]) -> list[dict]:
    """Reemplaza cada ráfaga de lecturas seguidas de SPG_STATUS por un registro
    con el número de flancos de VSYNC 0 -> 1 que observó.

    Lo que el código hace con esas lecturas es esperar N vsyncs; la fase en que
    empieza la ráfaga (dentro o fuera del blanking) depende del tiempo que tomó
    lo anterior (p. ej. rellenar VRAM), que la HAL stub no modela. Las demás
    transiciones no cambian.
    """
    out: list[dict] = []
    run: list[dict] = []

    def flush() -> None:
        if not run:
            return
        prev = None
        edges = 0
        for r in run:
            v = int(r["value"], 16) & 0x2000
            if prev == 0 and v:
                edges += 1
            prev = v
        out.append({"op": "VSYNC", "width": 32, "addr": SPG_STATUS, "value": f"edges={edges}",
                    **({"pc_phys": run[0]["pc_phys"]} if "pc_phys" in run[0] else {})})
        run.clear()

    for r in rows:
        if r["op"] == "R" and r["addr"] == SPG_STATUS:
            run.append(r)
        else:
            flush()
            out.append(r)
    flush()
    return out


def key(row: dict) -> tuple:
    return tuple(row[k] for k in KEY)


def fmt(row: dict | None) -> str:
    if row is None:
        return "(fin de traza)"
    pc = f" pc={row['pc_phys']}" if "pc_phys" in row else ""
    return f"{row['op']}{row['width']:<2} {row['addr']} = {row['value']}{pc}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--context", type=int, default=4)
    parser.add_argument("--vsync-edges", action="store_true",
                        help="comparar cada ráfaga de lecturas de SPG_STATUS por su número "
                             "de flancos de VSYNC, no por la fase (ver vsync_edges)")
    parser.add_argument("--prefix", action="store_true",
                        help="comparar solo las primeras min(len) transiciones (caminos "
                             "que no terminan, como el bucle de ERROR 01)")
    args = parser.parse_args()

    ref = load(args.reference)
    cand = load(args.candidate)
    if args.vsync_edges:
        ref, cand = vsync_edges(ref), vsync_edges(cand)
        if args.prefix:
            # la última ráfaga de la traza cortada puede estar incompleta
            ref, cand = ref[:-1], cand[:-1]
    n = min(len(ref), len(cand)) if args.prefix else max(len(ref), len(cand))
    for i in range(n):
        r = ref[i] if i < len(ref) else None
        c = cand[i] if i < len(cand) else None
        if r is not None and c is not None and key(r) == key(c):
            continue
        print(f"DIVERGENCIA en la transición {i} (referencia {len(ref)}, candidata {len(cand)})")
        for j in range(max(0, i - args.context), i + args.context + 1):
            rj = ref[j] if j < len(ref) else None
            cj = cand[j] if j < len(cand) else None
            mark = ">>" if j == i else "  "
            print(f"{mark} {j:5d}  ref: {fmt(rj):<52} cand: {fmt(cj)}")
        return 1
    if args.prefix:
        print(f"OK: las primeras {n} transiciones son idénticas "
              f"(referencia {len(ref)}, candidata {len(cand)})")
    else:
        print(f"OK: {len(ref)} transiciones idénticas (op, ancho, dirección, valor, orden)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
