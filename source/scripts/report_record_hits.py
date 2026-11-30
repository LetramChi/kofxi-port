#!/usr/bin/env python3
"""Lee un log con lineas 'KOFXI_MPR_RECORD idx=N' (trace agregado 2026-08-26
en AWCartridge::WriteMem para el registro AW_MPR_RECORD_INDEX) y las resuelve
contra fs_extracted/_manifest.txt por indice G1ROM directo - sin ninguna
matematica de offset/banco de por medio, a diferencia de correlate_dma_lz.py.

Uso:
    python3 scripts/report_record_hits.py /tmp/algun_log.log fs_extracted/_manifest.txt
"""
from pathlib import Path
import argparse
import re


def load_manifest(path):
    rows = {}
    for line in path.read_text().splitlines():
        if not line or line.startswith('#'):
            continue
        fields = line.split('\t')
        if len(fields) < 5:
            continue
        idx, name, off, size, fname = fields[:5]
        rows[int(idx)] = (name, fname, int(off, 0), int(size, 0))
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log', type=Path)
    ap.add_argument('manifest', type=Path)
    args = ap.parse_args()
    rows = load_manifest(args.manifest)

    pat = re.compile(r'KOFXI_MPR_RECORD idx=(\d+)')
    seen_order = []
    seen_set = set()
    counts = {}
    for line in args.log.read_text(errors='replace').splitlines():
        m = pat.search(line)
        if not m:
            continue
        idx = int(m.group(1))
        counts[idx] = counts.get(idx, 0) + 1
        if idx not in seen_set:
            seen_set.add(idx)
            seen_order.append(idx)

    print(f"{len(seen_order)} indices G1ROM distintos pedidos via MPR_RECORD "
          f"({sum(counts.values())} escrituras totales)\n")
    print(f"{'orden':>5} {'idx':>5} {'hits':>5}  name")
    for order, idx in enumerate(seen_order, 1):
        name, fname, off, size = rows.get(idx, ("<desconocido>", "", 0, 0))
        print(f"{order:5d} {idx:5d} {counts[idx]:5d}  {name}")


if __name__ == '__main__':
    main()
