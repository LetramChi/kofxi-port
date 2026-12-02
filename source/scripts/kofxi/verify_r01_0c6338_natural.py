#!/usr/bin/env python3
"""Run the natural-entry 0C6338 differential on the R01 fixtures.

Two contracts are exercised for each site:

* `--natural <ctx.bin>`: Ctx, full 16 MiB RAM, ordered accesses and recorded
  calls with IRQ disabled.
* `--natural-irq <ctx.bin> <delta>`: the same comparison with TMU0 armed and a
  real `mov #0x42,r8; fldi1 fr2; RTE; NOP` handler.  Delta 0 delivers at the
  dispatcher entry poll; delta 1 delivers at the first `0C6200` poll.  The
  fixture's FPSCR (0x00040000) is preserved, so the handler's FPU write runs
  under a non-zero FPSCR.  Polls, IRQ/RTE counts, pending state and INTEVT are
  compared too.

Usage:
    python3 scripts/kofxi/verify_r01_0c6338_natural.py \
      artifacts/r01-fixtures-2026-11-10 \
      --verifier build/recomp-docker/kofxi_verify_uni_a029_0c6338_regs \
      --out docs/research/runtime/r01-0c6338-natural-2026-11-10.json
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
RESULT = re.compile(
    r"RESULT NATURAL_0C6338 ctx=(\d+) ram=(\d+) accesses=(\d+) calls=(\d+) "
    r"original_accesses=(\d+) candidate_accesses=(\d+)"
)
IRQ_RESULT = re.compile(
    r"RESULT NATURAL_IRQ_0C6338 ctx=(\d+) ram=(\d+) accesses=(\d+) calls=(\d+) "
    r"polls=(\d+) irq=(\d+) guards=(\d+) delta=(\d+) irqs=(\d+) rtes=(\d+) "
    r"pending=(\d+) intevt=([0-9a-f]+) original_accesses=(\d+) "
    r"candidate_accesses=(\d+) polls_count=(\d+) calls_count=(\d+) "
    r"first_poll=([0-9a-f]+) last_poll=([0-9a-f]+) "
    r"witness=(\d+) r8=([0-9a-f]+) fr2=([0-9a-f]+)"
)
SITES = ("a23fe", "a24c8", "a24f8")


def digest(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fpscr(ctx: pathlib.Path) -> int:
    return struct.unpack_from("<I", ctx.read_bytes(), 0x90)[0]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=pathlib.Path)
    parser.add_argument("--verifier", type=pathlib.Path,
                        default=ROOT / "build/recomp-docker/kofxi_verify_uni_a029_0c6338_regs")
    parser.add_argument("--rom", type=pathlib.Path, default=ROOT / "decrypted/ax3201p01.fmem1.dec")
    parser.add_argument("--irq-deltas", default="0,1",
                        help="comma-separated deadlines relative to the entry poll")
    parser.add_argument("--out", type=pathlib.Path, required=True)
    args = parser.parse_args()
    if not args.verifier.is_file():
        raise ValueError(f"missing verifier {args.verifier}; build the linux target")
    rom = args.rom.read_bytes()
    if len(rom) != 0x800000:
        raise ValueError("ROM must be 8 MiB")
    deltas = [int(value, 0) for value in args.irq_deltas.split(",") if value.strip()]
    if not deltas:
        raise ValueError("at least one IRQ delta is required")

    runs = []
    for site in SITES:
        probe = args.root / site / "uni-probe"
        stem = f"call-8c0c6338-8c0a{site[1:]}-0"
        ram = probe / f"{stem}.ram"
        ctx = probe / f"{stem}.cpu.bin"
        for path in (ram, ctx):
            if not path.is_file():
                raise ValueError(f"missing {path}")

        result = subprocess.run(
            [str(args.verifier), str(args.rom), str(ram), "--natural", str(ctx)],
            text=True, encoding="utf-8", errors="replace", capture_output=True)
        match = RESULT.search(result.stdout)
        passed = result.returncode == 0 and match is not None
        row = {"site": site, "kind": "natural", "passed": passed,
               "returncode": result.returncode,
               "stdout": result.stdout.strip(), "stderr": result.stderr.strip(),
               "ram": str(ram), "ram_sha256": digest(ram),
               "ctx": str(ctx), "ctx_sha256": digest(ctx),
               "fpscr": f"0x{fpscr(ctx):08x}"}
        if match:
            row.update(ctx_equal=int(match.group(1)), ram_equal=int(match.group(2)),
                       accesses=int(match.group(3)), calls=int(match.group(4)),
                       original_accesses=int(match.group(5)),
                       candidate_accesses=int(match.group(6)))
        runs.append(row)
        print(f"{site} natural: {'PASS' if passed else 'FAIL'}")

        for delta in deltas:
            result = subprocess.run(
                [str(args.verifier), str(args.rom), str(ram), "--natural-irq", str(ctx),
                 str(delta)],
                text=True, encoding="utf-8", errors="replace", capture_output=True)
            match = IRQ_RESULT.search(result.stdout)
            irq_pass = result.returncode == 0 and match is not None
            irq = {"site": site, "kind": "natural-irq", "delta": delta,
                   "passed": irq_pass, "returncode": result.returncode,
                   "stdout": result.stdout.strip(), "stderr": result.stderr.strip(),
                   "ram": str(ram), "ram_sha256": digest(ram),
                   "ctx": str(ctx), "ctx_sha256": digest(ctx),
                   "fpscr": f"0x{fpscr(ctx):08x}"}
            if match:
                irq.update(ctx_equal=int(match.group(1)), ram_equal=int(match.group(2)),
                           accesses=int(match.group(3)), calls=int(match.group(4)),
                           polls=int(match.group(5)), irq_equal=int(match.group(6)),
                           guards=int(match.group(7)), parsed_delta=int(match.group(8)),
                           irqs=int(match.group(9)), rtes=int(match.group(10)),
                           pending=int(match.group(11)), intevt=f"0x{int(match.group(12), 16):08x}",
                           original_accesses=int(match.group(13)),
                           candidate_accesses=int(match.group(14)),
                           polls_count=int(match.group(15)), calls_count=int(match.group(16)),
                           first_poll=f"0x{int(match.group(17), 16):08x}",
                           last_poll=f"0x{int(match.group(18), 16):08x}",
                           witness=int(match.group(19)),
                           witness_r8=f"0x{int(match.group(20), 16):08x}",
                           witness_fr2=f"0x{int(match.group(21), 16):08x}")
                # A natural IRQ PASS must have actually delivered and returned.
                irq_pass = (irq_pass and irq["ctx_equal"] == 1 and irq["ram_equal"] == 1
                            and irq["accesses"] == 1 and irq["calls"] == 1
                            and irq["polls"] == 1 and irq["irq_equal"] == 1
                            and irq["guards"] >= 2 and irq["irqs"] >= 1
                            and irq["rtes"] >= 1 and irq["pending"] == 0
                            and irq["intevt"] == "0x00000400"
                            and irq["witness"] == 1
                            and irq["witness_r8"] == "0x00000042"
                            and irq["witness_fr2"] == "0x3f800000")
                irq["passed"] = irq_pass
            runs.append(irq)
            print(f"{site} irq delta={delta}: {'PASS' if irq_pass else 'FAIL'} "
                  f"first_poll={irq.get('first_poll')} accesses={irq.get('original_accesses')}")

    natural_runs = [run for run in runs if run["kind"] == "natural"]
    irq_runs = [run for run in runs if run["kind"] == "natural-irq"]
    report = {
        "scope": ("Natural-entry 0C6338 C-vs-original differential on the R01 fixtures: "
                  "full Ctx, 16 MiB RAM, ordered accesses and calls; IRQ case with TMU0 armed, "
                  "RTE and FPU/register witnesses under the fixture FPSCR. Not a whole-recording replay."),
        "verifier": str(args.verifier),
        "verifier_sha256": digest(args.verifier),
        "rom": str(args.rom),
        "rom_sha256": digest(args.rom),
        "irq_deltas": deltas,
        "runs": runs,
        "natural_passed": all(run["passed"] for run in natural_runs),
        "irq_passed": all(run["passed"] for run in irq_runs),
        "passed": all(run["passed"] for run in runs),
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        sys.exit(1)
