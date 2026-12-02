#!/usr/bin/env python3
"""Conservative disassembler for UNI A0xx script tables.

It recognizes the common offset table and separates A0xx words from their
raw operands. It deliberately does not assign gameplay names to opcodes.
"""
from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile  # noqa: E402


def parse_script_entries(data: bytes) -> list[dict]:
    """Parse a section containing a u16 count and relative u16 offsets."""
    if len(data) < 2:
        raise ValueError("script section truncated")
    count = struct.unpack_from("<H", data, 0)[0]
    table_end = 2 + count * 2
    if count == 0 or table_end > len(data):
        raise ValueError(f"invalid script table count: {count}")
    starts = [table_end + struct.unpack_from("<H", data, 2 + i * 2)[0]
              for i in range(count)]
    if any(start < table_end or start >= len(data) for start in starts):
        raise ValueError("script entry outside section")
    if starts != sorted(starts):
        raise ValueError("script offsets are not monotonic")
    entries = []
    for index, start in enumerate(starts):
        end = starts[index + 1] if index + 1 < count else len(data)
        if end < start or (end - start) % 2:
            raise ValueError(f"invalid entry span at {index}")
        words = [struct.unpack_from("<H", data, pos)[0]
                 for pos in range(start, end, 2)]
        opcode_positions = [pos for pos, word in enumerate(words)
                            if (word >> 8) == 0xA0]
        commands = []
        for command_index, pos in enumerate(opcode_positions):
            next_pos = (opcode_positions[command_index + 1]
                        if command_index + 1 < len(opcode_positions)
                        else len(words))
            opcode = words[pos]
            commands.append({
                "word_index": pos,
                "relative_offset": (start - table_end) + pos * 2,
                "opcode": f"0x{opcode:04X}",
                "operands": [f"0x{word:04X}" for word in words[pos + 1:next_pos]],
                "operand_count": max(0, next_pos - pos - 1),
                "classification": ("terminator" if opcode == 0xA05C
                                   else "opcode-candidate"),
            })
        terminator = next((i for i, word in enumerate(words)
                           if word == 0xA05C), None)
        padding = words[terminator + 1:] if terminator is not None else []
        entries.append({
            "entry": index,
            "relative_offset": start - table_end,
            "size_bytes": end - start,
            "words": [f"0x{word:04X}" for word in words],
            "commands": commands,
            "terminator_word_index": terminator,
            "trailing_words_after_terminator": [f"0x{word:04X}" for word in padding],
        })
    return entries


def decode_file(path: Path, section_ids: list[int]) -> dict:
    uni = UNIFile.parse(path.read_bytes())
    sections = {}
    for section_id in section_ids:
        if section_id not in uni.sections:
            sections[str(section_id)] = {"status": "missing"}
            continue
        try:
            entries = parse_script_entries(uni.sections[section_id].data)
        except ValueError as exc:
            sections[str(section_id)] = {"status": "invalid", "error": str(exc)}
            continue
        sections[str(section_id)] = {
            "status": "decoded",
            "entry_count": len(entries),
            "entries": entries,
        }
    return {"file": path.name, "sections": sections}


def markdown(results: list[dict], section_ids: list[int], focus: str | None) -> str:
    lines = [
        "# UNI script disassembly (conservative)",
        "",
        "A0xx words are separated by offsets and raw operands are preserved.",
        "opcode-candidate does not imply gameplay semantics; A05C is only the",
        "observed terminator.",
        "",
    ]
    selected = [r for r in results if focus is None or r["file"] == focus]
    for result in selected:
        lines += [
            f"## {result['file']}", "",
            "| Section | Status | Entries |",
            "|---:|---|---:|",
        ]
        for section_id in section_ids:
            section = result["sections"][str(section_id)]
            lines.append(f"| {section_id} | {section['status']} | "
                         f"{section.get('entry_count', '—')} |")
        for section_id in section_ids:
            section = result["sections"][str(section_id)]
            if section.get("status") != "decoded":
                continue
            lines += [
                "",
                f"### Sec{section_id}: commands by entry",
                "",
                "| Entry | Offset | Size | Commands | Terminator | Padding |",
                "|---:|---:|---:|---|---:|---|",
            ]
            for entry in section["entries"]:
                opcodes = ", ".join(command["opcode"]
                                    for command in entry["commands"])
                padding = entry["trailing_words_after_terminator"]
                lines.append(
                    f"| {entry['entry']} | 0x{entry['relative_offset']:04X} | "
                    f"{entry['size_bytes']} | {opcodes} | "
                    f"{entry['terminator_word_index'] if entry['terminator_word_index'] is not None else '—'} | "
                    f"{padding} |"
                )
    return "\n".join(lines) + "\n"


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("source", type=Path, help="UNI file or directory")
    ap.add_argument("--sections", default="4,6,8")
    ap.add_argument("--focus", help="only this filename in Markdown")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--markdown", type=Path, required=True)
    args = ap.parse_args(argv)
    section_ids = [int(value, 0) for value in args.sections.split(",") if value]
    paths = [args.source] if args.source.is_file() else sorted(args.source.glob("*.UNI"))
    results = [decode_file(path, section_ids) for path in paths]
    args.json.write_text(json.dumps({"sections": section_ids, "files": results},
                                    indent=2) + "\n", encoding="utf-8")
    args.markdown.write_text(markdown(results, section_ids, args.focus),
                             encoding="utf-8")
    print(f"decoded {len(results)} UNI files; sections={section_ids}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
