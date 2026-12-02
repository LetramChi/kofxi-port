#!/usr/bin/env python3
"""Emit a reproducible coverage inventory for the 157 Sec4 dispatch slots."""
from __future__ import annotations

import argparse
import json
import struct
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE_ADDR = 0x8C12B0B0
TABLE_COUNT = 157
RAM_TO_FILE_DELTA = 0x8C00FF00
ANALYZED = ROOT / "docs/research/animation/uni-sec4-opcodes.json"
RUNTIME = ROOT / "docs/research/animation/uni-runtime-action-sec4.json"

# These entries have C implementations and direct differential evidence. Other
# entries remain inventory-only even when Ghidra has a function boundary/name.
VERIFIED_C = {
    0x00: "uni_script_a000; docs/research/runtime/f4-sec4-a000-2026-10-10.md; 65536 operands, ordered accesses and external RAM; runtime timing not proved",
    0x01: "uni_script_a001; docs/research/animation/uni-native-first-chain-2026-09-30.md",
    0x10: "uni_script_a010; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x15: "uni_script_a015; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x1A: "uni_script_a01a; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x1B: "uni_script_a01b; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x1C: "uni_script_a01c; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x24: "uni_script_a024; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x28: "uni_script_a028; docs/research/animation/sec4-a028-2026-10-04.md",
    0x2C: "uni_script_a02c; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x6A: "uni_script_a06a; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x6B: "uni_script_a06b; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x80: "uni_script_a080; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
    0x5C: "uni_script_a05c; docs/reports/f2-sec4-handler-inventory-2026-10-08.md",
}
PARTIAL_C = {
    0x02: "uni_script_a002; caller and creation chain compared in 4096 combined cases without synthetic callees; 721498 caller handoffs verified; caller/helper CPU composition 4096 cases with original callees; helper entry IRQ 2592 cases with controlled callees; semantic C callee ABI/internal events pending; docs/research/runtime/f4-sec4-creation-chain-2026-10-10.json",
    0x03: "uni_script_a003; caller and creation chain compared in 4096 combined cases without synthetic callees; 721498 caller handoffs verified; caller/helper CPU composition 4096 cases with original callees; helper entry IRQ 2592 cases with controlled callees; semantic C callee ABI/internal events pending; docs/research/runtime/f4-sec4-creation-chain-2026-10-10.json",
    0x29: "uni_script_a029; body compared on 5 control/resolver/finalizer paths; 8 callees still bridged to original SH-4",
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", type=Path, required=True, help="decrypted Atomiswave executable")
    parser.add_argument("--output", type=Path, required=True, help="output TSV")
    args = parser.parse_args()

    image = args.rom.read_bytes()
    offset = TABLE_ADDR - RAM_TO_FILE_DELTA
    if offset < 0 or offset + TABLE_COUNT * 4 > len(image):
        raise SystemExit("Sec4 dispatch table falls outside the supplied image")
    targets = struct.unpack_from("<157I", image, offset)
    if len(set(targets)) != TABLE_COUNT:
        raise SystemExit("Sec4 dispatch table contains duplicate destinations")
    if any(not 0x8C000000 <= target < 0x8D000000 or target & 1 for target in targets):
        raise SystemExit("Sec4 table contains a non-code or unaligned destination")

    totals: Counter[int] = Counter()
    files: Counter[int] = Counter()
    analyzed = json.loads(ANALYZED.read_text())
    for item in analyzed:
        for opcode, count in item.get("summary", {}).get("opcode_counts", {}).items():
            value = int(opcode, 16)
            if value & 0xFF00 == 0xA000 and value & 0xFF < TABLE_COUNT:
                totals[value & 0xFF] += count
                files[value & 0xFF] += 1

    runtime = json.loads(RUNTIME.read_text())
    pilot = set()
    for item in runtime:
        if item.get("file") != "0004_0000.UNI":
            continue
        for row in item.get("rows", []):
            if row.get("action_id") == 89:
                pilot.update(int(opcode, 16) & 0xFF for opcode in row.get("opcodes", []))

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w") as output:
        output.write("slot\topcode\ttarget\tname\tcorpus_occurrences\tcorpus_files\tash_action_89\tc_coverage\tevidence\n")
        for slot, target in enumerate(targets):
            opcode = 0xA000 | slot
            state = "verified_c" if slot in VERIFIED_C else "partial_c" if slot in PARTIAL_C else "no_c_implementation"
            evidence = VERIFIED_C.get(slot, PARTIAL_C.get(slot, ""))
            output.write(
                f"{slot:03d}\t0x{opcode:04X}\t0x{target:08X}\tuni_script_a{slot:03x}\t"
                f"{totals[slot]}\t{files[slot]}\t{int(slot in pilot)}\t{state}\t{evidence}\n"
            )
    print(
        f"SEC4_INVENTORY_PASS destinations={TABLE_COUNT} unique={len(set(targets))} "
        f"corpus_files={len(analyzed)} pilot_action89_opcodes={len(pilot)} "
        f"verified_c={len(VERIFIED_C)} partial_c={len(PARTIAL_C)} output={args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
