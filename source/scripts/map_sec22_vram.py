#!/usr/bin/env python3
"""Map Sec22 sprite tiles to VRAM addresses by content search.

Sec22 is a run of 32-byte 8x8 tiles. The game copies them into PVR texture
memory, either verbatim or twiddled. This tool looks for each tile, raw and
twiddled, in an 8 MiB VRAM dump and reports the matches with their addresses.

It is a measurement, not a loader: a match proves that the same 32 bytes are in
VRAM at that address, not which sprite descriptor references them.
"""
from __future__ import annotations

import argparse
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pal_uni_parser import UNIFile  # noqa: E402


def twiddled(tile: bytes) -> bytes:
    from pvr_tool import _get_twiddle_table

    tw_x = _get_twiddle_table(8)
    tw_y = _get_twiddle_table(8)

    def index(x: int, y: int) -> int:
        return tw_y[y] | (tw_x[x] << 1)

    out = bytearray(32)
    for y in range(8):
        for x in range(8):
            p = y * 8 + x
            value = (tile[p >> 1] >> (4 * (p & 1))) & 0xF
            q = index(x, y)
            out[q >> 1] |= value << (4 * (q & 1))
    return bytes(out)


def build_index(vram: bytes) -> dict[bytes, list[int]]:
    index: dict[bytes, list[int]] = {}
    for offset in range(0, len(vram) - 31, 32):
        index.setdefault(vram[offset:offset + 8], []).append(offset)
    return index


def find(index: dict[bytes, list[int]], vram: bytes, tile: bytes) -> int | None:
    for offset in index.get(tile[:8], ()):  # type: ignore[arg-type]
        if vram[offset:offset + 32] == tile:
            return offset
    return None


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uni", type=Path, required=True)
    parser.add_argument("--vram", type=Path, required=True)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    section = uni.sections.get(22)
    if section is None:
        raise SystemExit(f"{args.uni}: no Sec22")
    tiles = [section.data[i:i + 32] for i in range(0, len(section.data) - 31, 32)]
    vram = args.vram.read_bytes()
    index = build_index(vram)

    raw, twiddled_hits, missing = {}, {}, []
    for number, tile in enumerate(tiles):
        if not any(tile):
            continue
        offset = find(index, vram, tile)
        if offset is not None:
            raw[number] = offset
            continue
        offset = find(index, vram, twiddled(tile))
        if offset is not None:
            twiddled_hits[number] = offset
            continue
        missing.append(number)

    addresses = sorted(list(raw.values()) + list(twiddled_hits.values()))
    report = {
        "uni": str(args.uni),
        "vram": str(args.vram),
        "tiles": len(tiles),
        "nonzero_tiles": len(tiles) - sum(1 for tile in tiles if not any(tile)),
        "raw_matches": len(raw),
        "twiddled_matches": len(twiddled_hits),
        "missing": len(missing),
        "address_min": hex(addresses[0]) if addresses else None,
        "address_max": hex(addresses[-1]) if addresses else None,
        "samples": [
            {"tile": number, "vram": hex(offset)}
            for number, offset in list(raw.items())[:8]
        ] + [
            {"tile": number, "vram": hex(offset), "layout": "twiddled"}
            for number, offset in list(twiddled_hits.items())[:8]
        ],
    }
    print(json.dumps(report, indent=2))
    if args.out:
        args.out.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
