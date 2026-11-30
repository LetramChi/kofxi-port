#!/usr/bin/env python3
"""Resume el contenido después de aplicar el decoder LZSS de KOF XI."""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from lz_tool import decompress_lzss


def strings_at(data: bytes, suffix: bytes = b".lz") -> list[str]:
    result = []
    for start in range(len(data)):
        if start and data[start - 1] != 0:
            continue
        end = data.find(b"\0", start)
        if end < 0 or end - start < 4:
            continue
        value = data[start:end]
        if value.endswith(suffix) and all(32 <= c < 127 for c in value):
            result.append(value.decode("ascii"))
    return result


def classify(data: bytes) -> str:
    if data.startswith(b"GBIX") and data.find(b"PVRT") == 16:
        return "PVR"
    if data.startswith(b"maz"):
        return "MAZ"
    if data.find(b"PVPL") in (0x20, 0x40):
        return "PVPL"
    if data.count(b"GBIX") > 1 and data.count(b"PVRT") == data.count(b"GBIX"):
        return "PVR-list"
    if len(data) >= 0x1C and data[0x18:0x1C] == b"\x00\x10\x00\x00":
        return "DMO/resource-table"
    return "other"


def report(path: Path) -> str:
    packed = path.read_bytes()
    unpacked = decompress_lzss(packed)
    kind = classify(unpacked)
    fields = [
        path.name,
        kind,
        f"packed={len(packed)}",
        f"unpacked={len(unpacked)}",
        f"declared={struct.unpack_from('<I', packed)[0]}",
    ]
    if kind == "DMO/resource-table":
        count_flags = struct.unpack_from("<I", unpacked, 4)[0]
        count = count_flags & 0xFFFF
        entries = []
        for index in range(count):
            entry = 0x18 + index * 0x44
            resource_offset = struct.unpack_from("<I", unpacked, entry)[0]
            end = unpacked.find(b"\0", entry + 4, entry + 0x44)
            name = unpacked[entry + 4:end].decode("ascii", "replace")
            if name:
                entries.append(f"{name}@{resource_offset:#x}")
        fields.append(f"entries={count}")
        fields.append("named=" + str(len(entries)))
        fields.append("first_entries=" + ",".join(entries[:6]))
    elif kind in ("PVPL", "PVR-list"):
        blocks = []
        cursor = 0
        while True:
            cursor = unpacked.find(b"GBIX", cursor)
            if cursor < 0:
                break
            gbix_id = struct.unpack_from("<I", unpacked, cursor + 8)[0]
            pvrt = cursor + 0x10
            wh = struct.unpack_from("<I", unpacked, pvrt + 0x0C)[0]
            blocks.append(f"{gbix_id}:{wh & 0xffff}x{wh >> 16}")
            cursor += 4
        fields.append(f"pvr_blocks={len(blocks)}")
        fields.append("blocks=" + ",".join(blocks))
    elif kind == "MAZ":
        data_offset = struct.unpack_from("<I", unpacked, 0x0C)[0]
        wh = struct.unpack_from("<I", unpacked, 0x10)[0]
        width, height = wh & 0xFFFF, wh >> 16
        pixel_format = struct.unpack_from("<I", unpacked, 0x14)[0]
        payload = len(unpacked) - data_offset
        texel_count = width * height
        ratio = payload / texel_count if texel_count else 0
        fields.append(f"data_offset={data_offset:#x}")
        fields.append(f"dimensions={width}x{height}")
        fields.append(f"format={pixel_format:#x}")
        fields.append(f"payload_ratio={ratio:g}B_per_texel")
    elif kind == "PVR":
        fields.append(f"pvrt={unpacked.find(b'PVRT'):#x}")
    elif kind == "MAZ":
        fields.append(f"maz={unpacked.find(b'maz'):#x}")
    return " | ".join(fields)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    for path in sorted(args.directory.glob("*.lz")):
        print(report(path))


if __name__ == "__main__":
    main()
