#!/usr/bin/env python3
"""Build reproducible body inputs for two Ghidra functions that absorbed adjacent handlers."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ASM = ROOT / "decomp/_ghidra_export/kofxi"
ENTRIES = ("8C04E634", "8C056BC8", "8C056CE6", "8C057210", "8C057330",
           "8C057438", "8C0D5CE4", "8C0D6016", "8C0D60C0")
LINE = re.compile(r"\s+([0-9A-Fa-f]{8})\s+([0-9A-Fa-f]+)\s+")


def main():
    body_rows = []
    instruction_rows = []
    seen = set()
    for entry in ENTRIES:
        matches = list(ASM.glob(entry + "_*.asm"))
        if len(matches) != 1:
            raise ValueError(f"expected one ASM export for {entry}, found {len(matches)}")
        instructions = []
        for line in matches[0].read_text(errors="replace").splitlines():
            match = LINE.match(line)
            if match:
                address, encoding = match.groups()
                size = len(encoding) // 2
                instructions.append((int(address, 16), size))
        if not instructions or int(entry, 16) not in {address for address, _ in instructions}:
            raise ValueError(f"missing instruction stream or function entry: {entry}")
        for address, size in instructions:
            if address in seen:
                raise ValueError(f"overlapping exported ASM instruction at 0x{address:08x}")
            seen.add(address)
            instruction_rows.append(f"0x{entry.lower()}\t0x{address:08x}\t{size}")
        body_rows.append(f"0x{entry.lower()}\tFUN_{entry.lower()}\t{sum(size for _, size in instructions)}")
    out = ROOT / "docs/decomp/kofxi/overmerged_function_reconciliation.tsv"
    out.write_text("# address\tname\tbody_bytes\n" + "\n".join(body_rows) + "\n")
    Path("/tmp/kofxi-overmerged-bodies.tsv").write_text("\n".join(instruction_rows) + "\n")
    print(f"prepared {len(body_rows)} functions, {len(instruction_rows)} instructions, {sum(int(row.rsplit('\t', 1)[1]) for row in body_rows)} bytes")


if __name__ == "__main__":
    main()
