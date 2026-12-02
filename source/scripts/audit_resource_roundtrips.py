#!/usr/bin/env python3
"""Audita decoders/encoders conservadores contra todo ``fs_extracted``."""

from __future__ import annotations

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from kofxi_formats import (  # noqa: E402
    decode_dmx_entry,
    find_pvr_blocks,
    maz_argb1555_frame,
    parse_dmx,
    parse_maz,
    pvr_pixel_data,
    replace_maz_argb1555_frame,
    replace_pvr_pixels,
)
from lz_tool import decompress_lzss  # noqa: E402


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("filesystem", type=Path, nargs="?", default=ROOT / "fs_extracted")
    args = ap.parse_args()
    counts = {"lz": 0, "maz": 0, "pvr": 0, "pvr_blocks": 0, "dmx": 0}
    for path in sorted(args.filesystem.iterdir()):
        if path.suffix.lower() == ".lz":
            data = decompress_lzss(path.read_bytes())
            counts["lz"] += 1
            if data.startswith(b"maz"):
                counts["maz"] += 1
                info = parse_maz(data)
                frame_size = info.width * info.height * 2
                if len(data[info.data_offset:]) % frame_size == 0:
                    frame_count = len(data[info.data_offset:]) // frame_size
                    for frame in {0, frame_count - 1}:
                        linear = maz_argb1555_frame(data, frame)
                        assert replace_maz_argb1555_frame(data, frame, linear) == data
            blocks = find_pvr_blocks(data)
            if blocks:
                counts["pvr"] += 1
                counts["pvr_blocks"] += len(blocks)
                assert replace_pvr_pixels(data, pvr_pixel_data(data)) == data
        elif path.suffix.lower() in (".dmx", ".dm") or not path.suffix:
            data = path.read_bytes()
            try:
                entries = parse_dmx(data)
            except ValueError:
                # Hay archivos .dm truncados o de otra familia; el extractor
                # de browse los conserva como raw y no deben romper la auditoría.
                continue
            counts["dmx"] += 1
            for index in range(len(entries)):
                assert decode_dmx_entry(data, index)
    print("resource round-trips OK:")
    for key, value in counts.items():
        print(f"  {key}: {value}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
