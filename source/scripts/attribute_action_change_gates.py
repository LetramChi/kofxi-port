#!/usr/bin/env python3
"""Attribute the "change action" gates written by Section 4 opcodes.

Four Section 4 handlers write a three-word gate block plus one bit of
``object+0x46C``.  Guest ``0x8C09DF02`` consumes each block with its own
helper:

=========  =========================  ======  ============
opcode     block                      bit     helper
=========  =========================  ======  ============
`0xA022`   `+0x43C/+0x43E/+0x440`     `0x01`  `8C097B00`
`0xA01C`   `+0x442/+0x444/+0x446`     `0x02`  `8C097924`
`0xA01E`   `+0x44E/+0x450/+0x452`     `0x08`  `8C09798E`
`0xA021`   `+0x460/+0x462/+0x464`     `0x40`  `0x8C09E844`
=========  =========================  ======  ============

Only the A022 gate has been checked against the guest in detail: helper
``0x8C097B00`` returns 1 only if ``u32[object+0x1C] > 0`` and
``u16[object+2] <= gate + word2``, where ``gate`` is ``u16[0x8C27CA80]`` when
word1 is zero and ``u16[0x8C217998]`` otherwise.  On success the object
changes to ``word0``; ``word0 == 0xFFFF`` is a sentinel (no change, flag
``0x200`` of ``+0x46C`` is set instead).  The other helpers are reported as
data only; their arithmetic is not claimed here.

This script only *links* data.  It does not prove that the action runs, that
the gate passes, or that the change is consumed; the dated report has the
runtime evidence and the limits of the forced-action diagnostic.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
sys.path.insert(0, str(ROOT / "scripts"))

from pal_uni_parser import UNIFile  # noqa: E402
from audit_sec4_action_links import parse_sec4, parse_sec5  # noqa: E402

# opcode -> (block offset, armed bit, block name)
GATES = {
    0xA022: (0x43C, 0x01, "43C"),
    0xA01C: (0x442, 0x02, "442"),
    0xA01E: (0x44E, 0x08, "44E"),
    0xA021: (0x460, 0x40, "460"),
}

# Gate base read by 0x8C097B00 according to word1 (the second operand).
BASE_SELECT = {
    0: "0x8C27CA80",
    1: "0x8C217998",
}


def anims_of(words: list[int]) -> list[int]:
    return [words[i + 1] & 0xFFFF for i in range(len(words) - 1)
            if words[i] == 0xA001]


def scan(path: Path) -> list[dict]:
    try:
        uni = UNIFile.parse(path.read_bytes())
    except ValueError:
        return []
    if 4 not in uni.sections or 5 not in uni.sections:
        return []
    scripts = parse_sec4(uni.sections[4].data)
    dispatch = parse_sec5(uni.sections[5].data)
    if not scripts or not dispatch:
        return []
    anims_by_action = {}
    for row in dispatch:
        entry = row["sec4_entry"]
        if entry < len(scripts):
            anims_by_action[row["action_id"]] = anims_of(scripts[entry])
    rows = []
    for row in dispatch:
        entry = row["sec4_entry"]
        if entry >= len(scripts):
            continue
        words = scripts[entry]
        for i, word in enumerate(words):
            if word not in GATES or i + 3 >= len(words):
                continue
            block, bit, name = GATES[word]
            next_action = words[i + 1]
            gate_selector = words[i + 2]
            threshold = words[i + 3]
            rows.append({
                "action": row["action_id"],
                "anim": (anims_of(words)[0] if anims_of(words) else None),
                "opcode": f"0x{word:04X}",
                "block": f"+0x{block:03X}",
                "block_name": name,
                "armed_bit": f"0x{bit:02X}",
                "next_action": next_action,
                "next_is_sentinel": next_action == 0xFFFF,
                "next_anims": anims_by_action.get(next_action, []),
                "gate_word": gate_selector,
                "gate_base": (BASE_SELECT.get(gate_selector, "otra")
                              if word == 0xA022 else "sin verificar"),
                "threshold_raw": threshold,
            })
    return rows


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("source", type=Path)
    ap.add_argument("--json", type=Path, required=True)
    ap.add_argument("--report", type=Path)
    args = ap.parse_args()

    corpus = []
    for path in sorted(args.source.glob("*.UNI")):
        rows = scan(path)
        if rows:
            corpus.append({"file": path.name, "rows": rows})

    total = sum(len(item["rows"]) for item in corpus)
    by_opcode: dict[str, int] = {}
    by_base: dict[str, int] = {}
    for item in corpus:
        for row in item["rows"]:
            by_opcode[row["opcode"]] = by_opcode.get(row["opcode"], 0) + 1
            by_base[row["gate_base"]] = by_base.get(row["gate_base"], 0) + 1

    payload = {
        "files": len(corpus),
        "gates": total,
        "by_opcode": dict(sorted(by_opcode.items())),
        "by_gate_base": dict(sorted(by_base.items())),
        "corpus": corpus,
    }
    args.json.write_text(json.dumps(payload, indent=2) + "\n")
    print(f"files={len(corpus)} gates={total} opcodes={payload['by_opcode']}")

    if args.report:
        lines = [
            "# Puertas de cambio de acción en Section 4",
            "",
            "Enlace estático `opcode → acción → siguiente acción`. No demuestra",
            "ejecución ni que la puerta pase; sólo describe los datos.",
            "",
            f"Archivos con puertas: **{len(corpus)}**; puertas: **{total}**.",
            "",
            "| Opcode | Puertas |",
            "|---|---:|",
        ]
        for opcode, count in payload["by_opcode"].items():
            lines.append(f"| `{opcode}` | {count} |")
        lines += ["", "| Base de puerta (word1, sólo A022) | Puertas |", "|---|---:|"]
        for base, count in payload["by_gate_base"].items():
            lines.append(f"| `{base}` | {count} |")
        lines += ["", "`0xFFFF` en «Siguiente» es el centinela de «sin cambio»."]
        lines.append("")
        for item in corpus:
            lines.append(f"## {item['file']}")
            lines.append("")
            lines.append("| Acción | Anim | Opcode | Bloque | Siguiente | Anims siguiente | word1 | word2 |")
            lines.append("|---:|---:|---|---|---:|---|---:|---:|")
            for row in item["rows"]:
                lines.append(
                    f"| {row['action']} | {row['anim']} | `{row['opcode']}` | "
                    f"`{row['block']}` | {row['next_action']} | "
                    f"`{row['next_anims']}` | {row['gate_word']} | "
                    f"{row['threshold_raw']} |")
            lines.append("")
        args.report.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
