#!/usr/bin/env python3
r"""Porta el parche 'Mad Gear' del EPR Atomiswave a la GDI de Dreamcast.

La GDI guarda el código EPR ya descifrado en ``track04.iso`` con este mapeo::

    track04[off] = fmem1[off + 0x100]

El script compara el ``fmem1`` original con el modificado, aplica solo las
palabras que en la GDI siguen iguales al original y deja intactas las
diferencias propias de la conversión Dreamcast. También genera un IPS.

Uso (desde la raíz del repo)::

    python3 scripts/kofxi/port_madgear_to_gdi.py \
        --gdi "King of Fighters XI GDI" \
        --fmem ax3201p01.fmem1 \
        --mad "kofxi mad gear.zip" \
        --out build/kofxi_madgear_gdi
"""
from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
import shutil
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "src"))

from aw_crypto import AWCrypto  # noqa: E402

SHIFT = 0x100
TRACK04 = "track04.iso"
OTHER_TRACKS = ("track01.iso", "track02.raw", "track03.iso")
GDI_NAME = "King of Fighters XI.gdi"


def word_diff_offsets(original: bytes, modified: bytes) -> list[int]:
    """Offsets de palabras de 16 bits que difieren entre dos imágenes."""
    if len(original) != len(modified):
        raise ValueError("las imágenes tienen tamaños distintos")
    return [i for i in range(0, len(original), 2)
            if original[i:i + 2] != modified[i:i + 2]]


def port_epr_diffs(track04: bytes, original: bytes, modified: bytes,
                   shift: int = SHIFT) -> tuple[bytes, int, int, list[int]]:
    """Aplica a track04 los cambios del EPR que sigan en estado original.

    Devuelve (track04_parcheado, aplicadas, ya_iguales, conflictos).
    """
    if track04[:0x10] != original[shift:shift + 0x10]:
        raise ValueError("track04 no parece corresponder a este EPR")
    out = bytearray(track04)
    applied = same = 0
    conflicts: list[int] = []
    for off in word_diff_offsets(original, modified):
        gdi = off - shift
        if gdi < 0 or gdi + 2 > len(out):
            conflicts.append(off)
            continue
        current = bytes(out[gdi:gdi + 2])
        if current == original[off:off + 2]:
            out[gdi:gdi + 2] = modified[off:off + 2]
            applied += 1
        elif current == modified[off:off + 2]:
            same += 1
        else:
            conflicts.append(off)
    return bytes(out), applied, same, conflicts


def build_ips(original: bytes, modified: bytes) -> bytes:
    """IPS mínimo (offsets de 24 bits) para pasar de original a modified."""
    if len(original) != len(modified):
        raise ValueError("las imágenes tienen tamaños distintos")
    runs: list[tuple[int, int]] = []
    i = 0
    while i < len(original):
        if original[i] != modified[i]:
            j = i
            while j < len(original) and original[j] != modified[j]:
                j += 1
            runs.append((i, j))
            i = j
        else:
            i += 1
    out = bytearray(b"PATCH")
    for start, end in runs:
        pos = start
        while pos < end:
            n = min(0xFFFF, end - pos)
            out += pos.to_bytes(3, "big") + n.to_bytes(2, "big")
            out += modified[pos:pos + n]
            pos += n
    out += b"EOF"
    return bytes(out)


def apply_ips(data: bytes, patch: bytes) -> bytes:
    """Aplica un IPS a un buffer."""
    if patch[:5] != b"PATCH":
        raise ValueError("no es un IPS")
    out = bytearray(data)
    i = 5
    while True:
        tag = patch[i:i + 3]
        if tag == b"EOF":
            break
        off = int.from_bytes(tag, "big")
        n = int.from_bytes(patch[i + 3:i + 5], "big")
        i += 5
        out[off:off + n] = patch[i:i + n]
        i += n
    return bytes(out)


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--gdi", default=str(ROOT / "King of Fighters XI GDI"))
    ap.add_argument("--fmem", default=str(ROOT / "ax3201p01.fmem1"))
    ap.add_argument("--mad", default=str(ROOT / "kofxi mad gear.zip"))
    ap.add_argument("--out", default=str(ROOT / "build" / "kofxi_madgear_gdi"))
    args = ap.parse_args()

    gdi = Path(args.gdi)
    out_dir = Path(args.out)
    crypto = AWCrypto(0xD3)
    original = crypto.decrypt_buffer(Path(args.fmem).read_bytes(), 0)
    with zipfile.ZipFile(args.mad) as zf:
        modified = crypto.decrypt_buffer(zf.read("ax3201p01.fmem1"), 0)

    source = (gdi / TRACK04).read_bytes()
    patched, applied, same, conflicts = port_epr_diffs(source, original, modified)
    if conflicts:
        for off in conflicts[:20]:
            print(f"conflicto en fmem1 {off:#06x} (gdi {off - SHIFT:#06x})",
                  file=sys.stderr)
        print(f"{len(conflicts)} conflicto(s); no se escribe nada", file=sys.stderr)
        return 1

    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / TRACK04).write_bytes(patched)
    for name in OTHER_TRACKS:
        dst = out_dir / name
        if dst.exists():
            dst.unlink()
        try:
            os.link(gdi / name, dst)
        except OSError:
            shutil.copy2(gdi / name, dst)
    shutil.copy2(gdi / GDI_NAME, out_dir / GDI_NAME)

    ips = build_ips(source, patched)
    (out_dir / "madgear_track04.ips").write_bytes(ips)
    if apply_ips(source, ips) != patched:
        print("el IPS no reproduce el track04 parcheado", file=sys.stderr)
        return 1

    print(f"aplicadas {applied}, ya estaban {same}, conflictos 0")
    print(f"track04 sha256: {_sha(out_dir / TRACK04)}")
    print(f"ips sha256    : {_sha(out_dir / 'madgear_track04.ips')}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
