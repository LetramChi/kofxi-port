#!/usr/bin/env python3
"""Report .lz strings in the FMEM image and direct pointer references.

This is intentionally conservative: absence of a literal pointer means the
caller probably uses the game's generic filename/hash lookup, not that the
asset is unused.
"""
from pathlib import Path
import re
import struct

BASE = 0x8C010000
DEFAULT = Path("decrypted/ax3201p01.fmem1.dec")


def main() -> None:
    path = Path(__import__("sys").argv[1]) if len(__import__("sys").argv) > 1 else DEFAULT
    data = path.read_bytes()
    rows = []
    for match in re.finditer(rb"([A-Za-z0-9_%]+\.lz)", data):
        name = match.group(1).decode("ascii", "replace")
        off = match.start()
        addr = BASE + off
        refs = set()
        for endian in ("little", "big"):
            needle = struct.pack("<I" if endian == "little" else ">I", addr)
            pos = 0
            while True:
                pos = data.find(needle, pos)
                if pos < 0:
                    break
                if pos != off:
                    refs.add(pos)
                pos += 1
        rows.append((name, off, addr, sorted(refs)))

    print(f".lz strings: {len(rows)}")
    print("name\tfmem_offset\tsh4_address\tdirect_pointer_refs")
    for name, off, addr, refs in rows:
        # Keep output useful: show direct references and the stage asset.
        if refs or name.lower() == "next_stage.lz":
            locations = ",".join(f"0x{BASE + ref:08x}" for ref in refs) or "-"
            print(f"{name}\t0x{off:06x}\t0x{addr:08x}\t{locations}")


if __name__ == "__main__":
    main()
