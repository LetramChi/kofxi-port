#!/usr/bin/env python3
"""Prepare original UNI sections and run an isolated native consumption capture."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from pal_uni_parser import UNIFile


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--uni", type=Path, default=ROOT / "fs_extracted/0004_0000.UNI")
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--first", type=int, default=3900)
    ap.add_argument("--last", type=int, default=5100)
    ap.add_argument("--press", default="coin@600,start@660,lp@1200,hp@1320,blowback@1440,lk@1560,hk@1680,lp@1800,hp@1920,blowback@2040,lk@2160,hk@2280,lp@4500,lp@4800")
    ap.add_argument("--binary", type=Path, default=ROOT / "build/recomp/games/kofxi/kofxi_boot")
    ap.add_argument("--visual-frame",type=int,default=4500)
    ap.add_argument("--bios-flash", type=Path, default=None,
                    help="seed the AW BIOS flash from this file; default is a blank device. "
                         "The choice is always recorded in metadata.json")
    args = ap.parse_args()
    if args.first < 0 or args.last <= args.first:
        ap.error("require 0 <= first < last")
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    raw = args.uni.read_bytes()
    uni = UNIFile.parse(raw)
    sections = {}
    for sid in (4, 5, 10, 11, 19):
        section = uni.sections[sid]
        (out / f"sec{sid}.bin").write_bytes(section.data)
        sections[sid] = {"file_offset": section.offset, "length": len(section.data),
                         "sha256": hashlib.sha256(section.data).hexdigest()}
    (out / "window.txt").write_text(f"{args.first} {args.last}\n")
    seed = ROOT / "recomp/defaults/kofxi_unlocked_console_flash.bin"
    shutil.copyfile(seed, out / "initial_console_flash.bin")
    save = out / "save"
    save.mkdir()
    # The AW BIOS flash is an input to the run, not scratch state: a different initial image
    # makes the CPU pick a different opponent, which moves every actor and section base in RAM.
    # It is therefore never inherited from recomp/saves/, which is machine-local, mutable and
    # untracked -- that silent inheritance is why a trace captured on one machine could not be
    # reproduced on another. Default is a blank device (the recomp brings it up at 0xFF);
    # --bios-flash seeds it from an explicit file. Both cases are recorded below.
    if args.bios_flash is not None:
        if not args.bios_flash.is_file():
            ap.error(f"--bios-flash: no such file: {args.bios_flash}")
        shutil.copyfile(args.bios_flash, save / "aw_bios_flash.bin")
    cmd = [str(args.binary.resolve()), "--config", str(ROOT / "recomp/games/kofxi/kofxi.toml"),
           "--no-audio", "--rtc-seed", "1", "--max-frames", str(args.last + 2),
           "--flash", str(out / "initial_console_flash.bin"), "--dump-flash", str(out / "final_console_flash.bin"),
           "--press", args.press, "--report", str(out / "report.txt")]
    if args.visual_frame:
        cmd += ["--dump-ta",str(out/"visual.bin"),"--dump-ta-at-frame",str(args.visual_frame),
                "--dump-vram",str(out/"end.vram")]
    def revision(path):
        return subprocess.check_output(["git", "-C", str(path), "rev-parse", "HEAD"], text=True).strip()
    metadata = {"uni": str(args.uni.resolve()), "uni_sha256": hashlib.sha256(raw).hexdigest(),
                "sections": sections, "command": cmd, "first": args.first, "last": args.last,
                "project_commit": revision(ROOT), "submodule_commit": revision(ROOT / "engine"),
                "binary_sha256": hashlib.sha256(args.binary.read_bytes()).hexdigest(),
                "initial_console_flash_sha256": hashlib.sha256(seed.read_bytes()).hexdigest(),
                "player_table": "0x8C217FD0; active anim pointer and facing 0/2",
                "pc_limitation": "pc_context can be last call/poll; read_pc is exact when nonzero.",
                "instrumentation_sha256": {str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest()
                    for p in [ROOT/"recomp/devices/uni_probe.cpp",ROOT/"docs/historial/parches/0016-uni-ram-read-observer.patch",
                              ROOT/"docs/historial/parches/0017-uni-read-instruction-pc.patch"]}}
    # Recorded unconditionally: an absent field used to be indistinguishable from an
    # unrecorded one, so a run seeded from local state looked the same as a blank one.
    metadata["initial_bios_flash"] = ({
        "source": str(args.bios_flash.resolve()),
        "sha256": hashlib.sha256(args.bios_flash.read_bytes()).hexdigest(),
    } if args.bios_flash is not None else {"source": "blank", "sha256": None})
    metadata["working_diff"] = subprocess.check_output(["git", "-C", str(ROOT), "diff"], text=True)
    (out / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n")
    env = dict(os.environ, KOFXI_UNI_PROBE_DIR=str(out), KOFXI_SAVE_DIR=str(save))
    with (out / "stdout.txt").open("w") as stdout, (out / "stderr.txt").open("w") as stderr:
        result = subprocess.run(cmd, cwd=ROOT, env=env, stdout=stdout, stderr=stderr)
    metadata["returncode"] = result.returncode
    (out / "metadata.json").write_text(json.dumps(metadata, indent=2) + "\n")
    print(f"Capture: {out}; exit={result.returncode}")
    return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
