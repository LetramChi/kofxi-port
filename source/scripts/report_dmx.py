#!/usr/bin/env python3
"""Inspecciona contenedores DMX con streams LZSS embebidos."""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from lz_tool import decompress_lzss


def describe(unpacked: bytes) -> str:
    if unpacked.startswith(b"maz"):
        data_offset = struct.unpack_from("<I", unpacked, 0x0C)[0]
        wh = struct.unpack_from("<I", unpacked, 0x10)[0]
        fmt = struct.unpack_from("<I", unpacked, 0x14)[0]
        name_end = unpacked.find(b"\0", 0x30)
        name = unpacked[0x30:name_end].decode("ascii", "replace")
        return (f"MAZ {wh & 0xffff}x{wh >> 16} format={fmt:#x} "
                f"data={data_offset:#x} name={name!r}")
    if unpacked.startswith(b"GBIX"):
        return f"PVR pvrt={unpacked.find(b'PVRT'):#x}"
    return f"raw head={unpacked[:16].hex()}"


def report(path: Path) -> None:
    data = path.read_bytes()
    count = struct.unpack_from("<I", data, 0)[0]
    print(f"{path.name}: size={len(data)} entries={count}")
    for index in range(count):
        entry = 4 + index * 0x0C
        ident, offset, packed_size = struct.unpack_from("<III", data, entry)
        stream = data[offset:offset + packed_size]
        unpacked = decompress_lzss(stream)
        declared = struct.unpack_from("<I", stream, 0)[0]
        ok = len(unpacked) == declared
        print(f"  id={ident} offset={offset:#x} packed={packed_size:#x} "
              f"unpacked={len(unpacked)} exact={ok} {describe(unpacked)}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="+", type=Path)
    args = parser.parse_args()
    for path in args.paths:
        report(path)


if __name__ == "__main__":
    main()
