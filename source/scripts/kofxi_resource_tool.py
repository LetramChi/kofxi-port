#!/usr/bin/env python3
"""CLI de edición conservadora para los recursos investigados de KOF XI."""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
from kofxi_formats import (  # noqa: E402
    classify, decode_dmx_entry, dmx_entry_stream, find_pvr_blocks, pvr_index_plane,
    pvr_pixel_data,
    argb1555_palette_bank,
    maz_argb1555_frame, maz_payload, pack_dmx, parse_dmx, parse_dmo_directory,
    parse_maz, replace_dmx_entry, replace_maz_argb1555_frame,
    replace_argb1555_palette_bank, replace_maz_payload, replace_pvr_index_plane,
    replace_pvr_pixels,
)
from lz_tool import compress_lzss, decompress_lzss  # noqa: E402


def read(path: Path) -> bytes:
    return path.read_bytes()


def write(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def cmd_info(args: argparse.Namespace) -> None:
    raw = read(args.input)
    is_lz = args.input.suffix.lower() == ".lz"
    data = decompress_lzss(raw) if is_lz else raw
    if is_lz:
        print(f"{args.input}: {len(raw)} bytes LZ -> {len(data)} bytes; tipo={classify(data)}")
    else:
        kind = "DMX" if args.input.suffix.lower() == ".dmx" else classify(data)
        print(f"{args.input}: {len(data)} bytes; tipo={kind}")
    if data.startswith(b"maz"):
        info = parse_maz(data)
        print(f"  MAZ: {info.width}x{info.height} format=0x{info.pixel_format:x} "
              f"data=0x{info.data_offset:x} payload={info.payload_size} name={info.name!r}")
    elif find_pvr_blocks(data):
        for i, block in enumerate(find_pvr_blocks(data)):
            print(f"  PVR[{i}]: offset=0x{block.offset:x} size={block.size} "
                  f"{block.width}x{block.height} format={block.pixel_format} "
                  f"type=0x{block.data_type:x} pixels={block.end-block.pixel_offset}")
    elif args.input.suffix.lower() == ".dmx":
        for i, entry in enumerate(parse_dmx(data)):
            unpacked = decode_dmx_entry(data, i)
            print(f"  DMX[{i}]: id={entry.ident} offset=0x{entry.offset:x} "
                  f"packed={entry.packed_size} unpacked={len(unpacked)}")
    else:
        try:
            entries = parse_dmo_directory(data)
        except ValueError:
            return
        print(f"  DMO: {len(entries)} entradas")
        for i, entry in enumerate(entries[:args.limit]):
            print(f"    [{i}] 0x{entry.offset:x} {entry.name}")


def cmd_dmx_extract(args: argparse.Namespace) -> None:
    data = read(args.input)
    entries = parse_dmx(data)
    args.output.mkdir(parents=True, exist_ok=True)
    for i, entry in enumerate(entries):
        packed = dmx_entry_stream(data, i)
        unpacked = decompress_lzss(packed)
        write(args.output / f"{i:03d}_{entry.ident:08x}.lz", packed)
        write(args.output / f"{i:03d}_{entry.ident:08x}.dec", unpacked)
        print(f"[{i}] id={entry.ident} -> {len(packed)} B LZ / {len(unpacked)} B dec")


def cmd_dmx_replace(args: argparse.Namespace) -> None:
    result = replace_dmx_entry(read(args.input), args.index, read(args.payload))
    write(args.output, result)
    print(f"DMX actualizado: {args.output}")


def cmd_dmx_pack(args: argparse.Namespace) -> None:
    values = []
    for spec in args.entry:
        ident, path = spec.split("=", 1)
        values.append((int(ident, 0), read(Path(path))))
    write(args.output, pack_dmx(values, args.alignment))
    print(f"DMX nuevo: {args.output}")


def cmd_maz_frame(args: argparse.Namespace) -> None:
    write(args.output, maz_argb1555_frame(read(args.input), args.frame))


def cmd_maz_frame_replace(args: argparse.Namespace) -> None:
    result = replace_maz_argb1555_frame(read(args.input), args.frame, read(args.pixels))
    write(args.output, result)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("info")
    p.add_argument("input", type=Path)
    p.add_argument("--limit", type=int, default=12)
    p.set_defaults(func=cmd_info)

    p = sub.add_parser("lz-decode", help="decodifica el stream LZSS exacto")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.set_defaults(func=lambda a: write(a.output, decompress_lzss(read(a.input))))

    p = sub.add_parser("lz-encode", help="codifica al formato .lz compatible")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.set_defaults(func=lambda a: write(a.output, compress_lzss(read(a.input))))

    p = sub.add_parser("dmx-extract")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.set_defaults(func=cmd_dmx_extract)

    p = sub.add_parser("dmx-replace", help="reemplaza una entrada si cabe en su slot")
    p.add_argument("input", type=Path)
    p.add_argument("index", type=int)
    p.add_argument("payload", type=Path, help="datos descomprimidos, no .lz")
    p.add_argument("output", type=Path)
    p.set_defaults(func=cmd_dmx_replace)

    p = sub.add_parser("dmx-pack")
    p.add_argument("output", type=Path)
    p.add_argument("entry", nargs="+", metavar="ID=FILE")
    p.add_argument("--alignment", type=lambda x: int(x, 0), default=0x800)
    p.set_defaults(func=cmd_dmx_pack)

    p = sub.add_parser("maz-payload", help="extrae el payload texel de un MAZ")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.set_defaults(func=lambda a: write(a.output, maz_payload(read(a.input))))

    p = sub.add_parser("maz-replace", help="reemplaza payload MAZ de igual tamaño")
    p.add_argument("input", type=Path)
    p.add_argument("payload", type=Path)
    p.add_argument("output", type=Path)
    p.set_defaults(func=lambda a: write(a.output, replace_maz_payload(read(a.input), read(a.payload))))

    p = sub.add_parser("maz-frame", help="extrae un frame MAZ ARGB1555 a texels lineales")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--frame", type=int, default=0)
    p.set_defaults(func=cmd_maz_frame)

    p = sub.add_parser("maz-frame-replace",
                       help="reemplaza un frame lineal en un MAZ ARGB1555")
    p.add_argument("input", type=Path)
    p.add_argument("pixels", type=Path, help="frame lineal little-endian ARGB1555")
    p.add_argument("output", type=Path)
    p.add_argument("--frame", type=int, default=0)
    p.set_defaults(func=cmd_maz_frame_replace)

    p = sub.add_parser("pvr-pixels", help="extrae texels de un bloque PVR")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--block", type=int, default=0)
    p.set_defaults(func=lambda a: write(a.output, pvr_pixel_data(read(a.input), a.block)))

    p = sub.add_parser("pvr-replace", help="reemplaza texels PVR de igual tamaño")
    p.add_argument("input", type=Path)
    p.add_argument("pixels", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--block", type=int, default=0)
    p.set_defaults(func=lambda a: write(a.output, replace_pvr_pixels(read(a.input), read(a.pixels), a.block)))

    p = sub.add_parser("pvr-indexes", help="extrae índices lineales de un PVR 8bpp twiddled")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--block", type=int, default=0)
    p.set_defaults(func=lambda a: write(a.output, pvr_index_plane(read(a.input), a.block)))

    p = sub.add_parser("pvr-indexes-replace",
                       help="reemplaza índices lineales de un PVR 8bpp twiddled")
    p.add_argument("input", type=Path)
    p.add_argument("indexes", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--block", type=int, default=0)
    p.set_defaults(func=lambda a: write(a.output, replace_pvr_index_plane(
        read(a.input), read(a.indexes), a.block)))

    p = sub.add_parser("pal-bank", help="extrae un banco PAL ARGB1555 crudo")
    p.add_argument("input", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--bank", type=int, default=0)
    p.add_argument("--colors", type=int, default=256)
    p.set_defaults(func=lambda a: write(a.output, argb1555_palette_bank(
        read(a.input), a.bank, a.colors)))

    p = sub.add_parser("pal-bank-replace", help="reemplaza un banco PAL ARGB1555 crudo")
    p.add_argument("input", type=Path)
    p.add_argument("palette", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--bank", type=int, default=0)
    p.add_argument("--colors", type=int, default=256)
    p.set_defaults(func=lambda a: write(a.output, replace_argb1555_palette_bank(
        read(a.input), a.bank, read(a.palette), a.colors)))

    args = parser.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
