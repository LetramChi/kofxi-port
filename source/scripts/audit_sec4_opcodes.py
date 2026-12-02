#!/usr/bin/env python3
"""Census of Sec4 A0xx words and their observed operand spans.

This is a structural census. A span is the number of u16 words before the
next aligned A0xx word; it is useful for finding stable layouts, but it does
not name the opcode's gameplay effect.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import json
from pathlib import Path
import struct


def parse_sec4_entries(data: bytes) -> list[list[int]]:
    if len(data) < 2:
        return []
    count = struct.unpack_from("<H", data, 0)[0]
    base = 2 + count * 2
    if count == 0 or base > len(data):
        return []
    offsets = [base + struct.unpack_from("<H", data, 2 + i * 2)[0]
               for i in range(count)]
    if any(offset < base or offset >= len(data) for offset in offsets):
        return []
    entries = []
    for i, start in enumerate(offsets):
        end = offsets[i + 1] if i + 1 < count else len(data)
        if end < start or (end - start) % 2:
            return []
        entries.append([struct.unpack_from("<H", data, pos)[0]
                        for pos in range(start, end, 2)])
    return entries


def census(entries: list[list[int]]) -> dict:
    opcode_counts = Counter()
    arities = defaultdict(Counter)
    terminators = 0
    entries_without_terminator = 0
    entries_with_trailing_after_terminator = 0
    entries_with_only_ff_after_terminator = 0
    for words in entries:
        terminator_positions = [i for i, word in enumerate(words)
                                if word == 0xA05C]
        if not terminator_positions:
            entries_without_terminator += 1
        else:
            terminators += len(terminator_positions)
            if terminator_positions[0] + 1 < len(words):
                entries_with_trailing_after_terminator += 1
                if all(word == 0xFFFF for word in words[terminator_positions[0] + 1:]):
                    entries_with_only_ff_after_terminator += 1
        opcode_positions = [i for i, word in enumerate(words)
                            if (word >> 8) == 0xA0]
        for pos, next_pos in zip(opcode_positions,
                                 opcode_positions[1:] + [len(words)]):
            opcode = words[pos]
            opcode_counts[opcode] += 1
            # A05C is the terminator itself; words after it are variant
            # padding and must not be counted as its operands.
            arities[opcode][0 if opcode == 0xA05C else next_pos - pos - 1] += 1
    return {
        "entries": len(entries),
        "terminators": terminators,
        "entries_without_A05C": entries_without_terminator,
        "entries_with_trailing_after_A05C": entries_with_trailing_after_terminator,
        "entries_with_only_FFFF_after_A05C": entries_with_only_ff_after_terminator,
        "opcode_counts": {f"0x{op:04X}": n for op, n in
                          sorted(opcode_counts.items())},
        "observed_operand_spans": {
            f"0x{op:04X}": {str(width): n for width, n in
                              sorted(widths.items())}
            for op, widths in sorted(arities.items())
        },
    }


def audit(path: Path) -> dict:
    from pal_uni_parser import UNIFile
    uni = UNIFile.parse(path.read_bytes())
    if 4 not in uni.sections:
        return {"file": path.name, "status": "missing_section"}
    entries = parse_sec4_entries(uni.sections[4].data)
    if not entries:
        return {"file": path.name, "status": "invalid_section"}
    return {"file": path.name, "status": "analyzed",
            "summary": census(entries)}


def report(results: list[dict], focus_file: str) -> str:
    focused = next((r for r in results if r.get("file") == focus_file), None)
    lines = ["# Censo estructural de opcodes Sec4", "",
             "El número de operandos es la distancia observada entre un word",
             "`A0xx` y el siguiente word `A0xx` alineado. Es una hipótesis de",
             "layout: no demuestra la función de gameplay del opcode.", ""]
    if focused and focused.get("status") == "analyzed":
        s = focused["summary"]
        lines += [f"## {focus_file}", "",
                  f"Entradas: {s['entries']}; terminadores `A05C`: "
                  f"{s['terminators']}; entradas sin `A05C`: "
                  f"{s['entries_without_A05C']}; entradas con datos después de "
                  f"`A05C`: {s['entries_with_trailing_after_A05C']} (todas `0xFFFF`: "
                  f"{s['entries_with_only_FFFF_after_A05C']}).", "", "| Opcode | Veces | Aridades observadas |",
                  "|---|---:|---|"]
        for opcode, count in s["opcode_counts"].items():
            spans = s["observed_operand_spans"][opcode]
            lines.append(f"| `{opcode}` | {count} | `{spans}` |")
    analyzed = [r for r in results if r.get("status") == "analyzed"]
    aggregate = Counter()
    span_aggregate = defaultdict(Counter)
    for result in analyzed:
        for opcode, count in result["summary"]["opcode_counts"].items():
            aggregate[opcode] += count
        for opcode, spans in result["summary"]["observed_operand_spans"].items():
            span_aggregate[opcode].update({int(k): v for k, v in spans.items()})
    lines += ["", "## Corpus", "",
              f"Secciones Sec4 válidas: {len(analyzed)} de {len(results)}.", "",
              "| Opcode | Veces | Aridades observadas en el corpus |",
              "|---|---:|---|"]
    for opcode in sorted(aggregate, key=lambda x: int(x, 16)):
        lines.append(f"| `{opcode}` | {aggregate[opcode]} | "
                     f"`{dict(sorted(span_aggregate[opcode].items()))}` |")
    lines += ["", "Las aridades estables son candidatas para un parser por",
              "familias. Antes de elevarlas a semántica se necesita contrastar",
              "los argumentos con lectores runtime y un control negativo.", ""]
    return "\n".join(lines)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--focus", default="0004_0000.UNI")
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path, required=True)
    args = ap.parse_args(argv)
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))
    results = [audit(path) for path in sorted(args.source.glob("*.UNI"))]
    args.json.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    args.report.write_text(report(results, args.focus), encoding="utf-8")
    print(f"{len(results)} files; {sum(r.get('status') != 'analyzed' for r in results)} excluded")


if __name__ == "__main__":
    main()
