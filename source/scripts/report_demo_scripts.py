#!/usr/bin/env python3
"""Reporta la estructura de los bancos y tablas usados por las demos."""

from __future__ import annotations

import argparse
import collections
import struct
from pathlib import Path


def u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def report_dmb(path: Path) -> None:
    data = path.read_bytes()
    count = u16(data, 0)
    table_end = 2 + count * 2
    offsets = [u16(data, 2 + index * 2) for index in range(count)]
    lengths = collections.Counter()
    opcodes = collections.Counter()
    atom_counts = collections.Counter()
    invalid = []
    for index, start in enumerate(offsets):
        end = offsets[index + 1] if index + 1 < count else len(data)
        length = end - start
        lengths[length] += 1
        if start < table_end or end > len(data) or length % 6:
            invalid.append(index)
            continue
        atom_counts[length // 6] += 1
        for atom in range(start, end, 6):
            opcodes[u16(data, atom)] += 1
    print(f"{path.name}: DMB count={count} table_end=0x{table_end:x} data={len(data)}")
    print(f"  record_lengths={dict(sorted(lengths.items()))}")
    print(f"  atoms_per_record={dict(sorted(atom_counts.items()))}")
    print(f"  first_u16={[(hex(value), n) for value, n in opcodes.most_common(12)]}")
    print(f"  invalid_records={invalid}")


def dmb_markdown(path: Path) -> str:
    data = path.read_bytes()
    count = u16(data, 0)
    offsets = [u16(data, 2 + index * 2) for index in range(count)]
    lines = [f"# {path.name}\n", "\n", f"Entradas: `{count}`\n", "\n"]
    for index, start in enumerate(offsets):
        end = offsets[index + 1] if index + 1 < count else len(data)
        record = data[start:end]
        lines.append(f"## Entry {index:03d} — `0x{start:04x}`..`0x{end:04x}` "
                     f"({len(record)} bytes)\n\n")
        if len(record) % 6:
            lines.append(f"`[raw] {record.hex()}`\n\n")
            continue
        lines.append("| atom | word0 | word1 | word2 | flags |\n| ---: | ---: | ---: | ---: | --- |\n")
        for atom, offset in enumerate(range(start, end, 6)):
            word0, word1, word2 = struct.unpack_from("<HHH", data, offset)
            flags = []
            if word0 & 0x8000:
                flags.append("high-bit")
            if word0 & 0x4000:
                flags.append("0x4000")
            lines.append(f"| {atom} | `0x{word0:04x}` ({word0}) | "
                         f"`0x{word1:04x}` ({word1}) | `0x{word2:04x}` ({word2}) | "
                         f"{', '.join(flags) or '-'} |\n")
        lines.append("\n")
    return "".join(lines)


def report_movie(path: Path) -> None:
    data = path.read_bytes()
    count = u32(data, 0)
    data_offset = u32(data, 4)
    table_end = 8 + count * 4
    descriptors = [u32(data, 8 + index * 4) for index in range(count)]
    print(f"{path.name}: movie-index count={count} table_end=0x{table_end:x} "
          f"data_offset=0x{data_offset:x} size={len(data)} "
          f"padding={data_offset - table_end}")
    print(f"  descriptor_head={[hex(value) for value in descriptors[:12]]}")
    print(f"  payload_size={len(data) - data_offset}")


def movie_markdown(path: Path) -> str:
    data = path.read_bytes()
    count = u32(data, 0)
    data_offset = u32(data, 4)
    lines = [f"# {path.name}\n", "\n", f"Entradas: `{count}`; payload: `0x{data_offset:x}`\n\n",
             "| index | descriptor | kind? | offset? |\n| ---: | ---: | ---: | ---: |\n"]
    for index in range(count):
        descriptor = u32(data, 8 + index * 4)
        kind = descriptor >> 24
        offset = descriptor & 0x00ffffff
        lines.append(f"| {index} | `0x{descriptor:08x}` | `{kind:#04x}` | `0x{offset:x}` |\n")
    return "".join(lines) + "\n"


def report_u16_table(path: Path, offset_count: int) -> None:
    data = path.read_bytes()
    offsets = [u16(data, index * 2) for index in range(offset_count)]
    print(f"{path.name}: u16-table offsets={[hex(value) for value in offsets]} "
          f"size={len(data)}")


def table_markdown(path: Path, offset_count: int) -> str:
    data = path.read_bytes()
    offsets = [u16(data, index * 2) for index in range(offset_count)]
    lines = [f"# {path.name}\n", "\n", "| block | offset | bytes | u16 preview |\n",
             "| ---: | ---: | ---: | --- |\n"]
    for index, start in enumerate(offsets):
        end = offsets[index + 1] if index + 1 < len(offsets) else len(data)
        values = [u16(data, pos) for pos in range(start, min(end, start + 24), 2)
                  if pos + 2 <= len(data)]
        lines.append(f"| {index} | `0x{start:x}` | {end - start} | "
                     f"`{' '.join(f'{value:04x}' for value in values)}` |\n")
    return "".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("filesystem", type=Path, nargs="?", default=Path("fs_extracted"))
    parser.add_argument("--output", type=Path,
                        help="directorio para volcados Markdown legibles")
    args = parser.parse_args()
    root = args.filesystem
    for name in ("0492_dmg_cmn.dmb", "0494_dmg_sys.dmb"):
        report_dmb(root / name)
    for path in sorted(root.glob("*.M")) + sorted(root.glob("*.Md")) + sorted(root.glob("*.Mdp")):
        report_movie(path)
    report_u16_table(root / "0876_SeqRate.spb", 5)
    report_u16_table(root / "0877_sequencelevel.lv", 9)
    if args.output:
        args.output.mkdir(parents=True, exist_ok=True)
        for name in ("0492_dmg_cmn.dmb", "0494_dmg_sys.dmb"):
            path = root / name
            (args.output / f"{path.name}.md").write_text(dmb_markdown(path))
        for path in sorted(root.glob("*.M")) + sorted(root.glob("*.Md")) + sorted(root.glob("*.Mdp")):
            (args.output / f"{path.name}.md").write_text(movie_markdown(path))
        (args.output / "0876_SeqRate.spb.md").write_text(
            table_markdown(root / "0876_SeqRate.spb", 5))
        (args.output / "0877_sequencelevel.lv.md").write_text(
            table_markdown(root / "0877_sequencelevel.lv", 9))
        print(f"Human-readable dumps: {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
