#!/usr/bin/env python3
"""Clasifica dumps producidos por ``probe_decord_sequence.py``.

DECORD_TASK también recibe buffers sin magic: este informe conserva esos hits
como ``raw/unknown`` en vez de descartarlos, y busca coincidencias por tamaño
contra el filesystem extraído. Sirve para distinguir un decoder incompleto de
un consumidor que recibe texels o tablas sin header.
"""

from __future__ import annotations

import argparse
import json
import struct
from collections import defaultdict
from pathlib import Path


def classify(data: bytes) -> tuple[str, dict[str, object]]:
    if data.startswith(b"maz") and len(data) >= 0x40:
        wh = struct.unpack_from("<I", data, 0x10)[0]
        fmt = struct.unpack_from("<I", data, 0x14)[0]
        name = data[0x30:0x40].split(b"\0", 1)[0].decode("ascii", "replace")
        return "MAZ", {"width": wh & 0xffff, "height": wh >> 16,
                        "format": hex(fmt), "name": name,
                        "data_offset": hex(struct.unpack_from("<I", data, 0x0c)[0])}
    if data.count(b"GBIX") and data.count(b"PVRT"):
        return "PVR/PVPL", {"gbix": data.count(b"GBIX"), "pvrt": data.count(b"PVRT")}
    if len(data) >= 0x1c and data[0x18:0x1c] == b"\x00\x10\x00\x00":
        count = struct.unpack_from("<I", data, 4)[0] & 0xffff
        return "DMO directory", {"entries": count}
    return "raw/unknown", {}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("capture", type=Path, help="JSON de probe_decord_sequence")
    ap.add_argument("--filesystem", type=Path, default=Path("fs_extracted"))
    args = ap.parse_args()
    manifest: dict[tuple[int, str], list[str]] = defaultdict(list)
    if args.filesystem.is_dir():
        for path in args.filesystem.iterdir():
            if path.suffix.lower() != ".lz":
                continue
            raw = path.read_bytes()
            if len(raw) < 4:
                continue
            declared = struct.unpack_from("<I", raw)[0]
            # El primer u32 es la salida, por lo que es una pista aunque el
            # archivo use un contenedor interno que no tenga magic visible.
            manifest[(declared, "declared")].append(path.name)

    capture = json.loads(args.capture.read_text())
    hits = capture.get("hits", [])
    print("hit\toutput_size\tclassification\tdetails\tsame_declared_size")
    for index, hit in enumerate(hits):
        dump = hit.get("output_dump")
        if not dump:
            print(f"{index}\t{hit.get('size', '?')}\tno-dump\t\t")
            continue
        data = Path(dump).read_bytes()
        kind, details = classify(data)
        names = manifest.get((len(data), "declared"), [])
        print(f"{index}\t{len(data)}\t{kind}\t{json.dumps(details, sort_keys=True)}\t"
              f"{','.join(names[:8])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
