#!/usr/bin/env python3
"""Capture the natural 0C6200 entry state from the R01 fixtures.

The dispatcher verifier has `--natural-capture <ctx.bin> <outdir>`: it runs the
emitted 0C6338 body with IRQ disabled and, on the first guest call to
0x8C0C6200, writes the exact Ctx, the 16 MiB RAM and a small metadata file.
This wrapper runs that mode for the three resource-table fixtures and writes an
index with hashes.

Usage:
    python3 scripts/kofxi/capture_r01_0c6200_entries.py \
      artifacts/r01-fixtures-2026-11-10 \
      --out artifacts/r01-fixtures-2026-11-10/c6200-entries
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import re
import struct
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
SITES = ("a23fe", "a24c8", "a24f8")
CAPTURED = re.compile(
    r"CAPTURED 0C6200 caller=([0-9a-f]+) pr=([0-9a-f]+) cycles=(\d+) ram=(\d+)"
)


def digest(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=pathlib.Path)
    parser.add_argument("--out", type=pathlib.Path, required=True)
    parser.add_argument("--verifier", type=pathlib.Path,
                        default=ROOT / "build/recomp-docker/kofxi_verify_uni_a029_0c6338_regs")
    parser.add_argument("--rom", type=pathlib.Path,
                        default=ROOT / "decrypted/ax3201p01.fmem1.dec")
    args = parser.parse_args()
    if not args.verifier.is_file():
        raise ValueError(f"missing verifier {args.verifier}")
    if args.rom.stat().st_size != 0x800000:
        raise ValueError("ROM must be 8 MiB")

    args.out.mkdir(parents=True, exist_ok=True)
    runs = []
    for site in SITES:
        probe = args.root / site / "uni-probe"
        stem = f"call-8c0c6338-8c0a{site[1:]}-0"
        ram = probe / f"{stem}.ram"
        ctx = probe / f"{stem}.cpu.bin"
        for path in (ram, ctx):
            if not path.is_file():
                raise ValueError(f"missing {path}")
        out = args.out / site
        out.mkdir(exist_ok=True)
        result = subprocess.run(
            [str(args.verifier), str(args.rom), str(ram), "--natural-capture", str(ctx),
             str(out)],
            text=True, encoding="utf-8", errors="replace", capture_output=True)
        match = CAPTURED.search(result.stdout)
        entry_ram = out / "entry.ram"
        entry_ctx = out / "entry.cpu.bin"
        entry_meta = out / "entry.json"
        passed = (result.returncode == 0 and match is not None
                  and entry_ram.is_file() and entry_ram.stat().st_size == 0x1000000
                  and entry_ctx.is_file() and entry_ctx.stat().st_size == 296)
        row = {
            "site": site,
            "passed": passed,
            "returncode": result.returncode,
            "stdout": result.stdout.strip(),
            "stderr": result.stderr.strip(),
            "entry_ram": str(entry_ram),
            "entry_ram_sha256": digest(entry_ram) if entry_ram.is_file() else None,
            "entry_ctx": str(entry_ctx),
            "entry_ctx_sha256": digest(entry_ctx) if entry_ctx.is_file() else None,
            "entry_meta": str(entry_meta),
            "entry_meta_sha256": digest(entry_meta) if entry_meta.is_file() else None,
        }
        if match:
            row.update(caller_pc=f"0x{int(match.group(1), 16):08x}",
                       pr=f"0x{int(match.group(2), 16):08x}",
                       cycles=int(match.group(3)),
                       ram_bytes=int(match.group(4)))
        if entry_ctx.is_file():
            # next_event is the last 8 bytes of Ctx; the capture forces it to ~0.
            row["next_event"] = f"0x{struct.unpack_from('<Q', entry_ctx.read_bytes(), 288)[0]:016x}"
        runs.append(row)
        print(f"{site}: {'PASS' if passed else 'FAIL'} {row.get('caller_pc')} "
              f"cycles={row.get('cycles')}")

    report = {
        "scope": ("Natural entry capture for 0C6200 from the R01 fixtures: exact Ctx and "
                  "16 MiB RAM at the guest call, IRQ disabled. Not a differential or acceptance."),
        "verifier": str(args.verifier),
        "verifier_sha256": digest(args.verifier),
        "rom": str(args.rom),
        "rom_sha256": digest(args.rom),
        "runs": runs,
        "passed": all(run["passed"] for run in runs),
    }
    index = args.out / "index.json"
    index.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"index: {index}")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
