#!/usr/bin/env python3
"""Match captured texture-upload payloads against Sec22 tiles.

KOFXI_UPLOAD_DUMP records each 0x8C040EC0 upload as:
  u64 frame, u32 dst (VRAM offset), u32 src (RAM), u32 len, then min(len, 0x1000) bytes.

For every 32-byte aligned slice of the payload this finds the matching Sec22
tile (raw or twiddled) and reports tile index -> VRAM offset. It is the step
that turns the post-hoc content map into an enumerable load record.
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

from map_sec22_vram import twiddled  # noqa: E402


def parse_uploads(path: Path):
    data = path.read_bytes()
    offset = 0
    while offset + 20 <= len(data):
        frame, dst, src, length = struct.unpack_from("<QIII", data, offset)
        offset += 20
        keep = min(length, 0x1000)
        payload = data[offset:offset + keep]
        offset += keep
        yield frame, dst, src, length, payload


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uni", type=Path, required=True)
    parser.add_argument("--uploads", type=Path, required=True)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()

    uni = UNIFile.parse(args.uni.read_bytes())
    section = uni.sections[22]
    tiles = [section.data[i:i + 32] for i in range(0, len(section.data) - 31, 32)]
    raw = {}
    tw = {}
    for index, tile in enumerate(tiles):
        if any(tile):
            raw.setdefault(tile, index)
            tw.setdefault(twiddled(tile), index)

    records = []
    for frame, dst, src, length, payload in parse_uploads(args.uploads):
        for offset in range(0, len(payload) - 31, 32):
            chunk = payload[offset:offset + 32]
            index = raw.get(chunk)
            layout = "raw"
            if index is None:
                index = tw.get(chunk)
                layout = "twiddled"
            if index is None:
                continue
            records.append({
                "frame": frame,
                "tile": index,
                "vram": hex(dst + offset),
                "src": hex(src + offset),
                "layout": layout,
            })

    report = {
        "uni": str(args.uni),
        "uploads": str(args.uploads),
        "matches": len(records),
        "distinct_tiles": len({r["tile"] for r in records}),
        "distinct_vram": len({r["vram"] for r in records}),
        "samples": records[:12],
    }
    print(json.dumps(report, indent=2))
    if args.out:
        args.out.write_text(json.dumps({**report, "records": records[:4096]}, indent=2) + "\n")


if __name__ == "__main__":
    main()
