#!/usr/bin/env python3
"""Correlate GetDmaPtr log addresses with G1ROM manifest ranges."""
from pathlib import Path
import argparse
import re


def load_manifest(path):
    rows = []
    for line in path.read_text().splitlines():
        if not line or line.startswith('#'):
            continue
        fields = line.split('\t')
        if len(fields) < 5:
            continue
        idx, name, off, size, fname = fields[:5]
        rows.append((int(off, 0), int(off, 0) + int(size), idx, name, fname))
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('log', type=Path)
    ap.add_argument('manifest', type=Path)
    ap.add_argument('--mpr-offset', type=lambda x: int(x, 0), default=0x02000000)
    args = ap.parse_args()
    rows = load_manifest(args.manifest)
    pat = re.compile(r'KOFXI_\w+.*?\bdma=([0-9a-fA-F]+)')
    seen = set()
    for line in args.log.read_text(errors='replace').splitlines():
        m = pat.search(line)
        if not m:
            continue
        dma = int(m.group(1), 16)
        bank = dma // 0x08000000
        rel = dma - args.mpr_offset - bank * 0x08000000
        hit = next((r for r in rows if r[0] <= rel < r[1]), None)
        key = (dma, hit[2] if hit else None)
        if key in seen:
            continue
        seen.add(key)
        if hit:
            start, end, idx, name, fname = hit
            kind = 'LZ' if fname.lower().endswith('.lz') or name.lower().endswith('.lz') else 'other'
            print(f"dma=0x{dma:08x} bank={bank} rel=0x{rel:08x} {kind} "
                  f"record={idx} name={name} file={fname} +0x{rel-start:x}")
        else:
            print(f"dma=0x{dma:08x} bank={bank} rel=0x{rel:08x} UNMAPPED")


if __name__ == '__main__':
    main()
